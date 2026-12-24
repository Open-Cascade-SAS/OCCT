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

#include <gtest/gtest.h>

#include <MathSys_Newton2D.hxx>

#include <array>
#include <cmath>
#include <limits>
#include <optional>

namespace
{

class QuadraticFunc
{
public:
  bool operator()(double theU, double theV, double theF[2], double theJ[2][2]) const
  {
    theF[0]    = 2.0 * theU;
    theF[1]    = 2.0 * theV;
    theJ[0][0] = 2.0;
    theJ[0][1] = 0.0;
    theJ[1][0] = 0.0;
    theJ[1][1] = 2.0;
    return true;
  }
};

class GenericLinearExactStep
{
public:
  bool operator()(double theU, double theV, double theF[2], double theJ[2][2]) const
  {
    theF[0]    = theU - 1.0;
    theF[1]    = theV - 2.0;
    theJ[0][0] = 1.0;
    theJ[0][1] = 0.0;
    theJ[1][0] = 0.0;
    theJ[1][1] = 1.0;
    return true;
  }
};

class GenericHugeJacobianConstantResidual
{
public:
  bool operator()(double /*theU*/, double /*theV*/, double theF[2], double theJ[2][2]) const
  {
    theF[0]    = 1.0;
    theF[1]    = 1.0;
    theJ[0][0] = 1.0e20;
    theJ[0][1] = 0.0;
    theJ[1][0] = 0.0;
    theJ[1][1] = 1.0e20;
    return true;
  }
};

class SymmetricDistFunc
{
public:
  SymmetricDistFunc(double theTargetU, double theTargetV)
      : myTargetU(theTargetU),
        myTargetV(theTargetV)
  {
  }

  bool Value(double theU, double theV, double& theFu, double& theFv) const
  {
    theFu = 2.0 * (theU - myTargetU);
    theFv = 2.0 * (theV - myTargetV);
    return true;
  }

  bool ValueAndJacobian(double  theU,
                        double  theV,
                        double& theFu,
                        double& theFv,
                        double& theDFuu,
                        double& theDFuv,
                        double& theDFvv) const
  {
    theFu   = 2.0 * (theU - myTargetU);
    theFv   = 2.0 * (theV - myTargetV);
    theDFuu = 2.0;
    theDFuv = 0.0;
    theDFvv = 2.0;
    return true;
  }

private:
  double myTargetU;
  double myTargetV;
};

class SymmetricHeterogeneousFunc
{
public:
  bool Value(double theU, double theV, double& theF1, double& theF2) const
  {
    theF1 = 1.0e20 * (theU - 100.0);
    theF2 = theV + 200.0;
    return true;
  }

  bool ValueAndJacobian(double  theU,
                        double  theV,
                        double& theF1,
                        double& theF2,
                        double& theJ11,
                        double& theJ12,
                        double& theJ22) const
  {
    Value(theU, theV, theF1, theF2);
    theJ11 = 1.0e20;
    theJ12 = 0.0;
    theJ22 = 1.0;
    return true;
  }
};

//! Constant residual with huge Jacobian creates tiny Newton step.
class HugeJacobianConstantResidual
{
public:
  bool Value(double /*theU*/, double /*theV*/, double& theF1, double& theF2) const
  {
    theF1 = 1.0;
    theF2 = 1.0;
    return true;
  }

  bool ValueAndJacobian(double /*theU*/,
                        double /*theV*/,
                        double& theF1,
                        double& theF2,
                        double& theJ11,
                        double& theJ12,
                        double& theJ22) const
  {
    theF1  = 1.0;
    theF2  = 1.0;
    theJ11 = 1.0e20;
    theJ12 = 0.0;
    theJ22 = 1.0e20;
    return true;
  }
};

//! Synthetic system for Armijo directional derivative.
//! Residual is constant and cannot decrease. For this system:
//! - F . d is positive, so it must not be used as directional derivative
//! - (J^T F) . d is negative: Armijo test rejects all trial steps
class ArmijoRegressionFunc
{
public:
  bool Value(double /*theU*/, double /*theV*/, double& theF1, double& theF2) const
  {
    theF1 = 1.0;
    theF2 = 2.0;
    return true;
  }

  bool ValueAndJacobian(double /*theU*/,
                        double /*theV*/,
                        double& theF1,
                        double& theF2,
                        double& theJ11,
                        double& theJ12,
                        double& theJ22) const
  {
    theF1  = 1.0;
    theF2  = 2.0;
    theJ11 = 1.0;
    theJ12 = 0.0;
    theJ22 = -1.0;
    return true;
  }
};

} // namespace

TEST(MathSys_Newton2DTest, Solve2D_Quadratic_Converges)
{
  QuadraticFunc aFunc;

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {-10.0, -10.0};
  aBounds.Max = {10.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = 1.0e-10;
  aOptions.MaxIterations = 50;

  const MathSys::NewtonResultN<2> aResult = MathSys::Solve2D(aFunc, {5.0, 3.0}, aBounds, aOptions);

  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::OK);
  EXPECT_NEAR(aResult.X[0], 0.0, 1.0e-12);
  EXPECT_NEAR(aResult.X[1], 0.0, 1.0e-12);
  EXPECT_LT(aResult.ResidualNorm.value(), 1.0e-10);
}

TEST(MathSys_Newton2DTest, Solve2D_SmallStepAtRoot_ReturnsOK)
{
  GenericLinearExactStep aFunc;

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {-10.0, -10.0};
  aBounds.Max = {10.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = 1.0e-12;
  aOptions.XTolerance    = 100.0;
  aOptions.MaxIterations = 5;

  const MathSys::NewtonResultN<2> aResult = MathSys::Solve2D(aFunc, {0.0, 0.0}, aBounds, aOptions);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::OK);
  EXPECT_NEAR(aResult.X[0], 1.0, 1.0e-14);
  EXPECT_NEAR(aResult.X[1], 2.0, 1.0e-14);
}

TEST(MathSys_Newton2DTest, Solve2D_TinyStepLargeResidual_ReturnsNotConverged)
{
  GenericHugeJacobianConstantResidual aFunc;

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {-1.0, -1.0};
  aBounds.Max = {1.0, 1.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance       = 1.0e-8;
  aOptions.XTolerance       = 1.0e-16;
  aOptions.MaxIterations    = 10;
  aOptions.EnableLineSearch = false;

  const MathSys::NewtonResultN<2> aResult = MathSys::Solve2D(aFunc, {0.0, 0.0}, aBounds, aOptions);
  EXPECT_FALSE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::NotConverged);
  EXPECT_GT(aResult.ResidualNorm.value(), 1.0e-2);
}

TEST(MathSys_Newton2DTest, Solve2D_LineSearchRejectsIncreasingFullStep)
{
  const auto aFunc = [](double theU, double theV, double theF[2], double theJ[2][2]) {
    theF[0]    = std::atan(theU);
    theF[1]    = theV;
    theJ[0][0] = 1.0 / (1.0 + theU * theU);
    theJ[0][1] = 0.0;
    theJ[1][0] = 0.0;
    theJ[1][1] = 1.0;
    return true;
  };

  const std::optional<MathSys::NewtonBoundsN<2>> aBounds;
  MathSys::NewtonOptions                         aOptions;
  aOptions.FTolerance    = 1.0e-12;
  aOptions.XTolerance    = 1.0e-16;
  aOptions.MaxIterations = 1;
  aOptions.MaxStepRatio  = 10.0;

  aOptions.EnableLineSearch = false;
  const MathSys::NewtonResultN<2> aFullStep =
    MathSys::Solve2D(aFunc, {2.0, 0.0}, aBounds, aOptions);
  aOptions.EnableLineSearch = true;
  const MathSys::NewtonResultN<2> aBacktracked =
    MathSys::Solve2D(aFunc, {2.0, 0.0}, aBounds, aOptions);

  const double anInitialResidual = std::atan(2.0);
  EXPECT_GT(aFullStep.ResidualNorm.value(), anInitialResidual);
  EXPECT_LT(aBacktracked.ResidualNorm.value(), anInitialResidual);
  EXPECT_NE(aBacktracked.X[0], aFullStep.X[0]);
}

TEST(MathSys_Newton2DTest, Solve2DSymmetric_Target_Converges)
{
  SymmetricDistFunc aFunc(3.5, 7.2);

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {-10.0, -10.0};
  aBounds.Max = {10.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = 1.0e-10;
  aOptions.MaxIterations = 50;

  const MathSys::NewtonResultN<2> aResult =
    MathSys::Solve2DSymmetric(aFunc, {0.0, 0.0}, aBounds, aOptions);

  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::OK);
  EXPECT_NEAR(aResult.X[0], 3.5, 1.0e-9);
  EXPECT_NEAR(aResult.X[1], 7.2, 1.0e-9);
  EXPECT_LT(aResult.ResidualNorm.value(), 1.0e-10);
}

TEST(MathSys_Newton2DTest, Regression_TinyStepDoesNotConvergeWithLargeResidual)
{
  HugeJacobianConstantResidual aFunc;

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {-1.0, -1.0};
  aBounds.Max = {1.0, 1.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = 1.0e-8;
  aOptions.XTolerance    = 1.0e-16;
  aOptions.MaxIterations = 10;

  const MathSys::NewtonResultN<2> aResult =
    MathSys::Solve2DSymmetric(aFunc, {0.0, 0.0}, aBounds, aOptions);

  EXPECT_FALSE(aResult.IsDone());
  EXPECT_NE(aResult.Status, MathUtils::Status::OK);
  EXPECT_GT(aResult.ResidualNorm.value(), 1.0e-2);
}

TEST(MathSys_Newton2DTest, Regression_ArmijoUsesJtFDirectionalDerivative)
{
  ArmijoRegressionFunc aFunc;

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {-10.0, -10.0};
  aBounds.Max = {10.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.EnableLineSearch = true;
  aOptions.MaxIterations    = 10;

  const MathSys::NewtonResultN<2> aResult =
    MathSys::Solve2DSymmetric(aFunc, {0.0, 0.0}, aBounds, aOptions);

  EXPECT_FALSE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::NonDescentDirection);
}

TEST(MathSys_Newton2DTest, Solve2DSymmetric_HighPrecision)
{
  SymmetricDistFunc aFunc(5.123456789, 2.987654321);

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {-10.0, -10.0};
  aBounds.Max = {10.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = 5.0e-8;
  aOptions.MaxIterations = 100;

  const MathSys::NewtonResultN<2> aResult =
    MathSys::Solve2DSymmetric(aFunc, {0.0, 0.0}, aBounds, aOptions);

  EXPECT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.X[0], 5.123456789, 1.0e-7);
  EXPECT_NEAR(aResult.X[1], 2.987654321, 1.0e-7);
  EXPECT_LT(aResult.ResidualNorm.value(), 5.0e-8);
}

TEST(MathSys_Newton2DTest, Solve2DSymmetric_InvalidInput)
{
  SymmetricDistFunc aFunc(0.0, 0.0);

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {10.0, 0.0};
  aBounds.Max = {0.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance = 1.0e-10;

  const MathSys::NewtonResultN<2> aResult =
    MathSys::Solve2DSymmetric(aFunc, {0.0, 0.0}, aBounds, aOptions);

  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
  EXPECT_FALSE(aResult.IsDone());
}

TEST(MathSys_Newton2DTest, Solve2DSymmetric_ConsistentFromDifferentStarts)
{
  SymmetricDistFunc aFunc(5.0, 5.0);

  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {0.0, 0.0};
  aBounds.Max = {10.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = 1.0e-10;
  aOptions.MaxIterations = 50;

  const std::array<std::array<double, 2>, 4> aStarts = {std::array<double, 2>{0.0, 0.0},
                                                        std::array<double, 2>{10.0, 10.0},
                                                        std::array<double, 2>{2.0, 8.0},
                                                        std::array<double, 2>{8.0, 2.0}};

  for (const std::array<double, 2>& aStart : aStarts)
  {
    const MathSys::NewtonResultN<2> aResult =
      MathSys::Solve2DSymmetric(aFunc, aStart, aBounds, aOptions);
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(aResult.X[0], 5.0, 1.0e-8);
    EXPECT_NEAR(aResult.X[1], 5.0, 1.0e-8);
  }
}

TEST(MathSys_Newton2DTest, Solve2D_ScaleRelativeJacobianAndFiniteValidation)
{
  const auto aScaled = [](double theU, double theV, double theF[2], double theJ[2][2]) {
    constexpr double THE_SCALE = 1.0e-150;
    theF[0]                    = THE_SCALE * (theU - 1.0);
    theF[1]                    = THE_SCALE * (theV + 2.0);
    theJ[0][0]                 = THE_SCALE;
    theJ[0][1]                 = 0.0;
    theJ[1][0]                 = 0.0;
    theJ[1][1]                 = THE_SCALE;
    return true;
  };
  const std::optional<MathSys::NewtonBoundsN<2>> aBounds;
  MathSys::NewtonOptions                         aOptions;
  aOptions.FTolerance   = 1.0e-200;
  aOptions.MaxStepRatio = 10.0;
  const MathSys::NewtonResultN<2> aResult =
    MathSys::Solve2D(aScaled, {0.0, 0.0}, aBounds, aOptions);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.X[0], 1.0, 1.0e-12);
  EXPECT_NEAR(aResult.X[1], -2.0, 1.0e-12);

  const auto aNaN = [](double, double, double theF[2], double theJ[2][2]) {
    theF[0]    = std::numeric_limits<double>::quiet_NaN();
    theF[1]    = 0.0;
    theJ[0][0] = theJ[1][1] = 1.0;
    theJ[0][1] = theJ[1][0] = 0.0;
    return true;
  };
  EXPECT_EQ(MathSys::Solve2D(aNaN, {0.0, 0.0}, aBounds).Status, MathUtils::Status::NumericalError);
}

TEST(MathSys_Newton2DTest, HeterogeneousUnboundedSystemTakesFullNewtonStep)
{
  const auto aFunc = [](double theU, double theV, double theF[2], double theJ[2][2]) {
    theF[0]    = 1.0e20 * (theU - 100.0);
    theF[1]    = theV + 200.0;
    theJ[0][0] = 1.0e20;
    theJ[0][1] = 0.0;
    theJ[1][0] = 0.0;
    theJ[1][1] = 1.0;
    return true;
  };
  const std::optional<MathSys::NewtonBoundsN<2>> aBounds;

  const MathSys::NewtonResultN<2> aGeneral = MathSys::Solve2D(aFunc, {0.0, 0.0}, aBounds);
  ASSERT_TRUE(aGeneral.IsDone());
  EXPECT_DOUBLE_EQ(aGeneral.X[0], 100.0);
  EXPECT_DOUBLE_EQ(aGeneral.X[1], -200.0);

  SymmetricHeterogeneousFunc      aSymmetricFunc;
  const MathSys::NewtonResultN<2> aSymmetric =
    MathSys::Solve2DSymmetric(aSymmetricFunc, {0.0, 0.0}, aBounds);
  ASSERT_TRUE(aSymmetric.IsDone());
  EXPECT_DOUBLE_EQ(aSymmetric.X[0], 100.0);
  EXPECT_DOUBLE_EQ(aSymmetric.X[1], -200.0);
}

TEST(MathSys_Newton2DTest, SingularJacobian_IsSolvedInAnyOrderOfVariables)
{
  // Function depends on one variable only, so least norm step reaches root at once.
  struct OneVariable
  {
    size_t Index;

    bool operator()(double theU, double theV, double theF[2], double theJ[2][2]) const
    {
      theF[0] = theF[1] = theJ[0][0] = theJ[0][1] = theJ[1][0] = theJ[1][1] = 0.0;
      theF[Index]        = (Index == 0 ? theU : theV) - 1.0;
      theJ[Index][Index] = 1.0;
      return true;
    }

    bool ValueAndJacobian(double  theU,
                          double  theV,
                          double& theF1,
                          double& theF2,
                          double& theJ11,
                          double& theJ12,
                          double& theJ22) const
    {
      double aJ[2][2];
      double aF[2];
      (*this)(theU, theV, aF, aJ);
      theF1  = aF[0];
      theF2  = aF[1];
      theJ11 = aJ[0][0];
      theJ12 = aJ[0][1];
      theJ22 = aJ[1][1];
      return true;
    }

    bool Value(double theU, double theV, double& theF1, double& theF2) const
    {
      double aJ11, aJ12, aJ22;
      return ValueAndJacobian(theU, theV, theF1, theF2, aJ11, aJ12, aJ22);
    }
  };

  const std::optional<MathSys::NewtonBoundsN<2>> aBounds;
  for (const size_t anIndex : {size_t(0), size_t(1)})
  {
    const OneVariable aFunc{anIndex};
    for (const MathSys::NewtonResultN<2>& aResult :
         {MathSys::Solve2D(aFunc, {0.0, 0.0}, aBounds),
          MathSys::Solve2DSymmetric(aFunc, {0.0, 0.0}, aBounds)})
    {
      ASSERT_TRUE(aResult.IsDone());
      EXPECT_EQ(aResult.NbIterations, 2u);
      EXPECT_NEAR(aResult.X[anIndex], 1.0, 1.0e-14);
      EXPECT_DOUBLE_EQ(aResult.X[1 - anIndex], 0.0);
    }
  }
}

TEST(MathSys_Newton2DTest, LineSearch_AcceptedPointIsEvaluatedOnce)
{
  size_t     aNbCalls = 0;
  const auto aFunc    = [&aNbCalls](double theU, double theV, double theF[2], double theJ[2][2]) {
    ++aNbCalls;
    theF[0]    = theU * theU + theV * theV - 1.0;
    theF[1]    = theV - theU * theU * theU;
    theJ[0][0] = 2.0 * theU;
    theJ[0][1] = 2.0 * theV;
    theJ[1][0] = -3.0 * theU * theU;
    theJ[1][1] = 1.0;
    return true;
  };

  const std::optional<MathSys::NewtonBoundsN<2>> aBounds;

  const MathSys::NewtonResultN<2> aResult = MathSys::Solve2D(aFunc, {1.0, 1.0}, aBounds);
  ASSERT_TRUE(aResult.IsDone());
  // Every full step is accepted: one call for start and one for each step.
  EXPECT_EQ(aNbCalls, aResult.NbIterations);
}

TEST(MathSys_Newton2DTest, Solve2DSymmetric_SmallStepUsesTheLineSearchValue)
{
  struct Function
  {
    mutable size_t NbValues = 0; //!< Number of Value() calls

    bool ValueAndJacobian(double  theU,
                          double  theV,
                          double& theF1,
                          double& theF2,
                          double& theJ11,
                          double& theJ12,
                          double& theJ22) const
    {
      theF1  = theU - 1.0;
      theF2  = theV - 1.0;
      theJ11 = theJ22 = 1.0;
      theJ12          = 0.0;
      return true;
    }

    bool Value(double theU, double theV, double& theF1, double& theF2) const
    {
      ++NbValues;
      theF1 = theU - 1.0;
      theF2 = theV - 1.0;
      return true;
    }
  } aFunc;

  const std::optional<MathSys::NewtonBoundsN<2>> aBounds;
  MathSys::NewtonOptions                         aOptions;
  aOptions.XTolerance = 10.0;

  const MathSys::NewtonResultN<2> aResult =
    MathSys::Solve2DSymmetric(aFunc, {0.0, 0.0}, aBounds, aOptions);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aFunc.NbValues, 1u);
}

TEST(MathSys_Newton2DTest, FailedCallback_ReturnsCallbackError)
{
  const std::optional<MathSys::NewtonBoundsN<2>> aBounds;

  const auto aNeverValid = [](double, double, double*, double (*)[2]) { return false; };
  const MathSys::NewtonResultN<2> aNoResult = MathSys::Solve2D(aNeverValid, {0.0, 0.0}, aBounds);
  EXPECT_EQ(aNoResult.Status, MathUtils::Status::CallbackError);
  EXPECT_FALSE(aNoResult.ResidualNorm.has_value());

  // Only start can be evaluated: every point of line search fails.
  const auto aStartOnly = [](double theU, double theV, double theF[2], double theJ[2][2]) {
    theF[0]    = theU - 1.0;
    theF[1]    = theV;
    theJ[0][0] = theJ[1][1] = 1.0;
    theJ[0][1] = theJ[1][0] = 0.0;
    return theU == 0.0;
  };
  const MathSys::NewtonResultN<2> aResult = MathSys::Solve2D(aStartOnly, {0.0, 0.0}, aBounds);
  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
  EXPECT_DOUBLE_EQ(aResult.X[0], 0.0);
  EXPECT_DOUBLE_EQ(aResult.ResidualNorm.value(), 1.0);
}

TEST(MathSys_Newton2DTest, FailedStepWithoutLineSearch_KeepsTheLastPoint)
{
  const auto aFunc = [](double theU, double theV, double theF[2], double theJ[2][2]) {
    theF[0]    = theU - 3.0;
    theF[1]    = theV;
    theJ[0][0] = theJ[1][1] = 1.0;
    theJ[0][1] = theJ[1][0] = 0.0;
    return theU < 2.0;
  };
  const std::optional<MathSys::NewtonBoundsN<2>> aBounds;
  MathSys::NewtonOptions                         aOptions;
  aOptions.EnableLineSearch = false;

  const MathSys::NewtonResultN<2> aResult = MathSys::Solve2D(aFunc, {1.0, 0.0}, aBounds, aOptions);
  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
  EXPECT_DOUBLE_EQ(aResult.X[0], 1.0);
  EXPECT_DOUBLE_EQ(aResult.ResidualNorm.value(), 2.0);
}

TEST(MathSys_Newton2DTest, StoppedAtTheBound_ReturnsNotConverged)
{
  const auto aFunc = [](double theU, double theV, double theF[2], double theJ[2][2]) {
    theF[0]    = theU - 0.999;
    theF[1]    = theV;
    theJ[0][0] = theJ[1][1] = 1.0;
    theJ[0][1] = theJ[1][0] = 0.0;
    return true;
  };
  MathSys::NewtonBoundsN<2> aBounds;
  aBounds.Min = {0.0, -1.0};
  aBounds.Max = {0.5, 1.0};
  MathSys::NewtonOptions aOptions;
  aOptions.EnableLineSearch = false;

  const MathSys::NewtonResultN<2> aResult = MathSys::Solve2D(aFunc, {0.0, 0.0}, aBounds, aOptions);
  EXPECT_EQ(aResult.Status, MathUtils::Status::NotConverged);
  EXPECT_LT(aResult.NbIterations, aOptions.MaxIterations);
  EXPECT_DOUBLE_EQ(aResult.X[0], 0.5);
}
