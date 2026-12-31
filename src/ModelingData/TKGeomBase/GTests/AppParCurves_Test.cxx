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

#include <AppParCurves.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>

#include <gtest/gtest.h>

TEST(AppParCurvesTest, Bernstein_ParametersFromNegativeIndex_MatchesClosedForm)
{
  constexpr int              aNbPoles = 4;
  NCollection_Array1<double> aParameters(-2, 2);
  for (int anIndex = -2; anIndex <= 2; ++anIndex)
  {
    aParameters(anIndex) = 0.25 * (anIndex + 2);
  }
  NCollection_Array2<double> aValues(-2, 2, 1, aNbPoles), aDerivatives(-2, 2, 1, aNbPoles);
  NCollection_Array2<double> aMatrix(-2, 2, 1, aNbPoles);
  AppParCurves::Bernstein(aNbPoles, aParameters, aValues, aDerivatives);
  AppParCurves::BernsteinMatrix(aNbPoles, aParameters, aMatrix);

  for (int anIndex = -2; anIndex <= 2; ++anIndex)
  {
    const double aU = aParameters(anIndex), aV = 1.0 - aU;
    EXPECT_NEAR(aValues(anIndex, 1), aV * aV * aV, 1.0e-15);
    EXPECT_NEAR(aValues(anIndex, 2), 3.0 * aU * aV * aV, 1.0e-15);
    EXPECT_NEAR(aValues(anIndex, 3), 3.0 * aU * aU * aV, 1.0e-15);
    EXPECT_NEAR(aValues(anIndex, 4), aU * aU * aU, 1.0e-15);
    EXPECT_NEAR(aDerivatives(anIndex, 1), -3.0 * aV * aV, 1.0e-14);
    EXPECT_NEAR(aDerivatives(anIndex, 2), 3.0 * aV * aV - 6.0 * aU * aV, 1.0e-14);
    EXPECT_NEAR(aDerivatives(anIndex, 3), 6.0 * aU * aV - 3.0 * aU * aU, 1.0e-14);
    EXPECT_NEAR(aDerivatives(anIndex, 4), 3.0 * aU * aU, 1.0e-14);
    for (int aPole = 1; aPole <= aNbPoles; ++aPole)
    {
      EXPECT_EQ(aMatrix(anIndex, aPole), aValues(anIndex, aPole));
    }
  }
}

//=================================================================================================

TEST(AppParCurvesTest, SecondDerivativeBernstein_Cubic_MatchesClosedForm)
{
  constexpr double           aU = 0.3;
  NCollection_Array1<double> aSecond(1, 4);
  AppParCurves::SecondDerivativeBernstein(aU, aSecond);
  EXPECT_NEAR(aSecond(1), 6.0 * (1.0 - aU), 1.0e-14);
  EXPECT_NEAR(aSecond(2), 18.0 * aU - 12.0, 1.0e-14);
  EXPECT_NEAR(aSecond(3), 6.0 - 18.0 * aU, 1.0e-14);
  EXPECT_NEAR(aSecond(4), 6.0 * aU, 1.0e-14);
}

//=================================================================================================

TEST(AppParCurvesTest, SplineFunction_ParametersFromAnyIndex_MatchesBernsteinOnOneSpan)
{
  // Degree is 2 and knots are 0, 0.5 and 1.
  constexpr int              aNbPoles = 4, aDegree = 2, aFirst = 5, aLast = 9;
  NCollection_Array1<double> aFlatKnots(1, aNbPoles + aDegree + 1);
  aFlatKnots.Init(0.0);
  aFlatKnots(4) = 0.5;
  aFlatKnots(5) = aFlatKnots(6) = aFlatKnots(7) = 1.0;
  NCollection_Array1<double> aParameters(aFirst, aLast);
  for (int anIndex = aFirst; anIndex <= aLast; ++anIndex)
  {
    aParameters(anIndex) = 0.25 * (anIndex - aFirst);
  }
  NCollection_Array2<double> aValues(aFirst, aLast, 1, aNbPoles);
  NCollection_Array2<double> aDerivatives(aFirst, aLast, 1, aNbPoles);
  NCollection_Array1<int>    aNbZeros(aFirst, aLast);
  AppParCurves::SplineFunction(aNbPoles,
                               aDegree,
                               aParameters,
                               aFlatKnots,
                               aValues,
                               aDerivatives,
                               aNbZeros);

  for (int anIndex = aFirst; anIndex <= aLast; ++anIndex)
  {
    double aSum = 0.0, aDerivativeSum = 0.0;
    for (int aPole = 1; aPole <= aNbPoles; ++aPole)
    {
      aSum += aValues(anIndex, aPole);
      aDerivativeSum += aDerivatives(anIndex, aPole);
    }
    EXPECT_NEAR(aSum, 1.0, 1.0e-15);
    EXPECT_NEAR(aDerivativeSum, 0.0, 1.0e-14);
    EXPECT_EQ(aNbZeros(anIndex), aParameters(anIndex) < 0.5 ? 0 : 1);
  }
  // B2 on first span is (1 - 2u)2u + 2u(1 - u), so 0.625 at 0.25.
  EXPECT_NEAR(aValues(aFirst + 1, 1), 0.25, 1.0e-15);
  EXPECT_NEAR(aValues(aFirst + 1, 2), 0.625, 1.0e-15);
  EXPECT_NEAR(aValues(aFirst + 1, 3), 0.125, 1.0e-15);
}
