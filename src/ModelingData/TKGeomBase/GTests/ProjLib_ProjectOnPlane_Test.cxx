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

#include <ProjLib_ProjectOnPlane.hxx>

#include <GeomAdaptor_Curve.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_Line.hxx>
#include <Geom_OffsetCurve.hxx>
#include <gp.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Elips.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <cmath>

//==================================================================================================

TEST(ProjLib_ProjectOnPlaneTest, LoadExact_Line_ReturnsResult)
{
  ProjLib_ProjectOnPlane aProjection(gp::XOY());
  ASSERT_TRUE(
    aProjection.LoadExact(new GeomAdaptor_Curve(new Geom_Line(gp::OX()), 0.0, 1.0), 1.e-7));
  ASSERT_FALSE(aProjection.GetResult().IsNull());
  EXPECT_EQ(aProjection.GetType(), GeomAbs_Line);
}

//==================================================================================================

TEST(ProjLib_ProjectOnPlaneTest, LoadExact_TiltedCircle_KeepsAnalyticResult)
{
  const occ::handle<Geom_Circle> aCircle =
    new Geom_Circle(gp_Ax2(gp::Origin(), gp_Dir(0.0, 0.6, 0.8), gp::DX()), 2.0);
  ProjLib_ProjectOnPlane aProjection(gp::XOY());
  ASSERT_TRUE(aProjection.LoadExact(new GeomAdaptor_Curve(aCircle, -0.5, 1.2), 1.e-7, true));
  EXPECT_EQ(aProjection.GetType(), GeomAbs_Ellipse);
  EXPECT_DOUBLE_EQ(aProjection.FirstParameter(), -0.5);
  EXPECT_DOUBLE_EQ(aProjection.LastParameter(), 1.2);
}

//==================================================================================================

TEST(ProjLib_ProjectOnPlaneTest, LoadExact_OffsetCurve_ReturnsFalseWithoutResult)
{
  const occ::handle<Geom_OffsetCurve> anOffset =
    new Geom_OffsetCurve(new Geom_Circle(gp::XOY(), 2.0), 0.1, gp::DZ());
  ProjLib_ProjectOnPlane aProjection(gp::XOY());
  EXPECT_FALSE(aProjection.LoadExact(new GeomAdaptor_Curve(anOffset, 0.2, 2.0), 1.e-7));
  EXPECT_TRUE(aProjection.GetResult().IsNull());
}

//==================================================================================================

TEST(ProjLib_ProjectOnPlaneTest, Load_SkewEllipse_KeepsPointsDerivativesAndTraversal)
{
  for (const gp_Dir& aNormal : {gp_Dir(1., 2., 3.), gp_Dir(1., 2., -3.)})
  {
    for (const double aMajor : {1., 4.})
    {
      const gp_Ax2                  anAxes(gp::Origin(), aNormal, gp_Dir(1., -1., 0.));
      const occ::handle<Geom_Curve> aCurve = new Geom_Ellipse(anAxes, aMajor, 1.);
      ProjLib_ProjectOnPlane        aProjection(gp::XOY());
      aProjection.Load(new GeomAdaptor_Curve(aCurve, -2., 9.), 1.e-7, false);
      ASSERT_EQ(aProjection.GetType(), GeomAbs_Ellipse);
      const gp_Elips anEllipse = aProjection.Ellipse();
      // Projection scales area by normal component of plane axis.
      EXPECT_NEAR(anEllipse.MajorRadius() * anEllipse.MinorRadius(),
                  aMajor * std::abs(aNormal.Z()),
                  1.e-13);
      EXPECT_NEAR(aProjection.LastParameter() - aProjection.FirstParameter(), 11., 1.e-13);
      const double aPhase = aProjection.FirstParameter() + 2.;
      for (const double aU : {-2., -.3, 0., 2., 9.})
      {
        gp_Pnt aSource, aProjected;
        gp_Vec aSourceD1, aProjectedD1;
        aCurve->D1(aU, aSource, aSourceD1);
        aProjection.D1(aU + aPhase, aProjected, aProjectedD1);
        EXPECT_NEAR(aProjected.X(), aSource.X(), 1.e-12);
        EXPECT_NEAR(aProjected.Y(), aSource.Y(), 1.e-12);
        EXPECT_NEAR(aProjectedD1.X(), aSourceD1.X(), 1.e-12);
        EXPECT_NEAR(aProjectedD1.Y(), aSourceD1.Y(), 1.e-12);
      }
    }
  }
}

//==================================================================================================

TEST(ProjLib_ProjectOnPlaneTest, Load_LineWithUnitSpeedWithinTolerance_KeepsLine)
{
  ProjLib_ProjectOnPlane aProjection{gp_Ax3(gp::XOY())};
  // Projected speed differs from one by 5e-13.
  const occ::handle<Geom_Line> aNearUnit = new Geom_Line(gp::Origin(), gp_Dir(1., 0., 1.e-6));
  aProjection.Load(new GeomAdaptor_Curve(aNearUnit, 0., 1.), 1.e-7, true);
  EXPECT_EQ(aProjection.GetType(), GeomAbs_Line);
  EXPECT_DOUBLE_EQ(aProjection.FirstParameter(), 0.);
  EXPECT_DOUBLE_EQ(aProjection.LastParameter(), 1.);

  // A tilted line changes its speed, so source parameters need a spline.
  const occ::handle<Geom_Line> aTilted = new Geom_Line(gp::Origin(), gp_Dir(1., 0., 1.));
  aProjection.Load(new GeomAdaptor_Curve(aTilted, 0., 1.), 1.e-7, true);
  EXPECT_EQ(aProjection.GetType(), GeomAbs_BSplineCurve);
  EXPECT_NEAR(aProjection.Value(1.).X(), std::sqrt(.5), 1.e-15);
}
