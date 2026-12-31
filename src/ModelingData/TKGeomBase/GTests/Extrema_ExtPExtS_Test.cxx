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

#include <Extrema_ExtFlag.hxx>
#include <Extrema_ExtPExtS.hxx>
#include <Extrema_ExtPS.hxx>
#include <Extrema_GenExtPS.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_SurfaceOfLinearExtrusion.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_Hyperbola.hxx>
#include <Geom_Parabola.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <NCollection_LinearVector.hxx>
#include <gp_Ax2.hxx>
#include <gp_Vec.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <gtest/gtest.h>
#include <utility>
#include <OSD_Timer.hxx>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace
{

//==================================================================================================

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

constexpr int THE_NB_SAMPLES = 20000;

//==================================================================================================

//! Smallest sampled squared distance to extruded surface, v clamped.
double sampledSquareDistance(const occ::handle<Geom_BSplineCurve>& theCurve,
                             const gp_Pnt&                         theP,
                             const double                          theU0,
                             const double                          theU1,
                             const double                          theV0,
                             const double                          theV1)
{
  double aMin = RealLast();
  for (int i = 0; i <= THE_NB_SAMPLES; ++i)
  {
    const gp_Pnt aC = theCurve->EvalD0(theU0 + (theU1 - theU0) * i / THE_NB_SAMPLES);
    const double aV = std::clamp(theP.Z() - aC.Z(), theV0, theV1);
    aMin            = std::min(aMin, theP.SquareDistance(gp_Pnt(aC.X(), aC.Y(), aC.Z() + aV)));
  }
  return aMin;
}

//==================================================================================================

double extremaSquareDistance(const occ::handle<Geom_BSplineCurve>& theCurve,
                             const gp_Pnt&                         theP,
                             const double                          theU0,
                             const double                          theU1,
                             const double                          theV0,
                             const double                          theV1)
{
  const occ::handle<Geom_SurfaceOfLinearExtrusion> aSurface =
    new Geom_SurfaceOfLinearExtrusion(theCurve, gp::DZ());
  const GeomAdaptor_Surface anAdaptor(aSurface, theU0, theU1, theV0, theV1);
  const Extrema_ExtPS       anExtrema(theP,
                                anAdaptor,
                                Precision::PConfusion(),
                                Precision::PConfusion(),
                                Extrema_ExtFlag_MIN);
  EXPECT_TRUE(anExtrema.IsDone());
  double aBest = RealLast();
  for (int i = 1; i <= anExtrema.NbExt(); ++i)
  {
    aBest = std::min(aBest, anExtrema.SquareDistance(i));
  }
  return aBest;
}

//==================================================================================================

occ::handle<Geom_BSplineCurve> makeOpenSpline()
{
  NCollection_Array1<gp_Pnt> aPoles(1, 8);
  for (int i = 1; i <= 8; ++i)
  {
    aPoles.SetValue(i, gp_Pnt(2.0 * i, 3.0 * std::sin(0.8 * i), 1.0));
  }
  NCollection_Array1<double> aKnots(1, 6);
  NCollection_Array1<int>    aMults(1, 6);
  for (int i = 1; i <= 6; ++i)
  {
    aKnots.SetValue(i, i - 1.0);
    aMults.SetValue(i, (i == 1 || i == 6) ? 4 : 1);
  }
  return new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
}

//==================================================================================================

occ::handle<Geom_BSplineCurve> makePeriodicSpline()
{
  const int                  aNb = 10;
  NCollection_Array1<gp_Pnt> aPoles(1, aNb);
  NCollection_Array1<double> aKnots(1, aNb + 1);
  NCollection_Array1<int>    aMults(1, aNb + 1);
  for (int i = 1; i <= aNb; ++i)
  {
    const double anAngle = 2.0 * M_PI * (i - 1) / aNb;
    const double aRadius = 5.0 + std::sin(3.0 * anAngle);
    aPoles.SetValue(i, gp_Pnt(aRadius * std::cos(anAngle), aRadius * std::sin(anAngle), 1.0));
  }
  for (int i = 1; i <= aNb + 1; ++i)
  {
    aKnots.SetValue(i, i - 1.0);
    aMults.SetValue(i, 1);
  }
  return new Geom_BSplineCurve(aPoles, aKnots, aMults, 3, true);
}

//==================================================================================================

void checkNearest(const occ::handle<Geom_BSplineCurve>& theCurve,
                  const double                          theU0,
                  const double                          theU1,
                  const double                          theV0,
                  const double                          theV1,
                  const gp_Pnt&                         theP)
{
  EXPECT_NEAR(extremaSquareDistance(theCurve, theP, theU0, theU1, theV0, theV1),
              sampledSquareDistance(theCurve, theP, theU0, theU1, theV0, theV1),
              1.0e-6)
    << theP.X() << " " << theP.Y() << " " << theP.Z();
}

using Extremum = std::array<double, 3>; // u, v, squared distance

constexpr double THE_TOL = 1.0e-3;

//==================================================================================================

bool contains(const NCollection_LinearVector<Extremum>& theList, const Extremum& theItem)
{
  for (const Extremum& anItem : theList)
  {
    if (std::abs(anItem[0] - theItem[0]) < THE_TOL && std::abs(anItem[1] - theItem[1]) < THE_TOL
        && std::abs(anItem[2] - theItem[2]) < THE_TOL)
    {
      return true;
    }
  }
  return false;
}

//==================================================================================================

void checkAgainstGeneric(Extrema_ExtPExtS&                                        theExtS,
                         const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion>& theSurface,
                         const gp_Pnt&                                            theP,
                         const double                                             theU0,
                         const double                                             theU1,
                         const double                                             theV0,
                         const double                                             theV1)
{
  theExtS.Perform(theP);
  ASSERT_TRUE(theExtS.IsDone());
  NCollection_LinearVector<Extremum> aPlanar;
  for (int i = 1; i <= theExtS.NbExt(); ++i)
  {
    double aU = 0.0, aV = 0.0;
    theExtS.Point(i).Parameter(aU, aV);
    aPlanar.Append({aU, aV, theExtS.SquareDistance(i)});
  }

  Extrema_GenExtPS aGeneric;
  aGeneric.Initialize(*theSurface, 32, 32, theU0, theU1, theV0, theV1, 1.0e-9, 1.0e-9);
  aGeneric.Perform(theP);
  ASSERT_TRUE(aGeneric.IsDone());
  NCollection_LinearVector<Extremum> aReference;
  for (int i = 1; i <= aGeneric.NbExt(); ++i)
  {
    double aU = 0.0, aV = 0.0;
    aGeneric.Point(i).Parameter(aU, aV);
    aReference.Append({aU, aV, aGeneric.SquareDistance(i)});
  }
  // Generic search also lists non-stationary points.
  const auto aMinSqDist = [](const NCollection_LinearVector<Extremum>& theList) {
    double aMin = RealLast();
    for (const Extremum& anItem : theList)
    {
      aMin = std::min(aMin, anItem[2]);
    }
    return aMin;
  };
  EXPECT_NEAR(aMinSqDist(aPlanar), aMinSqDist(aReference), THE_TOL);
  for (const Extremum& anItem : aPlanar)
  {
    EXPECT_TRUE(contains(aReference, anItem))
      << "extra u=" << anItem[0] << " v=" << anItem[1] << " d2=" << anItem[2] << " at " << theP.X()
      << " " << theP.Y() << " " << theP.Z();
  }
}

//==================================================================================================

occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> makeExtrusion(
  const occ::handle<Geom_BSplineCurve>& theCurve)
{
  return new GeomAdaptor_SurfaceOfLinearExtrusion(new GeomAdaptor_Curve(theCurve), gp::DZ());
}
} // namespace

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
  // Above V range minimum is on its upper bound.
  anExtrema.Perform(gp_Pnt(0, -1, 10));
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 1);
  double aU = 0.0, aV = 0.0;
  anExtrema.Point(1).Parameter(aU, aV);
  EXPECT_NEAR(aU, 0.5, Precision::PConfusion());
  EXPECT_DOUBLE_EQ(aV, 5.0);
  EXPECT_NEAR(anExtrema.SquareDistance(1), 26.0, Precision::Confusion());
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

TEST(Extrema_ExtPExtSTest, Conics_AllResultsAreExtremaOfTheBox)
{
  const gp_Ax2                  aPosition;
  const occ::handle<Geom_Curve> aConics[]     = {new Geom_Circle(aPosition, 2.0),
                                                 new Geom_Ellipse(aPosition, 2.0, 0.5),
                                                 new Geom_Hyperbola(aPosition, 1.0, 0.5),
                                                 new Geom_Parabola(aPosition, 0.5)};
  const gp_Dir                  aDirections[] = {gp_Dir(0.0, 0.0, 1.0),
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
      checkBoxExtrema(aConics[0], aDirection, aPoint, 0.0, 2.0 * M_PI, 1.0);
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

//==================================================================================================

TEST(Extrema_ExtPExtSTest, SplineSection_NearestMatchesSampling)
{
  const occ::handle<Geom_BSplineCurve> aCurve = makeOpenSpline();
  for (const gp_Pnt& aP : {gp_Pnt(5.0, 1.0, 2.0),
                           gp_Pnt(7.0, 2.0, 9.0),
                           gp_Pnt(7.0, 2.0, -5.0),
                           gp_Pnt(7.0, 2.0, 1.0e4),
                           gp_Pnt(12.0, 6.0, 1.0),
                           gp_Pnt(30.0, 0.0, 1.0),
                           aCurve->EvalD0(2.5).Translated(gp_Vec(0.0, 0.0, 1.0))})
  {
    checkNearest(aCurve, 0.0, 5.0, -1.0, 4.0, aP);
    checkNearest(aCurve, 1.0, 3.5, -1.0, 4.0, aP);
  }
}

TEST(Extrema_ExtPExtSTest, PeriodicSplineShiftedRange_NearestMatchesSampling)
{
  const occ::handle<Geom_BSplineCurve> aCurve = makePeriodicSpline();
  for (const gp_Pnt& aP : {gp_Pnt(8.0, 1.0, 2.0), gp_Pnt(1.0, -1.0, 0.0), gp_Pnt(-3.0, 9.0, 7.0)})
  {
    checkNearest(aCurve, 2.37, 12.37, -1.0, 4.0, aP);
    checkNearest(aCurve, 2.37, 6.0, -1.0, 4.0, aP);
  }
}

TEST(Extrema_ExtPExtSTest, PlanarSection_ResultSetMatchesGenericSearch)
{
  const occ::handle<Geom_BSplineCurve>                    aCurve   = makeOpenSpline();
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface = makeExtrusion(aCurve);
  Extrema_ExtPExtS                                        anExtS;
  anExtS.Initialize(aSurface, 0.0, 5.0, -1.0, 4.0, 1.0e-9, 1.0e-9);
  for (const gp_Pnt& aP : {gp_Pnt(7.0, 2.0, 0.5),
                           gp_Pnt(7.0, 2.0, 9.0),
                           gp_Pnt(7.0, 2.0, -5.0),
                           gp_Pnt(30.0, 0.0, 1.0),
                           aCurve->EvalD0(2.5).Translated(gp_Vec(0.0, 0.0, 1.0))})
  {
    checkAgainstGeneric(anExtS, aSurface, aP, 0.0, 5.0, -1.0, 4.0);
  }
}

TEST(Extrema_ExtPExtSTest, PlanarSectionTrimmedRange_ResultSetMatchesGenericSearch)
{
  const occ::handle<Geom_BSplineCurve>                    aCurve   = makeOpenSpline();
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface = makeExtrusion(aCurve);
  Extrema_ExtPExtS                                        anExtS;
  anExtS.Initialize(aSurface, 1.0, 3.5, -1.0, 4.0, 1.0e-9, 1.0e-9);
  for (const gp_Pnt& aP : {gp_Pnt(7.0, 2.0, 0.5), gp_Pnt(12.0, 6.0, 1.0), gp_Pnt(3.0, -4.0, 3.0)})
  {
    checkAgainstGeneric(anExtS, aSurface, aP, 1.0, 3.5, -1.0, 4.0);
  }
}

TEST(Extrema_ExtPExtSTest, PeriodicSectionClosedRange_ResultSetMatchesGenericSearch)
{
  const occ::handle<Geom_BSplineCurve>                    aCurve   = makePeriodicSpline();
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface = makeExtrusion(aCurve);
  Extrema_ExtPExtS                                        anExtS;
  anExtS.Initialize(aSurface, 0.0, 10.0, -1.0, 4.0, 1.0e-9, 1.0e-9);
  // Points are off V bounds.
  for (const gp_Pnt& aP : {gp_Pnt(8.0, 1.0, 2.0), gp_Pnt(1.0, -1.0, 0.5), gp_Pnt(-3.0, 9.0, 7.0)})
  {
    checkAgainstGeneric(anExtS, aSurface, aP, 0.0, 10.0, -1.0, 4.0);
  }
}

TEST(Extrema_ExtPExtSTest, NonPlanarSection_UsesGenericSearch)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 6);
  for (int i = 1; i <= 6; ++i)
  {
    aPoles.SetValue(i, gp_Pnt(2.0 * i, 2.0 * std::sin(i), 0.5 * i));
  }
  NCollection_Array1<double> aKnots(1, 3);
  NCollection_Array1<int>    aMults(1, 3);
  aKnots.SetValue(1, 0.0);
  aKnots.SetValue(2, 1.0);
  aKnots.SetValue(3, 2.0);
  aMults.SetValue(1, 4);
  aMults.SetValue(2, 2);
  aMults.SetValue(3, 4);
  const occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface = makeExtrusion(aCurve);
  Extrema_ExtPExtS                                        anExtS;
  anExtS.Initialize(aSurface, 0.0, 2.0, -1.0, 4.0, 1.0e-9, 1.0e-9);
  Extrema_GenExtPS aGeneric;
  aGeneric.Initialize(*aSurface, 32, 32, 0.0, 2.0, -1.0, 4.0, 1.0e-9, 1.0e-9);
  const gp_Pnt aP(6.0, 3.0, 1.0);
  anExtS.Perform(aP);
  aGeneric.Perform(aP);
  ASSERT_TRUE(anExtS.IsDone());
  EXPECT_EQ(anExtS.NbExt(), aGeneric.NbExt());
}

//==================================================================================================

TEST(Extrema_ExtPExtSTest, HyperbolaExtrudedAlongAsymptote_NoFarExtremum)
{
  // Tilted frame: direction leaves hyperbola plane by rounding only.
  const gp_Ax2 anAxes(gp_Pnt(1, 2, 3), gp_Dir(1, 1, 2), gp_Dir(1, -1, 0));
  const gp_Vec aX(anAxes.XDirection()), aY(anAxes.YDirection()), aZ(anAxes.Direction());
  const occ::handle<GeomAdaptor_Curve> aCurve =
    new GeomAdaptor_Curve(new Geom_Hyperbola(anAxes, 3.0, 4.0));
  const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> aSurface =
    new GeomAdaptor_SurfaceOfLinearExtrusion(aCurve, gp_Dir(aX * 3.0 + aY * 4.0));

  // Planar surface covers one side of asymptote through origin.
  for (const auto& [anOffset, aNbExpected] : {std::pair{aX * 4.0 - aY * 3.0, 1},
                                              std::pair{aY * 3.0 - aX * 4.0, 0},
                                              std::pair{aX * 3.0 + aY * 4.0, 0}})
  {
    const gp_Pnt           aQuery = anAxes.Location().Translated(anOffset + aZ * 2.0);
    const Extrema_ExtPExtS anExtrema(aQuery,
                                     aSurface,
                                     -Precision::Infinite(),
                                     Precision::Infinite(),
                                     -Precision::Infinite(),
                                     Precision::Infinite(),
                                     Precision::PConfusion(),
                                     Precision::PConfusion());
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_EQ(anExtrema.NbExt(), aNbExpected) << anOffset.X() << " " << anOffset.Y();
    if (aNbExpected == 1)
    {
      EXPECT_NEAR(anExtrema.SquareDistance(1), 4.0, Precision::Confusion());
    }
  }
}
