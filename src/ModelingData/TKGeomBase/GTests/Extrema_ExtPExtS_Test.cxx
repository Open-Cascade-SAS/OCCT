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
#include <Geom_Ellipse.hxx>
#include <Geom_Hyperbola.hxx>
#include <Geom_Parabola.hxx>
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

//==================================================================================================

namespace
{

// Checks that results are stationary points or local minima inside bounds, without duplicates, and
// that nearest one is not farther than sampled surface points.
void checkBoxExtrema(const occ::handle<Geom_Curve>& theCurve,
                     const gp_Dir&                  theDirection,
                     const gp_Pnt&                  thePoint,
                     const double                   theUFirst,
                     const double                   theULast,
                     const double                   theV)
{
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface =
    new GeomAdaptor_SurfaceOfLinearExtrusion(new GeomAdaptor_Curve(theCurve, theUFirst, theULast),
                                             theDirection);
  const Extrema_ExtPExtS anExtrema(thePoint,
                                   aSurface,
                                   theUFirst,
                                   theULast,
                                   -theV,
                                   theV,
                                   Precision::PConfusion(),
                                   Precision::PConfusion());
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_GT(anExtrema.NbExt(), 0);

  const double aStepU   = 1.0e-3 * (theULast - theUFirst);
  const double aStepV   = 1.0e-3 * theV;
  double       aNearest = Precision::Infinite();
  for (int anIndex = 1; anIndex <= anExtrema.NbExt(); ++anIndex)
  {
    double aU, aV;
    anExtrema.Point(anIndex).Parameter(aU, aV);
    const double aSqDistance      = anExtrema.SquareDistance(anIndex);
    const auto [aValue, aDU, aDV] = aSurface->EvalD1(aU, aV);
    EXPECT_NEAR(aSqDistance, thePoint.SquareDistance(aValue), Precision::Confusion());
    aNearest = std::min(aNearest, aSqDistance);

    const gp_Vec aDelta(thePoint, aValue);
    const bool   isStationary = std::abs(aDelta.Dot(aDU)) < Precision::Confusion()
                              && std::abs(aDelta.Dot(aDV)) < Precision::Confusion();
    bool isMinimum = true;
    for (const double aNearU : {aU - aStepU, aU, aU + aStepU})
    {
      for (const double aNearV : {aV - aStepV, aV, aV + aStepV})
      {
        const gp_Pnt aNear = aSurface->EvalD0(std::clamp(aNearU, theUFirst, theULast),
                                              std::clamp(aNearV, -theV, theV));
        isMinimum          = isMinimum && thePoint.SquareDistance(aNear) > aSqDistance - 1.0e-9;
      }
    }
    EXPECT_TRUE(isStationary || isMinimum) << "U " << aU << " V " << aV;
    for (int anOther = 1; anOther < anIndex; ++anOther)
    {
      EXPECT_FALSE(anExtrema.Point(anOther).Value().IsEqual(aValue, Precision::Confusion()));
    }
  }

  for (int anIndexU = 0; anIndexU <= 100; ++anIndexU)
  {
    for (int anIndexV = -50; anIndexV <= 50; ++anIndexV)
    {
      const gp_Pnt aSample = aSurface->EvalD0(theUFirst + (theULast - theUFirst) * anIndexU / 100.0,
                                              theV * anIndexV / 50.0);
      ASSERT_GE(thePoint.SquareDistance(aSample), aNearest - Precision::Confusion());
    }
  }
}

} // namespace

//==================================================================================================

TEST(Extrema_ExtPExtSTest, Conics_AllResultsAreExtremaOfTheBox)
{
  const gp_Ax2                   aPosition;
  const occ::handle<Geom_Circle> aCircle       = new Geom_Circle(aPosition, 2.0);
  const occ::handle<Geom_Curve>  aConics[]     = {aCircle,
                                                  new Geom_Ellipse(aPosition, 2.0, 0.5),
                                                  new Geom_Hyperbola(aPosition, 1.0, 0.5),
                                                  new Geom_Parabola(aPosition, 0.5)};
  const gp_Dir                   aDirections[] = {gp_Dir(0.0, 0.0, 1.0),
                                                  gp_Dir(0.4, -0.3, 1.0),
                                                  gp_Dir(1.0, 0.2, 0.1)};
  const gp_Pnt aPoints[] = {gp_Pnt(0.3, 0.4, 0.5), gp_Pnt(3.0, -2.0, 4.0), gp_Pnt(-4.0, 1.0, -0.2)};
  for (const gp_Dir& aDirection : aDirections)
  {
    for (const gp_Pnt& aPoint : aPoints)
    {
      for (const occ::handle<Geom_Curve>& aConic : aConics)
      {
        checkBoxExtrema(aConic, aDirection, aPoint, -1.0, 1.5, 1.0);
      }
      checkBoxExtrema(aCircle, aDirection, aPoint, 0.0, 2.0 * M_PI, 1.0);
    }
  }
}

//==================================================================================================

TEST(Extrema_ExtPExtSTest, ParabolaAlmostAlongItsAxis_StationaryPointIsExact)
{
  const occ::handle<Geom_Parabola>     aParabola = new Geom_Parabola(gp_Ax2(), 0.5);
  const occ::handle<GeomAdaptor_Curve> aCurve    = new GeomAdaptor_Curve(aParabola, -3.0, 3.0);
  for (const double aSlope : {1.0e-3, 1.0e-6, 1.0e-9, 1.0e-12})
  {
    const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface =
      new GeomAdaptor_SurfaceOfLinearExtrusion(aCurve, gp_Dir(1.0, 0.0, aSlope));
    // Surface is almost plane Z = 0, so point is over its own projection.
    const gp_Pnt           aPoint(2.0, 1.0, 1.0);
    const Extrema_ExtPExtS anExtrema(aPoint,
                                     aSurface,
                                     -3.0,
                                     3.0,
                                     -Precision::Infinite(),
                                     Precision::Infinite(),
                                     Precision::PConfusion(),
                                     Precision::PConfusion());
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_EQ(anExtrema.NbExt(), 1);
    double aU, aV;
    anExtrema.Point(1).Parameter(aU, aV);
    EXPECT_NEAR(aU, 1.0, 2.0 * aSlope);
    EXPECT_NEAR(anExtrema.SquareDistance(1), 1.0, 5.0 * aSlope);
  }
}
