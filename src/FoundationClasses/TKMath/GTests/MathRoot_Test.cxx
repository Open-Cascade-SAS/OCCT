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
#include <MathRoot_Newton.hxx>
#include <MathRoot_Brent.hxx>
#include <MathRoot_Bisection.hxx>
#include <MathRoot_Secant.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_FunctorScalar.hxx>

#include <cmath>
#include <limits>
#include <optional>
#include <utility>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-10;

//! Function with derivative: f(x) = x^2 - 2, f'(x) = 2x
//! Root at x = sqrt(2) ~= 1.41421356...
class SqrtTwoFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = theX * theX - 2.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = theX * theX - 2.0;
    theDf = 2.0 * theX;
    return true;
  }
};

//! Function: f(x) = cos(x) - x
//! Root at x ~= 0.739085...
class CosMinusXFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::cos(theX) - theX;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = std::cos(theX) - theX;
    theDf = -std::sin(theX) - 1.0;
    return true;
  }
};

//! Function: f(x) = x^3 - x - 2
//! Root at x ~= 1.5214...
class CubicFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = theX * theX * theX - theX - 2.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = theX * theX * theX - theX - 2.0;
    theDf = 3.0 * theX * theX - 1.0;
    return true;
  }
};

//! Function: f(x) = sin(x)
//! Roots at x = n*PI for integer n
class SinFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::sin(theX);
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = std::sin(theX);
    theDf = std::cos(theX);
    return true;
  }
};

//! Function: f(x) = e^x - 3
//! Root at x = ln(3) ~= 1.0986...
class ExpMinusThreeFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::exp(theX) - 3.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = std::exp(theX) - 3.0;
    theDf = std::exp(theX);
    return true;
  }
};

//! Linear function: f(x) = 2x - 4
//! Root at x = 2
class LinearFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = 2.0 * theX - 4.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = 2.0 * theX - 4.0;
    theDf = 2.0;
    return true;
  }
};

//! Function: f(x) = exp(x) - 50
class ExpMinusFiftyFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::exp(theX) - 50.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = std::exp(theX) - 50.0;
    theDf = std::exp(theX);
    return true;
  }
};

//! Function: f(x) = sin(x) - 0.25
class ShiftedSinFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::sin(theX) - 0.25;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = std::sin(theX) - 0.25;
    theDf = std::cos(theX);
    return true;
  }
};

//! Function: f(x) = log(x) + 2x - 5
class LogLinearFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::log(theX) + 2.0 * theX - 5.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = std::log(theX) + 2.0 * theX - 5.0;
    theDf = 1.0 / theX + 2.0;
    return true;
  }
};

//! Function: f(x) = x^5 + x + 3
class QuinticFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    const double aX2 = theX * theX;
    theF             = aX2 * aX2 * theX + theX + 3.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    const double aX2 = theX * theX;
    theF             = aX2 * aX2 * theX + theX + 3.0;
    theDf            = 5.0 * aX2 * aX2 + 1.0;
    return true;
  }
};

//! Function: f(x) = x / (x + 2) - cos(x)
class RationalCosFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = theX / (theX + 2.0) - std::cos(theX);
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    const double aDenominator = theX + 2.0;
    theF                      = theX / aDenominator - std::cos(theX);
    theDf                     = 2.0 / (aDenominator * aDenominator) + std::sin(theX);
    return true;
  }
};

//! Function: f(x) = x * exp(x) - 100
class ScaledExpFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = theX * std::exp(theX) - 100.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    const double anExp = std::exp(theX);
    theF               = theX * anExp - 100.0;
    theDf              = (theX + 1.0) * anExp;
    return true;
  }
};

class EndpointFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = theX - 1.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf) const
  {
    theF  = theX - 1.0;
    theDf = 1.0;
    return true;
  }
};

class FailingFunc
{
public:
  bool Value(double theX, double& theF)
  {
    if (++myCalls == 3)
    {
      return false;
    }
    theF = theX * theX - 2.0;
    return true;
  }

  bool Values(double theX, double& theF, double& theDf)
  {
    if (++myCalls == 3)
    {
      return false;
    }
    theF  = theX * theX - 2.0;
    theDf = 2.0 * theX;
    return true;
  }

private:
  int myCalls = 0;
};

class NonFiniteFunc
{
public:
  bool Value(double, double& theF) const
  {
    theF = std::numeric_limits<double>::quiet_NaN();
    return true;
  }

  bool Values(double, double& theF, double& theDf) const
  {
    theF  = 1.0;
    theDf = std::numeric_limits<double>::infinity();
    return true;
  }
};
} // namespace

// ============================================================================
// Newton method tests
// ============================================================================

TEST(MathRoot_NewtonTest, SqrtTwo)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathRoot_NewtonTest, CosMinusX)
{
  CosMinusXFunc          aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 0.5);
  ASSERT_TRUE(aResult.IsDone());
  // Verify root satisfies equation
  double aFx = std::cos(*aResult.Root) - *aResult.Root;
  EXPECT_NEAR(aFx, 0.0, THE_TOLERANCE);
}

TEST(MathRoot_NewtonTest, CubicEquation)
{
  CubicFunc              aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.5);
  ASSERT_TRUE(aResult.IsDone());
  // Verify root
  double aFx = *aResult.Root * *aResult.Root * *aResult.Root - *aResult.Root - 2.0;
  EXPECT_NEAR(aFx, 0.0, THE_TOLERANCE);
}

TEST(MathRoot_NewtonTest, LinearFunction)
{
  LinearFunc             aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, THE_TOLERANCE);
}

TEST(MathRoot_NewtonTest, ExpFunction)
{
  ExpMinusThreeFunc      aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::log(3.0), THE_TOLERANCE);
}

TEST(MathRoot_NewtonTest, CustomTolerance)
{
  SqrtTwoFunc      aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance    = 1.0e-14;
  aConfig.FTolerance    = 1.0e-14;
  aConfig.MaxIterations = 100;

  MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), 1.0e-14);
}

TEST(MathRoot_NewtonTest, RationalCosineEquation)
{
  RationalCosFunc  aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance = 1.0e-14;
  aConfig.FTolerance = 1.0e-14;

  const MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.0, aConfig);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  ASSERT_TRUE(aResult.Root.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Root, 1.1887722838868333, 2.0e-13);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-13);
}

TEST(MathRoot_NewtonTest, ScaledExponentialEquation)
{
  ScaledExpFunc    aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance = 1.0e-14;
  aConfig.FTolerance = 1.0e-13;

  const MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 3.5, aConfig);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  ASSERT_TRUE(aResult.Root.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Root, 3.3856301402900502, 2.0e-13);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
}

// ============================================================================
// Newton bounded tests
// ============================================================================

TEST(MathRoot_NewtonBoundedTest, SqrtTwoWithBounds)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::NewtonBounded(aFunc, 1.5, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), THE_TOLERANCE);
}

TEST(MathRoot_NewtonBoundedTest, SinWithBounds)
{
  SinFunc                aFunc;
  MathRoot::ScalarResult aResult = MathRoot::NewtonBounded(aFunc, 3.0, 2.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, THE_TOLERANCE);
}

// ============================================================================
// Secant method tests
// ============================================================================

TEST(MathRoot_SecantTest, SqrtTwo)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Secant(aFunc, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), THE_TOLERANCE);
}

TEST(MathRoot_SecantTest, CosMinusX)
{
  CosMinusXFunc          aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Secant(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  double aFx = std::cos(*aResult.Root) - *aResult.Root;
  EXPECT_NEAR(aFx, 0.0, THE_TOLERANCE);
}

TEST(MathRoot_SecantTest, ExpFunction)
{
  ExpMinusThreeFunc      aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Secant(aFunc, 0.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::log(3.0), THE_TOLERANCE);
}

// ============================================================================
// Brent method tests
// ============================================================================

TEST(MathRoot_SecantTest, SmallStepFarFromZero_GoesOnUntilResidualIsSmall)
{
  // First step is small relative to x = 1e5, but its residual is still 8e-8.
  class ShiftedParabolaFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      const double aY = theX - 1.0e5;
      theF            = aY + aY * aY;
      return true;
    }
  } aFunc;

  const MathRoot::ScalarResult aResult = MathRoot::Secant(aFunc, 1.0e5 + 1.0e-2, 1.0e5 + 8.0e-6);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  EXPECT_NEAR(*aResult.Root, 1.0e5, 1.0e-10);
  EXPECT_LE(std::abs(*aResult.Value), 1.0e-10);
}

TEST(MathRoot_SecantTest, ResidualOfLastIterationIsTested)
{
  LinearFunc       aFunc;
  MathRoot::Config aConfig;
  aConfig.MaxIterations = 1;
  EXPECT_EQ(MathRoot::Secant(aFunc, 0.0, 1.0, aConfig).Status, MathRoot::Status::OK);
}

TEST(MathRoot_SecantTest, ResidualAboveToleranceAtRoot_IsNotConverged)
{
  // No double value has a residual within tolerance.
  class SteepFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = 1.0e12 * (theX * theX - 0.5);
      return true;
    }
  } aFunc;

  const MathRoot::ScalarResult aResult = MathRoot::Secant(aFunc, 0.6, 0.8);
  EXPECT_FALSE(aResult.IsDone());
  EXPECT_LE(aResult.NbIterations, 15u);
  ASSERT_TRUE(aResult.Root.has_value());
  EXPECT_NEAR(*aResult.Root, std::sqrt(0.5), 1.0e-15);
}

TEST(MathRoot_BrentTest, SqrtTwo)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), THE_TOLERANCE);
}

TEST(MathRoot_BrentTest, CosMinusX)
{
  CosMinusXFunc          aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  double aFx = std::cos(*aResult.Root) - *aResult.Root;
  EXPECT_NEAR(aFx, 0.0, THE_TOLERANCE);
}

TEST(MathRoot_BrentTest, CosMinusXHighAccuracy)
{
  CosMinusXFunc    aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance                    = 1.0e-14;
  aConfig.FTolerance                    = 1.0e-14;
  const MathUtils::ScalarResult aResult = MathRoot::Brent(aFunc, 0.0, 1.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Root.has_value());
  EXPECT_NEAR(*aResult.Root, 0.73908513321516045, 1.0e-13);
}

TEST(MathRoot_BrentTest, CubicEquation)
{
  CubicFunc              aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  double aFx = *aResult.Root * *aResult.Root * *aResult.Root - *aResult.Root - 2.0;
  EXPECT_NEAR(aFx, 0.0, THE_TOLERANCE);
}

TEST(MathRoot_BrentTest, SinPi)
{
  SinFunc                aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 2.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, THE_TOLERANCE);
}

TEST(MathRoot_BrentTest, ExpFunction)
{
  ExpMinusThreeFunc      aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 0.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::log(3.0), THE_TOLERANCE);
}

TEST(MathRoot_BrentTest, ExponentialLevel)
{
  ExpMinusFiftyFunc aFunc;
  MathRoot::Config  aConfig;
  aConfig.XTolerance = 1.0e-14;
  aConfig.FTolerance = 1.0e-13;

  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 3.0, 5.0, aConfig);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  ASSERT_TRUE(aResult.Root.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Root, 3.9120230054281464, 2.0e-13);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
}

TEST(MathRoot_BrentTest, ShiftedSineUpperBranch)
{
  ShiftedSinFunc   aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance = 1.0e-14;
  aConfig.FTolerance = 1.0e-14;

  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 2.0, 4.0, aConfig);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  ASSERT_TRUE(aResult.Root.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Root, 2.8889123984477143, 2.0e-13);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-13);
}

TEST(MathRoot_BrentTest, InvalidBracket)
{
  SqrtTwoFunc aFunc;
  // Both endpoints positive - no sign change
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 2.0, 3.0);
  EXPECT_EQ(aResult.Status, MathRoot::Status::InvalidInput);
}

TEST(MathRoot_BrentTest, ReversedBracket)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 2.0, 1.0);
  EXPECT_EQ(aResult.Status, MathRoot::Status::InvalidInput);
}

TEST(MathRoot_BrentTest, LargeMagnitudeBracketUsesFloatingPointScaleTolerance)
{
  class SpacingFunc
  {
  public:
    explicit SpacingFunc(double theUpper)
        : myUpper(theUpper)
    {
    }

    bool Value(double theX, double& theF) const
    {
      theF = theX < myUpper ? -1.0 : 1.0;
      return true;
    }

  private:
    double myUpper;
  };

  const double aLower = 1.0e16;
  const double aUpper = std::nextafter(aLower, std::numeric_limits<double>::infinity());
  SpacingFunc  aFunc(aUpper);

  MathRoot::Config aConfig;
  aConfig.XTolerance = 1.0e-20;
  aConfig.FTolerance = 0.0;

  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, aLower, aUpper, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Root.has_value());
  EXPECT_TRUE(*aResult.Root == aLower || *aResult.Root == aUpper);
}

TEST(MathRoot_BrentTest, InverseQuadraticInterpolationConvergesOnAsymmetricCubic)
{
  CubicFunc        aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance    = 1.0e-14;
  aConfig.FTolerance    = 0.0;
  aConfig.MaxIterations = 100;

  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 1.0, 2.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Root.has_value());
  EXPECT_LT(aResult.NbIterations, 12u);
  EXPECT_NEAR(*aResult.Root, 1.5213797068045676, 1.0e-14);
}

TEST(MathRoot_BrentTest, ZeroFunctionToleranceConvergesPositionally)
{
  SqrtTwoFunc      aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance    = 1.0e-14;
  aConfig.FTolerance    = 0.0;
  aConfig.MaxIterations = 100;

  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 1.0, 2.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Root.has_value());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), 2.0e-14);
}

TEST(MathRoot_BrentTest, CallbackRefusalDuringIterationIsPropagated)
{
  class RefusingFunc
  {
  public:
    bool Value(double theX, double& theF)
    {
      if (++myCalls == 3)
      {
        return false;
      }
      theF = theX * theX - 2.0;
      return true;
    }

  private:
    int myCalls = 0;
  } aFunc;

  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 1.0, 2.0);
  EXPECT_EQ(aResult.Status, MathRoot::Status::CallbackError);
  EXPECT_EQ(aResult.NbIterations, 1u);
  // Result is end of bracket with smaller residual.
  ASSERT_TRUE(aResult.Root.has_value());
  EXPECT_DOUBLE_EQ(*aResult.Root, 1.0);
  EXPECT_DOUBLE_EQ(*aResult.Value, -1.0);
}

// ============================================================================
// Bisection method tests
// ============================================================================

TEST(MathRoot_BisectionTest, SqrtTwo)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Bisection(aFunc, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), THE_TOLERANCE);
}

TEST(MathRoot_BisectionTest, CosMinusX)
{
  CosMinusXFunc          aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Bisection(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  double aFx = std::cos(*aResult.Root) - *aResult.Root;
  EXPECT_NEAR(aFx, 0.0, THE_TOLERANCE);
}

TEST(MathRoot_BisectionTest, SinPi)
{
  SinFunc                aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Bisection(aFunc, 2.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, THE_TOLERANCE);
}

TEST(MathRoot_BisectionTest, InvalidBracket)
{
  SqrtTwoFunc aFunc;
  // No sign change
  MathRoot::ScalarResult aResult = MathRoot::Bisection(aFunc, 2.0, 3.0);
  EXPECT_EQ(aResult.Status, MathRoot::Status::InvalidInput);
}

// ============================================================================
// Bisection-Newton hybrid tests
// ============================================================================

TEST(MathRoot_BisectionNewtonTest, SqrtTwo)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::BisectionNewton(aFunc, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), THE_TOLERANCE);
}

TEST(MathRoot_BisectionNewtonTest, CosMinusX)
{
  CosMinusXFunc          aFunc;
  MathRoot::ScalarResult aResult = MathRoot::BisectionNewton(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  double aFx = std::cos(*aResult.Root) - *aResult.Root;
  EXPECT_NEAR(aFx, 0.0, THE_TOLERANCE);
}

TEST(MathRoot_BisectionNewtonTest, LogLinearEquation)
{
  LogLinearFunc    aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance = 1.0e-14;
  aConfig.FTolerance = 1.0e-14;

  const MathRoot::ScalarResult aResult = MathRoot::BisectionNewton(aFunc, 0.25, 4.0, aConfig);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  ASSERT_TRUE(aResult.Root.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Root, 2.1234734225812275, 2.0e-13);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-13);
}

TEST(MathRoot_BisectionNewtonTest, NegativeQuinticRoot)
{
  QuinticFunc      aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance = 1.0e-14;
  aConfig.FTolerance = 1.0e-14;

  const MathRoot::ScalarResult aResult = MathRoot::BisectionNewton(aFunc, -2.0, -0.5, aConfig);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  ASSERT_TRUE(aResult.Root.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Root, -1.1329975658850653, 2.0e-13);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-13);
}

TEST(MathRoot_BisectionNewtonTest, FasterThanPureBisection)
{
  SqrtTwoFunc      aFunc;
  MathRoot::Config aConfig;
  aConfig.MaxIterations = 100;

  MathRoot::ScalarResult aBisec  = MathRoot::Bisection(aFunc, 1.0, 2.0, aConfig);
  MathRoot::ScalarResult aHybrid = MathRoot::BisectionNewton(aFunc, 1.0, 2.0, aConfig);

  ASSERT_TRUE(aBisec.IsDone());
  ASSERT_TRUE(aHybrid.IsDone());

  // Hybrid should converge in fewer iterations
  EXPECT_LE(aHybrid.NbIterations, aBisec.NbIterations);
}

TEST(MathRoot_BisectionNewtonTest, StalledNewtonStepWithLargeResidualIsNotConverged)
{
  class StagnatingDerivativeFunc
  {
  public:
    bool Values(double theX, double& theF, double& theDf) const
    {
      theF  = theX - 0.25;
      theDf = 1.0e300;
      return true;
    }
  } aFunc;

  MathRoot::Config aConfig;
  aConfig.XTolerance                   = 1.0e-12;
  aConfig.FTolerance                   = 0.0;
  aConfig.MaxIterations                = 1;
  const MathRoot::ScalarResult aResult = MathRoot::BisectionNewton(aFunc, 0.0, 2.0, aConfig);
  EXPECT_FALSE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_GT(std::abs(*aResult.Value), aConfig.FTolerance);
}

// ============================================================================
// Convergence and iteration tests
// ============================================================================

TEST(MathRoot_ConvergenceTest, NewtonIterationCount)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  // Newton should converge quickly (typically < 10 iterations)
  EXPECT_LT(aResult.NbIterations, 15);
}

TEST(MathRoot_ConvergenceTest, BrentIterationCount)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 1.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  // Brent should converge reasonably fast
  EXPECT_LT(aResult.NbIterations, 50);
}

// ============================================================================
// Boolean conversion tests
// ============================================================================

TEST(MathRoot_BoolConversionTest, SuccessfulResultIsTrue)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.0);
  EXPECT_TRUE(static_cast<bool>(aResult));
}

TEST(MathRoot_BoolConversionTest, InvalidInputIsFalse)
{
  SqrtTwoFunc            aFunc;
  MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 2.0, 3.0);
  EXPECT_FALSE(static_cast<bool>(aResult));
}

//=================================================================================================

TEST(MathRoot_CorrectnessTest, BracketedMethodsAcceptExactEndpoints)
{
  EndpointFunc aFunc;
  for (const MathRoot::ScalarResult& aResult : {MathRoot::Bisection(aFunc, 1.0, 3.0),
                                                MathRoot::BisectionNewton(aFunc, 1.0, 3.0),
                                                MathRoot::Brent(aFunc, 1.0, 3.0),
                                                MathRoot::NewtonBounded(aFunc, 2.0, 1.0, 3.0),
                                                MathRoot::Bisection(aFunc, 0.0, 1.0),
                                                MathRoot::BisectionNewton(aFunc, 0.0, 1.0),
                                                MathRoot::Brent(aFunc, 0.0, 1.0),
                                                MathRoot::NewtonBounded(aFunc, 0.5, 0.0, 1.0)})
  {
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_TRUE(aResult.Root.has_value());
    ASSERT_TRUE(aResult.Value.has_value());
    EXPECT_DOUBLE_EQ(*aResult.Root, 1.0);
    EXPECT_DOUBLE_EQ(*aResult.Value, 0.0);
  }
}

TEST(MathRoot_CorrectnessTest, NewtonBoundedNormalizesReversedFiniteBounds)
{
  SqrtTwoFunc aFunc;
  EXPECT_EQ(MathRoot::Bisection(aFunc, 2.0, 1.0).Status, MathRoot::Status::InvalidInput);
  EXPECT_EQ(MathRoot::BisectionNewton(aFunc, 2.0, 1.0).Status, MathRoot::Status::InvalidInput);
  EXPECT_EQ(MathRoot::Brent(aFunc, 2.0, 1.0).Status, MathRoot::Status::InvalidInput);
  const MathRoot::ScalarResult aNewton = MathRoot::NewtonBounded(aFunc, 1.5, 2.0, 1.0);
  ASSERT_TRUE(aNewton.IsDone());
  ASSERT_TRUE(aNewton.Root.has_value());
  EXPECT_NEAR(*aNewton.Root, std::sqrt(2.0), 1.0e-10);
  EXPECT_EQ(MathRoot::Brent(aFunc, 1.0, std::numeric_limits<double>::infinity()).Status,
            MathRoot::Status::InvalidInput);
}

TEST(MathRoot_CorrectnessTest, InvalidConfigurationIsRejected)
{
  SqrtTwoFunc      aFunc;
  MathRoot::Config aConfig;
  aConfig.MaxIterations = 0;
  EXPECT_EQ(MathRoot::Newton(aFunc, 1.0, aConfig).Status, MathRoot::Status::InvalidInput);
  aConfig.MaxIterations = 10;
  aConfig.FTolerance    = std::numeric_limits<double>::quiet_NaN();
  EXPECT_EQ(MathRoot::Secant(aFunc, 1.0, 2.0, aConfig).Status, MathRoot::Status::InvalidInput);
}

TEST(MathRoot_CorrectnessTest, NonFiniteCallbackOutputIsNumericalError)
{
  NonFiniteFunc aFunc;
  EXPECT_EQ(MathRoot::Bisection(aFunc, 0.0, 2.0).Status, MathRoot::Status::NumericalError);
  EXPECT_EQ(MathRoot::Newton(aFunc, 1.0).Status, MathRoot::Status::NumericalError);
}

TEST(MathRoot_CorrectnessTest, CallbackFailureMidSolveIsPropagated)
{
  FailingFunc aBisectionFunc;
  FailingFunc aNewtonFunc;
  EXPECT_EQ(MathRoot::Bisection(aBisectionFunc, 1.0, 2.0).Status, MathRoot::Status::CallbackError);
  EXPECT_EQ(MathRoot::Newton(aNewtonFunc, 1.0).Status, MathRoot::Status::CallbackError);
}

TEST(MathRoot_CorrectnessTest, BracketConvergenceDoesNotRequireExactIrrationalResidual)
{
  MathRoot::Config aConfig;
  aConfig.XTolerance    = 1.0e-12;
  aConfig.FTolerance    = 0.0;
  aConfig.MaxIterations = 100;

  SqrtTwoFunc aFunc;
  for (const MathRoot::ScalarResult& aResult : {MathRoot::Bisection(aFunc, 1.0, 2.0, aConfig),
                                                MathRoot::BisectionNewton(aFunc, 1.0, 2.0, aConfig),
                                                MathRoot::Brent(aFunc, 1.0, 2.0, aConfig)})
  {
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_TRUE(aResult.Root.has_value());
    EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), 2.0 * aConfig.XTolerance);
  }
}

TEST(MathRoot_CorrectnessTest, NewtonTinyStepStillRequiresAcceptableResidual)
{
  class LargeDerivativeFunc
  {
  public:
    bool Values(double, double& theF, double& theDf) const
    {
      theF  = 1.0;
      theDf = 1.0e300;
      return true;
    }
  } aFunc;

  MathRoot::Config aConfig;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 0.0;
  aConfig.MaxIterations = 2;
  EXPECT_FALSE(MathRoot::Newton(aFunc, 1.0, aConfig).IsDone());
}

TEST(MathRoot_CorrectnessTest, CallbackRefusalAndNonFiniteOutputHaveDistinctStatuses)
{
  class RefusingFunc
  {
  public:
    bool Value(double, double&) const { return false; }

    bool Values(double, double&, double&) const { return false; }
  } aRefusingFunc;

  NonFiniteFunc aNonFiniteFunc;

  EXPECT_EQ(MathRoot::Brent(aRefusingFunc, 0.0, 1.0).Status, MathRoot::Status::CallbackError);
  EXPECT_EQ(MathRoot::Secant(aRefusingFunc, 0.0, 1.0).Status, MathRoot::Status::CallbackError);
  EXPECT_EQ(MathRoot::BisectionNewton(aRefusingFunc, 0.0, 1.0).Status,
            MathRoot::Status::CallbackError);
  EXPECT_EQ(MathRoot::Brent(aNonFiniteFunc, 0.0, 1.0).Status, MathRoot::Status::NumericalError);
  EXPECT_EQ(MathRoot::Secant(aNonFiniteFunc, 0.0, 1.0).Status, MathRoot::Status::NumericalError);
  EXPECT_EQ(MathRoot::BisectionNewton(aNonFiniteFunc, 0.0, 1.0).Status,
            MathRoot::Status::NumericalError);
}

TEST(MathRoot_CorrectnessTest, MaxIterationStateIsCoherent)
{
  SqrtTwoFunc      aFunc;
  MathRoot::Config aConfig;
  aConfig.MaxIterations = 1;
  aConfig.FTolerance    = 0.0;

  const MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.0, aConfig);
  ASSERT_EQ(aResult.Status, MathRoot::Status::MaxIterations);
  ASSERT_TRUE(aResult.Root.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  ASSERT_TRUE(aResult.Derivative.has_value());
  EXPECT_DOUBLE_EQ(*aResult.Value, *aResult.Root * *aResult.Root - 2.0);
  EXPECT_DOUBLE_EQ(*aResult.Derivative, 2.0 * *aResult.Root);

  const MathRoot::ScalarResult aBracketed = MathRoot::Bisection(aFunc, 1.0, 2.0, aConfig);
  ASSERT_EQ(aBracketed.Status, MathRoot::Status::MaxIterations);
  ASSERT_TRUE(aBracketed.Root.has_value());
  ASSERT_TRUE(aBracketed.Value.has_value());
  EXPECT_DOUBLE_EQ(*aBracketed.Value, *aBracketed.Root * *aBracketed.Root - 2.0);

  const MathRoot::ScalarResult aBrent = MathRoot::Brent(aFunc, 1.0, 2.0, aConfig);
  ASSERT_EQ(aBrent.Status, MathRoot::Status::MaxIterations);
  EXPECT_EQ(aBrent.NbIterations, 1u);
  ASSERT_TRUE(aBrent.Root.has_value());
  ASSERT_TRUE(aBrent.Value.has_value());
  EXPECT_DOUBLE_EQ(*aBrent.Value, *aBrent.Root * *aBrent.Root - 2.0);
}

TEST(MathRoot_CorrectnessTest, BracketOfNeighbouringNumbersIsConverged)
{
  // Neighbouring double values near root are 3.7e-9 apart, more than tolerances.
  class LargeRootFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = theX * theX - 3.0e14;
      return true;
    }

    bool Values(double theX, double& theF, double& theDf) const
    {
      theDf = 2.0 * theX;
      return Value(theX, theF);
    }
  } aFunc;

  for (const MathRoot::ScalarResult& aResult : {MathRoot::Bisection(aFunc, 0.0, 2.0e7),
                                                MathRoot::BisectionNewton(aFunc, 0.0, 2.0e7),
                                                MathRoot::NewtonBounded(aFunc, 1.0e7, 0.0, 2.0e7),
                                                MathRoot::Brent(aFunc, 0.0, 2.0e7)})
  {
    ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
    ASSERT_TRUE(aResult.Root.has_value());
    EXPECT_NEAR(*aResult.Root, std::sqrt(3.0e14), 1.0e-8);
  }
}

TEST(MathRoot_NewtonBoundedTest, ResidualAboveToleranceAtRoot_ConvergesByBracket)
{
  // Residual is 1e-4 at double value next to root.
  class SteepFunc
  {
  public:
    bool Values(double theX, double& theF, double& theDf) const
    {
      theF  = 1.0e12 * (theX * theX - 0.5);
      theDf = 2.0e12 * theX;
      return true;
    }
  } aFunc;

  const MathRoot::ScalarResult aResult = MathRoot::NewtonBounded(aFunc, 0.6, 0.0, 1.0);
  ASSERT_EQ(aResult.Status, MathRoot::Status::OK);
  EXPECT_NEAR(*aResult.Root, std::sqrt(0.5), 1.0e-15);
  EXPECT_DOUBLE_EQ(*aResult.Value, 1.0e12 * (*aResult.Root * *aResult.Root - 0.5));
  EXPECT_LE(aResult.NbIterations, 15u);
}

TEST(MathRoot_NewtonBoundedTest, PointWhichDoesNotMove_IsNotConverged)
{
  class PositiveFunc
  {
  public:
    bool Values(double theX, double& theF, double& theDf)
    {
      ++NbCalls;
      theF  = theX * theX + 1.0;
      theDf = 2.0 * theX;
      return true;
    }

    int NbCalls = 0;
  } aFunc;

  // Steps go to lower bound and stay there.
  const MathRoot::ScalarResult aResult = MathRoot::NewtonBounded(aFunc, 1.5, 1.0, 2.0);
  EXPECT_EQ(aResult.Status, MathRoot::Status::NotConverged);
  ASSERT_TRUE(aResult.Root.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_DOUBLE_EQ(*aResult.Root, 1.0);
  EXPECT_DOUBLE_EQ(*aResult.Value, 2.0);
  EXPECT_LE(aFunc.NbCalls, 5);

  // Zero derivative at guess.
  const MathRoot::ScalarResult aStationary = MathRoot::NewtonBounded(aFunc, 0.0, -1.0, 1.0);
  EXPECT_EQ(aStationary.Status, MathRoot::Status::NotConverged);
  ASSERT_TRUE(aStationary.Root.has_value());
  EXPECT_DOUBLE_EQ(*aStationary.Root, 0.0);
}

TEST(MathRoot_CorrectnessTest, BoundedNewtonDoesNotAcceptClampedBoundary)
{
  class OutsideRootFunc
  {
  public:
    bool Values(double theX, double& theF, double& theDf) const
    {
      theF  = theX + 1.0;
      theDf = 1.0;
      return true;
    }
  } aFunc;

  const MathRoot::ScalarResult aResult = MathRoot::NewtonBounded(aFunc, 0.5, 0.0, 2.0);
  EXPECT_FALSE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_GT(std::abs(*aResult.Value), 0.5);
}

TEST(MathRoot_NewtonInBoundsTest, DoubleRoot_ExtrapolatesLinearConvergence)
{
  struct Square
  {
    bool Values(const double theX, double& theF, double& theDF) const
    {
      theF  = theX * theX;
      theDF = 2.0 * theX;
      return true;
    }
  } aFunc;

  MathRoot::NewtonInBoundsConfig aConfig;
  aConfig.XTolerance                    = 1.0e-6;
  const MathUtils::ScalarResult aResult = MathRoot::NewtonInBounds(aFunc, 0.1, -1.0, 1.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.0, 1.0e-12);
}

TEST(MathRoot_NewtonInBoundsTest, RootOutsideRange_IsNotConverged)
{
  struct Line
  {
    bool Values(const double theX, double& theF, double& theDF) const
    {
      theF  = theX - 2.0;
      theDF = 1.0;
      return true;
    }
  } aFunc;

  MathRoot::NewtonInBoundsConfig aConfig;
  aConfig.XTolerance                    = 1.0e-10;
  const MathUtils::ScalarResult atBound = MathRoot::NewtonInBounds(aFunc, 0.0, -1.0, 1.0, aConfig);
  EXPECT_EQ(atBound.Status, MathUtils::Status::NotConverged);
  ASSERT_TRUE(atBound.Root.has_value());
  EXPECT_DOUBLE_EQ(*atBound.Root, 1.0);

  aConfig.ResidualTolerance = 1.0e-10;
  EXPECT_EQ(MathRoot::NewtonInBounds(aFunc, 0.0, -1.0, 1.0, aConfig).Status,
            MathUtils::Status::NotConverged);
}

TEST(MathRoot_NewtonInBoundsTest, MinimumWithoutRoot_IsNotConverged)
{
  // x^2 + 1 has no root; |f| is smallest at zero.
  MathTest::Polynomial           aFunc({1.0, 0.0, 1.0});
  MathRoot::NewtonInBoundsConfig aConfig;
  for (const double aTolerance : {1.0e-3, 1.0e-6, 1.0e-12})
  {
    for (const double aGuess : {-0.7, 0.0, 0.3, 1.0})
    {
      SCOPED_TRACE(testing::Message() << aTolerance << " " << aGuess);
      aConfig.XTolerance = aTolerance;
      const MathRoot::ScalarResult aResult =
        MathRoot::NewtonInBounds(aFunc, aGuess, -2.0, 2.0, aConfig);
      EXPECT_FALSE(aResult.IsDone());
    }
  }
}

TEST(MathRoot_NewtonInBoundsTest, RepeatedRootWithRounding_IsDone)
{
  // Expanded (x - 1)^2 and (x - 1)^3: values near root are rounding errors.
  MathRoot::NewtonInBoundsConfig aConfig;
  MathTest::Polynomial           aSquare({1.0, -2.0, 1.0});
  MathTest::Polynomial           aCube({-1.0, 3.0, -3.0, 1.0});
  for (const double aTolerance : {1.0e-6, 1.0e-10, 1.0e-14})
  {
    for (const double aGuess : {0.2, 0.95, 1.3, 1.9})
    {
      SCOPED_TRACE(testing::Message() << aTolerance << " " << aGuess);
      aConfig.XTolerance = aTolerance;
      const MathRoot::ScalarResult aDouble =
        MathRoot::NewtonInBounds(aSquare, aGuess, 0.0, 2.0, aConfig);
      ASSERT_TRUE(aDouble.IsDone());
      EXPECT_NEAR(*aDouble.Root, 1.0, 1.0e-6);
      const MathRoot::ScalarResult aTriple =
        MathRoot::NewtonInBounds(aCube, aGuess, 0.0, 2.0, aConfig);
      ASSERT_TRUE(aTriple.IsDone());
      EXPECT_NEAR(*aTriple.Root, 1.0, 1.0e-4);
    }
  }
}

//=================================================================================================
// BisectionNewton on bracketed simple roots
//=================================================================================================

TEST(MathRoot_BisectionNewtonTest, QuadraticBothRoots)
{
  // (x - 2)^2 - 1 has roots 1 and 3 with slopes -2 and 2.
  MathTest::Polynomial   aFunc({3.0, -4.0, 1.0});
  const MathRoot::Config aConfig(1.0e-10);

  const MathRoot::ScalarResult aLower = MathRoot::BisectionNewton(aFunc, 0.0, 1.5, aConfig);
  ASSERT_TRUE(aLower.IsDone());
  EXPECT_NEAR(*aLower.Root, 1.0, 1.0e-8);
  EXPECT_NEAR(*aLower.Value, 0.0, 1.0e-10);
  EXPECT_NEAR(*aLower.Derivative, -2.0, 1.0e-8);

  const MathRoot::ScalarResult anUpper = MathRoot::BisectionNewton(aFunc, 2.5, 4.0, aConfig);
  ASSERT_TRUE(anUpper.IsDone());
  EXPECT_NEAR(*anUpper.Root, 3.0, 1.0e-8);
  EXPECT_NEAR(*anUpper.Value, 0.0, 1.0e-10);
  EXPECT_NEAR(*anUpper.Derivative, 2.0, 1.0e-8);
}

TEST(MathRoot_BisectionNewtonTest, CubicRoot)
{
  CubicFunc                    aFunc;
  const MathRoot::Config       aConfig(1.0e-10);
  const MathRoot::ScalarResult aResult = MathRoot::BisectionNewton(aFunc, 1.0, 2.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 1.5213797068045676, 1.0e-9);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
}

TEST(MathRoot_BisectionNewtonTest, SinPi)
{
  SinFunc                aFunc;
  const MathRoot::Config aConfig(1.0e-10);
  for (const auto& [aLower, anUpper] : {std::pair(3.0, 3.5), std::pair(2.0, 4.0)})
  {
    const MathRoot::ScalarResult aResult =
      MathRoot::BisectionNewton(aFunc, aLower, anUpper, aConfig);
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, 1.0e-9);
    EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
    EXPECT_NEAR(*aResult.Derivative, -1.0, 1.0e-8);
  }
}

TEST(MathRoot_BisectionNewtonTest, HighPrecisionRequirement)
{
  SinFunc                      aFunc;
  const MathRoot::Config       aConfig(1.0e-15, 200);
  const MathRoot::ScalarResult aResult = MathRoot::BisectionNewton(aFunc, 3.0, 3.5, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, 1.0e-12);
}

TEST(MathRoot_BisectionNewtonTest, ToleranceLevelsAndNarrowBracket)
{
  MathTest::Polynomial aFunc({3.0, -4.0, 1.0});

  const MathRoot::ScalarResult aLoose =
    MathRoot::BisectionNewton(aFunc, 0.5, 1.5, MathRoot::Config(1.0e-3));
  ASSERT_TRUE(aLoose.IsDone());
  EXPECT_NEAR(*aLoose.Root, 1.0, 1.0e-2);

  const MathRoot::ScalarResult aTight =
    MathRoot::BisectionNewton(aFunc, 0.5, 1.5, MathRoot::Config(1.0e-12));
  ASSERT_TRUE(aTight.IsDone());
  EXPECT_NEAR(*aTight.Root, 1.0, 1.0e-10);

  const MathRoot::ScalarResult aNarrow =
    MathRoot::BisectionNewton(aFunc, 0.99, 1.01, MathRoot::Config(1.0e-10));
  ASSERT_TRUE(aNarrow.IsDone());
  EXPECT_NEAR(*aNarrow.Root, 1.0, 1.0e-8);
}

TEST(MathRoot_BisectionNewtonTest, IterationLimit)
{
  CubicFunc                    aFunc;
  const MathRoot::Config       aConfig(1.0e-12, 2);
  const MathRoot::ScalarResult aResult = MathRoot::BisectionNewton(aFunc, 1.0, 2.0, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aResult.NbIterations, 2u);
}

TEST(MathRoot_BisectionNewtonTest, BracketWithoutSignChangeIsRejected)
{
  // (x - 2)^2 - 1 equals -0.75 at both bounds.
  MathTest::Polynomial aFunc({3.0, -4.0, 1.0});
  EXPECT_EQ(MathRoot::BisectionNewton(aFunc, 1.5, 2.5).Status, MathRoot::Status::InvalidInput);
}

TEST(MathRoot_BisectionNewtonTest, RootWithZeroDerivative)
{
  MathTest::Polynomial         aFunc({0.0, 0.0, 0.0, 1.0});
  const MathRoot::ScalarResult aResult =
    MathRoot::BisectionNewton(aFunc, -0.5, 0.5, MathRoot::Config(1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.0, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
  EXPECT_NEAR(*aResult.Derivative, 0.0, 1.0e-8);
}

//=================================================================================================
// Brent on bracketed roots
//=================================================================================================

TEST(MathRoot_BrentTest, QuadraticBothRoots)
{
  MathTest::Polynomial aFunc({3.0, -4.0, 1.0});
  MathRoot::Config     aConfig;
  aConfig.XTolerance = 1.0e-10;
  aConfig.FTolerance = 0.0;

  const MathRoot::ScalarResult aLower = MathRoot::Brent(aFunc, 0.0, 1.5, aConfig);
  ASSERT_TRUE(aLower.IsDone());
  EXPECT_NEAR(*aLower.Root, 1.0, 1.0e-8);
  EXPECT_NEAR(*aLower.Value, 0.0, 1.0e-9);
  EXPECT_GT(aLower.NbIterations, 0u);

  const MathRoot::ScalarResult anUpper = MathRoot::Brent(aFunc, 2.5, 4.0, aConfig);
  ASSERT_TRUE(anUpper.IsDone());
  EXPECT_NEAR(*anUpper.Root, 3.0, 1.0e-8);
  EXPECT_NEAR(*anUpper.Value, 0.0, 1.0e-9);
}

TEST(MathRoot_BrentTest, SinPiNarrowBracket)
{
  SinFunc          aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance                   = 1.0e-10;
  aConfig.FTolerance                   = 0.0;
  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 3.0, 3.5, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-9);
}

TEST(MathRoot_BrentTest, LinearRoot)
{
  LinearFunc       aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance = 1.0e-10;
  aConfig.FTolerance = 0.0;

  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 1.0, 3.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-12);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);

  const MathRoot::ScalarResult aNarrow = MathRoot::Brent(aFunc, 1.999, 2.001, aConfig);
  ASSERT_TRUE(aNarrow.IsDone());
  EXPECT_NEAR(*aNarrow.Root, 2.0, 1.0e-8);
}

TEST(MathRoot_BrentTest, ToleranceLevels)
{
  MathTest::Polynomial aFunc({3.0, -4.0, 1.0});
  MathRoot::Config     aConfig;
  aConfig.FTolerance = 0.0;

  aConfig.XTolerance                  = 1.0e-3;
  const MathRoot::ScalarResult aLoose = MathRoot::Brent(aFunc, 0.5, 1.5, aConfig);
  ASSERT_TRUE(aLoose.IsDone());
  EXPECT_NEAR(*aLoose.Root, 1.0, 1.0e-2);

  aConfig.XTolerance                  = 1.0e-12;
  const MathRoot::ScalarResult aTight = MathRoot::Brent(aFunc, 0.5, 1.5, aConfig);
  ASSERT_TRUE(aTight.IsDone());
  EXPECT_NEAR(*aTight.Root, 1.0, 1.0e-10);
}

TEST(MathRoot_BrentTest, IterationLimit)
{
  CubicFunc        aFunc;
  MathRoot::Config aConfig;
  aConfig.FTolerance = 0.0;

  aConfig.XTolerance                    = 1.0e-12;
  aConfig.MaxIterations                 = 5;
  const MathRoot::ScalarResult aLimited = MathRoot::Brent(aFunc, 1.0, 2.0, aConfig);
  EXPECT_EQ(aLimited.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aLimited.NbIterations, 5u);

  aConfig.XTolerance    = 1.0e-15;
  aConfig.MaxIterations = 200;
  EXPECT_TRUE(MathRoot::Brent(aFunc, 1.0, 2.0, aConfig).IsDone());
}

TEST(MathRoot_BrentTest, HighPrecisionRequirement)
{
  SinFunc          aFunc;
  MathRoot::Config aConfig;
  aConfig.XTolerance                   = 1.0e-15;
  aConfig.FTolerance                   = 0.0;
  aConfig.MaxIterations                = 200;
  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 3.0, 3.5, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, 1.0e-14);
  EXPECT_GE(aResult.NbIterations, 5u);
}

TEST(MathRoot_BrentTest, CustomRelativeStep)
{
  MathTest::Polynomial  aFunc({3.0, -4.0, 1.0});
  MathRoot::BrentConfig aConfig;
  aConfig.XTolerance                   = 1.0e-10;
  aConfig.FTolerance                   = 0.0;
  aConfig.RelativeStep                 = 1.0e-15;
  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 0.5, 1.5, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 1.0, 1.0e-8);
}

TEST(MathRoot_BrentTest, RootWithSmallSlope)
{
  // x^3 - 0.001 has slope 0.03 at its root 0.1.
  MathTest::Polynomial         aFunc({-0.001, 0.0, 0.0, 1.0});
  const MathRoot::ScalarResult aResult = MathRoot::Brent(aFunc, 0.0, 1.0);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.1, 2.0e-9);
}

//=================================================================================================
// Newton from a starting point
//=================================================================================================

TEST(MathRoot_NewtonTest, QuadraticBothRoots)
{
  // x^2 - 4 has roots -2 and 2 with slopes -4 and 4.
  MathTest::Polynomial aFunc({-4.0, 0.0, 1.0});
  for (const double aSign : {1.0, -1.0})
  {
    const MathRoot::ScalarResult aResult =
      MathRoot::Newton(aFunc, 3.0 * aSign, MathRoot::Config(1.0e-10));
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(*aResult.Root, 2.0 * aSign, 1.0e-8);
    EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
    EXPECT_NEAR(*aResult.Derivative, 4.0 * aSign, 1.0e-8);
    EXPECT_GT(aResult.NbIterations, 0u);
  }
}

TEST(MathRoot_NewtonTest, SqrtTwoFromUpperGuess)
{
  SqrtTwoFunc                  aFunc;
  const MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.5, MathRoot::Config(1.0e-9));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, std::sqrt(2.0), 1.0e-9);
}

TEST(MathRoot_NewtonTest, CubicThreeRootsFromDifferentGuesses)
{
  MathTest::Polynomial aFunc({-6.0, 11.0, -6.0, 1.0});
  for (const auto& [aGuess, aRoot] : {std::pair(1.1, 1.0),
                                      std::pair(0.5, 1.0),
                                      std::pair(2.8, 3.0),
                                      std::pair(1.8, 2.0),
                                      std::pair(1.5, 3.0)})
  {
    const MathRoot::ScalarResult aResult =
      MathRoot::Newton(aFunc, aGuess, MathRoot::Config(1.0e-10));
    ASSERT_TRUE(aResult.IsDone()) << "guess " << aGuess;
    EXPECT_NEAR(*aResult.Root, aRoot, 1.0e-6) << "guess " << aGuess;
    EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10) << "guess " << aGuess;
  }
}

TEST(MathRoot_NewtonTest, SineAndExponentialRoots)
{
  SinFunc                      aSine;
  const MathRoot::ScalarResult aPi = MathRoot::Newton(aSine, 3.0, MathRoot::Config(1.0e-10));
  ASSERT_TRUE(aPi.IsDone());
  EXPECT_NEAR(*aPi.Root, MathUtils::THE_PI, 1.0e-8);
  EXPECT_NEAR(*aPi.Value, 0.0, 1.0e-10);
  EXPECT_NEAR(*aPi.Derivative, -1.0, 1.0e-8);

  auto anExp = MathUtils::MakeScalarWithDerivative([](double theX, double& theF, double& theDF) {
    theF  = std::exp(theX) - 2.0;
    theDF = std::exp(theX);
    return true;
  });
  const MathRoot::ScalarResult aLog = MathRoot::Newton(anExp, 1.0, MathRoot::Config(1.0e-10));
  ASSERT_TRUE(aLog.IsDone());
  EXPECT_NEAR(*aLog.Root, std::log(2.0), 1.0e-8);
  EXPECT_NEAR(*aLog.Value, 0.0, 1.0e-10);
  EXPECT_NEAR(*aLog.Derivative, 2.0, 1.0e-8);
}

TEST(MathRoot_NewtonTest, LinearConvergesInFewIterations)
{
  LinearFunc aFunc;

  const MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 1.0, MathRoot::Config(1.0e-10));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-10);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
  EXPECT_NEAR(*aResult.Derivative, 2.0, 1.0e-10);
  EXPECT_GT(aResult.NbIterations, 0u);
  EXPECT_LE(aResult.NbIterations, 5u);

  const MathRoot::ScalarResult atRoot = MathRoot::Newton(aFunc, 2.0, MathRoot::Config(1.0e-10));
  ASSERT_TRUE(atRoot.IsDone());
  EXPECT_NEAR(*atRoot.Root, 2.0, 1.0e-10);
  EXPECT_NEAR(*atRoot.Value, 0.0, 1.0e-10);
}

TEST(MathRoot_NewtonTest, ToleranceLevelsAndIterationLimit)
{
  MathTest::Polynomial aQuadratic({-4.0, 0.0, 1.0});

  const MathRoot::ScalarResult aLoose = MathRoot::Newton(aQuadratic, 3.0, MathRoot::Config(1.0e-3));
  ASSERT_TRUE(aLoose.IsDone());
  EXPECT_NEAR(*aLoose.Root, 2.0, 1.0e-2);

  const MathRoot::ScalarResult aTight =
    MathRoot::Newton(aQuadratic, 3.0, MathRoot::Config(1.0e-12));
  ASSERT_TRUE(aTight.IsDone());
  EXPECT_NEAR(*aTight.Root, 2.0, 1.0e-10);

  MathTest::Polynomial         aCubic({-6.0, 11.0, -6.0, 1.0});
  const MathRoot::ScalarResult aLimited =
    MathRoot::Newton(aCubic, 1.5, MathRoot::Config(1.0e-10, 5));
  EXPECT_TRUE(aLimited.IsDone());
  EXPECT_LE(aLimited.NbIterations, 5u);
  EXPECT_TRUE(MathRoot::Newton(aCubic, 1.5, MathRoot::Config(1.0e-10, 100)).IsDone());
}

TEST(MathRoot_NewtonTest, RootWithZeroDerivative)
{
  MathTest::Polynomial         aFunc({0.0, 0.0, 0.0, 1.0});
  const MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 0.1, MathRoot::Config(1.0e-8));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
  EXPECT_NEAR(*aResult.Derivative, 0.0, 1.0e-6);
}

TEST(MathRoot_NewtonTest, FarGuess)
{
  MathTest::Polynomial         aFunc({-4.0, 0.0, 1.0});
  const MathRoot::ScalarResult aResult = MathRoot::Newton(aFunc, 100.0, MathRoot::Config(1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-8);
  EXPECT_GT(aResult.NbIterations, 5u);
}

TEST(MathRoot_NewtonBoundedTest, QuadraticRootInDifferentRanges)
{
  MathTest::Polynomial   aFunc({-4.0, 0.0, 1.0});
  const MathRoot::Config aConfig(1.0e-10);

  struct Range
  {
    double Guess;
    double Lower;
    double Upper;
  };

  for (const Range& aRange : {Range{1.5, 0.0, 3.0}, Range{3.0, 0.0, 5.0}, Range{2.0, 1.99, 2.01}})
  {
    const MathRoot::ScalarResult aResult =
      MathRoot::NewtonBounded(aFunc, aRange.Guess, aRange.Lower, aRange.Upper, aConfig);
    ASSERT_TRUE(aResult.IsDone()) << "guess " << aRange.Guess;
    EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-8);
    EXPECT_GE(*aResult.Root, aRange.Lower);
    EXPECT_LE(*aResult.Root, aRange.Upper);
  }
}

//=================================================================================================
// NewtonInBounds
//=================================================================================================

TEST(MathRoot_NewtonInBoundsTest, UnboundedRootNearestToGuess)
{
  MathTest::Polynomial aFunc({-4.0, 0.0, 1.0});
  const double         anInfinity = std::numeric_limits<double>::infinity();

  MathRoot::NewtonInBoundsConfig aConfig;
  aConfig.XTolerance = 1.0e-6;
  for (const double aGuess : {3.0, -3.0, 1.0, -1.0, 10.0, -10.0})
  {
    const double                 aRoot = std::copysign(2.0, aGuess);
    const MathRoot::ScalarResult aResult =
      MathRoot::NewtonInBounds(aFunc, aGuess, -anInfinity, anInfinity, aConfig);
    ASSERT_TRUE(aResult.IsDone()) << "guess " << aGuess;
    EXPECT_NEAR(*aResult.Root, aRoot, 1.0e-6) << "guess " << aGuess;
    EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6) << "guess " << aGuess;
    EXPECT_NEAR(*aResult.Derivative, 2.0 * aRoot, 1.0e-6) << "guess " << aGuess;
    EXPECT_GT(aResult.NbIterations, 0u);
  }
}

TEST(MathRoot_NewtonInBoundsTest, HighPrecision)
{
  MathTest::Polynomial aFunc({-4.0, 0.0, 1.0});
  const double         anInfinity = std::numeric_limits<double>::infinity();

  for (const double aTolerance : {1.0e-10, 1.0e-12})
  {
    MathRoot::NewtonInBoundsConfig aConfig;
    aConfig.XTolerance = aTolerance;
    const MathRoot::ScalarResult aResult =
      MathRoot::NewtonInBounds(aFunc, 2.1, -anInfinity, anInfinity, aConfig);
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(*aResult.Root, 2.0, aTolerance);
    EXPECT_NEAR(*aResult.Value, 0.0, aTolerance);
    EXPECT_LT(aResult.NbIterations, 50u);
  }
}

TEST(MathRoot_NewtonInBoundsTest, CubicAndSineRoots)
{
  MathTest::Polynomial aCubic({-6.0, 11.0, -6.0, 1.0});
  SinFunc              aSine;
  const double         anInfinity = std::numeric_limits<double>::infinity();

  MathRoot::NewtonInBoundsConfig aConfig;
  aConfig.XTolerance = 1.0e-6;
  for (const auto& [aGuess, aRoot] :
       {std::pair(0.8, 1.0), std::pair(1.8, 2.0), std::pair(3.2, 3.0)})
  {
    const MathRoot::ScalarResult aResult =
      MathRoot::NewtonInBounds(aCubic, aGuess, -anInfinity, anInfinity, aConfig);
    ASSERT_TRUE(aResult.IsDone()) << "guess " << aGuess;
    EXPECT_NEAR(*aResult.Root, aRoot, 1.0e-6) << "guess " << aGuess;
    EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6) << "guess " << aGuess;
  }

  const MathRoot::ScalarResult aPi =
    MathRoot::NewtonInBounds(aSine, 3.5, -anInfinity, anInfinity, aConfig);
  ASSERT_TRUE(aPi.IsDone());
  EXPECT_NEAR(*aPi.Root, MathUtils::THE_PI, 1.0e-6);
  EXPECT_NEAR(*aPi.Value, 0.0, 1.0e-6);
  EXPECT_NEAR(*aPi.Derivative, -1.0, 1.0e-6);
}

TEST(MathRoot_NewtonInBoundsTest, RootInsideBounds)
{
  MathTest::Polynomial           aFunc({-4.0, 0.0, 1.0});
  MathRoot::NewtonInBoundsConfig aConfig;
  aConfig.XTolerance                   = 1.0e-6;
  const MathRoot::ScalarResult aResult = MathRoot::NewtonInBounds(aFunc, 1.5, 1.0, 3.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-6);
  EXPECT_GE(*aResult.Root, 1.0);
  EXPECT_LE(*aResult.Root, 3.0);
}

TEST(MathRoot_SecantTest, SecantAuto_FirstStep)
{
  // Root is 1e-4 * ln(2), so default step of 0.01 is far too long.
  struct SteepFunction
  {
    bool Value(double theX, double& theF)
    {
      theF = std::exp(theX / 1.0e-4) - 2.0;
      return true;
    }
  } aFunc;

  const MathUtils::Config aConfig;
  EXPECT_FALSE(MathRoot::SecantAuto(aFunc, 0.0, aConfig).IsDone());

  const MathRoot::ScalarResult aResult = MathRoot::SecantAuto(aFunc, 0.0, aConfig, 1.0e-5);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 1.0e-4 * std::log(2.0), 1.0e-10);

  for (const double aStep : {0.0, std::numeric_limits<double>::infinity(), std::nan("")})
  {
    EXPECT_EQ(MathRoot::SecantAuto(aFunc, 0.0, aConfig, aStep).Status,
              MathUtils::Status::InvalidInput);
  }
}

TEST(MathRoot_NewtonInBoundsTest, EqualBoundsLeaveTheirPoint)
{
  MathTest::Polynomial           aFunc({-4.0, 0.0, 1.0});
  MathRoot::NewtonInBoundsConfig aConfig;
  // Range has zero length, so a zero MaxStep is allowed.
  for (const std::optional<double>& aMaxStep :
       {std::optional<double>(), std::optional<double>(1.0), std::optional<double>(0.0)})
  {
    aConfig.MaxStep                      = aMaxStep;
    const MathRoot::ScalarResult aResult = MathRoot::NewtonInBounds(aFunc, 5.0, 3.0, 3.0, aConfig);
    EXPECT_EQ(aResult.Status, MathRoot::Status::NotConverged);
    ASSERT_TRUE(aResult.Root.has_value());
    ASSERT_TRUE(aResult.Value.has_value());
    EXPECT_DOUBLE_EQ(*aResult.Root, 3.0);
    EXPECT_DOUBLE_EQ(*aResult.Value, 5.0);
    EXPECT_TRUE(MathRoot::NewtonInBounds(aFunc, 5.0, 2.0, 2.0, aConfig).IsDone());
  }

  // In a range of non-zero length, a zero MaxStep is invalid.
  EXPECT_EQ(MathRoot::NewtonInBounds(aFunc, 2.5, 1.0, 3.0, aConfig).Status,
            MathUtils::Status::InvalidInput);
  aConfig.MaxStep = -1.0;
  EXPECT_EQ(MathRoot::NewtonInBounds(aFunc, 2.5, 3.0, 3.0, aConfig).Status,
            MathUtils::Status::InvalidInput);
}

TEST(MathRoot_NewtonInBoundsTest, GuessOutsideBoundsWithoutRoot)
{
  MathTest::Polynomial           aFunc({-4.0, 0.0, 1.0});
  MathRoot::NewtonInBoundsConfig aConfig;
  aConfig.XTolerance                   = 1.0e-6;
  const MathRoot::ScalarResult aResult = MathRoot::NewtonInBounds(aFunc, 0.0, 2.5, 3.0, aConfig);

  EXPECT_EQ(aResult.Status, MathRoot::Status::NotConverged);
  ASSERT_TRUE(aResult.Root.has_value());
  EXPECT_DOUBLE_EQ(*aResult.Root, 2.5);
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_DOUBLE_EQ(*aResult.Value, 2.25);
}

TEST(MathRoot_NewtonInBoundsTest, IterationLimit)
{
  MathTest::Polynomial aFunc({-4.0, 0.0, 1.0});
  const double         anInfinity = std::numeric_limits<double>::infinity();

  MathRoot::NewtonInBoundsConfig aConfig;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.MaxIterations = 5;
  const MathRoot::ScalarResult aNear =
    MathRoot::NewtonInBounds(aFunc, 2.1, -anInfinity, anInfinity, aConfig);
  ASSERT_TRUE(aNear.IsDone());
  EXPECT_LE(aNear.NbIterations, 5u);
  EXPECT_NEAR(*aNear.Root, 2.0, 1.0e-3);

  aConfig.MaxIterations = 3;
  const MathRoot::ScalarResult aFar =
    MathRoot::NewtonInBounds(aFunc, 50.0, -anInfinity, anInfinity, aConfig);
  EXPECT_EQ(aFar.Status, MathRoot::Status::MaxIterations);
  EXPECT_EQ(aFar.NbIterations, 3u);
}

TEST(MathRoot_BoolConversionTest, DefaultResultIsNotDone)
{
  const MathRoot::ScalarResult aResult;
  EXPECT_FALSE(aResult.IsDone());
  EXPECT_FALSE(aResult.Root.has_value());
}

//==================================================================================================

TEST(MathRoot_NewtonTest, IterationCount_NewtonVsBrent)
{
  SqrtTwoFunc aFunc;

  MathRoot::Config aConfig;
  aConfig.MaxIterations = 100;

  const MathRoot::ScalarResult aNewtonResult = MathRoot::Newton(aFunc, 1.5, aConfig);
  const MathRoot::ScalarResult aBrentResult  = MathRoot::Brent(aFunc, 1.0, 2.0, aConfig);

  ASSERT_TRUE(aNewtonResult.IsDone());
  ASSERT_TRUE(aBrentResult.IsDone());

  EXPECT_LE(aNewtonResult.NbIterations, aBrentResult.NbIterations);
  EXPECT_NEAR(*aNewtonResult.Root, *aBrentResult.Root, 1.0e-9);
}

TEST(MathRoot_BrentTest, RootOfTheLastStep_IsOK)
{
  struct LinearFunc
  {
    bool Value(double theX, double& theF)
    {
      theF = theX - 1.0;
      return true;
    }

    bool Values(double theX, double& theF, double& theDf)
    {
      theDf = 1.0;
      return Value(theX, theF);
    }
  } aFunc;

  MathUtils::Config aConfig;
  aConfig.MaxIterations                = 1;
  const MathUtils::ScalarResult aBrent = MathRoot::Brent(aFunc, 0.0, 3.0, aConfig);
  ASSERT_TRUE(aBrent.IsDone());
  EXPECT_DOUBLE_EQ(*aBrent.Root, 1.0);

  MathRoot::NewtonInBoundsConfig anInBounds;
  anInBounds.MaxIterations = 1;
  const MathUtils::ScalarResult aNewton =
    MathRoot::NewtonInBounds(aFunc, 3.0, 0.0, 4.0, anInBounds);
  ASSERT_TRUE(aNewton.IsDone());
  EXPECT_DOUBLE_EQ(*aNewton.Root, 1.0);
}

TEST(MathRoot_UtilsTest, FailedEvaluation_KeepsTheLastAcceptedPoint)
{
  // f = x^3 - 2, evaluated a given number of times only.
  struct Limited
  {
    size_t NbLeft = 0; //!< Number of evaluations which succeed

    bool Value(double theX, double& theF)
    {
      theF = theX * theX * theX - 2.0;
      if (NbLeft == 0)
      {
        return false;
      }
      --NbLeft;
      return true;
    }

    bool Values(double theX, double& theF, double& theDf)
    {
      theDf = 3.0 * theX * theX;
      return Value(theX, theF);
    }
  };

  const auto aCheck = [](const MathUtils::ScalarResult& theResult) {
    EXPECT_EQ(theResult.Status, MathUtils::Status::CallbackError);
    ASSERT_TRUE(theResult.Root.has_value());
    ASSERT_TRUE(theResult.Value.has_value());
    const double aRoot = *theResult.Root;
    EXPECT_DOUBLE_EQ(*theResult.Value, aRoot * aRoot * aRoot - 2.0);
  };

  // Evaluation succeeds at both ends and at one point of iterations.
  Limited aFunc{3};
  aCheck(MathRoot::Bisection(aFunc, 0.0, 3.0));
  aFunc = Limited{3};
  aCheck(MathRoot::BisectionNewton(aFunc, 0.0, 3.0));
  aFunc = Limited{3};
  aCheck(MathRoot::Brent(aFunc, 0.0, 3.0));
  aFunc = Limited{3};
  aCheck(MathRoot::NewtonBounded(aFunc, 2.0, 0.0, 3.0));
  aFunc = Limited{2};
  aCheck(MathRoot::Newton(aFunc, 2.0));
  aFunc = Limited{2};
  aCheck(MathRoot::NewtonInBounds(aFunc, 2.0, 0.0, 3.0, MathRoot::NewtonInBoundsConfig()));

  // A failure at first point gives no root.
  aFunc = Limited{0};
  EXPECT_FALSE(MathRoot::Newton(aFunc, 2.0).Root.has_value());
}
