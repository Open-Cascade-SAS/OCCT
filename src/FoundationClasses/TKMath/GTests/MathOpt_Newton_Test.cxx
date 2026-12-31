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

#include <MathOpt_Newton.hxx>
#include <MathOpt_BFGS.hxx>
#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>

#include "MathTest_Functions.hxx"

#include <cmath>
#include <limits>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-6;

// ============================================================================
// Test functions (with Hessian)
// ============================================================================

//! Quadratic function: f(x,y) = (x-1)^2 + (y-2)^2
//! Minimum at (1, 2) with f = 0
struct QuadraticFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aDx = theX.At(0) - 1.0;
    const double aDy = theX.At(1) - 2.0;
    theF             = aDx * aDx + aDy * aDy;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
  {
    theGrad.ChangeAt(0) = 2.0 * (theX.At(0) - 1.0);
    theGrad.ChangeAt(1) = 2.0 * (theX.At(1) - 2.0);
    return true;
  }

  bool Hessian(const MathUtils_Vector& /*theX*/, MathUtils_Matrix& theHess)
  {
    theHess.ChangeAt(0, 0) = 2.0;
    theHess.ChangeAt(0, 1) = 0.0;
    theHess.ChangeAt(1, 0) = 0.0;
    theHess.ChangeAt(1, 1) = 2.0;
    return true;
  }
};

//! MathTest::Rosenbrock with its Hessian.
struct RosenbrockWithHessian : MathTest::Rosenbrock
{
  bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHess)
  {
    const double aX        = theX.At(0);
    const double aY        = theX.At(1);
    theHess.ChangeAt(0, 0) = 1200.0 * aX * aX - 400.0 * aY + 2.0;
    theHess.ChangeAt(0, 1) = -400.0 * aX;
    theHess.ChangeAt(1, 0) = -400.0 * aX;
    theHess.ChangeAt(1, 1) = 200.0;
    return true;
  }
};

//! MathTest::Booth with its Hessian.
struct BoothWithHessian : MathTest::Booth
{
  bool Hessian(const MathUtils_Vector& /*theX*/, MathUtils_Matrix& theHess)
  {
    theHess.ChangeAt(0, 0) = 10.0; // 2 + 8
    theHess.ChangeAt(0, 1) = 8.0;  // 4 + 4
    theHess.ChangeAt(1, 0) = 8.0;
    theHess.ChangeAt(1, 1) = 10.0; // 8 + 2
    return true;
  }
};

//! MathTest::Sphere with its Hessian.
struct SphereWithHessian : MathTest::Sphere
{
  bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHess)
  {
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      for (size_t j = 0; j < theX.Size(); ++j)
      {
        theHess.ChangeAt(i, j) = (i == j) ? 2.0 : 0.0;
      }
    }
    return true;
  }
};

//! Coupled quadratic whose constrained minimum has an active lower bound.
struct BoundsCheckingQuadratic
{
  bool IsOutside(const MathUtils_Vector& theX)
  {
    const bool isOutside =
      theX.At(0) < 0.0 || theX.At(0) > 1.0 || theX.At(1) < 0.0 || theX.At(1) > 1.0;
    NbOutsideCalls += isOutside ? 1 : 0;
    return isOutside;
  }

  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    if (IsOutside(theX))
    {
      return false;
    }
    const double aX = theX.At(0);
    const double aY = theX.At(1);
    theF            = aX * aX - aX * aY + aY * aY + 2.0 * aX;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
  {
    if (IsOutside(theX))
    {
      return false;
    }
    theGrad.ChangeAt(0) = 2.0 * theX.At(0) - theX.At(1) + 2.0;
    theGrad.ChangeAt(1) = 2.0 * theX.At(1) - theX.At(0);
    return true;
  }

  bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHess)
  {
    if (IsOutside(theX))
    {
      return false;
    }
    theHess.ChangeAt(0, 0) = 2.0;
    theHess.ChangeAt(0, 1) = -1.0;
    theHess.ChangeAt(1, 0) = -1.0;
    theHess.ChangeAt(1, 1) = 2.0;
    return true;
  }

  int NbOutsideCalls = 0;
};

struct NewtonLineSearchCallbackFailure
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    if (++NbValueCalls > 1)
    {
      return false;
    }
    theF = theX.At(0) * theX.At(0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = 2.0 * theX.At(0);
    return true;
  }

  bool Hessian(const MathUtils_Vector&, MathUtils_Matrix& theHessian)
  {
    theHessian.ChangeAt(0, 0) = 2.0;
    return true;
  }

  int NbValueCalls = 0;
};

struct HessianCallbackFailure
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = theX.At(0) * theX.At(0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = 2.0 * theX.At(0);
    return true;
  }

  bool Hessian(const MathUtils_Vector&, MathUtils_Matrix&) { return false; }
};

//! ((4.e4 * x)^2 + (y - 50)^2) / 2: curvatures differ by 1.6e9. Minimum at (0, 50).
struct LengthAndParameterFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aLength = 4.0e4 * theX.At(0);
    const double aShift  = theX.At(1) - 50.0;
    theF                 = 0.5 * (aLength * aLength + aShift * aShift);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
  {
    theGrad.ChangeAt(0) = 1.6e9 * theX.At(0);
    theGrad.ChangeAt(1) = theX.At(1) - 50.0;
    return true;
  }

  bool Hessian(const MathUtils_Vector& /*theX*/, MathUtils_Matrix& theHess)
  {
    theHess.ChangeAt(0, 0) = 1.6e9;
    theHess.ChangeAt(0, 1) = 0.0;
    theHess.ChangeAt(1, 0) = 0.0;
    theHess.ChangeAt(1, 1) = 1.0;
    return true;
  }
};

//! cosh(x - 1), minimum at 1.
struct HyperbolicCosineFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = std::cosh(theX.At(0) - 1.0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
  {
    theGrad.ChangeAt(0) = std::sinh(theX.At(0) - 1.0);
    return true;
  }

  bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHess)
  {
    theHess.ChangeAt(0, 0) = std::cosh(theX.At(0) - 1.0);
    return true;
  }
};

//! Offset + (x - 1)^2, with Noise added next to minimum to imitate a rounding error.
struct FlatValueFunc
{
  double Offset = 0.0;
  double Noise  = 0.0;

  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aShift = theX.At(0) - 1.0;
    theF                = Offset + aShift * aShift + (std::abs(aShift) < 1.0e-12 ? Noise : 0.0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
  {
    theGrad.ChangeAt(0) = 2.0 * (theX.At(0) - 1.0);
    return true;
  }

  bool Hessian(const MathUtils_Vector& /*theX*/, MathUtils_Matrix& theHess)
  {
    theHess.ChangeAt(0, 0) = 2.0;
    return true;
  }
};

//! x^2 - y^2, whose combined Values() fails away from line y = 0.
struct SaddleWithoutDerivativesFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = theX.At(0) * theX.At(0) - theX.At(1) * theX.At(1);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
  {
    theGrad.ChangeAt(0) = 2.0 * theX.At(0);
    theGrad.ChangeAt(1) = -2.0 * theX.At(1);
    return true;
  }

  bool Values(const MathUtils_Vector& theX,
              double&                 theF,
              MathUtils_Vector&       theGrad,
              MathUtils_Matrix&       theHess)
  {
    if (std::abs(theX.At(1)) > 1.0e-3 || !Value(theX, theF))
    {
      return false;
    }
    theGrad.ChangeAt(0)    = 2.0 * theX.At(0);
    theGrad.ChangeAt(1)    = -2.0 * theX.At(1);
    theHess.ChangeAt(0, 0) = 2.0;
    theHess.ChangeAt(0, 1) = 0.0;
    theHess.ChangeAt(1, 0) = 0.0;
    theHess.ChangeAt(1, 1) = -2.0;
    return true;
  }

  bool Hessian(const MathUtils_Vector& /*theX*/, MathUtils_Matrix& theHess)
  {
    theHess.ChangeAt(0, 0) = 2.0;
    theHess.ChangeAt(0, 1) = 0.0;
    theHess.ChangeAt(1, 0) = 0.0;
    theHess.ChangeAt(1, 1) = -2.0;
    return true;
  }
};

} // namespace

// ============================================================================
// Basic Newton minimization tests
// ============================================================================

TEST(MathOpt_NewtonTest, Quadratic)
{
  QuadraticFunc aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-10;

  auto aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);

  // Newton should converge in very few iterations for quadratic
  EXPECT_LE(aResult.NbIterations, 5);
}

TEST(MathOpt_NewtonTest, Booth)
{
  BoothWithHessian aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-10;

  auto aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_NewtonTest, Rosenbrock)
{
  RosenbrockWithHessian aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 0.5; // Start closer to solution for Newton
  aStart.ChangeAt(1) = 0.5;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-8;

  auto aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-3);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-4);
}

TEST(MathOpt_NewtonTest, Sphere3D)
{
  SphereWithHessian aFunc;

  MathUtils_Vector aStart(3);
  aStart.ChangeAt(0) = 3.0;
  aStart.ChangeAt(1) = -2.0;
  aStart.ChangeAt(2) = 4.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-10;

  auto aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 0; i < aResult.Solution->Size(); ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(i), 0.0, THE_TOLERANCE);
  }
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);

  // Newton should converge in very few iterations for quadratic
  EXPECT_LE(aResult.NbIterations, 5);
}

// ============================================================================
// Larger iteration limits
// ============================================================================

TEST(MathOpt_NewtonTest, QuadraticFromFarStart_Converges)
{
  QuadraticFunc aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-10;

  auto aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_NewtonTest, RegularizedRosenbrock_Converges)
{
  RosenbrockWithHessian aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = -1.0;
  aStart.ChangeAt(1) = 1.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations  = 200;
  aConfig.Tolerance      = 1.0e-6;
  aConfig.Regularization = 1.0e-4; // Higher regularization for Rosenbrock from far start

  auto aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-3);
}

// ============================================================================
// Numerical Hessian tests
// ============================================================================

TEST(MathOpt_NewtonTest, NumericalHessian_Quadratic)
{
  // Function with gradient only
  struct QuadraticGradOnly
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      const double aDx = theX.At(0) - 1.0;
      const double aDy = theX.At(1) - 2.0;
      theF             = aDx * aDx + aDy * aDy;
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
    {
      theGrad.ChangeAt(0) = 2.0 * (theX.At(0) - 1.0);
      theGrad.ChangeAt(1) = 2.0 * (theX.At(1) - 2.0);
      return true;
    }
  };

  QuadraticGradOnly aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-8;

  auto aResult = MathOpt::NewtonNumericalHessian(aFunc, aStart, 1.0e-6, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-4);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6);
}

TEST(MathOpt_NewtonTest, FullNumerical_Quadratic)
{
  // Function with value only
  struct QuadraticValueOnly
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      const double aDx = theX.At(0) - 1.0;
      const double aDy = theX.At(1) - 2.0;
      theF             = aDx * aDx + aDy * aDy;
      return true;
    }
  };

  QuadraticValueOnly aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::NewtonNumerical(aFunc, aStart, 1.0e-8, 1.0e-6, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-3);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-4);
}

TEST(MathOpt_NewtonTest, BoundedCallbacksStayInsideBounds)
{
  MathUtils_Vector aStart(size_t{2}, 0.5);
  MathUtils_Vector aLower(size_t{2}, 0.0);
  MathUtils_Vector anUpper(size_t{2}, 1.0);

  BoundsCheckingQuadratic aNewtonFunc;
  MathOpt::NewtonConfig   aNewtonConfig;
  aNewtonConfig.MaxIterations = 10;
  const MathUtils::VectorResult aNewtonResult =
    MathOpt::NewtonBounded(aNewtonFunc, aStart, aLower, anUpper, aNewtonConfig);

  ASSERT_TRUE(aNewtonResult.IsDone());
  ASSERT_TRUE(aNewtonResult.Solution.has_value());
  ASSERT_TRUE(aNewtonResult.Value.has_value());
  EXPECT_NEAR(aNewtonResult.Solution->At(0), 0.0, 1.0e-10);
  EXPECT_NEAR(aNewtonResult.Solution->At(1), 0.0, 1.0e-10);
  EXPECT_NEAR(*aNewtonResult.Value, 0.0, 1.0e-12);
  EXPECT_EQ(aNewtonFunc.NbOutsideCalls, 0);

  BoundsCheckingQuadratic aBFGSFunc;
  MathOpt::BFGSConfig     aBFGSConfig;
  aBFGSConfig.MaxIterations = 10;
  const MathUtils::VectorResult aBFGSResult =
    MathOpt::BFGSBounded(aBFGSFunc, aStart, aLower, anUpper, aBFGSConfig);

  ASSERT_TRUE(aBFGSResult.IsDone());
  ASSERT_TRUE(aBFGSResult.Solution.has_value());
  ASSERT_TRUE(aBFGSResult.Value.has_value());
  EXPECT_NEAR(aBFGSResult.Solution->At(0), 0.0, 1.0e-10);
  EXPECT_NEAR(aBFGSResult.Solution->At(1), 0.0, 1.0e-10);
  EXPECT_NEAR(*aBFGSResult.Value, 0.0, 1.0e-12);
  EXPECT_EQ(aBFGSFunc.NbOutsideCalls, 0);
}

TEST(MathOpt_NewtonStatusTest, LineSearchCallbackErrorIsPreserved)
{
  MathUtils_Vector aStart(size_t{1}, 1.0);

  NewtonLineSearchCallbackFailure aNewtonFunc;
  EXPECT_EQ(MathOpt::Newton(aNewtonFunc, aStart).Status, MathUtils::Status::CallbackError);

  MathUtils_Vector                aLower(size_t{1}, -2.0);
  MathUtils_Vector                anUpper(size_t{1}, 2.0);
  NewtonLineSearchCallbackFailure aBoundedFunc;
  EXPECT_EQ(MathOpt::NewtonBounded(aBoundedFunc, aStart, aLower, anUpper).Status,
            MathUtils::Status::CallbackError);
}

TEST(MathOpt_NewtonStatusTest, HessianCallbackFailureIsCallbackError)
{
  HessianCallbackFailure aFunc;
  MathUtils_Vector       aStart(size_t{1}, 1.0);

  EXPECT_EQ(MathOpt::Newton(aFunc, aStart).Status, MathUtils::Status::CallbackError);
}

// ============================================================================
// Comparison with BFGS
// ============================================================================

TEST(MathOpt_NewtonTest, CompareWithBFGS)
{
  QuadraticFunc aQuadFunc;

  // Function that works with both Newton and BFGS
  struct QuadraticNoBFGS
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      const double aDx = theX.At(0) - 1.0;
      const double aDy = theX.At(1) - 2.0;
      theF             = aDx * aDx + aDy * aDy;
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
    {
      theGrad.ChangeAt(0) = 2.0 * (theX.At(0) - 1.0);
      theGrad.ChangeAt(1) = 2.0 * (theX.At(1) - 2.0);
      return true;
    }
  };

  QuadraticNoBFGS aBFGSFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::BFGSConfig aBFGSConfig;
  aBFGSConfig.MaxIterations = 100;
  aBFGSConfig.XTolerance    = 1.0e-10;
  aBFGSConfig.FTolerance    = 1.0e-12;

  MathOpt::NewtonConfig aNewtonConfig;
  aNewtonConfig.MaxIterations = 50;
  aNewtonConfig.Tolerance     = 1.0e-10;

  auto aNewtonResult = MathOpt::Newton(aQuadFunc, aStart, aNewtonConfig);
  auto aBFGSResult   = MathOpt::BFGS(aBFGSFunc, aStart, aBFGSConfig);

  ASSERT_TRUE(aNewtonResult.IsDone());
  ASSERT_TRUE(aBFGSResult.IsDone());

  // Both should find the same minimum
  EXPECT_NEAR(*aNewtonResult.Value, *aBFGSResult.Value, THE_TOLERANCE);

  // Newton should use fewer iterations for quadratic functions
  EXPECT_LE(aNewtonResult.NbIterations, aBFGSResult.NbIterations);
}

// ============================================================================
// Convergence rate test
// ============================================================================

TEST(MathOpt_NewtonTest, QuadraticConvergence)
{
  QuadraticFunc aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 100.0;
  aStart.ChangeAt(1) = 100.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations = 10;
  aConfig.Tolerance     = 1.0e-12;

  auto aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  // Pure Newton should converge in exactly 1 iteration for a quadratic
  // (or 2 with line search)
  EXPECT_LE(aResult.NbIterations, 2);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
}

namespace
{
struct MathOpt_TestScaledQuartic
{
  double Scale; //!< Objective scale.

  bool Value(const MathUtils_Vector& theX, double& theValue);

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient);

  bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHessian);
};

//==================================================================================================

bool MathOpt_TestScaledQuartic::Value(const MathUtils_Vector& theX, double& theValue)
{
  const double aResidual = theX.At(0) * theX.At(0) - 2.0;
  theValue               = Scale * aResidual * aResidual;
  return true;
}

//==================================================================================================

bool MathOpt_TestScaledQuartic::Gradient(const MathUtils_Vector& theX,
                                         MathUtils_Vector&       theGradient)
{
  const double aX         = theX.At(0);
  theGradient.ChangeAt(0) = Scale * (4.0 * aX * (aX * aX - 2.0));
  return true;
}

//==================================================================================================

bool MathOpt_TestScaledQuartic::Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHessian)
{
  theHessian.ChangeAt(0, 0) = Scale * (12.0 * theX.At(0) * theX.At(0) - 8.0);
  return true;
}
} // namespace

TEST(MathOpt_NewtonTest, ObjectiveScaleDoesNotChangeConvergence)
{
  const MathUtils_Vector aStart(size_t{1}, 1.0);
  const MathUtils_Vector aLower(size_t{1}, 0.5), anUpper(size_t{1}, 2.0);
  for (const double aScale : {1.e-200, 1.e-16, 1.0, 1.e16, 1.e200})
  {
    for (const bool isBounded : {false, true})
    {
      SCOPED_TRACE(aScale);
      SCOPED_TRACE(isBounded);
      MathOpt_TestScaledQuartic   aFunction{aScale};
      const MathOpt::VectorResult aResult =
        isBounded ? MathOpt::NewtonBounded(aFunction, aStart, aLower, anUpper)
                  : MathOpt::Newton(aFunction, aStart);
      ASSERT_TRUE(aResult.IsDone());
      ASSERT_TRUE(aResult.Solution);
      EXPECT_NEAR(aResult.Solution->At(0), std::sqrt(2.0), 1.e-9);
      EXPECT_GT(aResult.NbIterations, 0u);
    }
  }
}

TEST(MathOpt_NewtonTest, SmallLinearObjectiveReachesActiveBound)
{
  struct Linear
  {
    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      theValue = -1.e-200 * theX.At(0);
      return true;
    }

    bool Gradient(const MathUtils_Vector&, MathUtils_Vector& theGradient)
    {
      theGradient.ChangeAt(0) = -1.e-200;
      return true;
    }

    bool Hessian(const MathUtils_Vector&, MathUtils_Matrix& theHessian)
    {
      theHessian.ChangeAt(0, 0) = 0.0;
      return true;
    }
  } aFunction;

  const MathUtils_Vector      aStart(size_t{1}, 0.5);
  const MathUtils_Vector      aLower(size_t{1}, 0.0), anUpper(size_t{1}, 1.0);
  const MathOpt::VectorResult aResult = MathOpt::NewtonBounded(aFunction, aStart, aLower, anUpper);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_DOUBLE_EQ(aResult.Solution->At(0), 1.0);
}

TEST(MathOpt_NewtonTest, IndefiniteHessianRegularizationIsScaleIndependent)
{
  const MathUtils_Vector aStart(size_t{1}, 0.1);
  const MathUtils_Vector aLower(size_t{1}, 0.0), anUpper(size_t{1}, 2.0);
  for (const double aScale : {1.e-200, 1.0, 1.e200})
  {
    for (const bool isBounded : {false, true})
    {
      SCOPED_TRACE(aScale);
      SCOPED_TRACE(isBounded);
      MathOpt_TestScaledQuartic   aFunction{aScale};
      const MathOpt::VectorResult aResult =
        isBounded ? MathOpt::NewtonBounded(aFunction, aStart, aLower, anUpper)
                  : MathOpt::Newton(aFunction, aStart);
      ASSERT_TRUE(aResult.IsDone());
      EXPECT_NEAR(aResult.Solution->At(0), std::sqrt(2.0), 1.e-8);
    }
  }
}

TEST(MathOpt_NewtonTest, CoupledHessianIsScaleIndependent)
{
  struct ScaledBooth : BoothWithHessian
  {
    double Scale = 1.0;

    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      BoothWithHessian::Value(theX, theValue);
      theValue *= Scale;
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
    {
      BoothWithHessian::Gradient(theX, theGradient);
      for (size_t i = 0; i < 2; ++i)
        theGradient.ChangeAt(i) *= Scale;
      return true;
    }

    bool Values(const MathUtils_Vector& theX, double& theValue, MathUtils_Vector& theGradient)
    {
      return Value(theX, theValue) && Gradient(theX, theGradient);
    }

    bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHessian)
    {
      BoothWithHessian::Hessian(theX, theHessian);
      for (size_t i = 0; i < 2; ++i)
        for (size_t j = 0; j < 2; ++j)
          theHessian.ChangeAt(i, j) *= Scale;
      return true;
    }
  } aFunction;

  const MathUtils_Vector aStart(size_t{2}, 0.0);
  const MathUtils_Vector aLower(size_t{2}, -5.0), anUpper(size_t{2}, 5.0);
  for (const double aScale : {1.e-200, 1.0, 1.e200})
  {
    for (const bool isBounded : {false, true})
    {
      SCOPED_TRACE(aScale);
      SCOPED_TRACE(isBounded);
      aFunction.Scale = aScale;
      const MathOpt::VectorResult aResult =
        isBounded ? MathOpt::NewtonBounded(aFunction, aStart, aLower, anUpper)
                  : MathOpt::Newton(aFunction, aStart);
      ASSERT_TRUE(aResult.IsDone());
      EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.e-8);
      EXPECT_NEAR(aResult.Solution->At(1), 3.0, 1.e-8);
    }
  }
}

TEST(MathOpt_NewtonTest, BoundedAcceptedPointIsNotEvaluatedTwice)
{
  struct CountedQuadratic : QuadraticFunc
  {
    size_t Calls = 0;

    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      ++Calls;
      return QuadraticFunc::Value(theX, theValue);
    }
  } aFunction;

  const MathUtils_Vector      aStart(size_t{2}, 0.0);
  const MathUtils_Vector      aLower(size_t{2}, -5.0), anUpper(size_t{2}, 5.0);
  const MathOpt::VectorResult aResult = MathOpt::NewtonBounded(aFunction, aStart, aLower, anUpper);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbIterations, 1u);
  EXPECT_EQ(aFunction.Calls, size_t{2});
}

TEST(MathOpt_NewtonTest, NumericalDerivativesRetainObjectiveScaleHandling)
{
  const MathUtils_Vector      aStart(size_t{1}, 1.0);
  const MathOpt::NewtonConfig aConfig(1.e-6);
  for (const double aScale : {1.e-100, 1.0, 1.e100})
  {
    SCOPED_TRACE(aScale);
    MathOpt_TestScaledQuartic   aFunction{aScale};
    const MathOpt::VectorResult aHessianResult =
      MathOpt::NewtonNumericalHessian(aFunction, aStart, 1.e-6, aConfig);
    ASSERT_TRUE(aHessianResult.IsDone());
    EXPECT_NEAR(aHessianResult.Solution->At(0), std::sqrt(2.0), 1.e-6);
    const MathOpt::VectorResult aNumericalResult =
      MathOpt::NewtonNumerical(aFunction, aStart, 1.e-8, 1.e-6, aConfig);
    ASSERT_TRUE(aNumericalResult.IsDone());
    EXPECT_NEAR(aNumericalResult.Solution->At(0), std::sqrt(2.0), 1.e-6);
  }
}

namespace
{
struct Bowl
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theF             = (aX0 - 1.0) * (aX0 - 1.0) + 2.0 * (aX1 - 2.0) * (aX1 - 2.0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theG.ChangeAt(0) = 2.0 * (aX0 - 1.0);
    theG.ChangeAt(1) = 4.0 * (aX1 - 2.0);
    return true;
  }

  bool Hessian(const MathUtils_Vector&, MathUtils_Matrix& theH)
  {
    theH.ChangeAt(0, 0) = 2.0;
    theH.ChangeAt(0, 1) = 0.0;
    theH.ChangeAt(1, 0) = 0.0;
    theH.ChangeAt(1, 1) = 4.0;
    return true;
  }
};

struct Bowl3D
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    const double aX2 = theX.At(2);
    theF =
      (aX0 - 1.0) * (aX0 - 1.0) + 2.0 * (aX1 - 2.0) * (aX1 - 2.0) + 3.0 * (aX2 - 3.0) * (aX2 - 3.0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    const double aX2 = theX.At(2);
    theG.ChangeAt(0) = 2.0 * (aX0 - 1.0);
    theG.ChangeAt(1) = 4.0 * (aX1 - 2.0);
    theG.ChangeAt(2) = 6.0 * (aX2 - 3.0);
    return true;
  }

  bool Hessian(const MathUtils_Vector&, MathUtils_Matrix& theH)
  {
    theH.ChangeAt(0, 0) = 2.0;
    theH.ChangeAt(0, 1) = 0.0;
    theH.ChangeAt(0, 2) = 0.0;
    theH.ChangeAt(1, 0) = 0.0;
    theH.ChangeAt(1, 1) = 4.0;
    theH.ChangeAt(1, 2) = 0.0;
    theH.ChangeAt(2, 0) = 0.0;
    theH.ChangeAt(2, 1) = 0.0;
    theH.ChangeAt(2, 2) = 6.0;
    return true;
  }
};

struct Saddle
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theF             = aX0 * aX0 - aX1 * aX1;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theG.ChangeAt(0) = 2.0 * aX0;
    theG.ChangeAt(1) = -2.0 * aX1;
    return true;
  }

  bool Hessian(const MathUtils_Vector&, MathUtils_Matrix& theH)
  {
    theH.ChangeAt(0, 0) = 2.0;
    theH.ChangeAt(0, 1) = 0.0;
    theH.ChangeAt(1, 0) = 0.0;
    theH.ChangeAt(1, 1) = -2.0;
    return true;
  }
};
} // namespace

//==================================================================================================

TEST(MathOpt_NewtonTest, QuadraticBowlOptimization)
{
  Bowl             aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::NewtonResult aResult =
    MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-10, 40));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
  EXPECT_GT(aResult.NbIterations, 0u);
  EXPECT_LE(aResult.NbIterations, 10u);
  ASSERT_TRUE(aResult.Gradient.has_value());
  EXPECT_NEAR(aResult.Gradient->At(0), 0.0, 1.0e-8);
  EXPECT_NEAR(aResult.Gradient->At(1), 0.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, RosenbrockFromNearStart)
{
  RosenbrockWithHessian aFunc;
  MathUtils_Vector      aStart(size_t{2});
  aStart.ChangeAt(0) = 0.8;
  aStart.ChangeAt(1) = 0.8;

  const MathOpt::NewtonResult aResult =
    MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-6, 100));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-8);
  EXPECT_LT(*aResult.Value, 1.0e-16);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, ThreeDimensionalOptimization)
{
  Bowl3D           aFunc;
  MathUtils_Vector aStart(size_t{3});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;
  aStart.ChangeAt(2) = 0.0;

  const MathOpt::NewtonResult aResult =
    MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-10, 40));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(2), 3.0, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, Bounded_MinimumInsideBox)
{
  Bowl             aFunc;
  MathUtils_Vector aLower(size_t{2});
  aLower.ChangeAt(0) = -0.5;
  aLower.ChangeAt(1) = -0.5;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 1.5;
  anUpper.ChangeAt(1) = 2.5;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::NewtonResult aResult =
    MathOpt::NewtonBounded(aFunc, aStart, aLower, anUpper, MathOpt::NewtonConfig(1.0e-10, 40));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-8);
  for (size_t i = 0; i < 2; ++i)
  {
    EXPECT_GE(aResult.Solution->At(i), aLower.At(i));
    EXPECT_LE(aResult.Solution->At(i), anUpper.At(i));
  }
}

//==================================================================================================

TEST(MathOpt_NewtonTest, LooseTolerance)
{
  Bowl             aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::NewtonResult aResult =
    MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-3, 40));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-2);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-2);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, VeryTightTolerance)
{
  Bowl             aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::NewtonResult aResult =
    MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-12, 40));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, IterationLimit)
{
  RosenbrockWithHessian aFunc;
  MathUtils_Vector      aStart(size_t{2});
  aStart.ChangeAt(0) = 0.8;
  aStart.ChangeAt(1) = 0.8;

  const MathOpt::NewtonResult aFew =
    MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-6, 2));
  EXPECT_EQ(aFew.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aFew.NbIterations, 2u);

  EXPECT_TRUE(MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-8, 200)).IsDone());
}

//==================================================================================================

TEST(MathOpt_NewtonTest, CurvatureFloor_KeepsResult)
{
  Bowl             aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;
  MathOpt::NewtonConfig aConfig(1.0e-10, 40);
  aConfig.CurvatureFloor = 1.0e-8;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, Regularization_KeepsResult)
{
  Bowl             aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;
  MathOpt::NewtonConfig aConfig(1.0e-10, 40);
  aConfig.Regularization = 1.0e-6;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, IndefiniteHessianStart_DoesNotThrow)
{
  Saddle           aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.1;
  aStart.ChangeAt(1) = 0.1;

  const auto aResult = MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-10, 40));
  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, StartingNearMinimum)
{
  Bowl             aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 1.001;
  aStart.ChangeAt(1) = 1.999;

  const MathOpt::NewtonResult aResult =
    MathOpt::Newton(aFunc, aStart, MathOpt::NewtonConfig(1.0e-12, 40));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
  EXPECT_LE(aResult.NbIterations, 5u);
}

//==================================================================================================

// Gradient at start is 19, so a relative reduction of gradient alone gives an error of about 1e-10.
TEST(MathOpt_NewtonTest, ExponentialMinimumIsReachedToRoundingLevel)
{
  struct ExponentialFunc
  {
    int NbCalls = 0;

    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      ++NbCalls;
      theF = std::exp(theX.At(0)) - theX.At(0);
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
    {
      theGrad.ChangeAt(0) = std::expm1(theX.At(0));
      return true;
    }

    bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHess)
    {
      theHess.ChangeAt(0, 0) = std::exp(theX.At(0));
      return true;
    }
  };

  ExponentialFunc  aFunc;
  MathUtils_Vector aStart(1);
  aStart.ChangeAt(0) = 3.0;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunc, aStart);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-15);
  EXPECT_LE(aFunc.NbCalls, 12);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, CurvaturesOfDifferentUnits_FewSteps)
{
  LengthAndParameterFunc aFunc;
  MathUtils_Vector       aStart(2);
  aStart.ChangeAt(0) = 1.0e-3;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunc, aStart);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LE(aResult.NbIterations, 3u);
  EXPECT_NEAR(aResult.Solution->At(1), 50.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, ConvergedByStepLength_LastStepIsTaken)
{
  HyperbolicCosineFunc  aFunc;
  MathUtils_Vector      aStart(1);
  MathOpt::NewtonConfig aConfig;
  aStart.ChangeAt(0)        = 1.1;
  aConfig.XTolerance        = 1.0e-3;
  aConfig.FTolerance        = 1.0e-3;
  aConfig.RelativeTolerance = 1.0e-20;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-14);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, ValuesDoNotResolveTheMinimum_GradientStepIsTaken)
{
  // Second function has a rounding error of its value at minimum.
  for (const FlatValueFunc& aCase :
       {FlatValueFunc{1.0e4, 0.0},
        FlatValueFunc{1.0, 8.0 * std::numeric_limits<double>::epsilon()}})
  {
    FlatValueFunc    aFunc = aCase;
    MathUtils_Vector aStart(1);
    aStart.ChangeAt(0) = 1.0 + 1.0e-9;

    const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunc, aStart);

    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-14) << aCase.Offset;
  }
}

//==================================================================================================

TEST(MathOpt_NewtonTest, DerivativesFailBesideSaddle_PointKeepsItsValue)
{
  SaddleWithoutDerivativesFunc aFunc;
  MathUtils_Vector             aStart(2);
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunc, aStart);

  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  double aValue = 0.0;
  aFunc.Value(*aResult.Solution, aValue);
  EXPECT_EQ(*aResult.Value, aValue);
}

//==================================================================================================

namespace
{
//! (e^u - u) + cosh(v) + 0.1 u v + 1.e4 with u = x / Unit and v = y / Unit, minimum at (0, 0).
//! Large constant makes differences of values inexact.
struct OffsetExponentialFunc
{
  double Unit;

  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aU = theX.At(0) / Unit;
    const double aV = theX.At(1) / Unit;
    theF            = std::exp(aU) - aU + std::cosh(aV) + 0.1 * aU * aV + 1.0e4;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
  {
    const double aU  = theX.At(0) / Unit;
    const double aV  = theX.At(1) / Unit;
    theG.ChangeAt(0) = (std::exp(aU) - 1.0 + 0.1 * aV) / Unit;
    theG.ChangeAt(1) = (std::sinh(aV) + 0.1 * aU) / Unit;
    return true;
  }
};
} // namespace

//==================================================================================================

TEST(MathOpt_NewtonTest, NumericalHessianOfLargeValues_DefaultStepConverges)
{
  OffsetExponentialFunc aFunc{10.0};
  MathUtils_Vector      aStart(2);
  aStart.ChangeAt(0) = 7.0;
  aStart.ChangeAt(1) = -9.0;

  const MathUtils::VectorResult aResult = MathOpt::NewtonNumericalHessian(aFunc, aStart);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, NumericalDerivativesOfLargeValues_DefaultStepsAreAccurate)
{
  OffsetExponentialFunc aFunc{1.0};
  MathUtils_Vector      aStart(2);
  aStart.ChangeAt(0) = 0.7;
  aStart.ChangeAt(1) = -0.9;

  const MathUtils::VectorResult aResult = MathOpt::NewtonNumerical(aFunc, aStart);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 2.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 2.0e-6);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, ZeroHessianAtMaximum_PointIsLeft)
{
  // f = x^6 - x^4 has a maximum at 0, where all derivatives up to third vanish.
  struct FlatMaximumFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      const double aX2 = theX.At(0) * theX.At(0);
      theF             = aX2 * aX2 * (aX2 - 1.0);
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
    {
      const double aX  = theX.At(0);
      theG.ChangeAt(0) = aX * aX * aX * (6.0 * aX * aX - 4.0);
      return true;
    }

    bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theH)
    {
      const double aX2    = theX.At(0) * theX.At(0);
      theH.ChangeAt(0, 0) = aX2 * (30.0 * aX2 - 12.0);
      return true;
    }
  } aFunc;

  const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunc, MathUtils_Vector(size_t{1}, 0.0));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(std::abs(aResult.Solution->At(0)), std::sqrt(2.0 / 3.0), 1.0e-6);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, FixedVariableWithSmallCurvature_FullStep)
{
  // f = 1.e-17 ((x - 1)^2 + (y + 1)^2) on [0, 10]^2: y stays on its bound.
  struct SmallQuadraticFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      const double aX = theX.At(0) - 1.0;
      const double aY = theX.At(1) + 1.0;
      theF            = 1.0e-17 * (aX * aX + aY * aY);
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
    {
      theG.ChangeAt(0) = 2.0e-17 * (theX.At(0) - 1.0);
      theG.ChangeAt(1) = 2.0e-17 * (theX.At(1) + 1.0);
      return true;
    }

    bool Hessian(const MathUtils_Vector&, MathUtils_Matrix& theH)
    {
      theH.ChangeAt(0, 0) = 2.0e-17;
      theH.ChangeAt(0, 1) = 0.0;
      theH.ChangeAt(1, 0) = 0.0;
      theH.ChangeAt(1, 1) = 2.0e-17;
      return true;
    }
  } aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 0.0;
  const MathUtils_Vector aLower(size_t{2}, 0.0);
  const MathUtils_Vector anUpper(size_t{2}, 10.0);

  const MathOpt::NewtonResult aResult = MathOpt::NewtonBounded(aFunc, aStart, aLower, anUpper);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.IsConvex);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-12);
  EXPECT_EQ(aResult.Solution->At(1), 0.0);
}

//==================================================================================================

TEST(MathOpt_NewtonTest, StartAtSaddle_RelativeToleranceUsesGradientAfterLeaving)
{
  // f = x^4 - x^2 + y^2 has a saddle point at origin.
  struct SaddleFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      const double x = theX.At(0), y = theX.At(1);
      theF = x * x * x * x - x * x + y * y;
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
    {
      const double x   = theX.At(0);
      theG.ChangeAt(0) = 4.0 * x * x * x - 2.0 * x;
      theG.ChangeAt(1) = 2.0 * theX.At(1);
      return true;
    }

    bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theH)
    {
      const double x      = theX.At(0);
      theH.ChangeAt(0, 0) = 12.0 * x * x - 2.0;
      theH.ChangeAt(0, 1) = 0.0;
      theH.ChangeAt(1, 0) = 0.0;
      theH.ChangeAt(1, 1) = 2.0;
      return true;
    }
  } aFunc;

  MathOpt::NewtonConfig aConfig;
  aConfig.RelativeTolerance = 10.0;

  const MathOpt::NewtonResult aResult =
    MathOpt::Newton(aFunc, MathUtils_Vector(size_t{2}, 0.0), aConfig);

  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbIterations, 1u);
}

namespace
{
// Two wells along x at -1 and 1, a parabola along y; not convex for |x| < 1 / sqrt(3).
struct MathOpt_TestDoubleWell
{
  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    const double aX = theX.At(0);
    const double aY = theX.At(1);
    theValue        = 0.25 * aX * aX * aX * aX - 0.5 * aX * aX + 5.0 * aY * aY;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    const double aX         = theX.At(0);
    theGradient.ChangeAt(0) = aX * aX * aX - aX;
    theGradient.ChangeAt(1) = 10.0 * theX.At(1);
    return true;
  }

  bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHessian)
  {
    theHessian.ChangeAt(0, 0) = 3.0 * theX.At(0) * theX.At(0) - 1.0;
    theHessian.ChangeAt(0, 1) = 0.0;
    theHessian.ChangeAt(1, 0) = 0.0;
    theHessian.ChangeAt(1, 1) = 10.0;
    return true;
  }
};
} // namespace

TEST(MathOpt_NewtonTest, NonConvexStart_BothStepsReachMinimum)
{
  MathOpt_TestDoubleWell aFunction;
  MathUtils_Vector       aStart(2);
  aStart.ChangeAt(0) = 0.1;
  aStart.ChangeAt(1) = 1.0;
  for (const MathOpt::NonConvexHessian aChoice :
       {MathOpt::NonConvexHessian::MirrorEigenvalues, MathOpt::NonConvexHessian::ShiftEigenvalues})
  {
    MathOpt::NewtonConfig aConfig;
    aConfig.NonConvex                   = aChoice;
    const MathOpt::NewtonResult aResult = MathOpt::Newton(aFunction, aStart, aConfig);
    ASSERT_TRUE(aResult.IsDone());
    const MathUtils_Vector& aSolution = *aResult.Solution;
    EXPECT_NEAR(aSolution.At(0), 1.0, 1.0e-6);
    EXPECT_NEAR(aSolution.At(1), 0.0, 1.0e-6);
    EXPECT_FALSE(aResult.IsConvex);
  }
}

TEST(MathOpt_NewtonTest, NonConvexStart_ShiftDampsConvexDirection)
{
  MathOpt_TestDoubleWell aFunction;
  MathUtils_Vector       aStart(2);
  aStart.ChangeAt(0) = 0.1;
  aStart.ChangeAt(1) = 1.0;

  MathOpt::NewtonConfig aConfig;
  aConfig.MaxIterations                 = 1;
  aConfig.UseLineSearch                 = false;
  const MathOpt::NewtonResult aMirrored = MathOpt::Newton(aFunction, aStart, aConfig);
  aConfig.NonConvex                     = MathOpt::NonConvexHessian::ShiftEigenvalues;
  const MathOpt::NewtonResult aShifted  = MathOpt::Newton(aFunction, aStart, aConfig);

  ASSERT_TRUE(aMirrored.Solution.has_value());
  ASSERT_TRUE(aShifted.Solution.has_value());
  // Mirrored step reaches minimum along y, shifted step stops before it.
  EXPECT_NEAR(aMirrored.Solution->At(1), 0.0, 1.0e-12);
  EXPECT_GT(aShifted.Solution->At(1), 0.1);
  EXPECT_LT(aShifted.Solution->At(1), 1.0);
}

TEST(MathOpt_NewtonTest, FailedGradientAfterTheStopHook_GivesNoGradient)
{
  struct Function
  {
    size_t NbGradients = 0; //!< Number of Gradient() calls

    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      theValue = (theX.At(0) - 1.0) * (theX.At(0) - 1.0);
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
    {
      theGradient.ChangeAt(0) = 2.0 * (theX.At(0) - 1.0);
      return ++NbGradients < 2;
    }

    bool Hessian(const MathUtils_Vector&, MathUtils_Matrix& theHessian)
    {
      theHessian.ChangeAt(0, 0) = 2.0;
      return true;
    }
  } aFunction;

  const auto                  aStop = [](const MathOpt::IterationState&) { return true; };
  const MathOpt::NewtonResult aResult =
    MathOpt::Newton(aFunction, MathUtils_Vector(size_t{1}, 5.0), MathOpt::NewtonConfig(), aStop);
  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
  EXPECT_FALSE(aResult.Gradient.has_value());
}
