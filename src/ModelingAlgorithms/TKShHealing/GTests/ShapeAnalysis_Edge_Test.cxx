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

#include <TopLoc_Location.hxx>
#include <ShapeExtend_Status.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Line.hxx>
#include <gp_Dir2d.hxx>
#include <Geom_Plane.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_Line.hxx>
#include <GeomEval_RepCurveDesc.hxx>
#include <GeomEval_RepSurfaceDesc.hxx>
#include <NCollection_Array2.hxx>
#include <gp.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <NCollection_Array1.hxx>
#include <ShapeFix_Edge.hxx>
#include <Precision.hxx>
#include <gp_Pln.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <Geom_Circle.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <ShapeAnalysis_Edge.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>

#include <gtest/gtest.h>

TEST(ShapeAnalysis_EdgeTest, HasCurve3d)
{
  BRepBuilderAPI_MakeEdge aMakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0));
  ASSERT_TRUE(aMakeEdge.IsDone());
  const TopoDS_Edge& anEdge = aMakeEdge.Edge();

  ShapeAnalysis_Edge anAnalyzer;
  EXPECT_TRUE(anAnalyzer.HasCurve3d(anEdge));
}

TEST(ShapeAnalysis_EdgeTest, FirstVertex_LastVertex)
{
  BRepBuilderAPI_MakeEdge aMakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0));
  ASSERT_TRUE(aMakeEdge.IsDone());
  const TopoDS_Edge& anEdge = aMakeEdge.Edge();

  ShapeAnalysis_Edge  anAnalyzer;
  const TopoDS_Vertex aFirstVertex = anAnalyzer.FirstVertex(anEdge);
  const TopoDS_Vertex aLastVertex  = anAnalyzer.LastVertex(anEdge);

  EXPECT_FALSE(aFirstVertex.IsNull());
  EXPECT_FALSE(aLastVertex.IsNull());
}

TEST(ShapeAnalysis_EdgeTest, IsClosed_OpenEdge)
{
  BRepBuilderAPI_MakeEdge aMakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0));
  ASSERT_TRUE(aMakeEdge.IsDone());
  const TopoDS_Edge& anEdge = aMakeEdge.Edge();

  ShapeAnalysis_Edge anAnalyzer;
  EXPECT_FALSE(anAnalyzer.IsClosed3d(anEdge));
}

TEST(ShapeAnalysis_EdgeTest, IsClosed_ClosedEdge)
{
  occ::handle<Geom_Circle> aCircle = new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp::DZ()), 5.0);
  BRepBuilderAPI_MakeEdge  aMakeEdge(aCircle);
  ASSERT_TRUE(aMakeEdge.IsDone());
  const TopoDS_Edge& anEdge = aMakeEdge.Edge();

  ShapeAnalysis_Edge anAnalyzer;
  EXPECT_TRUE(anAnalyzer.IsClosed3d(anEdge));
}

TEST(ShapeAnalysis_EdgeTest, IsSeam_NonSeam)
{
  BRepPrimAPI_MakeBox aMakeBox(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone());

  TopExp_Explorer aFaceExp(aBox, TopAbs_FACE);
  ASSERT_TRUE(aFaceExp.More());
  const TopoDS_Face& aFace = TopoDS::Face(aFaceExp.Current());

  TopExp_Explorer anEdgeExp(aFace, TopAbs_EDGE);
  ASSERT_TRUE(anEdgeExp.More());
  const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeExp.Current());

  ShapeAnalysis_Edge anAnalyzer;
  EXPECT_FALSE(anAnalyzer.IsSeam(anEdge, aFace));
}

//=================================================================================================

TEST(ShapeAnalysis_EdgeTest, SameParameterDeviationBetweenControlPoints)
{
  // Each quadratic span meets the 3D line at the sampling points and bows away between them.
  constexpr double aDeviation = 0.01;
  for (const int aNbControl : {7, 23, 41})
  {
    const int                    aNbSpans = aNbControl - 1;
    NCollection_Array1<gp_Pnt2d> aPoles(1, 2 * aNbSpans + 1);
    NCollection_Array1<double>   aKnots(1, aNbSpans + 1);
    NCollection_Array1<int>      aMultiplicities(1, aNbSpans + 1);
    for (int aSpan = 0; aSpan <= aNbSpans; ++aSpan)
    {
      aPoles.ChangeAt(2 * aSpan)      = gp_Pnt2d(aSpan, 0.0);
      aKnots.ChangeAt(aSpan)          = aSpan;
      aMultiplicities.ChangeAt(aSpan) = (aSpan == 0 || aSpan == aNbSpans) ? 3 : 2;
      if (aSpan < aNbSpans)
      {
        aPoles.ChangeAt(2 * aSpan + 1) = gp_Pnt2d(aSpan + 0.5, 2.0 * aDeviation);
      }
    }
    const occ::handle<Geom2d_BSplineCurve> aPCurve =
      new Geom2d_BSplineCurve(aPoles, aKnots, aMultiplicities, 2);
    const occ::handle<Geom_Plane> aSurface = new Geom_Plane(gp_Pln(gp::XOY()));
    TopoDS_Edge  anEdge = BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(aNbSpans, 0, 0));
    BRep_Builder aBuilder;
    aBuilder.UpdateEdge(anEdge, aPCurve, aSurface, TopLoc_Location(), Precision::Confusion());
    aBuilder.Range(anEdge, aSurface, TopLoc_Location(), 0.0, aNbSpans);
    aBuilder.SameRange(anEdge, true);
    aBuilder.SameParameter(anEdge, true);

    ShapeAnalysis_Edge anAnalysis;
    double             aMaxDeviation = 0.0;
    EXPECT_FALSE(anAnalysis.CheckSameParameter(anEdge, aMaxDeviation, aNbControl));
    EXPECT_LT(aMaxDeviation, Precision::Confusion());
    EXPECT_TRUE(anAnalysis.CheckSameParameter(anEdge, aMaxDeviation, aNbControl, true));
    EXPECT_TRUE(anAnalysis.Status(ShapeExtend_DONE1));
    EXPECT_NEAR(aMaxDeviation, aDeviation, aDeviation * 2.e-5);
  }
}

//==================================================================================================

TEST(ShapeAnalysis_EdgeTest, SameParameterRepairPreservesToleranceStatus)
{
  const double                  aDeviation = 10.0 * Precision::Confusion();
  const occ::handle<Geom_Plane> aSurface   = new Geom_Plane(gp_Pln(gp::XOY()));
  auto aCheckRepair = [&](const occ::handle<Geom2d_Curve>& thePCurve, const double theDeviation) {
    for (const bool isSameParameter : {false, true})
    {
      SCOPED_TRACE(isSameParameter);
      TopoDS_Edge  anEdge = BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(1, 0, 0));
      BRep_Builder aBuilder;
      aBuilder.UpdateEdge(anEdge, thePCurve, aSurface, TopLoc_Location(), Precision::Confusion());
      aBuilder.Range(anEdge, aSurface, TopLoc_Location(), 0.0, 1.0);
      aBuilder.SameRange(anEdge, true);
      aBuilder.SameParameter(anEdge, isSameParameter);

      ShapeFix_Edge aFixer;
      EXPECT_TRUE(aFixer.FixSameParameter(anEdge));
      EXPECT_FALSE(aFixer.Status(ShapeExtend_FAIL));
      EXPECT_TRUE(aFixer.Status(ShapeExtend_DONE1));
      EXPECT_TRUE(BRep_Tool::SameParameter(anEdge));
      EXPECT_GE(BRep_Tool::Tolerance(anEdge), theDeviation);
      EXPECT_NEAR(BRep_Tool::Tolerance(anEdge), theDeviation, theDeviation * 2.e-5);
    }
  };
  aCheckRepair(new Geom2d_Line(gp_Pnt2d(0, 0.01), gp_Dir2d(1, 0)), 0.01);

  const double                     aKnotValues[] = {0.0, 1.0};
  const int                        aMultValues[] = {3, 3};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 2);
  NCollection_Array1<gp_Pnt2d>     aPoles(1, 3);
  for (const double aPeak : {1.0 / 128.0, 0.5, 1.0 - 1.0 / 128.0})
  {
    SCOPED_TRACE(aPeak);
    // The quadratic deviation reaches its maximum at aPeak.
    aPoles.ChangeAt(0) = gp_Pnt2d(0.0, aDeviation * (1.0 - aPeak * aPeak));
    aPoles.ChangeAt(1) = gp_Pnt2d(0.5, aDeviation * (1.0 - aPeak * aPeak + aPeak));
    aPoles.ChangeAt(2) = gp_Pnt2d(1.0, aDeviation * (1.0 - (1.0 - aPeak) * (1.0 - aPeak)));
    aCheckRepair(new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 2), aDeviation);
  }
}

//==================================================================================================
TEST(ShapeAnalysis_EdgeTest, DegeneratedEdgeResetsSameParameterDeviation)
{
  BRepPrimAPI_MakeSphere aSphere(1.0);
  aSphere.Build();
  ASSERT_TRUE(aSphere.IsDone());
  ShapeAnalysis_Edge anAnalysis;
  int                aNbDegenerated = 0;
  for (TopExp_Explorer anExp(aSphere.Shape(), TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const TopoDS_Edge anEdge = TopoDS::Edge(anExp.Current());
    if (!BRep_Tool::Degenerated(anEdge))
    {
      continue;
    }
    ++aNbDegenerated;
    double aMaxDeviation = 1.0;
    EXPECT_FALSE(anAnalysis.CheckSameParameter(anEdge, aMaxDeviation));
    EXPECT_TRUE(anAnalysis.Status(ShapeExtend_OK));
    EXPECT_DOUBLE_EQ(aMaxDeviation, 0.0);
    aMaxDeviation = 1.0;
    const TopoDS_Face anEmptyFace;
    EXPECT_FALSE(anAnalysis.CheckSameParameter(anEdge, anEmptyFace, aMaxDeviation));
    EXPECT_TRUE(anAnalysis.Status(ShapeExtend_OK));
    EXPECT_DOUBLE_EQ(aMaxDeviation, 0.0);
  }
  EXPECT_GT(aNbDegenerated, 0);
}

//==================================================================================================

TEST(ShapeAnalysis_EdgeTest, SameParameterUsesSurfaceEvalRepresentation)
{
  NCollection_Array2<gp_Pnt> aSurfacePoles(1, 2, 1, 2);
  for (size_t aU = 0; aU < 2; ++aU)
  {
    for (size_t aV = 0; aV < 2; ++aV)
    {
      aSurfacePoles.ChangeAt(aU, aV) = gp_Pnt(double(aU), double(aV), 0.0);
    }
  }
  const double                           aKnotData[] = {0.0, 1.0};
  const int                              aMultData[] = {2, 2};
  const NCollection_Array1<double>       aKnots(aKnotData[0], 1, 2);
  const NCollection_Array1<int>          aMults(aMultData[0], 1, 2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aSurfacePoles, aKnots, aKnots, aMults, aMults, 1, 1);
  const occ::handle<GeomEval_RepSurfaceDesc::Full> aRep = new GeomEval_RepSurfaceDesc::Full;
  aRep->Representation = new Geom_Plane(gp_Pln(gp_Pnt(0.0, 0.0, 0.5), gp::DZ()));
  aSurface->SetEvalRepresentation(aRep);

  BRep_Builder                   aBuilder;
  TopoDS_Edge                    anEdge;
  TopoDS_Face                    aFace;
  const occ::handle<Geom_Line>   aCurve  = new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp::DX());
  const occ::handle<Geom2d_Line> aPCurve = new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp::DX2d());
  aBuilder.MakeEdge(anEdge, aCurve, Precision::Confusion());
  aBuilder.MakeFace(aFace, aSurface, Precision::Confusion());
  aBuilder.UpdateEdge(anEdge, aPCurve, aFace, Precision::Confusion());
  aBuilder.Range(anEdge, 0.25, 0.75);
  aBuilder.SameRange(anEdge, true);
  aBuilder.SameParameter(anEdge, true);

  for (const bool isPlaced : {false, true})
  {
    SCOPED_TRACE(isPlaced);
    if (isPlaced)
    {
      gp_Trsf aPlacement;
      aPlacement.SetTranslation(gp_Vec(2.0, 3.0, 4.0));
      const TopLoc_Location aLocation(aPlacement);
      anEdge.Location(aLocation);
      aFace.Location(aLocation);
    }
    for (const bool isExact : {false, true})
    {
      SCOPED_TRACE(isExact);
      ShapeAnalysis_Edge anAnalyzer;
      double             aMaxDeviation = 0.0;
      EXPECT_TRUE(anAnalyzer.CheckSameParameter(anEdge, aFace, aMaxDeviation, 23, isExact));
      EXPECT_TRUE(anAnalyzer.Status(ShapeExtend_DONE1));
      EXPECT_FALSE(anAnalyzer.Status(ShapeExtend_FAIL2));
      EXPECT_NEAR(aMaxDeviation, 0.5, 1.e-5);
    }
  }
}

//==================================================================================================

TEST(ShapeAnalysis_EdgeTest, SameParameterUsesPlacedCurveEvalRepresentation)
{
  const gp_Pnt                     aCurveData[] = {gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(1.0, 0.0, 0.0)};
  const double                     aKnotData[]  = {0.0, 1.0};
  const int                        aMultData[]  = {2, 2};
  const NCollection_Array1<gp_Pnt> aPoles(aCurveData[0], 1, 2);
  const NCollection_Array1<double> aKnots(aKnotData[0], 1, 2);
  const NCollection_Array1<int>    aMults(aMultData[0], 1, 2);
  const occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 1);
  const gp_Pnt aBezierData[] = {aCurveData[0], gp_Pnt(0.5, 0.0, 1.0), aCurveData[1]};
  const NCollection_Array1<gp_Pnt>               aBezierPoles(aBezierData[0], 1, 3);
  const occ::handle<GeomEval_RepCurveDesc::Full> aRep = new GeomEval_RepCurveDesc::Full;
  aRep->Representation                                = new Geom_BezierCurve(aBezierPoles);
  aCurve->SetEvalRepresentation(aRep);

  BRep_Builder                   aBuilder;
  TopoDS_Edge                    anEdge;
  TopoDS_Face                    aFace;
  const occ::handle<Geom_Plane>  aPlane  = new Geom_Plane(gp_Pln(gp_Pnt(0.0, 0.0, 0.0), gp::DZ()));
  const occ::handle<Geom2d_Line> aPCurve = new Geom2d_Line(gp_Pnt2d(1.0, 2.0), gp::DX2d());
  aBuilder.MakeEdge(anEdge, aCurve, Precision::Confusion());
  aBuilder.MakeFace(aFace, aPlane, Precision::Confusion());

  gp_Trsf anEdgePlacement, aFacePlacement;
  anEdgePlacement.SetTranslation(gp_Vec(2.0, 3.0, 4.0));
  aFacePlacement.SetTranslation(gp_Vec(1.0, 1.0, 4.0));
  anEdge.Location(TopLoc_Location(anEdgePlacement));
  aFace.Location(TopLoc_Location(aFacePlacement));
  aBuilder.UpdateEdge(anEdge, aPCurve, aFace, Precision::Confusion());
  aBuilder.Range(anEdge, 0.25, 0.75);
  aBuilder.SameRange(anEdge, true);
  aBuilder.SameParameter(anEdge, true);

  for (const bool isExact : {false, true})
  {
    SCOPED_TRACE(isExact);
    ShapeAnalysis_Edge anAnalyzer;
    double             aMaxDeviation = 0.0;
    EXPECT_TRUE(anAnalyzer.CheckSameParameter(anEdge, aFace, aMaxDeviation, 23, isExact));
    EXPECT_TRUE(anAnalyzer.Status(ShapeExtend_DONE1));
    EXPECT_FALSE(anAnalyzer.Status(ShapeExtend_FAIL2));
    EXPECT_NEAR(aMaxDeviation, 0.5, 1.e-5);
  }
}

//==================================================================================================

TEST(ShapeAnalysis_EdgeTest, SameParameterPreservesScaledLineParameterRange)
{
  for (const double aFactor : {2.0, -2.0})
  {
    SCOPED_TRACE(aFactor);
    BRep_Builder                   aBuilder;
    TopoDS_Edge                    anEdge;
    TopoDS_Face                    aFace;
    const occ::handle<Geom_Line>   aCurve = new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp::DX());
    const occ::handle<Geom_Plane>  aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0.0, 0.0, 0.0), gp::DZ()));
    const occ::handle<Geom2d_Line> aPCurve =
      new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp_Dir2d(aFactor > 0.0 ? 1.0 : -1.0, 0.0));
    aBuilder.MakeEdge(anEdge, aCurve, Precision::Confusion());
    aBuilder.MakeFace(aFace, aPlane, Precision::Confusion());

    gp_Trsf aScale;
    aScale.SetScale(gp_Pnt(0.0, 0.0, 0.0), aFactor);
    anEdge.Location(TopLoc_Location(aScale));
    aBuilder.UpdateEdge(anEdge, aPCurve, aFace, Precision::Confusion());
    aBuilder.Range(anEdge, 0.25, 0.75, true);
    aBuilder.Range(anEdge, aFace, 0.5, 1.5);
    aBuilder.SameRange(anEdge, true);
    aBuilder.SameParameter(anEdge, true);

    ShapeAnalysis_Edge anAnalyzer;
    double             aMaxDeviation = 1.0;
    EXPECT_FALSE(anAnalyzer.CheckSameParameter(anEdge, aFace, aMaxDeviation, 23, true));
    EXPECT_TRUE(anAnalyzer.Status(ShapeExtend_OK));
    EXPECT_DOUBLE_EQ(aMaxDeviation, 0.0);
  }
}

//==================================================================================================

TEST(ShapeAnalysis_EdgeTest, SameParameterChecksNextPCurveAfterFailure)
{
  BRep_Builder                  aBuilder;
  TopoDS_Edge                   anEdge;
  TopoDS_Face                   aBadFace, aGoodFace;
  const occ::handle<Geom_Line>  aCurve    = new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp::DX());
  const occ::handle<Geom_Plane> aBadPlane = new Geom_Plane(gp_Pln(gp_Pnt(0.0, 0.0, 0.0), gp::DZ()));
  const occ::handle<Geom_Plane> aGoodPlane =
    new Geom_Plane(gp_Pln(gp_Pnt(0.0, 0.0, 0.5), gp::DZ()));
  const occ::handle<Geom2d_Line> aPCurve = new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp::DX2d());
  aBuilder.MakeEdge(anEdge, aCurve, Precision::Confusion());
  aBuilder.MakeFace(aBadFace, aBadPlane, Precision::Confusion());
  aBuilder.MakeFace(aGoodFace, aGoodPlane, Precision::Confusion());
  aBuilder.UpdateEdge(anEdge, aPCurve, aBadFace, Precision::Confusion());
  aBuilder.UpdateEdge(anEdge, aPCurve, aGoodFace, Precision::Confusion());
  aBuilder.Range(anEdge, 0.0, 1.0, true);
  aBuilder.Range(anEdge, aBadFace, 0.0, 2.0);
  aBuilder.Range(anEdge, aGoodFace, 0.0, 1.0);
  aBuilder.SameParameter(anEdge, true);

  occ::handle<Geom2d_Curve> aStoredPCurve;
  occ::handle<Geom_Surface> aStoredSurface;
  TopLoc_Location           aStoredLocation;
  double                    aFirst, aLast;
  BRep_Tool::CurveOnSurface(anEdge,
                            aStoredPCurve,
                            aStoredSurface,
                            aStoredLocation,
                            aFirst,
                            aLast,
                            1);
  ASSERT_TRUE(aStoredSurface == aBadPlane);
  ASSERT_DOUBLE_EQ(aLast, 2.0);

  ShapeAnalysis_Edge anAnalyzer;
  double             aMaxDeviation = 0.0;
  EXPECT_TRUE(anAnalyzer.CheckSameParameter(anEdge, aMaxDeviation, 23, true));
  EXPECT_TRUE(anAnalyzer.Status(ShapeExtend_FAIL2));
  EXPECT_TRUE(anAnalyzer.Status(ShapeExtend_DONE1));
  EXPECT_NEAR(aMaxDeviation, 0.5, 1.e-5);
}
