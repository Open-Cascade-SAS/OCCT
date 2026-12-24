// Copyright (c) 2026 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

#include <algorithm>
#include <cmath>

#include <BRep_Tool.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <ChFi3d_Builder_0.hxx>
#include <ChFi3d_FilletShape.hxx>
#include <ChFiDS_ElSpine.hxx>
#include <ChFiDS_Spine.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <GeomAbs_Shape.hxx>
#include <Geom_BSplineCurve.hxx>
#include <gp_Ax1.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <Geom_Surface.hxx>
#include <ElSLib.hxx>
#include <gp_Ax3.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_Array1.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom2d_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_IndexedMap.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Elips.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

namespace
{

TopoDS_Wire makeRectangle(const double theWidth, const double theDepth, const double theZ)
{
  BRepBuilderAPI_MakePolygon aPolygon;
  aPolygon.Add(gp_Pnt(-theWidth / 2.0, -theDepth / 2.0, theZ));
  aPolygon.Add(gp_Pnt(theWidth / 2.0, -theDepth / 2.0, theZ));
  aPolygon.Add(gp_Pnt(theWidth / 2.0, theDepth / 2.0, theZ));
  aPolygon.Add(gp_Pnt(-theWidth / 2.0, theDepth / 2.0, theZ));
  aPolygon.Close();
  return aPolygon.Wire();
}

void edgeZRange(const TopoDS_Edge& theEdge, double& theMinZ, double& theMaxZ)
{
  TopoDS_Vertex aFirstVertex;
  TopoDS_Vertex aLastVertex;
  TopExp::Vertices(theEdge, aFirstVertex, aLastVertex);
  const double aFirstZ = BRep_Tool::Pnt(aFirstVertex).Z();
  const double aLastZ  = BRep_Tool::Pnt(aLastVertex).Z();
  theMinZ              = std::min(aFirstZ, aLastZ);
  theMaxZ              = std::max(aFirstZ, aLastZ);
}

bool spansHeight(const TopoDS_Edge& theEdge, const double theHeight)
{
  double aMinZ = 0.0;
  double aMaxZ = 0.0;
  edgeZRange(theEdge, aMinZ, aMaxZ);
  return aMinZ < Precision::Confusion() && aMaxZ > theHeight - Precision::Confusion();
}

bool liesOnBottom(const TopoDS_Edge& theEdge)
{
  double aMinZ = 0.0;
  double aMaxZ = 0.0;
  edgeZRange(theEdge, aMinZ, aMaxZ);
  return std::abs(aMinZ) < Precision::Confusion() && std::abs(aMaxZ) < Precision::Confusion();
}

int countC0BSplineFaces(const TopoDS_Shape& theShape)
{
  int                                                           aC0FaceCount = 0;
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces;
  TopExp::MapShapes(theShape, TopAbs_FACE, aFaces);
  for (int aFaceIndex = 1; aFaceIndex <= aFaces.Extent(); ++aFaceIndex)
  {
    const occ::handle<Geom_BSplineSurface> aSurface =
      occ::down_cast<Geom_BSplineSurface>(BRep_Tool::Surface(TopoDS::Face(aFaces(aFaceIndex))));
    if (aSurface.IsNull())
    {
      continue;
    }

    bool hasC0Knot = false;
    for (int aKnotIndex = 2; aKnotIndex < aSurface->NbUKnots(); ++aKnotIndex)
    {
      if (aSurface->UMultiplicity(aKnotIndex) >= aSurface->UDegree())
      {
        hasC0Knot = true;
        break;
      }
    }
    for (int aKnotIndex = 2; !hasC0Knot && aKnotIndex < aSurface->NbVKnots(); ++aKnotIndex)
    {
      hasC0Knot = aSurface->VMultiplicity(aKnotIndex) >= aSurface->VDegree();
    }
    if (hasC0Knot)
    {
      ++aC0FaceCount;
    }
  }
  return aC0FaceCount;
}

occ::handle<Geom_BSplineCurve> performPeriodicSpine(
  const NCollection_LinearVector<TopoDS_Edge>& theEdges,
  const double                                 theTolerance)
{
  occ::handle<ChFiDS_Spine> aSpine = new ChFiDS_Spine(theTolerance);
  for (const TopoDS_Edge& anEdge : theEdges)
  {
    aSpine->SetEdges(anEdge);
  }
  aSpine->SetFirstStatus(ChFiDS_Closed);
  aSpine->SetLastStatus(ChFiDS_Closed);
  aSpine->Load();

  occ::handle<ChFiDS_ElSpine> anElSpine = new ChFiDS_ElSpine();
  anElSpine->FirstParameter(aSpine->FirstParameter());
  anElSpine->LastParameter(aSpine->LastParameter());
  anElSpine->SetPeriodic(true);
  ChFi3d_PerformElSpine(anElSpine, aSpine, GeomAbs_C1, theTolerance);
  return anElSpine->BSpline();
}

NCollection_LinearVector<TopoDS_Edge> makeStadiumEdges(const double theScale)
{
  const double aRadius = 10.0 * theScale;
  const double aLength = 50.0 * theScale;
  const gp_Pnt aP1(0.0, aRadius, 0.0);
  const gp_Pnt aP2(aLength, aRadius, 0.0);
  const gp_Pnt aP3(aLength, -aRadius, 0.0);
  const gp_Pnt aP4(0.0, -aRadius, 0.0);

  NCollection_LinearVector<TopoDS_Edge> anEdges(4);
  anEdges.Append(BRepBuilderAPI_MakeEdge(aP1, aP2));
  anEdges.Append(BRepBuilderAPI_MakeEdge(
    GC_MakeArcOfCircle(aP2, gp_Pnt(aLength + aRadius, 0.0, 0.0), aP3).Value()));
  anEdges.Append(BRepBuilderAPI_MakeEdge(aP3, aP4));
  anEdges.Append(
    BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(aP4, gp_Pnt(-aRadius, 0.0, 0.0), aP1).Value()));
  return anEdges;
}

NCollection_LinearVector<TopoDS_Edge> makeSplitCircleEdges()
{
  const gp_Circ aCircle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 20.0);
  NCollection_LinearVector<TopoDS_Edge> anEdges(4);
  anEdges.Append(BRepBuilderAPI_MakeEdge(aCircle, 0.0, 0.5 * M_PI));
  anEdges.Append(BRepBuilderAPI_MakeEdge(aCircle, 0.5 * M_PI, M_PI));
  anEdges.Append(BRepBuilderAPI_MakeEdge(aCircle, M_PI, 1.5 * M_PI));
  anEdges.Append(BRepBuilderAPI_MakeEdge(aCircle, 1.5 * M_PI, 2.0 * M_PI));
  return anEdges;
}

NCollection_LinearVector<TopoDS_Edge> makeSplitEllipseEdges(const double theScale)
{
  const gp_Elips anEllipse(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)),
                           30.0 * theScale,
                           20.0 * theScale);
  NCollection_LinearVector<TopoDS_Edge> anEdges(2);
  anEdges.Append(BRepBuilderAPI_MakeEdge(anEllipse, 0.0, M_PI));
  anEdges.Append(BRepBuilderAPI_MakeEdge(anEllipse, M_PI, 2.0 * M_PI));
  return anEdges;
}

//! Checks that ChFi3d_ComputeCurves returns whole arc of a cut closed loop, for 36 directions.
//! @param[in] thePlaneOrigin point of plane inside loop
//! @param[in] theXDir        first normal of chord in plane
//! @param[in] theReach       size which exceeds loop
//! @param[in] theSurfaceUV   function which returns parameters of a loop point on theSurface
template <class InLoopType, class SurfaceUVType>
void checkArcsOfLoop(const occ::handle<Geom_Surface>& theSurface,
                     const gp_Pnt&                    thePlaneOrigin,
                     const gp_Dir&                    theNormal,
                     const gp_Dir&                    theXDir,
                     const double                     theReach,
                     const InLoopType&                theIsInLoop,
                     const SurfaceUVType&             theSurfaceUV)
{
  constexpr double aTol3d = 1.0e-4;
  for (int aStep = 0; aStep < 36; ++aStep)
  {
    SCOPED_TRACE(aStep);
    const gp_Dir aXDir = theXDir.Rotated(gp_Ax1(thePlaneOrigin, theNormal), aStep * M_PI / 18.0);
    const occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Ax3(thePlaneOrigin, theNormal, aXDir));

    // Returns last parameter inside loop on a ray of plane.
    const auto aBorder = [&](const double theU, const double theStep, const bool theAlongU) {
      double aLower = 0.0;
      double aUpper = theStep;
      for (int anIter = 0; anIter < 60; ++anIter)
      {
        const double aMiddle = 0.5 * (aLower + aUpper);
        const gp_Pnt aPoint =
          theAlongU ? aPlane->EvalD0(aMiddle, 0.0) : aPlane->EvalD0(theU, aMiddle);
        (theIsInLoop(aPoint) ? aLower : aUpper) = aMiddle;
      }
      return aLower;
    };
    const double aCutU = 0.8 * aBorder(0.0, theReach, true);
    const double aVDeb = aBorder(aCutU, -theReach, false);
    const double aVFin = aBorder(aCutU, theReach, false);

    const occ::handle<GeomAdaptor_Surface> aSurface1 =
      new GeomAdaptor_Surface(aPlane, aCutU, 2.0 * theReach, -2.0 * theReach, 2.0 * theReach);
    const occ::handle<GeomAdaptor_Surface> aSurface2 = new GeomAdaptor_Surface(theSurface);

    NCollection_Array1<double> aPardeb(1, 4);
    NCollection_Array1<double> aParfin(1, 4);
    const auto setEnd = [&](const double theV, NCollection_Array1<double>& thePars) {
      const gp_Pnt2d anUV = theSurfaceUV(aPlane->EvalD0(aCutU, theV));
      thePars(1)          = aCutU;
      thePars(2)          = theV;
      thePars(3)          = anUV.X();
      thePars(4)          = anUV.Y();
    };
    setEnd(aVDeb, aPardeb);
    setEnd(aVFin, aParfin);

    occ::handle<Geom_Curve>   aCurve;
    occ::handle<Geom2d_Curve> aPCurve1;
    occ::handle<Geom2d_Curve> aPCurve2;
    double                    aTolReached = 0.0;
    ASSERT_TRUE(ChFi3d_ComputeCurves(aSurface1,
                                     aSurface2,
                                     aPardeb,
                                     aParfin,
                                     aCurve,
                                     aPCurve1,
                                     aPCurve2,
                                     aTol3d,
                                     1.0e-5,
                                     aTolReached));

    const double aFirst = aCurve->FirstParameter();
    const double aLast  = aCurve->LastParameter();
    EXPECT_LT(aCurve->EvalD0(aFirst).Distance(aPlane->EvalD0(aCutU, aVDeb)), aTol3d);
    EXPECT_LT(aCurve->EvalD0(aLast).Distance(aPlane->EvalD0(aCutU, aVFin)), aTol3d);
    for (int aSample = 0; aSample <= 20; ++aSample)
    {
      const double   aParam = aFirst + (aLast - aFirst) * aSample / 20.0;
      const gp_Pnt   aPoint = aCurve->EvalD0(aParam);
      const gp_Pnt2d anUV1  = aPCurve1->EvalD0(aParam);
      const gp_Pnt2d anUV2  = aPCurve2->EvalD0(aParam);
      EXPECT_LT(aPoint.Distance(aPlane->EvalD0(anUV1.X(), anUV1.Y())), aTol3d);
      EXPECT_LT(aPoint.Distance(theSurface->EvalD0(anUV2.X(), anUV2.Y())), aTol3d);
    }
  }
}
} // namespace

TEST(ChFi3d_PerformElSpineTest, ExactMultiEdgeCircle_NoApproximation_KeepsClosureMultiplicity)
{
  constexpr double                     aTolerance = 1.0e-4;
  const occ::handle<Geom_BSplineCurve> aCurve =
    performPeriodicSpine(makeSplitCircleEdges(), aTolerance);

  ASSERT_FALSE(aCurve.IsNull());
  ASSERT_TRUE(aCurve->IsPeriodic());
  EXPECT_EQ(aCurve->Multiplicity(1), aCurve->Degree())
    << "An exact periodic guide must retain the OCC22163 guarded behavior";
}

TEST(ChFi3d_PerformElSpineTest, ExactMultiEdgeEllipse_NoApproximation_KeepsClosureMultiplicity)
{
  constexpr double aTolerance = 1.0e-4;
  for (const double aScale : {1.0, 1.0e4})
  {
    const occ::handle<Geom_BSplineCurve> aCurve =
      performPeriodicSpine(makeSplitEllipseEdges(aScale), aTolerance);

    ASSERT_FALSE(aCurve.IsNull()) << "Scale: " << aScale;
    ASSERT_TRUE(aCurve->IsPeriodic()) << "Scale: " << aScale;
    EXPECT_EQ(aCurve->Multiplicity(1), aCurve->Degree()) << "Scale: " << aScale;
  }
}

TEST(BRepFilletAPI_MakeFilletTest, PeriodicAnalyticSpineKeepsParticularSurface)
{
  NCollection_LinearVector<TopoDS_Shape> aShapes(2);
  aShapes.Append(BRepPrimAPI_MakeCylinder(20.0, 50.0).Shape());
  aShapes.Append(BRepPrimAPI_MakeCone(25.0, 12.0, 50.0).Shape());
  for (size_t aShapeIndex = 0; aShapeIndex < aShapes.Size(); ++aShapeIndex)
  {
    const TopoDS_Shape&                                           aShape = aShapes[aShapeIndex];
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aEdges;
    TopExp::MapShapes(aShape, TopAbs_EDGE, aEdges);
    int aCircularEdgeCount = 0;
    for (int anEdgeIndex = 1; anEdgeIndex <= aEdges.Extent(); ++anEdgeIndex)
    {
      const TopoDS_Edge anEdge = TopoDS::Edge(aEdges(anEdgeIndex));
      if (BRepAdaptor_Curve(anEdge).GetType() != GeomAbs_Circle)
      {
        continue;
      }

      ++aCircularEdgeCount;
      BRepFilletAPI_MakeFillet aFillet(aShape, ChFi3d_Rational);
      aFillet.Add(4.0, anEdge);
      aFillet.Build();
      ASSERT_TRUE(aFillet.IsDone())
        << "Shape: " << aShapeIndex + 1 << ", circular edge: " << aCircularEdgeCount;

      const TopoDS_Shape& aResult = aFillet.Shape();
      ASSERT_FALSE(aResult.IsNull())
        << "Shape: " << aShapeIndex + 1 << ", circular edge: " << aCircularEdgeCount;
      EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid())
        << "Shape: " << aShapeIndex + 1 << ", circular edge: " << aCircularEdgeCount;

      NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces;
      TopExp::MapShapes(aResult, TopAbs_FACE, aFaces);
      int aTorusCount   = 0;
      int aBSplineCount = 0;
      for (int aFaceIndex = 1; aFaceIndex <= aFaces.Extent(); ++aFaceIndex)
      {
        const GeomAbs_SurfaceType aType =
          BRepAdaptor_Surface(TopoDS::Face(aFaces(aFaceIndex))).GetType();
        aTorusCount += aType == GeomAbs_Torus ? 1 : 0;
        aBSplineCount += aType == GeomAbs_BSplineSurface ? 1 : 0;
      }
      EXPECT_EQ(aTorusCount, 1) << "Shape: " << aShapeIndex + 1
                                << ", circular edge: " << aCircularEdgeCount;
      EXPECT_EQ(aBSplineCount, 0) << "Shape: " << aShapeIndex + 1
                                  << ", circular edge: " << aCircularEdgeCount;
    }
    EXPECT_EQ(aCircularEdgeCount, 2) << "Shape: " << aShapeIndex + 1;
  }
}

TEST(ChFi3d_PerformElSpineTest, TangentCurvatureJump_ScaledGuide_ReducesClosureMultiplicity)
{
  constexpr double aTolerance = 1.0e-4;
  for (const double aScale : {1.0, 1.0e4})
  {
    const occ::handle<Geom_BSplineCurve> aCurve =
      performPeriodicSpine(makeStadiumEdges(aScale), aTolerance);

    ASSERT_FALSE(aCurve.IsNull()) << "Scale: " << aScale;
    ASSERT_TRUE(aCurve->IsPeriodic()) << "Scale: " << aScale;
    EXPECT_LE(aCurve->Multiplicity(1), aCurve->Degree() - 2) << "Scale: " << aScale;
  }
}

TEST(BRepFilletAPI_MakeFilletTest, PeriodicSpine_TangentCurvatureJump_DoesNotCreateC0Surface)
{
  constexpr double aHeight       = 30.0;
  constexpr double aTaperDegrees = 10.0;
  const double     aGrowth       = 2.0 * aHeight * std::tan(aTaperDegrees * M_PI / 180.0);

  BRepOffsetAPI_ThruSections aLoft(true, true);
  aLoft.AddWire(makeRectangle(50.0, 70.0, 0.0));
  aLoft.AddWire(makeRectangle(50.0 + aGrowth, 70.0 + aGrowth, aHeight));
  aLoft.Build();
  ASSERT_TRUE(aLoft.IsDone()) << "Tapered loft should be built";

  BRepFilletAPI_MakeFillet                                      aVerticalFillet(aLoft.Shape());
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aLoftEdges;
  TopExp::MapShapes(aLoft.Shape(), TopAbs_EDGE, aLoftEdges);
  int aVerticalEdgeCount = 0;
  for (int anEdgeIndex = 1; anEdgeIndex <= aLoftEdges.Extent(); ++anEdgeIndex)
  {
    const TopoDS_Edge anEdge = TopoDS::Edge(aLoftEdges(anEdgeIndex));
    if (spansHeight(anEdge, aHeight))
    {
      aVerticalFillet.Add(10.0, anEdge);
      ++aVerticalEdgeCount;
    }
  }
  ASSERT_EQ(aVerticalEdgeCount, 4);
  aVerticalFillet.Build();
  ASSERT_TRUE(aVerticalFillet.IsDone()) << "Vertical fillet should be built";

  NCollection_LinearVector<TopoDS_Edge>                         aBottomEdges(8);
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aRoundedEdges;
  TopExp::MapShapes(aVerticalFillet.Shape(), TopAbs_EDGE, aRoundedEdges);
  for (int anEdgeIndex = 1; anEdgeIndex <= aRoundedEdges.Extent(); ++anEdgeIndex)
  {
    const TopoDS_Edge anEdge = TopoDS::Edge(aRoundedEdges(anEdgeIndex));
    if (liesOnBottom(anEdge))
    {
      aBottomEdges.Append(anEdge);
    }
  }
  ASSERT_EQ(aBottomEdges.Size(), 8U);

  for (size_t aSeedIndex = 0; aSeedIndex < aBottomEdges.Size(); ++aSeedIndex)
  {
    BRepFilletAPI_MakeFillet aBottomFillet(aVerticalFillet.Shape(), ChFi3d_Rational);
    aBottomFillet.SetParams(1.0e-2, 1.0e-4, 1.0e-5, 1.0e-4, 1.0e-5, 1.0e-3);
    aBottomFillet.SetContinuity(GeomAbs_C1, 1.0e-2);
    aBottomFillet.Add(5.0, aBottomEdges[aSeedIndex]);
    aBottomFillet.Build();
    ASSERT_TRUE(aBottomFillet.IsDone()) << "Seed edge: " << aSeedIndex + 1;

    const TopoDS_Shape& aResult = aBottomFillet.Shape();
    ASSERT_FALSE(aResult.IsNull()) << "Seed edge: " << aSeedIndex + 1;
    EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid()) << "Seed edge: " << aSeedIndex + 1;
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aResultFaces;
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aResultEdges;
    TopExp::MapShapes(aResult, TopAbs_FACE, aResultFaces);
    TopExp::MapShapes(aResult, TopAbs_EDGE, aResultEdges);
    EXPECT_EQ(aResultFaces.Extent(), 18) << "Seed edge: " << aSeedIndex + 1;
    EXPECT_EQ(aResultEdges.Extent(), 40) << "Seed edge: " << aSeedIndex + 1;
    EXPECT_EQ(countC0BSplineFaces(aResult), 0) << "Seed edge: " << aSeedIndex + 1;
  }
}

//=================================================================================================

// For some cut directions start point of walking is inside arc, so arc comes in two pieces.
TEST(ChFi3d_Builder_0Test, ComputeCurves_ArcThroughWalkingStart_ReturnsWholeArc)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) = gp_Pnt(i - 2, j - 2, i == 2 && j == 2 ? 0.1 : 0.0);
    }
  }
  const occ::handle<Geom_BezierSurface> aBump = new Geom_BezierSurface(aPoles);

  // Height of bump is 0.025 * (1 - x^2) * (1 - y^2).
  static constexpr double aLevel = 0.98;
  checkArcsOfLoop(
    aBump,
    gp_Pnt(0.0, 0.0, 0.025 * aLevel),
    gp::DZ(),
    gp::DX(),
    1.0,
    [](const gp_Pnt& thePoint) {
      return (1.0 - thePoint.X() * thePoint.X()) * (1.0 - thePoint.Y() * thePoint.Y()) > aLevel;
    },
    [](const gp_Pnt& thePoint) {
      return gp_Pnt2d(0.5 * (thePoint.X() + 1.0), 0.5 * (thePoint.Y() + 1.0));
    });
}

//=================================================================================================

// Loop crosses both seams of torus, so its pieces end at a seam.
TEST(ChFi3d_Builder_0Test, ComputeCurves_ArcThroughSeam_ReturnsWholeArc)
{
  const occ::handle<Geom_ToroidalSurface> aTorus = new Geom_ToroidalSurface(gp_Ax3(), 3.0, 1.0);
  checkArcsOfLoop(
    aTorus,
    gp_Pnt(3.9, 0.0, 0.0),
    gp::DX(),
    gp::DY(),
    4.0,
    [](const gp_Pnt& thePoint) {
      const double aDist = std::hypot(thePoint.X(), thePoint.Y()) - 3.0;
      return aDist * aDist + thePoint.Z() * thePoint.Z() < 1.0;
    },
    [&](const gp_Pnt& thePoint) {
      double aU = 0.0;
      double aV = 0.0;
      ElSLib::Parameters(aTorus->Torus(), thePoint, aU, aV);
      return gp_Pnt2d(aU, aV);
    });
}

//=================================================================================================

// A short cylinder-torus arc comes in two pieces, whose joined approximation is not exact enough.
TEST(ChFi3d_Builder_0Test, ComputeCurves_ArcInTwoPieces_ReachesRequestedTolerance)
{
  gp_Ax3 aCylinderPosition(gp_Pnt(1.7499999999999978, 0.3830801664157466, 2.6021277599548038),
                           gp_Dir(-1.0, 0.0, 0.0),
                           gp_Dir(0.0, 0.14564817956306625, 0.98933644822677225));
  aCylinderPosition.YReverse();
  gp_Ax3 aTorusPosition(gp_Pnt(2.8059689316723402, 0.0, 0.0),
                        gp_Dir(-1.0, 0.0, 0.0),
                        gp_Dir(0.0, 0.0, 1.0));
  aTorusPosition.YReverse();

  const occ::handle<GeomAdaptor_Surface> aCylinder =
    new GeomAdaptor_Surface(new Geom_CylindricalSurface(aCylinderPosition, 0.019825330636287587),
                            0.0,
                            0.8442998629038706,
                            -0.87931639342479473,
                            2.6264387978082619);
  const occ::handle<GeomAdaptor_Surface> aTorus = new GeomAdaptor_Surface(
    new Geom_ToroidalSurface(aTorusPosition, 3.1054441493687501, 1.1499998569488501),
    5.5092593004542678,
    6.7703814091702377,
    1.3503034562880298,
    2.6119586362070546);

  NCollection_Array1<double> aStart(1, 4);
  aStart(1) = 0.0;
  aStart(2) = -5.6621374255882984e-15;
  aStart(3) = 6.1370172002622194;
  aStart(4) = 1.9779947221956;
  NCollection_Array1<double> anEnd(1, 4);
  anEnd(1) = 0.8442998629038706;
  anEnd(2) = -0.0028775956165305832;
  anEnd(3) = 6.1426235093622852;
  anEnd(4) = 1.9842673702994844;

  constexpr double          aTol3d = 1.0e-4;
  constexpr double          aTol2d = 1.0e-5;
  occ::handle<Geom_Curve>   aCurve;
  occ::handle<Geom2d_Curve> aPCurve1;
  occ::handle<Geom2d_Curve> aPCurve2;
  double                    aTolReached = 0.0;
  ASSERT_TRUE(ChFi3d_ComputeCurves(aCylinder,
                                   aTorus,
                                   aStart,
                                   anEnd,
                                   aCurve,
                                   aPCurve1,
                                   aPCurve2,
                                   aTol3d,
                                   aTol2d,
                                   aTolReached,
                                   true));

  EXPECT_LE(aTolReached, aTol3d);
  const gp_Pnt aStartPoint = aCylinder->EvalD0(aStart(1), aStart(2));
  const gp_Pnt anEndPoint  = aCylinder->EvalD0(anEnd(1), anEnd(2));
  EXPECT_NEAR(aCurve->EvalD0(aCurve->FirstParameter()).Distance(aStartPoint), 0.0, aTol3d);
  EXPECT_NEAR(aCurve->EvalD0(aCurve->LastParameter()).Distance(anEndPoint), 0.0, aTol3d);
}
