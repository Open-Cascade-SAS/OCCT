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

#include <GeomAdaptor_Surface.hxx>
#include <Adaptor3d_TopolTool.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_Line.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SphericalSurface.hxx>
#include <IntCurveSurface_ThePolyhedronOfHInter.hxx>
#include <IntCurveSurface_HInter.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <Precision.hxx>
#include <Standard_OutOfRange.hxx>
#include <gp_Ax3.hxx>
#include <gp_Ax1.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <gtest/gtest.h>

static occ::handle<GeomAdaptor_Surface> makeTestPlane()
{
  gp_Ax3                  anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(anAxis);
  return new GeomAdaptor_Surface(aPlane, -1., 1., -1., 1.);
}

// Regression test for bug #55: singularity flags must be initialized to false.
TEST(IntCurveSurface_ThePolyhedronOfHInter, SingularityFlags_InitializedFalse)
{
  occ::handle<GeomAdaptor_Surface>      aSurf = makeTestPlane();
  IntCurveSurface_ThePolyhedronOfHInter aPoly(aSurf, 3, 3, -1., -1., 1., 1.);

  EXPECT_FALSE(aPoly.HasUMinSingularity());
  EXPECT_FALSE(aPoly.HasUMaxSingularity());
  EXPECT_FALSE(aPoly.HasVMinSingularity());
  EXPECT_FALSE(aPoly.HasVMaxSingularity());
}

// Singularity setters should update the flags.
TEST(IntCurveSurface_ThePolyhedronOfHInter, SingularitySetters_UpdateFlags)
{
  occ::handle<GeomAdaptor_Surface>      aSurf = makeTestPlane();
  IntCurveSurface_ThePolyhedronOfHInter aPoly(aSurf, 3, 3, -1., -1., 1., 1.);

  aPoly.UMinSingularity(true);
  EXPECT_TRUE(aPoly.HasUMinSingularity());
  EXPECT_FALSE(aPoly.HasUMaxSingularity());

  aPoly.VMaxSingularity(true);
  EXPECT_TRUE(aPoly.HasVMaxSingularity());
  EXPECT_FALSE(aPoly.HasVMinSingularity());
}

// Basic construction produces valid polyhedron.
TEST(IntCurveSurface_ThePolyhedronOfHInter, BasicConstruction_ValidMesh)
{
  occ::handle<GeomAdaptor_Surface>      aSurf = makeTestPlane();
  IntCurveSurface_ThePolyhedronOfHInter aPoly(aSurf, 4, 4, -1., -1., 1., 1.);

  int nbU = 0, nbV = 0;
  aPoly.Size(nbU, nbV);
  EXPECT_EQ(nbU, 4);
  EXPECT_EQ(nbV, 4);
  EXPECT_EQ(aPoly.NbTriangles(), 4 * 4 * 2);
  EXPECT_EQ(aPoly.NbPoints(), (4 + 1) * (4 + 1));
}

// Regression test for bug #58: parameter-array constructor with minimum-size arrays
// must not cause division by zero (arrays of length 2 give nbdelta = 1).
TEST(IntCurveSurface_ThePolyhedronOfHInter, ParamArrayConstructor_MinimumSize)
{
  occ::handle<GeomAdaptor_Surface> aSurf = makeTestPlane();

  NCollection_Array1<double> aUpars(1, 2);
  aUpars(1) = -1.0;
  aUpars(2) = 1.0;

  NCollection_Array1<double> aVpars(1, 2);
  aVpars(1) = -1.0;
  aVpars(2) = 1.0;

  IntCurveSurface_ThePolyhedronOfHInter aPoly(aSurf, aUpars, aVpars);

  int nbU = 0, nbV = 0;
  aPoly.Size(nbU, nbV);
  EXPECT_GE(nbU, 1);
  EXPECT_GE(nbV, 1);
  EXPECT_GT(aPoly.NbTriangles(), 0);
}

// Regression test for constructor validation added for invalid explicit parameter arrays.
TEST(IntCurveSurface_ThePolyhedronOfHInter, ParamArrayConstructor_RejectsSingleValueArrays)
{
#ifndef No_Exception
  occ::handle<GeomAdaptor_Surface> aSurf = makeTestPlane();

  NCollection_Array1<double> aUpars(1, 1);
  aUpars(1) = 0.0;

  NCollection_Array1<double> aVpars(1, 2);
  aVpars(1) = -1.0;
  aVpars(2) = 1.0;

  EXPECT_THROW(IntCurveSurface_ThePolyhedronOfHInter(aSurf, aUpars, aVpars), Standard_OutOfRange);

  NCollection_Array1<double> aValidUpars(1, 2);
  aValidUpars(1) = -1.0;
  aValidUpars(2) = 1.0;

  NCollection_Array1<double> aSingleVpars(1, 1);
  aSingleVpars(1) = 0.0;

  EXPECT_THROW(IntCurveSurface_ThePolyhedronOfHInter(aSurf, aValidUpars, aSingleVpars),
               Standard_OutOfRange);
#endif
}

// PlaneEquation for a valid triangle must produce finite results.
TEST(IntCurveSurface_ThePolyhedronOfHInter, PlaneEquation_FiniteResults)
{
  occ::handle<GeomAdaptor_Surface>      aSurf = makeTestPlane();
  IntCurveSurface_ThePolyhedronOfHInter aPoly(aSurf, 3, 3, -1., -1., 1., 1.);

  gp_XYZ aNormal;
  double aPolarDist = 0.0;
  aPoly.PlaneEquation(1, aNormal, aPolarDist);

  EXPECT_TRUE(std::isfinite(aNormal.X()));
  EXPECT_TRUE(std::isfinite(aNormal.Y()));
  EXPECT_TRUE(std::isfinite(aNormal.Z()));
  EXPECT_TRUE(std::isfinite(aPolarDist));
}

namespace
{
//==================================================================================================

occ::handle<Geom_BSplineSurface> makeSamplingPatch(const double theWidth,
                                                   const double theULast = 1.0)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  aPoles(1, 1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2, 1) = gp_Pnt(theWidth, 0.0, 0.0);
  aPoles(1, 2) = gp_Pnt(0.0, 1.0, 0.0);
  aPoles(2, 2) = gp_Pnt(theWidth, 1.0, 0.0);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<double> aUKnots(1, 2);
  aUKnots(1) = 0.0;
  aUKnots(2) = theULast;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(2);
  return new Geom_BSplineSurface(aPoles, aUKnots, aKnots, aMults, aMults, 1, 1);
}
} // namespace

//==================================================================================================

TEST(Adaptor3d_TopolToolTest, BSplineSampling_SubResolutionUStrip_PreservesFullBounds)
{
  const double                           aFirst = 0.5;
  const double                           aLast  = std::nextafter(aFirst, 1.0);
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(makeSamplingPatch(1.0), aFirst, aLast, 0.0, 1.0);
  ASSERT_LT(aLast - aFirst, aSurface->UResolution(Precision::Confusion()));

  Adaptor3d_TopolTool aTool(aSurface);
  aTool.SamplePnts(Precision::Confusion(), 40, 40);
  ASSERT_GE(aTool.NbSamplesU(), 40);
  NCollection_Array1<double> aParameters(1, aTool.NbSamplesU());
  aTool.UParameters(aParameters);
  double aMinU = aLast;
  double aMaxU = aFirst;
  for (const double aU : aParameters)
  {
    EXPECT_GE(aU, aFirst);
    EXPECT_LE(aU, aLast);
    EXPECT_LE(aSurface->EvalD0(aU, 0.0).Distance(gp_Pnt(aU, 0.0, 0.0)), Precision::Confusion());
    aMinU = std::min(aMinU, aU);
    aMaxU = std::max(aMaxU, aU);
  }
  EXPECT_EQ(aMinU, aFirst);
  EXPECT_EQ(aMaxU, aLast);
}

//==================================================================================================

TEST(Adaptor3d_TopolToolTest, BSplineSampling_SubResolutionVStrip_PreservesFullBounds)
{
  const double                           aFirst = 0.5;
  const double                           aLast  = std::nextafter(aFirst, 1.0);
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(makeSamplingPatch(1.0), 0.0, 1.0, aFirst, aLast);
  ASSERT_LT(aLast - aFirst, aSurface->VResolution(Precision::Confusion()));

  Adaptor3d_TopolTool aTool(aSurface);
  aTool.SamplePnts(Precision::Confusion(), 40, 40);
  ASSERT_GE(aTool.NbSamplesV(), 40);
  NCollection_Array1<double> aParameters(1, aTool.NbSamplesV());
  aTool.VParameters(aParameters);
  double aMinV = aLast;
  double aMaxV = aFirst;
  for (const double aV : aParameters)
  {
    EXPECT_GE(aV, aFirst);
    EXPECT_LE(aV, aLast);
    aMinV = std::min(aMinV, aV);
    aMaxV = std::max(aMaxV, aV);
  }
  EXPECT_EQ(aMinV, aFirst);
  EXPECT_EQ(aMaxV, aLast);
}

//==================================================================================================

TEST(Adaptor3d_TopolToolTest, BSplineSampling_NarrowParameterWithLargeGeometry_RetainsSampling)
{
  const double                           aLast = 1.e-14;
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(makeSamplingPatch(100.0, aLast), 0.0, aLast, 0.0, 1.0);
  ASSERT_GT(aLast, aSurface->UResolution(Precision::Confusion()));
  EXPECT_NEAR(aSurface->EvalD0(aLast, 0.0).X(), 100.0, Precision::Confusion());

  Adaptor3d_TopolTool aTool(aSurface);
  aTool.SamplePnts(Precision::Confusion(), 40, 40);
  ASSERT_GE(aTool.NbSamplesU(), 40);
  NCollection_Array1<double> aParameters(1, aTool.NbSamplesU());
  aTool.UParameters(aParameters);
  EXPECT_EQ(aParameters.First(), 0.0);
  EXPECT_EQ(aParameters.Last(), aLast);
  EXPECT_NEAR(aSurface->EvalD0(aParameters.Last(), 0.0).X(), 100.0, Precision::Confusion());
  for (const double aU : aParameters)
  {
    EXPECT_NEAR(aSurface->EvalD0(aU, 0.0).X(), 100.0 * (aU / aLast), Precision::Confusion());
  }
}

//==================================================================================================

TEST(IntCurveSurface_ThePolyhedronOfHInter,
     Intersection_NarrowParameterStrip_RetainsInteriorAndBoundaryHits)
{
  const double                           aFirst = 0.0;
  const double                           aLast  = 1.e-12;
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(makeSamplingPatch(1.0, aLast), aFirst, aLast, 0.0, 1.0);
  const std::array<double, 3> anXValues = {0.0, 0.5, 1.0};
  for (const double aX : anXValues)
  {
    const occ::handle<Geom_Line> aLine =
      new Geom_Line(gp_Ax1(gp_Pnt(aX, 0.5, 0.0), gp_Dir(0.0, 0.0, 1.0)));
    const occ::handle<GeomAdaptor_Curve> aCurve = new GeomAdaptor_Curve(aLine, -1.0, 1.0);
    IntCurveSurface_HInter               anIntersection;
    anIntersection.Perform(aCurve, aSurface);
    ASSERT_TRUE(anIntersection.IsDone());
    ASSERT_GT(anIntersection.NbPoints(), 0);
    EXPECT_LE(anIntersection.Point(1).Pnt().Distance(gp_Pnt(aX, 0.5, 0.0)), Precision::Confusion());
  }
  const occ::handle<Geom_Line> anOutsideLine = new Geom_Line(
    gp_Ax1(gp_Pnt(1.0 + 10.0 * Precision::Confusion(), 0.5, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<GeomAdaptor_Curve> anOutsideCurve =
    new GeomAdaptor_Curve(anOutsideLine, -1.0, 1.0);
  IntCurveSurface_HInter anOutsideIntersection;
  anOutsideIntersection.Perform(anOutsideCurve, aSurface);
  ASSERT_TRUE(anOutsideIntersection.IsDone());
  EXPECT_EQ(anOutsideIntersection.NbPoints(), 0);
}
