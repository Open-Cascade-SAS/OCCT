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
#include <AppDef_MultiLine.hxx>
#include <AppDef_MultiPointConstraint.hxx>
#include <AppParCurves_MultiBSpCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <GeomAPI_ProjectPointOnCurve.hxx>
#include <Geom2dAPI_ProjectPointOnCurve.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
//==================================================================================================

// Fits one 3D line and one 2D line together and checks both against input points.
void checkMultiLineFit(const int    theNbPoints,
                       const double theTolerance,
                       const int    theDegMax,
                       const int    theMaxNbPoles)
{
  NCollection_Array1<gp_Pnt>   aPoints(1, theNbPoints);
  NCollection_Array1<gp_Pnt2d> aPoints2d(1, theNbPoints);
  AppDef_MultiLine             aLine(theNbPoints);
  for (int anIndex = 1; anIndex <= theNbPoints; ++anIndex)
  {
    const double aRatio = double(anIndex - 1) / (theNbPoints - 1);
    const double aT     = 9.0 * aRatio * (0.5 + 0.5 * aRatio);
    aPoints(anIndex)    = gp_Pnt(aT, 2.0 * std::sin(aT), std::cos(0.5 * aT));
    aPoints2d(anIndex)  = gp_Pnt2d(0.3 * aT, 0.5 * std::sin(aT));
    AppDef_MultiPointConstraint aConstraint(1, 1);
    aConstraint.SetPoint(1, aPoints(anIndex));
    aConstraint.SetPoint2d(2, aPoints2d(anIndex));
    aLine.SetValue(anIndex, aConstraint);
  }

  AppDef_BSplineCompute aCompute(4, theDegMax, theTolerance, theTolerance, 5);
  aCompute.Perform(aLine);
  ASSERT_TRUE(aCompute.IsAllApproximated());
  EXPECT_TRUE(aCompute.IsToleranceReached());

  const AppParCurves_MultiBSpCurve& aResult = aCompute.Value();
  NCollection_Array1<gp_Pnt>        aPoles(1, aResult.NbPoles());
  NCollection_Array1<gp_Pnt2d>      aPoles2d(1, aResult.NbPoles());
  aResult.Curve(1, aPoles);
  aResult.Curve(2, aPoles2d);
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aResult.Knots(), aResult.Multiplicities(), aResult.Degree());
  const occ::handle<Geom2d_BSplineCurve> aCurve2d =
    new Geom2d_BSplineCurve(aPoles2d, aResult.Knots(), aResult.Multiplicities(), aResult.Degree());

  double aMaxDistance = 0.0, aMaxDistance2d = 0.0;
  for (int anIndex = 2; anIndex < theNbPoints; ++anIndex)
  {
    GeomAPI_ProjectPointOnCurve aProjector(aPoints(anIndex), aCurve);
    ASSERT_GT(aProjector.NbPoints(), 0);
    aMaxDistance = std::max(aMaxDistance, aProjector.LowerDistance());
    Geom2dAPI_ProjectPointOnCurve aProjector2d(aPoints2d(anIndex), aCurve2d);
    ASSERT_GT(aProjector2d.NbPoints(), 0);
    aMaxDistance2d = std::max(aMaxDistance2d, aProjector2d.LowerDistance());
  }
  EXPECT_LE(aMaxDistance, theTolerance);
  EXPECT_LE(aMaxDistance2d, theTolerance);
  EXPECT_LE(aCurve->Value(aCurve->FirstParameter()).Distance(aPoints.First()), 1.e-9);
  EXPECT_LE(aCurve->Value(aCurve->LastParameter()).Distance(aPoints.Last()), 1.e-9);
  EXPECT_LE(aCurve2d->Value(aCurve2d->FirstParameter()).Distance(aPoints2d.First()), 1.e-9);
  EXPECT_LE(aCurve2d->Value(aCurve2d->LastParameter()).Distance(aPoints2d.Last()), 1.e-9);

  // Pole count checks that parameter optimization converges.
  EXPECT_LE(aCurve->NbPoles(), theMaxNbPoles);
}

//==================================================================================================

// Sine wave with end tangents. X coordinate of second point is theSecondX.
AppDef_MultiLine sineWithSecondPointAt(const int theNbPoints, const double theSecondX)
{
  AppDef_MultiLine aLine(theNbPoints);
  for (int anIndex = 1; anIndex <= theNbPoints; ++anIndex)
  {
    const double                aRatio = double(anIndex - 1) / (theNbPoints - 1);
    AppDef_MultiPointConstraint aConstraint(1, 0);
    aConstraint.SetPoint(
      1,
      gp_Pnt(anIndex == 2 ? theSecondX : 10.0 * aRatio, std::sin(3.0 * aRatio), 0.0));
    if (anIndex == 1 || anIndex == theNbPoints)
    {
      aConstraint.SetTang(1, gp_Vec(10.0, 3.0 * std::cos(3.0 * aRatio), 0.0).Normalized());
    }
    aLine.SetValue(anIndex, aConstraint);
  }
  return aLine;
}

//! Returns largest distance of line points to fitted curve.
double maxDistanceToFit(const AppDef_MultiLine& theLine, const AppParCurves_MultiBSpCurve& theFit)
{
  NCollection_Array1<gp_Pnt> aPoles(1, theFit.NbPoles());
  theFit.Curve(1, aPoles);
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, theFit.Knots(), theFit.Multiplicities(), theFit.Degree());
  double aMaxDistance = 0.0;
  for (int anIndex = 1; anIndex <= theLine.NbMultiPoints(); ++anIndex)
  {
    const gp_Pnt aPoint = theLine.Value(anIndex).Point(1);
    double       aDistance =
      std::min(aPoint.Distance(aCurve->StartPoint()), aPoint.Distance(aCurve->EndPoint()));
    GeomAPI_ProjectPointOnCurve aProjector(aPoint, aCurve);
    if (aProjector.NbPoints() > 0)
    {
      aDistance = std::min(aDistance, aProjector.LowerDistance());
    }
    aMaxDistance = std::max(aMaxDistance, aDistance);
  }
  return aMaxDistance;
}

//! Returns sine line of 101 points with nine equal points starting at given index.
AppDef_MultiLine sineWithEqualPoints(const int theFirstEqual)
{
  AppDef_MultiLine aLine(101);
  for (int anIndex = 1; anIndex <= 101; ++anIndex)
  {
    const bool                  isEqual = anIndex >= theFirstEqual && anIndex < theFirstEqual + 9;
    const double                aT      = ((isEqual ? theFirstEqual : anIndex) - 1) / 100.0;
    AppDef_MultiPointConstraint aPoint(1, 0);
    aPoint.SetPoint(1, gp_Pnt(10.0 * aT, std::sin(3.0 * aT), 0.0));
    aLine.SetValue(anIndex, aPoint);
  }
  return aLine;
}
} // namespace

//==================================================================================================

TEST(AppDef_BSplineComputeTest, ParameterOptimization_MultiLine_MeetsTolerance)
{
  checkMultiLineFit(41, 1.e-3, 6, 18);
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, ParameterOptimization_MultiLineTightTolerance_MeetsTolerance)
{
  checkMultiLineFit(61, 1.e-4, 8, 44);
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, TangencyWithoutCutting_ReversedEnd_GivesCurve)
{
  // Second point is behind first one by more than tolerance.
  const AppDef_MultiLine aLine = sineWithSecondPointAt(21, -0.15);

  AppDef_BSplineCompute aCompute(4, 8, 0.25, 0.25, 5, false);
  aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
  aCompute.Perform(aLine);

  EXPECT_TRUE(aCompute.IsAllApproximated());
  EXPECT_TRUE(aCompute.IsToleranceReached());
  EXPECT_GT(aCompute.Value().NbCurves(), 0);
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, TangencyConstraint_SecondPointBehind_AddsNoKnots)
{
  // Second point is behind first one by less than tolerance.
  const AppDef_MultiLine aLine = sineWithSecondPointAt(201, -0.01);

  AppDef_BSplineCompute aCompute(4, 8, 0.02, 0.02, 5);
  aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
  aCompute.Perform(aLine);

  ASSERT_TRUE(aCompute.IsAllApproximated());
  EXPECT_TRUE(aCompute.IsToleranceReached());
  EXPECT_LE(aCompute.Value().NbPoles(), 5);
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, TangencyConstraint_ReversedEndInAllFits_GivesCurve)
{
  const AppDef_MultiLine aLine = sineWithSecondPointAt(101, -0.003);

  AppDef_BSplineCompute aCompute(4, 8, 5.e-4, 5.e-4, 5);
  aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
  aCompute.Perform(aLine);

  ASSERT_TRUE(aCompute.IsAllApproximated());
  ASSERT_GT(aCompute.Value().NbCurves(), 0);
  EXPECT_TRUE(aCompute.IsToleranceReached());
  EXPECT_LE(maxDistanceToFit(aLine, aCompute.Value()), 5.e-4);
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, TangencyConstraint_Interpolation_KeepsTangentDirections)
{
  // No fit meets this tolerance, so all points are interpolated.
  const AppDef_MultiLine aLine = sineWithSecondPointAt(101, 0.1);

  AppDef_BSplineCompute aCompute(4, 8, 1.e-15, 1.e-15, 5, true, Approx_ChordLength, true);
  aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
  aCompute.Perform(aLine);

  ASSERT_TRUE(aCompute.IsAllApproximated());
  ASSERT_GT(aCompute.Value().NbCurves(), 0);
  const AppParCurves_MultiBSpCurve& aResult = aCompute.Value();
  NCollection_Array1<gp_Pnt>        aPoles(1, aResult.NbPoles());
  aResult.Curve(1, aPoles);
  EXPECT_GT(gp_Vec(aPoles(1), aPoles(2)).X(), 0.0);
  EXPECT_GT(gp_Vec(aPoles(aPoles.Upper() - 1), aPoles.Last()).X(), 0.0);
  EXPECT_LE(maxDistanceToFit(aLine, aResult), 1.e-6);
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, TangencyConstraint_UnreachableTolerance_GivesNoLoops)
{
  // Input changes of rounding size select different best fits; none of them may have loops.
  constexpr int THE_NB_SAMPLES = 2000;
  for (int aVariant = 0; aVariant < 5; ++aVariant)
  {
    SCOPED_TRACE(aVariant);
    AppDef_MultiLine aLine = sineWithSecondPointAt(101, 0.1);
    for (int anIndex = 2; anIndex <= 100; ++anIndex)
    {
      const gp_Pnt                aPoint = aLine.Value(anIndex).Point(1);
      const double                aScale = 1.0 + ((anIndex * 7919 * aVariant) % 5 - 2) * 2.2e-16;
      AppDef_MultiPointConstraint aConstraint(1, 0);
      aConstraint.SetPoint(1, gp_Pnt(aPoint.X(), aPoint.Y() * aScale, 0.0));
      aLine.SetValue(anIndex, aConstraint);
    }

    AppDef_BSplineCompute aCompute(4, 8, 1.e-15, 1.e-15, 5, true, Approx_ChordLength, true);
    aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
    aCompute.Perform(aLine);

    ASSERT_TRUE(aCompute.IsAllApproximated());
    ASSERT_GT(aCompute.Value().NbCurves(), 0);
    double aMaxDeviation = 0.0;
    for (int aSample = 0; aSample <= THE_NB_SAMPLES; ++aSample)
    {
      gp_Pnt aPoint;
      aCompute.Value().Value(1, double(aSample) / THE_NB_SAMPLES, aPoint);
      aMaxDeviation = std::max(aMaxDeviation, std::abs(aPoint.Y() - std::sin(0.3 * aPoint.X())));
      EXPECT_GE(aPoint.X(), -1.e-6);
      EXPECT_LE(aPoint.X(), 10.0 + 1.e-6);
    }
    EXPECT_LE(aMaxDeviation, 1.e-6);
    EXPECT_LE(maxDistanceToFit(aLine, aCompute.Value()), 1.e-6);
  }
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, EqualPointsInside_GivesNoCurveWithEqualKnots)
{
  // Every knot vector which meets tolerance has two knots among equal points.
  const AppDef_MultiLine aLine = sineWithEqualPoints(50);

  AppDef_BSplineCompute aCompute(4, 8, 1.e-4, 1.e-4, 5, true, Approx_Centripetal);
  aCompute.Perform(aLine);

  EXPECT_FALSE(aCompute.IsAllApproximated());
  EXPECT_EQ(aCompute.Value().NbCurves(), 0);
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, EqualPointsAtEnd_UnreachableTolerance_GivesNoCurve)
{
  const AppDef_MultiLine aLine = sineWithEqualPoints(93);

  AppDef_BSplineCompute aCompute(4, 8, 1.e-15, 1.e-15, 5);
  aCompute.Perform(aLine);

  EXPECT_FALSE(aCompute.IsAllApproximated());
  EXPECT_EQ(aCompute.Value().NbCurves(), 0);
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, EqualPoints_NoFitAccepted_GivesBestFit)
{
  // Equal points prevent interpolation, and second point reverses fitted tangent.
  AppDef_MultiLine            aLine = sineWithSecondPointAt(21, -0.003);
  AppDef_MultiPointConstraint aPoint(1, 0);
  aPoint.SetPoint(1, aLine.Value(10).Point(1));
  aLine.SetValue(11, aPoint);

  AppDef_BSplineCompute aCompute(4, 8, 1.e-15, 1.e-15, 5);
  aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
  aCompute.Perform(aLine);

  ASSERT_TRUE(aCompute.IsAllApproximated());
  EXPECT_FALSE(aCompute.IsToleranceReached());
  ASSERT_GT(aCompute.Value().NbCurves(), 0);
  double aTol3d = 0.0, aTol2d = 0.0;
  aCompute.Error(aTol3d, aTol2d);
  EXPECT_LT(aTol3d, 1.0);
  const NCollection_Array1<double>& aKnots = aCompute.Value().Knots();
  for (int anIndex = aKnots.Lower() + 1; anIndex <= aKnots.Upper(); ++anIndex)
  {
    EXPECT_GT(aKnots(anIndex), aKnots(anIndex - 1));
  }
}

//==================================================================================================

TEST(AppDef_BSplineComputeTest, TangencyConstraint_ToleranceReached_HoldsWithinCurveRange)
{
  // If second parameter is below zero, curve meets second point only outside its range.
  const AppDef_MultiLine aLine = sineWithSecondPointAt(201, -0.01);

  AppDef_BSplineCompute aCompute(4, 8, 5.e-4, 5.e-4, 5);
  aCompute.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
  aCompute.Perform(aLine);

  ASSERT_TRUE(aCompute.IsAllApproximated());
  ASSERT_TRUE(aCompute.IsToleranceReached());
  EXPECT_LE(maxDistanceToFit(aLine, aCompute.Value()), 5.e-4);
}
