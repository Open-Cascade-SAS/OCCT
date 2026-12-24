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

#include <MathOpt_Lipschitz.hxx>

#include <gtest/gtest.h>

#include <Standard_ProgramError.hxx>

#include <Precision.hxx>
#include "MathTest_Functions.hxx"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>

namespace
{
constexpr double THE_POINT_TOL = 1.0e-4;

//! Returns number of solutions within theTol of a 2D point.
size_t countNear(const MathOpt::LipschitzResult& theResult,
                 double                          theX,
                 double                          theY,
                 double                          theTol = THE_POINT_TOL)
{
  size_t aCount = 0;
  for (size_t i = 0; i < theResult.NbSolutions(); ++i)
  {
    if (std::abs(theResult.Coordinate(i, 0) - theX) < theTol
        && std::abs(theResult.Coordinate(i, 1) - theY) < theTol)
    {
      ++aCount;
    }
  }
  return aCount;
}

//! Branin function with three global minima of value 0.397887357729739.
struct BraninFunc
{
  static constexpr double THE_B = 5.1 / (4.0 * M_PI * M_PI);
  static constexpr double THE_C = 5.0 / M_PI;
  static constexpr double THE_S = 10.0;
  static constexpr double THE_T = 1.0 / (8.0 * M_PI);

  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double u = theX.At(0);
    const double q = theX.At(1) - THE_B * u * u + THE_C * u - 6.0;
    theF           = q * q + THE_S * (1.0 - THE_T) * std::cos(u) + THE_S;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
  {
    const double u   = theX.At(0);
    const double q   = theX.At(1) - THE_B * u * u + THE_C * u - 6.0;
    theG.ChangeAt(0) = 2.0 * q * (THE_C - 2.0 * THE_B * u) - THE_S * (1.0 - THE_T) * std::sin(u);
    theG.ChangeAt(1) = 2.0 * q;
    return true;
  }

  bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theH)
  {
    const double u      = theX.At(0);
    const double q      = theX.At(1) - THE_B * u * u + THE_C * u - 6.0;
    const double aDq    = THE_C - 2.0 * THE_B * u;
    theH.ChangeAt(0, 0) = 2.0 * aDq * aDq - 4.0 * THE_B * q - THE_S * (1.0 - THE_T) * std::cos(u);
    theH.ChangeAt(0, 1) = 2.0 * aDq;
    theH.ChangeAt(1, 0) = 2.0 * aDq;
    theH.ChangeAt(1, 1) = 2.0;
    return true;
  }
};

//! sin(x) + 0.5 sin(3x) with two global minima on [0, 2 Pi].
struct TwoMinimaFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = std::sin(theX.At(0)) + 0.5 * std::sin(3.0 * theX.At(0));
    return true;
  }
};

//! sin(x) + sin(y) + 0.1 (x^2 + y^2) with one global minimum on [-5, 5]^2.
struct MultiModalFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double x = theX.At(0), y = theX.At(1);
    theF = std::sin(x) + std::sin(y) + 0.1 * (x * x + y * y);
    return true;
  }
};

//! Constant function: every point is a solution. Counts evaluations.
struct ConstantFunc
{
  size_t NbEvaluations = 0;

  bool Value(const MathUtils_Vector&, double& theF)
  {
    ++NbEvaluations;
    theF = 0.0;
    return true;
  }
};

//! (x - 0.25)^2 which cannot be evaluated for x > 0.5.
struct PartialFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    if (theX.At(0) > 0.5)
    {
      theF = -100.0;
      return false;
    }
    theF = (theX.At(0) - 0.25) * (theX.At(0) - 0.25);
    return true;
  }
};

//! theX which is not a number for x > 0.5.
struct NanFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = theX.At(0) > 0.5 ? std::numeric_limits<double>::quiet_NaN() : theX.At(0);
    return true;
  }
};

MathUtils_Vector vector2(double theX, double theY)
{
  MathUtils_Vector aVector(size_t{2}, 0.0);
  aVector.ChangeAt(0) = theX;
  aVector.ChangeAt(1) = theY;
  return aVector;
}

MathUtils_Vector vector1(double theX)
{
  return MathUtils_Vector(size_t{1}, theX);
}

//! Compares first solution and value with known minimum.
void expectMinimum(const MathOpt::LipschitzResult&     theResult,
                   const std::initializer_list<double> thePoint,
                   const double                        theValue)
{
  ASSERT_TRUE(theResult.IsDone());
  ASSERT_GT(theResult.NbSolutions(), 0u);
  ASSERT_TRUE(theResult.Value.has_value());
  size_t anIndex = 0;
  for (const double aCoordinate : thePoint)
  {
    EXPECT_NEAR(theResult.Coordinate(0, anIndex++), aCoordinate, 1.0e-8);
  }
  EXPECT_NEAR(*theResult.Value, theValue, 1.0e-8);
}
} // namespace

//==================================================================================================

TEST(MathOpt_LipschitzTest, Branin_FindsThreeGlobalMinima)
{
  BraninFunc               aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.LipschitzConstant = 100.0;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-5.0, 0.0), vector2(10.0, 15.0), aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 0.397887357729739, 1.0e-9);
  ASSERT_EQ(aResult.NbSolutions(), 3u);
  EXPECT_EQ(countNear(aResult, -M_PI, 12.275), 1u);
  EXPECT_EQ(countNear(aResult, M_PI, 2.275), 1u);
  EXPECT_EQ(countNear(aResult, 3.0 * M_PI, 2.475), 1u);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, ParameterAndValueTolerances_AreIndependent)
{
  for (const double aSameTolerance : {0.01, 2.0})
  {
    SCOPED_TRACE(aSameTolerance);
    ConstantFunc             aFunc;
    MathOpt::LipschitzConfig aConfig;
    aConfig.MeshTolerance  = 0.001;
    aConfig.SameTolerance  = aSameTolerance;
    aConfig.ValueTolerance = Precision::SquareConfusion();
    const MathOpt::LipschitzResult aResult =
      MathOpt::Lipschitz(aFunc, vector1(0.0), vector1(1.0), aConfig);

    ASSERT_TRUE(aResult.IsDone());
    EXPECT_EQ(aResult.Value, 0.0);
    if (aSameTolerance < 1.0)
    {
      EXPECT_GT(aResult.NbSolutions(), 1u);
    }
    else
    {
      EXPECT_EQ(aResult.NbSolutions(), 1u);
    }
  }
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, MoreThanTwoHundredEqualMinima_AreAllKept)
{
  ConstantFunc             aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.MeshTolerance = 0.001;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector1(0.0), vector1(1.0), aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GT(aResult.NbSolutions(), 200u);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, AllSolutions_TwoGlobalMinima)
{
  TwoMinimaFunc            aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.ValueTolerance = 1.0e-8;
  aConfig.SameTolerance  = 1.0e-3;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector1(0.0), vector1(2.0 * M_PI), aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, -1.0758287072798383, 1.0e-8);
  bool hasFirst = false, hasSecond = false;
  for (size_t i = 0; i < aResult.NbSolutions(); ++i)
  {
    const double aX       = aResult.Coordinate(i, 0);
    const bool   isFirst  = std::abs(aX - 3.843266777377397) < 1.0e-3;
    const bool   isSecond = std::abs(aX - 5.581511183391982) < 1.0e-3;
    EXPECT_TRUE(isFirst || isSecond) << aX;
    hasFirst  = hasFirst || isFirst;
    hasSecond = hasSecond || isSecond;
  }
  EXPECT_TRUE(hasFirst);
  EXPECT_TRUE(hasSecond);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, MultipleExtremaAccess_ReturnsPointsInsideBox)
{
  MultiModalFunc                 aFunc;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-5.0, -5.0), vector2(5.0, 5.0));

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_GT(aResult.NbSolutions(), 0u);
  EXPECT_NEAR(*aResult.Value, -1.5891646751230568, 1.0e-8);
  MathUtils_Vector aPoint(size_t{2});
  for (size_t i = 0; i < aResult.NbSolutions(); ++i)
  {
    aResult.Point(i, aPoint);
    EXPECT_NEAR(aPoint.At(0), -1.3064400083695111, THE_POINT_TOL);
    EXPECT_NEAR(aPoint.At(1), -1.3064400083695111, THE_POINT_TOL);
  }
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, BoxesAccumulateBestValueAndSolutions)
{
  BraninFunc               aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.LipschitzConstant                   = 100.0;
  const MathUtils_Vector               aLower = vector2(-5.0, 0.0), anUpper = vector2(10.0, 15.0);
  MathOpt::LipschitzSolver<BraninFunc> aSolver(aFunc, aLower, anUpper, aConfig);
  aSolver.Perform(aLower, vector2(1.0, 15.0));
  const MathOpt::LipschitzResult& aResult = aSolver.Perform(vector2(1.0, 0.0), anUpper);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(countNear(aResult, -M_PI, 12.275), 1u);
  EXPECT_EQ(countNear(aResult, M_PI, 2.275), 1u);
  EXPECT_EQ(countNear(aResult, 3.0 * M_PI, 2.475), 1u);
  EXPECT_EQ(aResult.NbSolutions(), 3u);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, Reset_ForgetsBestValueOfEarlierBoxes)
{
  TwoMinimaFunc                           aFunc;
  const MathUtils_Vector                  aLower = vector1(0.0), anUpper = vector1(2.0 * M_PI);
  MathOpt::LipschitzSolver<TwoMinimaFunc> aSolver(aFunc, aLower, anUpper);
  aSolver.Perform(aLower, anUpper);
  ASSERT_TRUE(aSolver.Result().Value.has_value());
  const double aGlobalValue = *aSolver.Result().Value;
  aSolver.Reset();
  EXPECT_FALSE(aSolver.Result().IsDone());
  const MathOpt::LipschitzResult& aResult = aSolver.Perform(aLower, vector1(1.0));
  ASSERT_TRUE(aResult.IsDone());
  // After Reset(), local searches in global box are made again and find its best value.
  EXPECT_NEAR(*aResult.Value, aGlobalValue, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, SingleSolutionWithTargetValue_ReturnsOnePoint)
{
  BraninFunc               aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.LipschitzConstant = 100.0;
  aConfig.IsSingleSolution  = true;
  aConfig.TargetValue       = 0.397887357729739;
  aConfig.ValueTolerance    = 1.0e-6;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-5.0, 0.0), vector2(10.0, 15.0), aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbSolutions(), 1u);
  EXPECT_NEAR(*aResult.Value, 0.397887357729739, 1.0e-6);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, DegenerateBox_ReturnsInvalidInputAndKeepsSolutions)
{
  TwoMinimaFunc                           aFunc;
  const MathUtils_Vector                  aLower = vector1(0.0), anUpper = vector1(2.0 * M_PI);
  MathOpt::LipschitzSolver<TwoMinimaFunc> aSolver(aFunc, aLower, anUpper);
  aSolver.Perform(aLower, anUpper);
  const size_t                    aNbSolutions = aSolver.Result().NbSolutions();
  const MathOpt::LipschitzResult& aResult      = aSolver.Perform(vector1(1.0), vector1(1.0));
  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(aResult.NbSolutions(), aNbSolutions);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, UnusableSettings_ReturnInvalidInput)
{
  ConstantFunc             aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.MeshTolerance = 0.0;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector1(0.0), vector1(1.0), aConfig);
  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(aResult.NbSolutions(), 0u);
  EXPECT_EQ(aFunc.NbEvaluations, 0u);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, FailedEvaluations_AreNotSolutions)
{
  PartialFunc                    aFunc;
  const MathOpt::LipschitzResult aResult = MathOpt::Lipschitz(aFunc, vector1(0.0), vector1(1.0));

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_GT(aResult.NbSolutions(), 0u);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-9);
  for (size_t i = 0; i < aResult.NbSolutions(); ++i)
  {
    EXPECT_NEAR(aResult.Coordinate(i, 0), 0.25, THE_POINT_TOL);
  }
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, NotANumberValues_DoNotStopTheSweep)
{
  NanFunc                        aFunc;
  const MathOpt::LipschitzResult aResult = MathOpt::Lipschitz(aFunc, vector1(0.0), vector1(1.0));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-9);
}

namespace
{
//! Two minima at -1 and 1 whose values differ by 1.0e-12.
struct NearlyEqualMinimaFunc
{
  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    const double aShift = std::abs(theX.At(0)) - 1.0;
    theValue            = 1000.0 + aShift * aShift + (theX.At(0) > 0.0 ? 1.0e-12 : 0.0);
    return true;
  }
};

//! Local search which never succeeds and counts its calls.
struct FailingSearch
{
  int* NbCalls;

  template <typename Function>
  bool operator()(Function&,
                  const MathUtils_Vector&,
                  const MathUtils_Vector&,
                  const MathUtils_Vector&,
                  int,
                  double&,
                  MathUtils_Vector&) const
  {
    ++(*NbCalls);
    return false;
  }
};
} // namespace

//==================================================================================================

TEST(MathOpt_LipschitzTest, RelativeValueTolerance_KeepsMinimaWhichDifferByRounding)
{
  NearlyEqualMinimaFunc    aFunc;
  const MathUtils_Vector   aLower(size_t{1}, -3.0), anUpper(size_t{1}, 3.0);
  MathOpt::LipschitzConfig aConfig;
  aConfig.ValueTolerance = 1.0e-20;
  aConfig.SameTolerance  = 1.0e-3;

  const MathOpt::LipschitzResult anExact   = MathOpt::Lipschitz(aFunc, aLower, anUpper, aConfig);
  aConfig.RelativeValueTolerance           = 1.0e-12;
  const MathOpt::LipschitzResult aRelative = MathOpt::Lipschitz(aFunc, aLower, anUpper, aConfig);

  ASSERT_TRUE(anExact.IsDone());
  ASSERT_TRUE(aRelative.IsDone());
  bool hasNegative = false;
  bool hasPositive = false;
  for (size_t i = 0; i < aRelative.NbSolutions(); ++i)
  {
    hasNegative = hasNegative || std::abs(aRelative.Coordinate(i, 0) + 1.0) < 1.0e-2;
    hasPositive = hasPositive || std::abs(aRelative.Coordinate(i, 0) - 1.0) < 1.0e-2;
  }
  EXPECT_TRUE(hasNegative);
  EXPECT_TRUE(hasPositive);
  for (size_t i = 0; i < anExact.NbSolutions(); ++i)
  {
    EXPECT_LT(anExact.Coordinate(i, 0), 0.0);
  }
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, BestMeshPoint_IsPolishedByOneMoreSearch)
{
  NearlyEqualMinimaFunc  aFunc;
  const MathUtils_Vector aLower(size_t{1}, -3.0), anUpper(size_t{1}, 2.5);

  int                      aNbPlain    = 0;
  int                      aNbPolished = 0;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsBestPolished = false;
  MathOpt::LipschitzSolver<NearlyEqualMinimaFunc, FailingSearch> aPlain(aFunc,
                                                                        aLower,
                                                                        anUpper,
                                                                        aConfig,
                                                                        FailingSearch{&aNbPlain});
  aPlain.Perform(aLower, anUpper);

  aConfig.IsBestPolished = true;
  MathOpt::LipschitzSolver<NearlyEqualMinimaFunc, FailingSearch>
    aPolished(aFunc, aLower, anUpper, aConfig, FailingSearch{&aNbPolished});
  aPolished.Perform(aLower, anUpper);

  EXPECT_EQ(aNbPolished, aNbPlain + 1);
  EXPECT_EQ(aPolished.Result().Value, aPlain.Result().Value);
}

namespace
{
struct Linear
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theF             = aX0 + aX1;
    return true;
  }
};
} // namespace

//==================================================================================================

TEST(MathOpt_LipschitzTest, SingleSolution_Quadratic)
{
  MathTest::Shifted2D      aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-2.0, -1.0), vector2(3.0, 4.0), aConfig);

  expectMinimum(aResult, {1.0, 2.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, AllSolutions_MultiModalMediumBox)
{
  MultiModalFunc                 aFunc;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-3.0, -3.0), vector2(3.0, 3.0));

  expectMinimum(aResult, {-1.3064400083695111, -1.3064400083695111}, -1.5891646751230568);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, AllSolutions_MultiModalSmallBox_PointsInside)
{
  MultiModalFunc                 aFunc;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-2.0, -2.0), vector2(2.0, 2.0));

  expectMinimum(aResult, {-1.3064400083695111, -1.3064400083695111}, -1.5891646751230568);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, CustomMeshAndSameTolerance)
{
  MathTest::Shifted2D      aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;
  aConfig.MeshTolerance    = 1.0e-2;
  aConfig.SameTolerance    = 1.0e-6;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-2.0, -1.0), vector2(3.0, 4.0), aConfig);

  expectMinimum(aResult, {1.0, 2.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, SubBox_SolutionInside)
{
  MathTest::Shifted2D      aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(0.0, 1.0), vector2(2.0, 3.0), aConfig);

  expectMinimum(aResult, {1.0, 2.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, SecondDerivativeOrder)
{
  MathTest::Shifted2D      aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution   = true;
  aConfig.MaxDerivativeOrder = 2;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-2.0, -1.0), vector2(3.0, 4.0), aConfig);

  expectMinimum(aResult, {1.0, 2.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, TargetValueBelowMinimum)
{
  MathTest::Shifted2D aFunc;
  EXPECT_FALSE(MathOpt::LipschitzConfig().TargetValue.has_value());
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;
  aConfig.TargetValue      = -1.0;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-2.0, -1.0), vector2(3.0, 4.0), aConfig);

  expectMinimum(aResult, {1.0, 2.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, TargetValueAboveMinimum_IsReached)
{
  MathTest::Shifted2D      aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;
  aConfig.TargetValue      = 1000.0;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-2.0, -1.0), vector2(3.0, 4.0), aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_LT(*aResult.Value, 1000.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, BoxBelowPConfusion_IsSearched)
{
  MathTest::Shifted2D            aFunc;
  const double                   aSide = 0.1 * Precision::PConfusion();
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(0.0, 0.0), vector2(aSide, aSide));

  EXPECT_TRUE(aResult.IsDone());
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, DifferenceFunction_NarrowBox_GradientAtThePoint)
{
  // f = (x / s)^3 on [0, s]: slope at s / 2 is 0.75 / s, secant of box 1 / s.
  struct Cubic
  {
    bool Value(const MathUtils_Vector& theX, double& theValue) const
    {
      const double aT = theX.At(0) / 1.0e-6;
      theValue        = aT * aT * aT;
      return true;
    }
  } aFunc;

  const MathUtils_Vector                    aLower = vector1(0.0), anUpper = vector1(1.0e-6);
  MathOpt::Utils::DifferenceFunction<Cubic> aDifference(aFunc, aLower, anUpper);
  MathUtils_Vector                          aGradient = vector1(0.0);
  ASSERT_TRUE(aDifference.Gradient(vector1(0.5e-6), aGradient));

  EXPECT_NEAR(aGradient.At(0), 0.75e+6, 1.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, UnlockedConstantByDefault)
{
  MathTest::Shifted2D aFunc;
  EXPECT_FALSE(MathOpt::LipschitzConfig().IsLipschitzLocked);
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-2.0, -1.0), vector2(3.0, 4.0), aConfig);

  expectMinimum(aResult, {1.0, 2.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, SingleSolution_Rosenbrock)
{
  MathTest::Rosenbrock     aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution  = true;
  aConfig.LipschitzConstant = 50.0;
  aConfig.SameTolerance     = 1.0e-6;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(-2.0, -1.0), vector2(2.0, 3.0), aConfig);

  expectMinimum(aResult, {1.0, 1.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, SingleSolution_LinearAtCorner)
{
  Linear                   aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(0.0, 0.0), vector2(2.0, 2.0), aConfig);

  expectMinimum(aResult, {0.0, 0.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, SameSettings_OtherFunctionAndBox)
{
  MathTest::Shifted2D      aFunc1;
  Linear                   aFunc2;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;

  expectMinimum(MathOpt::Lipschitz(aFunc1, vector2(-2.0, -1.0), vector2(3.0, 4.0), aConfig),
                {1.0, 2.0},
                0.0);
  expectMinimum(MathOpt::Lipschitz(aFunc2, vector2(0.0, 0.0), vector2(1.0, 1.0), aConfig),
                {0.0, 0.0},
                0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, SmallSearchBox)
{
  MathTest::Shifted2D      aFunc;
  MathOpt::LipschitzConfig aConfig;
  aConfig.IsSingleSolution = true;
  aConfig.MeshTolerance    = 1.0e-3;
  aConfig.SameTolerance    = 1.0e-8;
  const MathOpt::LipschitzResult aResult =
    MathOpt::Lipschitz(aFunc, vector2(0.99, 1.99), vector2(1.01, 2.01), aConfig);

  expectMinimum(aResult, {1.0, 2.0}, 0.0);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, StepBelowNumberSpacing_IsInvalidInput)
{
  // Throws after 10000 calls, so an endless sweep fails test.
  struct LimitedFunc
  {
    int NbCalls = 0;

    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      if (++NbCalls > 10000)
      {
        throw Standard_ProgramError("too many evaluations");
      }
      theF = std::cos(0.1 * (theX.At(0) - 1.0e17 - 30.0));
      return true;
    }
  } aFunc;

  const MathUtils_Vector aLower(size_t{1}, 1.0e17);
  const MathUtils_Vector anUpper(size_t{1}, 1.0e17 + 100.0);

  MathOpt::LipschitzConfig aConfig;
  aConfig.MeshTolerance = 1.0e-3;

  MathOpt::LipschitzSolver aSolver(aFunc, aLower, anUpper, aConfig);
  EXPECT_EQ(aSolver.Perform(aLower, anUpper).Status, MathUtils::Status::InvalidInput);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, FailureAtTheCornerDoesNotRaiseTheConstant)
{
  struct SquareFunc
  {
    double Limit   = -2.0;
    int    NbCalls = 0;

    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      ++NbCalls;
      if (theX.At(0) <= Limit)
      {
        return false;
      }
      theF = theX.At(0) * theX.At(0);
      return true;
    }
  };

  const MathUtils_Vector aLower(size_t{1}, -1.0);
  const MathUtils_Vector anUpper(size_t{1}, 1.0);

  // Smallest mesh step is so small that Lipschitz constant determines steps.
  MathOpt::LipschitzConfig aConfig;
  aConfig.MeshTolerance = 1.0e-4;

  SquareFunc               anEverywhere;
  MathOpt::LipschitzSolver aFirst(anEverywhere, aLower, anUpper, aConfig);
  ASSERT_TRUE(aFirst.Perform(aLower, anUpper).IsDone());

  SquareFunc aNotAtCorner;
  aNotAtCorner.Limit = -1.0;
  MathOpt::LipschitzSolver aSecond(aNotAtCorner, aLower, anUpper, aConfig);
  ASSERT_TRUE(aSecond.Perform(aLower, anUpper).IsDone());

  EXPECT_LE(aNotAtCorner.NbCalls, anEverywhere.NbCalls * 3 / 2);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, ZeroConstant_IsInvalidInput)
{
  struct SquareFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      theF = theX.At(0) * theX.At(0);
      return true;
    }
  } aFunc;

  const MathUtils_Vector aLower(size_t{1}, -1.0);
  const MathUtils_Vector anUpper(size_t{1}, 1.0);

  MathOpt::LipschitzConfig aConfig;
  aConfig.LipschitzConstant = 0.0;

  MathOpt::LipschitzSolver aSolver(aFunc, aLower, anUpper, aConfig);
  EXPECT_EQ(aSolver.Perform(aLower, anUpper).Status, MathUtils::Status::InvalidInput);
}

//==================================================================================================

TEST(MathOpt_LipschitzTest, TooSmallConstant_EvaluationsStayInTheBox)
{
  // A narrow hole of depth 1000 around 0.9, much steeper than given constant.
  struct NarrowHoleFunc
  {
    double Smallest = 0.0;
    double Largest  = 0.0;

    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      Smallest = std::min(Smallest, theX.At(0));
      Largest  = std::max(Largest, theX.At(0));
      theF     = -1000.0 * std::max(0.0, 1.0 - std::abs(theX.At(0) - 0.9) / 0.05);
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
    {
      const double aShift = theX.At(0) - 0.9;
      theG.ChangeAt(0)    = std::abs(aShift) < 0.05 ? (aShift > 0.0 ? 2.0e4 : -2.0e4) : 0.0;
      return true;
    }
  } aFunc;

  MathOpt::LipschitzConfig aConfig;
  aConfig.LipschitzConstant = 9.0;
  aConfig.IsLipschitzLocked = true;
  const MathUtils_Vector                   aLower(size_t{1}, 0.0), anUpper(size_t{1}, 1.0);
  MathOpt::LipschitzSolver<NarrowHoleFunc> aSolver(aFunc, aLower, anUpper, aConfig);

  const MathOpt::LipschitzResult& aResult = aSolver.Perform(aLower, anUpper);

  EXPECT_EQ(aResult.Status, MathUtils::Status::OK);
  EXPECT_GE(aFunc.Smallest, 0.0);
  EXPECT_LE(aFunc.Largest, 1.0);
}

TEST(MathOpt_LipschitzTest, MinusInfinity_IsNoMinimum)
{
  struct Function
  {
    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      theValue = theX.At(0) > 0.9 ? -std::numeric_limits<double>::infinity()
                                  : 50.0 * std::abs(theX.At(0) - 0.37);
      return true;
    }
  } aFunction;

  const MathUtils_Vector         aLower(size_t{1}, 0.0), anUpper(size_t{1}, 1.0);
  const MathOpt::LipschitzResult aResult = MathOpt::Lipschitz(aFunction, aLower, anUpper);
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0);
}
