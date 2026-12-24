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

#include <BRep_Builder.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <gp.hxx>
#include <gp_Dir.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <ShapeBuild_ReShape.hxx>
#include <ShapeExtend_Status.hxx>
#include <ShapeFix_Face.hxx>
#include <ShapeFix_Shape.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepLib_MakeWire.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_Plane.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <ShapeFix_Wire.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <GeomAPI.hxx>
#include <gp_Ax3.hxx>
#include <NCollection_HArray1.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS_Wire.hxx>

#include <BRep_Tool.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <BRepTools.hxx>
#include <GProp_GProps.hxx>
#include <BRepGProp.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom2d_Line.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <Geom_Curve.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <ShapeAnalysis.hxx>
#include <Standard_Real.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Vec2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

//==================================================================================================

TEST(ShapeFix_WireTest, RejectedLoopRemovalPreservesPCurve)
{
  const gp_Pnt2d aPoints[] = {{0.0, 0.0}, {2.0, 2.0}, {-1.0, 2.0}, {1.0, 0.0}};
  const double   aKnots[]  = {0.0, 1.0};
  const int      aMults[]  = {4, 4};
  const occ::handle<Geom2d_BSplineCurve> aPCurve =
    new Geom2d_BSplineCurve(NCollection_Array1<gp_Pnt2d>(aPoints[0], 1, 4),
                            NCollection_Array1<double>(aKnots[0], 1, 2),
                            NCollection_Array1<int>(aMults[0], 1, 2),
                            3);
  const gp_Pln      aPlane(gp::XOY());
  const TopoDS_Face aFace  = BRepBuilderAPI_MakeFace(aPlane);
  const TopoDS_Edge anEdge = BRepBuilderAPI_MakeEdge(GeomAPI::To3d(aPCurve, aPlane));
  BRep_Builder      aBuilder;
  aBuilder.UpdateEdge(anEdge, aPCurve, aFace, Precision::Confusion());
  aBuilder.Range(anEdge, aFace, 0.0, 0.98);
  aBuilder.SameRange(anEdge, false);
  aBuilder.SameParameter(anEdge, false);
  ShapeFix_Wire aFix(BRepBuilderAPI_MakeWire(anEdge).Wire(), aFace, Precision::Confusion());
  aFix.ModifyRemoveLoopMode() = -1;
  aFix.SetMaxTolerance(0.01);
  EXPECT_FALSE(aFix.FixSelfIntersection());
  EXPECT_TRUE(aFix.StatusSelfIntersection(ShapeExtend_FAIL2));
  double aFirst, aLast;
  EXPECT_EQ(BRep_Tool::CurveOnSurface(anEdge, aFace, aFirst, aLast), aPCurve);
  EXPECT_EQ(aFirst, 0.0);
  EXPECT_EQ(aLast, 0.98);

  aBuilder.Range(anEdge, aFace, 0.0, 1.0);
  aBuilder.SameRange(anEdge, true);
  ASSERT_TRUE(aFix.FixSelfIntersection());
  EXPECT_TRUE(aFix.StatusSelfIntersection(ShapeExtend_DONE4));
  EXPECT_NE(BRep_Tool::CurveOnSurface(anEdge, aFace, aFirst, aLast), aPCurve);

  // The working plane can supply an implicit projection while another face owns a pcurve.
  const occ::handle<Geom_Curve> aSpaceCurve  = GeomAPI::To3d(aPCurve, aPlane);
  const TopoDS_Edge             aSharedEdge  = BRepBuilderAPI_MakeEdge(aSpaceCurve);
  const occ::handle<Geom_Plane> anOtherPlane = new Geom_Plane(aPlane);
  aBuilder.UpdateEdge(aSharedEdge,
                      aPCurve,
                      anOtherPlane,
                      TopLoc_Location(),
                      Precision::Confusion());
  ShapeFix_Wire aSharedFix(BRepBuilderAPI_MakeWire(aSharedEdge).Wire(),
                           aFace,
                           Precision::Confusion());
  aSharedFix.SetMaxTolerance(0.01);
  EXPECT_FALSE(aSharedFix.FixSelfIntersection());
  EXPECT_TRUE(aSharedFix.StatusSelfIntersection(ShapeExtend_FAIL2));
  EXPECT_EQ(BRep_Tool::Curve(aSharedEdge, aFirst, aLast), aSpaceCurve);
}

namespace
{
//! Creates a bounded planar face suitable for testing context replacements.
//! Returns a null face if construction fails.
TopoDS_Face makePlanarFace()
{
  BRepBuilderAPI_MakeFace aMakeFace(gp_Pln(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)),
                                    0.0,
                                    1.0,
                                    0.0,
                                    1.0);
  if (!aMakeFace.IsDone())
  {
    return TopoDS_Face();
  }
  return aMakeFace.Face();
}

// A closed edge belting a cone's full period (8 points sampled off the cone surface).
TopoDS_Face MakeFaceOnPeriodicConicalSingleWire(occ::handle<Geom_ConicalSurface>& theCone)
{
  gp_Ax3 anAxis(gp_Pnt(0.0, 4.0, -9.1), gp_Dir(0.0, 0.09, -1.0));
  theCone = new Geom_ConicalSurface(anAxis, 0.35, 0.0);

  const int                                anN  = 8;
  const double                             aV   = 0.5;
  occ::handle<NCollection_HArray1<gp_Pnt>> aPts = new NCollection_HArray1<gp_Pnt>(1, anN);
  for (int i = 1; i <= anN; i++)
  {
    const double anU = 2.0 * M_PI * (i - 1) / anN;
    aPts->SetValue(i, theCone->Value(anU, aV));
  }

  GeomAPI_Interpolate anInterp(aPts, true, 1e-6);
  anInterp.Perform();
  if (!anInterp.IsDone())
  {
    return TopoDS_Face();
  }

  BRepBuilderAPI_MakeEdge aMakeEdge(anInterp.Curve());
  if (!aMakeEdge.IsDone())
  {
    return TopoDS_Face();
  }

  BRepLib_MakeWire aMakeWire;
  aMakeWire.Add(aMakeEdge.Edge());
  if (!aMakeWire.IsDone() || !aMakeWire.Wire().Closed())
  {
    return TopoDS_Face();
  }

  BRepBuilderAPI_MakeFace aMakeFace(theCone, aMakeWire.Wire(), true);
  return aMakeFace.IsDone() ? aMakeFace.Face() : TopoDS_Face();
}
} // namespace

TEST(ShapeFix_FaceTest, Perform_FaceReplacedByCompound_PreservesReplacement)
{
  const TopoDS_Face aFace = makePlanarFace();
  ASSERT_FALSE(aFace.IsNull());

  BRep_Builder    aBuilder;
  TopoDS_Compound aCompound;
  aBuilder.MakeCompound(aCompound);

  occ::handle<ShapeBuild_ReShape> aContext = new ShapeBuild_ReShape;
  aContext->Replace(aFace, aCompound);

  occ::handle<ShapeFix_Face> aFixer = new ShapeFix_Face(aFace);
  aFixer->SetContext(aContext);

  EXPECT_FALSE(aFixer->Perform());
  EXPECT_TRUE(aFixer->Status(ShapeExtend_OK));
  EXPECT_TRUE(aFixer->Result().IsSame(aCompound));
}

TEST(ShapeFix_FaceTest, Perform_RemovedFace_PreservesNullReplacement)
{
  const TopoDS_Face aFace = makePlanarFace();
  ASSERT_FALSE(aFace.IsNull());

  occ::handle<ShapeBuild_ReShape> aContext = new ShapeBuild_ReShape;
  aContext->Remove(aFace);

  occ::handle<ShapeFix_Face> aFixer = new ShapeFix_Face(aFace);
  aFixer->SetContext(aContext);

  EXPECT_FALSE(aFixer->Perform());
  EXPECT_TRUE(aFixer->Status(ShapeExtend_OK));
  EXPECT_TRUE(aFixer->Result().IsNull());
}

// No SetContext() call (the ordinary usage) -- used to SIGSEGV in FixPeriodicDegenerated().
TEST(ShapeFix_FaceTest, NoCrashOnPeriodicConicalSingleWire)
{
  occ::handle<Geom_ConicalSurface> aCone;
  TopoDS_Face                      aFace = MakeFaceOnPeriodicConicalSingleWire(aCone);
  ASSERT_FALSE(aFace.IsNull());

  ShapeFix_Face aFixer(aFace);
  aFixer.Perform();

  EXPECT_FALSE(aFixer.Face().IsNull());
}

// With a context supplied, the same input heals to a genuinely valid face.
TEST(ShapeFix_FaceTest, ValidFaceOnPeriodicConicalSingleWireWithContext)
{
  occ::handle<Geom_ConicalSurface> aCone;
  TopoDS_Face                      aFace = MakeFaceOnPeriodicConicalSingleWire(aCone);
  ASSERT_FALSE(aFace.IsNull());

  ShapeFix_Face aFixer(aFace);
  aFixer.SetContext(new ShapeBuild_ReShape);
  aFixer.Perform();

  const TopoDS_Face& aFixed = aFixer.Face();
  ASSERT_FALSE(aFixed.IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aFixed).IsValid());
}

namespace
{
//==================================================================================================

TopoDS_Wire makeNullAreaWire(const occ::handle<Geom_ToroidalSurface>& theSurface,
                             double                                   theFirst,
                             double                                   theHeight)
{
  const double                  aLast  = theFirst + 1.0;
  const occ::handle<Geom_Curve> aCurve = theSurface->VIso(0.0);
  BRepBuilderAPI_MakeEdge       aFirstBuilder(aCurve, theFirst, aLast);
  if (!aFirstBuilder.IsDone())
  {
    return TopoDS_Wire();
  }
  const TopoDS_Edge aFirstEdge = aFirstBuilder.Edge();
  TopoDS_Vertex     aFirstVertex, aLastVertex;
  TopExp::Vertices(aFirstEdge, aFirstVertex, aLastVertex);
  BRepBuilderAPI_MakeEdge aLastBuilder(aCurve, aFirstVertex, aLastVertex, theFirst, aLast);
  if (!aLastBuilder.IsDone())
  {
    return TopoDS_Wire();
  }
  const TopoDS_Edge            aLastEdge = aLastBuilder.Edge();
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  for (size_t anIndex = 0; anIndex < aPoles.Size(); ++anIndex)
  {
    aPoles.ChangeAt(anIndex) =
      gp_Pnt2d(theFirst + double(anIndex) / 3.0, anIndex == 1 || anIndex == 2 ? theHeight : 0.0);
  }
  const double                     aKnotValues[] = {theFirst, aLast};
  const int                        aMultValues[] = {4, 4};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 2);
  BRep_Builder                     aBuilder;
  aBuilder.UpdateEdge(aFirstEdge,
                      new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3),
                      theSurface,
                      TopLoc_Location(),
                      Precision::Confusion());
  aBuilder.Range(aFirstEdge, theSurface, TopLoc_Location(), theFirst, aLast);
  aBuilder.UpdateEdge(aLastEdge,
                      new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)),
                      theSurface,
                      TopLoc_Location(),
                      Precision::Confusion());
  aBuilder.Range(aLastEdge, theSurface, TopLoc_Location(), theFirst, aLast);
  BRepBuilderAPI_MakeWire aWireBuilder(aFirstEdge, TopoDS::Edge(aLastEdge.Reversed()));
  return aWireBuilder.IsDone() ? aWireBuilder.Wire() : TopoDS_Wire();
}
} // namespace

TEST(ShapeFix_FaceTest, NaturalBoundsPreserveNullAreaTrimming)
{
  const occ::handle<Geom_ToroidalSurface> aSurface = new Geom_ToroidalSurface(gp_Ax3(), 10.0, 2.0);
  BRep_Builder                            aBuilder;
  TopoDS_Face                             aWholeFace;
  aBuilder.MakeFace(aWholeFace, aSurface, Precision::Confusion());
  ShapeFix_Face aWholeFixer(aWholeFace);
  EXPECT_TRUE(aWholeFixer.FixAddNaturalBound());
  EXPECT_TRUE(BRepCheck_Analyzer(aWholeFixer.Face()).IsValid());
  for (const double aHeight : {0.0, Epsilon(1.0)})
  {
    for (const bool isReversed : {false, true})
    {
      SCOPED_TRACE(aHeight);
      SCOPED_TRACE(isReversed);
      TopoDS_Wire aWire = makeNullAreaWire(aSurface, 0.0, aHeight);
      ASSERT_FALSE(aWire.IsNull());
      if (isReversed)
      {
        aWire.Reverse();
      }
      TopoDS_Face aFace;
      aBuilder.MakeFace(aFace, aSurface, Precision::Confusion());
      aBuilder.Add(aFace, aWire);
      ShapeFix_Face aFixer(aFace);
      EXPECT_FALSE(aFixer.FixAddNaturalBound());
      EXPECT_TRUE(aFixer.Face().IsSame(aFace));
    }
  }

  BRepBuilderAPI_MakeFace aPatchBuilder(aSurface, 0.0, 1.0, 0.0, 1.0, Precision::Confusion());
  ASSERT_TRUE(aPatchBuilder.IsDone());
  const TopoDS_Face aPatch = aPatchBuilder.Face();
  TopExp_Explorer   aWireExp(aPatch, TopAbs_WIRE);
  ASSERT_TRUE(aWireExp.More());
  const TopoDS_Wire aHoleWire = TopoDS::Wire(aWireExp.Current().Reversed());
  for (const bool hasNullWire : {false, true})
  {
    SCOPED_TRACE(hasNullWire);
    TopoDS_Face aFace;
    aBuilder.MakeFace(aFace, aSurface, Precision::Confusion());
    aBuilder.Add(aFace, aHoleWire);
    if (hasNullWire)
    {
      const TopoDS_Wire aWire = makeNullAreaWire(aSurface, 2.0, Epsilon(1.0));
      ASSERT_FALSE(aWire.IsNull());
      aBuilder.Add(aFace, aWire);
    }
    ASSERT_FALSE(ShapeAnalysis::IsOuterBound(aFace));
    ShapeFix_Face aFixer(aFace);
    EXPECT_TRUE(aFixer.FixAddNaturalBound());
    EXPECT_FALSE(aFixer.Face().IsSame(aFace));
  }
}

//==================================================================================================

TEST(ShapeFix_FaceTest, PeriodicWireShiftPreservesNestedHole)
{
  const occ::handle<Geom_CylindricalSurface> aSurface = new Geom_CylindricalSurface(gp_Ax3(), 2.0);
  const double                               aPeriod  = aSurface->UPeriod();
  BRepBuilderAPI_MakeFace                    anOuter(aSurface,
                                  aPeriod - 0.5,
                                  aPeriod + 0.3,
                                  0.0,
                                  4.0,
                                  Precision::Confusion());
  BRepBuilderAPI_MakeFace                    anInner(aSurface,
                                  aPeriod - 0.1,
                                  aPeriod + 0.2,
                                  1.0,
                                  2.0,
                                  Precision::Confusion());
  ASSERT_TRUE(anOuter.IsDone());
  ASSERT_TRUE(anInner.IsDone());
  TopExp_Explorer anExp(anInner.Face(), TopAbs_WIRE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Wire aHole       = TopoDS::Wire(anExp.Current().Reversed());
  const TopoDS_Wire anOuterWire = BRepTools::OuterWire(anOuter.Face());
  TopoDS_Face       aFace       = anOuter.Face();
  BRep_Builder      aBuilder;
  aBuilder.Add(aFace, aHole);
  ASSERT_TRUE(BRepCheck_Analyzer(aFace).IsValid());

  ShapeFix_Wire aFixer(aHole, aFace, Precision::Confusion());
  aFixer.FixShifted();

  EXPECT_TRUE(BRepCheck_Analyzer(aFace).IsValid());

  // Both wires start two periods away. Process the hole before the outer boundary.
  aBuilder.MakeFace(aFace, aSurface, Precision::Confusion());
  aBuilder.Add(aFace, aHole);
  aBuilder.Add(aFace, anOuterWire);
  for (TopExp_Explorer anEdgeExp(aFace, TopAbs_EDGE); anEdgeExp.More(); anEdgeExp.Next())
  {
    const TopoDS_Edge&              anEdge = TopoDS::Edge(anEdgeExp.Current());
    double                          aFirst, aLast;
    const occ::handle<Geom2d_Curve> aPCurve =
      BRep_Tool::CurveOnSurface(anEdge, aFace, aFirst, aLast);
    ASSERT_FALSE(aPCurve.IsNull());
    aBuilder.UpdateEdge(
      anEdge,
      occ::down_cast<Geom2d_Curve>(aPCurve->Translated(gp_Vec2d(2.0 * aPeriod, 0.0))),
      aFace,
      BRep_Tool::Tolerance(anEdge));
  }
  ASSERT_TRUE(BRepCheck_Analyzer(aFace).IsValid());
  ShapeFix_Wire(aHole, aFace, Precision::Confusion()).FixShifted();
  ShapeFix_Wire(anOuterWire, aFace, Precision::Confusion()).FixShifted();
  EXPECT_TRUE(BRepCheck_Analyzer(aFace).IsValid());
  double aUMin, aUMax, aVMin, aVMax;
  BRepTools::UVBounds(aFace, aUMin, aUMax, aVMin, aVMax);
  EXPECT_NEAR(aUMin, aPeriod - 0.5, Precision::Confusion());
  EXPECT_NEAR(aUMax, aPeriod + 0.3, Precision::Confusion());
}

//==================================================================================================

TEST(ShapeFix_FaceTest, OrientationReportsWireWithoutPCurves)
{
  const occ::handle<Geom_CylindricalSurface> aSurface = new Geom_CylindricalSurface(gp_Ax3(), 2.0);
  BRepBuilderAPI_MakeFace aMakeFace(aSurface, 0.0, 1.0, 0.0, 4.0, Precision::Confusion());
  ASSERT_TRUE(aMakeFace.IsDone());
  TopoDS_Face             aFace = aMakeFace.Face();
  BRepBuilderAPI_MakeEdge anEdge(gp_Pnt(2.0, 0.0, 1.0), gp_Pnt(2.0, 0.0, 2.0));
  ASSERT_TRUE(anEdge.IsDone());
  BRepBuilderAPI_MakeWire aWire(anEdge.Edge());
  ASSERT_TRUE(aWire.IsDone());
  BRep_Builder aBuilder;
  aBuilder.Add(aFace, aWire.Wire());

  ShapeFix_Face aFixer(aFace);
  EXPECT_FALSE(aFixer.FixOrientation());
  EXPECT_TRUE(aFixer.Status(ShapeExtend_FAIL2));
}

//==================================================================================================

TEST(ShapeFix_FaceTest, OrientationRepairsCompleteWiresOnFaceWithMissingPCurve)
{
  const occ::handle<Geom_CylindricalSurface> aSurface = new Geom_CylindricalSurface(gp_Ax3(), 2.0);
  BRepBuilderAPI_MakeFace anOuter(aSurface, 0.0, 1.0, 0.0, 4.0, Precision::Confusion());
  BRepBuilderAPI_MakeFace anInner(aSurface, 0.2, 0.8, 1.0, 2.0, Precision::Confusion());
  ASSERT_TRUE(anOuter.IsDone());
  ASSERT_TRUE(anInner.IsDone());
  const TopoDS_Wire       aWrongHole = BRepTools::OuterWire(anInner.Face());
  BRepBuilderAPI_MakeEdge anEdge(gp_Pnt(2.0, 0.0, 5.0), gp_Pnt(2.0, 0.0, 6.0));
  ASSERT_TRUE(anEdge.IsDone());
  BRepBuilderAPI_MakeWire anIncomplete(anEdge.Edge());
  ASSERT_TRUE(anIncomplete.IsDone());
  const TopoDS_Wire anIncompleteWire = anIncomplete.Wire();
  BRep_Builder      aBuilder;
  TopoDS_Face       aFace = TopoDS::Face(anOuter.Face().EmptyCopied());
  aBuilder.Add(aFace, anIncompleteWire);
  aBuilder.Add(aFace, BRepTools::OuterWire(anOuter.Face()));
  aBuilder.Add(aFace, aWrongHole);

  ShapeFix_Face aFixer(aFace);
  ASSERT_TRUE(aFixer.FixOrientation());
  EXPECT_TRUE(aFixer.Status(ShapeExtend_FAIL2));

  TopoDS_Face aCompleteFace     = TopoDS::Face(aFixer.Face().EmptyCopied());
  bool        hasIncompleteWire = false;
  for (TopExp_Explorer anExp(aFixer.Face(), TopAbs_WIRE); anExp.More(); anExp.Next())
  {
    if (anExp.Current().IsSame(anIncompleteWire))
    {
      hasIncompleteWire = true;
      EXPECT_TRUE(anExp.Current().IsEqual(anIncompleteWire));
    }
    else
    {
      aBuilder.Add(aCompleteFace, anExp.Current());
    }
  }
  EXPECT_TRUE(hasIncompleteWire);
  EXPECT_EQ(aCompleteFace.NbChildren(), 2);
  EXPECT_TRUE(BRepCheck_Analyzer(aCompleteFace).IsValid());
}

//==================================================================================================

TEST(ShapeFix_WireTest, FixLackingBendsJoiningEndWhenOnlySecondEdgeHas3dCurve)
{
  const occ::handle<Geom_Plane>  aPlane = new Geom_Plane(gp_Pln(gp::XOY()));
  const TopoDS_Vertex            aStart = BRepBuilderAPI_MakeVertex(gp_Pnt(0, 0, 0));
  const TopoDS_Vertex            aJoin  = BRepBuilderAPI_MakeVertex(gp_Pnt(1, 0, 0));
  const TopoDS_Vertex            anEnd  = BRepBuilderAPI_MakeVertex(gp_Pnt(2, 0, 0));
  const occ::handle<Geom2d_Line> aLine  = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));
  BRepBuilderAPI_MakeEdge        aFirst(aLine, aPlane, aStart, aJoin, 0.0, 1.0);
  ASSERT_TRUE(aFirst.IsDone());
  BRep_Builder aBuilder;
  TopoDS_Face  aFace;
  aBuilder.MakeFace(aFace, aPlane, Precision::Confusion());
  for (const bool isReversed : {false, true})
  {
    SCOPED_TRACE(isReversed);
    BRepBuilderAPI_MakeEdge aSecond(isReversed ? anEnd : aJoin, isReversed ? aJoin : anEnd);
    ASSERT_TRUE(aSecond.IsDone());
    TopoDS_Edge                  anEdge = aSecond.Edge();
    NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
    aPoles.SetValue(isReversed ? 2 : 1, gp_Pnt2d(1.1, 0));
    aPoles.SetValue(isReversed ? 1 : 2, gp_Pnt2d(2, 0));
    const double aKnots[] = {0.0, 1.0};
    const int    aMults[] = {2, 2};
    aBuilder.UpdateEdge(anEdge,
                        new Geom2d_BSplineCurve(aPoles,
                                                NCollection_Array1<double>(aKnots[0], 1, 2),
                                                NCollection_Array1<int>(aMults[0], 1, 2),
                                                1),
                        aFace,
                        Precision::Confusion());
    aBuilder.Range(anEdge, aFace, 0.0, 1.0);
    if (isReversed)
    {
      anEdge.Reverse();
    }
    BRepBuilderAPI_MakeWire aWire(aFirst.Edge(), anEdge);
    ASSERT_TRUE(aWire.IsDone());
    ShapeFix_Wire aFix(aWire.Wire(), aFace, 0.1);
    aFix.ModifyGeometryMode() = true;
    ASSERT_TRUE(aFix.FixLacking(2, true));
    ASSERT_TRUE(aFix.LastFixStatus(ShapeExtend_DONE5));
    double                          aFirstParam, aLastParam;
    const occ::handle<Geom2d_Curve> aPCurve =
      BRep_Tool::CurveOnSurface(anEdge, aFace, aFirstParam, aLastParam);
    ASSERT_FALSE(aPCurve.IsNull());
    EXPECT_NEAR(aPCurve->EvalD0(isReversed ? aLastParam : aFirstParam).X(),
                1.0,
                Precision::PConfusion());
    EXPECT_NEAR(aPCurve->EvalD0(isReversed ? aFirstParam : aLastParam).X(),
                2.0,
                Precision::PConfusion());
  }
}

//==================================================================================================

TEST(ShapeFix_FaceTest, SplitFaceKeepsInternalWire)
{
  const occ::handle<Geom_Plane> aPlane     = new Geom_Plane(gp_Pln());
  const auto                    makeSquare = [](double theX) {
    BRepBuilderAPI_MakePolygon aPolygon(gp_Pnt(theX, 0.0, 0.0),
                                        gp_Pnt(theX + 10.0, 0.0, 0.0),
                                        gp_Pnt(theX + 10.0, 10.0, 0.0),
                                        gp_Pnt(theX, 10.0, 0.0),
                                        true);
    return aPolygon.Wire();
  };
  BRepBuilderAPI_MakeEdge anInternalEdge(gp_Pnt(2.0, 2.0, 0.0), gp_Pnt(4.0, 4.0, 0.0));
  ASSERT_TRUE(anInternalEdge.IsDone());
  BRepBuilderAPI_MakeWire anInternalWire(anInternalEdge.Edge());
  ASSERT_TRUE(anInternalWire.IsDone());

  BRepBuilderAPI_MakeFace aMakeFace(aPlane, makeSquare(0.0), true);
  ASSERT_TRUE(aMakeFace.IsDone());
  TopoDS_Face  aFace = aMakeFace.Face();
  BRep_Builder aBuilder;
  aBuilder.Add(aFace, makeSquare(20.0));
  aBuilder.Add(aFace, anInternalWire.Wire().Oriented(TopAbs_INTERNAL));

  ShapeFix_Face aFixer(aFace);
  aFixer.Perform();
  const TopoDS_Shape aResult = aFixer.Result();

  int  aNbFaces        = 0;
  bool hasInternalWire = false;
  for (TopExp_Explorer aFaceExp(aResult, TopAbs_FACE); aFaceExp.More(); aFaceExp.Next())
  {
    ++aNbFaces;
    for (TopoDS_Iterator aWireIt(aFaceExp.Current()); aWireIt.More(); aWireIt.Next())
    {
      hasInternalWire |= aWireIt.Value().Orientation() == TopAbs_INTERNAL;
    }
  }
  EXPECT_EQ(aNbFaces, 2);
  EXPECT_TRUE(hasInternalWire);
}

//==================================================================================================

// Hole goes below outer edge by 1e-6, so they cross in two points at distance 0.0063.
//
//    |     .-.     |
//    |    (   )    |
//    +-----'-'-----+
TEST(ShapeFix_FaceTest, HoleTangentToOuterEdge_IsConnectedByOneVertex)
{
  constexpr double  aPrecision = 0.01;
  constexpr double  aRadius    = 5.0;
  const gp_Ax2      anAxis(gp_Pnt(0.0, aRadius - 1.0e-6, 0.0), -gp::DZ(), gp::DY());
  const TopoDS_Wire anOuter = BRepBuilderAPI_MakePolygon(gp_Pnt(-20.0, 0.0, 0.0),
                                                         gp_Pnt(20.0, 0.0, 0.0),
                                                         gp_Pnt(20.0, 20.0, 0.0),
                                                         gp_Pnt(-20.0, 20.0, 0.0),
                                                         true);
  const TopoDS_Wire aHole =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(anAxis, aRadius)));
  BRepBuilderAPI_MakeFace aMaker(gp_Pln(gp::XOY()), anOuter);
  aMaker.Add(aHole);
  ASSERT_TRUE(aMaker.IsDone());

  ShapeFix_Shape aFixer(aMaker.Face());
  aFixer.SetPrecision(aPrecision);
  aFixer.SetMaxTolerance(1.0);
  aFixer.Perform();
  const TopoDS_Shape aResult = aFixer.Shape();
  EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid());

  int aNbEdges = 0;
  for (TopExp_Explorer anExp(aResult, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    ++aNbEdges;
    GProp_GProps aLength;
    BRepGProp::LinearProperties(anExp.Current(), aLength);
    EXPECT_GT(aLength.Mass(), aPrecision);
  }
  // Contact vertex splits outer edge and circle in two.
  EXPECT_EQ(aNbEdges, 7);
  GProp_GProps anArea;
  BRepGProp::SurfaceProperties(aResult, anArea);
  EXPECT_NEAR(anArea.Mass(), 800.0 - M_PI * aRadius * aRadius, 1.0e-3);
}
