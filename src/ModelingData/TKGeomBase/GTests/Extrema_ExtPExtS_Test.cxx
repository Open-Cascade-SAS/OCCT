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

#include <Extrema_ExtPExtS.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_SurfaceOfLinearExtrusion.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_Circle.hxx>
#include <gp_Ax2.hxx>
#include <gp_Vec.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <gtest/gtest.h>
#include <OSD_Timer.hxx>
#include <algorithm>
#include <cmath>
#include <cstdio>

//==================================================================================================

TEST(Extrema_ExtPExtSTest, ExactNormalSection_ReturnsStationaryPointAndDistance)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.SetValue(1, gp_Pnt(-1, 1, 0));
  aPoles.SetValue(2, gp_Pnt(0, -1, 0));
  aPoles.SetValue(3, gp_Pnt(1, 1, 0));
  const occ::handle<Geom_BezierCurve>  aCurve        = new Geom_BezierCurve(aPoles);
  const occ::handle<GeomAdaptor_Curve> aCurveAdaptor = new GeomAdaptor_Curve(aCurve);
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface =
    new GeomAdaptor_SurfaceOfLinearExtrusion(aCurveAdaptor, gp_Dir(0, 0, 1));
  const gp_Pnt aQuery(0, -1, 2);
  Extrema_ExtPExtS
    anExtrema(aQuery, aSurface, 0, 1, -5, 5, Precision::PConfusion(), Precision::PConfusion());
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_GT(anExtrema.NbExt(), 0);
  double aMinimum = Precision::Infinite();
  for (int i = 1; i <= anExtrema.NbExt(); ++i)
  {
    const Extrema_POnSurf& aPoint = anExtrema.Point(i);
    EXPECT_DOUBLE_EQ(anExtrema.SquareDistance(i), aQuery.SquareDistance(aPoint.Value()));
    double aU, aV;
    aPoint.Parameter(aU, aV);
    EXPECT_NEAR(aV, 2, Precision::PConfusion());
    aMinimum = std::min(aMinimum, anExtrema.SquareDistance(i));
  }
  EXPECT_NEAR(aMinimum, 1.0, Precision::Confusion());
  anExtrema.Perform(gp_Pnt(0, -1, 10));
  ASSERT_TRUE(anExtrema.IsDone());
  EXPECT_EQ(anExtrema.NbExt(), 0);
}

//==================================================================================================

TEST(Extrema_ExtPExtSTest, NearlyNormalSection_DistancesMatchSurfacePoints)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.SetValue(1, gp_Pnt(-1, 1, 0));
  aPoles.SetValue(2, gp_Pnt(0, -1, 0.5 * Precision::Confusion()));
  aPoles.SetValue(3, gp_Pnt(1, 1, 0));
  const occ::handle<GeomAdaptor_Curve> aCurve = new GeomAdaptor_Curve(new Geom_BezierCurve(aPoles));
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface =
    new GeomAdaptor_SurfaceOfLinearExtrusion(aCurve, gp_Dir(0, 0, 1));
  const gp_Pnt aQuery(0, -1, 2);
  const Extrema_ExtPExtS
    anExtrema(aQuery, aSurface, 0, 1, -5, 5, Precision::PConfusion(), Precision::PConfusion());
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_GT(anExtrema.NbExt(), 0);
  for (int i = 1; i <= anExtrema.NbExt(); ++i)
  {
    EXPECT_NEAR(anExtrema.SquareDistance(i),
                aQuery.SquareDistance(anExtrema.Point(i).Value()),
                Precision::SquareConfusion());
    EXPECT_NEAR(anExtrema.Point(i).Value().Z(), aQuery.Z(), Precision::PConfusion());
  }
}

//==================================================================================================

TEST(Extrema_ExtPExtSTest, DISABLED_ExactNormalSectionRuntime)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.SetValue(1, gp_Pnt(-1, 1, 0));
  aPoles.SetValue(2, gp_Pnt(0, -1, 0));
  aPoles.SetValue(3, gp_Pnt(1, 1, 0));
  const occ::handle<GeomAdaptor_Curve> aCurve = new GeomAdaptor_Curve(new Geom_BezierCurve(aPoles));
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface =
    new GeomAdaptor_SurfaceOfLinearExtrusion(aCurve, gp_Dir(0, 0, 1));
  Extrema_ExtPExtS anExtrema;
  anExtrema.Initialize(aSurface, 0, 1, -5, 5, Precision::PConfusion(), Precision::PConfusion());
  constexpr int aQueryCount = 500;
  const gp_Pnt  aQuery(0, -1, 2);
  double        aChecksum = 0;
  OSD_Timer     aTimer;
  aTimer.Start();
  for (int i = 0; i < aQueryCount; ++i)
  {
    anExtrema.Perform(aQuery);
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_GT(anExtrema.NbExt(), 0);
    double aMinimum = Precision::Infinite();
    for (int j = 1; j <= anExtrema.NbExt(); ++j)
    {
      aMinimum = std::min(aMinimum, anExtrema.SquareDistance(j));
    }
    aChecksum += aMinimum;
  }
  aTimer.Stop();
  EXPECT_NEAR(aChecksum, double(aQueryCount), aQueryCount * Precision::Confusion());
  std::printf("EXTRUSION queries=%d elapsed_ms=%.3f\n", aQueryCount, aTimer.ElapsedTime() * 1000);
}

//==================================================================================================

TEST(Extrema_ExtPExtSTest, ReinitializeHandlesSplineAndConicResults)
{
  constexpr int              aPoleCount = 6;
  NCollection_Array1<gp_Pnt> aPoles(1, aPoleCount);
  NCollection_Array1<double> aKnots(1, aPoleCount + 1);
  NCollection_Array1<int>    aMults(1, aPoleCount + 1);
  for (int i = 1; i <= aPoleCount; ++i)
  {
    const double anAngle = 2.0 * M_PI * (i - 1) / aPoleCount;
    aPoles(i)            = gp_Pnt(std::cos(anAngle), std::sin(anAngle), 0.0);
    aKnots(i)            = i - 1;
  }
  aKnots(aPoleCount + 1) = aPoleCount;
  aMults.Init(1);
  const occ::handle<GeomAdaptor_Curve> aSpline =
    new GeomAdaptor_Curve(new Geom_BSplineCurve(aPoles, aKnots, aMults, 3, true));
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSplineSurface =
    new GeomAdaptor_SurfaceOfLinearExtrusion(aSpline, gp_Dir(0, 0, 1));
  Extrema_ExtPExtS anExtrema;
  for (int aRepeat = 0; aRepeat < 2; ++aRepeat)
  {
    const gp_Pnt aSplineQuery(0, 0, 2);
    anExtrema.Initialize(aSplineSurface,
                         0,
                         aPoleCount,
                         -5,
                         5,
                         Precision::PConfusion(),
                         Precision::PConfusion());
    anExtrema.Perform(aSplineQuery);
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_GT(anExtrema.NbExt(), 4);
    for (int i = 1; i <= anExtrema.NbExt(); ++i)
    {
      const Extrema_POnSurf& aPoint = anExtrema.Point(i);
      double                 aU, aV;
      aPoint.Parameter(aU, aV);
      const auto [aValue, aD1] = aSpline->EvalD1(aU);
      EXPECT_NEAR(gp_Vec(aSplineQuery, aPoint.Value()).Dot(aD1), 0.0, Precision::Confusion());
      EXPECT_NEAR(aV, 2.0, Precision::PConfusion());
      EXPECT_DOUBLE_EQ(anExtrema.SquareDistance(i), aSplineQuery.SquareDistance(aPoint.Value()));
    }

    const occ::handle<GeomAdaptor_Curve> aCircle =
      new GeomAdaptor_Curve(new Geom_Circle(gp_Ax2(gp_Pnt(), gp_Dir(0, 0, 1)), 1.0));
    for (const gp_Dir& aDirection : {gp_Dir(0, 0, 1), gp_Dir(0, 0.2, 1)})
    {
      const gp_Pnt aCircleQuery = gp_Pnt(3, 0, 0).Translated(gp_Vec(aDirection) * 2.0);
      const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface =
        new GeomAdaptor_SurfaceOfLinearExtrusion(aCircle, aDirection);
      anExtrema.Initialize(aSurface,
                           0,
                           2.0 * M_PI,
                           -5,
                           5,
                           Precision::PConfusion(),
                           Precision::PConfusion());
      anExtrema.Perform(aCircleQuery);
      ASSERT_TRUE(anExtrema.IsDone());
      ASSERT_GT(anExtrema.NbExt(), 0);
      double aMinimum = Precision::Infinite();
      for (int i = 1; i <= anExtrema.NbExt(); ++i)
      {
        const Extrema_POnSurf& aPoint = anExtrema.Point(i);
        double                 aU, aV;
        aPoint.Parameter(aU, aV);
        const auto [aValue, aDU, aDV] = aSurface->EvalD1(aU, aV);
        const gp_Vec aResidual(aCircleQuery, aValue);
        EXPECT_NEAR(aResidual.Dot(aDU), 0.0, Precision::Confusion());
        EXPECT_NEAR(aResidual.Dot(aDV), 0.0, Precision::Confusion());
        EXPECT_NEAR(anExtrema.SquareDistance(i),
                    aCircleQuery.SquareDistance(aValue),
                    Precision::SquareConfusion());
        aMinimum = std::min(aMinimum, anExtrema.SquareDistance(i));
      }
      EXPECT_NEAR(aMinimum, 4.0, Precision::Confusion());
    }
  }
}
