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
#include <BRep_Tool.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom_Curve.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Surface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <ShapeAnalysis_Edge.hxx>
#include <ShapeConstruct_ProjectCurveOnSurface.hxx>
#include <ShapeFix_Edge.hxx>
#include <ShapeExtend_Status.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <XSAlgo_ShapeProcessor.hxx>
#include <gp_Ax3.hxx>
#include <gp.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
//==================================================================================================

std::pair<TopoDS_Edge, TopoDS_Face> makeFoldedProjectionPair(bool theBadEndpoints)
{
  NCollection_Array2<gp_Pnt> aSurfacePoles(1, 3, 1, 2);
  NCollection_Array1<double> aKnots(1, 3), aVKnots(1, 2);
  NCollection_Array1<int>    aMults(1, 3), aVMults(1, 2), aCurveMults(1, 3);
  for (size_t anIndex = 0; anIndex < 3; ++anIndex)
  {
    const double anX                   = double(anIndex) - 1.0;
    aSurfacePoles.ChangeAt(anIndex, 0) = gp_Pnt(anX, 0.0, std::abs(anX));
    aSurfacePoles.ChangeAt(anIndex, 1) = gp_Pnt(anX, 1.0, std::abs(anX));
    aKnots.ChangeAt(anIndex)           = double(anIndex);
    aMults.ChangeAt(anIndex)           = anIndex == 1 ? 1 : 2;
    aCurveMults.ChangeAt(anIndex)      = anIndex == 1 ? 2 : 3;
  }
  aVKnots.ChangeAt(0) = 0.0;
  aVKnots.ChangeAt(1) = 1.0;
  aVMults.Init(2);
  const occ::handle<Geom_Surface> aSurface =
    new Geom_BSplineSurface(aSurfacePoles, aKnots, aVKnots, aMults, aVMults, 1, 1);
  NCollection_Array1<gp_Pnt>      aCurvePoles(1, 5);
  NCollection_Array1<gp_Pnt2d>    aPCurvePoles(1, 5);
  constexpr std::array<double, 5> aYValues{0.2, 0.3, 0.5, 0.5, 0.8};
  for (size_t anIndex = 0; anIndex < 5; ++anIndex)
  {
    const double anX               = 0.5 * (double(anIndex) - 2.0);
    const double anOffset          = anIndex == 2 || theBadEndpoints ? 0.01 : 0.0;
    aCurvePoles.ChangeAt(anIndex)  = gp_Pnt(anX, aYValues[anIndex], std::abs(anX) + anOffset);
    aPCurvePoles.ChangeAt(anIndex) = gp_Pnt2d(anX + 1.0, aYValues[anIndex]);
  }
  const occ::handle<Geom_Curve> aCurve = new Geom_BSplineCurve(aCurvePoles, aKnots, aCurveMults, 2);
  const occ::handle<Geom2d_Curve> aPCurve =
    new Geom2d_BSplineCurve(aPCurvePoles, aKnots, aCurveMults, 2);
  BRepBuilderAPI_MakeEdge anEdgeMaker(aCurve, 0.0, 2.0);
  BRepBuilderAPI_MakeFace aFaceMaker(aSurface, 1.e-7);
  EXPECT_TRUE(anEdgeMaker.IsDone());
  EXPECT_TRUE(aFaceMaker.IsDone());
  if (!anEdgeMaker.IsDone() || !aFaceMaker.IsDone())
  {
    return {};
  }
  const TopoDS_Edge anEdge = anEdgeMaker.Edge();
  const TopoDS_Face aFace  = aFaceMaker.Face();
  BRep_Builder      aBuilder;
  aBuilder.UpdateEdge(anEdge, aPCurve, aFace, 1.e-7);
  aBuilder.Range(anEdge, aFace, 0.0, 2.0);
  return {anEdge, aFace};
}
} // namespace

//==================================================================================================

TEST(ShapeFix_EdgeFailureTest, FailedNormalProjectionDoesNotReportAddedPCurve)
{
  for (const bool isSeam : std::array<bool, 2>{false, true})
  {
    const auto [anOriginalEdge, aFace] = makeFoldedProjectionPair(false);
    ASSERT_FALSE(anOriginalEdge.IsNull());
    ASSERT_FALSE(aFace.IsNull());
    double                        aFirst, aLast;
    const occ::handle<Geom_Curve> aCurve = BRep_Tool::Curve(anOriginalEdge, aFirst, aLast);
    BRepBuilderAPI_MakeEdge       anEdgeMaker(aCurve, aFirst, aLast);
    ASSERT_TRUE(anEdgeMaker.IsDone());
    const TopoDS_Edge                    anEdge     = anEdgeMaker.Edge();
    const double                         aTolerance = BRep_Tool::Tolerance(anEdge);
    ShapeConstruct_ProjectCurveOnSurface aProjector;
    aProjector.Init(BRep_Tool::Surface(aFace), 1.e-4);
    occ::handle<Geom2d_Curve> aPCurve;
    // The two one-sided normal projections are 0.01 apart at the folded join.
    ASSERT_FALSE(aProjector.Perform(aCurve, aFirst, aLast, aPCurve));
    ASSERT_TRUE(aPCurve.IsNull());
    ShapeFix_Edge aFixer;
    EXPECT_FALSE(aFixer.FixAddPCurve(anEdge, aFace, isSeam, 1.e-4));
    EXPECT_TRUE(aFixer.Status(ShapeExtend_FAIL2));
    EXPECT_FALSE(aFixer.Status(ShapeExtend_DONE));
    EXPECT_FALSE(ShapeAnalysis_Edge().HasPCurve(anEdge, aFace));
    EXPECT_EQ(BRep_Tool::Tolerance(anEdge), aTolerance);
    EXPECT_EQ(BRep_Tool::Curve(anEdge, aFirst, aLast), aCurve);
    EXPECT_EQ(aFirst, 0.0);
    EXPECT_EQ(aLast, 2.0);
  }
}

//==================================================================================================

TEST(XSAlgo_PCFailureTest, FailedReplacementKeepsMeasuredExistingPCurve)
{
  const auto [anEdge, aFace] = makeFoldedProjectionPair(false);
  ASSERT_FALSE(anEdge.IsNull());
  ASSERT_FALSE(aFace.IsNull());
  double                        aFirst, aLast;
  const occ::handle<Geom_Curve> aCurve      = BRep_Tool::Curve(anEdge, aFirst, aLast);
  bool                          isCorrected = false;
  EXPECT_NO_THROW(isCorrected = XSAlgo_ShapeProcessor::CheckPCurve(anEdge, aFace, 1.e-4, false));
  EXPECT_TRUE(isCorrected);
  const occ::handle<Geom2d_Curve> aPCurve = BRep_Tool::CurveOnSurface(anEdge, aFace, aFirst, aLast);
  ASSERT_FALSE(aPCurve.IsNull());
  const occ::handle<Geom_Surface> aSurface     = BRep_Tool::Surface(aFace);
  double                          aMaxDistance = 0.0;
  for (int anIndex = 0; anIndex <= 100; ++anIndex)
  {
    const double   aParameter = 2.0 * anIndex / 100.0;
    const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
    aMaxDistance =
      std::max(aMaxDistance,
               aCurve->EvalD0(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())));
  }
  EXPECT_GT(aMaxDistance, 1.e-4);
  EXPECT_LE(aMaxDistance, BRep_Tool::Tolerance(anEdge));
  EXPECT_LT(BRep_Tool::Tolerance(anEdge), 0.02);
  EXPECT_EQ(BRep_Tool::Curve(anEdge, aFirst, aLast), aCurve);
  EXPECT_EQ(aFirst, 0.0);
  EXPECT_EQ(aLast, 2.0);
}

//==================================================================================================

TEST(XSAlgo_PCFailureTest, InvalidExistingEndpointsStillDropPCurve)
{
  const auto [anEdge, aFace] = makeFoldedProjectionPair(true);
  ASSERT_FALSE(anEdge.IsNull());
  ASSERT_FALSE(aFace.IsNull());
  EXPECT_FALSE(XSAlgo_ShapeProcessor::CheckPCurve(anEdge, aFace, 1.e-4, false));
  EXPECT_FALSE(ShapeAnalysis_Edge().HasPCurve(anEdge, aFace));
}

//==================================================================================================

TEST(ShapeFix_EdgeFailureTest, SuccessfulProjectionReportsAddedPCurve)
{
  const occ::handle<Geom_Surface> aSurface = new Geom_CylindricalSurface(gp_Ax3(), 1.0);
  BRepBuilderAPI_MakeFace         aFaceMaker(aSurface, 0.0, 6.0, 0.0, 2.0, 1.e-7);
  BRepBuilderAPI_MakeEdge         anEdgeMaker(gp_Lin(gp_Pnt(1.0, 0.0, 0.0), gp::DZ()), 0.0, 1.0);
  ASSERT_TRUE(anEdgeMaker.IsDone());
  ASSERT_TRUE(aFaceMaker.IsDone());
  ShapeFix_Edge aFixer;
  EXPECT_TRUE(aFixer.FixAddPCurve(anEdgeMaker.Edge(), aFaceMaker.Face(), false, 1.e-4));
  EXPECT_TRUE(aFixer.Status(ShapeExtend_DONE1));
  EXPECT_FALSE(aFixer.Status(ShapeExtend_FAIL));
  EXPECT_TRUE(ShapeAnalysis_Edge().HasPCurve(anEdgeMaker.Edge(), aFaceMaker.Face()));
}
