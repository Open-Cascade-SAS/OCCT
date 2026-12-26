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

#include <MathPoly_Quadratic.hxx>
#include <MathPoly_Cubic.hxx>
#include <MathPoly_General.hxx>
#include <MathPoly_Laguerre.hxx>
#include <MathPoly_Quartic.hxx>

#include <cmath>
#include <limits>
#include <random>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-10;

//! Helper to verify a root satisfies the polynomial equation.
double EvalCubic(double theA, double theB, double theC, double theD, double theX)
{
  return theA * theX * theX * theX + theB * theX * theX + theC * theX + theD;
}

double EvalQuartic(double theA, double theB, double theC, double theD, double theE, double theX)
{
  const double aX2 = theX * theX;
  return theA * aX2 * aX2 + theB * aX2 * theX + theC * aX2 + theD * theX + theE;
}
} // namespace

// ============================================================================
// Linear equation tests
// ============================================================================

TEST(MathPoly_LinearTest, SimpleLinear)
{
  // 2x + 4 = 0 -> x = -2
  MathPoly::PolyResult aResult = MathPoly::Linear(2.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 1);
  EXPECT_NEAR(aResult.Roots[0], -2.0, THE_TOLERANCE);
}

TEST(MathPoly_LinearTest, ZeroCoefficient_InfiniteSolutions)
{
  // 0*x + 0 = 0 -> infinite solutions
  MathPoly::PolyResult aResult = MathPoly::Linear(0.0, 0.0);
  EXPECT_EQ(aResult.Status, MathUtils::Status::InfiniteSolutions);
}

TEST(MathPoly_LinearTest, ZeroCoefficient_NoSolution)
{
  // 0*x + 5 = 0 -> no solution
  MathPoly::PolyResult aResult = MathPoly::Linear(0.0, 5.0);
  EXPECT_EQ(aResult.Status, MathUtils::Status::NoSolution);
}

TEST(MathPoly_LinearTest, UnrepresentableFiniteRootIsNumericalError)
{
  const MathPoly::PolyResult aResult =
    MathPoly::Linear(std::numeric_limits<double>::denorm_min(), std::numeric_limits<double>::max());
  EXPECT_EQ(aResult.Status, MathUtils::Status::NumericalError);
  EXPECT_EQ(aResult.NbRoots, 0u);
}

// ============================================================================
// Quadratic equation tests
// ============================================================================

TEST(MathPoly_QuadraticTest, TwoDistinctRoots)
{
  // x^2 - 5x + 6 = 0 -> roots: 2, 3
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -5.0, 6.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  EXPECT_NEAR(aResult.Roots[0], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, DoubleRoot)
{
  // x^2 - 4x + 4 = 0 -> root: 2 (double)
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -4.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 1);
  EXPECT_EQ(aResult.Multiplicities[0], 2);
  EXPECT_NEAR(aResult.Roots[0], 2.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, NoRealRoots)
{
  // x^2 + 1 = 0 -> no real roots
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0);
}

TEST(MathPoly_QuadraticTest, NegativeRoots)
{
  // x^2 + 5x + 6 = 0 -> roots: -3, -2
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, 5.0, 6.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  EXPECT_NEAR(aResult.Roots[0], -3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], -2.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, MixedSignRoots)
{
  // x^2 - 1 = 0 -> roots: -1, 1
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, 0.0, -1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  EXPECT_NEAR(aResult.Roots[0], -1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 1.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, ReducesToLinear)
{
  // 0*x^2 + 2x + 4 = 0 -> x = -2
  MathPoly::PolyResult aResult = MathPoly::Quadratic(0.0, 2.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 1);
  EXPECT_NEAR(aResult.Roots[0], -2.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, LargeCoefficients)
{
  // 1e6*x^2 - 2e6*x + 1e6 = 0 -> root: 1 (double)
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0e6, -2.0e6, 1.0e6);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 1);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, SmallCoefficients)
{
  // 1e-6*x^2 - 5e-6*x + 6e-6 = 0 -> roots: 2, 3
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0e-6, -5.0e-6, 6.0e-6);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  EXPECT_NEAR(aResult.Roots[0], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, RootsAreSorted)
{
  // 2x^2 + 3x - 2 = 0 -> roots: -2, 0.5
  MathPoly::PolyResult aResult = MathPoly::Quadratic(2.0, 3.0, -2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  EXPECT_LT(aResult.Roots[0], aResult.Roots[1]);
}

TEST(MathPoly_QuadraticTest, UnequalNonIntegralRoots)
{
  // 3.7*x^2 - 2.1*x - 4.3 = 0
  const MathPoly::PolyResult aResult = MathPoly::Quadratic(3.7, -2.1, -4.3);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, size_t{2});
  EXPECT_LT(aResult.Roots[0], aResult.Roots[1]);
  EXPECT_EQ(aResult.Multiplicities[0], size_t{1});
  EXPECT_EQ(aResult.Multiplicities[1], size_t{1});
  EXPECT_NEAR(aResult.Roots[0], -0.83097870127785634, 1.0e-13);
  EXPECT_NEAR(aResult.Roots[1], 1.3985462688454240, 1.0e-13);
}

TEST(MathPoly_QuadraticTest, GlobalCoefficientScalingDoesNotChangeRoots)
{
  for (double aScale : {1.0e-300, 1.0e300})
  {
    MathPoly::PolyResult aResult = MathPoly::Quadratic(aScale, -5.0 * aScale, 6.0 * aScale);
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_EQ(aResult.NbRoots, 2u);
    EXPECT_NEAR(aResult.Roots[0], 2.0, THE_TOLERANCE);
    EXPECT_NEAR(aResult.Roots[1], 3.0, THE_TOLERANCE);
  }
}

TEST(MathPoly_QuadraticTest, ExtremeRootMagnitudes)
{
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -1.0e150, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0] / 1.0e-150, 1.0, 1.0e-12);
  EXPECT_NEAR(aResult.Roots[1] / 1.0e150, 1.0, 1.0e-12);
}

TEST(MathPoly_QuadraticTest, AdjacentDiscriminantsRemainDistinct)
{
  const double               aBelowOne   = std::nextafter(1.0, 0.0);
  const MathPoly::PolyResult aRealResult = MathPoly::Quadratic(1.0, -2.0, aBelowOne);
  ASSERT_EQ(aRealResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aRealResult.NbRoots, 2u);
  EXPECT_LT(aRealResult.Roots[0], 1.0);
  EXPECT_GT(aRealResult.Roots[1], 1.0);
  EXPECT_EQ(aRealResult.Multiplicities[0], 1u);
  EXPECT_EQ(aRealResult.Multiplicities[1], 1u);

  const double               aAboveOne      = std::nextafter(1.0, 2.0);
  const MathPoly::PolyResult aComplexResult = MathPoly::Quadratic(1.0, -2.0, aAboveOne);
  EXPECT_EQ(aComplexResult.Status, MathUtils::Status::OK);
  EXPECT_EQ(aComplexResult.NbRoots, 0u);
}

TEST(MathPoly_QuadraticTest, RejectsNonFiniteCoefficients)
{
  constexpr double aNan       = std::numeric_limits<double>::quiet_NaN();
  constexpr double anInfinity = std::numeric_limits<double>::infinity();
  EXPECT_EQ(MathPoly::Quadratic(aNan, 1.0, 1.0).Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(MathPoly::Quadratic(1.0, anInfinity, 1.0).Status, MathUtils::Status::InvalidInput);
}

// ============================================================================
// Cubic equation tests
// ============================================================================

TEST(MathPoly_CubicTest, ThreeDistinctRoots)
{
  // x^3 - 6x^2 + 11x - 6 = 0 -> roots: 1, 2, 3
  MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -6.0, 11.0, -6.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 3);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_CubicTest, MixedSignFractionalRoots)
{
  const MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -1.5, -5.5, 3.0);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, size_t{3});
  constexpr double THE_EXPECTED_ROOTS[] = {-2.0, 0.5, 3.0};
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_NEAR(aResult.Roots[anIndex], THE_EXPECTED_ROOTS[anIndex], 1.0e-13);
  }
}

TEST(MathPoly_CubicTest, OneRealRoot)
{
  // x^3 + x + 1 = 0 -> one real root approximately -0.6824
  MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, 0.0, 1.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 1);
  // Verify the root satisfies the equation
  double aValue = EvalCubic(1.0, 0.0, 1.0, 1.0, aResult.Roots[0]);
  EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE);
}

TEST(MathPoly_CubicTest, TripleRoot)
{
  // x^3 - 3x^2 + 3x - 1 = 0 -> root: 1 (triple)
  // This is (x-1)^3
  MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -3.0, 3.0, -1.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_EQ(aResult.Multiplicities[0], 3);
}

TEST(MathPoly_CubicTest, OneSimpleOneDouble)
{
  // x^3 - 5x^2 + 8x - 4 = 0 -> roots: 1, 2 (double)
  // This is (x-1)(x-2)^2
  MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -5.0, 8.0, -4.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_EQ(aResult.Multiplicities[0], 1u);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
  EXPECT_EQ(aResult.Multiplicities[1], 2u);
}

TEST(MathPoly_CubicTest, ReducesToQuadratic)
{
  // 0*x^3 + x^2 - 5x + 6 = 0 -> roots: 2, 3
  MathPoly::PolyResult aResult = MathPoly::Cubic(0.0, 1.0, -5.0, 6.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  EXPECT_NEAR(aResult.Roots[0], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_CubicTest, NegativeRoots)
{
  // x^3 + 6x^2 + 11x + 6 = 0 -> roots: -3, -2, -1
  MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, 6.0, 11.0, 6.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 3);
  EXPECT_NEAR(aResult.Roots[0], -3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], -1.0, THE_TOLERANCE);
}

TEST(MathPoly_CubicTest, DepressedCubic)
{
  // x^3 - 7x + 6 = 0 -> roots: -3, 1, 2
  MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, 0.0, -7.0, 6.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 3);
  EXPECT_NEAR(aResult.Roots[0], -3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 2.0, THE_TOLERANCE);
}

TEST(MathPoly_CubicTest, RootsAreSorted)
{
  MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -6.0, 11.0, -6.0);
  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 1; i < aResult.NbRoots; ++i)
  {
    EXPECT_LE(aResult.Roots[i - 1], aResult.Roots[i]);
  }
}

TEST(MathPoly_CubicTest, ClusteredRootsRemainDistinct)
{
  // (x-1)(x-1.001)(x-2)
  MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -4.001, 5.003, -2.002);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 3u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, 1.0e-11);
  EXPECT_NEAR(aResult.Roots[1], 1.001, 1.0e-11);
  EXPECT_NEAR(aResult.Roots[2], 2.0, 1.0e-11);
}

TEST(MathPoly_CubicTest, CloselySpacedRootsRemainDistinct)
{
  // x * (x - 1.0e-6) * (x - 1)
  const MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -1.000001, 1.0e-6, 0.0);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, size_t{3});
  constexpr double THE_EXPECTED_ROOTS[] = {0.0, 1.0e-6, 1.0};
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_EQ(aResult.Multiplicities[anIndex], size_t{1});
    EXPECT_NEAR(aResult.Roots[anIndex], THE_EXPECTED_ROOTS[anIndex], 1.0e-13);
  }
}

TEST(MathPoly_CubicTest, ThreeUnevenRealRoots)
{
  // 1.7*x^3 - 2.3*x^2 - 4.8*x + 1.1 = 0
  const MathPoly::PolyResult aResult = MathPoly::Cubic(1.7, -2.3, -4.8, 1.1);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, size_t{3});
  constexpr double THE_EXPECTED_ROOTS[] = {
    -1.2704399324056863,
    0.21113914549269189,
    2.4122419633835825,
  };
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_EQ(aResult.Multiplicities[anIndex], size_t{1});
    EXPECT_NEAR(aResult.Roots[anIndex], THE_EXPECTED_ROOTS[anIndex], 1.0e-12);
    if (anIndex > 0)
    {
      EXPECT_LT(aResult.Roots[anIndex - 1], aResult.Roots[anIndex]);
    }
  }
}

TEST(MathPoly_CubicTest, FractionalTangentialRoot)
{
  // x^3 - 2.125*x^2 + 0.171875*x + 1.181640625 = 0
  const MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -2.125, 0.171875, 1.181640625);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, size_t{2});
  EXPECT_LT(aResult.Roots[0], aResult.Roots[1]);
  EXPECT_NEAR(aResult.Roots[0], -0.625, 1.0e-13);
  EXPECT_EQ(aResult.Multiplicities[0], size_t{1});
  EXPECT_NEAR(aResult.Roots[1], 1.375, 1.0e-12);
  EXPECT_EQ(aResult.Multiplicities[1], size_t{2});
}

TEST(MathPoly_CubicTest, LargeScaleIrregularEquation)
{
  // 2.3e80*x^3 - 1.7e80*x^2 - 3.9e80*x + 6.5e79 = 0
  const MathPoly::PolyResult aResult = MathPoly::Cubic(2.3e80, -1.7e80, -3.9e80, 6.5e79);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, size_t{3});
  constexpr double THE_EXPECTED_ROOTS[] = {
    -1.0776640490606961,
    0.15810155136079423,
    1.6586929324825108,
  };
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_EQ(aResult.Multiplicities[anIndex], size_t{1});
    EXPECT_NEAR(aResult.Roots[anIndex], THE_EXPECTED_ROOTS[anIndex], 1.0e-11);
    if (anIndex > 0)
    {
      EXPECT_LT(aResult.Roots[anIndex - 1], aResult.Roots[anIndex]);
    }
  }
}

// ============================================================================
// Quartic equation tests
// ============================================================================

TEST(MathPoly_QuarticTest, FourDistinctRoots)
{
  // (x-1)(x-2)(x-3)(x-4) = x^4 - 10x^3 + 35x^2 - 50x + 24 = 0
  MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, -10.0, 35.0, -50.0, 24.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 4);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[3], 4.0, THE_TOLERANCE);
}

TEST(MathPoly_QuarticTest, TwoRealRoots)
{
  // x^4 - 5x^2 + 4 = 0 -> roots: -2, -1, 1, 2
  MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 0.0, -5.0, 0.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 4);
  EXPECT_NEAR(aResult.Roots[0], -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], -1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[3], 2.0, THE_TOLERANCE);
}

TEST(MathPoly_QuarticTest, NoRealRoots)
{
  // x^4 + 1 = 0 -> no real roots
  MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 0.0, 0.0, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0);
}

TEST(MathPoly_QuarticTest, Biquadratic)
{
  // x^4 - 5x^2 + 4 = 0 is biquadratic (no x^3 or x term)
  MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 0.0, -5.0, 0.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 4);
  for (size_t i = 0; i < aResult.NbRoots; ++i)
  {
    double aValue = EvalQuartic(1.0, 0.0, -5.0, 0.0, 4.0, aResult.Roots[i]);
    EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE);
  }
}

TEST(MathPoly_QuarticTest, ReducesToCubic)
{
  // 0*x^4 + x^3 - 6x^2 + 11x - 6 = 0 -> roots: 1, 2, 3
  MathPoly::PolyResult aResult = MathPoly::Quartic(0.0, 1.0, -6.0, 11.0, -6.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 3);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_QuarticTest, QuadrupleRoot)
{
  // (x-2)^4 = x^4 - 8x^3 + 24x^2 - 32x + 16 = 0
  MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, -8.0, 24.0, -32.0, 16.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], 2.0, THE_TOLERANCE);
  EXPECT_EQ(aResult.Multiplicities[0], 4);
}

TEST(MathPoly_QuarticTest, TwoDoubleRoots)
{
  // (x-1)^2 * (x-3)^2 = x^4 - 8x^3 + 22x^2 - 24x + 9 = 0
  MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, -8.0, 22.0, -24.0, 9.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_EQ(aResult.Multiplicities[0], 2u);
  EXPECT_NEAR(aResult.Roots[1], 3.0, THE_TOLERANCE);
  EXPECT_EQ(aResult.Multiplicities[1], 2u);
}

TEST(MathPoly_QuarticTest, RootsAreSorted)
{
  MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, -10.0, 35.0, -50.0, 24.0);
  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 1; i < aResult.NbRoots; ++i)
  {
    EXPECT_LE(aResult.Roots[i - 1], aResult.Roots[i]);
  }
}

TEST(MathPoly_QuarticTest, VerifyRootsSatisfyEquation)
{
  // General quartic with all roots
  MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, -10.0, 35.0, -50.0, 24.0);
  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 0; i < aResult.NbRoots; ++i)
  {
    double aValue = EvalQuartic(1.0, -10.0, 35.0, -50.0, 24.0, aResult.Roots[i]);
    EXPECT_NEAR(aValue, 0.0, THE_TOLERANCE);
  }
}

TEST(MathPoly_QuarticTest, GloballyScaledRepeatedEquation)
{
  for (double aScale : {1.0e-280, 1.0e280})
  {
    MathPoly::PolyResult aResult =
      MathPoly::Quartic(aScale, -8.0 * aScale, 22.0 * aScale, -24.0 * aScale, 9.0 * aScale);
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_EQ(aResult.NbRoots, 2u);
    EXPECT_NEAR(aResult.Roots[0], 1.0, 1.0e-10);
    EXPECT_NEAR(aResult.Roots[1], 3.0, 1.0e-10);
    EXPECT_EQ(aResult.Multiplicities[0], 2);
    EXPECT_EQ(aResult.Multiplicities[1], 2);
  }
}

TEST(MathPoly_QuarticTest, FourUnevenRealRoots)
{
  // x^4 + 0.7*x^3 - 5.2*x^2 - 1.3*x + 3.4 = 0
  const MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 0.7, -5.2, -1.3, 3.4);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, size_t{4});
  constexpr double THE_EXPECTED_ROOTS[] = {
    -2.3964634709491510,
    -0.97207148860835169,
    0.76791933673826718,
    1.9006156228192357,
  };
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_EQ(aResult.Multiplicities[anIndex], size_t{1});
    EXPECT_NEAR(aResult.Roots[anIndex], THE_EXPECTED_ROOTS[anIndex], 1.0e-10);
    if (anIndex > 0)
    {
      EXPECT_LT(aResult.Roots[anIndex - 1], aResult.Roots[anIndex]);
    }
  }
}

TEST(MathPoly_ComplexRootsTest, QuarticWithRealAndComplexRoots)
{
  // 1.3*x^4 - 0.4*x^3 + 0.7*x^2 - 2.2*x - 1.1 = 0
  const double                      aCoefficients[] = {-1.1, -2.2, 0.7, -0.4, 1.3};
  const MathPoly::GeneralPolyResult aResult =
    MathPoly::Laguerre(NCollection_Array1<double>(aCoefficients[0], 0, 4));

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, size_t{2});
  EXPECT_LT(aResult.Roots[0], aResult.Roots[1]);
  EXPECT_NEAR(aResult.Roots[0], -0.41478958662056115, 1.0e-10);
  EXPECT_NEAR(aResult.Roots[1], 1.2936081173279923, 1.0e-10);
  EXPECT_EQ(aResult.Multiplicities[0], size_t{1});
  EXPECT_EQ(aResult.Multiplicities[1], size_t{1});

  ASSERT_EQ(aResult.NbComplexRoots, size_t{2});
  EXPECT_NEAR(aResult.ComplexRoots[0].real(), -0.28556311150756175, 1.0e-10);
  EXPECT_NEAR(aResult.ComplexRoots[0].imag(), 1.2228682399186652, 1.0e-10);
  EXPECT_NEAR(aResult.ComplexRoots[1].real(), -0.28556311150756175, 1.0e-10);
  EXPECT_NEAR(aResult.ComplexRoots[1].imag(), -1.2228682399186652, 1.0e-10);
  EXPECT_EQ(aResult.ComplexMultiplicities[0], size_t{1});
  EXPECT_EQ(aResult.ComplexMultiplicities[1], size_t{1});
}

// ============================================================================
// Boolean conversion tests
// ============================================================================

TEST(MathPoly_BoolConversionTest, SuccessfulResultIsTrue)
{
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -5.0, 6.0);
  EXPECT_TRUE(static_cast<bool>(aResult));
}

TEST(MathPoly_BoolConversionTest, NoSolutionResultIsFalse)
{
  MathPoly::PolyResult aResult = MathPoly::Linear(0.0, 5.0);
  EXPECT_FALSE(static_cast<bool>(aResult));
}

// ============================================================================
// Indexing operator tests
// ============================================================================

TEST(MathPoly_IndexingTest, BracketOperator)
{
  MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -5.0, 6.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult[0], aResult.Roots[0]);
  EXPECT_EQ(aResult[1], aResult.Roots[1]);
}

TEST(MathPoly_QuadraticTest, RoundingCriterionReportsTangentRoot)
{
  // (x - 1)^2 with constant term one unit in last place above 1.
  const double aConstant = std::nextafter(1.0, 2.0);

  const MathPoly::PolyResult aResult =
    MathPoly::Quadratic(1.0, -2.0, aConstant, MathPoly::RootCriterion::WithinCoefficientRounding);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_EQ(aResult.Multiplicities[0], 2u);
  EXPECT_DOUBLE_EQ(aResult.Roots[0], 1.0);
}

TEST(MathPoly_QuarticTest, RoundingCriterionReportsTangentRoot)
{
  // (x - 0.1)^2 * (x - 1) * (x + 1) with coefficients rounded to double.
  const MathPoly::PolyResult aResult =
    MathPoly::Quartic(1.0,
                      -0.2,
                      -0.99,
                      0.2,
                      -0.01,
                      MathPoly::RootCriterion::WithinCoefficientRounding);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, 3u);
  EXPECT_NEAR(aResult.Roots[1], 0.1, 1.0e-7);
  EXPECT_EQ(aResult.Multiplicities[1], 2u);
}

TEST(MathPoly_QuarticTest, RoundingCriterionKeepsDistinctRootsNearZero)
{
  // x^4 - x^2 + 1e-20 has two roots close to +-1e-10.
  const MathPoly::PolyResult aResult =
    MathPoly::Quartic(1.0,
                      0.0,
                      -1.0,
                      0.0,
                      1.0e-20,
                      MathPoly::RootCriterion::WithinCoefficientRounding);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, 4u);
  EXPECT_NEAR(aResult.Roots[1], -1.0e-10, 1.0e-20);
  EXPECT_NEAR(aResult.Roots[2], 1.0e-10, 1.0e-20);
}

TEST(MathPoly_QuarticTest, RootsOfWidelyDifferentSizesStayDistinct)
{
  // (x - 1e-9) * (x - 2e-9) * (x - 1) * (x - 1e8).
  const double aRoots[4]        = {1.0e-9, 2.0e-9, 1.0, 1.0e8};
  double       aCoefficients[5] = {1.0, 0.0, 0.0, 0.0, 0.0};
  for (int aRoot = 0; aRoot < 4; ++aRoot)
  {
    for (int anIndex = aRoot + 1; anIndex >= 1; --anIndex)
    {
      aCoefficients[anIndex] -= aRoots[aRoot] * aCoefficients[anIndex - 1];
    }
  }

  const MathPoly::PolyResult aResult = MathPoly::Quartic(aCoefficients[0],
                                                         aCoefficients[1],
                                                         aCoefficients[2],
                                                         aCoefficients[3],
                                                         aCoefficients[4]);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  for (size_t anIndex = 0; anIndex < 4; ++anIndex)
  {
    EXPECT_NEAR(aResult.Roots[anIndex], aRoots[anIndex], 1.0e-6 * aRoots[anIndex]);
  }
}

TEST(MathPoly_ReductionTest, RoundingNoiseLeadingCoefficient_ReducesDegree)
{
  // 1.0e-17 * x^4 is within rounding of x^3 - 6x^2 + 11x - 6 at its roots.
  const MathPoly::PolyResult aResult = MathPoly::General({1.0e-17, 1.0, -6.0, 11.0, -6.0});

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 3u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_ReductionTest, SmallRootsOfLowerTerms_KeepFarRootsOfQuartic)
{
  const double aFarRoot = std::sqrt(480.0);

  // x^4 - 480 x^2 + 1.0e-11: roots are +-sqrt(480) and about +-1.44e-7.
  const MathPoly::PolyResult aFour = MathPoly::General({1.0, 0.0, -480.0, 0.0, 1.0e-11});
  ASSERT_TRUE(aFour.IsDone());
  ASSERT_EQ(aFour.NbRoots, 4u);
  EXPECT_NEAR(aFour.Roots[0], -aFarRoot, THE_TOLERANCE);
  EXPECT_NEAR(aFour.Roots[1], -1.4433756729740645e-7, 1.0e-15);
  EXPECT_NEAR(aFour.Roots[2], 1.4433756729740645e-7, 1.0e-15);
  EXPECT_NEAR(aFour.Roots[3], aFarRoot, THE_TOLERANCE);

  // x^4 - 480 x^2 - 1.0e-11: only real roots are near +-sqrt(480).
  const MathPoly::PolyResult aTwo = MathPoly::General({1.0, 0.0, -480.0, 0.0, -1.0e-11});
  ASSERT_TRUE(aTwo.IsDone());
  ASSERT_EQ(aTwo.NbRoots, 2u);
  EXPECT_NEAR(aTwo.Roots[0], -aFarRoot, THE_TOLERANCE);
  EXPECT_NEAR(aTwo.Roots[1], aFarRoot, THE_TOLERANCE);

  // (x - 100) * (x^3 - 1.0e-30): real roots are 1.0e-10 and 100.
  const MathPoly::PolyResult aCubicRest = MathPoly::General({1.0, -100.0, 0.0, -1.0e-30, 1.0e-28});
  ASSERT_TRUE(aCubicRest.IsDone());
  ASSERT_GE(aCubicRest.NbRoots, 1u);
  EXPECT_NEAR(aCubicRest.Roots[aCubicRest.NbRoots - 1], 100.0, THE_TOLERANCE);
}

TEST(MathPoly_ReductionTest, QuadrupleRoot_IsKeptAtAnyScale)
{
  // factor * (s * x - 3000 - shift)^4: all terms are of equal size at root.
  for (const double aFactor : {-8.0 / 9.0, 1.0e10, 1.0e-10})
  {
    for (const double aScale : {1.0, 1.0e-3, 1.0e3})
    {
      for (const double aShift : {0.0, 7.0})
      {
        const double               aRoot = (3000.0 + aShift) / aScale;
        const double               aLead = aFactor * aScale * aScale * aScale * aScale;
        const MathPoly::PolyResult aResult =
          MathPoly::General({aLead,
                             -4.0 * aLead * aRoot,
                             6.0 * aLead * aRoot * aRoot,
                             -4.0 * aLead * aRoot * aRoot * aRoot,
                             aLead * aRoot * aRoot * aRoot * aRoot});

        ASSERT_TRUE(aResult.IsDone());
        ASSERT_GE(aResult.NbRoots, 1u) << aFactor << " " << aScale << " " << aShift;
        // Error of a quadruple root is about fourth root of rounding error.
        for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
        {
          EXPECT_NEAR(aResult.Roots[anIndex], aRoot, 1.0e-3 * aRoot)
            << aFactor << " " << aScale << " " << aShift;
        }
      }
    }
  }
}

TEST(MathPoly_ReductionTest, LeadingCoefficientAtRoundingLimit)
{
  // Cubic has root scale 6, so limit of a4 is 4 * DBL_EPSILON / 6.
  const double aLimit = 4.0 * std::numeric_limits<double>::epsilon() / 6.0;

  const MathPoly::PolyResult aBelow = MathPoly::General({0.5 * aLimit, 1.0, -6.0, 11.0, -6.0});
  ASSERT_TRUE(aBelow.IsDone());
  ASSERT_EQ(aBelow.NbRoots, 3u);
  EXPECT_NEAR(aBelow.Roots[2], 3.0, THE_TOLERANCE);

  const MathPoly::PolyResult anAbove = MathPoly::General({2.0 * aLimit, 1.0, -6.0, 11.0, -6.0});
  ASSERT_TRUE(anAbove.IsDone());
  ASSERT_EQ(anAbove.NbRoots, 4u);
  EXPECT_NEAR(anAbove.Roots[0], -0.5 / aLimit, 1.0e-6 / aLimit);
  EXPECT_NEAR(anAbove.Roots[3], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_ReductionTest, BinomialAndLeadingPair_AreNotReduced)
{
  const MathPoly::PolyResult aBinomial = MathPoly::General({1.0e-20, 0.0, 0.0, 0.0, -1.0});
  ASSERT_TRUE(aBinomial.IsDone());
  ASSERT_EQ(aBinomial.NbRoots, 2u);
  EXPECT_NEAR(aBinomial.Roots[1], 1.0e5, 1.0e-4);

  // x^3 * (1.0e-20 * x + 1): only non-zero root comes from leading term.
  const MathPoly::PolyResult aPair = MathPoly::General({1.0e-20, 1.0, 0.0, 0.0, 0.0});
  ASSERT_TRUE(aPair.IsDone());
  ASSERT_EQ(aPair.NbRoots, 2u);
  EXPECT_NEAR(aPair.Roots[0], -1.0e20, 1.0e6);
}

TEST(MathPoly_ReductionTest, LowerDegrees_KeepSmallLeadingCoefficient)
{
  const MathPoly::PolyResult aResult = MathPoly::General({1.0e-17, 1.0, -1.0});

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], -1.0e17, 1.0e3);
  EXPECT_NEAR(aResult.Roots[1], 1.0, THE_TOLERANCE);
}

TEST(MathPoly_ReductionTest, AllZeroAndConstantEquations)
{
  EXPECT_EQ(MathPoly::General({0.0, 0.0, 0.0, 0.0, 0.0}).Status,
            MathUtils::Status::InfiniteSolutions);
  EXPECT_EQ(MathPoly::General({0.0, 0.0, 0.0, 0.0, 1.0}).Status, MathUtils::Status::NoSolution);
  EXPECT_EQ(MathPoly::General({0.0, 2.0, -4.0}).NbRoots, 1u);
  EXPECT_EQ(MathPoly::General({1.0, std::numeric_limits<double>::infinity()}).Status,
            MathUtils::Status::InvalidInput);
}

TEST(MathPoly_ReductionTest, RootWithMultiplicity_RepeatsRoots)
{
  // (x - 1)^2 * (x - 3)
  const MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -5.0, 7.0, -3.0);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRealRootsWithMultiplicity(), 3u);
  EXPECT_NEAR(aResult.RootWithMultiplicity(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.RootWithMultiplicity(1), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.RootWithMultiplicity(2), 3.0, THE_TOLERANCE);
}

// ============================================================================
// Equations with given coefficients and known roots
// ============================================================================

TEST(MathPoly_LinearTest, PositiveRoot)
{
  const MathPoly::PolyResult aResult = MathPoly::Linear(2.0, -6.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, NegativeDiscriminantWithLinearTerm)
{
  const MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, 1.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0u);
}

TEST(MathPoly_QuadraticTest, DoubleRootAtOne)
{
  // (x - 1)^2 = 0
  const MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -2.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_EQ(aResult.Multiplicities[0], 2u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, RootsOneAndTwo)
{
  const MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -3.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, TinyLeadingCoefficient)
{
  const MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0e-15, 1.0, -2.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0] / -1.0e15, 1.0, 1.0e-12);
  EXPECT_NEAR(aResult.Roots[1], 2.0, 1.0e-6);
}

TEST(MathPoly_QuadraticTest, CoefficientsOfOrderThousand)
{
  const MathPoly::PolyResult aResult = MathPoly::Quadratic(1000.0, -3000.0, 2000.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, CloseRoots)
{
  const MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -2.0, 0.9999);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], 0.99, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 1.01, THE_TOLERANCE);
}

TEST(MathPoly_QuadraticTest, RootsOfOrderTenToPlusMinusEight)
{
  const MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -1.0e8, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], 1.0e-8, 1.0e-14);
  EXPECT_NEAR(aResult.Roots[1] / 1.0e8, 1.0, 1.0e-8);
}

TEST(MathPoly_CubicTest, IntegerRootsWithTightResiduals)
{
  // (x - 1)(x - 2)(x - 3) = 0
  const MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, -6.0, 11.0, -6.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 3u);
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_NEAR(aResult.Roots[anIndex], static_cast<double>(anIndex + 1), 1.0e-12);
    EXPECT_NEAR(EvalCubic(1.0, -6.0, 11.0, -6.0, aResult.Roots[anIndex]), 0.0, 1.0e-12);
  }
}

TEST(MathPoly_CubicTest, OneIntegerRealRoot)
{
  const MathPoly::PolyResult aResult = MathPoly::Cubic(1.0, 0.0, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], -1.0, THE_TOLERANCE);
}

TEST(MathPoly_CubicTest, NegativeLeadingCoefficient)
{
  const MathPoly::PolyResult aResult = MathPoly::Cubic(-1.0, 6.0, -11.0, 6.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 3u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_CubicTest, SmallCoefficients)
{
  const MathPoly::PolyResult aResult = MathPoly::Cubic(0.001, -0.006, 0.011, -0.006);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 3u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 3.0, THE_TOLERANCE);
}

TEST(MathPoly_QuarticTest, RootsPlusMinusOne)
{
  const MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 0.0, 0.0, 0.0, -1.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], -1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 1.0, THE_TOLERANCE);
}

TEST(MathPoly_QuarticTest, BiquadraticRootsOneAndThree)
{
  // (x^2 - 1)(x^2 - 9) = x^4 - 10x^2 + 9 = 0
  const MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 0.0, -10.0, 0.0, 9.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  const double anExpected[] = {-3.0, -1.0, 1.0, 3.0};
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_NEAR(aResult.Roots[anIndex], anExpected[anIndex], 1.0e-8);
    EXPECT_NEAR(EvalQuartic(1.0, 0.0, -10.0, 0.0, 9.0, aResult.Roots[anIndex]), 0.0, 1.0e-8);
  }
}

TEST(MathPoly_QuarticTest, BiquadraticTightTolerance)
{
  const MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 0.0, -5.0, 0.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  EXPECT_NEAR(aResult.Roots[0], -2.0, 1.0e-12);
  EXPECT_NEAR(aResult.Roots[1], -1.0, 1.0e-12);
  EXPECT_NEAR(aResult.Roots[2], 1.0, 1.0e-12);
  EXPECT_NEAR(aResult.Roots[3], 2.0, 1.0e-12);
}

TEST(MathPoly_QuarticTest, ZeroConstantTerm)
{
  // x^4 + x^3 - 4x^2 - 4x = x(x + 2)(x - 2)(x + 1) = 0
  const MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 1.0, -4.0, -4.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  EXPECT_NEAR(aResult.Roots[0], -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], -1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[3], 2.0, THE_TOLERANCE);
}

TEST(MathPoly_QuarticTest, TwoPairsOfNearRootsOfLargeSize)
{
  const double aA = 1.0000000000000004;
  const double aB = -2.2737367544323211e-13;
  const double aC = -17361733.368892364;
  const double aD = 28.998342463569099;
  const double aE = 75357446168894.516;

  const MathPoly::PolyResult aResult = MathPoly::Quartic(aA, aB, aC, aD, aE);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  const double anExpected[] = {-2946.425490, -2946.236617, 2946.267830, 2946.394276};
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_NEAR(aResult.Roots[anIndex], anExpected[anIndex], 1.0e-3);
    EXPECT_LT(std::abs(EvalQuartic(aA, aB, aC, aD, aE, aResult.Roots[anIndex])), 1.0);
  }
}

TEST(MathPoly_QuarticTest, LargeQuadraticCoefficient)
{
  // x^4 - 1e6*x^2 + 999999 = (x^2 - 1)(x^2 - 999999) = 0
  const MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 0.0, -1000000.0, 0.0, 999999.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_LT(std::abs(EvalQuartic(1.0, 0.0, -1000000.0, 0.0, 999999.0, aResult.Roots[anIndex])),
              1.0e-3);
  }
}

TEST(MathPoly_QuarticTest, ExtremeCoefficientRange)
{
  // x^2 is near (1e8 +- sqrt(6e15)) / 2, both positive, so that there are four real roots.
  const MathPoly::PolyResult aResult = MathPoly::Quartic(1.0, 1.0e-15, -1.0e8, 1.0e-10, 1.0e15);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_LT(std::abs(EvalQuartic(1.0, 1.0e-15, -1.0e8, 1.0e-10, 1.0e15, aResult.Roots[anIndex])),
              1.0e6);
  }
}

TEST(MathPoly_QuarticTest, NearZeroInnerCoefficients)
{
  constexpr double           THE_SMALL = 1.0e-14;
  const MathPoly::PolyResult aResult =
    MathPoly::Quartic(1.0, THE_SMALL, THE_SMALL, THE_SMALL, -16.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
}

TEST(MathPoly_ResultTest, LowDegreeResultIsSmall)
{
  // Status, count, four roots and four multiplicities.
  EXPECT_LE(sizeof(MathPoly::PolyResult), 48u);
}

//==================================================================================================

TEST(MathPoly_GeneralTest, CoefficientErrors_LiftedContact_IsDoubleRoot)
{
  // (x - 1)^2 * (x^2 + 1) + 1.e-14 has no root, but touches zero within errors of 1.e-14.
  const double               aCoefficients[5] = {1.0, -2.0, 2.0, -2.0, 1.0 + 1.0e-14};
  const MathPoly::PolyResult aRoots =
    MathPoly::General(aCoefficients, {0.0, 0.0, 0.0, 0.0, 2.0e-14});

  ASSERT_TRUE(aRoots.IsDone());
  ASSERT_EQ(aRoots.NbRoots, 1u);
  EXPECT_NEAR(aRoots.Roots[0], 1.0, 1.0e-6);
  EXPECT_EQ(aRoots.NbRealRootsWithMultiplicity(), 2u);
}

//==================================================================================================

TEST(MathPoly_GeneralTest, CoefficientErrors_LeadingResidue_IsZero)
{
  // 1.e-17 * x^2 + x - 2 has a root at -1.e17 without errors.
  const MathPoly::PolyResult aRoots =
    MathPoly::General({1.0e-17, 1.0, -2.0}, {1.0e-16, 1.0e-16, 1.0e-16});

  ASSERT_TRUE(aRoots.IsDone());
  ASSERT_EQ(aRoots.NbRealRootsWithMultiplicity(), 1u);
  EXPECT_DOUBLE_EQ(aRoots.Roots[0], 2.0);
}

//==================================================================================================

TEST(MathPoly_GeneralTest, CoefficientErrors_AllWithinErrors_HasInfiniteSolutions)
{
  const MathPoly::PolyResult aRoots =
    MathPoly::General({1.0e-17, -1.0e-17, 1.0e-17}, {1.0e-16, 1.0e-16, 1.0e-16});

  EXPECT_EQ(aRoots.Status, MathUtils::Status::InfiniteSolutions);
}

//==================================================================================================

TEST(MathPoly_GeneralTest, CoefficientErrors_GapAboveError_HasNoRoot)
{
  const MathPoly::PolyResult aRoots =
    MathPoly::General({1.0, -2.0, 1.0 + 1.0e-10}, {0.0, 0.0, 1.0e-14});

  EXPECT_EQ(aRoots.NbRoots, 0u);
}

//==================================================================================================

TEST(MathPoly_GeneralTest, ClusteredCubic_SumOfMultiplicitiesIsTheDegree)
{
  const double r1 = 2.7134897327026462;
  const double r2 = 2.7135145582520166;
  const double r3 = 2.7135315883777613;

  const MathPoly::PolyResult aRoots =
    MathPoly::General({1.0, -(r1 + r2 + r3), r1 * r2 + r1 * r3 + r2 * r3, -r1 * r2 * r3});

  ASSERT_TRUE(aRoots.IsDone());
  EXPECT_EQ(aRoots.NbRealRootsWithMultiplicity(), 3u);
  for (size_t anIndex = 0; anIndex < aRoots.NbRoots; ++anIndex)
  {
    EXPECT_NEAR(aRoots.Roots[anIndex], r2, 3.0e-5);
  }
}

//==================================================================================================

TEST(MathPoly_GeneralTest, ClusteredRoots_MultiplicitiesFitTheDegree)
{
  std::mt19937_64                        aGenerator(7);
  std::uniform_real_distribution<double> aCenter(-3.0, 3.0), anExponent(-14.0, 1.0);

  // Number of real roots with multiplicity is at most degree and has its parity.
  const auto isValid = [](const MathPoly::PolyResult& theRoots, const size_t theDegree) {
    const size_t aCount = theRoots.NbRealRootsWithMultiplicity();
    return theRoots.IsDone() && aCount <= theDegree && (theDegree - aCount) % 2 == 0;
  };
  for (int anIteration = 0; anIteration < 20000; ++anIteration)
  {
    const size_t aDegree  = anIteration % 2 == 0 ? 3 : 4;
    double       aRoot[4] = {aCenter(aGenerator), 0.0, 0.0, 0.0};
    const double aWidth   = std::pow(10.0, anExponent(aGenerator));
    for (size_t anIndex = 1; anIndex < aDegree; ++anIndex)
    {
      aRoot[anIndex] =
        aGenerator() % 4 != 0 ? aRoot[0] + aWidth * aCenter(aGenerator) : aCenter(aGenerator);
    }
    double a[5] = {1.0, 0.0, 0.0, 0.0, 0.0};
    for (size_t anIndex = 0; anIndex < aDegree; ++anIndex)
    {
      for (size_t aPower = anIndex + 1; aPower > 0; --aPower)
      {
        a[aPower] -= aRoot[anIndex] * a[aPower - 1];
      }
    }
    // Coefficient errors are at rounding level.
    const double e = 1.0e-15;
    if (aDegree == 3)
    {
      ASSERT_TRUE(isValid(MathPoly::General({a[0], a[1], a[2], a[3]}), 3)) << anIteration;
      ASSERT_TRUE(isValid(MathPoly::General({a[0], a[1], a[2], a[3]}, {e, e, e, e}), 3))
        << anIteration;
    }
    else
    {
      ASSERT_TRUE(isValid(MathPoly::General({a[0], a[1], a[2], a[3], a[4]}), 4)) << anIteration;
      ASSERT_TRUE(isValid(MathPoly::General({a[0], a[1], a[2], a[3], a[4]}, {e, e, e, e, e}), 4))
        << anIteration;
    }
  }
}

//==================================================================================================

TEST(MathPoly_QuadraticTest, CoefficientsOfVeryDifferentMagnitude)
{
  for (const double aBig : {1.0e200, 1.0e160})
  {
    const MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0 / aBig, 0.0, -aBig);
    ASSERT_TRUE(aResult.IsDone()) << aBig;
    ASSERT_EQ(aResult.NbRoots, 2u) << aBig;
    EXPECT_DOUBLE_EQ(aResult.Roots[0], -aBig);
    EXPECT_DOUBLE_EQ(aResult.Roots[1], aBig);
  }

  const MathPoly::PolyResult aResult = MathPoly::Quadratic(1.0, -3.0e-170, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_EQ(aResult.Roots[0], 0.0);
  EXPECT_DOUBLE_EQ(aResult.Roots[1], 3.0e-170);
}

//==================================================================================================

TEST(MathPoly_ResultTest, IsSolved)
{
  EXPECT_TRUE(MathPoly::Linear(1.0, -1.0).IsSolved());
  EXPECT_TRUE(MathPoly::Linear(0.0, 1.0).IsSolved());
  EXPECT_FALSE(MathPoly::Linear(0.0, 1.0).IsDone());
  EXPECT_FALSE(MathPoly::Linear(0.0, 0.0).IsSolved());
}
