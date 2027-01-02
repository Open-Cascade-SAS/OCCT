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

#include <BRepOffset.hxx>
#include <BRepOffset_Status.hxx>
#include <Geom_OffsetSurface.hxx>
#include <Geom_Surface.hxx>
#include <gtest/gtest.h>

#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepGProp.hxx>
#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepOffsetAPI_MakeOffsetShape.hxx>
#include <BRepOffset_Mode.hxx>
#include <GProp_GProps.hxx>
#include <GeomAbs_JoinType.hxx>
#include <NCollection_DynamicArray.hxx>
#include <NCollection_IndexedMap.hxx>
#include <Precision.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS_Face.hxx>
#include <BRepOffsetAPI_MakeThickSolid.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepOffset_MakeOffset.hxx>
#include <BRepOffset_Analyse.hxx>
#include <BRepOffset_Error.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <gp_Ax1.hxx>
#include <gp_Trsf.hxx>
#include <gp.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepBuilderAPI_Copy.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRep_Tool.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <Geom_Circle.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_SurfaceOfRevolution.hxx>
#include <gp_Sphere.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Elips.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pln.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Wire.hxx>
#include <NCollection_List.hxx>

#include <cmath>
#include <array>
#include <utility>

namespace
{
constexpr double THE_TOL = Precision::Confusion();

// Offset properties and face traversal order.
struct OffsetSignature
{
  bool                             IsDone     = false;
  bool                             IsValid    = false;
  double                           Volume     = 0.0;
  double                           Area       = 0.0;
  size_t                           NbFaces    = 0;
  size_t                           NbEdges    = 0;
  size_t                           NbVertices = 0;
  NCollection_DynamicArray<int>    FaceTypes;
  NCollection_DynamicArray<double> FaceAreas;
};

TopoDS_Shape makeBox()
{
  return BRepPrimAPI_MakeBox(20.0, 30.0, 40.0).Shape();
}

// Planar shape with convex and concave edges.
TopoDS_Shape makeNotchedBox()
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(gp_Pnt(0.0, 0.0, 0.0), 20.0, 30.0, 40.0).Shape();
  const TopoDS_Shape aTool =
    BRepPrimAPI_MakeBox(gp_Pnt(10.0, 15.0, 20.0), 20.0, 30.0, 40.0).Shape();
  return BRepAlgoAPI_Cut(aBox, aTool).Shape();
}

// Shape with convex and concave circular edges.
TopoDS_Shape makeBoxWithHole()
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(gp_Pnt(0.0, 0.0, 0.0), 40.0, 40.0, 20.0).Shape();
  const TopoDS_Shape aCyl =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(20.0, 20.0, -5.0), gp_Dir(0.0, 0.0, 1.0)), 8.0, 30.0)
      .Shape();
  return BRepAlgoAPI_Cut(aBox, aCyl).Shape();
}

OffsetSignature offsetByArc(const TopoDS_Shape& theShape, const double theOffset)
{
  OffsetSignature               aSig;
  BRepOffsetAPI_MakeOffsetShape aMaker;
  aMaker.PerformByJoin(theShape, theOffset, THE_TOL, BRepOffset_Skin, false, false, GeomAbs_Arc);
  aSig.IsDone = aMaker.IsDone();
  if (!aSig.IsDone)
  {
    return aSig;
  }
  const TopoDS_Shape& aResult = aMaker.Shape();
  aSig.IsValid                = BRepCheck_Analyzer(aResult).IsValid();

  GProp_GProps aVolume, aArea;
  BRepGProp::VolumeProperties(aResult, aVolume);
  BRepGProp::SurfaceProperties(aResult, aArea);
  aSig.Volume = aVolume.Mass();
  aSig.Area   = aArea.Mass();

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces, anEdges, aVertices;
  TopExp::MapShapes(aResult, TopAbs_FACE, aFaces);
  TopExp::MapShapes(aResult, TopAbs_EDGE, anEdges);
  TopExp::MapShapes(aResult, TopAbs_VERTEX, aVertices);
  aSig.NbFaces    = static_cast<size_t>(aFaces.Extent());
  aSig.NbEdges    = static_cast<size_t>(anEdges.Extent());
  aSig.NbVertices = static_cast<size_t>(aVertices.Extent());

  for (TopExp_Explorer anExp(aResult, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face& aFace = TopoDS::Face(anExp.Current());
    aSig.FaceTypes.Append(static_cast<int>(BRepAdaptor_Surface(aFace).GetType()));
    GProp_GProps aFaceProps;
    BRepGProp::SurfaceProperties(aFace, aFaceProps);
    aSig.FaceAreas.Append(aFaceProps.Mass());
  }
  return aSig;
}

void expectSameSignature(const OffsetSignature& theRef, const OffsetSignature& theOther)
{
  ASSERT_TRUE(theRef.IsDone);
  ASSERT_TRUE(theOther.IsDone);
  EXPECT_EQ(theRef.Volume, theOther.Volume);
  EXPECT_EQ(theRef.Area, theOther.Area);
  EXPECT_EQ(theRef.NbFaces, theOther.NbFaces);
  EXPECT_EQ(theRef.NbEdges, theOther.NbEdges);
  EXPECT_EQ(theRef.NbVertices, theOther.NbVertices);
  ASSERT_EQ(theRef.FaceTypes.Size(), theOther.FaceTypes.Size());
  for (size_t anIdx = 0; anIdx < theRef.FaceTypes.Size(); ++anIdx)
  {
    EXPECT_EQ(theRef.FaceTypes.Value(anIdx), theOther.FaceTypes.Value(anIdx)) << "face " << anIdx;
    EXPECT_EQ(theRef.FaceAreas.Value(anIdx), theOther.FaceAreas.Value(anIdx)) << "face " << anIdx;
  }
}

void checkRepeatable(TopoDS_Shape (*theMake)(), const double theOffset)
{
  const OffsetSignature aFirst  = offsetByArc(theMake(), theOffset);
  const OffsetSignature aSecond = offsetByArc(theMake(), theOffset);
  ASSERT_TRUE(aFirst.IsDone);
  EXPECT_TRUE(aFirst.IsValid);
  // Exact comparison: repeated runs in one process must be bit-identical.
  expectSameSignature(aFirst, aSecond);
}

//==================================================================================================

void makeOffsetOfSingleEdge(const occ::handle<Geom_Curve>& theCurve,
                            const gp_Pln&                  thePlane,
                            const double                   theFirst,
                            const double                   theLast,
                            const bool                     theIsReversed,
                            const double                   theOffset,
                            TopoDS_Shape&                  theResult)
{
  BRepBuilderAPI_MakeEdge anEdgeMaker(theCurve, theFirst, theLast);
  ASSERT_TRUE(anEdgeMaker.IsDone());

  TopoDS_Edge anEdge = anEdgeMaker.Edge();
  if (theIsReversed)
  {
    anEdge.Reverse();
  }
  BRepBuilderAPI_MakeWire aWireMaker(anEdge);
  ASSERT_TRUE(aWireMaker.IsDone());
  BRepBuilderAPI_MakeFace aFaceMaker(thePlane, aWireMaker.Wire());
  ASSERT_TRUE(aFaceMaker.IsDone());

  BRepOffsetAPI_MakeOffset anOffsetMaker(aFaceMaker.Face(), GeomAbs_Arc, true);
  anOffsetMaker.Perform(theOffset);
  ASSERT_TRUE(anOffsetMaker.IsDone());
  theResult = anOffsetMaker.Shape();
  ASSERT_FALSE(theResult.IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(theResult).IsValid());
}
} // namespace

TEST(BRepOffset_AnalyseTest, ConstructionContinuityOfSplineFace)
{
  BRepBuilderAPI_MakeFace aFirstMaker(gp_Pln(gp::XOY()), 0.0, 1.0, -1.0, 0.0);
  ASSERT_TRUE(aFirstMaker.IsDone());
  const TopoDS_Face                            aFirstFace = aFirstMaker.Face();
  const std::array<std::pair<double, bool>, 3> aCases = {{{0.0, true}, {0.03, true}, {0.2, false}}};
  for (const auto& [anAngle, aTangentExpected] : aCases)
  {
    NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
    for (int anIndex = 1; anIndex <= 2; ++anIndex)
    {
      aPoles(anIndex, 1) = gp_Pnt(anIndex - 1.0, 0.0, 0.0);
      aPoles(anIndex, 2) = gp_Pnt(anIndex - 1.0, std::cos(anAngle), std::sin(anAngle));
    }
    const occ::handle<Geom_BezierSurface> aSurface = new Geom_BezierSurface(aPoles);
    BRepBuilderAPI_MakeFace               aSecondMaker(aSurface, Precision::Confusion());
    ASSERT_TRUE(aSecondMaker.IsDone());
    const TopoDS_Face     aSecondFace = aSecondMaker.Face();
    BRepBuilderAPI_Sewing aSewing(Precision::Confusion());
    aSewing.Add(aFirstFace);
    aSewing.Add(aSecondFace);
    aSewing.Perform();
    const TopoDS_Shape& aShell = aSewing.SewedShape();
    ASSERT_FALSE(aShell.IsNull());
    ASSERT_TRUE(BRepCheck_Analyzer(aShell).IsValid());

    for (const double aClassificationAngle : {1.0e-4, 0.01})
    {
      BRepOffset_Analyse anAnalysis(aShell, aClassificationAngle);
      ASSERT_TRUE(anAnalysis.IsDone());
      int aNbSharedEdges = 0;
      for (TopExp_Explorer anEdges(aShell, TopAbs_EDGE); anEdges.More(); anEdges.Next())
      {
        const TopoDS_Edge& anEdge = TopoDS::Edge(anEdges.Current());
        if (anAnalysis.Ancestors(anEdge).Size() != 2)
        {
          continue;
        }
        ++aNbSharedEdges;
        const NCollection_List<BRepOffset_Interval>& anIntervals = anAnalysis.Type(anEdge);
        ASSERT_EQ(anIntervals.Size(), 1);
        EXPECT_EQ(anIntervals.First().Type() == ChFiDS_Tangential, aTangentExpected);
      }
      EXPECT_EQ(aNbSharedEdges, 2);
    }
  }
}

//=================================================================================================
// Helper function to create a circular wire
//=================================================================================================

static TopoDS_Wire MakeCircularWire(const gp_Pnt& theCenter,
                                    const gp_Dir& theNormal,
                                    double        theRadius)
{
  gp_Ax2  anAxis(theCenter, theNormal);
  gp_Circ aCirc(anAxis, theRadius);

  BRepBuilderAPI_MakeEdge anEdgeMaker(aCirc);
  if (!anEdgeMaker.IsDone())
  {
    return TopoDS_Wire();
  }

  BRepBuilderAPI_MakeWire aWireMaker(anEdgeMaker.Edge());
  if (!aWireMaker.IsDone())
  {
    return TopoDS_Wire();
  }

  return aWireMaker.Wire();
}

//! Performs a planar circular-wire offset.
//! @param theDiameter circle diameter
//! @param theOffset signed offset distance
//! @return true if the offset operation completed successfully
static bool IsCircularWireOffsetDone(const double theDiameter, const double theOffset)
{
  const TopoDS_Wire aWire =
    MakeCircularWire(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0), theDiameter / 2.0);
  if (aWire.IsNull())
  {
    return false;
  }

  BRepOffsetAPI_MakeOffset anOffsetMaker;
  anOffsetMaker.Init(GeomAbs_Intersection);
  anOffsetMaker.AddWire(aWire);
  anOffsetMaker.Perform(theOffset);
  return anOffsetMaker.IsDone();
}

//=================================================================================================
// Helper function to create a rectangular wire
//=================================================================================================

static TopoDS_Wire MakeRectangularWire(const gp_Pnt& theCenter,
                                       const gp_Dir& theNormal,
                                       double        theWidth,
                                       double        theHeight)
{
  // Create rectangle centered at theCenter in a plane with theNormal
  gp_Ax2 anAxis(theCenter, theNormal);
  gp_Dir aXDir = anAxis.XDirection();
  gp_Dir aYDir = anAxis.YDirection();

  double aHalfW = theWidth / 2.0;
  double aHalfH = theHeight / 2.0;

  gp_Pnt aP1 = theCenter.Translated(gp_Vec(aXDir) * (-aHalfW) + gp_Vec(aYDir) * (-aHalfH));
  gp_Pnt aP2 = theCenter.Translated(gp_Vec(aXDir) * (aHalfW) + gp_Vec(aYDir) * (-aHalfH));
  gp_Pnt aP3 = theCenter.Translated(gp_Vec(aXDir) * (aHalfW) + gp_Vec(aYDir) * (aHalfH));
  gp_Pnt aP4 = theCenter.Translated(gp_Vec(aXDir) * (-aHalfW) + gp_Vec(aYDir) * (aHalfH));

  BRepBuilderAPI_MakeWire aWireMaker;
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aP1, aP2).Edge());
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aP2, aP3).Edge());
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aP3, aP4).Edge());
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aP4, aP1).Edge());

  if (!aWireMaker.IsDone())
  {
    return TopoDS_Wire();
  }

  return aWireMaker.Wire();
}

//=================================================================================================
// Test: Loft from circle to rectangle - thickness operation
// This test reproduces a regression introduced by commit 44be1230391
// where a "mixed connectivity" error is incorrectly reported for valid loft geometry.
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToRectangleLoft)
{
  // Create a circular wire at Z=0
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);
  double aRadius = 50.0;

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, aRadius);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  // Create a rectangular wire at Z=100
  gp_Pnt aRectCenter(0, 0, 100);
  double aWidth  = 80.0;
  double aHeight = 60.0;

  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, aWidth, aHeight);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  // Create loft (thru sections) from circle to rectangle
  BRepOffsetAPI_ThruSections aLoftMaker(true,   // isSolid
                                        false); // isRuled
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();
  ASSERT_FALSE(aLoftShape.IsNull()) << "Loft shape is null";

  // Verify loft shape is valid
  BRepCheck_Analyzer aChecker(aLoftShape);
  EXPECT_TRUE(aChecker.IsValid()) << "Loft shape is not valid";

  // Attempt thickness operation (this is where the regression occurs)
  double                         anOffset = 2.0;
  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   anOffset,
                                   1.0e-3, // tolerance
                                   BRepOffset_Skin,
                                   false, // intersection
                                   false, // selfInter
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // The operation should succeed - this is valid geometry
  // Regression: commit 44be1230391 causes this to fail with BRepOffset_MixedConnectivity
  EXPECT_TRUE(aThickMaker.IsDone())
    << "ThickSolid operation failed. This may be a regression from commit 44be1230391 "
    << "where CheckMixedContinuity incorrectly flags valid loft geometry as having "
    << "mixed connectivity.";

  if (aThickMaker.IsDone())
  {
    TopoDS_Shape aThickShape = aThickMaker.Shape();
    // Note: Shape may be null even if IsDone() is true in some edge cases
    if (!aThickShape.IsNull())
    {
      BRepCheck_Analyzer aThickChecker(aThickShape);
      EXPECT_TRUE(aThickChecker.IsValid()) << "Thick solid shape is not valid";
    }
  }
}

//=================================================================================================
// Test: Loft from circle to rectangle - thickness with intersection mode
// Intersection mode was specifically mentioned in the original bug report (0030055)
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToRectangleLoft_IntersectionMode)
{
  // Create a circular wire at Z=0
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);
  double aRadius = 50.0;

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, aRadius);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  // Create a rectangular wire at Z=100
  gp_Pnt aRectCenter(0, 0, 100);
  double aWidth  = 80.0;
  double aHeight = 60.0;

  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, aWidth, aHeight);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  // Create loft (thru sections) from circle to rectangle
  BRepOffsetAPI_ThruSections aLoftMaker(true,   // isSolid
                                        false); // isRuled
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();
  ASSERT_FALSE(aLoftShape.IsNull()) << "Loft shape is null";

  // Attempt thickness operation with intersection mode
  double                         anOffset = 2.0;
  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   anOffset,
                                   1.0e-3, // tolerance
                                   BRepOffset_Skin,
                                   true,  // intersection mode
                                   false, // selfInter
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // The operation should succeed - this is valid geometry
  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid operation with intersection mode failed. "
                                    << "This may be a regression from commit 44be1230391.";

  if (aThickMaker.IsDone())
  {
    TopoDS_Shape aThickShape = aThickMaker.Shape();
    // Note: Shape may be null even if IsDone() is true in some edge cases
    if (!aThickShape.IsNull())
    {
      BRepCheck_Analyzer aThickChecker(aThickShape);
      EXPECT_TRUE(aThickChecker.IsValid()) << "Thick solid shape is not valid";
    }
  }
}

//=================================================================================================
// Test: Simple box thickness - should always work (baseline test)
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_SimpleBox_Baseline)
{
  // Create a simple rectangular wire
  gp_Pnt aCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aWire = MakeRectangularWire(aCenter, aNormal, 100.0, 100.0);
  ASSERT_FALSE(aWire.IsNull()) << "Failed to create rectangular wire";

  // Extrude to make a box-like solid
  BRepOffsetAPI_ThruSections aLoftMaker(true, true);

  gp_Pnt      aTopCenter(0, 0, 50);
  TopoDS_Wire aTopWire = MakeRectangularWire(aTopCenter, aNormal, 100.0, 100.0);
  ASSERT_FALSE(aTopWire.IsNull()) << "Failed to create top wire";

  aLoftMaker.AddWire(aWire);
  aLoftMaker.AddWire(aTopWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create ruled solid";

  TopoDS_Shape aShape = aLoftMaker.Shape();

  // Thickness operation on ruled surface between two rectangles
  double                         anOffset = 2.0;
  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aShape,
                                   aFacesToRemove,
                                   anOffset,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on simple ruled solid failed";

  if (aThickMaker.IsDone())
  {
    TopoDS_Shape aThickShape = aThickMaker.Shape();
    EXPECT_FALSE(aThickShape.IsNull()) << "Thick solid shape is null";
  }
}

//=================================================================================================
// Helper function to create an elliptical wire
//=================================================================================================

static TopoDS_Wire MakeEllipticalWire(const gp_Pnt& theCenter,
                                      const gp_Dir& theNormal,
                                      double        theMajorRadius,
                                      double        theMinorRadius)
{
  gp_Ax2   anAxis(theCenter, theNormal);
  gp_Elips anEllipse(anAxis, theMajorRadius, theMinorRadius);

  BRepBuilderAPI_MakeEdge anEdgeMaker(anEllipse);
  if (!anEdgeMaker.IsDone())
  {
    return TopoDS_Wire();
  }

  BRepBuilderAPI_MakeWire aWireMaker(anEdgeMaker.Edge());
  if (!aWireMaker.IsDone())
  {
    return TopoDS_Wire();
  }

  return aWireMaker.Wire();
}

//=================================================================================================
// Helper function to create a polygonal wire (regular polygon)
//=================================================================================================

static TopoDS_Wire MakePolygonalWire(const gp_Pnt& theCenter,
                                     const gp_Dir& theNormal,
                                     double        theRadius,
                                     int           theNbSides)
{
  gp_Ax2 anAxis(theCenter, theNormal);
  gp_Dir aXDir = anAxis.XDirection();
  gp_Dir aYDir = anAxis.YDirection();

  BRepBuilderAPI_MakePolygon aPolygon;

  for (int i = 0; i <= theNbSides; ++i)
  {
    double anAngle = 2.0 * M_PI * i / theNbSides;
    gp_Pnt aPnt    = theCenter.Translated(gp_Vec(aXDir) * theRadius * cos(anAngle)
                                       + gp_Vec(aYDir) * theRadius * sin(anAngle));
    aPolygon.Add(aPnt);
  }

  aPolygon.Close();

  if (!aPolygon.IsDone())
  {
    return TopoDS_Wire();
  }

  return aPolygon.Wire();
}

//=================================================================================================
// Test: Loft from circle to ellipse - smooth transition, should work
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToEllipseLoft)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      anEllipseCenter(0, 0, 100);
  TopoDS_Wire anEllipseWire = MakeEllipticalWire(anEllipseCenter, aNormal, 60.0, 40.0);
  ASSERT_FALSE(anEllipseWire.IsNull()) << "Failed to create elliptical wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(anEllipseWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();
  ASSERT_FALSE(aLoftShape.IsNull()) << "Loft shape is null";

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // Circle to ellipse is a smooth transition - should work
  EXPECT_TRUE(aThickMaker.IsDone())
    << "ThickSolid on circle-to-ellipse loft failed. "
    << "This is a smooth transition and should not trigger mixed connectivity.";
}

//=================================================================================================
// Test: Loft from circle to hexagon - sharp corners transition
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToHexagonLoft)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      aHexCenter(0, 0, 100);
  TopoDS_Wire aHexWire = MakePolygonalWire(aHexCenter, aNormal, 50.0, 6);
  ASSERT_FALSE(aHexWire.IsNull()) << "Failed to create hexagonal wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aHexWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();
  ASSERT_FALSE(aLoftShape.IsNull()) << "Loft shape is null";

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // Circle to hexagon creates transitional geometry
  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on circle-to-hexagon loft failed. "
                                    << "This may be affected by the mixed connectivity regression.";
}

//=================================================================================================
// Test: Loft from circle to square - 4 corners, most problematic case
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToSquareLoft)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      aSquareCenter(0, 0, 100);
  TopoDS_Wire aSquareWire = MakeRectangularWire(aSquareCenter, aNormal, 80.0, 80.0);
  ASSERT_FALSE(aSquareWire.IsNull()) << "Failed to create square wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aSquareWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();
  ASSERT_FALSE(aLoftShape.IsNull()) << "Loft shape is null";

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // Circle to square is similar to circle to rectangle
  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on circle-to-square loft failed. "
                                    << "This is a regression from commit 44be1230391.";
}

//=================================================================================================
// Test: Loft from ellipse to rectangle - both have different aspect ratios
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_EllipseToRectangleLoft)
{
  gp_Dir aNormal(0, 0, 1);

  gp_Pnt      anEllipseCenter(0, 0, 0);
  TopoDS_Wire anEllipseWire = MakeEllipticalWire(anEllipseCenter, aNormal, 60.0, 30.0);
  ASSERT_FALSE(anEllipseWire.IsNull()) << "Failed to create elliptical wire";

  gp_Pnt      aRectCenter(0, 0, 100);
  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, 100.0, 50.0);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(anEllipseWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();
  ASSERT_FALSE(aLoftShape.IsNull()) << "Loft shape is null";

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on ellipse-to-rectangle loft failed. "
                                    << "This may be affected by the mixed connectivity regression.";
}

//=================================================================================================
// Test: Loft with three sections - circle, ellipse, rectangle
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_ThreeSectionLoft)
{
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(gp_Pnt(0, 0, 0), aNormal, 40.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  TopoDS_Wire anEllipseWire = MakeEllipticalWire(gp_Pnt(0, 0, 50), aNormal, 50.0, 35.0);
  ASSERT_FALSE(anEllipseWire.IsNull()) << "Failed to create elliptical wire";

  TopoDS_Wire aRectWire = MakeRectangularWire(gp_Pnt(0, 0, 100), aNormal, 80.0, 60.0);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(anEllipseWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();
  ASSERT_FALSE(aLoftShape.IsNull()) << "Loft shape is null";

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  EXPECT_TRUE(aThickMaker.IsDone())
    << "ThickSolid on three-section loft failed. "
    << "Complex multi-section lofts are prone to mixed connectivity issues.";
}

//=================================================================================================
// Test: Ruled loft from circle to rectangle (should be less problematic)
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToRectangleLoft_Ruled)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      aRectCenter(0, 0, 100);
  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, 80.0, 60.0);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  // Use ruled mode (isRuled = true)
  BRepOffsetAPI_ThruSections aLoftMaker(true, true);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create ruled loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();
  ASSERT_FALSE(aLoftShape.IsNull()) << "Loft shape is null";

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // Ruled lofts produce different surface types and may behave differently
  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on ruled circle-to-rectangle loft failed.";
}

//=================================================================================================
// Test: Small offset value - edge case for tolerance
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToRectangleLoft_SmallOffset)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      aRectCenter(0, 0, 100);
  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, 80.0, 60.0);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();

  // Try with a very small offset
  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   0.5, // small offset
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  EXPECT_TRUE(aThickMaker.IsDone())
    << "ThickSolid with small offset failed on circle-to-rectangle loft.";
}

//=================================================================================================
// Test: Large offset value - stress test
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToRectangleLoft_LargeOffset)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      aRectCenter(0, 0, 100);
  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, 80.0, 60.0);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();

  // Try with a larger offset
  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   10.0, // large offset
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  EXPECT_TRUE(aThickMaker.IsDone())
    << "ThickSolid with large offset failed on circle-to-rectangle loft.";
}

//=================================================================================================
// Test: Negative offset (inward thickness)
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToRectangleLoft_NegativeOffset)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      aRectCenter(0, 0, 100);
  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, 80.0, 60.0);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();

  // Try with negative offset (inward)
  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   -2.0, // negative offset
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  EXPECT_TRUE(aThickMaker.IsDone())
    << "ThickSolid with negative offset failed on circle-to-rectangle loft.";
}

//=================================================================================================
// Test: Cylinder thickness - baseline for analytic surfaces (should always work)
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_Cylinder_Baseline)
{
  BRepPrimAPI_MakeCylinder aCylMaker(50.0, 100.0);
  TopoDS_Shape             aCylinder = aCylMaker.Shape();
  ASSERT_FALSE(aCylinder.IsNull()) << "Failed to create cylinder";

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aCylinder,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // Analytic surfaces should always work
  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on cylinder failed - this is unexpected.";

  if (aThickMaker.IsDone())
  {
    BRepCheck_Analyzer aChecker(aThickMaker.Shape());
    EXPECT_TRUE(aChecker.IsValid()) << "Thick cylinder is not valid";
  }
}

//=================================================================================================
// Test: Sphere thickness - baseline for analytic surfaces
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_Sphere_Baseline)
{
  BRepPrimAPI_MakeSphere aSphereMaker(50.0);
  TopoDS_Shape           aSphere = aSphereMaker.Shape();
  ASSERT_FALSE(aSphere.IsNull()) << "Failed to create sphere";

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aSphere,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on sphere failed - this is unexpected.";

  if (aThickMaker.IsDone())
  {
    BRepCheck_Analyzer aChecker(aThickMaker.Shape());
    EXPECT_TRUE(aChecker.IsValid()) << "Thick sphere is not valid";
  }
}

//=================================================================================================
// Test: Fused box and cylinder - mixed analytic surfaces
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_FusedBoxCylinder)
{
  BRepPrimAPI_MakeBox aBoxMaker(100.0, 100.0, 50.0);
  TopoDS_Shape        aBox = aBoxMaker.Shape();
  ASSERT_FALSE(aBox.IsNull()) << "Failed to create box";

  BRepPrimAPI_MakeCylinder aCylMaker(gp_Ax2(gp_Pnt(50, 50, 50), gp_Dir(0, 0, 1)), 30.0, 50.0);
  TopoDS_Shape             aCyl = aCylMaker.Shape();
  ASSERT_FALSE(aCyl.IsNull()) << "Failed to create cylinder";

  BRepAlgoAPI_Fuse aFuser(aBox, aCyl);
  ASSERT_TRUE(aFuser.IsDone()) << "Failed to fuse shapes";

  TopoDS_Shape aFusedShape = aFuser.Shape();

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aFusedShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // Fused analytic surfaces should work
  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on fused box+cylinder failed.";
}

//=================================================================================================
// Test: Very thin loft (small height) - edge case
// This tests that the algorithm doesn't crash on very thin lofts where edges may not
// have valid PCurves on all faces.
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToRectangle_ThinLoft)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  // Very small height - tests edge case behavior
  gp_Pnt      aRectCenter(0, 0, 10);
  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, 80.0, 60.0);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create thin loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  // The operation may or may not succeed on very thin geometry,
  // but it must not crash
  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   1.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // We don't require IsDone() to be true for very thin lofts,
  // but the algorithm must not crash. Shape validity is not guaranteed
  // for extreme edge cases like very thin geometry.
  // The primary goal of this test is to verify no crash occurs.
  (void)aThickMaker.IsDone(); // Suppress unused warning
}

//=================================================================================================
// Test: Tall loft (large height) - edge case
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToRectangle_TallLoft)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  // Very large height
  gp_Pnt      aRectCenter(0, 0, 500);
  TopoDS_Wire aRectWire = MakeRectangularWire(aRectCenter, aNormal, 80.0, 60.0);
  ASSERT_FALSE(aRectWire.IsNull()) << "Failed to create rectangular wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aRectWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create tall loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on tall circle-to-rectangle loft failed.";
}

//=================================================================================================
// Test: Circle to triangle - most extreme corner case (3 corners)
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToTriangleLoft)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      aTriCenter(0, 0, 100);
  TopoDS_Wire aTriWire = MakePolygonalWire(aTriCenter, aNormal, 60.0, 3);
  ASSERT_FALSE(aTriWire.IsNull()) << "Failed to create triangular wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(aTriWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // Triangle has sharp 60-degree corners
  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on circle-to-triangle loft failed. "
                                    << "Triangle corners create extreme curvature transitions.";
}

//=================================================================================================
// Test: Circle to octagon - many corners but more gradual
//=================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolid_CircleToOctagonLoft)
{
  gp_Pnt aCircleCenter(0, 0, 0);
  gp_Dir aNormal(0, 0, 1);

  TopoDS_Wire aCircleWire = MakeCircularWire(aCircleCenter, aNormal, 50.0);
  ASSERT_FALSE(aCircleWire.IsNull()) << "Failed to create circular wire";

  gp_Pnt      anOctCenter(0, 0, 100);
  TopoDS_Wire anOctWire = MakePolygonalWire(anOctCenter, aNormal, 55.0, 8);
  ASSERT_FALSE(anOctWire.IsNull()) << "Failed to create octagonal wire";

  BRepOffsetAPI_ThruSections aLoftMaker(true, false);
  aLoftMaker.AddWire(aCircleWire);
  aLoftMaker.AddWire(anOctWire);
  aLoftMaker.Build();

  ASSERT_TRUE(aLoftMaker.IsDone()) << "Failed to create loft";

  TopoDS_Shape aLoftShape = aLoftMaker.Shape();

  NCollection_List<TopoDS_Shape> aFacesToRemove;
  BRepOffsetAPI_MakeThickSolid   aThickMaker;

  aThickMaker.MakeThickSolidByJoin(aLoftShape,
                                   aFacesToRemove,
                                   2.0,
                                   1.0e-3,
                                   BRepOffset_Skin,
                                   false,
                                   false,
                                   GeomAbs_Intersection);
  aThickMaker.Build();

  // Octagon is closer to a circle, corners are less sharp
  EXPECT_TRUE(aThickMaker.IsDone()) << "ThickSolid on circle-to-octagon loft failed.";
}

TEST(BRepOffset_MakeOffsetTest, NegativeTaperOffsetOnSmallCircularWire)
{
  constexpr double aPadLength    = 3.0;
  constexpr double aTaperDegrees = -1.0;
  const double     anOffset      = std::tan(aTaperDegrees * M_PI / 180.0) * aPadLength;

  bool isDone = false;
  ASSERT_NO_THROW(isDone = IsCircularWireOffsetDone(2.0, anOffset));
  EXPECT_TRUE(isDone);
}

TEST(BRepOffset_MakeOffsetTest, NegativeTaperOffsetAboveSmallCircleBoundary)
{
  constexpr double aPadLength    = 3.0;
  constexpr double aTaperDegrees = -1.0;
  const double     anOffset      = std::tan(aTaperDegrees * M_PI / 180.0) * aPadLength;

  bool isDone = false;
  ASSERT_NO_THROW(isDone = IsCircularWireOffsetDone(2.01, anOffset));
  EXPECT_TRUE(isDone);
}

TEST(BRepOffset_MakeOffsetTest, NegativeTaperOffsetBelowSmallCircleBoundary)
{
  constexpr double aPadLength    = 3.0;
  constexpr double aTaperDegrees = -1.0;
  const double     anOffset      = std::tan(aTaperDegrees * M_PI / 180.0) * aPadLength;

  bool isDone = false;
  ASSERT_NO_THROW(isDone = IsCircularWireOffsetDone(1.0, anOffset));
  EXPECT_TRUE(isDone);
}

TEST(BRepOffset_MakeOffsetTest, PositiveOffsetOnSmallCircularWire)
{
  bool isDone = false;
  ASSERT_NO_THROW(isDone = IsCircularWireOffsetDone(2.0, 0.05));
  EXPECT_TRUE(isDone);
}

TEST(BRepOffset_MakeOffsetTest, CollapsedCircularWireOffsetIsNotDone)
{
  bool isDone = true;
  ASSERT_NO_THROW(isDone = IsCircularWireOffsetDone(2.0, -1.0));
  EXPECT_FALSE(isDone);
}

TEST(BRepOffset_MakeOffsetTest, PerformByJoin_NotchedBoxArc_RepeatableResult)
{
  checkRepeatable(makeNotchedBox, 2.0);
}

TEST(BRepOffset_MakeOffsetTest, PerformByJoin_NotchedBoxArcInward_RepeatableResult)
{
  checkRepeatable(makeNotchedBox, -1.0);
}

TEST(BRepOffset_MakeOffsetTest, PerformByJoin_BoxWithHoleArc_RepeatableResult)
{
  checkRepeatable(makeBoxWithHole, 2.0);
}

TEST(BRepOffset_MakeOffsetTest, PerformByJoin_BoxArc_MatchesSteinerVolume)
{
  constexpr double THE_A = 20.0, THE_B = 30.0, THE_C = 40.0, THE_D = 3.0;
  checkRepeatable(makeBox, THE_D);
  const OffsetSignature aSig = offsetByArc(makeBox(), THE_D);
  ASSERT_TRUE(aSig.IsDone);
  EXPECT_TRUE(aSig.IsValid);

  // Box with rounded edges and spherical corners.
  const double aVolume =
    THE_A * THE_B * THE_C + 2.0 * (THE_A * THE_B + THE_B * THE_C + THE_C * THE_A) * THE_D
    + M_PI * (THE_A + THE_B + THE_C) * THE_D * THE_D + 4.0 / 3.0 * M_PI * THE_D * THE_D * THE_D;
  EXPECT_NEAR(aSig.Volume, aVolume, Precision::Confusion() * aVolume);
}

TEST(BRepOffset_MakeOffsetTest, ThickSolidDoesNotReportOpenShellsAsSuccess)
{
  const occ::handle<Geom_Ellipse> anEllipse = new Geom_Ellipse(gp_Ax2(), 15.0, 10.0);
  gp_Trsf                         aRotation;
  aRotation.SetRotation(gp_Ax1(gp::Origin(), gp::DX()), M_PI / 2.0);
  anEllipse->Transform(aRotation);
  BRepBuilderAPI_MakeEdge anEdge(anEllipse, 0.0, M_PI / 2.0);
  ASSERT_TRUE(anEdge.IsDone());
  BRepBuilderAPI_MakePolygon aPolygon(gp_Pnt(0.0, 0.0, 10.0),
                                      gp_Pnt(0.0, 0.0, -10.0),
                                      gp_Pnt(25.0, 0.0, -10.0),
                                      gp_Pnt(15.0, 0.0, 0.0));
  ASSERT_TRUE(aPolygon.IsDone());
  BRepBuilderAPI_MakeWire aWire(anEdge.Edge());
  aWire.Add(aPolygon.Wire());
  ASSERT_TRUE(aWire.IsDone());
  BRepBuilderAPI_MakeFace aFace(aWire.Wire(), true);
  ASSERT_TRUE(aFace.IsDone());
  BRepPrimAPI_MakeRevol aRevolution(aFace.Face(), gp_Ax1(gp::Origin(), gp::DZ()), M_PI / 2.0);
  ASSERT_TRUE(aRevolution.IsDone());
  ASSERT_TRUE(BRepCheck_Analyzer(aRevolution.Shape()).IsValid());

  BRepOffset_MakeOffset anOffset;
  anOffset.Initialize(aRevolution.Shape(),
                      1.0,
                      1.0e-7,
                      BRepOffset_Skin,
                      true,
                      false,
                      GeomAbs_Intersection);
  anOffset.AddFace(TopoDS::Face(aRevolution.FirstShape()));
  anOffset.AddFace(TopoDS::Face(aRevolution.LastShape()));
  anOffset.MakeThickSolid();
  if (anOffset.IsDone())
  {
    EXPECT_TRUE(BRepCheck_Analyzer(anOffset.Shape()).IsValid());
  }
  else
  {
    EXPECT_NE(anOffset.Error(), BRepOffset_NoError);
  }
}

TEST(BRepOffset_MakeOffsetTest, ThickSolidWithDegeneratePoleEdges)
{
  BRepPrimAPI_MakeSphere aSphere(5.0, -M_PI / 2.0, 40.0 * M_PI / 180.0, 2.0 * M_PI);
  const TopoDS_Shape     aShape = aSphere.Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aShape).IsValid());

  BRepOffset_MakeOffset anOffset;
  anOffset.Initialize(aShape, -1.0, 1.0e-7, BRepOffset_Skin, false, false, GeomAbs_Arc);
  size_t aRemovedFaces = 0;
  for (TopExp_Explorer anExp(aShape, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face aFace = TopoDS::Face(anExp.Current());
    if (BRepAdaptor_Surface(aFace).GetType() == GeomAbs_Plane)
    {
      anOffset.AddFace(aFace);
      ++aRemovedFaces;
    }
  }
  ASSERT_EQ(aRemovedFaces, 1u);
  anOffset.MakeThickSolid();
  ASSERT_TRUE(anOffset.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(anOffset.Shape()).IsValid());
}

//==================================================================================================

namespace
{
// A 57.5 x 40 x 27.5 block with two blind holes of diameter 1.5, 40 deep, floors at x = 11.25.
TopoDS_Shape makeDrilledBlock()
{
  TopoDS_Shape aBlock = BRepPrimAPI_MakeBox(gp_Pnt(-28.75, -20.0, 0.0), 57.5, 40.0, 27.5).Shape();
  for (const gp_Pnt& aHole : {gp_Pnt(0.0, 5.0, 16.25), gp_Pnt(0.0, 10.0, 21.25)})
  {
    const gp_Ax2 anAxis(gp_Pnt(-28.75, aHole.Y(), aHole.Z()), gp::DX());
    aBlock = BRepAlgoAPI_Cut(aBlock, BRepPrimAPI_MakeCylinder(anAxis, 0.75, 40.0).Shape()).Shape();
  }
  return aBlock;
}

// Thickens copies of the drilled block removing the faces whose centre of mass is in theCentres.
void checkThickSolidOfCopies(const std::vector<gp_Pnt>& theCentres, const double theVolume)
{
  const TopoDS_Shape aBlock = makeDrilledBlock();
  // A fresh copy gives the shapes other addresses, so a hash order dependence shows.
  for (int aCopy = 0; aCopy < 20; ++aCopy)
  {
    const TopoDS_Shape             aShape = BRepBuilderAPI_Copy(aBlock, false).Shape();
    NCollection_List<TopoDS_Shape> aRemoved;
    for (TopExp_Explorer anExp(aShape, TopAbs_FACE); anExp.More(); anExp.Next())
    {
      GProp_GProps aProps;
      BRepGProp::SurfaceProperties(anExp.Current(), aProps);
      for (const gp_Pnt& aCentre : theCentres)
      {
        if (aProps.CentreOfMass().Distance(aCentre) < 1.0e-3)
        {
          aRemoved.Append(anExp.Current());
          break;
        }
      }
    }
    ASSERT_EQ(aRemoved.Size(), static_cast<int>(theCentres.size()));
    BRepOffsetAPI_MakeThickSolid aMaker;
    aMaker.MakeThickSolidByJoin(aShape,
                                aRemoved,
                                -1.95,
                                1.0e-3,
                                BRepOffset_Skin,
                                false,
                                false,
                                GeomAbs_Arc);
    ASSERT_TRUE(aMaker.IsDone()) << "copy " << aCopy;
    EXPECT_TRUE(BRepCheck_Analyzer(aMaker.Shape()).IsValid()) << "copy " << aCopy;
    GProp_GProps aVolume;
    BRepGProp::VolumeProperties(aMaker.Shape(), aVolume);
    // The sign matters: an inside-out solid is valid and has a negative volume.
    EXPECT_NEAR(aVolume.Mass(), theVolume, 0.01) << "copy " << aCopy;
  }
}
} // namespace

//==================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolidArcRemovingBlindHoleFloorIsValid)
{
  // A cap extended beyond its boundary by the offset faces.
  checkThickSolidOfCopies({gp_Pnt(11.25, 10.0, 21.25)}, 19219.48);
}

//==================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolidArcRemovingTwoBlindHoleFloorsIsValid)
{
  // Two caps, both extended beyond their boundary by the offset faces.
  checkThickSolidOfCopies({gp_Pnt(11.25, 5.0, 16.25), gp_Pnt(11.25, 10.0, 21.25)}, 19186.43);
}

//==================================================================================================

TEST(BRepOffset_MakeOffsetTest, ThickSolidArcRemovingBlindHoleFloorsAndTopIsOutside)
{
  // Caps trimmed inside their face (top) and extended beyond it (floors) in one shell.
  checkThickSolidOfCopies(
    {gp_Pnt(11.25, 5.0, 16.25), gp_Pnt(11.25, 10.0, 21.25), gp_Pnt(0.0, 0.0, 27.5)},
    15413.26);
}

//==================================================================================================

TEST(BRepOffset_MakeOffsetTest, ArcOffset_SplitSplineConeKeepsSeamAtFirstFace)
{
  // Each construction has independent topology and may have a different hash traversal order.
  for (const double anAngle : {0.0, 0.5})
  {
    for (int aTrial = 0; aTrial < 8; ++aTrial)
    {
      SCOPED_TRACE(::testing::Message() << "angle " << anAngle << ", trial " << aTrial);
      NCollection_Array1<gp_Pnt> aPoles(1, 4);
      for (size_t anIndex = 0; anIndex < aPoles.Size(); ++anIndex)
      {
        const double aFraction   = static_cast<double>(anIndex) / 3.0;
        aPoles.ChangeAt(anIndex) = gp_Pnt(50.0 * aFraction, 0.0, 80.0 * (1.0 - aFraction));
      }
      NCollection_Array1<double> aKnots(1, 2);
      aKnots.ChangeAt(0) = 0.0;
      aKnots.ChangeAt(1) = 1.0;
      NCollection_Array1<int> aMultiplicities(1, 2);
      aMultiplicities.Init(4);
      const occ::handle<Geom_BSplineCurve> aMeridian =
        new Geom_BSplineCurve(aPoles, aKnots, aMultiplicities, 3);
      const occ::handle<Geom_SurfaceOfRevolution> aSurface =
        new Geom_SurfaceOfRevolution(aMeridian, gp::OZ());
      BRepBuilderAPI_MakeFace aFirstFace(aSurface,
                                         anAngle,
                                         anAngle + M_PI,
                                         0.0,
                                         1.0,
                                         Precision::Confusion());
      BRepBuilderAPI_MakeFace aSecondFace(aSurface,
                                          anAngle + M_PI,
                                          anAngle + 2.0 * M_PI,
                                          0.0,
                                          1.0,
                                          Precision::Confusion());
      ASSERT_TRUE(aFirstFace.IsDone());
      ASSERT_TRUE(aSecondFace.IsDone());
      BRepBuilderAPI_Sewing aSewing;
      aSewing.Add(aFirstFace.Face());
      aSewing.Add(aSecondFace.Face());
      aSewing.Perform();
      const TopoDS_Shape& aCone = aSewing.SewedShape();
      ASSERT_FALSE(aCone.IsNull());
      ASSERT_TRUE(BRepCheck_Analyzer(aCone).IsValid());

      BRepOffset_MakeOffset anOffset(aCone, 5.0, Precision::Confusion());
      ASSERT_TRUE(anOffset.IsDone());
      ASSERT_EQ(anOffset.Error(), BRepOffset_NoError);
      const TopoDS_Shape& aResult = anOffset.Shape();
      ASSERT_FALSE(aResult.IsNull());
      EXPECT_TRUE(BRepCheck_Analyzer(aResult, true, false, true).IsValid());
      int aNbSpheres = 0;
      int aNbFaces   = 0;
      for (TopExp_Explorer anExp(aResult, TopAbs_FACE); anExp.More(); anExp.Next())
      {
        ++aNbFaces;
        const BRepAdaptor_Surface aResultSurface(TopoDS::Face(anExp.Current()));
        if (aResultSurface.GetType() != GeomAbs_Sphere)
        {
          continue;
        }
        ++aNbSpheres;
        const gp_Sphere aSphere    = aResultSurface.Sphere();
        const gp_Dir&   aDirection = aSphere.Position().XDirection();
        EXPECT_NEAR(aDirection.X(), -std::cos(anAngle), Precision::Angular());
        EXPECT_NEAR(aDirection.Y(), -std::sin(anAngle), Precision::Angular());
        EXPECT_NEAR(aDirection.Z(), 0.0, Precision::Angular());
        EXPECT_NEAR(aSphere.Radius(), 5.0, Precision::Confusion());
        EXPECT_NEAR(aSphere.Location().Distance(gp_Pnt(0.0, 0.0, 80.0)),
                    0.0,
                    Precision::Confusion());
      }
      EXPECT_EQ(aNbSpheres, 1);
      EXPECT_EQ(aNbFaces, 3);
    }
  }
}

//==================================================================================================

TEST(BRepOffset_MakeOffsetTest, CircularOffset_UsesRequestedSide)
{
  constexpr double               anArcFirst    = 1.2 * M_PI;
  constexpr double               anArcLast     = 1.8 * M_PI;
  constexpr double               aSourceRadius = 30.0;
  const occ::handle<Geom_Circle> aCurve =
    new Geom_Circle(gp_Ax2(gp::Origin(), gp::DZ()), aSourceRadius);

  for (const bool isPlaneReversed : {false, true})
  {
    const gp_Pln aPlane(gp::Origin(), isPlaneReversed ? gp::DZ().Reversed() : gp::DZ());
    for (const bool isArc : {true, false})
    {
      const double aFirst = isArc ? anArcFirst : aCurve->FirstParameter();
      const double aLast  = isArc ? anArcLast : aCurve->LastParameter();
      for (const bool isEdgeReversed : {false, true})
      {
        for (const double anOffset : {14.0, -14.0})
        {
          SCOPED_TRACE(::testing::Message()
                       << "plane reversed " << isPlaneReversed << ", arc " << isArc
                       << ", edge reversed " << isEdgeReversed << ", offset " << anOffset);
          TopoDS_Shape aResult;
          ASSERT_NO_FATAL_FAILURE(makeOffsetOfSingleEdge(aCurve,
                                                         aPlane,
                                                         aFirst,
                                                         aLast,
                                                         isEdgeReversed,
                                                         anOffset,
                                                         aResult));
          TopExp_Explorer anExplorer(aResult, TopAbs_EDGE);
          ASSERT_TRUE(anExplorer.More());
          const TopoDS_Edge aResultEdge = TopoDS::Edge(anExplorer.Current());
          anExplorer.Next();
          EXPECT_FALSE(anExplorer.More());
          const BRepAdaptor_Curve aResultCurve(aResultEdge);
          ASSERT_EQ(aResultCurve.GetType(), GeomAbs_Circle);

          const double aRadiusChange =
            isArc && (isPlaneReversed != isEdgeReversed) ? -anOffset : anOffset;
          const gp_Circ aResultCircle = aResultCurve.Circle();
          EXPECT_NEAR(aResultCircle.Radius(),
                      aSourceRadius + aRadiusChange,
                      Precision::Confusion());
          EXPECT_LE(aResultCircle.Location().Distance(gp::Origin()), Precision::Confusion());
          EXPECT_NEAR(aResultCurve.LastParameter() - aResultCurve.FirstParameter(),
                      aLast - aFirst,
                      Precision::PConfusion());
          EXPECT_EQ(BRep_Tool::IsClosed(aResultEdge), !isArc);
        }
      }
    }
  }
}

TEST(BRepOffset_MakeOffsetTest, EllipticOffset_UsesRequestedSide)
{
  constexpr double                anArcFirst = 1.2 * M_PI;
  constexpr double                anArcLast  = 1.8 * M_PI;
  const occ::handle<Geom_Ellipse> aCurve =
    new Geom_Ellipse(gp_Ax2(gp::Origin(), gp::DZ()), 40.0, 30.0);
  const gp_Pln aPlane(gp::XOY());
  for (const bool isArc : {true, false})
  {
    const double aFirst = isArc ? anArcFirst : aCurve->FirstParameter();
    const double aLast  = isArc ? anArcLast : aCurve->LastParameter();
    for (const bool isEdgeReversed : {false, true})
    {
      for (const double anOffset : {14.0, -14.0})
      {
        SCOPED_TRACE(::testing::Message() << "arc " << isArc << ", edge reversed " << isEdgeReversed
                                          << ", offset " << anOffset);
        TopoDS_Shape aResult;
        ASSERT_NO_FATAL_FAILURE(
          makeOffsetOfSingleEdge(aCurve, aPlane, aFirst, aLast, isEdgeReversed, anOffset, aResult));
        const bool   isOutward = (anOffset > 0.0) != (isArc && isEdgeReversed);
        const double anExpectedLength =
          isArc ? (isOutward ? 93.539 : 48.6671) : (isOutward ? 309.0 : 133.07);
        GProp_GProps aProperties;
        BRepGProp::LinearProperties(aResult, aProperties);
        EXPECT_NEAR(aProperties.Mass(), anExpectedLength, 0.001);
      }
    }
  }
}

TEST(BRepOffsetTest, Surface_OffsetOfOffsetSurface_AddsDistancesOnOneBasis)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 4, 1, 4);
  for (int aRow = 1; aRow <= 4; ++aRow)
  {
    for (int aColumn = 1; aColumn <= 4; ++aColumn)
    {
      const bool isInner = aRow > 1 && aRow < 4 && aColumn > 1 && aColumn < 4;
      aPoles.SetValue(aRow, aColumn, gp_Pnt(10. * aRow, 10. * aColumn, isInner ? 6. : 0.));
    }
  }
  const occ::handle<Geom_Surface> aBasis  = new Geom_BezierSurface(aPoles);
  const double                    aFirst  = 0.3;
  const double                    aSecond = 0.2;
  const occ::handle<Geom_Surface> aStart  = new Geom_OffsetSurface(aBasis, aFirst);

  BRepOffset_Status               aStatus = BRepOffset_Good;
  const occ::handle<Geom_Surface> aResult = BRepOffset::Surface(aStart, aSecond, aStatus);

  const occ::handle<Geom_OffsetSurface> anOffset = occ::down_cast<Geom_OffsetSurface>(aResult);
  ASSERT_FALSE(anOffset.IsNull());
  // Offset surface owns copy of its basis.
  EXPECT_FALSE(occ::down_cast<Geom_BezierSurface>(anOffset->BasisSurface()).IsNull());
  EXPECT_DOUBLE_EQ(anOffset->Offset(), aFirst + aSecond);

  // Same points as offset of offset surface.
  const Geom_OffsetSurface aNested(aStart, aSecond);
  for (const double aU : {0., 0.25, 0.6, 1.})
  {
    for (const double aV : {0., 0.4, 0.75, 1.})
    {
      EXPECT_LT(aResult->EvalD0(aU, aV).Distance(aNested.EvalD0(aU, aV)), 1.e-12);
    }
  }

  // Opposite distance gives basis back.
  const occ::handle<Geom_Surface> aBack = BRepOffset::Surface(aStart, -aFirst, aStatus);
  ASSERT_FALSE(occ::down_cast<Geom_BezierSurface>(aBack).IsNull());
  EXPECT_LT(aBack->EvalD0(0.3, 0.7).Distance(aBasis->EvalD0(0.3, 0.7)), 1.e-15);
}
