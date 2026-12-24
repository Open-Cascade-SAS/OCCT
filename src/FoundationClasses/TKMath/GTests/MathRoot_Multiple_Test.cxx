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

#include "MathTest_Functions.hxx"
#include <MathRoot_Multiple.hxx>
#include <MathRoot_All.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_FunctorScalar.hxx>

#include <cmath>
#include <limits>
#include <utility>

#include <Precision.hxx>

#include <gtest/gtest.h>

namespace
{
constexpr double THE_TOLERANCE = 1e-8;

//! Search configuration where only exact zeros form a null function.
MathRoot::MultipleConfig rootConfig(const size_t theNbSamples,
                                    const double theTolerance,
                                    const double theOffset = 0.0)
{
  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples     = theNbSamples;
  aConfig.XTolerance    = theTolerance;
  aConfig.FTolerance    = theTolerance;
  aConfig.NullTolerance = 0.0;
  aConfig.Offset        = theOffset;
  return aConfig;
}

//! sin(x) with its derivative.
struct SineWithSlope
{
  bool Value(const double theX, double& theF) const
  {
    theF = std::sin(theX);
    return true;
  }

  bool Values(const double theX, double& theF, double& theDF) const
  {
    theF  = std::sin(theX);
    theDF = std::cos(theX);
    return true;
  }
};

//! x - 2 below 2, zero on [2, 4], x - 4 above 4.
struct PlateauFunction
{
  bool Value(const double theX, double& theF) const
  {
    theF = theX < 2.0 ? theX - 2.0 : (theX > 4.0 ? theX - 4.0 : 0.0);
    return true;
  }

  bool Values(const double theX, double& theF, double& theDF) const
  {
    theDF = theX < 2.0 || theX > 4.0 ? 1.0 : 0.0;
    return Value(theX, theF);
  }
};

//! x * (x - gap) + shift, optionally mirrored about x = 0.5.
class ReturnCrossingFunction
{
public:
  ReturnCrossingFunction(const double theShift, const bool theReverse, const double theGap = 0.01)
      : myShift(theShift),
        myReverse(theReverse),
        myGap(theGap)
  {
  }

  bool Value(const double theX, double& theF) const
  {
    const double aParameter = myReverse ? 1.0 - theX : theX;
    theF                    = aParameter * (aParameter - myGap) + myShift;
    return true;
  }

  bool Values(const double theX, double& theF, double& theDF) const
  {
    const double aParameter = myReverse ? 1.0 - theX : theX;
    theDF                   = (2.0 * aParameter - myGap) * (myReverse ? -1.0 : 1.0);
    return Value(theX, theF);
  }

private:
  double myShift;   //!< Constant added to quadratic.
  bool   myReverse; //!< Places the sampled root at the upper bound.
  double myGap;     //!< Distance between the two roots.
};

//! (x - 1/3)^2, a double root.
struct DoubleRootAtThird
{
  bool Value(double theX, double& theF) const
  {
    theF = theX * theX - (2.0 / 3.0) * theX + 1.0 / 9.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDF) const
  {
    theDF = 2.0 * theX - 2.0 / 3.0;
    return Value(theX, theF);
  }
};
} // namespace

//=================================================================================================
// FindAllRoots Tests (Value-only interface)
//=================================================================================================

TEST(MathRoot_Multiple, FindAllRoots_NoRoots)
{
  // f(x) = x^2 + 1, no real roots
  MathTest::Polynomial aFunc({1.0, 0.0, 1.0});

  auto aResult = MathRoot::FindAllRoots(aFunc, -10.0, 10.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 0u);
}

TEST(MathRoot_Multiple, FindAllRoots_SingleRoot)
{
  // f(x) = x - 2, single root at x = 2
  MathTest::Polynomial aFunc({-2.0, 1.0});

  auto aResult = MathRoot::FindAllRoots(aFunc, 0.0, 5.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 1u);
  EXPECT_NEAR(aResult.Roots[0], 2.0, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, FindAllRoots_TwoRoots)
{
  // f(x) = x^2 - 4, roots at x = -2 and x = 2
  MathTest::Polynomial aFunc({-4.0, 0.0, 1.0});

  auto aResult = MathRoot::FindAllRoots(aFunc, -5.0, 5.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 2u);
  EXPECT_NEAR(aResult.Roots[0], -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, FindAllRoots_ThreeRoots)
{
  // f(x) = (x - 1)(x - 2)(x - 3) = x^3 - 6x^2 + 11x - 6
  MathTest::Polynomial aFunc({-6.0, 11.0, -6.0, 1.0});

  auto aResult = MathRoot::FindAllRoots(aFunc, 0.0, 4.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 3u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 3.0, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, FindAllRoots_SineFunction)
{
  // f(x) = sin(x), roots at 0, pi, 2*pi, 3*pi in [0, 10]
  MathTest::Sine aSine;

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples  = 200;
  aConfig.FTolerance = 1e-10;

  auto aResult = MathRoot::FindAllRoots(aSine, 0.0, 10.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 4u); // 0, pi, 2*pi, 3*pi

  EXPECT_NEAR(aResult.Roots[0], 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], MathUtils::THE_PI, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 2.0 * MathUtils::THE_PI, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[3], 3.0 * MathUtils::THE_PI, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, FindAllRoots_WithOffset)
{
  // f(x) = x^2, find roots of f(x) - 4 = 0, i.e., x^2 = 4
  // Roots at x = -2 and x = 2
  MathTest::Polynomial aFunc({0.0, 0.0, 1.0});

  MathRoot::MultipleConfig aConfig;
  aConfig.Offset = 4.0;

  auto aResult = MathRoot::FindAllRoots(aFunc, -5.0, 5.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 2u);
  EXPECT_NEAR(aResult.Roots[0], -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, FindAllRoots_CloseRoots)
{
  // f(x) = (x - 1)(x - 1.01) = x^2 - 2.01x + 1.01
  // Two close roots at x = 1 and x = 1.01
  MathTest::Polynomial aFunc({1.01, -2.01, 1.0});

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples  = 500;
  aConfig.XTolerance = 1e-4;

  auto aResult = MathRoot::FindAllRoots(aFunc, 0.0, 2.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 2u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, 1e-3);
  EXPECT_NEAR(aResult.Roots[1], 1.01, 1e-3);
}

TEST(MathRoot_Multiple, FindAllRoots_NullFunction)
{
  // f(x) = 0 (constant zero function)
  MathTest::Constant aFunc(0.0);

  MathRoot::MultipleConfig aConfig;
  aConfig.NullTolerance = 1e-10;

  auto aResult = MathRoot::FindAllRoots(aFunc, -1.0, 1.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.IsAllNull);
}

TEST(MathRoot_Multiple, FindAllRoots_LambdaFunction)
{
  // f(x) = cos(x) - 0.5, roots where cos(x) = 0.5
  auto aFunc = MathUtils::MakeScalar([](double x, double& y) {
    y = std::cos(x) - 0.5;
    return true;
  });

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples = 100;

  auto aResult = MathRoot::FindAllRoots(aFunc, 0.0, 2.0 * MathUtils::THE_PI, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 2u);
  // cos(x) = 0.5 at x = pi/3 and x = 5*pi/3
  EXPECT_NEAR(aResult.Roots[0], MathUtils::THE_PI / 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 5.0 * MathUtils::THE_PI / 3.0, THE_TOLERANCE);
}

//=================================================================================================
// FindAllRootsWithDerivative Tests
//=================================================================================================

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_ThreeRoots)
{
  // f(x) = (x - 1)(x - 2)(x - 3)
  MathTest::Polynomial aFunc({-6.0, 11.0, -6.0, 1.0});

  auto aResult = MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 4.0);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 3u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 3.0, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_DoubleRoot)
{
  // f(x) = (x - 2)^2 = x^2 - 4x + 4, double root at x = 2
  // This is a tangent root (touches zero without crossing)
  MathTest::Polynomial aFunc({4.0, -4.0, 1.0});

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples  = 100;
  aConfig.FTolerance = 1e-8;

  auto aResult = MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 4.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  // Should find the double root (or detect it as near-zero extremum)
  EXPECT_GE(aResult.NbRoots(), 1);
  if (aResult.NbRoots() > 0)
  {
    EXPECT_NEAR(aResult.Roots[0], 2.0, 1e-4);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_SineFunction)
{
  // f(x) = sin(x) with derivative cos(x)
  class SineWithDerivative
  {
  public:
    bool Value(double theX, double& theY) const
    {
      theY = std::sin(theX);
      return true;
    }

    bool Values(double theX, double& theY, double& theDY) const
    {
      theY  = std::sin(theX);
      theDY = std::cos(theX);
      return true;
    }
  };

  SineWithDerivative aSine;

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples = 200;

  auto aResult = MathRoot::FindAllRootsWithDerivative(aSine, 0.0, 7.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 3u); // 0, pi, 2*pi

  EXPECT_NEAR(aResult.Roots[0], 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], MathUtils::THE_PI, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 2.0 * MathUtils::THE_PI, THE_TOLERANCE);
}

//=================================================================================================
// Polynomial roots and clustered tangential roots
//=================================================================================================

TEST(MathRoot_Multiple, CompareWithReference_Polynomial)
{
  // All roots of polynomial have a near zero residual
  // f(x) = x^3 - 6x^2 + 11x - 6 = (x-1)(x-2)(x-3)
  MathTest::Polynomial aFunc({-6.0, 11.0, -6.0, 1.0});

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples  = 50;
  aConfig.XTolerance = 1e-10;
  aConfig.FTolerance = 1e-10;

  auto aResult = MathRoot::FindAllRoots(aFunc, 0.5, 3.5, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 3u);

  // Verify function value at roots is close to zero
  for (size_t i = 0; i < aResult.NbRoots(); ++i)
  {
    double aValue = 0.0;
    aFunc.Value(aResult.Roots[i], aValue);
    EXPECT_NEAR(aValue, 0.0, 1e-9);
  }
}

TEST(MathRoot_Multiple, CompareWithReference_HigherDegree)
{
  // f(x) = x^4 - 10x^2 + 9 = (x^2-1)(x^2-9) = (x-1)(x+1)(x-3)(x+3)
  // Roots at -3, -1, 1, 3
  MathTest::Polynomial aFunc({9.0, 0.0, -10.0, 0.0, 1.0});

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples = 100;

  auto aResult = MathRoot::FindAllRoots(aFunc, -5.0, 5.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 4u);

  EXPECT_NEAR(aResult.Roots[0], -3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], -1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[2], 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[3], 3.0, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, ClusteredTangentialRootsSparseSampling)
{
  // (x - 1.003)^2 * (x - 1.007)^2 has two double roots closer than initial sample step.
  auto aFunc = MathUtils::MakeScalarWithDerivative([](double theX, double& theF, double& theD) {
    const double aD1 = theX - 1.003;
    const double aD2 = theX - 1.007;
    theF             = aD1 * aD1 * aD2 * aD2;
    theD             = 2.0 * aD1 * aD2 * (aD1 + aD2);
    return true;
  });

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples     = 4;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-12;
  aConfig.NullTolerance = 1.0e-12;

  auto aResult = MathRoot::FindAllRootsWithDerivative(aFunc, 0.99, 1.02, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_FALSE(aResult.IsAllNull);
  ASSERT_EQ(aResult.NbRoots(), 2u);

  EXPECT_NEAR(aResult.Roots[0], 1.003, 1.0e-8);
  EXPECT_NEAR(aResult.Roots[1], 1.007, 1.0e-8);
}

TEST(MathRoot_Multiple, FindAllRoots_ExplicitSampleCount)
{
  MathTest::Polynomial aFunc({-4.0, 0.0, 1.0}); // x^2 - 4

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples = 50;
  auto aResult      = MathRoot::FindAllRoots(aFunc, -5.0, 5.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 2u);
  EXPECT_NEAR(aResult.Roots[0], -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Roots[1], 2.0, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, FindAllRoots_Exponential)
{
  // f(x) = exp(x) - 2, root at ln(2) ~= 0.693
  auto aFunc = MathUtils::MakeScalar([](double x, double& y) {
    y = std::exp(x) - 2.0;
    return true;
  });

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples = 50;
  auto aResult      = MathRoot::FindAllRoots(aFunc, -1.0, 2.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 1u);
  EXPECT_NEAR(aResult.Roots[0], std::log(2.0), THE_TOLERANCE);
}

//=================================================================================================
// Tests for negative extrema probe direction fix (BUG 1)
//=================================================================================================

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_NegativeExtrema_BothProbeDirections)
{
  // f(x) = -(x-1)(x-3) = -x^2+4x-3, has a maximum at x=2 with value 1.
  // Shifted by offset=1: g(x) = f(x)-1 = -x^2+4x-4 = -(x-2)^2
  // Root at x=2 (double root at the extremum).
  // This exercises the negative extrema detection path where the second probe
  // must try the opposite direction (aMidX + aDx) to detect the extremum.
  auto aFunc = MathUtils::MakeScalarWithDerivative([](double theX, double& theY, double& theDY) {
    theY  = -(theX - 1.0) * (theX - 3.0);
    theDY = -2.0 * theX + 4.0;
    return true;
  });

  MathRoot::MultipleConfig aConfig;
  aConfig.Offset = 1.0;

  auto aResult = MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 4.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_GE(aResult.NbRoots(), 1);
  // The root at x=2 should be found
  bool isFound = false;
  for (size_t i = 0; i < aResult.NbRoots(); ++i)
  {
    if (std::abs(aResult.Roots[i] - 2.0) < THE_TOLERANCE)
    {
      isFound = true;
      break;
    }
  }
  EXPECT_TRUE(isFound) << "Root at x=2 (negative extremum touching zero) should be found";
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_NegativeExtrema_AsymmetricRoots)
{
  // f(x) = -sin(x), on [0, 2*pi].
  // Shifted by offset=-0.5: g(x) = -sin(x)+0.5, roots where sin(x)=0.5
  // Roots at x = pi/6, 5*pi/6.
  // The negative extremum near x=pi/2 (where -sin is minimized) must probe
  // both directions to trigger rediscretization.
  auto aFunc = MathUtils::MakeScalarWithDerivative([](double theX, double& theY, double& theDY) {
    theY  = -std::sin(theX);
    theDY = -std::cos(theX);
    return true;
  });

  MathRoot::MultipleConfig aConfig;
  aConfig.Offset     = -0.5;
  aConfig.FTolerance = 1.0e-12;

  auto aResult = MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 2.0 * MathUtils::THE_PI, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 2);
  if (aResult.NbRoots() == 2)
  {
    EXPECT_NEAR(aResult.Roots[0], MathUtils::THE_PI / 6.0, THE_TOLERANCE);
    EXPECT_NEAR(aResult.Roots[1], 5.0 * MathUtils::THE_PI / 6.0, THE_TOLERANCE);
  }
}

//=================================================================================================
// Tests for exact zero sample bracketing fix (BUG 2)
//=================================================================================================

TEST(MathRoot_Multiple, FindAllRoots_ExactZeroAtSample)
{
  // f(x) = x * (x - 1), roots at x=0 and x=1.
  // With 20 samples on [0, 2], sample step = 0.1, so x=0 and x=1 are exact sample points.
  // The zero-at-sample bracket logic should correctly identify these roots.
  MathTest::Polynomial aFunc({0.0, -1.0, 1.0});

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples = 10;
  auto aResult      = MathRoot::FindAllRoots(aFunc, 0.0, 2.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_GE(aResult.NbRoots(), 2);

  bool isZeroFound = false;
  bool isOneFound  = false;
  for (size_t i = 0; i < aResult.NbRoots(); ++i)
  {
    if (std::abs(aResult.Roots[i]) < THE_TOLERANCE)
    {
      isZeroFound = true;
    }
    if (std::abs(aResult.Roots[i] - 1.0) < THE_TOLERANCE)
    {
      isOneFound = true;
    }
  }
  EXPECT_TRUE(isZeroFound) << "Root at x=0 (exact zero at sample) should be found";
  EXPECT_TRUE(isOneFound) << "Root at x=1 (exact zero at sample) should be found";
}

TEST(MathRoot_Multiple, FindAllRoots_ExactZeroWithSignChange)
{
  // f(x) = x, single root at x=0.
  // With sufficient samples on [-1, 1], x=0 may be an exact sample point.
  // The fixed bracketing (left = x - dx/2, right = x + dx/2) should detect
  // the sign change and refine the root.
  auto aFunc = MathUtils::MakeScalar([](double theX, double& theY) {
    theY = theX;
    return true;
  });

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples = 10;
  auto aResult      = MathRoot::FindAllRoots(aFunc, -1.0, 1.0, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_GE(aResult.NbRoots(), 1);

  bool isFound = false;
  for (size_t i = 0; i < aResult.NbRoots(); ++i)
  {
    if (std::abs(aResult.Roots[i]) < THE_TOLERANCE)
    {
      isFound = true;
      break;
    }
  }
  EXPECT_TRUE(isFound) << "Root at x=0 should be found when it is an exact zero at a sample point";
}

//=================================================================================================

TEST(MathRoot_Multiple, InvalidBoundsAndSampleCountsAreRejectedBeforeSampling)
{
  MathTest::Polynomial     aFunc({-1.0, 1.0});
  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples = 1;
  EXPECT_EQ(MathRoot::FindAllRoots(aFunc, 0.0, 2.0, aConfig).Status,
            MathRoot::Status::InvalidInput);

  aConfig.NbSamples = 20;
  EXPECT_EQ(MathRoot::FindAllRoots(aFunc, 2.0, 0.0, aConfig).Status,
            MathRoot::Status::InvalidInput);
  EXPECT_EQ(
    MathRoot::FindAllRoots(aFunc, 0.0, std::numeric_limits<double>::infinity(), aConfig).Status,
    MathRoot::Status::InvalidInput);

  const MathRoot::AllRootsResult anAllResult =
    MathRoot::FindAllRootsWithIntervals(aFunc, 0.0, 2.0, 1);
  EXPECT_EQ(anAllResult.Status, MathRoot::Status::InvalidInput);
}

TEST(MathRoot_Multiple, ValueOnlySearchDoesNotClaimUnsampledTangentialRoot)
{
  const double aRoot = std::sqrt(2.0) / 4.0;
  auto         aFunc = MathUtils::MakeScalar([&](double theX, double& theY) {
    const double aDx = theX - aRoot;
    theY             = aDx * aDx;
    return true;
  });

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples                      = 2;
  aConfig.FTolerance                     = 1.0e-14;
  const MathRoot::MultipleResult aResult = MathRoot::FindAllRoots(aFunc, 0.0, 1.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbRoots(), 0);
}

TEST(MathRoot_Multiple, FailedRefinementIsPropagatedAndEarlierRootsArePreserved)
{
  class FailOnSecondBracket
  {
  public:
    bool Value(double theX, double& theY)
    {
      ++myCalls;
      if (myCalls > 21 && theX > 0.0)
      {
        return false;
      }
      theY = (theX + 0.5) * (theX - 0.37);
      return true;
    }

  private:
    int myCalls = 0;
  } aFunc;

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples                      = 2;
  const MathRoot::MultipleResult aResult = MathRoot::FindAllRoots(aFunc, -1.0, 1.0, aConfig);
  EXPECT_EQ(aResult.Status, MathRoot::Status::CallbackError);
  ASSERT_EQ(aResult.NbRoots(), 1);
  EXPECT_NEAR(aResult.Roots[0], -0.5, THE_TOLERANCE);
}

TEST(MathRoot_Multiple, NonFiniteSampleOutputIsNumericalError)
{
  auto aFunc = MathUtils::MakeScalar([](double, double& theY) {
    theY = std::numeric_limits<double>::quiet_NaN();
    return true;
  });
  EXPECT_EQ(MathRoot::FindAllRoots(aFunc, 0.0, 1.0).Status, MathRoot::Status::NumericalError);
}

TEST(MathRoot_Multiple, CallbackRefusalIsCallbackError)
{
  auto aFunc = MathUtils::MakeScalar([](double, double&) { return false; });
  EXPECT_EQ(MathRoot::FindAllRoots(aFunc, 0.0, 1.0).Status, MathRoot::Status::CallbackError);
  EXPECT_EQ(MathRoot::FindAllRootsWithIntervals(aFunc, 0.0, 1.0, 20).Status,
            MathRoot::Status::CallbackError);
}

TEST(MathRoot_Multiple, DerivativeCallbackRefusalIsCallbackError)
{
  class RefusingDerivativeFunc
  {
  public:
    bool Value(double theX, double& theY) const
    {
      const double aDx = theX - 0.37;
      theY             = aDx * aDx;
      return true;
    }

    bool Values(double, double&, double&) const { return false; }
  } aFunc;

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples  = 10;
  aConfig.FTolerance = 1.0e-12;
  EXPECT_EQ(MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 1.0, aConfig).Status,
            MathRoot::Status::CallbackError);
}

//=================================================================================================
// Roots of polynomials and elementary functions with derivatives
//=================================================================================================

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_QuadraticToleranceLevels)
{
  MathTest::Polynomial aFunc({-4.0, 0.0, 1.0});
  for (const double aTolerance : {1.0e-3, 1.0e-10, 1.0e-12})
  {
    const MathRoot::MultipleResult aResult =
      MathRoot::FindAllRootsWithDerivative(aFunc, -5.0, 5.0, rootConfig(20, aTolerance));
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_FALSE(aResult.IsAllNull);
    ASSERT_EQ(aResult.NbRoots(), 2u);
    EXPECT_NEAR(aResult.Roots[0], -2.0, 1.0e-8);
    EXPECT_NEAR(aResult.Roots[1], 2.0, 1.0e-8);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_CubicSampleCounts)
{
  MathTest::Polynomial aFunc({-6.0, 11.0, -6.0, 1.0});
  for (const size_t aNbSamples : {size_t(5), size_t(30), size_t(100)})
  {
    const MathRoot::MultipleResult aResult =
      MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 4.0, rootConfig(aNbSamples, 1.0e-10));
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_FALSE(aResult.IsAllNull);
    ASSERT_EQ(aResult.NbRoots(), 3u);
    EXPECT_NEAR(aResult.Roots[0], 1.0, 1.0e-8);
    EXPECT_NEAR(aResult.Roots[1], 2.0, 1.0e-8);
    EXPECT_NEAR(aResult.Roots[2], 3.0, 1.0e-8);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_QuarticFourRoots)
{
  // (x - 1)(x - 2)(x - 3)(x - 4)
  MathTest::Polynomial           aFunc({24.0, -50.0, 35.0, -10.0, 1.0});
  const MathRoot::MultipleResult aResult =
    MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 5.0, rootConfig(40, 1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_FALSE(aResult.IsAllNull);
  ASSERT_EQ(aResult.NbRoots(), 4u);
  EXPECT_NEAR(aResult.Roots[0], 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Roots[1], 2.0, 1.0e-8);
  EXPECT_NEAR(aResult.Roots[2], 3.0, 1.0e-8);
  EXPECT_NEAR(aResult.Roots[3], 4.0, 1.0e-8);
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_SineOverOnePeriod)
{
  SineWithSlope                  aFunc;
  const MathRoot::MultipleResult aResult =
    MathRoot::FindAllRootsWithDerivative(aFunc,
                                         0.0,
                                         2.0 * MathUtils::THE_PI,
                                         rootConfig(50, 1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_FALSE(aResult.IsAllNull);
  ASSERT_EQ(aResult.NbRoots(), 3u);
  for (size_t i = 0; i < aResult.NbRoots(); ++i)
  {
    EXPECT_NEAR(aResult.Roots[i], static_cast<double>(i) * MathUtils::THE_PI, 1.0e-8);
    EXPECT_NEAR(std::sin(aResult.Roots[i]), 0.0, 1.0e-8);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_LinearRootPositions)
{
  // 2x - 4 with root inside, in a narrow range, and at either bound.
  MathTest::Polynomial aFunc({-4.0, 2.0});
  for (const auto& [aLower, anUpper] :
       {std::pair(0.0, 4.0), std::pair(1.9, 2.1), std::pair(2.0, 4.0), std::pair(0.0, 2.0)})
  {
    const MathRoot::MultipleResult aResult =
      MathRoot::FindAllRootsWithDerivative(aFunc, aLower, anUpper, rootConfig(10, 1.0e-10));
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_FALSE(aResult.IsAllNull);
    ASSERT_EQ(aResult.NbRoots(), 1u) << "[" << aLower << ", " << anUpper << "]";
    EXPECT_NEAR(aResult.Roots[0], 2.0, 1.0e-10);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_NullAndRootFreeFunctions)
{
  MathTest::Polynomial     aZero({0.0});
  MathRoot::MultipleConfig aConfig = rootConfig(10, 1.0e-10);
  aConfig.NullTolerance            = 1.0e-6;
  const MathRoot::MultipleResult aNull =
    MathRoot::FindAllRootsWithDerivative(aZero, -2.0, 2.0, aConfig);
  ASSERT_TRUE(aNull.IsDone());
  EXPECT_TRUE(aNull.IsAllNull);

  MathTest::Polynomial           aPositive({1.0, 0.0, 1.0});
  const MathRoot::MultipleResult aNoRoots =
    MathRoot::FindAllRootsWithDerivative(aPositive, -5.0, 5.0, rootConfig(20, 1.0e-10));
  ASSERT_TRUE(aNoRoots.IsDone());
  EXPECT_FALSE(aNoRoots.IsAllNull);
  EXPECT_EQ(aNoRoots.NbRoots(), 0u);
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_ReversedRangeIsRejected)
{
  MathTest::Polynomial aFunc({-4.0, 0.0, 1.0});
  EXPECT_EQ(MathRoot::FindAllRootsWithDerivative(aFunc, 5.0, -5.0, rootConfig(20, 1.0e-10)).Status,
            MathRoot::Status::InvalidInput);
}

TEST(MathRoot_Multiple, RelativeXTolerance_SeparatesRootsFarFromZero)
{
  // Two roots 1e-4 apart near 1e6, both inside one sampling step.
  struct PairFunction
  {
    bool Value(double theX, double& theF)
    {
      double aSlope = 0.0;
      return Values(theX, theF, aSlope);
    }

    bool Values(double theX, double& theF, double& theDF)
    {
      const double aT = theX - 1.0e6 - 0.47;
      theF            = aT * (aT - 1.0e-4);
      theDF           = 2.0 * aT - 1.0e-4;
      return true;
    }
  } aFunc;

  MathRoot::MultipleConfig aConfig = rootConfig(20, 1.0e-9);
  aConfig.FTolerance               = 1.0e-14;
  // By default smallest distance of two roots is 2e-4 here.
  EXPECT_EQ(MathRoot::FindAllRootsWithDerivative(aFunc, 1.0e6, 1.0e6 + 1.0, aConfig).NbRoots(), 1u);

  // A zero tolerance is raised to machine epsilon.
  for (const double aTolerance : {1.0e-13, 0.0})
  {
    aConfig.RelativeXTolerance = aTolerance;
    const MathRoot::MultipleResult aResult =
      MathRoot::FindAllRootsWithDerivative(aFunc, 1.0e6, 1.0e6 + 1.0, aConfig);
    ASSERT_TRUE(aResult.IsDone()) << aTolerance;
    ASSERT_EQ(aResult.NbRoots(), 2u) << aTolerance;
    EXPECT_NEAR(aResult[0] - 1.0e6, 0.47, 1.0e-8);
    EXPECT_NEAR(aResult[1] - 1.0e6, 0.4701, 1.0e-8);
  }

  aConfig.RelativeXTolerance = -1.0;
  EXPECT_EQ(MathRoot::FindAllRootsWithDerivative(aFunc, 1.0e6, 1.0e6 + 1.0, aConfig).Status,
            MathUtils::Status::InvalidInput);
}

TEST(MathRoot_Multiple, ZeroTolerances_SearchOfExtremumEnds)
{
  // Minimum is just below zero, and callback fails if search does not end. Centers keep away from
  // bounds because extrema are searched at inner samples only.
  struct ValleyFunction
  {
    double Center;
    size_t NbCalls = 0;

    bool Value(double theX, double& theF)
    {
      double aSlope = 0.0;
      return Values(theX, theF, aSlope);
    }

    bool Values(double theX, double& theF, double& theDF)
    {
      const double aT = theX - Center;
      theF            = aT * aT - 1.0e-9;
      theDF           = 2.0 * aT;
      return ++NbCalls < 10000;
    }
  };

  MathRoot::MultipleConfig aConfig = rootConfig(10, 0.0);
  aConfig.RelativeXTolerance       = 0.0;
  for (size_t anIndex = 0; anIndex < 1000; ++anIndex)
  {
    ValleyFunction                 aFunc{2.0 + 0.0488 * static_cast<double>(anIndex)};
    const MathRoot::MultipleResult aResult =
      MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 53.0, aConfig);
    ASSERT_TRUE(aResult.IsDone()) << aFunc.Center;
    EXPECT_EQ(aResult.NbRoots(), 2u) << aFunc.Center;
  }
}

// (x - Center)^2 - HalfGap^2, multiplied by Sign.
struct ParabolaFunction
{
  double Center;
  double HalfGap;
  double Sign;

  bool Value(double theX, double& theF)
  {
    double aSlope = 0.0;
    return Values(theX, theF, aSlope);
  }

  bool Values(double theX, double& theF, double& theDF)
  {
    const double aT = theX - Center;
    theF            = Sign * (aT * aT - HalfGap * HalfGap);
    theDF           = Sign * 2.0 * aT;
    return true;
  }
};

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_RootsWithoutSignChangeNearBounds)
{
  // Roots are in first, middle and last of 20 sampling steps of length 1.
  const MathRoot::MultipleConfig aConfig = rootConfig(10, 1.0e-9);
  for (const double aStart : {0.0, 9.0, 19.0})
  {
    for (const double anOffset : {0.01, 0.2, 0.45, 0.5, 0.55, 0.8, 0.99})
    {
      for (const double aSign : {1.0, -1.0})
      {
        ParabolaFunction               aTangent{aStart + anOffset, 0.0, aSign};
        const MathRoot::MultipleResult aTouch =
          MathRoot::FindAllRootsWithDerivative(aTangent, 0.0, 20.0, aConfig);
        ASSERT_TRUE(aTouch.IsDone()) << aTangent.Center;
        ASSERT_EQ(aTouch.NbRoots(), 1u) << aTangent.Center;
        EXPECT_NEAR(aTouch[0], aTangent.Center, 1.0e-6);

        ParabolaFunction               aPair{aStart + anOffset, 0.001, aSign};
        const MathRoot::MultipleResult aCross =
          MathRoot::FindAllRootsWithDerivative(aPair, 0.0, 20.0, aConfig);
        ASSERT_TRUE(aCross.IsDone()) << aPair.Center;
        ASSERT_EQ(aCross.NbRoots(), 2u) << aPair.Center;
        EXPECT_NEAR(aCross[0], aPair.Center - 0.001, 1.0e-8);
        EXPECT_NEAR(aCross[1], aPair.Center + 0.001, 1.0e-8);
      }
    }
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_ExtremumBetweenSamplesWithoutRoot)
{
  // Function has same sign at extremum and at samples, so there is no root.
  const MathRoot::MultipleConfig aConfig = rootConfig(10, 1.0e-9);
  for (const double aCenter : {0.2, 0.45, 0.5, 9.5, 19.5, 19.55, 19.8})
  {
    class RaisedParabola
    {
    public:
      explicit RaisedParabola(double theCenter)
          : myParabola{theCenter, 0.0, 1.0}
      {
      }

      bool Value(double theX, double& theF)
      {
        double aSlope = 0.0;
        return Values(theX, theF, aSlope);
      }

      bool Values(double theX, double& theF, double& theDF)
      {
        myParabola.Values(theX, theF, theDF);
        theF += 1.0e-6;
        return true;
      }

    private:
      ParabolaFunction myParabola;
    } aFunc(aCenter);

    const MathRoot::MultipleResult aResult =
      MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 20.0, aConfig);
    ASSERT_TRUE(aResult.IsDone()) << aCenter;
    EXPECT_EQ(aResult.NbRoots(), 0u) << aCenter;
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_ShiftedTarget)
{
  // x^2 - 4 - (-3) has two simple roots.
  constexpr double               aTolerance = Precision::PConfusion();
  MathTest::Polynomial           aFunc({-4.0, 0.0, 1.0});
  const MathRoot::MultipleResult aResult =
    MathRoot::FindAllRootsWithDerivative(aFunc, -2.0, 2.0, rootConfig(20, aTolerance, -3.0));

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots(), 2u);
  EXPECT_NEAR(aResult.Roots[0], -1.0, aTolerance);
  EXPECT_NEAR(aResult.Roots[1], 1.0, aTolerance);
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_SampledRootAndReturnCrossing)
{
  for (const bool isReversed : {false, true})
  {
    for (const double aTarget : {0.0, 2.0})
    {
      ReturnCrossingFunction         aFunc(aTarget, isReversed);
      const MathRoot::MultipleResult aRoots =
        MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 1.0, rootConfig(10, 1.0e-12, aTarget));
      ASSERT_TRUE(aRoots.IsDone());
      ASSERT_EQ(aRoots.NbRoots(), 2u);
      EXPECT_NEAR(aRoots.Roots[0], isReversed ? 0.99 : 0.0, 1.0e-8);
      EXPECT_NEAR(aRoots.Roots[1], isReversed ? 1.0 : 0.01, 1.0e-8);
    }
  }

  auto aMaximum = MathUtils::MakeScalarWithDerivative([](double theX, double& theF, double& theDF) {
    theF  = -(theX - 0.51) * (theX - 0.51);
    theDF = -2.0 * (theX - 0.51);
    return true;
  });
  const MathRoot::MultipleResult aNoRoots =
    MathRoot::FindAllRootsWithDerivative(aMaximum, 0.0, 1.0, rootConfig(10, 1.0e-12, 0.001));
  ASSERT_TRUE(aNoRoots.IsDone());
  EXPECT_EQ(aNoRoots.NbRoots(), 0u);

  // The second root rounds to the sampled upper bound.
  ReturnCrossingFunction   aClose(0.0, true, Precision::Computational() * 0.25);
  MathRoot::MultipleConfig aConfig = rootConfig(10, 0.0);
  aConfig.XTolerance               = Precision::PConfusion();
  const MathRoot::MultipleResult aMerged =
    MathRoot::FindAllRootsWithDerivative(aClose, 0.0, 1.0, aConfig);
  ASSERT_TRUE(aMerged.IsDone());
  ASSERT_EQ(aMerged.NbRoots(), 1u);
  EXPECT_EQ(aMerged.Roots[0], 1.0);
}

TEST(MathRoot_Multiple, CallbackFailureIsNotAResult)
{
  for (const bool isNonFinite : {false, true})
  {
    auto aFunc =
      MathUtils::MakeScalarWithDerivative([isNonFinite](double, double& theF, double& theDF) {
        theF  = std::numeric_limits<double>::quiet_NaN();
        theDF = 0.0;
        return isNonFinite;
      });
    const MathRoot::Status anExpected =
      isNonFinite ? MathRoot::Status::NumericalError : MathRoot::Status::CallbackError;

    EXPECT_EQ(
      MathRoot::FindAllRootsWithIntervals(aFunc, 0.0, 1.0, 3, 1.0e-8, 1.0e-8, 1.0e-8).Status,
      anExpected);
    EXPECT_EQ(MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 1.0, rootConfig(10, 1.0e-8)).Status,
              anExpected);
  }
}

TEST(MathRoot_Multiple, InteriorDerivativeFailureIsNotAnEmptySuccess)
{
  for (const bool isNonFinite : {false, true})
  {
    bool hasFailed = false;
    auto aFunc     = MathUtils::MakeScalarWithDerivative(
      [&hasFailed, isNonFinite](double theX, double& theF, double& theDF) {
        theF  = (theX - 0.51) * (theX - 0.51) + 0.001;
        theDF = 2.0 * (theX - 0.51);
        if (std::abs(theX - 0.51) < 1.0e-8)
        {
          hasFailed = true;
          theDF     = std::numeric_limits<double>::quiet_NaN();
          return isNonFinite;
        }
        return true;
      });

    const MathRoot::MultipleResult aResult =
      MathRoot::FindAllRootsWithDerivative(aFunc, 0.0, 1.0, rootConfig(10, 1.0e-12));
    EXPECT_TRUE(hasFailed);
    EXPECT_FALSE(aResult.IsDone());
  }
}

//=================================================================================================
// FindAllRootsWithIntervals
//=================================================================================================

TEST(MathRoot_Multiple, FindAllRootsWithIntervals_Cubic)
{
  MathTest::Polynomial aFunc({-6.0, 11.0, -6.0, 1.0});

  struct Case
  {
    size_t NbSamples;
    double Tolerance;
    double NullTolerance;
  };

  for (const Case& aCase : {Case{21, 1.0e-6, 1.0e-8},
                            Case{101, 1.0e-8, 1.0e-10},
                            Case{5, 1.0e-4, 1.0e-6},
                            Case{21, 1.0e-2, 1.0e-4},
                            Case{21, 1.0e-4, 1.0e-6},
                            Case{21, 1.0e-8, 1.0e-10}})
  {
    const MathRoot::AllRootsResult aResult =
      MathRoot::FindAllRootsWithIntervals(aFunc,
                                          0.0,
                                          5.0,
                                          aCase.NbSamples,
                                          aCase.Tolerance,
                                          aCase.Tolerance,
                                          aCase.NullTolerance);
    ASSERT_TRUE(aResult.IsDone()) << aCase.NbSamples << " " << aCase.Tolerance;
    EXPECT_EQ(aResult.NbIntervals(), 0u);
    ASSERT_EQ(aResult.NbRoots(), 3u) << aCase.NbSamples << " " << aCase.Tolerance;
    for (size_t i = 0; i < aResult.NbRoots(); ++i)
    {
      EXPECT_NEAR(aResult.Roots.Value(i), static_cast<double>(i + 1), 1.0e-4);
    }
  }

  const MathRoot::AllRootsResult anEmpty =
    MathRoot::FindAllRootsWithIntervals(aFunc, 10.0, 20.0, 11, 1.0e-6, 1.0e-6, 1.0e-8);
  ASSERT_TRUE(anEmpty.IsDone());
  EXPECT_EQ(anEmpty.NbRoots(), 0u);
  EXPECT_EQ(anEmpty.NbIntervals(), 0u);
}

TEST(MathRoot_Multiple, FindAllRootsWithIntervals_Quadratic)
{
  // (x - 1.5)^2 - 0.25 = (x - 1)(x - 2)
  MathTest::Polynomial aFunc({2.0, -3.0, 1.0});

  struct Case
  {
    double Lower;
    double Upper;
    size_t NbSamples;
    double Tolerance;
    double NullTolerance;
  };

  for (const Case& aCase : {Case{0.0, 3.0, 16, 1.0e-6, 1.0e-8},
                            Case{0.0, 3.0, 31, 1.0e-10, 1.0e-12},
                            Case{0.5, 2.5, 21, 1.0e-6, 1.0e-8}})
  {
    const MathRoot::AllRootsResult aResult =
      MathRoot::FindAllRootsWithIntervals(aFunc,
                                          aCase.Lower,
                                          aCase.Upper,
                                          aCase.NbSamples,
                                          aCase.Tolerance,
                                          aCase.Tolerance,
                                          aCase.NullTolerance);
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_EQ(aResult.NbRoots(), 2u);
    EXPECT_NEAR(aResult.Roots.Value(0), 1.0, 1.0e-4);
    EXPECT_NEAR(aResult.Roots.Value(1), 2.0, 1.0e-4);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithIntervals_Sine)
{
  SineWithSlope aFunc;

  const MathRoot::AllRootsResult aNarrow =
    MathRoot::FindAllRootsWithIntervals(aFunc, -1.0, 7.0, 41, 1.0e-6, 1.0e-6, 1.0e-8);
  ASSERT_TRUE(aNarrow.IsDone());
  ASSERT_EQ(aNarrow.NbRoots(), 3u);
  for (size_t i = 0; i < aNarrow.NbRoots(); ++i)
  {
    EXPECT_NEAR(aNarrow.Roots.Value(i), static_cast<double>(i) * MathUtils::THE_PI, 1.0e-4);
  }

  const MathRoot::AllRootsResult aWide =
    MathRoot::FindAllRootsWithIntervals(aFunc, -10.0, 10.0, 81, 1.0e-6, 1.0e-6, 1.0e-8);
  ASSERT_TRUE(aWide.IsDone());
  ASSERT_EQ(aWide.NbRoots(), 7u);
  for (size_t i = 0; i < aWide.NbRoots(); ++i)
  {
    EXPECT_NEAR(aWide.Roots.Value(i), (static_cast<double>(i) - 3.0) * MathUtils::THE_PI, 1.0e-4);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithIntervals_NullIntervals)
{
  PlateauFunction                aPlateau;
  const MathRoot::AllRootsResult aResult =
    MathRoot::FindAllRootsWithIntervals(aPlateau, 0.0, 6.0, 31, 1.0e-6, 1.0e-6, 1.0e-6);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbIntervals(), 1u);
  const MathRoot::NullInterval& anInterval = aResult.NullIntervals.Value(0);
  EXPECT_NEAR(anInterval.A, 2.0, 1.0e-3);
  EXPECT_NEAR(anInterval.B, 4.0, 1.0e-3);
  EXPECT_LT(anInterval.A, anInterval.B);
  EXPECT_GE(anInterval.A, 0.0);
  EXPECT_LE(anInterval.B, 6.0);

  MathTest::Polynomial           aZero({0.0});
  const MathRoot::AllRootsResult aNull =
    MathRoot::FindAllRootsWithIntervals(aZero, 0.0, 1.0, 11, 1.0e-6, 1.0e-6, 1.0e-6);
  ASSERT_TRUE(aNull.IsDone());
  ASSERT_EQ(aNull.NbIntervals(), 1u);
  EXPECT_NEAR(aNull.NullIntervals.Value(0).A, 0.0, 1.0e-3);
  EXPECT_NEAR(aNull.NullIntervals.Value(0).B, 1.0, 1.0e-3);
}

namespace
{
//! Scale * ((x - Center - 0.04)^2 - 1e-4) with its derivative.
struct ShiftedParabola
{
  double Center;
  double Scale;

  bool Value(const double theX, double& theF) const
  {
    const double aT = theX - Center - 0.04;
    theF            = Scale * (aT * aT - 1.0e-4);
    return true;
  }

  bool Values(const double theX, double& theF, double& theDF) const
  {
    theDF = Scale * 2.0 * (theX - Center - 0.04);
    return Value(theX, theF);
  }
};

//! Checks that two close roots between samples of equal sign are found.
void expectCloseRoots(const double theCenter, const double theScale)
{
  ShiftedParabola                aFunc{theCenter, theScale};
  const MathRoot::MultipleResult aResult =
    MathRoot::FindAllRootsWithDerivative(aFunc,
                                         theCenter - 10.0,
                                         theCenter + 10.0,
                                         rootConfig(100, 0.0));
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots(), 2u) << "center " << theCenter << ", scale " << theScale;
  EXPECT_NEAR(aResult.Roots.Value(0) - theCenter, 0.03, 1.0e-6);
  EXPECT_NEAR(aResult.Roots.Value(1) - theCenter, 0.05, 1.0e-6);
}
} // namespace

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_CloseRootsFarFromZero)
{
  for (const double aCenter : {0.0, 1.0e3, 1.0e4, 1.0e6})
  {
    expectCloseRoots(aCenter, 1.0);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_SmallAndLargeFunctionValues)
{
  for (const double aScale : {1.0e-200, 1.0e-10, 1.0e10})
  {
    expectCloseRoots(0.0, aScale);
  }
}

//=================================================================================================

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_RangeOfRoundingIsNotManyRoots)
{
  // Zero on [1.01, 2] except for rounding errors of (x + 1000) - 1000 - x.
  struct Function
  {
    bool Value(double theX, double& theF) const
    {
      theF = theX < 1.01 ? theX - 1.01 : ((theX + 1000.0) - 1000.0) - theX;
      return true;
    }

    bool Values(double theX, double& theF, double& theDF) const
    {
      theDF = theX < 1.01 ? 1.0 : 0.0;
      return Value(theX, theF);
    }
  } aFunction;

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples     = 10;
  aConfig.NullTolerance = 0.0;
  const MathRoot::MultipleResult aResult =
    MathRoot::FindAllRootsWithDerivative(aFunction, 1.0, 2.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_GE(aResult.NbRoots(), 1u);
  EXPECT_LE(aResult.NbRoots(), 3u);
  // All roots are in range where function is zero.
  EXPECT_GE(aResult[0], 1.01 - 1.0e-9);
  EXPECT_NEAR(aResult[aResult.NbRoots() - 1], 2.0, 1.0e-9);
}

//=================================================================================================

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_TouchingRootWithoutTolerance)
{
  // (x - 1/3)^2 in expanded form: its value at double root is a rounding error.
  DoubleRootAtThird aFunction;

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples     = 10;
  aConfig.FTolerance    = 0.0;
  aConfig.NullTolerance = 0.0;
  const MathRoot::MultipleResult aResult =
    MathRoot::FindAllRootsWithDerivative(aFunction, 0.0, 1.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots(), 1u);
  EXPECT_NEAR(aResult[0], 1.0 / 3.0, 1.0e-7);
}

//=================================================================================================

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_RootsCloserThanXToleranceAreOne)
{
  // Changes of sign at 0.5 and 0.5 + 3e-7.
  struct Function
  {
    bool Value(double theX, double& theF) const
    {
      theF = (theX - 0.5) * (theX - 0.5000003);
      return true;
    }

    bool Values(double theX, double& theF, double& theDF) const
    {
      theDF = 2.0 * theX - 1.0000003;
      return Value(theX, theF);
    }
  } aFunction;

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples     = 10;
  aConfig.XTolerance    = 1.0e-6;
  aConfig.FTolerance    = 0.0;
  aConfig.NullTolerance = 0.0;
  const MathRoot::MultipleResult aResult =
    MathRoot::FindAllRootsWithDerivative(aFunction, 0.0, 1.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots(), 1u);
  EXPECT_NEAR(aResult[0], 0.5, 1.0e-6);
}

//=================================================================================================

TEST(MathRoot_Multiple, FindAllRootsWithDerivative_TouchingRootWithZeroXTolerance)
{
  // (x - 1/3)^2 in expanded form: zero of derivative is exact, smallest value is not.
  DoubleRootAtThird aFunction;

  MathRoot::MultipleConfig aConfig;
  aConfig.NbSamples  = 10;
  aConfig.XTolerance = 0.0;
  const MathRoot::MultipleResult aResult =
    MathRoot::FindAllRootsWithDerivative(aFunction, 0.0, 1.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.NbRoots(), 1u);
  EXPECT_NEAR(aResult[0], 1.0 / 3.0, 1.0e-13);
}

TEST(MathRoot_Multiple, BothFindersAcceptTheSameInput)
{
  SineWithSlope aSine;
  const auto    aCheck = [&](double                          theLower,
                          double                          theUpper,
                          const MathRoot::MultipleConfig& theConfig,
                          MathRoot::Status                theStatus,
                          size_t                          theNbRoots) {
    const MathRoot::MultipleResult aValueOnly =
      MathRoot::FindAllRoots(aSine, theLower, theUpper, theConfig);
    const MathRoot::MultipleResult aWithSlope =
      MathRoot::FindAllRootsWithDerivative(aSine, theLower, theUpper, theConfig);
    EXPECT_EQ(aValueOnly.Status, theStatus);
    EXPECT_EQ(aWithSlope.Status, theStatus);
    EXPECT_EQ(aValueOnly.NbRoots(), theNbRoots);
    EXPECT_EQ(aWithSlope.NbRoots(), theNbRoots);
  };

  MathRoot::MultipleConfig aConfig;
  aConfig.XTolerance = 0.0;
  aCheck(1.0, 7.0, aConfig, MathRoot::Status::OK, 2);
  aCheck(1.0, 1.0, aConfig, MathRoot::Status::OK, 0);
  aCheck(0.0, 0.0, MathRoot::MultipleConfig(), MathRoot::Status::OK, 0); // all samples are zero

  aConfig.XTolerance = std::numeric_limits<double>::infinity();
  aCheck(1.0, 7.0, aConfig, MathRoot::Status::InvalidInput, 0);
}

TEST(MathRoot_Multiple, FindAllRootsWithIntervals_NullIntervalsMeetInOnePoint)
{
  // Function leaves band |f| <= 1e-10 only near x = 2.
  struct Function
  {
    bool Value(double theX, double& theF) const
    {
      theF = 1.1e-10 * std::max(0.0, 1.0 - std::abs(theX - 2.0));
      return true;
    }
  } aFunction;

  const MathRoot::AllRootsResult aResult =
    MathRoot::FindAllRootsWithIntervals(aFunction, 0.0, 4.0, 5, 1.0e-10, 1.0e-12, 1.0e-10);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  EXPECT_EQ(aResult.NbRoots(), 0u);
  ASSERT_EQ(aResult.NbIntervals(), 2u);
  EXPECT_DOUBLE_EQ(aResult.NullIntervals.Value(0).A, 0.0);
  EXPECT_NEAR(aResult.NullIntervals.Value(0).B, 2.0, 0.1);
  EXPECT_NEAR(aResult.NullIntervals.Value(1).A, 2.0, 0.1);
  EXPECT_DOUBLE_EQ(aResult.NullIntervals.Value(1).B, 4.0);
}

TEST(MathRoot_Multiple, FindAllRootsWithIntervals_MiddleWithinValueTolerance_DoesNotSplit)
{
  // Function is zero on samples and exceeds 1e-7 by 3e-10 in middle of one step.
  struct Function
  {
    bool Value(double theX, double& theF) const
    {
      theF = 1.003e-7 * std::max(0.0, 1.0 - 2.0 * std::abs(theX - 1.5));
      return true;
    }
  } aFunction;

  const MathRoot::AllRootsResult aResult =
    MathRoot::FindAllRootsWithIntervals(aFunction, 0.0, 3.0, 4, 1.0e-10, 1.0e-7, 1.0e-7);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  ASSERT_EQ(aResult.NbIntervals(), 1u);
  EXPECT_DOUBLE_EQ(aResult.NullIntervals.Value(0).A, 0.0);
  EXPECT_DOUBLE_EQ(aResult.NullIntervals.Value(0).B, 3.0);
}

TEST(MathRoot_Multiple, FindAllRootsWithIntervals_RootsOnNeighbouringSamples_AreNoNullInterval)
{
  // Both functions are zero on neighbouring samples but not between them.
  struct Parabola
  {
    bool Value(double theX, double& theF) const
    {
      theF = (theX - 0.4) * (theX - 0.6);
      return true;
    }
  } aParabola;

  struct Sine
  {
    bool Value(double theX, double& theF) const
    {
      theF = std::sin(10.0 * M_PI * theX);
      return true;
    }
  } aSine;

  const MathRoot::AllRootsResult aPair =
    MathRoot::FindAllRootsWithIntervals(aParabola, 0.0, 1.0, 6);
  ASSERT_EQ(aPair.Status, MathRoot::Status::OK);
  EXPECT_EQ(aPair.NbIntervals(), 0u);
  ASSERT_EQ(aPair.NbRoots(), 2u);
  EXPECT_NEAR(aPair.Roots.Value(0), 0.4, 1.0e-9);
  EXPECT_NEAR(aPair.Roots.Value(1), 0.6, 1.0e-9);

  const MathRoot::AllRootsResult aRow = MathRoot::FindAllRootsWithIntervals(aSine, 0.0, 1.0, 11);
  ASSERT_EQ(aRow.Status, MathRoot::Status::OK);
  EXPECT_EQ(aRow.NbIntervals(), 0u);
  ASSERT_EQ(aRow.NbRoots(), 11u);
  for (size_t i = 0; i < aRow.NbRoots(); ++i)
  {
    EXPECT_NEAR(aRow.Roots.Value(i), 0.1 * static_cast<double>(i), 1.0e-9);
  }
}

TEST(MathRoot_Multiple, FindAllRootsWithIntervals_IntervalEnds_MeetTheBandWithinValueTolerance)
{
  // Zero on [1.05, 1.95] and linear outside, so null interval is wider by anEpsNul on both sides.
  struct Plateau
  {
    bool Value(double theX, double& theF) const
    {
      theF = std::min(theX - 1.05, 0.0) + std::max(theX - 1.95, 0.0);
      return true;
    }
  } aPlateau;

  for (const double anEpsNul : {1.0e-10, 1.0e-7, 1.0e-4})
  {
    for (const double anEpsF : {0.0, 0.01 * anEpsNul, anEpsNul, 100.0 * anEpsNul})
    {
      const MathRoot::AllRootsResult aResult =
        MathRoot::FindAllRootsWithIntervals(aPlateau, 0.0, 3.0, 31, 1.0e-10, anEpsF, anEpsNul);
      ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
      ASSERT_EQ(aResult.NbIntervals(), 1u);
      EXPECT_EQ(aResult.NbRoots(), 0u);
      for (const double anEnd :
           {aResult.NullIntervals.Value(0).A, aResult.NullIntervals.Value(0).B})
      {
        double aValue = 0.0;
        aPlateau.Value(anEnd, aValue);
        EXPECT_LE(std::abs(std::abs(aValue) - anEpsNul), anEpsF + 1.0e-9) << "end " << anEnd;
      }
    }
  }
}
