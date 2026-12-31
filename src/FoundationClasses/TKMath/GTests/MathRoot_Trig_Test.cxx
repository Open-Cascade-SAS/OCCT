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

#include <MathRoot_Trig.hxx>
#include <MathRoot_Utils.hxx>
#include <MathUtils_Core.hxx>
#include <Precision.hxx>

#include <cmath>
#include <limits>
#include <optional>
#include <random>

namespace
{
constexpr double THE_TOL = 1.0e-10;

//! Helper to verify that a root satisfies the equation
//! a*cos^2(x) + 2*b*cos(x)*sin(x) + c*cos(x) + d*sin(x) + e = 0
double evaluateEquation(double theA,
                        double theB,
                        double theC,
                        double theD,
                        double theE,
                        double theX)
{
  double aCos = std::cos(theX);
  double aSin = std::sin(theX);
  return theA * aCos * aCos + 2.0 * theB * aCos * aSin + theC * aCos + theD * aSin + theE;
}

//! Helper to verify all roots satisfy the equation
void verifyRoots(const MathRoot::TrigResult& theResult,
                 double                      theA,
                 double                      theB,
                 double                      theC,
                 double                      theD,
                 double                      theE,
                 double                      theTol = 1.0e-10)
{
  for (size_t i = 0; i < theResult.NbRoots; ++i)
  {
    double aVal = evaluateEquation(theA, theB, theC, theD, theE, theResult.Roots[i]);
    EXPECT_NEAR(aVal, 0.0, theTol)
      << "Root " << i << " = " << theResult.Roots[i] << " gives f(x) = " << aVal;
  }
}

} // namespace

// ============================================================================
// Basic linear equations: d*sin(x) + e = 0
// ============================================================================

TEST(MathRoot_TrigTest, LinearSin_ZeroConstant)
{
  // sin(x) = 0 => x = 0, PI
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  verifyRoots(aResult, 0.0, 0.0, 0.0, 1.0, 0.0);
}

TEST(MathRoot_TrigTest, LinearSin_HalfValue)
{
  // sin(x) = 0.5 => x = PI/6, 5*PI/6
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, -0.5);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  verifyRoots(aResult, 0.0, 0.0, 0.0, 1.0, -0.5);
}

TEST(MathRoot_TrigTest, LinearSin_NegativeHalf)
{
  // sin(x) = -0.5 => x = -PI/6 + 2PI, PI + PI/6
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.5);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  verifyRoots(aResult, 0.0, 0.0, 0.0, 1.0, 0.5);
}

TEST(MathRoot_TrigTest, LinearSin_NoSolution)
{
  // sin(x) = 2 => no solution
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, -2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0);
}

TEST(MathRoot_TrigTest, LinearSin_BoundaryValue)
{
  // sin(x) = 1 => x = PI/2
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, -1.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], MathUtils::THE_PI / 2.0, THE_TOL);
  verifyRoots(aResult, 0.0, 0.0, 0.0, 1.0, -1.0);
}

// ============================================================================
// Basic equations: c*cos(x) + e = 0
// ============================================================================

TEST(MathRoot_TrigTest, LinearCos_ZeroConstant)
{
  // cos(x) = 0 => x = PI/2, 3*PI/2
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  verifyRoots(aResult, 0.0, 0.0, 1.0, 0.0, 0.0);
}

TEST(MathRoot_TrigTest, LinearCos_HalfValue)
{
  // cos(x) = 0.5 => x = PI/3, 5*PI/3
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, -0.5);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  verifyRoots(aResult, 0.0, 0.0, 1.0, 0.0, -0.5);
}

TEST(MathRoot_TrigTest, LinearCos_NoSolution)
{
  // cos(x) = 2 => no solution
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, -2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0);
}

// ============================================================================
// Linear combination: c*cos(x) + d*sin(x) + e = 0
// ============================================================================

TEST(MathRoot_TrigTest, CDE_CosPlusSin)
{
  // cos(x) + sin(x) = 0 => tan(x) = -1 => x = 3*PI/4, 7*PI/4
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, 1.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  verifyRoots(aResult, 0.0, 0.0, 1.0, 1.0, 0.0);
}

TEST(MathRoot_TrigTest, CDE_CosPlusSinEqualsSqrt2)
{
  // cos(x) + sin(x) = sqrt(2) => x = PI/4 (double root)
  // This is a challenging case where F(x) and F'(x) are both zero at the root
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, 1.0, -std::sqrt(2.0));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GE(aResult.NbRoots, 1);
  // With Halley's method fallback, precision should be much better
  verifyRoots(aResult, 0.0, 0.0, 1.0, 1.0, -std::sqrt(2.0), 1.0e-9);
}

TEST(MathRoot_TrigTest, CDE_CosMinusSin)
{
  // cos(x) - sin(x) = 0 => tan(x) = 1 => x = PI/4, 5*PI/4
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, -1.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
  verifyRoots(aResult, 0.0, 0.0, 1.0, -1.0, 0.0);
}

TEST(MathRoot_TrigTest, CDE_Harmonic)
{
  // 3*cos(x) + 4*sin(x) = 5 => one solution at x = atan(4/3) ~= 0.927
  // This is R*cos(x - phi) = 5 where R = 5
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 3.0, 4.0, -5.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GE(aResult.NbRoots, 1);
  verifyRoots(aResult, 0.0, 0.0, 3.0, 4.0, -5.0);
}

TEST(MathRoot_TrigTest, CDE_NoSolution)
{
  // cos(x) + sin(x) = 2 => no solution (max value is sqrt(2))
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, 1.0, -2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0);
}

TEST(MathRoot_TrigTest, CDE_TangentRootAtLowerBound)
{
  const double               aLower = -0.989;
  const double               aC     = std::cos(aLower);
  const double               aD     = std::sin(aLower);
  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, aC, aD, -1.0, aLower, aLower + 0.1);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], aLower, THE_TOL);
  verifyRoots(aResult, 0.0, 0.0, aC, aD, -1.0);
}

TEST(MathRoot_TrigTest, CDE_OCCTInfiniteBoundsUseCanonicalPeriod)
{
  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 1.0, 1.0, 0.0, -Precision::Infinite(), Precision::Infinite());

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_GE(aResult.Roots[0], 0.0);
  EXPECT_LE(aResult.Roots[1], MathUtils::THE_2PI);
  verifyRoots(aResult, 0.0, 0.0, 1.0, 1.0, 0.0);
}

// ============================================================================
// Quadratic in cos: a*cos^2(x) + c*cos(x) + e = 0
// ============================================================================

TEST(MathRoot_TrigTest, QuadraticCos_TwoSolutions)
{
  // cos^2(x) - 1 = 0 => cos(x) = +/-1 => x = 0, PI
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 0.0, 0.0, -1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GE(aResult.NbRoots, 2);
  verifyRoots(aResult, 1.0, 0.0, 0.0, 0.0, -1.0);
}

TEST(MathRoot_TrigTest, QuadraticCos_FourSolutions)
{
  // cos^2(x) = 0.25 => cos(x) = +/-0.5 => 4 solutions
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 0.0, 0.0, -0.25);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 4);
  verifyRoots(aResult, 1.0, 0.0, 0.0, 0.0, -0.25);
}

// ============================================================================
// Mixed terms: a*cos^2(x) + 2*b*cos(x)*sin(x) = 0
// ============================================================================

TEST(MathRoot_TrigTest, CosSinProduct_AE_Zero)
{
  // 2*cos(x)*sin(x) = 0 => sin(2x) = 0 => x = 0, PI/2, PI, 3*PI/2
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 1.0, 0.0, 0.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 4);
  verifyRoots(aResult, 0.0, 1.0, 0.0, 0.0, 0.0);
}

TEST(MathRoot_TrigTest, Mixed_SinTimesCos)
{
  // cos(x)*sin(x) + sin(x) = sin(x)*(cos(x) + 1) = 0
  // Solutions: sin(x) = 0 => x = 0, PI
  //        or: cos(x) = -1 => x = PI
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.5, 0.0, 1.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2u);
  verifyRoots(aResult, 0.0, 0.5, 0.0, 1.0, 0.0);
}

// ============================================================================
// General quartic cases
// ============================================================================

TEST(MathRoot_TrigTest, General_FourRoots)
{
  // A general equation with 4 roots
  // cos^2(x) + cos(x) - 0.5 = 0
  // cos(x) = (-1 +/- sqrt(3))/2
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 1.0, 0.0, -0.5);
  ASSERT_TRUE(aResult.IsDone());
  // This should have 2-4 roots
  EXPECT_GE(aResult.NbRoots, 2);
  verifyRoots(aResult, 1.0, 0.0, 1.0, 0.0, -0.5);
}

TEST(MathRoot_TrigTest, General_AllCoefficients)
{
  // Test with all coefficients non-zero
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.5, 0.3, 0.4, -0.2);
  ASSERT_TRUE(aResult.IsDone());
  // Just verify that any roots found satisfy the equation
  verifyRoots(aResult, 1.0, 0.5, 0.3, 0.4, -0.2, 1.0e-8);
}

// ============================================================================
// Bound constraint tests
// ============================================================================

TEST(MathRoot_TrigTest, Bounds_FirstQuadrant)
{
  // sin(x) = 0.5 in [0, PI/2]
  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, -0.5, 0.0, MathUtils::THE_PI / 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 1);
  EXPECT_GE(aResult.Roots[0], 0.0 - THE_TOL);
  EXPECT_LE(aResult.Roots[0], MathUtils::THE_PI / 2.0 + THE_TOL);
  verifyRoots(aResult, 0.0, 0.0, 0.0, 1.0, -0.5);
}

TEST(MathRoot_TrigTest, Bounds_SecondQuadrant)
{
  // sin(x) = 0.5 in [PI/2, PI]
  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, -0.5, MathUtils::THE_PI / 2.0, MathUtils::THE_PI);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 1);
  EXPECT_GE(aResult.Roots[0], MathUtils::THE_PI / 2.0 - THE_TOL);
  EXPECT_LE(aResult.Roots[0], MathUtils::THE_PI + THE_TOL);
  verifyRoots(aResult, 0.0, 0.0, 0.0, 1.0, -0.5);
}

TEST(MathRoot_TrigTest, Bounds_NarrowRange)
{
  // cos(x) = 0 in narrow range around PI/2
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0,
                                                         0.0,
                                                         1.0,
                                                         0.0,
                                                         0.0,
                                                         MathUtils::THE_PI / 2.0 - 0.1,
                                                         MathUtils::THE_PI / 2.0 + 0.1);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 1);
  EXPECT_NEAR(aResult.Roots[0], MathUtils::THE_PI / 2.0, THE_TOL);
}

TEST(MathRoot_TrigTest, CosineRootAtLowerBound)
{
  const double               aLower = MathUtils::THE_PI / 3.0;
  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, -0.5, aLower, MathUtils::THE_PI);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], aLower, THE_TOL);
}

TEST(MathRoot_TrigTest, Bounds_RootOutsideRange)
{
  // sin(x) = 0.5, roots at PI/6 and 5*PI/6
  // Looking in [PI, 2*PI] where these roots don't exist
  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, -0.5, MathUtils::THE_PI, MathUtils::THE_2PI);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0);
}

TEST(MathRoot_TrigTest, Bounds_FullCircle)
{
  // sin(x) = 0 in [0, 2*PI]
  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.0, 0.0, MathUtils::THE_2PI);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2);
}

TEST(MathRoot_TrigTest, Bounds_MultipleCircles)
{
  // sin(x) = 0 in [0, 4*PI] - but we only look in one period
  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 4.0 * MathUtils::THE_PI);
  ASSERT_TRUE(aResult.IsDone());
  // Should still only return 2 roots in one period
  EXPECT_EQ(aResult.NbRoots, 2);
}

TEST(MathRoot_TrigTest, CosineOnlyReturnsOnePeriod)
{
  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 4.0 * MathUtils::THE_PI);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2u);
}

// ============================================================================
// Degenerate cases
// ============================================================================

TEST(MathRoot_TrigTest, Degenerate_AllZero)
{
  // 0 = 0 => infinite solutions
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 0.0, 0.0);
  EXPECT_EQ(aResult.Status, MathUtils::Status::InfiniteSolutions);
}

TEST(MathRoot_TrigTest, Degenerate_ConstantNonZero)
{
  // e = 0 where e != 0 => no solutions
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0);
}

TEST(MathRoot_TrigTest, Degenerate_NearZeroCoefficients)
{
  // Very small coefficients
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0e-14, 1.0e-14, 1.0, 0.0, -0.5);
  ASSERT_TRUE(aResult.IsDone());
  // Should behave like cos(x) = 0.5
  EXPECT_EQ(aResult.NbRoots, 2);
  verifyRoots(aResult, 1.0e-14, 1.0e-14, 1.0, 0.0, -0.5, 1.0e-6);
}

// ============================================================================
// Special case: PI as root
// ============================================================================

TEST(MathRoot_TrigTest, SpecialCase_PiRoot)
{
  // cos^2(x) - cos(x) = 0 => cos(x)*(cos(x) - 1) = 0
  // cos(x) = 0 => x = PI/2, 3*PI/2
  // cos(x) = 1 => x = 0
  // Note: A - C + E = 1 - 0 + 0 = 1 != 0, so PI is not a special root here
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, -1.0, 0.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GE(aResult.NbRoots, 2);
  verifyRoots(aResult, 1.0, 0.0, -1.0, 0.0, 0.0);
}

TEST(MathRoot_TrigTest, SpecialCase_PiRootCheck)
{
  // A - C + E = 0 triggers special PI check
  // cos^2(x) + cos(x) = 0 => cos(x)*(cos(x) + 1) = 0
  // cos(x) = 0 => x = PI/2, 3*PI/2
  // cos(x) = -1 => x = PI
  // Here A=1, C=-1, E=0 => A - C + E = 1 - (-1) + 0 = 2 != 0... not the right case
  // Need A - C + E = 0: try A=1, C=1, E=0
  // cos^2(x) - cos(x) = 0: that's A=1, C=-1, E=0 => 1-(-1)+0=2
  // Let's try: A=1, C=0, E=-1 => 1-0+(-1)=0
  // cos^2(x) - 1 = 0 => cos(x) = +/-1 => x = 0, PI
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 0.0, 0.0, -1.0);
  ASSERT_TRUE(aResult.IsDone());
  // Check if PI is in the roots
  bool aFoundPi = false;
  for (size_t i = 0; i < aResult.NbRoots; ++i)
  {
    if (std::abs(aResult.Roots[i] - MathUtils::THE_PI) < THE_TOL)
    {
      aFoundPi = true;
      break;
    }
  }
  EXPECT_TRUE(aFoundPi) << "PI should be a root of cos^2(x) - 1 = 0";
  verifyRoots(aResult, 1.0, 0.0, 0.0, 0.0, -1.0);
}

// ============================================================================
// Numerical stability tests
// ============================================================================

TEST(MathRoot_TrigTest, Stability_LargeCoefficients)
{
  // Equation with large coefficients
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1000.0, 500.0, 300.0, 400.0, -200.0);
  ASSERT_TRUE(aResult.IsDone());
  verifyRoots(aResult, 1000.0, 500.0, 300.0, 400.0, -200.0, 1.0e-6);
}

TEST(MathRoot_TrigTest, Stability_SmallCoefficients)
{
  // Equation with small (but not negligible) coefficients
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0e-6, 0.5e-6, 0.3e-6, 0.4e-6, -0.2e-6);
  ASSERT_TRUE(aResult.IsDone());
  // Verify roots if any found
  if (aResult.NbRoots > 0)
  {
    verifyRoots(aResult, 1.0e-6, 0.5e-6, 0.3e-6, 0.4e-6, -0.2e-6, 1.0e-4);
  }
}

TEST(MathRoot_TrigTest, GlobalScalingPreservesClassificationAndRoots)
{
  const MathRoot::TrigResult aSmall = MathRoot::Trigonometric(1.0e-13, 0.0, 0.0, 0.0, 1.0e-13);
  const MathRoot::TrigResult aUnit  = MathRoot::Trigonometric(1.0, 0.0, 0.0, 0.0, 1.0);
  ASSERT_TRUE(aSmall.IsDone());
  ASSERT_TRUE(aUnit.IsDone());
  EXPECT_EQ(aSmall.NbRoots, 0u);
  EXPECT_EQ(aSmall.NbRoots, aUnit.NbRoots);

  const MathRoot::TrigResult aScaledLinear =
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0e-200, -0.5e-200);
  const MathRoot::TrigResult aLinear = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, -0.5);
  ASSERT_TRUE(aScaledLinear.IsDone());
  ASSERT_EQ(aScaledLinear.NbRoots, aLinear.NbRoots);
  for (size_t anIndex = 0; anIndex < aLinear.NbRoots; ++anIndex)
  {
    EXPECT_NEAR(aScaledLinear.Roots[anIndex], aLinear.Roots[anIndex], THE_TOL);
  }
}

TEST(MathRoot_TrigTest, Stability_MixedMagnitude)
{
  // Coefficients of very different magnitudes
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 1.0e6, 0.0, -0.5e6);
  ASSERT_TRUE(aResult.IsDone());
  verifyRoots(aResult, 1.0, 0.0, 1.0e6, 0.0, -0.5e6, 1.0e-4);
}

// ============================================================================
// Root ordering and uniqueness tests
// ============================================================================

TEST(MathRoot_TrigTest, RootOrdering_Sorted)
{
  // sin(x) = 0 => x = 0, PI (should be sorted)
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 1; i < aResult.NbRoots; ++i)
  {
    EXPECT_LE(aResult.Roots[i - 1], aResult.Roots[i]) << "Roots should be in ascending order";
  }
}

TEST(MathRoot_TrigTest, RootUniqueness_NoDuplicates)
{
  // cos^2(x) = 0.25 => 4 distinct roots
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 0.0, 0.0, -0.25);
  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 0; i < aResult.NbRoots; ++i)
  {
    for (size_t j = i + 1; j < aResult.NbRoots; ++j)
    {
      EXPECT_GT(std::abs(aResult.Roots[i] - aResult.Roots[j]), 1.0e-10)
        << "Roots " << i << " and " << j << " are duplicates";
    }
  }
}

// ============================================================================
// Wrapper function tests
// ============================================================================

TEST(MathRoot_TrigTest, LinearSineEquation)
{
  // 2*sin(x) - 1 = 0
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 2.0, -1.0);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], M_PI / 6.0, THE_TOL);
  EXPECT_NEAR(aResult.Roots[1], 5.0 * M_PI / 6.0, THE_TOL);
}

TEST(MathRoot_TrigTest, CosineSineEquation)
{
  // cos(x) + 2*sin(x) - 0.5 = 0, that is sqrt(5)*cos(x - atan(2)) = 0.5
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, 2.0, -0.5);
  const double               aPhase  = std::atan(2.0);
  const double               anAngle = std::acos(0.5 / std::sqrt(5.0));

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], aPhase + anAngle, THE_TOL);
  EXPECT_NEAR(aResult.Roots[1], aPhase - anAngle + 2.0 * M_PI, THE_TOL);
}

// ============================================================================
// Result structure tests
// ============================================================================

TEST(MathRoot_TrigTest, Result_BoolConversion)
{
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.0);
  EXPECT_TRUE(static_cast<bool>(aResult));
  EXPECT_TRUE(aResult.IsDone());
}

TEST(MathRoot_TrigTest, Result_InfiniteRoots)
{
  MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 0.0, 0.0);
  EXPECT_EQ(aResult.Status, MathUtils::Status::InfiniteSolutions);
  EXPECT_FALSE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0u);
}

// ============================================================================
// Ellipse-related equation tests (from ExtremaPC use case)
// ============================================================================

TEST(MathRoot_TrigTest, Ellipse_PointOnMajorAxis)
{
  // Equation from ellipse extrema: (b^2-a^2)/2 * 2*cos*sin + a*X*sin = 0
  // For ellipse with a=20, b=10 and point at X=30, Y=0:
  // (100-400)/2 * 2*cos*sin + 20*30*sin = 0
  // -150 * 2*cos*sin + 600*sin = 0
  // sin * (-300*cos + 600) = 0
  // => sin=0 or cos=2 (impossible)
  // Roots at sin=0: x = 0, PI
  double aB2MinusA2Over2 = (100.0 - 400.0) / 2.0; // -150
  double aAX             = 20.0 * 30.0;           // 600
  double aBY             = 0.0;

  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, aB2MinusA2Over2, -aBY, aAX, 0.0, 0.0, MathUtils::THE_2PI);
  ASSERT_TRUE(aResult.IsDone());
  // Should find x=0 and x=PI as roots
  EXPECT_GE(aResult.NbRoots, 2);

  // Verify roots
  verifyRoots(aResult, 0.0, aB2MinusA2Over2, -aBY, aAX, 0.0);
}

TEST(MathRoot_TrigTest, Ellipse_GeneralPoint)
{
  // Equation from ellipse extrema with point not on axis
  // For ellipse with a=20, b=10 and point at X=15, Y=8:
  double aB2MinusA2Over2 = (100.0 - 400.0) / 2.0; // -150
  double aAX             = 20.0 * 15.0;           // 300
  double aBY             = 10.0 * 8.0;            // 80

  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, aB2MinusA2Over2, -aBY, aAX, 0.0, 0.0, MathUtils::THE_2PI);
  ASSERT_TRUE(aResult.IsDone());
  // Verify any roots found
  verifyRoots(aResult, 0.0, aB2MinusA2Over2, -aBY, aAX, 0.0);
}

// ============================================================================
// Negative parameter range tests
// ============================================================================

TEST(MathRoot_TrigTest, NegativeBounds_Basic)
{
  // sin(x) = 0 in [-PI, 0]
  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.0, -MathUtils::THE_PI, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  // Should find x = -PI and x = 0 (or just one depending on boundary handling)
  EXPECT_GE(aResult.NbRoots, 1);
  for (size_t i = 0; i < aResult.NbRoots; ++i)
  {
    EXPECT_GE(aResult.Roots[i], -MathUtils::THE_PI - THE_TOL);
    EXPECT_LE(aResult.Roots[i], THE_TOL);
  }
}

TEST(MathRoot_TrigTest, NegativeBounds_CosEquation)
{
  // cos(x) = 0.5 in [-PI, PI]
  MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, -0.5, -MathUtils::THE_PI, MathUtils::THE_PI);
  ASSERT_TRUE(aResult.IsDone());
  // cos(x) = 0.5 => x = +/-PI/3
  EXPECT_GE(aResult.NbRoots, 2);
  verifyRoots(aResult, 0.0, 0.0, 1.0, 0.0, -0.5);
}

//=================================================================================================

TEST(MathRoot_TrigTest, InvalidFiniteOrderedInputPolicy)
{
  EXPECT_EQ(MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.0, 1.0, 0.0).Status,
            MathRoot::Status::InvalidInput);
  EXPECT_EQ(
    MathRoot::Trigonometric(0.0, 0.0, 0.0, std::numeric_limits<double>::quiet_NaN(), 0.0).Status,
    MathRoot::Status::InvalidInput);
  EXPECT_EQ(
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 0.0, 0.0, std::numeric_limits<double>::infinity())
      .Status,
    MathRoot::Status::InvalidInput);
}

TEST(MathRoot_TrigTest, PeriodicRootCountRejectsUnrepresentableSteps)
{
  const auto aCount = [](double theFirst, double theUpper, double theTolerance, bool theExclude) {
    return MathRoot::Utils::ComputePeriodicRootCount(theFirst,
                                                     theUpper,
                                                     2.0 * M_PI,
                                                     theTolerance,
                                                     theExclude);
  };
  using Count = std::optional<size_t>;
  EXPECT_EQ(aCount(0.5, 0.5 + 6.0 * M_PI, 0.0, false), Count(4));
  EXPECT_EQ(aCount(0.5, 0.5 + 6.0 * M_PI, 1.0e-12, true), Count(3));
  EXPECT_EQ(aCount(0.5, 0.5 + 6.0 * M_PI, 0.0, true), Count(3));
  EXPECT_EQ(aCount(0.5, 0.5, 0.0, true), Count(0));
  EXPECT_EQ(aCount(0.5, 0.5, 0.0, false), Count(1));

  const double aFourthRoot = 0.5 + 3.0 * (2.0 * M_PI);
  EXPECT_EQ(aCount(0.5, std::nextafter(aFourthRoot, aFourthRoot + 1.0), 0.0, true), Count(4));
  EXPECT_EQ(aCount(0.5, std::nextafter(aFourthRoot, aFourthRoot - 1.0), 0.0, false), Count(3));

  const double aLargeParameter = 1.0e17;
  EXPECT_FALSE(aCount(aLargeParameter, aLargeParameter + 100.0, 0.0, false).has_value());
}

TEST(MathRoot_TrigTest, CancellingCoefficientsKeepRootsNearZero)
{
  // 400*cos^2(x) - 5e-7*cos(x) - 399.999999 = 0 has two roots near 0 and two near PI.
  constexpr double THE_C = -0x1.0c6f700b04c67p-21;
  constexpr double THE_E = -0x1.8fffffef3908p+8;

  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(400.0, 0.0, THE_C, 0.0, THE_E);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  for (size_t i = 0; i < aResult.NbRoots; ++i)
  {
    const double aCos = std::cos(aResult.Roots[i]);
    EXPECT_NEAR(400.0 * aCos * aCos + THE_C * aCos + THE_E, 0.0, 1.0e-12);
  }
}

TEST(MathRoot_TrigTest, TangentRootsHaveMultiplicityTwo)
{
  // (20*cos(x) - 13)^2 = 0
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(400.0, 0.0, -520.0, 0.0, 169.0);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_EQ(aResult.Multiplicities[0], 2u);
  EXPECT_EQ(aResult.Multiplicities[1], 2u);
  EXPECT_DOUBLE_EQ(aResult.Roots[0], std::acos(0.65));
}

TEST(MathRoot_TrigTest, FactoredEquationKeepsRootAtBound)
{
  // cos(x) * (2*b*sin(x) + c) = 0 with root PI/2 just beyond upper bound.
  const double anUpper = M_PI / 2.0 - 1.0e-10;

  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, -4.5, 2.0e-15, 0.0, 0.0, 0.0, anUpper);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_DOUBLE_EQ(aResult.Roots[1], anUpper);
}

TEST(MathRoot_TrigTest, ResidueCoefficients_AreIdentityWithZeroTolerance)
{
  const double               aLimit = MathRoot::THE_TRIG_RESIDUE_TOLERANCE;
  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 0.0, 0.0, -2.3e-13, 0.0, 6.0, 1.5e-12, aLimit);

  EXPECT_EQ(aResult.Status, MathUtils::Status::InfiniteSolutions);
  EXPECT_EQ(aResult.NbRoots, 0u);

  EXPECT_EQ(
    MathRoot::Trigonometric(1.0e-13, -1.0e-13, 1.4e-12, 0.0, 1.5e-12, 0.0, 6.0, 1.5e-12, aLimit)
      .Status,
    MathUtils::Status::InfiniteSolutions);
  // Without a limit, equation is an identity only if all coefficients are zero.
  EXPECT_TRUE(MathRoot::Trigonometric(0.0, 0.0, 0.0, 0.0, -2.3e-13).IsDone());
}

TEST(MathRoot_TrigTest, CoefficientsAboveResidue_AreAnEquation)
{
  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0,
                            0.0,
                            0.0,
                            4.0e-12,
                            -2.0e-12,
                            0.0,
                            6.0,
                            1.5e-12,
                            MathRoot::THE_TRIG_RESIDUE_TOLERANCE);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 2u);
}

TEST(MathRoot_TrigTest, RootWithMultiplicity_RepeatsTangentRoot)
{
  // cos(x) - 1 = 0 is tangent to zero at x = 0.
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, -1.0, -1.0, 1.0);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  ASSERT_EQ(aResult.NbRootsWithMultiplicity(), 2u);
  EXPECT_EQ(aResult.RootWithMultiplicity(0), aResult.RootWithMultiplicity(1));
}

// ============================================================================
// Intervals and coefficient sets with known roots
// ============================================================================

TEST(MathRoot_TrigTest, QuadraticCosPlusCos)
{
  // cos(x)*(cos(x) + 1) = 0
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 1.0, 0.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 3u);
  EXPECT_NEAR(aResult.Roots[0], MathUtils::THE_PI / 2.0, THE_TOL);
  EXPECT_NEAR(aResult.Roots[1], MathUtils::THE_PI, THE_TOL);
  EXPECT_NEAR(aResult.Roots[2], 3.0 * MathUtils::THE_PI / 2.0, THE_TOL);
}

TEST(MathRoot_TrigTest, LinearSin_AboveRange)
{
  // sin(x) = -2
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 0.0, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0u);
}

TEST(MathRoot_TrigTest, Bounds_SinZeroAroundPi)
{
  // sin(x) = 0 in [PI/2, 3*PI/2]
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0,
                                                               0.0,
                                                               0.0,
                                                               1.0,
                                                               0.0,
                                                               MathUtils::THE_PI / 2.0,
                                                               3.0 * MathUtils::THE_PI / 2.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], MathUtils::THE_PI, THE_TOL);
}

TEST(MathRoot_TrigTest, Bounds_NoCosineRoot)
{
  // cos(x) = 0 has no root in [0, PI/4]
  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, 0.0, 0.0, MathUtils::THE_PI / 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots, 0u);
}

TEST(MathRoot_TrigTest, NegativeBounds_CosZero)
{
  // cos(x) = 0 in [-PI, PI]
  const MathRoot::TrigResult aResult =
    MathRoot::Trigonometric(0.0, 0.0, 1.0, 0.0, 0.0, -MathUtils::THE_PI, MathUtils::THE_PI);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  EXPECT_NEAR(aResult.Roots[0], -MathUtils::THE_PI / 2.0, THE_TOL);
  EXPECT_NEAR(aResult.Roots[1], MathUtils::THE_PI / 2.0, THE_TOL);
}

TEST(MathRoot_TrigTest, QuadraticCos_HalfSquare)
{
  // cos^2(x) = 0.5
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 0.0, 0.0, -0.5);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 4u);
  for (size_t anIndex = 0; anIndex < aResult.NbRoots; ++anIndex)
  {
    EXPECT_NEAR(aResult.Roots[anIndex],
                static_cast<double>(2 * anIndex + 1) * MathUtils::THE_PI / 4.0,
                THE_TOL);
  }
}

TEST(MathRoot_TrigTest, General_HalfCoefficients)
{
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.5, 0.5, 0.5, -0.25);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GT(aResult.NbRoots, 0u);
  verifyRoots(aResult, 1.0, 0.5, 0.5, 0.5, -0.25);
}

TEST(MathRoot_TrigTest, CDE_TinyCosineCoefficient)
{
  // 1e-10*cos(x) + sin(x) = 0
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(0.0, 0.0, 1.0e-10, 1.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 2u);
  verifyRoots(aResult, 0.0, 0.0, 1.0e-10, 1.0, 0.0);
}

//=================================================================================================

TEST(MathRoot_TrigTest, QuadrupleRootAtPiAlone)
{
  // (1 + cos x)^2: polynomial in tan(x/2) is a constant, PI is its only root.
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(1.0, 0.0, 2.0, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 1u);
  EXPECT_NEAR(aResult.Roots[0], MathRoot::THE_PI, THE_TOL);
  EXPECT_EQ(aResult.Multiplicities[0], 4u);
}

//=================================================================================================

TEST(MathRoot_TrigTest, DoubleRootWithRoundedConstantTerm)
{
  // 1 - cos^2 x and (cos x - 1)(cos x - 5) / 4, constant term one unit in last place off.
  const double aOne = std::nextafter(1.0, 2.0);
  for (const double aSign : {1.0, -1.0})
  {
    const MathRoot::TrigResult aSine = MathRoot::Trigonometric(-aSign, 0.0, 0.0, 0.0, aSign * aOne);
    ASSERT_TRUE(aSine.IsDone());
    ASSERT_EQ(aSine.NbRoots, 2u);
    EXPECT_NEAR(aSine.Roots[0], 0.0, THE_TOL);
    EXPECT_NEAR(aSine.Roots[1], MathRoot::THE_PI, THE_TOL);
    EXPECT_EQ(aSine.Multiplicities[0], 2u);
    EXPECT_EQ(aSine.Multiplicities[1], 2u);

    // Same double root at 0 and, with mirrored cosine term, at PI.
    const MathRoot::TrigResult aTangent =
      MathRoot::Trigonometric(0.25, 0.0, -1.5 * aSign, 0.0, std::nextafter(1.25, 2.0));
    ASSERT_TRUE(aTangent.IsDone());
    ASSERT_EQ(aTangent.NbRoots, 1u);
    EXPECT_NEAR(aTangent.Roots[0], aSign > 0.0 ? 0.0 : MathRoot::THE_PI, THE_TOL);
    EXPECT_EQ(aTangent.Multiplicities[0], 2u);
  }
}

//=================================================================================================

TEST(MathRoot_TrigTest, RoundedCoefficientWithDoubleRootAtZero)
{
  // Coefficients -3.5, -1, 0, 2 and 3.5 with rounding errors: double root at 0, simple root at PI.
  const MathRoot::TrigResult aResult = MathRoot::Trigonometric(-3.5000000000000018,
                                                               -1.0,
                                                               -3.8857805861880487e-15,
                                                               2.0000000000000022,
                                                               3.5000000000000058);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots, 3u);
  EXPECT_NEAR(aResult.Roots[0], 0.0, THE_TOL);
  EXPECT_NEAR(aResult.Roots[1], MathRoot::THE_PI, THE_TOL);
  EXPECT_NEAR(aResult.Roots[2], 4.1798848820839, THE_TOL);
  EXPECT_EQ(aResult.Multiplicities[0], 2u);
  EXPECT_EQ(aResult.Multiplicities[1], 1u);
  EXPECT_EQ(aResult.Multiplicities[2], 1u);
}

//=================================================================================================

TEST(MathRoot_TrigTest, DoubleRootsAwayFromZeroAndPi)
{
  // (1 - cos(x - p)) * (1 - cos(x - q)): two double roots at p and q.
  for (const auto& [aFirst, aSecond] : {std::pair<double, double>{0.0, 3.2446994920686554},
                                        std::pair<double, double>{1.0, 2.5},
                                        std::pair<double, double>{0.3, 5.9}})
  {
    const double               aCos1 = std::cos(aFirst), aSin1 = std::sin(aFirst);
    const double               aCos2 = std::cos(aSecond), aSin2 = std::sin(aSecond);
    const MathRoot::TrigResult aResult =
      MathRoot::Trigonometric(aCos1 * aCos2 - aSin1 * aSin2,
                              0.5 * (aCos1 * aSin2 + aSin1 * aCos2),
                              -(aCos1 + aCos2),
                              -(aSin1 + aSin2),
                              1.0 + aSin1 * aSin2);
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_EQ(aResult.NbRoots, 2u);
    EXPECT_NEAR(aResult.Roots[0], aFirst, 1.0e-7);
    EXPECT_NEAR(aResult.Roots[1], aSecond, 1.0e-7);
    EXPECT_EQ(aResult.Multiplicities[0], 2u);
    EXPECT_EQ(aResult.Multiplicities[1], 2u);
  }
}

//==================================================================================================

TEST(MathRoot_TrigTest, ClusteredRoots_SumOfMultiplicitiesIsAtMostFour)
{
  std::mt19937_64                        aGenerator(7);
  std::uniform_real_distribution<double> anAngle(0.0, 2.0 * M_PI), aCenter(-3.0, 3.0),
    anExponent(-14.0, 1.0);

  for (int anIteration = 0; anIteration < 20000; ++anIteration)
  {
    double       r[4]   = {anAngle(aGenerator), 0.0, 0.0, 0.0};
    const double aWidth = std::pow(10.0, anExponent(aGenerator) - 0.5);
    for (int anIndex = 1; anIndex < 4; ++anIndex)
    {
      r[anIndex] =
        aGenerator() % 4 != 0 ? r[0] + aWidth * aCenter(aGenerator) : anAngle(aGenerator);
    }
    // (cos(s1) - cos(x - m1)) * (cos(s2) - cos(x - m2)) has roots r.
    const double C1 = std::cos(0.5 * (r[0] - r[1])), C2 = std::cos(0.5 * (r[2] - r[3]));
    const double m1 = 0.5 * (r[0] + r[1]), m2 = 0.5 * (r[2] + r[3]);
    const double p = std::cos(m1), q = std::sin(m1), s = std::cos(m2), t = std::sin(m2);

    const MathRoot::TrigResult aRoots = MathRoot::Trigonometric(p * s - q * t,
                                                                0.5 * (p * t + q * s),
                                                                -(C1 * s + C2 * p),
                                                                -(C1 * t + C2 * q),
                                                                C1 * C2 + q * t);
    ASSERT_TRUE(aRoots.IsDone()) << anIteration;
    size_t aCount = 0;
    for (size_t anIndex = 0; anIndex < aRoots.NbRoots; ++anIndex)
    {
      aCount += aRoots.Multiplicities[anIndex];
    }
    ASSERT_LE(aCount, 4u) << anIteration;
    ASSERT_EQ(aCount % 2, 0u) << anIteration;
  }
}

//=================================================================================================

TEST(MathRoot_TrigTest, CloseRootsAroundHalfAngleChartPoles)
{
  for (const double aDelta : {1.e-10, 1.e-12, 1.e-14})
  {
    const double               anE     = -1 + aDelta;
    const MathRoot::TrigResult aResult = MathRoot::Trigonometric(1, 0, 0, 0, anE);
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_EQ(aResult.NbRoots, 4u);
    // sin^2(x)=1+E preserves small difference of input coefficient.
    const double                anAngle    = std::asin(std::sqrt(1 + anE));
    const std::array<double, 4> anExpected = {anAngle,
                                              MathUtils::THE_PI - anAngle,
                                              MathUtils::THE_PI + anAngle,
                                              2 * MathUtils::THE_PI - anAngle};
    for (size_t i = 0; i < anExpected.size(); ++i)
    {
      EXPECT_NEAR(aResult.Roots[i], anExpected[i], 2.e-15);
    }
  }
}
