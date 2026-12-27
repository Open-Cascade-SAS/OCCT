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

#include <AppDef_Compute.hxx>
#include <Approx_ParametrizationType.hxx>
#include <AppDef_MultiLine.hxx>
#include <AppDef_MultiPointConstraint.hxx>
#include <AppParCurves_MultiCurve.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>

#include <gtest/gtest.h>
#include <array>
#include <cmath>
#include <algorithm>

namespace
{
// Rounding of this offset exceeds tolerance.
constexpr double THE_FAR_OFFSET = 1.e9;

//==================================================================================================

AppDef_MultiLine makeParabola(const double theOffset, const int theNb3d, const int theNb2d)
{
  AppDef_MultiLine aLine(6);
  for (int anIndex = 1; anIndex <= 6; ++anIndex)
  {
    const double                aT = double(anIndex - 1) / 5.0;
    AppDef_MultiPointConstraint aPoint(theNb3d, theNb2d);
    if (theNb3d != 0)
    {
      aPoint.SetPoint(1, gp_Pnt(theOffset + aT, theOffset + aT * aT, 0));
      aPoint.SetTang(1, gp_Vec(1, 2 * aT, 0));
    }
    if (theNb2d != 0)
    {
      aPoint.SetPoint2d(theNb3d + 1, gp_Pnt2d(theOffset + aT, theOffset + aT * aT));
      aPoint.SetTang2d(theNb3d + 1, gp_Vec2d(1, 2 * aT));
    }
    aLine.SetValue(anIndex, aPoint);
  }
  return aLine;
}
} // namespace

//==================================================================================================

TEST(AppDef_ComputeStatus, InterpolationReportsUnreachedTolerance)
{
  for (const int aChannels : std::array<int, 3>{1, 2, 3})
  {
    SCOPED_TRACE(aChannels);
    const AppDef_MultiLine aLine =
      makeParabola(THE_FAR_OFFSET, aChannels & 1, (aChannels >> 1) & 1);
    const AppDef_Compute aFit(aLine, 4, 8, 1.e-12, 1.e-12, 0, true);
    ASSERT_TRUE(aFit.IsAllApproximated());
    ASSERT_GT(aFit.NbMultiCurves(), 0);
    bool isWithinTolerance = true;
    for (int anIndex = 1; anIndex <= aFit.NbMultiCurves(); ++anIndex)
    {
      double aTolerance3d, aTolerance2d;
      aFit.Error(anIndex, aTolerance3d, aTolerance2d);
      isWithinTolerance = isWithinTolerance && aTolerance3d <= 1.e-12 && aTolerance2d <= 1.e-12;
    }
    EXPECT_FALSE(isWithinTolerance);
    EXPECT_EQ(aFit.IsToleranceReached(), isWithinTolerance);
  }
}

//==================================================================================================

TEST(AppDef_ComputeStatus, FreshPerformResetsAcceptedResultStatus)
{
  AppDef_Compute aFit(4, 8, 1.e-12, 1.e-12, 0, true);
  EXPECT_FALSE(aFit.IsToleranceReached());
  aFit.Perform(makeParabola(0., 1, 0));
  ASSERT_TRUE(aFit.IsAllApproximated());
  EXPECT_TRUE(aFit.IsToleranceReached());
  aFit.Perform(makeParabola(THE_FAR_OFFSET, 1, 0));
  ASSERT_TRUE(aFit.IsAllApproximated());
  EXPECT_FALSE(aFit.IsToleranceReached());
  aFit.Perform(makeParabola(0., 1, 0));
  ASSERT_TRUE(aFit.IsAllApproximated());
  EXPECT_TRUE(aFit.IsToleranceReached());
}

//==================================================================================================

TEST(AppDef_ComputeStatus, StraightInterpolationKeepsBothEndpoints)
{
  AppDef_MultiLine aLine(2);
  const gp_Pnt     aFirst(1.e16, 1.e16, 0), aLast(1., 1., 0);
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 0);
    aPoint.SetPoint(1, anIndex == 1 ? aFirst : aLast);
    aLine.SetValue(anIndex, aPoint);
  }
  const AppDef_Compute aFit(aLine, 4, 8, 1.e-12, 1.e-12, 0, true);
  ASSERT_TRUE(aFit.IsAllApproximated());
  ASSERT_EQ(aFit.NbMultiCurves(), 1);
  EXPECT_TRUE(aFit.IsToleranceReached());
  gp_Pnt aPoint;
  aFit.Value().Value(1, 0., aPoint);
  EXPECT_EQ(aPoint.Distance(aFirst), 0.);
  aFit.Value().Value(1, 1., aPoint);
  EXPECT_EQ(aPoint.Distance(aLast), 0.);
  double aTolerance3d, aTolerance2d;
  aFit.Error(1, aTolerance3d, aTolerance2d);
  EXPECT_EQ(aTolerance3d, 0.);
  EXPECT_EQ(aTolerance2d, 0.);
}

//==================================================================================================

TEST(AppDef_ComputeStatus, SubdividedQuadraticAndLinearPiecesReachTolerance)
{
  // The quadratic and linear pieces have the same tangent at t=0.5.
  AppDef_MultiLine aLine(27);
  for (int anIndex = 1; anIndex <= 27; ++anIndex)
  {
    const double                aT = double(anIndex - 1) / 26.0;
    AppDef_MultiPointConstraint aPoint(1, 0);
    aPoint.SetPoint(1, gp_Pnt(aT, aT < 0.5 ? aT * aT : aT - 0.25, 0.0));
    aPoint.SetTang(1, gp_Vec(1.0, aT < 0.5 ? 2.0 * aT : 1.0, 0.0));
    aLine.SetValue(anIndex, aPoint);
  }
  const AppDef_Compute aFit(aLine, 4, 8, 1.e-10, 1.e-10, 0, true);
  ASSERT_TRUE(aFit.IsAllApproximated());
  ASSERT_GT(aFit.NbMultiCurves(), 1);
  double aMaximumError = 0.0;
  for (int anIndex = 1; anIndex <= aFit.NbMultiCurves(); ++anIndex)
  {
    double aTolerance3d, aTolerance2d;
    aFit.Error(anIndex, aTolerance3d, aTolerance2d);
    aMaximumError = std::max(aMaximumError, aTolerance3d);
  }
  EXPECT_LE(aMaximumError, 1.e-10);
  EXPECT_TRUE(aFit.IsToleranceReached());
  std::array<bool, 27> aCovered{};
  for (int aSegment = 1; aSegment <= aFit.NbMultiCurves(); ++aSegment)
  {
    const NCollection_Array1<double>& aParameters = aFit.Parameters(aSegment);
    ASSERT_GE(aParameters.Lower(), 1);
    ASSERT_LE(aParameters.Upper(), 27);
    for (int anIndex = aParameters.Lower(); anIndex <= aParameters.Upper(); ++anIndex)
    {
      gp_Pnt aPoint;
      aFit.Value(aSegment).Value(1, aParameters(anIndex), aPoint);
      EXPECT_LE(aPoint.Distance(aLine.Value(anIndex).Point(1)), 1.e-10);
      aCovered[static_cast<size_t>(anIndex - 1)] = true;
    }
  }
  for (const bool aPointCovered : aCovered)
  {
    EXPECT_TRUE(aPointCovered);
  }
}

//==================================================================================================

TEST(AppDef_ComputeStatus, Many2dChannelsKeepAllInputPoints)
{
  constexpr double aTolerance = 1.e-7;
  for (const int aNbChannels : std::array<int, 5>{1, 3, 4, 5, 8})
  {
    SCOPED_TRACE(aNbChannels);
    AppDef_MultiLine aLine(7);
    for (int anIndex = 1; anIndex <= 7; ++anIndex)
    {
      AppDef_MultiPointConstraint aPoint(0, aNbChannels);
      const double                aX = anIndex == 7 ? 1.0 : (anIndex - 1) * 0.01;
      const double                aY = anIndex == 7 ? 0.1 : 0.01 * std::sin(double(anIndex - 1));
      for (int aChannel = 1; aChannel <= aNbChannels; ++aChannel)
      {
        aPoint.SetPoint2d(aChannel, gp_Pnt2d(aX, aY));
      }
      aLine.SetValue(anIndex, aPoint);
    }
    const AppDef_Compute aFit(aLine, 4, 8, aTolerance, aTolerance, 0, true);
    ASSERT_TRUE(aFit.IsAllApproximated());
    ASSERT_GT(aFit.NbMultiCurves(), 0);
    EXPECT_TRUE(aFit.IsToleranceReached());
    std::array<bool, 7> isCovered{};
    for (int aSegment = 1; aSegment <= aFit.NbMultiCurves(); ++aSegment)
    {
      const AppParCurves_MultiCurve& aCurve = aFit.Value(aSegment);
      ASSERT_EQ(aCurve.NbCurves(), aNbChannels);
      const NCollection_Array1<double>& aParameters = aFit.Parameters(aSegment);
      ASSERT_GE(aParameters.Lower(), 1);
      ASSERT_LE(aParameters.Upper(), 7);
      for (int anIndex = aParameters.Lower(); anIndex <= aParameters.Upper(); ++anIndex)
      {
        isCovered[anIndex - 1]                         = true;
        const AppDef_MultiPointConstraint aSourcePoint = aLine.Value(anIndex);
        for (int aChannel = 1; aChannel <= aNbChannels; ++aChannel)
        {
          gp_Pnt2d aPoint;
          aCurve.Value(aChannel, aParameters.Value(anIndex), aPoint);
          EXPECT_LE(aPoint.Distance(aSourcePoint.Point2d(aChannel)), aTolerance);
        }
      }
      for (int aChannel = 1; aChannel <= aNbChannels; ++aChannel)
      {
        for (int aSample = 0; aSample <= 100; ++aSample)
        {
          gp_Pnt2d aPoint;
          aCurve.Value(aChannel, aSample / 100.0, aPoint);
          EXPECT_LE(aPoint.Distance(gp_Pnt2d(0., 0.)), 2.0);
        }
      }
    }
    for (const bool isPointCovered : isCovered)
    {
      EXPECT_TRUE(isPointCovered);
    }
  }
}

namespace
{
//==================================================================================================

AppDef_MultiLine makeWaveLine(const int theNb3d, const int theNb2d)
{
  AppDef_MultiLine aLine(8);
  for (int anIndex = 1; anIndex <= 8; ++anIndex)
  {
    const double                aT = double(anIndex - 1) / 7.0;
    AppDef_MultiPointConstraint aPoint(theNb3d, theNb2d);
    if (theNb3d != 0)
    {
      aPoint.SetPoint(1, gp_Pnt(aT, std::sin(5.0 * aT), 0.1 * aT * aT));
      aPoint.SetTang(1, gp_Vec(1.0, 5.0 * std::cos(5.0 * aT), 0.2 * aT));
    }
    if (theNb2d != 0)
    {
      aPoint.SetPoint2d(theNb3d + 1, gp_Pnt2d(aT, std::sin(5.0 * aT)));
      aPoint.SetTang2d(theNb3d + 1, gp_Vec2d(1.0, 5.0 * std::cos(5.0 * aT)));
    }
    aLine.SetValue(anIndex, aPoint);
  }
  return aLine;
}
} // namespace

//==================================================================================================

TEST(AppDef_CachedFit, SubdividesUnreachedEightPointFit)
{
  constexpr double aTolerance = 1.e-7;
  for (const int aChannels : std::array<int, 3>{1, 2, 3})
  {
    SCOPED_TRACE(aChannels);
    const int              aNb3d = aChannels & 1;
    const int              aNb2d = (aChannels >> 1) & 1;
    const AppDef_MultiLine aLine = makeWaveLine(aNb3d, aNb2d);
    const AppDef_Compute
      aFit(aLine, 4, 8, aTolerance, aTolerance, 0, true, Approx_IsoParametric, false);
    ASSERT_TRUE(aFit.IsAllApproximated());
    ASSERT_GT(aFit.NbMultiCurves(), 0);
    EXPECT_TRUE(aFit.IsToleranceReached());
    std::array<bool, 8> aCovered{};
    for (int aSegment = 1; aSegment <= aFit.NbMultiCurves(); ++aSegment)
    {
      double aError3d, aError2d;
      aFit.Error(aSegment, aError3d, aError2d);

      EXPECT_LE(aError3d, aTolerance);
      EXPECT_LE(aError2d, aTolerance);
      const NCollection_Array1<double>& aParameters = aFit.Parameters(aSegment);
      ASSERT_GE(aParameters.Lower(), 1);
      ASSERT_LE(aParameters.Upper(), 8);
      EXPECT_LE(aFit.Value(aSegment).Degree(), 8);
      for (int anIndex = aParameters.Lower(); anIndex <= aParameters.Upper(); ++anIndex)
      {
        aCovered[static_cast<size_t>(anIndex - 1)] = true;
        if (aNb3d != 0)
        {
          gp_Pnt aPoint;
          aFit.Value(aSegment).Value(1, aParameters(anIndex), aPoint);
          EXPECT_LE(aPoint.Distance(aLine.Value(anIndex).Point(1)), aTolerance);
        }
        if (aNb2d != 0)
        {
          gp_Pnt2d aPoint;
          aFit.Value(aSegment).Value(aNb3d + 1, aParameters(anIndex), aPoint);
          EXPECT_LE(aPoint.Distance(aLine.Value(anIndex).Point2d(aNb3d + 1)), aTolerance);
        }
      }
    }
    for (const bool aPointCovered : aCovered)
      EXPECT_TRUE(aPointCovered);
  }
}

//==================================================================================================

TEST(AppDef_CachedFit, WithoutCuttingKeepsBestFit)
{
  const AppDef_MultiLine aLine = makeWaveLine(1, 1);
  const AppDef_Compute   aFit(aLine, 4, 8, 1.e-7, 1.e-7, 0, false, Approx_IsoParametric, false);
  ASSERT_EQ(aFit.NbMultiCurves(), 1);
  ASSERT_EQ(aFit.Parameters().Lower(), 1);
  ASSERT_EQ(aFit.Parameters().Upper(), 8);
  EXPECT_FALSE(aFit.IsToleranceReached());
  double aError3d, aError2d;
  aFit.Error(1, aError3d, aError2d);
  EXPECT_GT(aError3d, 1.e-7);
  EXPECT_GT(aError2d, 1.e-7);
}

//==================================================================================================

TEST(AppDef_CachedFit, AbsentChannelHasZeroError)
{
  constexpr double aTolerance = 1.e-6;
  for (const bool is3d : {false, true})
  {
    SCOPED_TRACE(is3d);
    AppDef_MultiLine aLine(7);
    for (int anIndex = 1; anIndex <= 7; ++anIndex)
    {
      AppDef_MultiPointConstraint aPoint(is3d ? 1 : 0, is3d ? 0 : 1);
      const double                aX = anIndex == 7 ? 1.0 : (anIndex - 1) * 0.01;
      const double                aY = anIndex == 7 ? 0.1 : 0.01 * std::sin(double(anIndex - 1));
      if (is3d)
      {
        aPoint.SetPoint(1, gp_Pnt(aX, aY, 0.0));
      }
      else
      {
        aPoint.SetPoint2d(1, gp_Pnt2d(aX, aY));
      }
      aLine.SetValue(anIndex, aPoint);
    }
    const AppDef_Compute
      aFit(aLine, 4, 8, is3d ? aTolerance : 0.0, is3d ? 0.0 : aTolerance, 0, true);
    ASSERT_TRUE(aFit.IsAllApproximated());
    ASSERT_GT(aFit.NbMultiCurves(), 0);
    EXPECT_TRUE(aFit.IsToleranceReached());
    for (int aSegment = 1; aSegment <= aFit.NbMultiCurves(); ++aSegment)
    {
      double aError3d, aError2d;
      aFit.Error(aSegment, aError3d, aError2d);
      EXPECT_EQ(is3d ? aError2d : aError3d, 0.0);
      EXPECT_LE(is3d ? aError3d : aError2d, aTolerance);
    }
  }
}
