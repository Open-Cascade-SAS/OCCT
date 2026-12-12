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

#include <BSplSLib.hxx>
#include <BSplSLib_Cache.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

namespace
{
void initKnots(NCollection_Array1<double>& theKnots)
{
  for (int anIndex = theKnots.Lower(); anIndex <= theKnots.Upper(); ++anIndex)
  {
    theKnots.SetValue(anIndex, static_cast<double>(anIndex - theKnots.Lower()));
  }
}
} // namespace

//==================================================================================================

TEST(BSplSLibTest, UnitWeights_SmallSurface_ReturnsNonOwning)
{
  const int                        aNbU     = 4;
  const int                        aNbV     = 5;
  const NCollection_Array2<double> aWeights = BSplSLib::UnitWeights(aNbU, aNbV);

  EXPECT_EQ(aWeights.ColLength(), aNbU);
  EXPECT_EQ(aWeights.RowLength(), aNbV);
  EXPECT_EQ(aWeights.Size(), aNbU * aNbV);
  EXPECT_FALSE(aWeights.IsDeletable());

  for (int i = 1; i <= aNbU; ++i)
  {
    for (int j = 1; j <= aNbV; ++j)
    {
      EXPECT_DOUBLE_EQ(aWeights(i, j), 1.0);
    }
  }
}

//==================================================================================================

TEST(BSplSLibTest, UnitWeights_MaxBezierSize_ReturnsNonOwning)
{
  // Max Bezier: 26x26 = 676 poles, well within limit
  const int                        aNbU     = 26;
  const int                        aNbV     = 26;
  const NCollection_Array2<double> aWeights = BSplSLib::UnitWeights(aNbU, aNbV);

  EXPECT_EQ(aWeights.Size(), aNbU * aNbV);
  EXPECT_FALSE(aWeights.IsDeletable());
  EXPECT_DOUBLE_EQ(aWeights(1, 1), 1.0);
  EXPECT_DOUBLE_EQ(aWeights(aNbU, aNbV), 1.0);
}

//==================================================================================================

TEST(BSplSLibTest, UnitWeights_AtMaxLimit_ReturnsNonOwning)
{
  // Exactly at the limit: 2049 total poles
  const int                        aNbU     = 3;
  const int                        aNbV     = 683;
  const NCollection_Array2<double> aWeights = BSplSLib::UnitWeights(aNbU, aNbV);

  EXPECT_EQ(aWeights.Size(), aNbU * aNbV);
  EXPECT_FALSE(aWeights.IsDeletable());
  EXPECT_DOUBLE_EQ(aWeights(1, 1), 1.0);
  EXPECT_DOUBLE_EQ(aWeights(aNbU, aNbV), 1.0);
}

//==================================================================================================

TEST(BSplSLibTest, UnitWeights_OverMaxLimit_ReturnsOwning)
{
  // Over the limit: needs allocation
  const int                        aNbU     = 50;
  const int                        aNbV     = 50;
  const NCollection_Array2<double> aWeights = BSplSLib::UnitWeights(aNbU, aNbV);

  EXPECT_EQ(aWeights.ColLength(), aNbU);
  EXPECT_EQ(aWeights.RowLength(), aNbV);
  EXPECT_EQ(aWeights.Size(), aNbU * aNbV);
  EXPECT_TRUE(aWeights.IsDeletable());

  for (int i = 1; i <= aNbU; ++i)
  {
    for (int j = 1; j <= aNbV; ++j)
    {
      EXPECT_DOUBLE_EQ(aWeights(i, j), 1.0);
    }
  }
}

//==================================================================================================

TEST(BSplSLibTest, UnitWeights_SingleElement)
{
  const NCollection_Array2<double> aWeights = BSplSLib::UnitWeights(1, 1);

  EXPECT_EQ(aWeights.Size(), 1);
  EXPECT_FALSE(aWeights.IsDeletable());
  EXPECT_DOUBLE_EQ(aWeights(1, 1), 1.0);
}

//==================================================================================================

TEST(BSplSLibTest, InteriorIntervalIsPreserved)
{
  NCollection_Array1<double> aKnots(1, 5);
  initKnots(aKnots);
  const BSplSLib::LocalSpan aSpan = BSplSLib::SelectLocalSpan(1.5, 0, 2, 3, 1, 5, aKnots, false);
  EXPECT_DOUBLE_EQ(aSpan.Parameter, 1.5);
  EXPECT_EQ(aSpan.First, 2);
  EXPECT_EQ(aSpan.Last, 3);
  EXPECT_FALSE(aSpan.IsKnot);
}

//==================================================================================================

TEST(BSplSLibTest, InteriorKnotSelectsRequestedSide)
{
  NCollection_Array1<double> aKnots(1, 5);
  initKnots(aKnots);

  const BSplSLib::LocalSpan aLeft = BSplSLib::SelectLocalSpan(2.0, -1, 3, 3, 1, 5, aKnots, false);
  EXPECT_EQ(aLeft.First, 2);
  EXPECT_EQ(aLeft.Last, 3);
  EXPECT_TRUE(aLeft.IsKnot);

  const BSplSLib::LocalSpan aDefault = BSplSLib::SelectLocalSpan(2.0, 0, 3, 3, 1, 5, aKnots, false);
  EXPECT_EQ(aDefault.First, 3);
  EXPECT_EQ(aDefault.Last, 4);
  EXPECT_TRUE(aDefault.IsKnot);

  const BSplSLib::LocalSpan aRight = BSplSLib::SelectLocalSpan(2.0, 1, 3, 3, 1, 5, aKnots, false);
  EXPECT_EQ(aRight.First, 3);
  EXPECT_EQ(aRight.Last, 4);
  EXPECT_TRUE(aRight.IsKnot);
}

//==================================================================================================

TEST(BSplSLibTest, BoundariesSelectOnlyValidAdjacentSpan)
{
  NCollection_Array1<double> aKnots(1, 5);
  initKnots(aKnots);

  for (const int aSide : {-1, 0, 1})
  {
    const BSplSLib::LocalSpan aFirst =
      BSplSLib::SelectLocalSpan(aKnots.Value(1), aSide, 1, 1, 1, 5, aKnots, false);
    EXPECT_EQ(aFirst.First, 1);
    EXPECT_EQ(aFirst.Last, 2);

    const BSplSLib::LocalSpan aLast =
      BSplSLib::SelectLocalSpan(aKnots.Value(5), aSide, 5, 5, 1, 5, aKnots, false);
    EXPECT_EQ(aLast.First, 4);
    EXPECT_EQ(aLast.Last, 5);
  }
}

//==================================================================================================

TEST(BSplSLibTest, PeriodicSeamMapsToRequestedBoundary)
{
  NCollection_Array1<double> aKnots(1, 5);
  initKnots(aKnots);

  const BSplSLib::LocalSpan aLeft =
    BSplSLib::SelectLocalSpan(aKnots.Value(1), -1, 1, 1, 1, 5, aKnots, true);
  EXPECT_DOUBLE_EQ(aLeft.Parameter, aKnots.Value(5));
  EXPECT_EQ(aLeft.First, 4);
  EXPECT_EQ(aLeft.Last, 5);
  EXPECT_TRUE(aLeft.IsKnot);

  const BSplSLib::LocalSpan aRight =
    BSplSLib::SelectLocalSpan(aKnots.Value(5), 1, 5, 5, 1, 5, aKnots, true);
  EXPECT_DOUBLE_EQ(aRight.Parameter, aKnots.Value(1));
  EXPECT_EQ(aRight.First, 1);
  EXPECT_EQ(aRight.Last, 2);
  EXPECT_TRUE(aRight.IsKnot);
}

//==================================================================================================

TEST(BSplSLibTest, LocatedIntervalIsClampedToActiveKnotRange)
{
  NCollection_Array1<double> aKnots(1, 5);
  initKnots(aKnots);

  const BSplSLib::LocalSpan aBefore = BSplSLib::SelectLocalSpan(-0.5, 0, 0, 1, 1, 5, aKnots, false);
  EXPECT_EQ(aBefore.First, 1);
  EXPECT_EQ(aBefore.Last, 2);

  const BSplSLib::LocalSpan anAfter = BSplSLib::SelectLocalSpan(4.5, 0, 5, 6, 1, 5, aKnots, false);
  EXPECT_EQ(anAfter.First, 4);
  EXPECT_EQ(anAfter.Last, 5);
}

//==================================================================================================

TEST(BSplSLibTest, ReversedLocatedRangeUsesLastAdjacentSpan)
{
  NCollection_Array1<double> aKnots(1, 7);
  initKnots(aKnots);

  const BSplSLib::LocalSpan aSpan = BSplSLib::SelectLocalSpan(2.5, 0, 4, 3, 1, 7, aKnots, false);
  EXPECT_DOUBLE_EQ(aSpan.Parameter, 2.5);
  EXPECT_EQ(aSpan.First, 2);
  EXPECT_EQ(aSpan.Last, 3);
  EXPECT_FALSE(aSpan.IsKnot);
}

TEST(BSplSLibTest, FlatSpanHintKeepsSelectedPolynomial)
{
  // X equals U on span 2 and 2 - U on span 3. An explicit span selects
  // which line to extrapolate.
  const double               aUValues[] = {0., 0., 1., 2., 2.};
  const double               aVValues[] = {0., 0., 1., 1.};
  NCollection_Array1<double> aUKnots(aUValues[0], 1, 5);
  NCollection_Array1<double> aVKnots(aVValues[0], 1, 4);
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  const double               aX[] = {0., 1., 0.};
  for (int aRow = 1; aRow <= 3; ++aRow)
  {
    for (int aCol = 1; aCol <= 2; ++aCol)
    {
      aPoles(aRow, aCol) = gp_Pnt(aX[aRow - 1], static_cast<double>(aCol - 1), 0.);
    }
  }

  struct Case
  {
    int    UIndex;
    double X;
    double DUX;
  };

  // Hint 4 lies past the last domain span.
  for (const Case& aCase :
       {Case{3, 1.5, -1.0}, Case{2, 0.5, 1.0}, Case{0, 0.5, 1.0}, Case{4, 0.5, 1.0}})
  {
    gp_Pnt aPoint;
    gp_Vec aDU, aDV;
    BSplSLib::D1(0.5,
                 0.25,
                 aCase.UIndex,
                 0,
                 aPoles,
                 nullptr,
                 aUKnots,
                 aVKnots,
                 nullptr,
                 nullptr,
                 1,
                 1,
                 false,
                 false,
                 false,
                 false,
                 aPoint,
                 aDU,
                 aDV);
    EXPECT_NEAR(aPoint.X(), aCase.X, 1.0e-14) << "hint=" << aCase.UIndex;
    EXPECT_NEAR(aPoint.Y(), 0.25, 1.0e-14) << "hint=" << aCase.UIndex;
    EXPECT_NEAR(aDU.X(), aCase.DUX, 1.0e-14) << "hint=" << aCase.UIndex;
    EXPECT_NEAR(aDV.Y(), 1.0, 1.0e-14) << "hint=" << aCase.UIndex;
  }
}

//==================================================================================================

TEST(BSplSLibTest, AffineValueFromActivePoles)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  aPoles.Init(gp_Pnt(15000.0, 0.0, 0.0));
  aPoles(3, 2).SetY(1.0);
  const double                     aUKnotsValues[] = {0.0, 0.0, 0.0, 1.0, 1.0, 1.0};
  const NCollection_Array1<double> aUKnots(aUKnotsValues[0], 1, 6);
  const double                     aVKnotsValues[] = {0.0, 0.0, 1.0, 1.0};
  const NCollection_Array1<double> aVKnots(aVKnotsValues[0], 1, 4);
  const gp_Pnt                     anOrigin(15000.0, 0.0, 0.0);
  const gp_Vec                     aDirection(1.0, 1.0, 0.0);
  EXPECT_DOUBLE_EQ(
    BSplSLib::EvalAffine(0.5, 0.5, aPoles, nullptr, aUKnots, aVKnots, 2, 1, anOrigin, aDirection),
    0.125);
  NCollection_Array2<double> aWeights(1, 3, 1, 2);
  aWeights.Init(1.0);
  aWeights(3, 2) = 2.0;
  EXPECT_DOUBLE_EQ(
    BSplSLib::EvalAffine(0.5, 0.5, aPoles, &aWeights, aUKnots, aVKnots, 2, 1, anOrigin, aDirection),
    2.0 / 9.0);
}

//==================================================================================================

TEST(BSplSLibTest, CommonWeightScalePreservesRationalEvaluation)
{
  const double                     aFlat[] = {0.0, 0.0, 1.0, 1.0};
  const NCollection_Array1<double> aKnots(aFlat[0], 1, 4);
  NCollection_Array2<gp_Pnt>       aPoles(1, 2, 1, 2);
  NCollection_Array2<double>       aWeights(1, 2, 1, 2);
  for (const double aScale : {0x1p1000, 1.0, 0x1p-1000})
  {
    // At the midpoint the two rows have normalized weights 2/3 and 1/3.
    for (const double aSecondX : {0x1p41, -0x1p41})
    {
      for (size_t aCol = 0; aCol < 2; ++aCol)
      {
        aPoles.ChangeAt(0, aCol)   = gp_Pnt(0x1p40, 0.0, double(aCol));
        aPoles.ChangeAt(1, aCol)   = gp_Pnt(aSecondX, 1.0, double(aCol));
        aWeights.ChangeAt(0, aCol) = aScale;
        aWeights.ChangeAt(1, aCol) = 0.5 * aScale;
      }
      const double anExpectedX = (0x1p40 + 0.5 * aSecondX) / 1.5;
      EXPECT_DOUBLE_EQ(BSplSLib::EvalAffine(0.5,
                                            0.5,
                                            aPoles,
                                            &aWeights,
                                            aKnots,
                                            aKnots,
                                            1,
                                            1,
                                            gp_Pnt(),
                                            gp_Vec(1.0, 0.0, 0.0)),
                       anExpectedX);
      gp_Pnt aPoint;
      BSplSLib::D0(0.5,
                   0.5,
                   0,
                   0,
                   aPoles,
                   &aWeights,
                   aKnots,
                   aKnots,
                   nullptr,
                   nullptr,
                   1,
                   1,
                   true,
                   false,
                   false,
                   false,
                   aPoint);
      EXPECT_DOUBLE_EQ(aPoint.X(), anExpectedX);
      double aDenominator;
      BSplSLib::HomogeneousD0(0.5,
                              0.5,
                              0,
                              0,
                              aPoles,
                              &aWeights,
                              aKnots,
                              aKnots,
                              nullptr,
                              nullptr,
                              1,
                              1,
                              true,
                              false,
                              false,
                              false,
                              aDenominator,
                              aPoint);
      EXPECT_DOUBLE_EQ(aDenominator, 0.75 * aScale);
      if (aSecondX < 0.0)
      {
        EXPECT_EQ(aPoint.X(), 0.0);
      }
      gp_Vec aDU, aDV;
      double aDUWeight, aDVWeight;
      BSplSLib::HomogeneousD1(0.5,
                              0.5,
                              0,
                              0,
                              aPoles,
                              &aWeights,
                              aKnots,
                              aKnots,
                              nullptr,
                              nullptr,
                              1,
                              1,
                              true,
                              false,
                              false,
                              false,
                              aPoint,
                              aDU,
                              aDV,
                              aDenominator,
                              aDUWeight,
                              aDVWeight);
      EXPECT_DOUBLE_EQ(aPoint.Y(), 0.25 * aScale);
      EXPECT_DOUBLE_EQ(aDU.Y(), 0.5 * aScale);
      EXPECT_DOUBLE_EQ(aDenominator, 0.75 * aScale);
      EXPECT_DOUBLE_EQ(aDUWeight, -0.5 * aScale);
      EXPECT_EQ(aDVWeight, 0.0);

      gp_Vec aDUU, aDVV, aDUV, aDUUU, aDVVV, aDUUV, aDUVV;
      BSplSLib::D3(0.5,
                   0.5,
                   0,
                   0,
                   aPoles,
                   &aWeights,
                   aKnots,
                   aKnots,
                   nullptr,
                   nullptr,
                   1,
                   1,
                   true,
                   false,
                   false,
                   false,
                   aPoint,
                   aDU,
                   aDV,
                   aDUU,
                   aDVV,
                   aDUV,
                   aDUUU,
                   aDVVV,
                   aDUUV,
                   aDUVV);
      EXPECT_DOUBLE_EQ(aPoint.X(), anExpectedX);
      const double aDelta = aSecondX - 0x1p40;
      EXPECT_DOUBLE_EQ(aDU.X(), (8.0 / 9.0) * aDelta);
      EXPECT_DOUBLE_EQ(aDUU.X(), (32.0 / 27.0) * aDelta);
      EXPECT_DOUBLE_EQ(aDUUU.X(), (64.0 / 27.0) * aDelta);
      EXPECT_DOUBLE_EQ(aDV.Z(), 1.0);
      NCollection_Array2<gp_Pnt> aCoefficients(1, 2, 1, 2);
      NCollection_Array2<double> aWeightCoefficients(1, 2, 1, 2);
      BSplSLib::BuildCache(0.5,
                           0.5,
                           0.5,
                           0.5,
                           false,
                           false,
                           1,
                           1,
                           0,
                           0,
                           aKnots,
                           aKnots,
                           aPoles,
                           &aWeights,
                           aCoefficients,
                           &aWeightCoefficients);
      EXPECT_DOUBLE_EQ(aWeightCoefficients.At(0, 0), 0.75 * aScale);
      EXPECT_DOUBLE_EQ(aCoefficients.At(0, 0).Y(), 0.25 * aScale);
      if (aSecondX < 0.0)
      {
        EXPECT_EQ(aCoefficients.At(0, 0).X(), 0.0);
      }

      BSplSLib_Cache aCache(1, false, aKnots, 1, false, aKnots, &aWeights);
      aCache.BuildCache(0.5, 0.5, aKnots, aKnots, aPoles, &aWeights);
      aCache.D1(0.5, 0.5, aPoint, aDU, aDV);
      EXPECT_DOUBLE_EQ(aPoint.X(), anExpectedX);
      EXPECT_DOUBLE_EQ(aDU.X(), (8.0 / 9.0) * aDelta);
    }
  }
}

//==================================================================================================

TEST(BSplSLibTest, HomogeneousEvaluationRetainsConstantWeight)
{
  const double                     aFlat[] = {0.0, 0.0, 1.0, 1.0};
  const NCollection_Array1<double> aKnots(aFlat[0], 1, 4);
  NCollection_Array2<gp_Pnt>       aPoles(1, 2, 1, 2);
  NCollection_Array2<double>       aWeights(1, 2, 1, 2);
  aWeights.Init(3.0);
  for (size_t i = 0; i < 2; ++i)
  {
    for (size_t j = 0; j < 2; ++j)
    {
      aPoles.ChangeAt(i, j) = gp_Pnt(double(i), double(j), 1.0);
    }
  }
  gp_Pnt aNumerator;
  gp_Vec aDU, aDV;
  double aWeight, aDUWeight, aDVWeight;
  BSplSLib::HomogeneousD0(0.5,
                          0.25,
                          0,
                          0,
                          aPoles,
                          &aWeights,
                          aKnots,
                          aKnots,
                          nullptr,
                          nullptr,
                          1,
                          1,
                          true,
                          true,
                          false,
                          false,
                          aWeight,
                          aNumerator);
  EXPECT_EQ(aWeight, 3.0);
  EXPECT_EQ(aNumerator.X(), 1.5);
  BSplSLib::HomogeneousD1(0.5,
                          0.25,
                          0,
                          0,
                          aPoles,
                          &aWeights,
                          aKnots,
                          aKnots,
                          nullptr,
                          nullptr,
                          1,
                          1,
                          true,
                          true,
                          false,
                          false,
                          aNumerator,
                          aDU,
                          aDV,
                          aWeight,
                          aDUWeight,
                          aDVWeight);
  EXPECT_EQ(aWeight, 3.0);
  EXPECT_EQ(aDUWeight, 0.0);
  EXPECT_EQ(aDVWeight, 0.0);
  EXPECT_EQ(aNumerator.Y(), 0.75);
  EXPECT_EQ(aDU.X(), 3.0);
  EXPECT_EQ(aDV.Y(), 3.0);
}

//==================================================================================================

TEST(BSplSLibTest, AdjacentWeightsProduceDifferentContributions)
{
  const double                     aFlat[] = {0.0, 0.0, 1.0, 1.0};
  const NCollection_Array1<double> aKnots(aFlat[0], 1, 4);
  NCollection_Array2<gp_Pnt>       aPoles(1, 2, 1, 2);
  NCollection_Array2<double>       aWeights(1, 2, 1, 2);
  for (int i = 0; i < 2; ++i)
  {
    aPoles.ChangeAt(0, i)   = gp_Pnt(0x1p52, 0.0, double(i));
    aPoles.ChangeAt(1, i)   = gp_Pnt(-0x1p52, 1.0, double(i));
    aWeights.ChangeAt(0, i) = 1.0;
    aWeights.ChangeAt(1, i) = 0x1.0000000000001p0;
  }
  // The unweighted midpoint is zero. The second row contributes one extra unit before averaging.
  const double anExpectedX = -1.0 / (1.0 + aWeights.At(1, 1));
  EXPECT_DOUBLE_EQ(BSplSLib::EvalAffine(0.5,
                                        0.5,
                                        aPoles,
                                        &aWeights,
                                        aKnots,
                                        aKnots,
                                        1,
                                        1,
                                        gp_Pnt(),
                                        gp_Vec(1.0, 0.0, 0.0)),
                   anExpectedX);
}

//==================================================================================================

TEST(BSplSLibTest, AffineValueLocatesSpanWithNegativeKnotBounds)
{
  const double                     aUValues[] = {0., 0., 1., 2., 2.};
  const double                     aVValues[] = {0., 0., 1., 1.};
  const NCollection_Array1<double> aUKnots(aUValues[0], -2, 2);
  const NCollection_Array1<double> aVKnots(aVValues[0], 4, 7);
  NCollection_Array2<gp_Pnt>       aPoles(2, 4, -1, 0);
  aPoles.Init(gp_Pnt(0., 0., 0.));
  aPoles(3, -1).SetX(1.);
  aPoles(3, 0).SetX(1.);
  EXPECT_DOUBLE_EQ(BSplSLib::EvalAffine(0.25,
                                        0.5,
                                        aPoles,
                                        nullptr,
                                        aUKnots,
                                        aVKnots,
                                        1,
                                        1,
                                        gp_Pnt(0., 0., 0.),
                                        gp_Vec(1., 0., 0.)),
                   0.25);
}
