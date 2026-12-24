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

#include <AppDef_BSplineCompute.hxx>
#include <AppDef_Compute.hxx>
#include <AppDef_MultiLine.hxx>
#include <AppDef_MultiPointConstraint.hxx>
#include <AppParCurves_MultiBSpCurve.hxx>
#include <AppParCurves_MultiCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <GeomAPI_ProjectPointOnCurve.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
//==================================================================================================

// Points of a conical spiral with non-uniform angular steps.
NCollection_Array1<gp_Pnt> makeSpiralPoints(const int theNbPoints)
{
  NCollection_Array1<gp_Pnt> aPoints(1, theNbPoints);
  for (int anIndex = 1; anIndex <= theNbPoints; ++anIndex)
  {
    const double aRatio  = double(anIndex - 1) / (theNbPoints - 1);
    const double anAngle = 4.0 * aRatio * (0.4 + 0.6 * aRatio);
    const double aRadius = 10.0 - 2.0 * anAngle;
    aPoints(anIndex) =
      gp_Pnt(aRadius * std::cos(anAngle), aRadius * std::sin(anAngle), 1.5 * anAngle);
  }
  return aPoints;
}

//==================================================================================================

void checkFit(const double theTolerance,
              const int    theDegMin,
              const int    theDegMax,
              const int    theMaxNbPoles)
{
  const NCollection_Array1<gp_Pnt> aPoints = makeSpiralPoints(31);
  AppDef_MultiLine                 aLine(aPoints.Length());
  for (int anIndex = 1; anIndex <= aPoints.Length(); ++anIndex)
  {
    AppDef_MultiPointConstraint aConstraint(1, 0);
    aConstraint.SetPoint(1, aPoints(anIndex));
    aLine.SetValue(anIndex, aConstraint);
  }

  AppDef_Compute aCompute(aLine, theDegMin, theDegMax, theTolerance, 1.e-6, 5);
  ASSERT_TRUE(aCompute.IsAllApproximated());
  EXPECT_TRUE(aCompute.IsToleranceReached());

  const AppParCurves_MultiBSpCurve& aResult = aCompute.SplineValue();
  NCollection_Array1<gp_Pnt>        aPoles(1, aResult.NbPoles());
  aResult.Curve(1, aPoles);
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aResult.Knots(), aResult.Multiplicities(), aResult.Degree());

  double aMaxDistance = 0.0;
  for (int anIndex = 1; anIndex <= aPoints.Length(); ++anIndex)
  {
    GeomAPI_ProjectPointOnCurve aProjector(aPoints(anIndex), aCurve);
    // An end point can have no orthogonal projection.
    double aDistance = std::min(aPoints(anIndex).Distance(aCurve->Value(aCurve->FirstParameter())),
                                aPoints(anIndex).Distance(aCurve->Value(aCurve->LastParameter())));
    if (aProjector.NbPoints() > 0)
    {
      aDistance = std::min(aDistance, aProjector.LowerDistance());
    }
    aMaxDistance = std::max(aMaxDistance, aDistance);
  }
  EXPECT_LE(aMaxDistance, theTolerance);
  EXPECT_LE(aCurve->Value(aCurve->FirstParameter()).Distance(aPoints.First()), 1.e-9);
  EXPECT_LE(aCurve->Value(aCurve->LastParameter()).Distance(aPoints.Last()), 1.e-9);

  // Pole count checks that parameter optimization converges.
  EXPECT_LE(aCurve->NbPoles(), theMaxNbPoles);
}
} // namespace

//==================================================================================================

TEST(AppDef_ComputeTest, ParameterOptimization_LowDegreeSpiral_MeetsTolerance)
{
  checkFit(1.e-3, 3, 4, 21);
}

//==================================================================================================

TEST(AppDef_ComputeTest, ParameterOptimization_DefaultDegreesSpiral_MeetsTolerance)
{
  checkFit(1.e-5, 4, 8, 25);
}

//==================================================================================================

TEST(AppDef_ComputeTest, TangencyConstraint_ShortEndTangent_KeepsItsDirection)
{
  // Two sine arcs; a free fit of low degree gives start tangent a negative length.
  constexpr int    THE_NB_POINTS   = 27;
  constexpr double THE_SINES[2][2] = {{0.96053501826446053, 4.4939205024760716},
                                      {2.096981632137501, 5.3465098028593694}};

  AppDef_MultiLine aLine(THE_NB_POINTS);
  gp_Vec2d         aStartTangents[2];
  for (int anIndex = 1; anIndex <= THE_NB_POINTS; ++anIndex)
  {
    const double                 aParam = (anIndex - 1.0) / (THE_NB_POINTS - 1);
    NCollection_Array1<gp_Pnt2d> aPoints(1, 2);
    NCollection_Array1<gp_Vec2d> aTangents(1, 2);
    for (int aCurve = 0; aCurve < 2; ++aCurve)
    {
      const double anAmplitude = THE_SINES[aCurve][0];
      const double aFrequency  = THE_SINES[aCurve][1];
      aPoints(aCurve + 1) = gp_Pnt2d(10.0 * aParam, anAmplitude * std::sin(aFrequency * aParam));
      aTangents(aCurve + 1) =
        gp_Vec2d(10.0, anAmplitude * aFrequency * std::cos(aFrequency * aParam)).Normalized();
      if (anIndex == 1)
      {
        aStartTangents[aCurve] = aTangents(aCurve + 1);
      }
    }
    aLine.SetValue(anIndex,
                   anIndex == 1 || anIndex == THE_NB_POINTS
                     ? AppDef_MultiPointConstraint(aPoints, aTangents)
                     : AppDef_MultiPointConstraint(aPoints));
  }

  AppDef_Compute aCompute(3, 8, 1.e-4, 1.e-4, 5, true, Approx_ChordLength, false);
  aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
  aCompute.Perform(aLine);
  ASSERT_TRUE(aCompute.IsAllApproximated());
  EXPECT_TRUE(aCompute.IsToleranceReached());

  const AppParCurves_MultiCurve& aFirst = aCompute.Value(1);
  for (int aCurve = 1; aCurve <= 2; ++aCurve)
  {
    NCollection_Array1<gp_Pnt2d> aPoles(1, aFirst.NbPoles());
    aFirst.Curve(aCurve, aPoles);
    EXPECT_GT(gp_Vec2d(aPoles(1), aPoles(2)).Dot(aStartTangents[aCurve - 1]), 0.0);
  }
}

//==================================================================================================

TEST(AppDef_ComputeTest, BSplineCurvatureConstraint_KeepsEndTangentDirection)
{
  // Least squares fit of first knots gives end tangent a negative length.
  constexpr int    THE_NB_POINTS = 34;
  constexpr double THE_W[4]      = {0.57098533431591558,
                                    2.4970590051385462,
                                    1.2726500531094256,
                                    4.9736971505507377};

  AppDef_MultiLine aLine(THE_NB_POINTS);
  gp_Vec           anEndTangent;
  for (int anIndex = 1; anIndex <= THE_NB_POINTS; ++anIndex)
  {
    const double aParam = (anIndex - 1.0) / (THE_NB_POINTS - 1);
    const double aSine  = std::sin(THE_W[1] * aParam);
    const double aCos   = std::cos(THE_W[3] * aParam);
    const gp_Pnt aPoint(10.0 * aParam, THE_W[0] * aSine, THE_W[2] * aCos);
    if (anIndex != 1 && anIndex != THE_NB_POINTS)
    {
      NCollection_Array1<gp_Pnt> aPoints(1, 1);
      aPoints(1) = aPoint;
      aLine.SetValue(anIndex, AppDef_MultiPointConstraint(aPoints));
      continue;
    }
    gp_Vec       aFirst(10.0,
                  THE_W[0] * THE_W[1] * std::cos(THE_W[1] * aParam),
                  -THE_W[2] * THE_W[3] * std::sin(THE_W[3] * aParam));
    gp_Vec       aSecond(0.0,
                   -THE_W[0] * THE_W[1] * THE_W[1] * aSine,
                   -THE_W[2] * THE_W[3] * THE_W[3] * aCos);
    const double aSpeed = aFirst.Magnitude();
    aFirst /= aSpeed;
    aSecond = (aSecond - aFirst * aFirst.Dot(aSecond)) / (aSpeed * aSpeed);

    NCollection_Array1<gp_Pnt> aPoints(1, 1);
    NCollection_Array1<gp_Vec> aTangents(1, 1);
    NCollection_Array1<gp_Vec> aCurvatures(1, 1);
    aPoints(1)     = aPoint;
    aTangents(1)   = aFirst;
    aCurvatures(1) = aSecond;
    aLine.SetValue(anIndex, AppDef_MultiPointConstraint(aPoints, aTangents, aCurvatures));
    anEndTangent = aFirst;
  }

  AppDef_BSplineCompute aCompute(3, 8, 0.01, 0.01, 5, true, Approx_ChordLength, false);
  aCompute.SetConstraints(AppParCurves_CurvaturePoint, AppParCurves_CurvaturePoint);
  aCompute.SetContinuity(1);
  aCompute.Perform(aLine);
  ASSERT_TRUE(aCompute.IsAllApproximated());
  EXPECT_TRUE(aCompute.IsToleranceReached());

  const AppParCurves_MultiBSpCurve& aResult = aCompute.Value();
  NCollection_Array1<gp_Pnt>        aPoles(1, aResult.NbPoles());
  aResult.Curve(1, aPoles);
  EXPECT_GT(gp_Vec(aPoles(aPoles.Upper() - 1), aPoles.Last()).Dot(anEndTangent), 0.0);
}

//==================================================================================================

TEST(AppDef_ComputeTest, TangencyConstraint_ShortNoisy2dChord_KeepsOneCurve)
{
  // Second point is behind first one only in 2D, where tangent is longer.
  constexpr int    THE_NB_POINTS = 41;
  constexpr double THE_2D_SPEED  = 2.0;

  AppDef_MultiLine aLine(THE_NB_POINTS);
  for (int anIndex = 1; anIndex <= THE_NB_POINTS; ++anIndex)
  {
    const double                aT = double(anIndex - 1) / (THE_NB_POINTS - 1);
    AppDef_MultiPointConstraint aConstraint(1, 1);
    aConstraint.SetPoint(1, gp_Pnt(aT, 0.1 * std::sin(3.0 * aT), 0.0));
    aConstraint.SetPoint2d(2, gp_Pnt2d(anIndex == 2 ? -0.001 : THE_2D_SPEED * aT, 0.0));
    if (anIndex == 1 || anIndex == THE_NB_POINTS)
    {
      const gp_Vec aTangent(1.0, 0.3 * std::cos(3.0 * aT), 0.0);
      aConstraint.SetTang(1, aTangent / aTangent.Magnitude());
      aConstraint.SetTang2d(2, gp_Vec2d(THE_2D_SPEED, 0.0) / aTangent.Magnitude());
    }
    aLine.SetValue(anIndex, aConstraint);
  }

  AppDef_Compute aCompute(4, 8, 0.2, 0.2, 5);
  aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
  aCompute.Perform(aLine);

  ASSERT_TRUE(aCompute.IsAllApproximated());
  EXPECT_EQ(aCompute.NbMultiCurves(), 1);
}
