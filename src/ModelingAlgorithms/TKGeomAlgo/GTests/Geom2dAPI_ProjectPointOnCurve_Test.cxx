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

#include <Geom2dAPI_ProjectPointOnCurve.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Ax2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{

//==================================================================================================

occ::handle<Geom2d_BSplineCurve> spline()
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 2.;
  aKnots(2) = 5.;
  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;
  return new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 2);
}
} // namespace

//==================================================================================================

TEST(Geom2dAPI_ProjectPointOnCurveTest, LineAndBoundedCircleKeepParameters)
{
  const occ::handle<Geom2d_Line> aLine = new Geom2d_Line(gp_Pnt2d(1, 2), gp_Dir2d(1, 0));
  Geom2dAPI_ProjectPointOnCurve  aLineProjection(gp_Pnt2d(4, 7), aLine);
  ASSERT_EQ(aLineProjection.NbPoints(), 1);
  EXPECT_NEAR(aLineProjection.LowerDistanceParameter(), 3., 1.e-12);
  EXPECT_NEAR(aLineProjection.NearestPoint().Distance(gp_Pnt2d(4, 2)), 0., 1.e-12);
  aLineProjection.Init(gp_Pnt2d(1.5, 7), aLine, 0., 1.);
  ASSERT_EQ(aLineProjection.NbPoints(), 1);
  EXPECT_NEAR(aLineProjection.LowerDistanceParameter(), .5, 1.e-12);
  const occ::handle<Geom2d_Circle>    aCircle = new Geom2d_Circle(gp_Ax2d(), 2.);
  const Geom2dAPI_ProjectPointOnCurve aCircleProjection(gp_Pnt2d(-3, 0), aCircle, M_PI / 2, M_PI);
  ASSERT_GT(aCircleProjection.NbPoints(), 0);
  EXPECT_NEAR(aCircleProjection.LowerDistanceParameter(), M_PI, 1.e-12);
  EXPECT_NEAR(aCircleProjection.NearestPoint().Distance(gp_Pnt2d(-2, 0)), 0., 1.e-12);
}

//==================================================================================================

TEST(Geom2dAPI_ProjectPointOnCurveTest, ReinitializationResetsResultsAcrossCurveKinds)
{
  const occ::handle<Geom2d_Line>   aLine   = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));
  const occ::handle<Geom2d_Circle> aCircle = new Geom2d_Circle(gp_Ax2d(), 2.);
  const auto                       aSpline = spline();
  Geom2dAPI_ProjectPointOnCurve    aProjection;
  EXPECT_EQ(aProjection.NbPoints(), 0);
  for (int i = 0; i < 10; ++i)
  {
    aProjection.Init(gp_Pnt2d(3, 0), aCircle);
    ASSERT_GT(aProjection.NbPoints(), 0);
    EXPECT_NEAR(aProjection.LowerDistanceParameter(), 0., 1.e-12);
    aProjection.Init(gp_Pnt2d(0, 0), aCircle);
    EXPECT_EQ(aProjection.NbPoints(), 0);
    aProjection.Init(gp_Pnt2d(.5, 2), aLine);
    ASSERT_EQ(aProjection.NbPoints(), 1);
    EXPECT_NEAR(aProjection.LowerDistanceParameter(), .5, 1.e-12);
    aProjection.Init(gp_Pnt2d(1, 2), aSpline);
    ASSERT_GT(aProjection.NbPoints(), 0);
    EXPECT_NEAR(aProjection.LowerDistanceParameter(), 3.5, 1.e-10);
    EXPECT_NEAR(aProjection.NearestPoint().Distance(gp_Pnt2d(1, .5)), 0., 1.e-10);
    aProjection.Init(gp_Pnt2d(0, 0), aCircle);
    EXPECT_EQ(aProjection.NbPoints(), 0);
  }
}
