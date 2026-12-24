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

#include <MathOpt_SampledBrent.hxx>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace
{
// Calls a lambda which computes value, and counts calls.
template <typename TheLambda>
struct CountedFunction
{
  TheLambda Lambda;      //!< computes value, returns false where it is undefined
  int       NbCalls = 0; //!< number of Value() calls

  bool Value(const double theX, double& theValue)
  {
    ++NbCalls;
    return Lambda(theX, theValue);
  }
};

template <typename TheLambda>
CountedFunction<TheLambda> counted(TheLambda theLambda)
{
  return CountedFunction<TheLambda>{theLambda};
}
} // namespace

//==================================================================================================

TEST(MathOpt_SampledBrentTest, SampledBrent_TwoMinima_ReturnsTheLowerOne)
{
  // Local minima near x = -1 and x = 1, second one is lower.
  auto                          aFunc   = counted([](const double theX, double& theValue) {
    theValue = (theX * theX - 1.0) * (theX * theX - 1.0) - 0.1 * theX;
    return true;
  });
  const MathUtils::ScalarResult aResult = MathOpt::SampledBrent(aFunc, -2.0, 2.0, 16);
  ASSERT_TRUE(aResult.IsDone());
  // Root of derivative 4x^3 - 4x - 0.1 near 1.
  EXPECT_NEAR(*aResult.Root, 1.0122729, 1.e-6);
  EXPECT_LT(*aResult.Value, -0.1);
}

//==================================================================================================

TEST(MathOpt_SampledBrentTest, SampledBrent_MinimumAtTheEnd_ReturnsTheEnd)
{
  auto                          aFunc   = counted([](const double theX, double& theValue) {
    theValue = -theX;
    return true;
  });
  const MathUtils::ScalarResult aResult = MathOpt::SampledBrent(aFunc, 1.0, 3.0, 8);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(*aResult.Root, 3.0);
  EXPECT_EQ(*aResult.Value, -3.0);
}

//==================================================================================================

TEST(MathOpt_SampledBrentTest, SampledBrent_ConstantFunction_RefinesOnce)
{
  auto                          aFunc   = counted([](const double, double& theValue) {
    theValue = 2.0;
    return true;
  });
  const MathUtils::ScalarResult aResult = MathOpt::SampledBrent(aFunc, 0.0, 1.0, 32);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbIterations, 1u);
  EXPECT_EQ(*aResult.Value, 2.0);
}

//==================================================================================================

TEST(MathOpt_SampledBrentTest, SampledBrent_UndefinedPart_IsSkipped)
{
  auto                          aFunc   = counted([](const double theX, double& theValue) {
    theValue = (theX - 0.75) * (theX - 0.75);
    return theX > 0.5;
  });
  const MathUtils::ScalarResult aResult = MathOpt::SampledBrent(aFunc, 0.0, 1.0, 10);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.75, 1.e-6);
}

//==================================================================================================

TEST(MathOpt_SampledBrentTest, SampledBrent_BadInput_ReportsStatus)
{
  auto aFunc = counted([](const double, double&) { return false; });
  EXPECT_EQ(MathOpt::SampledBrent(aFunc, 1.0, 1.0, 8).Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(aFunc.NbCalls, 0);
  EXPECT_EQ(MathOpt::SampledBrent(aFunc, 0.0, 1.0, 8).Status, MathUtils::Status::NumericalError);
  EXPECT_EQ(aFunc.NbCalls, 9);
}

TEST(MathOpt_SampledBrentTest, SampledBrent_BadConfiguration_ReportsStatus)
{
  // Function is valid, so only configuration can cause an error.
  auto aFunc = counted([](const double theX, double& theValue) {
    theValue = (theX - 0.3) * (theX - 0.3);
    return true;
  });

  MathUtils::Config aNegativeTolerance;
  aNegativeTolerance.XTolerance = -1.0;
  MathUtils::Config aNoIterations;
  aNoIterations.MaxIterations = 0;
  MathUtils::Config anUndefined;
  anUndefined.XTolerance = std::numeric_limits<double>::quiet_NaN();

  for (const MathUtils::Config& aConfig : {aNegativeTolerance, aNoIterations, anUndefined})
  {
    const MathUtils::ScalarResult aResult = MathOpt::SampledBrent(aFunc, 0.0, 1.0, 4, aConfig);
    EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
    EXPECT_FALSE(aResult.Root.has_value());
  }
}
