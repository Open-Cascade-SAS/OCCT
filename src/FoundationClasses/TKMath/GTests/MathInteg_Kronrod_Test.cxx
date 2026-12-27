// Copyright (c) 2026 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
// Distributed under the OCCT LGPL exception; see LICENSE_LGPL_21.txt.

#include <gtest/gtest.h>
#include <MathInteg_Kronrod.hxx>
#include <MathUtils_Types.hxx>
#include <cmath>
#include <limits>

namespace
{
struct CancelledIntegral
{
  bool Value(const double theParameter, double& theValue) const
  {
    theValue = std::sin(theParameter) + 1e-14;
    return true;
  }
};
} // namespace

//==================================================================================================

TEST(MathIntegKronrodTest, MixedAccuracy_CancelledIntegralKeepsAbsoluteError)
{
  CancelledIntegral        aFunction;
  MathInteg::KronrodConfig aConfig;
  aConfig.AbsoluteTolerance = 1e-12;
  for (const bool aReverse : {false, true})
  {
    const double aFirst      = aReverse ? 2 * M_PI : 0;
    const double aLast       = aReverse ? 0 : 2 * M_PI;
    const double anExpected  = (aLast - aFirst) * 1e-14;
    const auto   anAdaptive  = MathInteg::Kronrod(aFunction, aFirst, aLast, aConfig);
    const auto   anAutomatic = MathInteg::KronrodAuto(aFunction,
                                                    aFirst,
                                                    aLast,
                                                    aConfig.Tolerance,
                                                    MathInteg::THE_KRONROD_MAX_GAUSS_ORDER,
                                                    MathInteg::THE_KRONROD_AUTO_MAX_ITERATIONS,
                                                    aConfig.AbsoluteTolerance);
    for (const auto& aResult : {anAdaptive, anAutomatic})
    {
      ASSERT_TRUE(aResult.IsDone());
      ASSERT_TRUE(aResult.Value.has_value());
      ASSERT_TRUE(aResult.AbsoluteError.has_value());
      EXPECT_LE(*aResult.AbsoluteError, aConfig.AbsoluteTolerance);
      EXPECT_NEAR(*aResult.Value, anExpected, aConfig.AbsoluteTolerance);
    }
  }
}

//==================================================================================================

TEST(MathIntegKronrodTest, MixedAccuracy_TinyIntegralUsesAbsoluteUnits)
{
  struct TinyOscillation
  {
    bool Value(const double theParameter, double& theValue) const
    {
      theValue = 1e-20 * std::sin(40 * theParameter);
      return true;
    }
  };

  TinyOscillation          aFunction;
  MathInteg::KronrodConfig aConfig;
  aConfig.AbsoluteTolerance = 1e-27;
  const double anExpected   = 1e-20 * (1 - std::cos(40.0)) / 40;
  const auto   anAdaptive   = MathInteg::Kronrod(aFunction, 0, 1, aConfig);
  const auto   anAutomatic  = MathInteg::KronrodAuto(aFunction,
                                                  0,
                                                  1,
                                                  aConfig.Tolerance,
                                                  MathInteg::THE_KRONROD_MAX_GAUSS_ORDER,
                                                  MathInteg::THE_KRONROD_AUTO_MAX_ITERATIONS,
                                                  aConfig.AbsoluteTolerance);
  for (const auto& aResult : {anAdaptive, anAutomatic})
  {
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_TRUE(aResult.Value.has_value());
    ASSERT_TRUE(aResult.AbsoluteError.has_value());
    EXPECT_LE(*aResult.AbsoluteError, aConfig.AbsoluteTolerance);
    EXPECT_NEAR(*aResult.Value, anExpected, aConfig.AbsoluteTolerance);
  }
}
