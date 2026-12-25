// Copyright (c) 2025 OPEN CASCADE SAS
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

#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepTopAdaptor_FClass2d.hxx>
#include <Geom_Surface.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <Precision.hxx>
#include <TopAbs_State.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <Geom_BSplineCurve.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_LinearVector.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Wire.hxx>
#include <algorithm>
#include <cmath>
#include <gtest/gtest.h>

namespace
{
constexpr double THE_HEIGHT = 4.0;

//! Samples of the spline edge. The chord sagitta stays below THE_BOUNDARY_MARGIN.
constexpr int THE_NB_SAMPLES = 200;

//! Grid points closer than this to the boundary are not classified against the polygon.
constexpr double THE_BOUNDARY_MARGIN = 1.0e-2;

//! Depth of the straight base below the lowest end point of the spline.
constexpr double THE_BASE_DEPTH = 10.0;

// Prism bounded by a spline and three lines, with a sampled reference polygon.
struct SplinePrism
{
  TopoDS_Shape                       Solid;
  NCollection_LinearVector<gp_Pnt2d> Polygon;       //!< closed boundary in the XY plane
  NCollection_LinearVector<gp_Pnt2d> Curve;         //!< sampled spline part of the boundary
  double                             EdgeTol = 0.0; //!< tolerance of the spline edge
};

//==================================================================================================

// Samples the spline on [theU0, theU1] and extrudes theWire.
SplinePrism finishPrism(const occ::handle<Geom_BSplineCurve>& theCurve,
                        const TopoDS_Edge&                    theSplineEdge,
                        const double                          theU0,
                        const double                          theU1,
                        const TopoDS_Wire&                    theWire)
{
  SplinePrism aResult;
  aResult.EdgeTol = BRep_Tool::Tolerance(theSplineEdge);
  aResult.Curve.Reserve(THE_NB_SAMPLES + 1);
  for (int i = 0; i <= THE_NB_SAMPLES; ++i)
  {
    const gp_Pnt aP = theCurve->EvalD0(theU0 + (theU1 - theU0) * i / THE_NB_SAMPLES);
    aResult.Curve.Append(gp_Pnt2d(aP.X(), aP.Y()));
  }
  const TopoDS_Face aFace = BRepBuilderAPI_MakeFace(theWire, true).Face();
  aResult.Solid           = BRepPrimAPI_MakePrism(aFace, gp_Vec(0.0, 0.0, THE_HEIGHT)).Shape();
  return aResult;
}

//==================================================================================================

// Extrudes the middle theTrimFraction of the spline, closed by a straight base.
SplinePrism makeOpenPrism(const occ::handle<Geom_BSplineCurve>& theCurve,
                          const double                          theTrimFraction)
{
  const double aFirst = theCurve->FirstParameter();
  const double aLast  = theCurve->LastParameter();
  const double aU0    = aFirst + (1.0 - theTrimFraction) * 0.5 * (aLast - aFirst);
  const double aU1    = aLast - (aU0 - aFirst);
  const gp_Pnt aP0    = theCurve->EvalD0(aU0);
  const gp_Pnt aP1    = theCurve->EvalD0(aU1);

  const double            aBottom = std::min(aP0.Y(), aP1.Y()) - THE_BASE_DEPTH;
  const gp_Pnt            aC0(aP0.X(), aBottom, aP0.Z());
  const gp_Pnt            aC1(aP1.X(), aBottom, aP0.Z());
  BRepBuilderAPI_MakeWire aWire;
  const TopoDS_Edge       aSplineEdge = BRepBuilderAPI_MakeEdge(theCurve, aU0, aU1).Edge();
  aWire.Add(aSplineEdge);
  aWire.Add(BRepBuilderAPI_MakeEdge(aP1, aC1).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(aC1, aC0).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(aC0, aP0).Edge());

  SplinePrism aResult = finishPrism(theCurve, aSplineEdge, aU0, aU1, aWire.Wire());
  aResult.Polygon     = aResult.Curve;
  aResult.Polygon.Append(gp_Pnt2d(aC1.X(), aC1.Y()));
  aResult.Polygon.Append(gp_Pnt2d(aC0.X(), aC0.Y()));
  return aResult;
}

//==================================================================================================

SplinePrism makeSplinePrism(const NCollection_Array1<gp_Pnt>& thePoles,
                            const NCollection_Array1<double>* theWeights,
                            const int                         theDegree,
                            const double                      theTrimFraction)
{
  const int                  aNbPoles = thePoles.Length();
  const int                  aNbKnots = aNbPoles - theDegree + 1;
  NCollection_Array1<double> aKnots(1, aNbKnots);
  NCollection_Array1<int>    aMults(1, aNbKnots);
  for (int i = 1; i <= aNbKnots; ++i)
  {
    aKnots.SetValue(i, static_cast<double>(i - 1));
    aMults.SetValue(i, (i == 1 || i == aNbKnots) ? theDegree + 1 : 1);
  }
  return makeOpenPrism(theWeights != nullptr
                         ? new Geom_BSplineCurve(thePoles, *theWeights, aKnots, aMults, theDegree)
                         : new Geom_BSplineCurve(thePoles, aKnots, aMults, theDegree),
                       theTrimFraction);
}

//==================================================================================================

//! Spline with simple knots everywhere: the knot domain is inside the knot sequence.
SplinePrism makeUnclampedPrism(const NCollection_Array1<gp_Pnt>& thePoles, const int theDegree)
{
  const int                  aNbKnots = thePoles.Length() + theDegree + 1;
  NCollection_Array1<double> aKnots(1, aNbKnots);
  NCollection_Array1<int>    aMults(1, aNbKnots);
  for (int i = 1; i <= aNbKnots; ++i)
  {
    aKnots.SetValue(i, static_cast<double>(i - 1));
    aMults.SetValue(i, 1);
  }
  return makeOpenPrism(new Geom_BSplineCurve(thePoles, aKnots, aMults, theDegree), 1.0);
}

//==================================================================================================

//! Prism over a closed periodic spline edge that starts at theStart (any period of the knots).
SplinePrism makePeriodicPrism(const int theNbPoles, const int theDegree, const double theStart)
{
  NCollection_Array1<gp_Pnt> aPoles(1, theNbPoles);
  for (int i = 1; i <= theNbPoles; ++i)
  {
    const double anAngle = 2.0 * M_PI * (i - 1) / theNbPoles;
    const double aRadius = 5.0 + std::sin(3.0 * anAngle);
    aPoles.SetValue(i, gp_Pnt(aRadius * std::cos(anAngle), aRadius * std::sin(anAngle), 0.0));
  }
  NCollection_Array1<double> aKnots(1, theNbPoles + 1);
  NCollection_Array1<int>    aMults(1, theNbPoles + 1);
  for (int i = 1; i <= theNbPoles + 1; ++i)
  {
    aKnots.SetValue(i, static_cast<double>(i - 1));
    aMults.SetValue(i, 1);
  }
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aKnots, aMults, theDegree, true);
  const double      aEnd        = theStart + theNbPoles;
  const TopoDS_Edge aSplineEdge = BRepBuilderAPI_MakeEdge(aCurve, theStart, aEnd).Edge();
  SplinePrism       aResult =
    finishPrism(aCurve, aSplineEdge, theStart, aEnd, BRepBuilderAPI_MakeWire(aSplineEdge).Wire());
  aResult.Polygon = aResult.Curve;
  aResult.Polygon.EraseLast();
  return aResult;
}

//==================================================================================================

double distanceToPolygon(const SplinePrism& thePrism, const gp_Pnt2d& theP)
{
  const NCollection_LinearVector<gp_Pnt2d>& aPoly = thePrism.Polygon;
  double                                    aMin  = RealLast();
  for (size_t i = 0; i < aPoly.Size(); ++i)
  {
    const gp_Pnt2d& aA    = aPoly[i];
    const gp_Pnt2d& aB    = aPoly[(i + 1) % aPoly.Size()];
    const double    aDx   = aB.X() - aA.X();
    const double    aDy   = aB.Y() - aA.Y();
    const double    aLen2 = aDx * aDx + aDy * aDy;
    const double    aT =
      aLen2 > 0.0
           ? std::clamp(((theP.X() - aA.X()) * aDx + (theP.Y() - aA.Y()) * aDy) / aLen2, 0.0, 1.0)
           : 0.0;
    aMin = std::min(aMin, theP.Distance(gp_Pnt2d(aA.X() + aT * aDx, aA.Y() + aT * aDy)));
  }
  return aMin;
}

//==================================================================================================

bool isInsidePolygon(const SplinePrism& thePrism, const gp_Pnt2d& theP)
{
  const NCollection_LinearVector<gp_Pnt2d>& aPoly = thePrism.Polygon;
  bool                                      anIn  = false;
  for (size_t i = 0, j = aPoly.Size() - 1; i < aPoly.Size(); j = i++)
  {
    const gp_Pnt2d& aA = aPoly[i];
    const gp_Pnt2d& aB = aPoly[j];
    if ((aA.Y() > theP.Y()) != (aB.Y() > theP.Y())
        && theP.X() < (aB.X() - aA.X()) * (theP.Y() - aA.Y()) / (aB.Y() - aA.Y()) + aA.X())
    {
      anIn = !anIn;
    }
  }
  return anIn;
}

//==================================================================================================

// Compares grid and boundary classifications with the polygon reference
// after applying thePlacement to the shape and query points.
void checkSplinePrism(const SplinePrism& thePrism, const gp_Trsf& thePlacement)
{
  const TopoDS_Shape          aSolid = thePrism.Solid.Located(TopLoc_Location(thePlacement));
  BRepClass3d_SolidClassifier aClassifier(aSolid);
  const double                aTol = Precision::Confusion();

  auto aClassify = [&](const gp_Pnt& theLocal) {
    aClassifier.Perform(theLocal.Transformed(thePlacement), aTol);
    return aClassifier.State();
  };

  double aMinX = RealLast(), aMaxX = -RealLast(), aMinY = RealLast(), aMaxY = -RealLast();
  for (size_t i = 0; i < thePrism.Polygon.Size(); ++i)
  {
    aMinX = std::min(aMinX, thePrism.Polygon[i].X());
    aMaxX = std::max(aMaxX, thePrism.Polygon[i].X());
    aMinY = std::min(aMinY, thePrism.Polygon[i].Y());
    aMaxY = std::max(aMaxY, thePrism.Polygon[i].Y());
  }
  const int aNx = 6, aNy = 4;
  int       aNbIn = 0, aNbOut = 0;
  for (int ix = 0; ix < aNx; ++ix)
  {
    for (int iy = 0; iy < aNy; ++iy)
    {
      const gp_Pnt2d aP(aMinX - 1.0 + (aMaxX - aMinX + 2.0) * (ix + 0.37) / aNx,
                        aMinY - 1.0 + (aMaxY - aMinY + 2.0) * (iy + 0.61) / aNy);
      if (distanceToPolygon(thePrism, aP) < THE_BOUNDARY_MARGIN)
      {
        continue;
      }
      const TopAbs_State aExpected = isInsidePolygon(thePrism, aP) ? TopAbs_IN : TopAbs_OUT;
      EXPECT_EQ(aClassify(gp_Pnt(aP.X(), aP.Y(), 0.5 * THE_HEIGHT)), aExpected)
        << "at " << aP.X() << " " << aP.Y();
      EXPECT_EQ(aClassify(gp_Pnt(aP.X(), aP.Y(), 1.5 * THE_HEIGHT)), TopAbs_OUT);
      aNbIn += aExpected == TopAbs_IN;
      aNbOut += aExpected == TopAbs_OUT;
    }
  }
  EXPECT_GT(aNbIn, 0);
  EXPECT_GT(aNbOut, 0);

  // Points on the spline lateral face and on the top spline edge.
  for (size_t i = 1; i + 1 < thePrism.Curve.Size(); i += thePrism.Curve.Size() / 5)
  {
    const gp_Pnt2d& aP = thePrism.Curve[i];
    EXPECT_EQ(aClassify(gp_Pnt(aP.X(), aP.Y(), 0.5 * THE_HEIGHT)), TopAbs_ON);
    EXPECT_EQ(aClassify(gp_Pnt(aP.X(), aP.Y(), THE_HEIGHT)), TopAbs_ON);

    // Points clearly off the spline, on both sides.
    const gp_Pnt2d& aPrev = thePrism.Curve[i - 1];
    const gp_Pnt2d& aNext = thePrism.Curve[i + 1];
    gp_Vec2d        aN(aPrev.Y() - aNext.Y(), aNext.X() - aPrev.X());
    if (aN.Magnitude() < gp::Resolution())
    {
      continue;
    }
    aN.Normalize();
    for (const double aSide : {-1.0, 1.0})
    {
      // Midpoint of the tolerance band of the edge.
      const double   aHalfTol = 0.5 * thePrism.EdgeTol;
      const gp_Pnt2d aNear(aP.X() + aSide * aHalfTol * aN.X(), aP.Y() + aSide * aHalfTol * aN.Y());
      EXPECT_EQ(aClassify(gp_Pnt(aNear.X(), aNear.Y(), 0.5 * THE_HEIGHT)), TopAbs_ON);
      const gp_Pnt2d aFar(aP.X() + aSide * THE_BOUNDARY_MARGIN * aN.X(),
                          aP.Y() + aSide * THE_BOUNDARY_MARGIN * aN.Y());
      if (distanceToPolygon(thePrism, aFar) > aTol)
      {
        const TopAbs_State aExpected = isInsidePolygon(thePrism, aFar) ? TopAbs_IN : TopAbs_OUT;
        EXPECT_EQ(aClassify(gp_Pnt(aFar.X(), aFar.Y(), 0.5 * THE_HEIGHT)), aExpected);
      }
    }
  }
}

//==================================================================================================

//! Poles of a long wave: x grows by theStep, y oscillates around theBase + theSlope * x.
NCollection_Array1<gp_Pnt> makeWavePoles(const int     theNbPoles,
                                         const double  theStep,
                                         const double  theAmplitude,
                                         const double  theBase,
                                         const double  theSlope,
                                         const gp_Pnt& theOrigin)
{
  NCollection_Array1<gp_Pnt> aPoles(1, theNbPoles);
  for (int i = 1; i <= theNbPoles; ++i)
  {
    aPoles.SetValue(i,
                    gp_Pnt(theOrigin.X() + theStep * (i - 1),
                           theOrigin.Y() + theBase + theSlope * theStep * (i - 1)
                             + theAmplitude * std::sin(0.9 * i),
                           theOrigin.Z()));
  }
  return aPoles;
}

NCollection_Array1<gp_Pnt> makeDefaultPoles(const gp_Pnt& theOrigin = gp_Pnt())
{
  return makeWavePoles(14, 1.0, 2.0, 8.0, 0.8, theOrigin);
}

gp_Trsf makePlacement()
{
  gp_Trsf aRotation;
  aRotation.SetRotation(gp_Ax1(gp_Pnt(1.0, 2.0, 3.0), gp_Dir(1.0, 2.0, 0.5)), 0.7);
  gp_Trsf aTranslation;
  aTranslation.SetTranslation(gp_Vec(30.0, -20.0, 10.0));
  return aTranslation * aRotation;
}
} // namespace

TEST(BRepClass3d_SolidClassifierTest, PointInside_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(5.0, 5.0, 5.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_IN) << "Point (5,5,5) should be inside the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointOutside_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(20.0, 20.0, 20.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_OUT) << "Point (20,20,20) should be outside the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointOnFace_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(5.0, 5.0, 0.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_ON)
    << "Point (5,5,0) should be on the bottom face of the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointInside_Sphere)
{
  BRepPrimAPI_MakeSphere aMakeSphere(10.0);
  const TopoDS_Shape&    aSphere = aMakeSphere.Shape();
  ASSERT_TRUE(aMakeSphere.IsDone()) << "Sphere creation failed";

  BRepClass3d_SolidClassifier aClassifier(aSphere);
  aClassifier.Perform(gp_Pnt(0.0, 0.0, 0.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_IN) << "Origin should be inside the sphere";
}

TEST(BRepClass3d_SolidClassifierTest, PerformInfinitePoint)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.PerformInfinitePoint(Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_OUT) << "Infinite point should be outside the box";
}

TEST(BRepClass3d_SolidClassifierTest, LongNonrationalSpline_GridMatchesPolygonReference)
{
  const SplinePrism aPrism = makeSplinePrism(makeDefaultPoles(), nullptr, 3, 1.0);
  checkSplinePrism(aPrism, gp_Trsf());
}

TEST(BRepClass3d_SolidClassifierTest, PeriodicSpline_GridMatchesPolygonReference)
{
  for (const int aDegree : {2, 3})
  {
    checkSplinePrism(makePeriodicPrism(12, aDegree, 0.0), gp_Trsf());
  }
}

TEST(BRepClass3d_SolidClassifierTest, PeriodicSplineShiftedStart_GridMatchesPolygonReference)
{
  for (const double aStart : {2.37, 12.37, -9.63})
  {
    checkSplinePrism(makePeriodicPrism(12, 3, aStart), makePlacement());
  }
}

TEST(BRepClass3d_SolidClassifierTest, UnclampedSpline_GridMatchesPolygonReference)
{
  checkSplinePrism(makeUnclampedPrism(makeDefaultPoles(), 3), gp_Trsf());
}

TEST(BRepClass3d_SolidClassifierTest, LongRationalSpline_GridMatchesPolygonReference)
{
  const NCollection_Array1<gp_Pnt> aPoles = makeDefaultPoles();
  NCollection_Array1<double>       aWeights(1, aPoles.Length());
  for (int i = 1; i <= aPoles.Length(); ++i)
  {
    aWeights.SetValue(i, 0.5 + 2.0 * (1 + std::sin(0.37 * i)));
  }
  const SplinePrism aPrism = makeSplinePrism(aPoles, &aWeights, 3, 1.0);
  checkSplinePrism(aPrism, gp_Trsf());
}

TEST(BRepClass3d_SolidClassifierTest, TrimmedSplineSpan_GridMatchesPolygonReference)
{
  const SplinePrism aPrism = makeSplinePrism(makeDefaultPoles(), nullptr, 2, 0.4);
  checkSplinePrism(aPrism, gp_Trsf());
}

TEST(BRepClass3d_SolidClassifierTest, PlacedSpline_GridMatchesPolygonReference)
{
  const SplinePrism aPrism = makeSplinePrism(makeDefaultPoles(), nullptr, 3, 1.0);
  checkSplinePrism(aPrism, makePlacement());
}

TEST(BRepClass3d_SolidClassifierTest, LargeCoordinatesSpline_GridMatchesPolygonReference)
{
  const SplinePrism aPrism =
    makeSplinePrism(makeDefaultPoles(gp_Pnt(1.0e3, 1.0e3, 0.0)), nullptr, 3, 1.0);
  checkSplinePrism(aPrism, gp_Trsf());
}

TEST(BRepClass3d_SolidClassifierTest, NearlyStraightSpline_GridMatchesPolygonReference)
{
  // Small amplitude: rays along the edge are nearly parallel to the spline.
  const SplinePrism aPrism =
    makeSplinePrism(makeWavePoles(14, 1.0, 1.0e-3, 8.0, 0.8, gp_Pnt(0.0, 0.0, 0.0)),
                    nullptr,
                    3,
                    1.0);
  checkSplinePrism(aPrism, gp_Trsf());
}

TEST(BRepClass3d_SolidClassifierTest, RepeatedPolesSpline_GridMatchesPolygonReference)
{
  NCollection_Array1<gp_Pnt> aPoles = makeWavePoles(26, 1.0, 2.0, 8.0, 0.8, gp_Pnt());
  for (int i = 20; i < 24; ++i)
  {
    aPoles.SetValue(i + 1, aPoles.Value(i));
  }
  const SplinePrism aPrism = makeSplinePrism(aPoles, nullptr, 3, 1.0);
  checkSplinePrism(aPrism, gp_Trsf());
}

TEST(BRepClass3d_SolidClassifierTest, TangentContactSpline_PointsOnVertexRowMatchReference)
{
  // Points just off the spline: rays along the edge may graze its extrema.
  const SplinePrism           aPrism = makeSplinePrism(makeDefaultPoles(), nullptr, 3, 1.0);
  BRepClass3d_SolidClassifier aClassifier(aPrism.Solid);
  for (size_t i = 1; i + 1 < aPrism.Curve.Size(); i += aPrism.Curve.Size() / 3)
  {
    const gp_Pnt2d& aP = aPrism.Curve[i];
    for (const double aDy : {-THE_BOUNDARY_MARGIN, THE_BOUNDARY_MARGIN})
    {
      const gp_Pnt2d aQ(aP.X(), aP.Y() + aDy);
      aClassifier.Perform(gp_Pnt(aQ.X(), aQ.Y(), 0.5 * THE_HEIGHT), Precision::Confusion());
      EXPECT_EQ(aClassifier.State(), isInsidePolygon(aPrism, aQ) ? TopAbs_IN : TopAbs_OUT);
    }
  }
}

TEST(BRepClass3d_SolidClassifierTest, DegenerateEdgeSphere_PointsMatchReference)
{
  const TopoDS_Shape          aSphere = BRepPrimAPI_MakeSphere(gp_Pnt(0.0, 0.0, 0.0), 5.0).Shape();
  BRepClass3d_SolidClassifier aClassifier(aSphere);
  aClassifier.Perform(gp_Pnt(0.0, 0.0, 4.0), Precision::Confusion());
  EXPECT_EQ(aClassifier.State(), TopAbs_IN);
  aClassifier.Perform(gp_Pnt(0.0, 0.0, 6.0), Precision::Confusion());
  EXPECT_EQ(aClassifier.State(), TopAbs_OUT);
  aClassifier.Perform(gp_Pnt(0.0, 0.0, 5.0), Precision::Confusion());
  EXPECT_EQ(aClassifier.State(), TopAbs_ON);
}

// Every face of this box has its wires reversed, so each face is its surface minus the
// original rectangle and its infinite point classifies IN. No face then gives
// BRepClass3d_SolidExplorer::OtherSegment() a usable segment on the first pass, and the
// retry replaces each face's intersector with an unrestricted one
TEST(BRepClass3d_SolidClassifierTest, ReusedClassifierAfterIntersectorReplacement)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRep_Builder aBuilder;
  TopoDS_Shell aShell;
  aBuilder.MakeShell(aShell);
  for (TopExp_Explorer aFaceExp(aBox, TopAbs_FACE); aFaceExp.More(); aFaceExp.Next())
  {
    const TopoDS_Face&        aFace = TopoDS::Face(aFaceExp.Current());
    TopLoc_Location           aLoc;
    occ::handle<Geom_Surface> aSurf = BRep_Tool::Surface(aFace, aLoc);
    TopoDS_Face               anInverted;
    aBuilder.MakeFace(anInverted, aSurf, aLoc, BRep_Tool::Tolerance(aFace));
    for (TopExp_Explorer aWireExp(aFace.Oriented(TopAbs_FORWARD), TopAbs_WIRE); aWireExp.More();
         aWireExp.Next())
    {
      aBuilder.Add(anInverted, aWireExp.Current().Reversed());
    }
    anInverted.Orientation(aFace.Orientation());
    // The retry only replaces an intersector for a face whose infinite point is IN
    ASSERT_EQ(BRepTopAdaptor_FClass2d(anInverted, Precision::Confusion()).PerformInfinitePoint(),
              TopAbs_IN);
    aBuilder.Add(aShell, anInverted);
  }
  TopoDS_Solid aSolid;
  aBuilder.MakeSolid(aSolid);
  aBuilder.Add(aSolid, aShell);

  // One classifier keeps the replaced intersectors from earlier points; a fresh one per
  // point builds them anew. Both must agree
  BRepClass3d_SolidClassifier aReused(aSolid);
  for (const gp_Pnt& aPnt : {gp_Pnt(5.0, 5.0, 5.0), gp_Pnt(20.0, 5.0, 5.0), gp_Pnt(5.0, 5.0, 10.0)})
  {
    aReused.Perform(aPnt, Precision::Confusion());
    BRepClass3d_SolidClassifier aFresh(aSolid);
    aFresh.Perform(aPnt, Precision::Confusion());
    EXPECT_EQ(aReused.State(), aFresh.State())
      << "Point (" << aPnt.X() << "," << aPnt.Y() << "," << aPnt.Z() << ")";
  }
}

namespace
{
// Points on a grid that covers the shape and its surroundings, including points on faces,
// edges and vertices of axis-aligned shapes
void classifyGrid(BRepClass3d_SolidClassifier&            theClassifier,
                  const double                            theMin,
                  const double                            theMax,
                  const double                            theStep,
                  NCollection_LinearVector<TopAbs_State>& theStates)
{
  for (double aX = theMin; aX <= theMax; aX += theStep)
  {
    for (double aY = theMin; aY <= theMax; aY += theStep)
    {
      for (double aZ = theMin; aZ <= theMax; aZ += theStep)
      {
        theClassifier.Perform(gp_Pnt(aX, aY, aZ), Precision::Confusion());
        theStates.Append(theClassifier.State());
      }
    }
  }
}

void classifyGridFresh(const TopoDS_Shape&                     theShape,
                       const double                            theMin,
                       const double                            theMax,
                       const double                            theStep,
                       NCollection_LinearVector<TopAbs_State>& theStates)
{
  for (double aX = theMin; aX <= theMax; aX += theStep)
  {
    for (double aY = theMin; aY <= theMax; aY += theStep)
    {
      for (double aZ = theMin; aZ <= theMax; aZ += theStep)
      {
        BRepClass3d_SolidClassifier aClassifier(theShape);
        aClassifier.Perform(gp_Pnt(aX, aY, aZ), Precision::Confusion());
        theStates.Append(aClassifier.State());
      }
    }
  }
}

void expectSameStates(const NCollection_LinearVector<TopAbs_State>& theReused,
                      const NCollection_LinearVector<TopAbs_State>& theFresh)
{
  ASSERT_EQ(theReused.Size(), theFresh.Size());
  for (size_t anIndex = 0; anIndex < theReused.Size(); ++anIndex)
  {
    EXPECT_EQ(theReused[anIndex], theFresh[anIndex]) << "Point " << anIndex;
  }
}
} // namespace

// A classifier reused for many points must give the same states as a new classifier per point
TEST(BRepClass3d_SolidClassifierTest, ReusedClassifierMatchesFresh_Cylinder)
{
  BRepPrimAPI_MakeCylinder aMakeCylinder(gp_Ax2(gp_Pnt(5.0, 5.0, 0.0), gp::DZ()), 5.0, 10.0);
  const TopoDS_Shape&      aCylinder = aMakeCylinder.Shape();
  ASSERT_TRUE(aMakeCylinder.IsDone()) << "Cylinder creation failed";

  NCollection_LinearVector<TopAbs_State> aReused, aFresh;
  BRepClass3d_SolidClassifier            aClassifier(aCylinder);
  classifyGrid(aClassifier, -2.5, 12.5, 2.5, aReused);
  classifyGridFresh(aCylinder, -2.5, 12.5, 2.5, aFresh);
  expectSameStates(aReused, aFresh);
}

// Loading another shape must drop everything kept for the previous one
TEST(BRepClass3d_SolidClassifierTest, ReloadedClassifierMatchesFresh_Box)
{
  BRepPrimAPI_MakeBox aMakeFirst(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  BRepPrimAPI_MakeBox aMakeSecond(gp_Pnt(5.0, 5.0, 5.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aFirst  = aMakeFirst.Shape();
  const TopoDS_Shape& aSecond = aMakeSecond.Shape();
  ASSERT_TRUE(aMakeFirst.IsDone() && aMakeSecond.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier            aClassifier(aFirst);
  NCollection_LinearVector<TopAbs_State> aFirstStates;
  classifyGrid(aClassifier, -5.0, 20.0, 5.0, aFirstStates);

  aClassifier.Load(aSecond);
  NCollection_LinearVector<TopAbs_State> aReused, aFresh;
  classifyGrid(aClassifier, -5.0, 20.0, 5.0, aReused);
  classifyGridFresh(aSecond, -5.0, 20.0, 5.0, aFresh);
  expectSameStates(aReused, aFresh);
}
