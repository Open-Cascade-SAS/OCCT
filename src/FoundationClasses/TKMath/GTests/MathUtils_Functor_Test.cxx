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

#include "MathTest_Functions.hxx"

#include <MathUtils_FunctorScalar.hxx>
#include <MathUtils_FunctorVector.hxx>
#include <MathUtils_Core.hxx>
#include <MathRoot_Brent.hxx>
#include <MathRoot_Newton.hxx>
#include <MathOpt_Powell.hxx>
#include <MathOpt_BFGS.hxx>

#include <cmath>
#include <limits>

namespace
{
constexpr double THE_TOLERANCE = 1e-10;
} // namespace

//=================================================================================================
// Scalar Functor Tests
//=================================================================================================

TEST(MathUtils_Functor_Scalar, ScalarLambda_Value)
{
  auto aFunc = MathUtils::MakeScalar([](double x, double& y) {
    y = x * x - 2.0;
    return true;
  });

  double aValue = 0.0;
  EXPECT_TRUE(aFunc.Value(2.0, aValue));
  EXPECT_NEAR(aValue, 2.0, THE_TOLERANCE);

  EXPECT_TRUE(aFunc.Value(std::sqrt(2.0), aValue));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Scalar, ScalarLambdaWithDerivative_Values)
{
  auto aFunc = MathUtils::MakeScalarWithDerivative([](double x, double& y, double& dy) {
    y  = x * x - 2.0;
    dy = 2.0 * x;
    return true;
  });

  double aValue = 0.0;
  double aDeriv = 0.0;
  EXPECT_TRUE(aFunc.Values(3.0, aValue, aDeriv));
  EXPECT_NEAR(aValue, 7.0, THE_TOLERANCE);
  EXPECT_NEAR(aDeriv, 6.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Scalar, Polynomial_Value)
{
  // p(x) = 1 + 2x + 3x^2
  MathTest::Polynomial aPoly({1.0, 2.0, 3.0});

  double aValue = 0.0;
  EXPECT_TRUE(aPoly.Value(0.0, aValue));
  EXPECT_NEAR(aValue, 1.0, THE_TOLERANCE);

  EXPECT_TRUE(aPoly.Value(1.0, aValue));
  EXPECT_NEAR(aValue, 6.0, THE_TOLERANCE); // 1 + 2 + 3

  EXPECT_TRUE(aPoly.Value(2.0, aValue));
  EXPECT_NEAR(aValue, 17.0, THE_TOLERANCE); // 1 + 4 + 12
}

TEST(MathUtils_Functor_Scalar, Polynomial_Values)
{
  // p(x) = x^2 - 2, p'(x) = 2x
  MathTest::Polynomial aPoly({-2.0, 0.0, 1.0});

  double aValue = 0.0;
  double aDeriv = 0.0;
  EXPECT_TRUE(aPoly.Values(3.0, aValue, aDeriv));
  EXPECT_NEAR(aValue, 7.0, THE_TOLERANCE);
  EXPECT_NEAR(aDeriv, 6.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Scalar, Polynomial_WithRoots)
{
  // Using Brent's method with polynomial
  // p(x) = x^2 - 2, roots at +/-sqrt(2)
  MathTest::Polynomial aPoly({-2.0, 0.0, 1.0});

  auto aResult = MathRoot::Brent(aPoly, 0.0, 2.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.Root.has_value());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), 1e-9);
}

TEST(MathUtils_Functor_Scalar, Polynomial_WithNewton)
{
  // Using Newton's method with polynomial (has derivative)
  // p(x) = x^3 - 2x - 5
  MathTest::Polynomial aPoly({-5.0, -2.0, 0.0, 1.0});

  auto aResult = MathRoot::Newton(aPoly, 2.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.Root.has_value());
  // Root is approximately 2.0945514815
  EXPECT_NEAR(*aResult.Root, 2.0945514815, 1e-8);
}

TEST(MathUtils_Functor_Scalar, Constant_Value)
{
  MathTest::Constant aConst(42.0);

  double aValue = 0.0;
  double aDeriv = 0.0;
  EXPECT_TRUE(aConst.Value(123.456, aValue));
  EXPECT_NEAR(aValue, 42.0, THE_TOLERANCE);

  EXPECT_TRUE(aConst.Values(789.0, aValue, aDeriv));
  EXPECT_NEAR(aValue, 42.0, THE_TOLERANCE);
  EXPECT_NEAR(aDeriv, 0.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Scalar, Sine_Value)
{
  MathTest::Sine aSine(1.0, 1.0, 0.0, 0.0);

  double aValue = 0.0;
  EXPECT_TRUE(aSine.Value(0.0, aValue));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE);

  EXPECT_TRUE(aSine.Value(MathUtils::THE_PI / 2.0, aValue));
  EXPECT_NEAR(aValue, 1.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Scalar, Sine_Values)
{
  MathTest::Sine aSine(2.0, 1.0, 0.0, 0.0); // 2*sin(x)

  double aValue = 0.0;
  double aDeriv = 0.0;
  EXPECT_TRUE(aSine.Values(0.0, aValue, aDeriv));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aDeriv, 2.0, THE_TOLERANCE); // 2*cos(0) = 2
}

TEST(MathUtils_Functor_Vector, VectorLambda_Value)
{
  auto aFunc = MathUtils::MakeVector([](const MathUtils_Vector& x, double& y) {
    y = x.At(0) * x.At(0) + x.At(1) * x.At(1); // Sphere
    return true;
  });

  MathUtils_Vector aX(1, 2);
  aX(1) = 3.0;
  aX(2) = 4.0;

  double aValue = 0.0;
  EXPECT_TRUE(aFunc.Value(aX, aValue));
  EXPECT_NEAR(aValue, 25.0, THE_TOLERANCE); // 9 + 16 = 25
}

TEST(MathUtils_Functor_Vector, VectorLambdaWithGradient_Values)
{
  auto aFunc = MathUtils::MakeVectorWithGradient(
    [](const MathUtils_Vector& x, double& y) {
      y = x.At(0) * x.At(0) + x.At(1) * x.At(1);
      return true;
    },
    [](const MathUtils_Vector& x, MathUtils_Vector& g) {
      g.ChangeAt(0) = 2.0 * x.At(0);
      g.ChangeAt(1) = 2.0 * x.At(1);
      return true;
    });

  MathUtils_Vector aX(1, 2);
  aX(1) = 3.0;
  aX(2) = 4.0;

  double           aValue = 0.0;
  MathUtils_Vector aGrad(1, 2);
  EXPECT_TRUE(aFunc.Values(aX, aValue, aGrad));
  EXPECT_NEAR(aValue, 25.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrad(1), 6.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrad(2), 8.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Vector, Rosenbrock_Value)
{
  MathTest::Rosenbrock aRosen; // Default a=1, b=100

  MathUtils_Vector aX(1, 2);
  aX(1) = 1.0;
  aX(2) = 1.0;

  double aValue = 0.0;
  EXPECT_TRUE(aRosen.Value(aX, aValue));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE); // Minimum at (1, 1)
}

TEST(MathUtils_Functor_Vector, Rosenbrock_AwayFromMinimum)
{
  MathTest::Rosenbrock aRosen;

  MathUtils_Vector aX(1, 2);
  aX(1) = 0.0;
  aX(2) = 0.0;

  double aValue = 0.0;
  EXPECT_TRUE(aRosen.Value(aX, aValue));
  EXPECT_NEAR(aValue, 1.0, THE_TOLERANCE); // (1-0)^2 + 100*(0-0)^2 = 1
}

TEST(MathUtils_Functor_Vector, Rosenbrock_Gradient)
{
  MathTest::Rosenbrock aRosen;

  MathUtils_Vector aX(1, 2);
  aX(1) = 1.0;
  aX(2) = 1.0;

  MathUtils_Vector aGrad(1, 2);
  EXPECT_TRUE(aRosen.Gradient(aX, aGrad));
  EXPECT_NEAR(aGrad(1), 0.0, THE_TOLERANCE); // Gradient is zero at minimum
  EXPECT_NEAR(aGrad(2), 0.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Vector, Sphere_Value)
{
  MathTest::Sphere aSphere;

  MathUtils_Vector aX(1, 3);
  aX(1) = 1.0;
  aX(2) = 2.0;
  aX(3) = 3.0;

  double aValue = 0.0;
  EXPECT_TRUE(aSphere.Value(aX, aValue));
  EXPECT_NEAR(aValue, 14.0, THE_TOLERANCE); // 1 + 4 + 9 = 14
}

TEST(MathUtils_Functor_Vector, Sphere_Gradient)
{
  MathTest::Sphere aSphere;

  MathUtils_Vector aX(1, 3);
  aX(1) = 1.0;
  aX(2) = 2.0;
  aX(3) = 3.0;

  MathUtils_Vector aGrad(1, 3);
  EXPECT_TRUE(aSphere.Gradient(aX, aGrad));
  EXPECT_NEAR(aGrad(1), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrad(2), 4.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrad(3), 6.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Vector, Booth_Value)
{
  MathTest::Booth aBooth;

  MathUtils_Vector aX(1, 2);
  aX(1) = 1.0;
  aX(2) = 3.0;

  double aValue = 0.0;
  EXPECT_TRUE(aBooth.Value(aX, aValue));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE); // Minimum at (1, 3)
}

TEST(MathUtils_Functor_Vector, Beale_Value)
{
  MathTest::Beale aBeale;

  MathUtils_Vector aX(1, 2);
  aX(1) = 3.0;
  aX(2) = 0.5;

  double aValue = 0.0;
  EXPECT_TRUE(aBeale.Value(aX, aValue));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE); // Minimum at (3, 0.5)
}

TEST(MathUtils_Functor_Vector, Himmelblau_Value)
{
  MathTest::Himmelblau aHimmel;

  // Test one of the four minima: (3, 2)
  MathUtils_Vector aX(1, 2);
  aX(1) = 3.0;
  aX(2) = 2.0;

  double aValue = 0.0;
  EXPECT_TRUE(aHimmel.Value(aX, aValue));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE);
}

TEST(MathUtils_Functor_Vector, Rastrigin_Value)
{
  MathTest::Rastrigin aRast;

  MathUtils_Vector aX(1, 2);
  aX(1) = 0.0;
  aX(2) = 0.0;

  double aValue = 0.0;
  EXPECT_TRUE(aRast.Value(aX, aValue));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE); // Minimum at origin
}

TEST(MathUtils_Functor_Vector, Ackley_Value)
{
  MathTest::Ackley aAckley;

  MathUtils_Vector aX(1, 2);
  aX(1) = 0.0;
  aX(2) = 0.0;

  double aValue = 0.0;
  EXPECT_TRUE(aAckley.Value(aX, aValue));
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE); // Minimum at origin
}

TEST(MathUtils_Functor_Vector, AckleyRejectsEmptyAndNonFiniteInput)
{
  MathTest::Ackley aAckley;
  double           aValue = 0.0;

  MathUtils_Vector anEmpty(size_t{0});
  EXPECT_FALSE(aAckley.Value(anEmpty, aValue));

  MathUtils_Vector aNonFinite(size_t{1}, std::numeric_limits<double>::infinity());
  EXPECT_FALSE(aAckley.Value(aNonFinite, aValue));

  MathTest::Ackley anInvalid(std::numeric_limits<double>::infinity());
  MathUtils_Vector anOrigin(size_t{1}, 0.0);
  EXPECT_FALSE(anInvalid.Value(anOrigin, aValue));
}

//=================================================================================================
// Integration Tests - Functors with Solvers
//=================================================================================================

TEST(MathUtils_Functor_Integration, Polynomial_WithBrent)
{
  // Find root of x^3 - x - 2 = 0 (root near 1.52)
  MathTest::Polynomial aPoly({-2.0, -1.0, 0.0, 1.0});

  auto aResult = MathRoot::Brent(aPoly, 1.0, 2.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.Root.has_value());

  // Verify the root
  double aValue = 0.0;
  aPoly.Value(*aResult.Root, aValue);
  EXPECT_NEAR(aValue, 0.0, 1e-10);
}

TEST(MathUtils_Functor_Integration, Sine_RootFinding)
{
  // Find root of sin(x) in [2, 4] (root at pi)
  MathTest::Sine aSine;

  auto aResult = MathRoot::Brent(aSine, 2.0, 4.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.Root.has_value());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, 1e-10);
}

TEST(MathUtils_Functor_Integration, Sphere_WithPowell)
{
  // Minimize sphere function - should find origin
  MathTest::Sphere aSphere;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 5.0;
  aStart(2) = 5.0;

  auto aResult = MathOpt::Powell(aSphere, aStart);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1e-5);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1e-5);
}

TEST(MathUtils_Functor_Integration, Booth_WithBFGS)
{
  // Minimize Booth function - should find (1, 3)
  MathTest::Booth aBooth;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  auto aResult = MathOpt::BFGS(aBooth, aStart);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1e-5);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 1e-5);
}

TEST(MathUtils_Functor_Integration, Rosenbrock_WithBFGS)
{
  MathTest::Rosenbrock aRosen;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = -1.0;
  aStart(2) = 1.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 500;
  aConfig.FTolerance    = 1e-10;
  aConfig.XTolerance    = 1e-10;

  auto aResult = MathOpt::BFGS(aRosen, aStart, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1e-4);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1e-4);
}

TEST(MathUtils_Functor_Integration, Quadratic_WithNewton)
{
  // Minimize quadratic form with Newton's method
  // f(x) = x^T * A * x + b^T * x + c
  // where A = diag(2, 4), b = [-4, -8], c = 10
  // Minimum at x = A^(-1) * (-b/2) = [1, 1] with f = 6
  MathUtils_Matrix aA(1, 2, 1, 2, 0.0);
  aA(1, 1) = 2.0;
  aA(2, 2) = 4.0;

  MathUtils_Vector aB(1, 2);
  aB(1) = -4.0;
  aB(2) = -8.0;

  MathTest::QuadraticForm aQuad(aA, aB, 10.0);

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  auto aResult = MathOpt::BFGS(aQuad, aStart);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1e-5);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1e-5);
}
