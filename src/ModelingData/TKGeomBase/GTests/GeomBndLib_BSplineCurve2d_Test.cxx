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

#include <GeomBndLib_BSplineCurve2d.hxx>

#include <Bnd_Box2d.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

namespace
{
constexpr int    THE_NB_SAMPLES = 400;
constexpr double THE_TOL        = Precision::Confusion();

// Closed quadratic periodic curve with period 4 (4 poles, 5 simple knots).
occ::handle<Geom2d_BSplineCurve> periodicCurve()
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt2d(0.0, 0.0));
  aPoles.SetValue(2, gp_Pnt2d(4.0, 0.0));
  aPoles.SetValue(3, gp_Pnt2d(4.0, 3.0));
  aPoles.SetValue(4, gp_Pnt2d(0.0, 3.0));
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMults(1, 5);
  for (int i = 1; i <= 5; ++i)
  {
    aKnots.SetValue(i, static_cast<double>(i - 1));
    aMults.SetValue(i, 1);
  }
  return new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 2, true);
}

// The pole box must enclose every curve point.
void expectEnclosesSamples(const Bnd_Box2d&                        theBox,
                           const occ::handle<Geom2d_BSplineCurve>& theCurve,
                           const double                            theU1,
                           const double                            theU2)
{
  const auto [aXmin, aXmax, aYmin, aYmax] = theBox.Get();
  for (int i = 0; i <= THE_NB_SAMPLES; ++i)
  {
    const double   aU = theU1 + (theU2 - theU1) * i / THE_NB_SAMPLES;
    const gp_Pnt2d aP = theCurve->EvalD0(aU);
    EXPECT_GE(aP.X(), aXmin - THE_TOL);
    EXPECT_LE(aP.X(), aXmax + THE_TOL);
    EXPECT_GE(aP.Y(), aYmin - THE_TOL);
    EXPECT_LE(aP.Y(), aYmax + THE_TOL);
  }
}

void expectSameBox(const Bnd_Box2d& theA, const Bnd_Box2d& theB)
{
  const auto [aAx0, aAx1, aAy0, aAy1] = theA.Get();
  const auto [aBx0, aBx1, aBy0, aBy1] = theB.Get();
  EXPECT_NEAR(aAx0, aBx0, THE_TOL);
  EXPECT_NEAR(aAx1, aBx1, THE_TOL);
  EXPECT_NEAR(aAy0, aBy0, THE_TOL);
  EXPECT_NEAR(aAy1, aBy1, THE_TOL);
}
} // namespace

TEST(GeomBndLib_BSplineCurve2dTest, Periodic_RangeLongerThanPeriod_EnclosesWholeCurve)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = periodicCurve();
  const GeomBndLib_BSplineCurve2d        aBnd(aCurve);

  const Bnd_Box2d aBox = aBnd.Box(0.5, 9.5, 0.0);

  expectEnclosesSamples(aBox, aCurve, 0.0, 4.0);
  expectSameBox(aBox, aBnd.Box(0.0, 4.0, 0.0));
}

TEST(GeomBndLib_BSplineCurve2dTest, Periodic_RangeShiftedByPeriods_MatchesWrappedRange)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = periodicCurve();
  const GeomBndLib_BSplineCurve2d        aBnd(aCurve);

  const Bnd_Box2d aBox = aBnd.Box(8.5, 10.5, 0.0);

  expectEnclosesSamples(aBox, aCurve, 8.5, 10.5);
  expectSameBox(aBox, aBnd.Box(0.5, 2.5, 0.0));
}

TEST(GeomBndLib_BSplineCurve2dTest, Periodic_ReversedRange_EnclosesWholeCurve)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = periodicCurve();
  const GeomBndLib_BSplineCurve2d        aBnd(aCurve);

  const Bnd_Box2d aBox = aBnd.Box(3.0, 1.0, 0.0);

  expectEnclosesSamples(aBox, aCurve, 0.0, 4.0);
  expectSameBox(aBox, aBnd.Box(0.0, 4.0, 0.0));
}
