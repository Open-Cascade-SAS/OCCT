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

#include <gtest/gtest.h>

#include <GeomAPI_IntCS.hxx>
#include <gp.hxx>
#include <Geom_Plane.hxx>
#include <Geom_Line.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Precision.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Parabola.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <Geom_SurfaceOfRevolution.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <cmath>
#include <utility>

namespace
{
static occ::handle<Geom_Curve> makeOCC26979Curve()
{
  const occ::handle<Geom_Parabola> aParabola =
    new Geom_Parabola(gp_Ax2(gp_Pnt(-5.0, -1.0, 0.25), gp_Dir(0.0, 0.0, 1.0)), 0.25);
  return new Geom_TrimmedCurve(aParabola, 0.0, 1000.0);
}

static void expectOCC26979Intersection(const occ::handle<Geom_Surface>& theSurface)
{
  GeomAPI_IntCS anIntersection(makeOCC26979Curve(), theSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_GT(anIntersection.NbPoints() + anIntersection.NbSegments(), 0);
}

static occ::handle<Geom_BezierSurface> makeOCC26979BezierSurface()
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  aPoles(1, 1) = gp_Pnt(-4.0, 0.0, -1.0);
  aPoles(2, 1) = gp_Pnt(-4.0, 1.0, 0.0);
  aPoles(3, 1) = gp_Pnt(-4.0, 0.0, 1.0);
  aPoles(1, 2) = gp_Pnt(-3.0, 1.0, -1.0);
  aPoles(2, 2) = gp_Pnt(-3.0, 2.0, 0.0);
  aPoles(3, 2) = gp_Pnt(-3.0, 1.0, 1.0);
  aPoles(1, 3) = gp_Pnt(-2.0, 0.0, -1.0);
  aPoles(2, 3) = gp_Pnt(-2.0, 1.0, 0.0);
  aPoles(3, 3) = gp_Pnt(-2.0, 0.0, 1.0);
  return new Geom_BezierSurface(aPoles);
}

static occ::handle<Geom_BSplineSurface> makeOCC26979BSplineSurface()
{
  NCollection_Array1<double> aUKnots(1, 5), aVKnots(1, 5);
  NCollection_Array1<int>    aUMultiplicities(1, 5), aVMultiplicities(1, 5);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    aUKnots(anIndex)          = anIndex - 1;
    aVKnots(anIndex)          = anIndex - 1;
    aUMultiplicities(anIndex) = 1;
    aVMultiplicities(anIndex) = 1;
  }

  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  aPoles(1, 1) = gp_Pnt(-3.0, 0.5, -1.0);
  aPoles(2, 1) = gp_Pnt(-2.0, 0.5, 0.0);
  aPoles(3, 1) = gp_Pnt(-3.0, 0.5, 1.0);
  aPoles(1, 2) = gp_Pnt(-2.0, 1.5, -1.0);
  aPoles(2, 2) = gp_Pnt(-1.0, 1.5, 0.0);
  aPoles(3, 2) = gp_Pnt(-2.0, 1.5, 1.0);
  aPoles(1, 3) = gp_Pnt(-3.0, 2.5, -1.0);
  aPoles(2, 3) = gp_Pnt(-2.0, 2.5, 0.0);
  aPoles(3, 3) = gp_Pnt(-3.0, 2.5, 1.0);

  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  for (int aU = 1; aU <= 3; ++aU)
  {
    for (int aV = 1; aV <= 3; ++aV)
    {
      aWeights(aU, aV) = 1.0;
    }
  }
  return new Geom_BSplineSurface(aPoles,
                                 aWeights,
                                 aUKnots,
                                 aVKnots,
                                 aUMultiplicities,
                                 aVMultiplicities,
                                 1,
                                 1);
}

static occ::handle<Geom_SurfaceOfRevolution> makeOCC26979RevolutionSurface()
{
  const occ::handle<Geom_Circle> aCircle =
    new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, -1.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                    3.0);
  const occ::handle<Geom_TrimmedCurve> aTrimmedCircle =
    new Geom_TrimmedCurve(aCircle, -M_PI / 2.0, M_PI / 2.0);
  return new Geom_SurfaceOfRevolution(aTrimmedCircle,
                                      gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
}
} // namespace

// Migrated from tests/lowalgos/intcs/bug26979.
TEST(GeomAPI_IntCSTest, OCC26979_ParabolaBezierSurface)
{
  expectOCC26979Intersection(makeOCC26979BezierSurface());
}

// Migrated from tests/lowalgos/intcs/bug26979.
TEST(GeomAPI_IntCSTest, OCC26979_ParabolaBSplineSurface)
{
  expectOCC26979Intersection(makeOCC26979BSplineSurface());
}

// Migrated from tests/lowalgos/intcs/bug26979.
TEST(GeomAPI_IntCSTest, OCC26979_ParabolaTorus)
{
  expectOCC26979Intersection(
    new Geom_ToroidalSurface(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 3.0, 1.0));
}

// Migrated from tests/lowalgos/intcs/bug26979.
TEST(GeomAPI_IntCSTest, OCC26979_ParabolaLinearExtrusion)
{
  const occ::handle<Geom_Circle> aCircle =
    new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 4.0);
  expectOCC26979Intersection(new Geom_SurfaceOfLinearExtrusion(aCircle, gp_Dir(0.0, 0.0, 1.0)));
}

// Migrated from tests/lowalgos/intcs/bug26979.
TEST(GeomAPI_IntCSTest, OCC26979_ParabolaRevolution)
{
  expectOCC26979Intersection(makeOCC26979RevolutionSurface());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, CircleInPlaneReturnsOverlapSegment)
{
  const occ::handle<Geom_Curve> aCurve =
    new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 2.0);
  const occ::handle<Geom_Surface> aSurface =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbPoints(), 0);
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_TRUE(aSegment->IsClosed());
  EXPECT_NEAR(aSegment->FirstParameter(), 0.0, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 2.0 * M_PI, Precision::PConfusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, TrimmedLineInPlaneRetainsOverlapBounds)
{
  const occ::handle<Geom_Curve> aBasis =
    new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const occ::handle<Geom_Curve>   aCurve = new Geom_TrimmedCurve(aBasis, -1.0, 3.0);
  const occ::handle<Geom_Surface> aSurface =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbPoints(), 0);
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_NEAR(aSegment->FirstParameter(), -1.0, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 3.0, Precision::PConfusion());
  double aU1 = 0.0, aV1 = 0.0, aU2 = 0.0, aV2 = 0.0;
  anIntersection.Parameters(1, aU1, aV1, aU2, aV2);
  EXPECT_NEAR(aSurface->EvalD0(aU1, aV1).Distance(aSegment->EvalD0(-1.0)),
              0.0,
              Precision::Confusion());
  EXPECT_NEAR(aSurface->EvalD0(aU2, aV2).Distance(aSegment->EvalD0(3.0)),
              0.0,
              Precision::Confusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, TrimmedLineOnCylinderReturnsOverlapSegment)
{
  const occ::handle<Geom_Curve> aBasis =
    new Geom_Line(gp_Pnt(2.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0));
  const occ::handle<Geom_Curve>   aCurve = new Geom_TrimmedCurve(aBasis, -1.0, 3.0);
  const occ::handle<Geom_Surface> aSurface =
    new Geom_CylindricalSurface(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 2.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbPoints(), 0);
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_NEAR(aSegment->FirstParameter(), -1.0, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 3.0, Precision::PConfusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, UnboundedCoplanarLineReturnsOverlapSegment)
{
  const occ::handle<Geom_Curve> aCurve =
    new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_TRUE(Precision::IsNegativeInfinite(aSegment->FirstParameter()));
  EXPECT_TRUE(Precision::IsPositiveInfinite(aSegment->LastParameter()));
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, TrimmedPlaneClipsCoplanarLineOverlap)
{
  const occ::handle<Geom_Curve> aBasis =
    new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const occ::handle<Geom_Curve>   aCurve = new Geom_TrimmedCurve(aBasis, -3.0, 3.0);
  const occ::handle<Geom_Surface> aPlane =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(aPlane, -1.0, 1.0, -2.0, 2.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_NEAR(aSegment->FirstParameter(), -1.0, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 1.0, Precision::PConfusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, DisjointParallelLineHasNoOverlap)
{
  const occ::handle<Geom_Curve> aCurve =
    new Geom_Line(gp_Pnt(0.0, 0.0, 1.0), gp_Dir(1.0, 0.0, 0.0));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbPoints(), 0);
  EXPECT_EQ(anIntersection.NbSegments(), 0);
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, BezierOverlapRetainsNativeParametersAfterClipping)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 2);
  aPoles(1)                              = gp_Pnt(-3.0, 0.0, 0.0);
  aPoles(2)                              = gp_Pnt(3.0, 0.0, 0.0);
  const occ::handle<Geom_Curve>   aCurve = new Geom_BezierCurve(aPoles);
  const occ::handle<Geom_Surface> aPlane =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(aPlane, -1.0, 1.0, -2.0, 2.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_NEAR(aSegment->FirstParameter(), 1.0 / 3.0, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 2.0 / 3.0, Precision::PConfusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, OverlapInsideTrimmedPlaneKeepsCompleteCurve)
{
  const occ::handle<Geom_Curve> aBasis =
    new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const occ::handle<Geom_Curve>   aCurve = new Geom_TrimmedCurve(aBasis, -0.5, 0.5);
  const occ::handle<Geom_Surface> aPlane =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(aPlane, -1.0, 1.0, -2.0, 2.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_NEAR(aSegment->FirstParameter(), -0.5, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 0.5, Precision::PConfusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, CurveOnTrimmedPlaneBoundaryKeepsOverlap)
{
  const occ::handle<Geom_Curve> aBasis =
    new Geom_Line(gp_Pnt(0.0, -2.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const occ::handle<Geom_Curve>   aCurve = new Geom_TrimmedCurve(aBasis, -3.0, 3.0);
  const occ::handle<Geom_Surface> aPlane =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(aPlane, -1.0, 1.0, -2.0, 2.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_NEAR(aSegment->FirstParameter(), -1.0, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 1.0, Precision::PConfusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, TrimmedPeriodicSurfaceKeepsBothSeamIntervals)
{
  const occ::handle<Geom_Curve> aCurve =
    new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 2.0);
  const occ::handle<Geom_Surface> aCylinder =
    new Geom_CylindricalSurface(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 2.0);
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(aCylinder, 5.0, 7.0, -1.0, 1.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbSegments(), 2);
  NCollection_Array1<double> aFirst(1, 2), aLast(1, 2);
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(anIndex);
    ASSERT_FALSE(aSegment.IsNull());
    aFirst(anIndex) = aSegment->FirstParameter();
    aLast(anIndex)  = aSegment->LastParameter();
  }
  if (aFirst(1) > aFirst(2))
  {
    std::swap(aFirst(1), aFirst(2));
    std::swap(aLast(1), aLast(2));
  }
  EXPECT_NEAR(aFirst(1), 0.0, Precision::PConfusion());
  EXPECT_NEAR(aLast(1), 7.0 - 2.0 * M_PI, Precision::PConfusion());
  EXPECT_NEAR(aFirst(2), 5.0, Precision::PConfusion());
  EXPECT_NEAR(aLast(2), 2.0 * M_PI, Precision::PConfusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, ReversedOverlapKeepsBothParameterCharts)
{
  const occ::handle<Geom_Curve> aBasis =
    new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const occ::handle<Geom_Curve>   aTrimmed = new Geom_TrimmedCurve(aBasis, -1.0, 3.0);
  const occ::handle<Geom_Curve>   aCurve   = aTrimmed->Reversed();
  const occ::handle<Geom_Surface> aPlane =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(aPlane, -0.25, 0.75, -2.0, 2.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_NEAR(aSegment->FirstParameter(), -0.75, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 0.25, Precision::PConfusion());
  double aU1 = 0.0, aV1 = 0.0, aU2 = 0.0, aV2 = 0.0;
  anIntersection.Parameters(1, aU1, aV1, aU2, aV2);
  EXPECT_NEAR(aU1, 0.75, Precision::PConfusion());
  EXPECT_NEAR(aU2, -0.25, Precision::PConfusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, CoplanarCurveOutsideTrimmedDomainHasNoOverlap)
{
  const occ::handle<Geom_Curve> aBasis =
    new Geom_Line(gp_Pnt(0.0, 3.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const occ::handle<Geom_Curve>   aCurve = new Geom_TrimmedCurve(aBasis, -3.0, 3.0);
  const occ::handle<Geom_Surface> aPlane =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(aPlane, -1.0, 1.0, -2.0, 2.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbPoints(), 0);
  EXPECT_EQ(anIntersection.NbSegments(), 0);
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, TrimmedPlaneRetainsIsolatedBoundaryContact)
{
  const occ::handle<Geom_Curve> aCurve =
    new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 2.0);
  const occ::handle<Geom_Surface> aPlane =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(aPlane, 2.0, 3.0, -1.0, 1.0);
  const GeomAPI_IntCS anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbSegments(), 0);
  ASSERT_EQ(anIntersection.NbPoints(), 1);
  EXPECT_NEAR(anIntersection.Point(1).Distance(gp_Pnt(2.0, 0.0, 0.0)), 0.0, Precision::Confusion());
}

//==================================================================================================

TEST(GeomAPI_IntCSTest, CircleThroughSpherePolesReturnsOneOverlapSegment)
{
  // Great circle in plane X = 0 passes through both poles of sphere.
  const occ::handle<Geom_Curve> aCurve =
    new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)), 2.0);
  const occ::handle<Geom_Surface> aSurface = new Geom_SphericalSurface(gp_Ax3(), 2.0);
  const GeomAPI_IntCS             anIntersection(aCurve, aSurface);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbPoints(), 0);
  ASSERT_EQ(anIntersection.NbSegments(), 1);
  const occ::handle<Geom_Curve> aSegment = anIntersection.Segment(1);
  ASSERT_FALSE(aSegment.IsNull());
  EXPECT_NEAR(aSegment->FirstParameter(), 0.0, Precision::PConfusion());
  EXPECT_NEAR(aSegment->LastParameter(), 2.0 * M_PI, Precision::PConfusion());
  double aU1 = 0.0, aV1 = 0.0, aU2 = 0.0, aV2 = 0.0;
  anIntersection.Parameters(1, aU1, aV1, aU2, aV2);
  EXPECT_NEAR(aSurface->EvalD0(aU1, aV1).Distance(aSegment->EvalD0(aSegment->FirstParameter())),
              0.0,
              Precision::Confusion());
  EXPECT_NEAR(aSurface->EvalD0(aU2, aV2).Distance(aSegment->EvalD0(aSegment->LastParameter())),
              0.0,
              Precision::Confusion());
}
