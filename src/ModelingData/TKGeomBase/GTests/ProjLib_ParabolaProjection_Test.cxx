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

#include <GeomProjLib.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <Precision.hxx>
#include <ProjLib_ProjectOnPlane.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Parabola.hxx>
#include <Geom_Plane.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <gp.hxx>
#include <gp_Pln.hxx>

#include <gtest/gtest.h>

#include <cmath>
#include <initializer_list>

//==================================================================================================

TEST(GeomProjLibTest, ParabolaAlreadyInPlaneControl)
{
  const occ::handle<Geom_Parabola> aParabola = new Geom_Parabola(gp_Ax2(), 3);
  const occ::handle<Geom_Curve>    aSource   = new Geom_TrimmedCurve(aParabola, -3, 4);
  const occ::handle<Geom_Plane>    aPlane    = new Geom_Plane(gp_Pln(gp::XOY()));
  const occ::handle<Geom_Curve>    aResult =
    GeomProjLib::ProjectOnPlane(aSource, aPlane, gp::DZ(), false);
  ASSERT_FALSE(aResult.IsNull());
  const GeomAdaptor_Curve anAdaptor(aResult);
  EXPECT_EQ(anAdaptor.GetType(), GeomAbs_Parabola);
  EXPECT_NEAR(anAdaptor.Parabola().Focal(), 3, 1.e-12);
  for (const double aParameter : {-3., 0., 4.})
  {
    EXPECT_NEAR(aResult->EvalD0(aParameter).Distance(aSource->EvalD0(aParameter)), 0, 1.e-12);
  }
}

//==================================================================================================

TEST(GeomProjLibTest, ParabolaProjection_AccountsForBothProjectedAxisLengths)
{
  const occ::handle<Geom_Parabola> aParabola =
    new Geom_Parabola(gp_Ax2(gp::Origin(), gp_Dir(0, -0.6, 0.8), gp::DX()), 3);
  const occ::handle<Geom_TrimmedCurve> aSource = new Geom_TrimmedCurve(aParabola, -3, 4);
  const occ::handle<Geom_Plane>        aPlane  = new Geom_Plane(gp_Pln(gp::XOY()));
  const occ::handle<Geom_Curve>        aResult =
    GeomProjLib::ProjectOnPlane(aSource, aPlane, gp::DZ(), false);
  ASSERT_FALSE(aResult.IsNull());
  const GeomAdaptor_Curve anAdaptor(aResult);
  ASSERT_EQ(anAdaptor.GetType(), GeomAbs_Parabola);
  EXPECT_NEAR(anAdaptor.Parabola().Focal(), 3 * 0.8 * 0.8, 1.e-12);
  for (const double aParameter : {-3., -1., 0., 2., 4.})
  {
    gp_Pnt aExpected = aSource->EvalD0(aParameter);
    aExpected.SetZ(0);
    EXPECT_TRUE(aResult->EvalD0(0.8 * aParameter).IsEqual(aExpected, 1.e-12));
  }
}

TEST(GeomProjLibTest, ParabolaProjectionPreservesParametersWhenRequested)
{
  const occ::handle<Geom_Parabola> aParabola =
    new Geom_Parabola(gp_Ax2(gp::Origin(), gp_Dir(0, -0.6, 0.8), gp::DX()), 3);
  const occ::handle<Geom_Curve> aSource = new Geom_TrimmedCurve(aParabola, -3, 4);
  const occ::handle<Geom_Plane> aPlane  = new Geom_Plane(gp_Pln(gp::XOY()));
  const occ::handle<Geom_Curve> aResult =
    GeomProjLib::ProjectOnPlane(aSource, aPlane, gp::DZ(), true);
  ASSERT_FALSE(aResult.IsNull());
  EXPECT_EQ(aResult->FirstParameter(), aSource->FirstParameter());
  EXPECT_EQ(aResult->LastParameter(), aSource->LastParameter());
  for (const double aU : {-3., -1., 0., 2., 4.})
  {
    Geom_Curve::ResD1 anExpected = aSource->EvalD1(aU);
    anExpected.Point.SetZ(0);
    anExpected.D1.SetZ(0);
    const Geom_Curve::ResD1 anActual = aResult->EvalD1(aU);
    EXPECT_NEAR(anActual.Point.Distance(anExpected.Point), 0, 1.e-10);
    EXPECT_NEAR((anActual.D1 - anExpected.D1).Magnitude(), 0, 1.e-10);
  }
}

TEST(GeomProjLibTest, ParabolaProjectionKeepsParametersWithRoundedAxisLength)
{
  // The projected Y axis has unit length up to rounding.
  const gp_Ax3 aPlane(gp::XOY());
  for (int aStep = 1; aStep <= 15; ++aStep)
  {
    const double                     aCos = std::cos(0.1 * aStep);
    const double                     aSin = std::sin(0.1 * aStep);
    const gp_Dir                     aY(aCos, aSin, 0.0);
    const gp_Dir                     aX(-0.6 * aSin, 0.6 * aCos, 0.8);
    const occ::handle<Geom_Parabola> aParabola =
      new Geom_Parabola(gp_Ax2(gp::Origin(), aX ^ aY, aX), 3);
    const occ::handle<GeomAdaptor_Curve> aCurve = new GeomAdaptor_Curve(aParabola, -3., 4.);

    ProjLib_ProjectOnPlane aProjector(aPlane, gp::DZ());
    aProjector.Load(aCurve, Precision::Confusion(), true);
    EXPECT_EQ(aProjector.GetType(), GeomAbs_Parabola) << "step " << aStep;
  }
}

TEST(GeomProjLibTest, ParabolaWithCollapsedProjectedYAxis)
{
  const occ::handle<Geom_Parabola> aParabola =
    new Geom_Parabola(gp_Ax2(gp::Origin(), gp::DY(), gp::DX()), 3.);
  const occ::handle<Geom_Curve> aSource = new Geom_TrimmedCurve(aParabola, 1., 4.);
  const occ::handle<Geom_Plane> aPlane  = new Geom_Plane(gp_Pln(gp::XOY()));
  const occ::handle<Geom_Curve> aResult =
    GeomProjLib::ProjectOnPlane(aSource, aPlane, gp::DZ(), true);
  ASSERT_FALSE(aResult.IsNull());
  for (const double aU : {1., 2., 4.})
  {
    gp_Pnt aPoint = aSource->EvalD0(aU);
    aPoint.SetZ(0.);
    EXPECT_NEAR(aResult->EvalD0(aU).Distance(aPoint), 0., Precision::Confusion());
  }
}
