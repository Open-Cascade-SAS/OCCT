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

#include <MathOpt_BFGS.hxx>
#include <MathOpt_FRPR.hxx>
#include <MathOpt_Newton.hxx>
#include <MathOpt_Powell.hxx>
#include <MathUtils_FunctorVector.hxx>
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{

//! (x - 3)^2 + 10 (y + 1)^2, defined for x < XLimit, counting every kind of evaluation.
struct LimitedQuadratic
{
  double XLimit     = 1.0e10;
  int    NbValue    = 0;
  int    NbGradient = 0;
  int    NbValues   = 0;
  double LastX      = 0.0;
  double LastY      = 0.0;

  bool evaluate(const MathUtils_Vector& theX, double& theValue)
  {
    LastX = theX.At(0);
    LastY = theX.At(1);
    if (LastX >= XLimit)
    {
      return false;
    }
    theValue = (LastX - 3.0) * (LastX - 3.0) + 10.0 * (LastY + 1.0) * (LastY + 1.0);
    return true;
  }

  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    ++NbValue;
    return evaluate(theX, theValue);
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    ++NbGradient;
    theGradient.ChangeAt(0) = 2.0 * (theX.At(0) - 3.0);
    theGradient.ChangeAt(1) = 20.0 * (theX.At(1) + 1.0);
    return true;
  }
};

//! Same function with a combined evaluation of value and gradient.
struct CombinedQuadratic : public LimitedQuadratic
{
  bool Values(const MathUtils_Vector& theX, double& theValue, MathUtils_Vector& theGradient)
  {
    ++NbValues;
    const bool isDone       = evaluate(theX, theValue);
    theGradient.ChangeAt(0) = 2.0 * (theX.At(0) - 3.0);
    theGradient.ChangeAt(1) = 20.0 * (theX.At(1) + 1.0);
    return isDone;
  }
};

//! Function with a combined evaluation of value, gradient and Hessian: x^4 / 4 - x^2 / 2 + y^2.
struct DoubleWell
{
  int NbCombined = 0;
  int NbSeparate = 0;

  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    const double x = theX.At(0), y = theX.At(1);
    theValue = 0.25 * x * x * x * x - 0.5 * x * x + y * y;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    ++NbSeparate;
    const double x          = theX.At(0);
    theGradient.ChangeAt(0) = x * x * x - x;
    theGradient.ChangeAt(1) = 2.0 * theX.At(1);
    return true;
  }

  bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHessian)
  {
    ++NbSeparate;
    theHessian.ChangeAt(0, 0) = 3.0 * theX.At(0) * theX.At(0) - 1.0;
    theHessian.ChangeAt(0, 1) = 0.0;
    theHessian.ChangeAt(1, 0) = 0.0;
    theHessian.ChangeAt(1, 1) = 2.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX,
              double&                 theValue,
              MathUtils_Vector&       theGradient,
              MathUtils_Matrix&       theHessian)
  {
    ++NbCombined;
    const int aNbSeparate = NbSeparate;
    Value(theX, theValue);
    Gradient(theX, theGradient);
    Hessian(theX, theHessian);
    NbSeparate = aNbSeparate;
    return true;
  }
};

MathUtils_Vector makePoint(const double theX, const double theY)
{
  MathUtils_Vector aPoint(2);
  aPoint.ChangeAt(0) = theX;
  aPoint.ChangeAt(1) = theY;
  return aPoint;
}

// Separable quadratic with very different scales: f = (100 (x - 1))^2 + (0.01 (y - 2))^2.
struct ScaledQuadratic
{
  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    const double aX = 100.0 * (theX.At(0) - 1.0);
    const double aY = 0.01 * (theX.At(1) - 2.0);
    theValue        = aX * aX + aY * aY;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = 2.0e4 * (theX.At(0) - 1.0);
    theGradient.ChangeAt(1) = 2.0e-4 * (theX.At(1) - 2.0);
    return true;
  }

  bool InitialInverseHessian(const MathUtils_Vector&, MathUtils_Vector& theDiagonal)
  {
    theDiagonal.ChangeAt(0) = 0.5e-4;
    theDiagonal.ChangeAt(1) = 0.5e4;
    return true;
  }
};

//! f = -x with a constant slope, so curvature condition is never met.
struct DecreasingLine
{
  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    theValue = -theX.At(0);
    return true;
  }

  bool Gradient(const MathUtils_Vector&, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = -1.0;
    return true;
  }
};

//! Function whose value cannot be computed anywhere.
struct FailingFunction
{
  bool Value(const MathUtils_Vector&, double&) { return false; }

  bool Gradient(const MathUtils_Vector&, MathUtils_Vector&) { return true; }
};

//! Strong Wolfe search of f along +1 from origin, where f = theValue and f' = -1.
template <typename Function>
MathUtils::Status searchFromOrigin(Function&                   theFunction,
                                   MathOpt::Utils::LineSearch& theSearch,
                                   const double                theValue,
                                   const uint32_t              theMaxTrials)
{
  MathOpt::Utils::Objective<Function> anObjective(theFunction, 1);
  MathOpt::Utils::LineSearchOptions   anOptions;
  anOptions.Curvature = 0.9;
  anOptions.IsStrong  = true;
  anOptions.MaxTrials = theMaxTrials;
  const MathUtils_Vector aPoint(size_t{1}, 0.0), aDirection(size_t{1}, 1.0);
  return theSearch.Perform(anObjective,
                           aPoint,
                           aDirection,
                           theValue,
                           -1.0,
                           1.0,
                           std::numeric_limits<double>::max(),
                           anOptions);
}
} // namespace

//==================================================================================================

TEST(MathOpt_DescentTest, LineSearch_UnreachableCurvature_AcceptsDecreaseAndReportsIt)
{
  DecreasingLine             aFunction;
  MathOpt::Utils::LineSearch aSearch(1);

  EXPECT_EQ(searchFromOrigin(aFunction, aSearch, 0.0, 2), MathUtils::Status::OK);
  EXPECT_FALSE(aSearch.IsCurvatureMet());
  EXPECT_EQ(aSearch.Value(), -aSearch.Step());
}

//==================================================================================================

TEST(MathOpt_DescentTest, LineSearch_Parabola_ReportsCurvatureCondition)
{
  // f = (x - 1)^2 / 2: f(0) = 0.5 and f'(0) = -1; first step 1 is minimum.
  auto aFunction = MathUtils::MakeVectorWithGradient(
    [](const MathUtils_Vector& theX, double& theValue) {
      theValue = 0.5 * (theX.At(0) - 1.0) * (theX.At(0) - 1.0);
      return true;
    },
    [](const MathUtils_Vector& theX, MathUtils_Vector& theGradient) {
      theGradient.ChangeAt(0) = theX.At(0) - 1.0;
      return true;
    });
  MathOpt::Utils::LineSearch aSearch(1);

  EXPECT_EQ(searchFromOrigin(aFunction, aSearch, 0.5, 50), MathUtils::Status::OK);
  EXPECT_TRUE(aSearch.IsCurvatureMet());
  EXPECT_EQ(aSearch.Step(), 1.0);
}

//==================================================================================================

TEST(MathOpt_DescentTest, LineSearch_FailingFunction_ReportsCallbackError)
{
  FailingFunction            aFunction;
  MathOpt::Utils::LineSearch aSearch(1);

  EXPECT_EQ(searchFromOrigin(aFunction, aSearch, 0.0, 50), MathUtils::Status::CallbackError);
  EXPECT_FALSE(aSearch.IsCurvatureMet());
}

//==================================================================================================

TEST(MathOpt_DescentTest, StopHook_EndsEverySolverWithBestPoint)
{
  int        aNbCalls = 0;
  const auto aStop    = [&](const MathOpt::IterationState& theState) {
    ++aNbCalls;
    EXPECT_EQ(theState.Iteration, 1u);
    EXPECT_LT(theState.Value, theState.PreviousValue);
    EXPECT_GT(theState.StepNorm, 0.0);
    return true;
  };

  CombinedQuadratic             aFunction;
  const MathUtils_Vector        aStart  = makePoint(0.0, 0.0);
  const MathUtils::VectorResult aBFGS   = MathOpt::BFGS(aFunction, aStart, {}, aStop);
  const MathUtils::VectorResult aFRPR   = MathOpt::FRPR(aFunction, aStart, {}, aStop);
  const MathUtils::VectorResult aPowell = MathOpt::Powell(aFunction, aStart, {}, aStop);

  EXPECT_EQ(aNbCalls, 3);
  for (const MathUtils::VectorResult* aResult : {&aBFGS, &aFRPR, &aPowell})
  {
    EXPECT_EQ(aResult->Status, MathUtils::Status::OK);
    EXPECT_EQ(aResult->NbIterations, 1u);
    ASSERT_TRUE(aResult->Value.has_value());
    EXPECT_LT(*aResult->Value, 19.0);
  }
}

//==================================================================================================

TEST(MathOpt_DescentTest, BFGS_ValueTolerance_StopsOnSmallValueChange)
{
  LimitedQuadratic    aFunction;
  MathOpt::BFGSConfig aConfig;
  aConfig.ValueTolerance = 1.0;

  const MathUtils::VectorResult aResult = MathOpt::BFGS(aFunction, makePoint(0.0, 0.0), aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::OK);
  EXPECT_EQ(aResult.NbIterations, 1u);
}

//==================================================================================================

TEST(MathOpt_DescentTest, BFGS_Values_ReplacesSeparateEvaluations)
{
  CombinedQuadratic aFunction;

  const MathUtils::VectorResult aResult = MathOpt::BFGS(aFunction, makePoint(0.0, 0.0));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GT(aFunction.NbValues, 0);
  EXPECT_EQ(aFunction.NbGradient, 0);
}

//==================================================================================================

TEST(MathOpt_DescentTest, DomainLimit_ShortensStepAndReachesMinimum)
{
  // Minimum (3, -1) lies close to domain limit, so long trial steps leave domain.
  const MathUtils_Vector aStart = makePoint(-20.0, 5.0);

  CombinedQuadratic aFunction;
  aFunction.XLimit = 3.001;

  const MathUtils::VectorResult aBFGS   = MathOpt::BFGS(aFunction, aStart);
  const MathUtils::VectorResult aFRPR   = MathOpt::FRPR(aFunction, aStart);
  const MathUtils::VectorResult aPowell = MathOpt::Powell(aFunction, aStart);
  for (const MathUtils::VectorResult* aResult : {&aBFGS, &aFRPR, &aPowell})
  {
    ASSERT_TRUE(aResult->IsDone());
    EXPECT_NEAR(aResult->Solution->At(0), 3.0, 1.0e-5);
    EXPECT_NEAR(aResult->Solution->At(1), -1.0, 1.0e-5);
  }
}

//==================================================================================================

TEST(MathOpt_DescentTest, StopHook_LastEvaluationIsAtAcceptedPoint)
{
  const auto aCheck = [](auto theFunction, auto theSolver) {
    uint32_t   aNbCalls = 0;
    const auto aHook    = [&](const MathOpt::IterationState& theState) {
      ++aNbCalls;
      EXPECT_EQ(theFunction.LastX, theState.X.At(0));
      EXPECT_EQ(theFunction.LastY, theState.X.At(1));
      return false;
    };
    EXPECT_TRUE(theSolver(theFunction, makePoint(0.0, 0.0), aHook).IsDone());
    EXPECT_GT(aNbCalls, 0u);
  };
  const auto aBFGS = [](auto& theFunction, const MathUtils_Vector& theStart, const auto& theHook) {
    return MathOpt::BFGS(theFunction, theStart, {}, theHook);
  };
  const auto aFRPR = [](auto& theFunction, const MathUtils_Vector& theStart, const auto& theHook) {
    return MathOpt::FRPR(theFunction, theStart, {}, theHook);
  };
  const auto aPowell =
    [](auto& theFunction, const MathUtils_Vector& theStart, const auto& theHook) {
      return MathOpt::Powell(theFunction, theStart, {}, theHook);
    };

  aCheck(LimitedQuadratic(), aBFGS);
  aCheck(LimitedQuadratic(), aFRPR);
  aCheck(LimitedQuadratic(), aPowell);
  aCheck(CombinedQuadratic(), aBFGS);
  aCheck(CombinedQuadratic(), aFRPR);
}

//==================================================================================================

TEST(MathOpt_DescentTest, NewtonNumerical_HessianStepFollowsTheCoordinate)
{
  // A step of 1.e-4 is lost in rounding of a coordinate of 1.e13.
  constexpr double THE_CENTER = 1.0e13;

  struct FarQuadratic
  {
    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      const double aDX = theX.At(0) - THE_CENTER;
      const double aDY = theX.At(1) - THE_CENTER;
      theValue         = aDX * aDX + 1.0e4 * aDY * aDY;
      return true;
    }
  } aFunction;

  const MathUtils::VectorResult aResult =
    MathOpt::NewtonNumerical(aFunction, makePoint(THE_CENTER + 1.0e8, THE_CENTER - 1.0e8));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), THE_CENTER, 1.0e3);
  EXPECT_NEAR(aResult.Solution->At(1), THE_CENTER, 1.0e3);
  // One Newton step solves a quadratic if Hessian is right.
  EXPECT_EQ(aResult.NbIterations, 1u);
}

//==================================================================================================

TEST(MathOpt_DescentTest, Newton_Values_NotUsedAtAPointWithKnownValue)
{
  DoubleWell aFunction;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunction, makePoint(2.0, 1.0));

  ASSERT_TRUE(aResult.IsDone());
  // Combined evaluation is used at start and at most once more at final step.
  EXPECT_GE(aFunction.NbCombined, 1);
  EXPECT_LE(aFunction.NbCombined, 2);
  EXPECT_GT(aFunction.NbSeparate, 0);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_DescentTest, Newton_NonConvexStart_ReportsAndReachesMinimum)
{
  DoubleWell aFunction;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunction, makePoint(0.1, 1.0));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_FALSE(aResult.IsConvex);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_DescentTest, Newton_StationarySaddleStart_ReachesMinimum)
{
  DoubleWell aFunction;

  // (0, 0) is a saddle point: gradient is zero and curvature along x is negative.
  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunction, makePoint(0.0, 0.0));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_FALSE(aResult.IsConvex);
  EXPECT_NEAR(std::abs(aResult.Solution->At(0)), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-8);

  MathOpt::NewtonConfig aConfig;
  aConfig.LeaveSaddlePoints = false;
  const MathOpt::NewtonResult aStationary =
    MathOpt::Newton(aFunction, makePoint(0.0, 0.0), aConfig);
  ASSERT_TRUE(aStationary.IsDone());
  EXPECT_EQ(aStationary.Solution->At(0), 0.0);
}

//==================================================================================================

TEST(MathOpt_DescentTest, NewtonBounded_CornerWithOutwardGradient_IsAccepted)
{
  DoubleWell aFunction;

  // x is limited to [2, 3], so minimum lies on lower bound.
  const MathOpt::NewtonResult aResult = MathOpt::NewtonBounded(aFunction,
                                                               makePoint(3.0, 0.5),
                                                               makePoint(2.0, -1.0),
                                                               makePoint(3.0, 1.0));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Solution->At(0), 2.0);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_DescentTest, BFGS_InitialInverseHessian_GivesExactFirstStep)
{
  ScaledQuadratic aFunction;

  const MathUtils::VectorResult aResult = MathOpt::BFGS(aFunction, makePoint(0.0, 0.0));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbIterations, 1u);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-12);
}

//==================================================================================================

TEST(MathOpt_DescentTest, LineMinimization_LimitBelowResolution_StepStaysInside)
{
  // f = -x: every step forward decreases value.
  struct DecreasingFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      theF = -theX.At(0);
      return true;
    }
  } aFunc;

  // At x = 1.e10 smallest meaningful step is about 150.
  const MathUtils_Vector                    aX(size_t{1}, 1.0e10), aDirection(size_t{1}, 1.0);
  MathOpt::Utils::Objective<DecreasingFunc> anObjective(aFunc, 1);
  MathOpt::Utils::LineMinimization          aLine(1);

  const MathUtils::Status aStatus =
    aLine.Perform(anObjective, aX, aDirection, -1.0e10, 1.0, 10.0, 1.0e-8);

  EXPECT_EQ(aStatus, MathUtils::Status::OK);
  EXPECT_LE(std::abs(aLine.Step()), 10.0);
}
