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

#include <NCollection_Array1.hxx>

#include <AdvApprox_ApproxAFunction.hxx>
#include <AdvApprox_DichoCutting.hxx>
#include <AdvApprox_EvaluatorFunction.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_HArray1.hxx>
#include <NCollection_HArray2.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
// sin(20 t) as a function of one coordinate.
class SineEvaluator : public AdvApprox_EvaluatorFunction
{
public:
  void Evaluate(int*    theDimension,
                double  theStartEnd[2],
                double* theParameter,
                int*    theDerivativeRequest,
                double* theResult,
                int*    theErrorCode) override;
};

//==================================================================================================

void SineEvaluator::Evaluate(int* theDimension,
                             double*,
                             double* theParameter,
                             int*    theDerivativeRequest,
                             double* theResult,
                             int*    theErrorCode)
{
  *theErrorCode    = *theDimension == 1 ? 0 : 1;
  const int aOrder = *theDerivativeRequest;
  *theResult       = std::pow(20.0, aOrder) * std::sin(20.0 * *theParameter + aOrder * M_PI_2);
}

//==================================================================================================

AdvApprox_ApproxAFunction approximateSine(const double theTolerance, const int theMaxSegments)
{
  occ::handle<NCollection_HArray1<double>> aTolerance = new NCollection_HArray1<double>(1, 1);
  aTolerance->SetValue(1, theTolerance);
  SineEvaluator anEvaluator;
  return AdvApprox_ApproxAFunction(1,
                                   0,
                                   0,
                                   aTolerance,
                                   nullptr,
                                   nullptr,
                                   0.0,
                                   1.0,
                                   GeomAbs_C1,
                                   8,
                                   theMaxSegments,
                                   anEvaluator,
                                   AdvApprox_DichoCutting());
}
} // namespace

//==================================================================================================

TEST(AdvApprox_ApproxAFunctionTest, Perform_LimitNotReached_ResultDoesNotDependOnLimit)
{
  const AdvApprox_ApproxAFunction aSmall = approximateSine(1.0e-7, 40);
  const AdvApprox_ApproxAFunction aLarge = approximateSine(1.0e-7, 5000);
  ASSERT_TRUE(aSmall.IsDone());
  ASSERT_TRUE(aLarge.IsDone());
  ASSERT_GT(aLarge.NbKnots(), 5);
  ASSERT_EQ(aSmall.NbKnots(), aLarge.NbKnots());
  ASSERT_EQ(aSmall.NbPoles(), aLarge.NbPoles());
  EXPECT_LE(aLarge.MaxError(1, 1), 1.0e-6);
  for (int aPole = 1; aPole <= aLarge.NbPoles(); aPole++)
  {
    EXPECT_EQ(aSmall.Poles1d()->Value(aPole, 1), aLarge.Poles1d()->Value(aPole, 1));
  }
}

//==================================================================================================

TEST(AdvApprox_ApproxAFunctionTest, Perform_LimitReached_KeepsCurvesOutOfTolerance)
{
  const AdvApprox_ApproxAFunction anApprox = approximateSine(1.0e-7, 3);
  ASSERT_TRUE(anApprox.HasResult());
  EXPECT_EQ(anApprox.NbKnots(), 4);
  EXPECT_GT(anApprox.MaxError(1, 1), 1.0e-7);
}

//==================================================================================================

TEST(AdvApprox_ApproxAFunctionTest, Approximation_LongArrays_ClearsUnusedCoefficients)
{
  constexpr int              THE_MAX_SEGMENTS = 40;
  constexpr int              THE_NB_COEFFS    = 9;
  NCollection_Array1<int>    aDimensions(1, 1);
  NCollection_Array1<double> aTolerances(1, 1);
  aDimensions(1) = 1;
  aTolerances(1) = 1.0e-7;
  NCollection_Array1<int>    aNbCoeffs(1, THE_MAX_SEGMENTS);
  NCollection_Array1<double> aCoefficients(1, THE_MAX_SEGMENTS * THE_NB_COEFFS);
  NCollection_Array1<double> anIntervals(1, THE_MAX_SEGMENTS + 1);
  NCollection_Array1<double> aMaxErrors(1, THE_MAX_SEGMENTS);
  NCollection_Array1<double> anAverageErrors(1, THE_MAX_SEGMENTS);
  aCoefficients.Init(1.0);
  int           aNbCurves   = 0;
  int           anErrorCode = -1;
  SineEvaluator anEvaluator;
  AdvApprox_ApproxAFunction::Approximation(1,
                                           1,
                                           aDimensions,
                                           0.0,
                                           1.0,
                                           anEvaluator,
                                           AdvApprox_DichoCutting(),
                                           1,
                                           THE_NB_COEFFS,
                                           THE_MAX_SEGMENTS,
                                           aTolerances,
                                           1,
                                           aNbCurves,
                                           aNbCoeffs,
                                           aCoefficients,
                                           anIntervals,
                                           aMaxErrors,
                                           anAverageErrors,
                                           anErrorCode);
  ASSERT_EQ(anErrorCode, 0);
  ASSERT_GT(aNbCurves, 4);
  ASSERT_LT(aNbCurves, THE_MAX_SEGMENTS);
  EXPECT_EQ(anIntervals(1), 0.0);
  EXPECT_EQ(anIntervals(aNbCurves + 1), 1.0);
  for (int aCurve = 1; aCurve <= aNbCurves; aCurve++)
  {
    // Parameters are [-1, 1], so value in middle is first coefficient.
    const double aMiddle = 0.5 * (anIntervals(aCurve) + anIntervals(aCurve + 1));
    EXPECT_NEAR(aCoefficients((aCurve - 1) * THE_NB_COEFFS + 1), std::sin(20.0 * aMiddle), 1.0e-6);
  }
  for (int anIndex = aNbCurves * THE_NB_COEFFS + 1; anIndex <= aCoefficients.Upper(); anIndex++)
  {
    EXPECT_EQ(aCoefficients(anIndex), 0.0);
  }
}
