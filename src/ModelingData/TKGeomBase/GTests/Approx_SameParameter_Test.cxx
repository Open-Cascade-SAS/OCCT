// Copyright (c) 2026 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.

#include <Adaptor3d_Curve.hxx>
#include <Adaptor3d_CurveOnSurface.hxx>
#include <Approx_SameParameter.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_Plane.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Pnt2d.hxx>
#include <gtest/gtest.h>
#include <limits>

namespace
{
//=================================================================================================

//! Returns the tolerance reached by Approx_SameParameter for a quadratic pcurve on a plane. The 3D
//! curve is the pcurve itself, so every point where the pcurve can be evaluated is at distance 0.
//! The first and the last pole only act on the spans [0, 0.01] and [0.99, 1], which hold no sample
//! of Approx_SameParameter besides the end parameters.
double reachedTolerance(const double theFirstPoleX, const double theLastPoleX)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 5);
  aPoles(1) = gp_Pnt2d(theFirstPoleX, 0.0);
  aPoles(2) = gp_Pnt2d(0.2, 0.1);
  aPoles(3) = gp_Pnt2d(0.5, 0.0);
  aPoles(4) = gp_Pnt2d(0.8, 0.1);
  aPoles(5) = gp_Pnt2d(theLastPoleX, 0.2);
  NCollection_Array1<double> aKnots(1, 4);
  aKnots(1) = 0.0;
  aKnots(2) = 0.01;
  aKnots(3) = 0.99;
  aKnots(4) = 1.0;
  NCollection_Array1<int> aMults(1, 4);
  aMults(1) = 3;
  aMults(2) = 1;
  aMults(3) = 1;
  aMults(4) = 3;
  const occ::handle<Geom2d_BSplineCurve> aPCurve =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 2);
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_Plane(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const occ::handle<Adaptor3d_Curve> aCurve3d =
    new Adaptor3d_CurveOnSurface(new Geom2dAdaptor_Curve(aPCurve), aSurface);
  const Approx_SameParameter aSameParameter(aCurve3d, aPCurve, aSurface, 1.0e-7);
  return aSameParameter.TolReached();
}
} // namespace

TEST(ApproxSameParameterTest, PCurveFiniteEverywhere_ReachesSmallTolerance)
{
  EXPECT_LE(reachedTolerance(0.0, 1.0), 1.0e-6);
}

TEST(ApproxSameParameterTest, PCurveInfiniteAtLastParameter_ToleranceIsNotSmall)
{
  EXPECT_GT(reachedTolerance(0.0, std::numeric_limits<double>::infinity()), 1.0);
}

TEST(ApproxSameParameterTest, PCurveNotANumberAtLastParameter_ToleranceIsNotSmall)
{
  EXPECT_GT(reachedTolerance(0.0, std::numeric_limits<double>::quiet_NaN()), 1.0);
}

TEST(ApproxSameParameterTest, PCurveNotANumberAtFirstParameter_ToleranceIsNotSmall)
{
  EXPECT_GT(reachedTolerance(std::numeric_limits<double>::quiet_NaN(), 1.0), 1.0);
}
