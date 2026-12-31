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

#include <MathSys_LevenbergMarquardt.hxx>
#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>

#include <cmath>
#include <limits>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-6;
constexpr double THE_LOOSE_TOL = 1.0e-3;

// ============================================================================
// Test function classes
// ============================================================================

//! Simple linear system: F(x) = A*x - b
//! System: x1 + x2 = 3, x1 - x2 = 1
//! Solution: x1 = 2, x2 = 1
struct LinearSystem2D
{
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = theX.At(0) + theX.At(1) - 3.0;
    theF.ChangeAt(1) = theX.At(0) - theX.At(1) - 1.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix& theD)
  {
    theD.ChangeAt(0, 0) = 1.0;
    theD.ChangeAt(0, 1) = 1.0;
    theD.ChangeAt(1, 0) = 1.0;
    theD.ChangeAt(1, 1) = -1.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

//! Nonlinear system:
//! F1(x,y) = x^2 + y^2 - 4
//! F2(x,y) = x*y - 1
//! Solution near (1.93, 0.52) for starting point (1,1)
struct CircleHyperbola
{
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = theX.At(0) * theX.At(0) + theX.At(1) * theX.At(1) - 4.0;
    theF.ChangeAt(1) = theX.At(0) * theX.At(1) - 1.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    theD.ChangeAt(0, 0) = 2.0 * theX.At(0);
    theD.ChangeAt(0, 1) = 2.0 * theX.At(1);
    theD.ChangeAt(1, 0) = theX.At(1);
    theD.ChangeAt(1, 1) = theX.At(0);
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

//! Rosenbrock function in residual form for least squares
//! F1(x,y) = 10*(y - x^2)
//! F2(x,y) = 1 - x
//! Minimum at (1,1) with F = (0,0)
struct RosenbrockResidual
{
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = 10.0 * (theX.At(1) - theX.At(0) * theX.At(0));
    theF.ChangeAt(1) = 1.0 - theX.At(0);
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    theD.ChangeAt(0, 0) = -20.0 * theX.At(0);
    theD.ChangeAt(0, 1) = 10.0;
    theD.ChangeAt(1, 0) = -1.0;
    theD.ChangeAt(1, 1) = 0.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

//! Powell singular function (4D)
//! F1 = x1 + 10*x2
//! F2 = sqrt(5)*(x3 - x4)
//! F3 = (x2 - 2*x3)^2
//! F4 = sqrt(10)*(x1 - x4)^2
//! Minimum at origin with F = 0
struct PowellSingular
{
  int NbVariables() const { return 4; }

  int NbEquations() const { return 4; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = theX.At(0) + 10.0 * theX.At(1);
    theF.ChangeAt(1) = std::sqrt(5.0) * (theX.At(2) - theX.At(3));
    theF.ChangeAt(2) = (theX.At(1) - 2.0 * theX.At(2)) * (theX.At(1) - 2.0 * theX.At(2));
    theF.ChangeAt(3) = std::sqrt(10.0) * (theX.At(0) - theX.At(3)) * (theX.At(0) - theX.At(3));
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    theD.Init(0.0);
    // F1 = x1 + 10*x2
    theD.ChangeAt(0, 0) = 1.0;
    theD.ChangeAt(0, 1) = 10.0;
    // F2 = sqrt(5)*(x3 - x4)
    theD.ChangeAt(1, 2) = std::sqrt(5.0);
    theD.ChangeAt(1, 3) = -std::sqrt(5.0);
    // F3 = (x2 - 2*x3)^2
    const double aT1    = theX.At(1) - 2.0 * theX.At(2);
    theD.ChangeAt(2, 1) = 2.0 * aT1;
    theD.ChangeAt(2, 2) = -4.0 * aT1;
    // F4 = sqrt(10)*(x1 - x4)^2
    const double aT2    = theX.At(0) - theX.At(3);
    theD.ChangeAt(3, 0) = 2.0 * std::sqrt(10.0) * aT2;
    theD.ChangeAt(3, 3) = -2.0 * std::sqrt(10.0) * aT2;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

//! Exponential fitting problem
//! Data: (t_i, y_i), Model: f(t) = x1 * exp(x2 * t)
//! Residuals: F_i = y_i - x1 * exp(x2 * t_i)
struct ExponentialFit
{
  double myT[5] = {0.0, 1.0, 2.0, 3.0, 4.0};
  double myY[5] = {1.0, 2.7, 7.4, 20.1, 54.6}; // Approx e^t

  int NbVariables() const { return 2; }

  int NbEquations() const { return 5; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    for (size_t i = 0; i < 5; ++i)
    {
      theF.ChangeAt(i) = myY[i] - theX.At(0) * std::exp(theX.At(1) * myT[i]);
    }
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    for (size_t i = 0; i < 5; ++i)
    {
      const double aExp   = std::exp(theX.At(1) * myT[i]);
      theD.ChangeAt(i, 0) = -aExp;
      theD.ChangeAt(i, 1) = -theX.At(0) * myT[i] * aExp;
    }
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

//! Overdetermined system (more equations than variables)
//! F1 = x1 + x2 - 2
//! F2 = x1 - x2 - 0
//! F3 = 2*x1 + x2 - 3
//! Least squares solution: x1 = 1, x2 = 1
struct OverdeterminedSystem
{
  int NbVariables() const { return 2; }

  int NbEquations() const { return 3; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = theX.At(0) + theX.At(1) - 2.0;
    theF.ChangeAt(1) = theX.At(0) - theX.At(1);
    theF.ChangeAt(2) = 2.0 * theX.At(0) + theX.At(1) - 3.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector& /*theX*/, MathUtils_Matrix& theD)
  {
    theD.ChangeAt(0, 0) = 1.0;
    theD.ChangeAt(0, 1) = 1.0;
    theD.ChangeAt(1, 0) = 1.0;
    theD.ChangeAt(1, 1) = -1.0;
    theD.ChangeAt(2, 0) = 2.0;
    theD.ChangeAt(2, 1) = 1.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

struct StationaryNonRoot
{
  int NbVariables() const { return 2; }

  int NbEquations() const { return 3; }

  bool Value(const MathUtils_Vector&, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = 100.0;
    theF.ChangeAt(1) = -200.0;
    theF.ChangeAt(2) = 50.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix& theD)
  {
    theD.Init(0.0);
    return true;
  }
};

struct NonFiniteResidual : StationaryNonRoot
{
  bool Value(const MathUtils_Vector&, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = std::numeric_limits<double>::quiet_NaN();
    theF.ChangeAt(1) = 0.0;
    theF.ChangeAt(2) = 0.0;
    return true;
  }
};

struct ScalarResidual
{
  int NbVariables() const { return 1; }

  int NbEquations() const { return 1; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = theX.At(0) + 1.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix& theD)
  {
    theD.ChangeAt(0, 0) = 1.0;
    return true;
  }
};

struct CallbackFailure : ScalarResidual
{
  bool Value(const MathUtils_Vector&, MathUtils_Vector&) { return false; }
};

struct DerivativeCallbackFailure : ScalarResidual
{
  bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix&) { return false; }
};

//! Linear residual with one small but independent Jacobian column.
struct ScaledLinearResidual
{
  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& thePosition, MathUtils_Vector& theResidual);
  bool Derivatives(const MathUtils_Vector& thePosition, MathUtils_Matrix& theJacobian);
};

//==================================================================================================

int ScaledLinearResidual::NbVariables() const
{
  return 2;
}

//==================================================================================================

int ScaledLinearResidual::NbEquations() const
{
  return 2;
}

//==================================================================================================

bool ScaledLinearResidual::Value(const MathUtils_Vector& thePosition, MathUtils_Vector& theResidual)
{
  theResidual.ChangeAt(0) = 1.0e-6 * (thePosition.At(0) - 1.0);
  theResidual.ChangeAt(1) = thePosition.At(1) - 2.0;
  return true;
}

//==================================================================================================

bool ScaledLinearResidual::Derivatives(const MathUtils_Vector&, MathUtils_Matrix& theJacobian)
{
  theJacobian.Init(0.0);
  theJacobian.ChangeAt(0, 0) = 1.0e-6;
  theJacobian.ChangeAt(1, 1) = 1.0;
  return true;
}
} // namespace

// ============================================================================
// Basic Levenberg-Marquardt tests
// ============================================================================

TEST(MathSys_LM_Test, LinearSystem2D)
{
  LinearSystem2D aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 100;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.ResidualNorm.value() * aResult.ResidualNorm.value(), 0.0, THE_TOLERANCE);
}

TEST(MathSys_LM_Test, CircleHyperbola)
{
  CircleHyperbola aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 1.5;
  aStart(2) = 0.5;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 100;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  // Verify solution satisfies both equations
  const double aX = aResult.Solution->At(0);
  const double aY = aResult.Solution->At(1);

  EXPECT_NEAR(aX * aX + aY * aY, 4.0, THE_TOLERANCE);
  EXPECT_NEAR(aX * aY, 1.0, THE_TOLERANCE);
}

TEST(MathSys_LM_Test, RosenbrockResidual)
{
  RosenbrockResidual aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = -1.0;
  aStart(2) = 1.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 200;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_LOOSE_TOL);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_LOOSE_TOL);
  EXPECT_LT(aResult.ResidualNorm.value() * aResult.ResidualNorm.value(), 0.01);
}

TEST(MathSys_LM_Test, PowellSingular)
{
  PowellSingular aFunc;

  MathUtils_Vector aStart(1, 4);
  aStart(1) = 3.0;
  aStart(2) = -1.0;
  aStart(3) = 0.0;
  aStart(4) = 1.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 500;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  // Powell singular function converges to origin
  for (size_t i = 0; i < aResult.Solution->Size(); ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(i), 0.0, 0.1);
  }
  EXPECT_LT(aResult.ResidualNorm.value() * aResult.ResidualNorm.value(), 0.01);
}

// ============================================================================
// Overdetermined system (nonlinear least squares)
// ============================================================================

TEST(MathSys_LM_Test, OverdeterminedSystem)
{
  OverdeterminedSystem aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.MaxIterations = 100;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

TEST(MathSys_LM_Test, ExponentialFit)
{
  ExponentialFit aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.5; // Initial guess for amplitude
  aStart(2) = 0.5; // Initial guess for rate

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-8;
  aConfig.MaxIterations = 100;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  // The fit should be approximately f(t) = 1 * exp(1 * t)
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 0.1);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 0.1);
}

// ============================================================================
// Bounded Levenberg-Marquardt tests
// ============================================================================

TEST(MathSys_LM_Test, BoundedCircleHyperbola)
{
  CircleHyperbola aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 1.0;
  aStart(2) = 1.0;

  MathUtils_Vector aLower(1, 2);
  aLower(1) = 0.0;
  aLower(2) = 0.0;

  MathUtils_Vector aUpper(1, 2);
  aUpper(1) = 5.0;
  aUpper(2) = 5.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 100;

  auto aResult = MathSys::LevenbergMarquardtBounded(aFunc, aStart, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  // Verify solution is within bounds
  const double aX = aResult.Solution->At(0);
  const double aY = aResult.Solution->At(1);

  EXPECT_GE(aX, 0.0);
  EXPECT_LE(aX, 5.0);
  EXPECT_GE(aY, 0.0);
  EXPECT_LE(aY, 5.0);

  // Verify solution satisfies both equations
  EXPECT_NEAR(aX * aX + aY * aY, 4.0, THE_TOLERANCE);
  EXPECT_NEAR(aX * aY, 1.0, THE_TOLERANCE);
}

TEST(MathSys_LM_Test, BoundedRosenbrock)
{
  RosenbrockResidual aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = -1.0;
  aStart(2) = 1.0;

  MathUtils_Vector aLower(1, 2);
  aLower(1) = -5.0;
  aLower(2) = -5.0;

  MathUtils_Vector aUpper(1, 2);
  aUpper(1) = 5.0;
  aUpper(2) = 5.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 200;

  auto aResult = MathSys::LevenbergMarquardtBounded(aFunc, aStart, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_LOOSE_TOL);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_LOOSE_TOL);
}

TEST(MathSys_LM_Test, BoundedActiveConstraint)
{
  // System where optimal solution would be outside bounds
  LinearSystem2D aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 1.0;
  aStart(2) = 1.0;

  // Constrain x1 <= 1.5, so solution (2, 1) can't be reached exactly
  MathUtils_Vector aLower(1, 2);
  aLower(1) = -10.0;
  aLower(2) = -10.0;

  MathUtils_Vector aUpper(1, 2);
  aUpper(1) = 1.5;
  aUpper(2) = 10.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.MaxIterations = 100;

  auto aResult = MathSys::LevenbergMarquardtBounded(aFunc, aStart, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_TRUE(aResult.IsStationary);
  EXPECT_FALSE(aResult.IsRoot);
  EXPECT_NEAR(aResult.Solution->At(0), 1.5, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
  ASSERT_TRUE(aResult.Jacobian.has_value());
  ASSERT_TRUE(aResult.Residual.has_value());
  // Gradient J^T * F of half squared residual norm.
  double aGradient[2] = {0.0, 0.0};
  for (size_t aRow = 0; aRow < aResult.Residual->Size(); ++aRow)
  {
    for (size_t aCol = 0; aCol < 2; ++aCol)
    {
      aGradient[aCol] += aResult.Jacobian->At(aRow, aCol) * aResult.Residual->At(aRow);
    }
  }
  EXPECT_LT(aGradient[0], -0.9);
  EXPECT_NEAR(aGradient[1], 0.0, THE_TOLERANCE);
}

// ============================================================================
// Damping parameter tests
// ============================================================================

TEST(MathSys_LM_Test, DampingParameters)
{
  CircleHyperbola aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 1.5;
  aStart(2) = 0.5;

  // Test with different initial lambda values
  double aLambdas[] = {1.0e-6, 1.0e-3, 1.0, 100.0};

  for (double aLambda : aLambdas)
  {
    MathSys::LMConfig aConfig;
    aConfig.Tolerance     = 1.0e-10;
    aConfig.FTolerance    = 1.0e-10;
    aConfig.MaxIterations = 200;
    aConfig.LambdaInit    = aLambda;

    auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

    ASSERT_TRUE(aResult.IsDone()) << "Failed with lambda = " << aLambda;

    const double aX = aResult.Solution->At(0);
    const double aY = aResult.Solution->At(1);

    EXPECT_NEAR(aX * aX + aY * aY, 4.0, THE_TOLERANCE)
      << "Failed equation 1 with lambda = " << aLambda;
    EXPECT_NEAR(aX * aY, 1.0, THE_TOLERANCE) << "Failed equation 2 with lambda = " << aLambda;
  }
}

TEST(MathSys_LM_Test, LambdaUpdateFactors)
{
  RosenbrockResidual aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = -1.0;
  aStart(2) = 1.0;

  // Test with different lambda update factors
  struct
  {
    double myIncrease;
    double myDecrease;
  } aFactors[] = {{2.0, 0.5}, {5.0, 0.2}, {10.0, 0.1}, {20.0, 0.05}};

  for (const auto& aFactor : aFactors)
  {
    MathSys::LMConfig aConfig;
    aConfig.Tolerance      = 1.0e-10;
    aConfig.FTolerance     = 1.0e-10;
    aConfig.MaxIterations  = 300;
    aConfig.LambdaIncrease = aFactor.myIncrease;
    aConfig.LambdaDecrease = aFactor.myDecrease;

    auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

    ASSERT_TRUE(aResult.IsDone()) << "Failed with increase=" << aFactor.myIncrease
                                  << ", decrease=" << aFactor.myDecrease;
    EXPECT_LT(aResult.ResidualNorm.value() * aResult.ResidualNorm.value(), 0.1);
  }
}

// ============================================================================
// Solution quality and bounds
// ============================================================================

TEST(MathSys_LM_Test, CircleHyperbola_TightTolerances)
{
  CircleHyperbola aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 1.5;
  aStart(2) = 0.5;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 100;
  auto aResult          = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  const double aX = aResult.Solution->At(0);
  const double aY = aResult.Solution->At(1);
  EXPECT_NEAR(aX * aX + aY * aY, 4.0, THE_TOLERANCE);
  EXPECT_NEAR(aX * aY, 1.0, THE_TOLERANCE);
}

TEST(MathSys_LM_Test, Rosenbrock_TightTolerances)
{
  RosenbrockResidual aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = -1.0;
  aStart(2) = 1.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 200;
  auto aResult          = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_LOOSE_TOL);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_LOOSE_TOL);
}

TEST(MathSys_LM_Test, BoundedCircleHyperbola_SolutionInsideBounds)
{
  CircleHyperbola aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 1.0;
  aStart(2) = 1.0;

  MathUtils_Vector aLower(1, 2);
  aLower(1) = 0.0;
  aLower(2) = 0.0;

  MathUtils_Vector aUpper(1, 2);
  aUpper(1) = 5.0;
  aUpper(2) = 5.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.FTolerance    = 1.0e-10;
  aConfig.MaxIterations = 100;
  auto aResult = MathSys::LevenbergMarquardtBounded(aFunc, aStart, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  const double aX = aResult.Solution->At(0);
  const double aY = aResult.Solution->At(1);
  EXPECT_GE(aX, 0.0);
  EXPECT_LE(aX, 5.0);
  EXPECT_GE(aY, 0.0);
  EXPECT_LE(aY, 5.0);
  EXPECT_NEAR(aX * aX + aY * aY, 4.0, THE_TOLERANCE);
  EXPECT_NEAR(aX * aY, 1.0, THE_TOLERANCE);
}

// ============================================================================
// Convergence and robustness tests
// ============================================================================

TEST(MathSys_LM_Test, DifferentStartingPoints)
{
  CircleHyperbola aFunc;

  // Test different starting points
  double aStarts[][2] = {{1.5, 0.5}, {2.0, 0.5}, {1.0, 1.0}, {2.5, 0.5}, {0.5, 2.0}};

  for (const auto& aStartPt : aStarts)
  {
    MathUtils_Vector aStart(1, 2);
    aStart(1) = aStartPt[0];
    aStart(2) = aStartPt[1];

    MathSys::LMConfig aConfig;
    aConfig.Tolerance     = 1.0e-10;
    aConfig.FTolerance    = 1.0e-10;
    aConfig.MaxIterations = 100;

    auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

    ASSERT_TRUE(aResult.IsDone()) << "Failed with start = (" << aStartPt[0] << ", " << aStartPt[1]
                                  << ")";

    const double aX = aResult.Solution->At(0);
    const double aY = aResult.Solution->At(1);

    EXPECT_NEAR(aX * aX + aY * aY, 4.0, THE_TOLERANCE)
      << "Failed equation 1 with start = (" << aStartPt[0] << ", " << aStartPt[1] << ")";
    EXPECT_NEAR(aX * aY, 1.0, THE_TOLERANCE)
      << "Failed equation 2 with start = (" << aStartPt[0] << ", " << aStartPt[1] << ")";
  }
}

TEST(MathSys_LM_Test, ConvergenceIterations)
{
  LinearSystem2D aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance     = 1.0e-12;
  aConfig.FTolerance    = 1.0e-12;
  aConfig.MaxIterations = 100;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  // Linear system should converge quickly
  EXPECT_LT(aResult.NbIterations, 20);

  EXPECT_NEAR(aResult.Solution->At(0), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

// ============================================================================
// Error handling tests
// ============================================================================

TEST(MathSys_LM_Test, MaxIterationsReached)
{
  LinearSystem2D aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  MathSys::LMConfig aConfig;
  aConfig.Tolerance         = 1.0e-15;
  aConfig.XTolerance        = 1.0e-15;
  aConfig.FTolerance        = 1.0e-15;
  aConfig.RelativeTolerance = 0.0;
  aConfig.MaxIterations     = 1;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aResult.NbIterations, 1u);
  EXPECT_TRUE(aResult.Solution.has_value());
}

TEST(MathSys_LM_Test, InvalidInputDimensions)
{
  LinearSystem2D aFunc;

  // Wrong dimension for start vector
  MathUtils_Vector aStart(1, 3); // 3 elements but function expects 2
  aStart(1) = 0.0;
  aStart(2) = 0.0;
  aStart(3) = 0.0;

  MathSys::LMConfig aConfig;

  auto aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);

  EXPECT_FALSE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathSys::Status::InvalidInput);
}

TEST(MathSys_LM_Test, BoundedInvalidDimensions)
{
  LinearSystem2D aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  MathUtils_Vector aLower(1, 3); // Wrong size
  aLower(1) = -10.0;
  aLower(2) = -10.0;
  aLower(3) = -10.0;

  MathUtils_Vector aUpper(1, 2);
  aUpper(1) = 10.0;
  aUpper(2) = 10.0;

  MathSys::LMConfig aConfig;

  auto aResult = MathSys::LevenbergMarquardtBounded(aFunc, aStart, aLower, aUpper, aConfig);

  EXPECT_FALSE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathSys::Status::InvalidInput);
}

TEST(MathSys_LM_Test, StationaryLargeResidualIsNotReportedAsRoot)
{
  StationaryNonRoot aFunc;
  MathUtils_Vector  aStart(4, 5, 0.0);
  MathSys::LMConfig aConfig;
  aConfig.IsRankRequired              = true;
  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.IsStationary);
  EXPECT_FALSE(aResult.IsRoot);
  EXPECT_EQ(aResult.Rank, size_t{0});
  EXPECT_GT(aResult.ResidualNorm.value(), 100.0);
  ASSERT_TRUE(aResult.Jacobian.has_value());
  EXPECT_EQ(aResult.Jacobian->LowerCol(), 0);
}

TEST(MathSys_LM_Test, NonFiniteResidualIsNumericalError)
{
  NonFiniteResidual           aFunc;
  MathUtils_Vector            aStart(1, 2, 0.0);
  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart);
  EXPECT_EQ(aResult.Status, MathUtils::Status::NumericalError);
  EXPECT_FALSE(aResult.IsDone());
}

TEST(MathSys_LM_Test, NonFiniteConfigIsInvalidInput)
{
  LinearSystem2D    aFunc;
  MathUtils_Vector  aStart(1, 2, 0.0);
  MathSys::LMConfig aConfigs[11];
  constexpr double  aNaN        = std::numeric_limits<double>::quiet_NaN();
  aConfigs[0].Tolerance         = aNaN;
  aConfigs[1].XTolerance        = aNaN;
  aConfigs[2].FTolerance        = aNaN;
  aConfigs[3].RelativeTolerance = aNaN;
  aConfigs[4].StepMin           = aNaN;
  aConfigs[5].LambdaInit        = aNaN;
  aConfigs[6].LambdaIncrease    = aNaN;
  aConfigs[7].LambdaDecrease    = aNaN;
  aConfigs[8].LambdaMax         = aNaN;
  aConfigs[9].LambdaMin         = aNaN;
  aConfigs[10].RankTolerance    = aNaN;

  for (const MathSys::LMConfig& aConfig : aConfigs)
  {
    const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);
    EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
  }
}

TEST(MathSys_LM_Test, ReversedLambdaBoundsAreInvalidInput)
{
  LinearSystem2D    aFunc;
  MathUtils_Vector  aStart(1, 2, 0.0);
  MathSys::LMConfig aConfig;
  aConfig.LambdaMin  = 3.0;
  aConfig.LambdaInit = 1.0;
  aConfig.LambdaMax  = 2.0;

  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);
  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
}

TEST(MathSys_LM_Test, RelativeToleranceParticipatesInResidualConvergence)
{
  LinearSystem2D    aFunc;
  MathUtils_Vector  aStart(1, 2, 0.0);
  MathSys::LMConfig aConfig;
  aConfig.MaxIterations     = 1;
  aConfig.FTolerance        = 1.0e-15;
  aConfig.XTolerance        = 1.0e-15;
  aConfig.RelativeTolerance = 1.0e-2;

  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.IsRoot);
  EXPECT_EQ(aResult.NbIterations, 1u);
}

TEST(MathSys_LM_Test, StepMinParticipatesInStagnationDetection)
{
  LinearSystem2D    aFunc;
  MathUtils_Vector  aStart(1, 2, 0.0);
  MathSys::LMConfig aConfig;
  aConfig.MaxIterations     = 1;
  aConfig.Tolerance         = 1.0e-15;
  aConfig.XTolerance        = 1.0e-15;
  aConfig.FTolerance        = 1.0e-15;
  aConfig.RelativeTolerance = 0.0;

  const MathSys::SystemResult aDefaultStep = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);
  EXPECT_EQ(aDefaultStep.Status, MathUtils::Status::MaxIterations);

  aConfig.StepMin                          = 10.0;
  const MathSys::SystemResult aMinimumStep = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);
  EXPECT_EQ(aMinimumStep.Status, MathUtils::Status::NotConverged);
}

TEST(MathSys_LM_Test, TinyAcceptedStepWithLargeResidualIsNotConverged)
{
  ScalarResidual    aFunc;
  MathUtils_Vector  aStart(1, 1, 0.0);
  MathSys::LMConfig aConfig;
  aConfig.LambdaInit = 1.0e12;
  aConfig.XTolerance = 1.0e-10;
  aConfig.FTolerance = 1.0e-12;

  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart, aConfig);
  EXPECT_EQ(aResult.Status, MathUtils::Status::NotConverged);
  EXPECT_FALSE(aResult.IsRoot);
  EXPECT_GT(aResult.ResidualNorm.value(), 0.5);
}

TEST(MathSys_LM_Test, LinearizedSolveUsesRankTolerance)
{
  MathUtils_Matrix aMatrix(2, 2, 0.0);
  aMatrix.ChangeAt(0, 0) = 1.0;
  aMatrix.ChangeAt(0, 1) = 1.0;
  aMatrix.ChangeAt(1, 1) = 1.0e-8;
  MathUtils_Vector aRhs(1, 2, 0.0);
  aRhs.ChangeAt(0) = 1.0;
  aRhs.ChangeAt(1) = 0.0;

  const MathSys::Utils::LinearStep aStep = MathSys::Utils::SolveLinearized(aMatrix, aRhs, 1.0e-6);
  ASSERT_TRUE(aStep.Solution.has_value());
  EXPECT_EQ(aStep.Rank, 1u);
}

TEST(MathSys_LM_Test, CallbackFalseIsCallbackError)
{
  CallbackFailure             aFunc;
  MathUtils_Vector            aStart(1, 1, 0.0);
  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart);
  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
  EXPECT_FALSE(aResult.ResidualNorm.has_value());
}

TEST(MathSys_LM_Test, DerivativeCallbackFalseIsCallbackError)
{
  DerivativeCallbackFailure   aFunc;
  MathUtils_Vector            aStart(1, 1, 0.0);
  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart);
  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
}

TEST(MathSys_LM_Test, BoundsMayUseDifferentLowerIndices)
{
  LinearSystem2D              aFunc;
  MathUtils_Vector            aStart(4, 5, 0.0);
  MathUtils_Vector            aLower(-3, -2, -10.0);
  MathUtils_Vector            anUpper(8, 9, 10.0);
  const MathSys::SystemResult aResult =
    MathSys::LevenbergMarquardtBounded(aFunc, aStart, aLower, anUpper);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//==================================================================================================

TEST(MathSys_LM_Test, TrialOutsideOfDomainShortensStep)
{
  // Full Gauss-Newton step from x = 3 leads to a negative x.
  struct LogFunction
  {
    int NbVariables() const { return 1; }

    int NbEquations() const { return 1; }

    bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
    {
      if (theX.At(0) <= 0.0)
      {
        return false;
      }
      theF.ChangeAt(0) = std::log(theX.At(0));
      return true;
    }

    bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theJ)
    {
      theJ.ChangeAt(0, 0) = 1.0 / theX.At(0);
      return true;
    }
  } aFunc;

  const MathUtils_Vector aStart(size_t{1}, 3.0);

  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
}

//==================================================================================================

TEST(MathSys_LM_Test, DampingWhichVanishesKeepsLeastNormStep)
{
  // Only sum of variables is determined, and damping is too small to separate them.
  struct SumFunction
  {
    int NbVariables() const { return 2; }

    int NbEquations() const { return 1; }

    bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
    {
      theF.ChangeAt(0) = theX.At(0) + theX.At(1) - 2.0;
      return true;
    }

    bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix& theJ)
    {
      theJ.ChangeAt(0, 0) = 1.0;
      theJ.ChangeAt(0, 1) = 1.0;
      return true;
    }
  } aFunc;

  MathSys::LMConfig aConfig;
  aConfig.LambdaInit = 1.0e-40;
  aConfig.LambdaMin  = 1.0e-40;

  const MathSys::SystemResult aResult =
    MathSys::LevenbergMarquardt(aFunc, MathUtils_Vector(size_t{2}, 0.0), aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-12);
}

//==================================================================================================

TEST(MathSys_LM_Test, Rank_NotRequired_IsNotSet)
{
  LinearSystem2D              aFunc;
  const MathUtils_Vector      aStart(size_t{2}, 0.0);
  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_FALSE(aResult.Rank.has_value());
}

//==================================================================================================

TEST(MathSys_LM_Test, RejectedStep_LastCallIsAtSolution)
{
  // Residual is larger at every point but start, so that every step is rejected.
  struct PointFunction
  {
    double LastX = 0.0;

    int NbVariables() const { return 1; }

    int NbEquations() const { return 1; }

    bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
    {
      LastX            = theX.At(0);
      theF.ChangeAt(0) = theX.At(0) == 1.0 ? 1.0 : 2.0;
      return true;
    }

    bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theJ)
    {
      LastX               = theX.At(0);
      theJ.ChangeAt(0, 0) = 1.0;
      return true;
    }
  } aFunc;

  const MathUtils_Vector      aStart(size_t{1}, 1.0);
  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunc, aStart);
  EXPECT_FALSE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_EQ(aResult.Solution->At(0), 1.0);
  EXPECT_EQ(aFunc.LastX, 1.0);
}

//==================================================================================================

TEST(MathSys_LM_Test, SlowDampingIncrease_ReachesLambdaMax)
{
  // First steps leave domain until damping is large enough.
  struct ScaledLogFunction
  {
    int NbVariables() const { return 1; }

    int NbEquations() const { return 1; }

    bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
    {
      if (theX.At(0) <= 0.0)
      {
        return false;
      }
      theF.ChangeAt(0) = 1000.0 * std::log(theX.At(0) / 1.0e-3);
      return true;
    }

    bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theJ)
    {
      theJ.ChangeAt(0, 0) = 1000.0 / theX.At(0);
      return true;
    }
  } aFunc;

  MathSys::LMConfig aConfig;
  aConfig.LambdaIncrease = 1.1;

  const MathSys::SystemResult aResult =
    MathSys::LevenbergMarquardt(aFunc, MathUtils_Vector(size_t{1}, 1.0), aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0e-3, 1.0e-10);
}

//==================================================================================================

TEST(MathSys_LM_Test, BoundedContinuationPreservesTrajectoryAcrossIterationYields)
{
  RosenbrockResidual function;
  MathUtils_Vector   start(size_t(2));
  start.ChangeAt(0) = -1.2;
  start.ChangeAt(1) = 1.0;
  const MathUtils_Vector lower(size_t(2), -10.0), upper(size_t(2), 10.0);
  MathSys::LMConfig      fullConfig;
  fullConfig.MaxIterations     = 200;
  fullConfig.Tolerance         = 1e-12;
  fullConfig.FTolerance        = 1e-10;
  fullConfig.RelativeTolerance = 0.0;
  const MathSys::SystemResult full =
    MathSys::LevenbergMarquardtBounded(function, start, lower, upper, fullConfig);
  ASSERT_TRUE(full.IsRoot);
  MathSys::LMContinuation continuation;
  MathSys::LMConfig       sliceConfig = fullConfig;
  sliceConfig.MaxIterations           = 1;
  MathUtils_Vector      position      = start;
  MathSys::SystemResult sliced;
  size_t                slicedIterations = 0;
  for (uint32_t i = 0; i < fullConfig.MaxIterations; ++i)
  {
    sliced = MathSys::LevenbergMarquardtAdvance(function,
                                                position,
                                                lower,
                                                upper,
                                                continuation,
                                                sliceConfig);
    ASSERT_TRUE(sliced.Solution.has_value());
    position = *sliced.Solution;
    slicedIterations += sliced.NbIterations;
    if (sliced.Status != MathUtils::Status::MaxIterations)
    {
      break;
    }
  }
  ASSERT_TRUE(sliced.IsRoot);
  EXPECT_EQ(slicedIterations, full.NbIterations);
  EXPECT_NEAR(position.At(0), full.Solution->At(0), 1e-12);
  EXPECT_NEAR(position.At(1), full.Solution->At(1), 1e-12);
}

//==================================================================================================

TEST(MathSys_LM_Test, RelativeGradientDoesNotStopAtSmallIndependentColumn)
{
  ScaledLinearResidual aFunction;
  MathUtils_Vector     aStart(static_cast<size_t>(2), 0.0);
  aStart.ChangeAt(1) = 2.0;
  MathSys::LMConfig aConfig;
  aConfig.IsRankRequired                 = true;
  aConfig.Tolerance                      = 1.0e-8;
  aConfig.FTolerance                     = 1.0e-12;
  aConfig.XTolerance                     = 1.0e-12;
  const MathSys::SystemResult anAbsolute = MathSys::LevenbergMarquardt(aFunction, aStart, aConfig);
  EXPECT_TRUE(anAbsolute.IsStationary);
  EXPECT_FALSE(anAbsolute.IsRoot);
  aConfig.UseRelativeGradient           = true;
  const MathSys::SystemResult aRelative = MathSys::LevenbergMarquardt(aFunction, aStart, aConfig);
  ASSERT_TRUE(aRelative.IsRoot);
  ASSERT_TRUE(aRelative.Solution.has_value());
  EXPECT_EQ(aRelative.Rank, 2u);
  EXPECT_NEAR(aRelative.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_DOUBLE_EQ(aRelative.Solution->At(1), 2.0);
  EXPECT_LE(aRelative.ResidualNorm, aConfig.FTolerance);
}

//==================================================================================================

TEST(MathSys_LM_Test, RelativeGradientRetainsStationaryNonRootDiagnosis)
{
  StationaryNonRoot aFunction;
  MathUtils_Vector  aStart(static_cast<size_t>(2), 0.0);
  MathSys::LMConfig aConfig;
  aConfig.UseRelativeGradient         = true;
  aConfig.IsRankRequired              = true;
  const MathSys::SystemResult aResult = MathSys::LevenbergMarquardt(aFunction, aStart, aConfig);
  EXPECT_TRUE(aResult.IsStationary);
  EXPECT_FALSE(aResult.IsRoot);
  EXPECT_EQ(aResult.Rank, 0u);
}
