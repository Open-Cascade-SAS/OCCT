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

#include <MathInteg_Gauss.hxx>
#include <MathInteg_Kronrod.hxx>
#include <MathInteg_DoubleExp.hxx>
#include <MathInteg_Multiple.hxx>
#include <MathInteg_Set.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_FunctorScalar.hxx>
#include <MathUtils_Gauss.hxx>
#include <MathUtils_GaussKronrodWeights.hxx>

#include <NCollection_Array1.hxx>

#include <cmath>
#include <initializer_list>
#include <limits>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-10;

//! Constant function: f(x) = 5
//! Integral from a to b = 5*(b-a)
class ConstantFunc
{
public:
  bool Value(double, double& theF) const
  {
    theF = 5.0;
    return true;
  }
};

//! Linear function: f(x) = 2x + 1
//! Integral from a to b = x^2 + x |_a^b
class LinearFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = 2.0 * theX + 1.0;
    return true;
  }
};

//! Quadratic function: f(x) = x^2
//! Integral from 0 to 1 = 1/3
class QuadraticFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = theX * theX;
    return true;
  }
};

//! Sine function: f(x) = sin(x)
//! Integral from 0 to PI = 2
class SinFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::sin(theX);
    return true;
  }
};

//! Cosine function: f(x) = cos(x)
//! Integral from 0 to PI/2 = 1
class CosFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::cos(theX);
    return true;
  }
};

//! Exponential function: f(x) = e^x
//! Integral from 0 to 1 = e - 1
class ExpFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::exp(theX);
    return true;
  }
};

//! Gaussian function: f(x) = e^(-x^2)
//! Integral from -inf to inf = sqrt(PI)
class GaussianFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::exp(-theX * theX);
    return true;
  }
};

//! Reciprocal function: f(x) = 1/x
//! Integral from 1 to e = 1
class ReciprocalFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = 1.0 / theX;
    return true;
  }
};

//! Oscillatory function: f(x) = sin(10x)
//! Requires more points or subdivision
class OscillatoryFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::sin(10.0 * theX);
    return true;
  }
};

//! Square root: f(x) = sqrt(x)
//! Integral from 0 to 1 = 2/3
class SqrtFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::sqrt(theX);
    return true;
  }
};

class FailingFunc
{
public:
  bool Value(double, double&) const { return false; }
};

class NonFiniteFunc
{
public:
  bool Value(double, double& theF) const
  {
    theF = std::numeric_limits<double>::quiet_NaN();
    return true;
  }
};

class KinkFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::abs(theX - 0.3141592653589793);
    return true;
  }
};

class DampedCosineFunc
{
public:
  bool Value(double theX, double& theF)
  {
    theF = std::exp(-theX) * std::cos(2.0 * theX);
    return true;
  }
};

class ExponentialSineFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::exp(std::sin(theX));
    return true;
  }
};

class ShiftedRationalFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = 1.0 / (theX * theX + theX + 1.0);
    return true;
  }
};

class ShiftedGaussianFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    const double aShift = theX - 0.4;
    theF                = std::exp(-2.3 * aShift * aShift);
    return true;
  }
};

class RationalOscillationFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::cos(37.0 * theX) / (1.0 + theX * theX);
    return true;
  }
};

class LogCosineFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::log1p(theX * theX) * std::cos(0.5 * theX);
    return true;
  }
};

class SquareRootLogFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::sqrt(theX) * std::log1p(theX);
    return true;
  }
};

//! Power function: f(x) = x^n
class PowerFunc
{
public:
  explicit PowerFunc(int thePower)
      : myPower(thePower)
  {
  }

  bool Value(double theX, double& theF) const
  {
    theF = std::pow(theX, myPower);
    return true;
  }

private:
  int myPower; //!< exponent
};

//! Polynomial: f(x) = a*x^2 + b*x + c
class SecondDegreeFunc
{
public:
  SecondDegreeFunc(double theA, double theB, double theC)
      : myA(theA),
        myB(theB),
        myC(theC)
  {
  }

  bool Value(double theX, double& theF) const
  {
    theF = myA * theX * theX + myB * theX + myC;
    return true;
  }

private:
  double myA; //!< coefficient of x^2
  double myB; //!< coefficient of x
  double myC; //!< constant term
};
} // namespace

// ============================================================================
// Basic Gauss quadrature tests
// ============================================================================

TEST(MathInteg_GaussTest, ConstantFunction)
{
  ConstantFunc aFunc;
  // Integral of 5 from 0 to 2 = 10
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 2.0, 3);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 10.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, LinearFunction)
{
  LinearFunc aFunc;
  // Integral of (2x+1) from 0 to 3 = [x^2 + x]_0^3 = 9 + 3 = 12
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 3.0, 3);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 12.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, QuadraticFunction)
{
  QuadraticFunc aFunc;
  // Integral of x^2 from 0 to 1 = 1/3
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, 3);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 1.0 / 3.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, SineFunction)
{
  SinFunc aFunc;
  // Integral of sin(x) from 0 to PI = 2
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 15);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, CosineFunction)
{
  CosFunc aFunc;
  // Integral of cos(x) from 0 to PI/2 = 1
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI / 2.0, 15);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 1.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, ExponentialFunction)
{
  ExpFunc aFunc;
  // Integral of e^x from 0 to 1 = e - 1
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, 15);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, std::exp(1.0) - 1.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, ReciprocalFunction)
{
  ReciprocalFunc aFunc;
  // Integral of 1/x from 1 to e = ln(e) - ln(1) = 1
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 1.0, std::exp(1.0), 15);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 1.0, THE_TOLERANCE);
}

// ============================================================================
// Different quadrature orders
// ============================================================================

TEST(MathInteg_GaussTest, Order3)
{
  QuadraticFunc          aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, 3);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbPoints, 3);
  EXPECT_NEAR(*aResult.Value, 1.0 / 3.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, Order5)
{
  QuadraticFunc          aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, 5);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbPoints, 5);
  EXPECT_NEAR(*aResult.Value, 1.0 / 3.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, Order7)
{
  QuadraticFunc          aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, 7);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbPoints, 7);
  EXPECT_NEAR(*aResult.Value, 1.0 / 3.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, Order15)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 15);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbPoints, 15);
  EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, Order21)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 21);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbPoints, 21);
  EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, Order9)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 9);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbPoints, 9);
  EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, Order61)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 61);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbPoints, 61);
  EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, InvalidOrderNonPositive)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 0);
  EXPECT_EQ(aResult.Status, MathInteg::Status::InvalidInput);
}

// ============================================================================
// Polynomial exactness tests
// ============================================================================

TEST(MathInteg_GaussTest, PolynomialExactness_Order3)
{
  // Three points are exact up to degree 5. Integral of x^4 over [-1, 1] is 2/5.
  auto                         aFunc   = MathUtils::MakeScalar([](double theX, double& theF) {
    theF = theX * theX * theX * theX;
    return true;
  });
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, -1.0, 1.0, 3);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0 / 5.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, PolynomialExactness_Order7)
{
  // Seven points are exact up to degree 13. Integral of x^12 over [-1, 1] is 2/13.
  auto                         aFunc   = MathUtils::MakeScalar([](double theX, double& theF) {
    theF = std::pow(theX, 12);
    return true;
  });
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, -1.0, 1.0, 7);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0 / 13.0, THE_TOLERANCE);
}

// ============================================================================
// Adaptive Gauss tests
// ============================================================================

TEST(MathInteg_GaussAdaptiveTest, SineFunction)
{
  SinFunc                        aFunc;
  MathInteg::GaussAdaptiveConfig aConfig;
  aConfig.Tolerance = 1.0e-12;

  MathInteg::IntegResult aResult = MathInteg::GaussAdaptive(aFunc, 0.0, MathUtils::THE_PI, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0, 1.0e-11);
}

TEST(MathInteg_GaussAdaptiveTest, ExponentialFunction)
{
  ExpFunc                        aFunc;
  MathInteg::GaussAdaptiveConfig aConfig;
  aConfig.Tolerance = 1.0e-12;

  MathInteg::IntegResult aResult = MathInteg::GaussAdaptive(aFunc, 0.0, 1.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, std::exp(1.0) - 1.0, 1.0e-11);
}

TEST(MathInteg_GaussAdaptiveTest, OscillatoryFunction)
{
  OscillatoryFunc                aFunc;
  MathInteg::GaussAdaptiveConfig aConfig;
  aConfig.Tolerance     = 1.0e-8;
  aConfig.MaxIterations = 20;

  // Integral of sin(10x) from 0 to PI = (1 - cos(10*PI))/10 = 0
  MathInteg::IntegResult aResult = MathInteg::GaussAdaptive(aFunc, 0.0, MathUtils::THE_PI, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6);
}

TEST(MathInteg_GaussAdaptiveTest, ProvidesErrorEstimate)
{
  SinFunc                        aFunc;
  MathInteg::GaussAdaptiveConfig aConfig;
  aConfig.Tolerance = 1.0e-8;

  MathInteg::IntegResult aResult = MathInteg::GaussAdaptive(aFunc, 0.0, MathUtils::THE_PI, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.AbsoluteError.has_value());
  EXPECT_TRUE(std::isfinite(*aResult.AbsoluteError));
  EXPECT_GE(*aResult.AbsoluteError, 0.0);
  EXPECT_LT(*aResult.AbsoluteError, 1.0e-6);
}

TEST(MathInteg_GaussAdaptiveTest, UsesConfiguredOrders)
{
  QuadraticFunc                  aFunc;
  MathInteg::GaussAdaptiveConfig aConfig;
  aConfig.InitialOrder  = 9;
  aConfig.MaxOrder      = 18;
  aConfig.Tolerance     = 1.0e-12;
  aConfig.MaxIterations = 2;

  MathInteg::IntegResult aResult = MathInteg::GaussAdaptive(aFunc, 0.0, 1.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbPoints, 27u);
  EXPECT_NEAR(*aResult.Value, 1.0 / 3.0, THE_TOLERANCE);
}

// ============================================================================
// Composite Gauss tests
// ============================================================================

TEST(MathInteg_GaussCompositeTest, SineFunction)
{
  SinFunc aFunc;
  // 10 subintervals with 7-point Gauss each
  MathInteg::IntegResult aResult = MathInteg::GaussComposite(aFunc, 0.0, MathUtils::THE_PI, 10, 7);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE);
  EXPECT_EQ(aResult.NbPoints, 70); // 10 * 7
}

TEST(MathInteg_GaussCompositeTest, OscillatoryFunction)
{
  OscillatoryFunc aFunc;
  // More subintervals for oscillatory function
  MathInteg::IntegResult aResult = MathInteg::GaussComposite(aFunc, 0.0, MathUtils::THE_PI, 50, 7);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
}

TEST(MathInteg_GaussCompositeTest, GaussianFunction)
{
  GaussianFunc aFunc;
  // Integral from -3 to 3 (approximates -inf to inf)
  MathInteg::IntegResult aResult = MathInteg::GaussComposite(aFunc, -3.0, 3.0, 50, 15);
  ASSERT_TRUE(aResult.IsDone());
  // Should be close to sqrt(PI) ~= 1.7724538509
  EXPECT_NEAR(*aResult.Value, std::sqrt(MathUtils::THE_PI), 1.0e-4);
}

TEST(MathInteg_GaussCompositeTest, InvalidSubintervals)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::GaussComposite(aFunc, 0.0, MathUtils::THE_PI, 0, 7);
  EXPECT_EQ(aResult.Status, MathInteg::Status::InvalidInput);
}

// ============================================================================
// Integration bounds tests
// ============================================================================

TEST(MathInteg_BoundsTest, ReversedBounds)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, MathUtils::THE_PI, 0.0, 15);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, -2.0, THE_TOLERANCE);
}

TEST(MathInteg_BoundsTest, NegativeBounds)
{
  QuadraticFunc aFunc;
  // Integral of x^2 from -1 to 1 = 2/3
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, -1.0, 1.0, 7);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0 / 3.0, THE_TOLERANCE);
}

TEST(MathInteg_BoundsTest, SmallInterval)
{
  SinFunc aFunc;
  // Very small interval
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 0.001, 15);
  ASSERT_TRUE(aResult.IsDone());
  // sin(x) ~= x for small x, so integral ~= x^2/2 = 0.0000005
  EXPECT_NEAR(*aResult.Value, 0.0000005, 1.0e-10);
}

TEST(MathInteg_BoundsTest, LargeInterval)
{
  // f(x) = 1/(1+x^2), integral from -inf to inf = PI
  class LorentzianFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = 1.0 / (1.0 + theX * theX);
      return true;
    }
  };

  LorentzianFunc aFunc;
  // Approximate with large but finite bounds
  MathInteg::IntegResult aResult = MathInteg::GaussComposite(aFunc, -100.0, 100.0, 200, 15);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value,
              MathUtils::THE_PI,
              0.05); // Wide tolerance for infinite integral approximation
}

// ============================================================================
// Special functions tests
// ============================================================================

TEST(MathInteg_SpecialTest, SqrtFunction)
{
  SqrtFunc aFunc;
  // Integral of sqrt(x) from 0 to 1 = 2/3
  // Note: integrand has singularity in derivative at x=0
  // Use composite integration to avoid singularity issue
  MathInteg::IntegResult aResult = MathInteg::GaussComposite(aFunc, 0.001, 1.0, 20, 15);
  ASSERT_TRUE(aResult.IsDone());
  // Integral from 0.001 to 1 is slightly less than 2/3
  const double aExpected = (2.0 / 3.0) * (1.0 - std::pow(0.001, 1.5));
  EXPECT_NEAR(*aResult.Value, aExpected, 1.0e-6);
}

// ============================================================================
// Boolean conversion tests
// ============================================================================

TEST(MathInteg_BoolConversionTest, SuccessfulResultIsTrue)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 15);
  EXPECT_TRUE(static_cast<bool>(aResult));
}

TEST(MathInteg_BoolConversionTest, InvalidInputIsFalse)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 0);
  EXPECT_FALSE(static_cast<bool>(aResult));
}

// ============================================================================
// Accuracy comparison tests
// ============================================================================

TEST(MathInteg_AccuracyTest, HigherOrderMoreAccurate)
{
  SinFunc      aFunc;
  const double aExact = 2.0;

  MathInteg::IntegResult aResult3  = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 3);
  MathInteg::IntegResult aResult7  = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 7);
  MathInteg::IntegResult aResult15 = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 15);

  ASSERT_TRUE(aResult3.IsDone());
  ASSERT_TRUE(aResult7.IsDone());
  ASSERT_TRUE(aResult15.IsDone());

  double aError3  = std::abs(*aResult3.Value - aExact);
  double aError7  = std::abs(*aResult7.Value - aExact);
  double aError15 = std::abs(*aResult15.Value - aExact);

  EXPECT_GT(aError3, aError7);
  EXPECT_GT(aError7, aError15);
}

TEST(MathInteg_CorrectnessTest, FixedRulesPropagateCallbackAndNonFiniteFailures)
{
  FailingFunc   aFailingFunc;
  NonFiniteFunc aNonFiniteFunc;

  MathInteg::IntegResult aGaussCallback    = MathInteg::Gauss(aFailingFunc, 0.0, 1.0, 7);
  MathInteg::IntegResult aGaussNonFinite   = MathInteg::Gauss(aNonFiniteFunc, 0.0, 1.0, 7);
  MathInteg::IntegResult aKronrodCallback  = MathInteg::KronrodRule(aFailingFunc, 0.0, 1.0, 7);
  MathInteg::IntegResult aKronrodNonFinite = MathInteg::KronrodRule(aNonFiniteFunc, 0.0, 1.0, 7);

  EXPECT_EQ(aGaussCallback.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(aGaussNonFinite.Status, MathInteg::Status::NumericalError);
  EXPECT_EQ(aKronrodCallback.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(aKronrodNonFinite.Status, MathInteg::Status::NumericalError);
  EXPECT_EQ(aGaussCallback.NbPoints, 1u);
  EXPECT_EQ(aGaussNonFinite.NbPoints, 1u);
  EXPECT_EQ(aKronrodCallback.NbPoints, 1u);
  EXPECT_EQ(aKronrodNonFinite.NbPoints, 1u);
}

TEST(MathInteg_CorrectnessTest, AdaptiveRulesPreserveChildCallbackStatus)
{
  class DelayedFailure
  {
  public:
    explicit DelayedFailure(size_t theSuccessfulCalls)
        : mySuccessfulCalls(theSuccessfulCalls)
    {
    }

    bool Value(double theX, double& theF)
    {
      if (myCalls++ >= mySuccessfulCalls)
      {
        return false;
      }
      theF = std::abs(theX - 0.3141592653589793);
      return true;
    }

  private:
    size_t mySuccessfulCalls;
    size_t myCalls = 0;
  };

  DelayedFailure                 aGaussFunc(3);
  MathInteg::GaussAdaptiveConfig aGaussConfig;
  aGaussConfig.InitialOrder  = 1;
  aGaussConfig.MaxOrder      = 2;
  aGaussConfig.MaxIterations = 10;
  aGaussConfig.Tolerance     = 1.0e-15;
  MathInteg::IntegResult aGaussResult =
    MathInteg::GaussAdaptive(aGaussFunc, 0.0, 1.0, aGaussConfig);

  DelayedFailure           aKronrodFunc(15);
  MathInteg::KronrodConfig aKronrodConfig;
  aKronrodConfig.MaxIterations = 10;
  aKronrodConfig.Tolerance     = 1.0e-15;
  MathInteg::IntegResult aKronrodResult =
    MathInteg::Kronrod(aKronrodFunc, 0.0, 1.0, aKronrodConfig);

  EXPECT_EQ(aGaussResult.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(aGaussResult.NbPoints, 4u);
  EXPECT_EQ(aKronrodResult.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(aKronrodResult.NbPoints, 16u);
}

TEST(MathInteg_KronrodTest, AutoCountsExploratoryAndAdaptiveEvaluations)
{
  class CountingKink
  {
  public:
    bool Value(double theX, double& theF)
    {
      ++NbCalls;
      theF = std::abs(theX - 0.3141592653589793);
      return true;
    }

    size_t NbCalls = 0;
  };

  CountingKink           aFunc;
  MathInteg::IntegResult aResult = MathInteg::KronrodAuto(aFunc, 0.0, 1.0, 1.0e-30, 7);

  EXPECT_EQ(aResult.NbPoints, aFunc.NbCalls);
  EXPECT_GT(aResult.NbPoints, 15u);
}

TEST(MathInteg_KronrodTest, AppliesQuadpackRoundoffFloor)
{
  ConstantFunc           aFunc;
  MathInteg::IntegResult aResult = MathInteg::KronrodRule(aFunc, 0.0, 2.0, 7);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.AbsoluteError.has_value());
  EXPECT_GE(*aResult.AbsoluteError,
            50.0 * std::numeric_limits<double>::epsilon() * std::abs(*aResult.Value));
}

TEST(MathInteg_KronrodTest, UnrepresentableMidpointIsNotConverged)
{
  ConstantFunc aFunc;
  const double aLower  = 0x1.0p52;
  const double anUpper = std::nextafter(aLower, std::numeric_limits<double>::infinity());
  MathInteg::KronrodConfig aConfig;
  aConfig.Tolerance     = 1.0e-30;
  aConfig.MaxIterations = 2;

  MathInteg::IntegResult aResult = MathInteg::Kronrod(aFunc, aLower, anUpper, aConfig);

  EXPECT_EQ(aResult.Status, MathInteg::Status::NotConverged);
  EXPECT_EQ(aResult.NbIterations, 1u);
}

TEST(MathInteg_CorrectnessTest, FiniteRulesHandleZeroWidthAndRejectNonFiniteIntervals)
{
  FailingFunc      aFunc;
  constexpr double anInf = std::numeric_limits<double>::infinity();

  for (const MathInteg::IntegResult& aResult : std::initializer_list<MathInteg::IntegResult>{
         MathInteg::Gauss(aFunc, 1.0, 1.0, 100),
         MathInteg::GaussAdaptive(aFunc, 1.0, 1.0),
         MathInteg::GaussComposite(aFunc, 1.0, 1.0, 4, 100),
         MathInteg::KronrodRule(aFunc, 1.0, 1.0),
         MathInteg::Kronrod(aFunc, 1.0, 1.0),
         MathInteg::KronrodAuto(aFunc, 1.0, 1.0),
         MathInteg::TanhSinh(aFunc, 1.0, 1.0),
         MathInteg::DoubleExponential(aFunc, 1.0, 1.0),
         MathInteg::TanhSinhWithSingularity(aFunc, 1.0, 1.0, 1.0)})
  {
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_TRUE(aResult.Value.has_value());
    EXPECT_DOUBLE_EQ(*aResult.Value, 0.0);
    ASSERT_TRUE(aResult.AbsoluteError.has_value());
    EXPECT_DOUBLE_EQ(*aResult.AbsoluteError, 0.0);
    EXPECT_EQ(aResult.NbPoints, 0u);
  }

  EXPECT_EQ(MathInteg::Gauss(aFunc, 0.0, anInf, 7).Status, MathInteg::Status::InvalidInput);
  EXPECT_EQ(MathInteg::KronrodRule(aFunc, 0.0, 1.0, 31).Status, MathInteg::Status::InvalidInput);
  EXPECT_EQ(MathInteg::TanhSinh(aFunc, 0.0, anInf).Status, MathInteg::Status::InvalidInput);
}

TEST(MathInteg_GaussTest, OrderAbove61IsClamped)
{
  ConstantFunc                 aFunc;
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, 100);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 5.0, THE_TOLERANCE);
  EXPECT_EQ(aResult.NbPoints, 61u);
}

TEST(MathInteg_GaussAdaptiveTest, WorkBudgetExhaustionRetainsEstimateAndError)
{
  KinkFunc                       aFunc;
  MathInteg::GaussAdaptiveConfig aConfig;
  aConfig.InitialOrder  = 1;
  aConfig.MaxOrder      = 2;
  aConfig.MaxIterations = 1;
  aConfig.Tolerance     = 1.0e-15;

  MathInteg::IntegResult aResult = MathInteg::GaussAdaptive(aFunc, 0.0, 1.0, aConfig);
  EXPECT_EQ(aResult.Status, MathInteg::Status::MaxIterations);
  EXPECT_TRUE(aResult.Value.has_value());
  EXPECT_TRUE(aResult.AbsoluteError.has_value());
  EXPECT_GT(*aResult.AbsoluteError, 0.0);
  EXPECT_EQ(aResult.NbIterations, 1u);
  EXPECT_EQ(aResult.NbPoints, 3u);
}

TEST(MathInteg_KronrodTest, UnattainableToleranceIsNotSuccess)
{
  KinkFunc                 aFunc;
  MathInteg::KronrodConfig aConfig;
  aConfig.MaxIterations = 1;
  aConfig.Tolerance     = 1.0e-16;

  MathInteg::IntegResult aResult = MathInteg::Kronrod(aFunc, 0.0, 1.0, aConfig);
  EXPECT_EQ(aResult.Status, MathInteg::Status::MaxIterations);
  EXPECT_TRUE(aResult.Value.has_value());
  EXPECT_TRUE(aResult.AbsoluteError.has_value());
}

TEST(MathInteg_KronrodTest, DampedCosineOverPi)
{
  DampedCosineFunc             aFunc;
  MathInteg::KronrodConfig     aConfig(1.0e-12, 100);
  const MathUtils::IntegResult aResult = MathInteg::Kronrod(aFunc, 0.0, MathUtils::THE_PI, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 0.19135721634724556, 1.0e-11);
}

TEST(MathInteg_DoubleExpTest, CallbackFailureAndLevelExhaustionAreReported)
{
  FailingFunc                aFailingFunc;
  KinkFunc                   aKinkFunc;
  MathInteg::DoubleExpConfig aConfig;
  aConfig.MaxIterations = 1;

  MathInteg::IntegResult aFailure     = MathInteg::TanhSinh(aFailingFunc, 0.0, 1.0, aConfig);
  MathInteg::IntegResult anExhausted  = MathInteg::TanhSinh(aKinkFunc, 0.0, 1.0, aConfig);
  MathInteg::IntegResult anExpFailure = MathInteg::ExpSinh(aFailingFunc, 0.0, aConfig);
  MathInteg::IntegResult aSinhFailure = MathInteg::SinhSinh(aFailingFunc, aConfig);
  EXPECT_EQ(aFailure.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(anExpFailure.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(aSinhFailure.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(anExhausted.Status, MathInteg::Status::MaxIterations);
  EXPECT_TRUE(anExhausted.Value.has_value());
  EXPECT_FALSE(anExhausted.AbsoluteError.has_value());
}

TEST(MathInteg_CorrectnessTest, SingularSampleIsNumericalError)
{
  class SingularFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = 1.0 / theX;
      return true;
    }
  };

  SingularFunc aFunc;
  EXPECT_EQ(MathInteg::Gauss(aFunc, -1.0, 1.0, 3).Status, MathInteg::Status::NumericalError);
}

TEST(MathInteg_MultipleTest, ValidatesDimensionsAndPropagatesCallbackFailure)
{
  class MultipleFunc
  {
  public:
    bool Value(const MathUtils_Vector&, double&) const { return false; }
  };

  MultipleFunc               aFunc;
  MathUtils_Vector           aLower(3, 4, 0.0);
  MathUtils_Vector           anUpper(5, 6, 1.0);
  NCollection_Array1<size_t> anOrders(7, 8);
  anOrders.Init(2);
  MathInteg::IntegResult aResult = MathInteg::GaussMultiple(aFunc, 2, aLower, anUpper, anOrders);
  EXPECT_EQ(aResult.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(aResult.NbPoints, 1u);

  anUpper(5) = 0.0;
  aResult    = MathInteg::GaussMultiple(aFunc, 2, aLower, anUpper, anOrders);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_DOUBLE_EQ(*aResult.Value, 0.0);
  EXPECT_EQ(aResult.NbPoints, 0u);
}

TEST(MathInteg_SetTest, UsesArbitraryBoundsAndRejectsNonFiniteComponents)
{
  class SetFunc
  {
  public:
    int NbEquations() const { return 2; }

    bool Value(const MathUtils_Vector&, MathUtils_Vector& theValues) const
    {
      theValues.ChangeAt(0) = 1.0;
      theValues.ChangeAt(1) = std::numeric_limits<double>::infinity();
      return true;
    }
  };

  SetFunc              aFunc;
  MathInteg::SetResult aResult = MathInteg::GaussSet(aFunc, 0.0, 1.0, 3);
  EXPECT_EQ(aResult.Status, MathInteg::Status::NumericalError);
  EXPECT_EQ(aResult.NbPoints, 1u);
}

TEST(MathInteg_SetTest, CallbackFailureIsDistinctFromNonFiniteComponents)
{
  class FailingSetFunc
  {
  public:
    int NbEquations() const { return 1; }

    bool Value(const MathUtils_Vector&, MathUtils_Vector&) const { return false; }
  };

  FailingSetFunc       aFunc;
  MathInteg::SetResult aResult = MathInteg::GaussSet(aFunc, 0.0, 1.0, 3);
  EXPECT_EQ(aResult.Status, MathInteg::Status::CallbackError);
  EXPECT_EQ(aResult.NbPoints, 1u);

  aResult = MathInteg::GaussSet(aFunc, 1.0, 1.0, 100);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Values.has_value());
  EXPECT_DOUBLE_EQ(aResult.Values->At(0), 0.0);
  EXPECT_EQ(aResult.NbPoints, 0u);
}

TEST(MathInteg_BoundsTest, FiniteRulesPreserveIntervalOrientation)
{
  class MultipleConstantFunc
  {
  public:
    bool Value(const MathUtils_Vector&, double& theF) const
    {
      theF = 1.0;
      return true;
    }
  };

  class SetConstantFunc
  {
  public:
    int NbEquations() const { return 1; }

    bool Value(const MathUtils_Vector&, MathUtils_Vector& theF) const
    {
      theF.ChangeAt(0) = 1.0;
      return true;
    }
  };

  SinFunc                    aSinFunc;
  MathInteg::IntegResult     aKronrod = MathInteg::KronrodRule(aSinFunc, MathUtils::THE_PI, 0.0, 7);
  MathInteg::IntegResult     aTanhSinh = MathInteg::TanhSinh(aSinFunc, MathUtils::THE_PI, 0.0);
  MultipleConstantFunc       aMultipleFunc;
  MathUtils_Vector           aLower(2);
  MathUtils_Vector           anUpper(2);
  NCollection_Array1<size_t> anOrders(size_t{2});
  anOrders.Init(2);
  aLower.ChangeAt(0)  = 1.0;
  aLower.ChangeAt(1)  = 0.0;
  anUpper.ChangeAt(0) = 0.0;
  anUpper.ChangeAt(1) = 2.0;
  MathInteg::IntegResult aMultiple =
    MathInteg::GaussMultiple(aMultipleFunc, 2, aLower, anUpper, anOrders);
  SetConstantFunc      aSetFunc;
  MathInteg::SetResult aSet = MathInteg::GaussSet(aSetFunc, 2.0, 0.0, 3);

  ASSERT_TRUE(aKronrod.IsDone());
  ASSERT_TRUE(aTanhSinh.IsDone());
  ASSERT_TRUE(aMultiple.IsDone());
  ASSERT_TRUE(aSet.IsDone());
  ASSERT_TRUE(aSet.Values.has_value());
  EXPECT_NEAR(*aKronrod.Value, -2.0, THE_TOLERANCE);
  EXPECT_NEAR(*aTanhSinh.Value, -2.0, 1.0e-6);
  EXPECT_NEAR(*aMultiple.Value, -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aSet.Values->At(0), -2.0, THE_TOLERANCE);
}

TEST(MathInteg_DoubleExpTest, TinyStepIsBoundedPerLevel)
{
  class ZeroFunc
  {
  public:
    bool Value(double, double& theF) const
    {
      theF = 0.0;
      return true;
    }
  };

  ZeroFunc                   aFunc;
  MathInteg::DoubleExpConfig aConfig;
  aConfig.StepFactor        = std::numeric_limits<double>::denorm_min();
  aConfig.MaxPointsPerLevel = 4;

  MathInteg::IntegResult aTanhResult = MathInteg::TanhSinh(aFunc, 0.0, 1.0, aConfig);
  MathInteg::IntegResult anExpResult = MathInteg::ExpSinh(aFunc, 0.0, aConfig);
  MathInteg::IntegResult aSinhResult = MathInteg::SinhSinh(aFunc, aConfig);

  EXPECT_EQ(aTanhResult.Status, MathInteg::Status::MaxIterations);
  EXPECT_EQ(anExpResult.Status, MathInteg::Status::MaxIterations);
  EXPECT_EQ(aSinhResult.Status, MathInteg::Status::MaxIterations);
  EXPECT_EQ(aTanhResult.NbPoints, 4u);
  EXPECT_EQ(anExpResult.NbPoints, 4u);
  EXPECT_EQ(aSinhResult.NbPoints, 4u);
}

TEST(MathInteg_CorrectnessTest, SmallIntegralsUseRelativeTolerance)
{
  class ScaledKinkFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = 1.0e-12 * std::abs(theX - 0.3141592653589793);
      return true;
    }
  };

  class CountingScaledKinkFunc
  {
  public:
    bool Value(double theX, double& theF)
    {
      ++NbCalls;
      theF = 1.0e-12 * std::abs(theX - 0.3141592653589793);
      return true;
    }

    size_t NbCalls = 0;
  };

  ScaledKinkFunc                 aGaussFunc;
  MathInteg::GaussAdaptiveConfig aGaussConfig;
  aGaussConfig.InitialOrder  = 1;
  aGaussConfig.MaxOrder      = 2;
  aGaussConfig.MaxIterations = 1;
  aGaussConfig.Tolerance     = 1.0e-10;
  MathInteg::IntegResult aGaussResult =
    MathInteg::GaussAdaptive(aGaussFunc, 0.0, 1.0, aGaussConfig);

  ScaledKinkFunc           aKronrodFunc;
  MathInteg::KronrodConfig aKronrodConfig;
  aKronrodConfig.MaxIterations = 1;
  aKronrodConfig.Tolerance     = 1.0e-10;
  MathInteg::IntegResult aKronrodResult =
    MathInteg::Kronrod(aKronrodFunc, 0.0, 1.0, aKronrodConfig);

  ScaledKinkFunc             aDoubleExpFunc;
  MathInteg::DoubleExpConfig aDoubleExpConfig;
  aDoubleExpConfig.MaxIterations = 2;
  aDoubleExpConfig.Tolerance     = 1.0e-10;
  MathInteg::IntegResult aDoubleExpResult =
    MathInteg::TanhSinh(aDoubleExpFunc, 0.0, 1.0, aDoubleExpConfig);

  CountingScaledKinkFunc aAutoFunc;
  MathInteg::IntegResult aAutoResult = MathInteg::KronrodAuto(aAutoFunc, 0.0, 1.0, 1.0e-10, 7);

  EXPECT_EQ(aGaussResult.Status, MathInteg::Status::MaxIterations);
  EXPECT_EQ(aKronrodResult.Status, MathInteg::Status::MaxIterations);
  EXPECT_EQ(aDoubleExpResult.Status, MathInteg::Status::MaxIterations);
  EXPECT_EQ(aAutoResult.NbPoints, aAutoFunc.NbCalls);
  EXPECT_GT(aAutoResult.NbPoints, 15u);
}

TEST(MathInteg_KronrodTest, RuleOnOddFunctionGivesZero)
{
  SinFunc                aFunc;
  MathInteg::IntegResult aResult =
    MathInteg::KronrodRule(aFunc, -MathUtils::THE_PI, MathUtils::THE_PI, 7);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathInteg_SetTest, RejectsNegativeEquationCountBeforeAllocation)
{
  class NegativeSizeFunc
  {
  public:
    int NbEquations() const { return -1; }

    bool Value(const MathUtils_Vector&, MathUtils_Vector&) const { return true; }
  };

  NegativeSizeFunc     aFunc;
  MathInteg::SetResult aResult = MathInteg::GaussSet(aFunc, 0.0, 1.0, 3);
  EXPECT_EQ(aResult.Status, MathInteg::Status::InvalidInput);
  EXPECT_EQ(aResult.NbPoints, 0u);
}

TEST(MathInteg_GaussTest, ExponentialSineOnFiniteInterval)
{
  ExponentialSineFunc    aFunc;
  MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.3, 21);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 2.3771445613036857, 2.0e-13);
}

TEST(MathInteg_KronrodTest, ShiftedRationalOnFiniteInterval)
{
  ShiftedRationalFunc      aFunc;
  MathInteg::KronrodConfig aConfig(1.0e-12, 100);
  MathInteg::IntegResult   aResult = MathInteg::Kronrod(aFunc, -0.4, 2.3, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 1.3346874620709692, 2.0e-11);
}

TEST(MathInteg_GaussCompositeTest, ShiftedGaussianOnFiniteInterval)
{
  ShiftedGaussianFunc    aFunc;
  MathInteg::IntegResult aResult = MathInteg::GaussComposite(aFunc, -1.2, 2.1, 16, 15);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 1.1682152570688034, 2.0e-13);
}

TEST(MathInteg_GaussCompositeTest, RationalOscillationOnFiniteInterval)
{
  RationalOscillationFunc aFunc;
  MathInteg::IntegResult  aResult = MathInteg::GaussComposite(aFunc, 0.2, 3.4, 64, 15);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, -0.023002601281013002, 2.0e-12);
}

TEST(MathInteg_KronrodTest, LogCosineOnAsymmetricInterval)
{
  LogCosineFunc            aFunc;
  MathInteg::KronrodConfig aConfig(1.0e-12, 100);
  MathInteg::IntegResult   aResult = MathInteg::Kronrod(aFunc, -0.7, 2.4, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 1.4805767078645715, 2.0e-11);
}

TEST(MathInteg_DoubleExpTest, ReversedSquareRootLogInterval)
{
  SquareRootLogFunc          aFunc;
  MathInteg::DoubleExpConfig aConfig(1.0e-11, 12);
  MathInteg::IntegResult     aResult = MathInteg::TanhSinh(aFunc, 2.0, 0.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, -1.4263470681209449, 2.0e-9);
}

// ============================================================================
// Integrals of polynomials and elementary functions with known values
// ============================================================================

TEST(MathInteg_GaussTest, ConstantExactToRounding)
{
  SecondDegreeFunc             aFunc(0.0, 0.0, 5.0);
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 2.0, 4);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 10.0, 1.0e-12);
}

TEST(MathInteg_GaussTest, TwoPointRuleOnLinear)
{
  SecondDegreeFunc             aFunc(0.0, 2.0, 3.0);
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 1.0, 4.0, 2);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 24.0, 1.0e-12);
}

TEST(MathInteg_GaussTest, ShiftedSquare)
{
  // Integral of (x - 1)^2 from 0 to 2 = 2/3
  SecondDegreeFunc             aFunc(1.0, -2.0, 1.0);
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 2.0, 3);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0 / 3.0, 1.0e-12);
}

TEST(MathInteg_GaussTest, TenPointRuleOnSine)
{
  SinFunc                      aFunc;
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 10);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, SquareWithSeveralOrders)
{
  // A rule of two or more points is exact for x^2.
  QuadraticFunc aFunc;
  for (const size_t anOrder : {2, 3, 5, 10, 20})
  {
    const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, anOrder);
    ASSERT_TRUE(aResult.IsDone()) << anOrder;
    EXPECT_NEAR(*aResult.Value, 1.0 / 3.0, 1.0e-12) << anOrder;
  }
}

TEST(MathInteg_GaussTest, OddFunctionOnSymmetricInterval)
{
  SecondDegreeFunc             aFunc(0.0, 1.0, 0.0);
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, -2.0, 2.0, 3);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
}

TEST(MathInteg_GaussTest, ShiftedLinear)
{
  SecondDegreeFunc             aFunc(0.0, 1.0, 2.0);
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 3.0, 5);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 10.5, 1.0e-12);
}

TEST(MathInteg_GaussTest, ReversedLinear)
{
  SecondDegreeFunc             aFunc(0.0, 1.0, 0.0);
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 2.0, 0.0, 5);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, -2.0, 1.0e-12);
}

TEST(MathInteg_GaussTest, TenthPowerWithThirtyPoints)
{
  PowerFunc                    aFunc(10);
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, 30);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 1.0 / 11.0, 1.0e-12);
}

TEST(MathInteg_GaussAdaptiveTest, SquareWithRequestedTolerance)
{
  QuadraticFunc                  aFunc;
  MathInteg::GaussAdaptiveConfig aConfig;
  aConfig.InitialOrder = 5;
  aConfig.Tolerance    = 1.0e-10;

  const MathInteg::IntegResult aResult = MathInteg::GaussAdaptive(aFunc, 0.0, 1.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 1.0 / 3.0, 1.0e-9);
}

TEST(MathInteg_KronrodTest, ConstantOnShiftedInterval)
{
  SecondDegreeFunc             aFunc(0.0, 0.0, 3.0);
  const MathInteg::IntegResult aResult = MathInteg::KronrodRule(aFunc, 1.0, 5.0, 7);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 12.0, 1.0e-12);
}

TEST(MathInteg_KronrodTest, SecondDegreePolynomial)
{
  SecondDegreeFunc             aFunc(2.0, -1.0, 3.0);
  const MathInteg::IntegResult aResult = MathInteg::KronrodRule(aFunc, 0.0, 1.0, 7);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 19.0 / 6.0, THE_TOLERANCE);
}

TEST(MathInteg_KronrodTest, SineOnQuarterPeriod)
{
  SinFunc                      aFunc;
  const MathInteg::IntegResult aResult =
    MathInteg::KronrodRule(aFunc, 0.0, MathUtils::THE_PI / 2.0, 10);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 1.0, 1.0e-12);
}

TEST(MathInteg_KronrodTest, FourthPowerAgreesWithGauss)
{
  // Integral of x^4 from 0 to 2 = 32/5
  PowerFunc                    aFunc(4);
  const MathInteg::IntegResult aGauss   = MathInteg::Gauss(aFunc, 0.0, 2.0, 10);
  const MathInteg::IntegResult aKronrod = MathInteg::KronrodRule(aFunc, 0.0, 2.0, 10);
  ASSERT_TRUE(aGauss.IsDone());
  ASSERT_TRUE(aKronrod.IsDone());
  EXPECT_NEAR(*aGauss.Value, 32.0 / 5.0, THE_TOLERANCE);
  EXPECT_NEAR(*aKronrod.Value, 32.0 / 5.0, THE_TOLERANCE);
  EXPECT_NEAR(*aGauss.Value, *aKronrod.Value, 1.0e-8);
}

TEST(MathInteg_KronrodTest, OCC33048_PointsAndWeightsOfOrder125)
{
  constexpr size_t THE_NB_GAUSS = 125;
  MathUtils_Vector aPoints(size_t{2 * THE_NB_GAUSS + 1});
  MathUtils_Vector aWeights(size_t{2 * THE_NB_GAUSS + 1});

  ASSERT_TRUE(MathUtils::ComputeKronrodPointsAndWeights(THE_NB_GAUSS, aPoints, aWeights));

  double aSum = 0.0;
  for (size_t anIndex = 0; anIndex < aWeights.Size(); ++anIndex)
  {
    aSum += aWeights.At(anIndex);
  }
  EXPECT_NEAR(aSum, 2.0, 1.0e-12);
}

TEST(MathInteg_DoubleExpTest, TanhSinh_ResolvesSingularEndPoints)
{
  // Both integrals are 2 and need points very close to singular end.
  struct LowerSingular
  {
    bool Value(const double theX, double& theF)
    {
      theF = 1.0 / std::sqrt(theX);
      return true;
    }
  } aLower;

  struct UpperSingular
  {
    bool Value(const double theX, double& theF)
    {
      theF = 1.0 / std::sqrt(-theX);
      return true;
    }
  } anUpper;

  const MathInteg::DoubleExpConfig aConfig;
  for (const MathInteg::IntegResult& aResult : {MathInteg::TanhSinh(aLower, 0.0, 1.0, aConfig),
                                                MathInteg::TanhSinh(anUpper, -1.0, 0.0, aConfig)})
  {
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(*aResult.Value, 2.0, 2.0 * aConfig.Tolerance);
  }
}

TEST(MathInteg_DoubleExpTest, ExpSinh_KeepsTheSingularEndOfTheInterval)
{
  // Integral of exp(-x) / sqrt(x) over [0, infinity) is sqrt(pi).
  struct Singular
  {
    bool Value(const double theX, double& theF)
    {
      theF = std::exp(-theX) / std::sqrt(theX);
      return true;
    }
  } aFunc;

  const MathInteg::DoubleExpConfig aConfig(1.0e-10);
  const MathInteg::IntegResult     aResult = MathInteg::ExpSinh(aFunc, 0.0, aConfig);
  const double                     anExact = std::sqrt(MathUtils::THE_PI);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, anExact, anExact * aConfig.Tolerance);
}

// ============================================================================
// Closed forms of single Gauss-Legendre rules
// ============================================================================

TEST(MathInteg_GaussTest, ShiftedReciprocal)
{
  class UnitShiftReciprocalFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = 1.0 / (1.0 + theX);
      return true;
    }
  };

  UnitShiftReciprocalFunc      aFunc;
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 1.0, 15);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, std::log(2.0), THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, ThreePointRuleValueOnSine)
{
  // 3-point rule for sin on [0, PI]: nodes 0 and +-sqrt(3/5), weights 8/9 and 5/9.
  SinFunc                      aFunc;
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 3);
  const double                 aHalfPi = MathUtils::THE_PI / 2.0;
  const double anExpected = aHalfPi * (8.0 / 9.0 + 10.0 / 9.0 * std::cos(aHalfPi * std::sqrt(0.6)));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, anExpected, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, FivePointRuleValueOnSine)
{
  SinFunc                      aFunc;
  const MathInteg::IntegResult aResult    = MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, 5);
  const double                 aHalfPi    = MathUtils::THE_PI / 2.0;
  const double                 aInner     = std::sqrt(5.0 - 2.0 * std::sqrt(10.0 / 7.0)) / 3.0;
  const double                 aOuter     = std::sqrt(5.0 + 2.0 * std::sqrt(10.0 / 7.0)) / 3.0;
  const double                 aInnerW    = (322.0 + 13.0 * std::sqrt(70.0)) / 900.0;
  const double                 aOuterW    = (322.0 - 13.0 * std::sqrt(70.0)) / 900.0;
  const double                 anExpected = aHalfPi
                            * (128.0 / 225.0 + 2.0 * aInnerW * std::cos(aHalfPi * aInner)
                               + 2.0 * aOuterW * std::cos(aHalfPi * aOuter));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, anExpected, THE_TOLERANCE);
}

TEST(MathInteg_GaussTest, SevenAndFortyOnePointRulesOnSine)
{
  // Truncation error of 7-point rule for sin on [0, PI] is of order 1e-12.
  SinFunc aFunc;
  for (const size_t aNbPoints : {size_t(7), size_t(41)})
  {
    const MathInteg::IntegResult aResult =
      MathInteg::Gauss(aFunc, 0.0, MathUtils::THE_PI, aNbPoints);
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE) << aNbPoints;
  }
}

TEST(MathInteg_GaussTest, ExponentialOnLongInterval)
{
  ExpFunc                      aFunc;
  const MathInteg::IntegResult aResult = MathInteg::Gauss(aFunc, 0.0, 10.0, 21);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, std::exp(10.0) - 1.0, 1.0e-6);
}

// ============================================================================
// Gauss-Kronrod rules on smooth integrands
// ============================================================================

TEST(MathInteg_KronrodTest, RuleOnSineReportsError)
{
  SinFunc                      aFunc;
  const MathInteg::IntegResult aResult = MathInteg::KronrodRule(aFunc, 0.0, MathUtils::THE_PI, 7);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0, 1.0e-8);
  ASSERT_TRUE(aResult.AbsoluteError.has_value());
  EXPECT_LT(*aResult.AbsoluteError, 1.0e-10);
}

TEST(MathInteg_KronrodTest, RuleOnSquareWithSeveralOrders)
{
  QuadraticFunc aFunc;
  for (const size_t anOrder : {size_t(3), size_t(5), size_t(7), size_t(10), size_t(15)})
  {
    const MathInteg::IntegResult aResult = MathInteg::KronrodRule(aFunc, 0.0, 1.0, anOrder);
    ASSERT_TRUE(aResult.IsDone()) << anOrder;
    EXPECT_NEAR(*aResult.Value, 1.0 / 3.0, 1.0e-8) << anOrder;
  }
}

TEST(MathInteg_KronrodTest, AdaptiveOnSine)
{
  SinFunc                  aFunc;
  MathInteg::KronrodConfig aConfig;
  aConfig.Tolerance = 1.0e-10;

  const MathInteg::IntegResult aResult = MathInteg::Kronrod(aFunc, 0.0, MathUtils::THE_PI, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0, 1.0e-8);
}

TEST(MathInteg_KronrodTest, AdaptiveOnOscillatoryCosine)
{
  class CosineOfTenX
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = std::cos(10.0 * theX);
      return true;
    }
  };

  CosineOfTenX             aFunc;
  MathInteg::KronrodConfig aConfig;
  aConfig.Tolerance = 1.0e-10;

  const MathInteg::IntegResult aResult = MathInteg::Kronrod(aFunc, 0.0, MathUtils::THE_PI, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6);
}

TEST(MathInteg_KronrodTest, AutoOnSineOverPeriod)
{
  SinFunc                      aFunc;
  const MathInteg::IntegResult aResult =
    MathInteg::KronrodAuto(aFunc, 0.0, 2.0 * MathUtils::THE_PI);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
}

// ============================================================================
// Double exponential quadrature
// ============================================================================

TEST(MathInteg_DoubleExpTest, TanhSinh_SmoothIntegrands)
{
  QuadraticFunc aSquare;
  SinFunc       aSine;

  const MathInteg::IntegResult aSquareResult = MathInteg::TanhSinh(aSquare, 0.0, 1.0);
  const MathInteg::IntegResult aSineResult   = MathInteg::TanhSinh(aSine, 0.0, MathUtils::THE_PI);

  ASSERT_TRUE(aSquareResult.IsDone());
  ASSERT_TRUE(aSineResult.IsDone());
  EXPECT_NEAR(*aSquareResult.Value, 1.0 / 3.0, 1.0e-10);
  EXPECT_NEAR(*aSineResult.Value, 2.0, 1.0e-10);
}

TEST(MathInteg_DoubleExpTest, TanhSinh_LogarithmicEndPoint)
{
  class NegatedLogFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = -std::log(theX);
      return theX > 0.0;
    }
  };

  NegatedLogFunc             aLog;
  MathInteg::DoubleExpConfig aConfig;
  aConfig.MaxIterations = 8;

  const MathInteg::IntegResult aLogResult = MathInteg::TanhSinh(aLog, 0.0, 1.0, aConfig);

  ASSERT_TRUE(aLogResult.IsDone());
  EXPECT_NEAR(*aLogResult.Value, 1.0, 1.0e-8);
}

TEST(MathInteg_DoubleExpTest, InfiniteIntervals)
{
  class DecayFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = std::exp(-theX);
      return true;
    }
  };

  DecayFunc    aDecay;
  GaussianFunc aGaussian;

  const MathInteg::IntegResult aSemiInfinite = MathInteg::ExpSinh(aDecay, 0.0);
  const MathInteg::IntegResult anInfinite    = MathInteg::SinhSinh(aGaussian);

  ASSERT_TRUE(aSemiInfinite.IsDone());
  ASSERT_TRUE(anInfinite.IsDone());
  EXPECT_NEAR(*aSemiInfinite.Value, 1.0, 1.0e-10);
  EXPECT_NEAR(*anInfinite.Value, std::sqrt(MathUtils::THE_PI), 1.0e-10);
}

TEST(MathInteg_DoubleExpTest, DoubleExponential_FiniteInterval)
{
  SinFunc                      aFunc;
  const MathInteg::IntegResult aResult =
    MathInteg::DoubleExponential(aFunc, 0.0, MathUtils::THE_PI);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, 2.0, 1.0e-10);
}

TEST(MathInteg_DoubleExpTest, TanhSinhWithSingularity_InteriorPoint)
{
  class SingularAtHalfFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      const double aDist = std::abs(theX - 0.5);
      theF               = 1.0 / std::sqrt(aDist);
      return aDist != 0.0;
    }
  };

  SingularAtHalfFunc           aFunc;
  const MathInteg::IntegResult aResult = MathInteg::TanhSinhWithSingularity(aFunc, 0.0, 1.0, 0.5);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.AbsoluteError.has_value());
  EXPECT_NEAR(*aResult.Value, 2.0 * std::sqrt(2.0), 1.0e-6);
  EXPECT_GT(aResult.NbPoints, 0u);
  EXPECT_GT(aResult.NbIterations, 0u);
}

//=================================================================================================

TEST(MathInteg_DoubleExpTest, TanhSinhWithSingularity_FailedPartKeepsTheWholeValue)
{
  // |x - 0.5|^(-3/4) on [0, 1]: integral of each half is 4 * 0.5^(1/4).
  class Func
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = std::pow(std::abs(theX - 0.5), -0.75);
      return true;
    }
  } aFunc;

  MathInteg::DoubleExpConfig aConfig;
  aConfig.Tolerance = 1.0e-10;
  const MathInteg::IntegResult aResult =
    MathInteg::TanhSinhWithSingularity(aFunc, 0.0, 1.0, 0.5, aConfig);

  EXPECT_FALSE(aResult.IsDone());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 8.0 * std::pow(0.5, 0.25), 1.0e-2);
}

//==================================================================================================

TEST(MathInteg_KronrodTest, Kronrod_ZeroIntegral_StopsAtRoundoff)
{
  // Integral of x^3 - 1.25 on [-1, 2] is zero, so that no error meets relative tolerance.
  size_t aNbCalls = 0;
  auto   aCubic   = [&aNbCalls](const double theX, double& theF) {
    ++aNbCalls;
    theF = theX * theX * theX - 1.25;
    return true;
  };
  MathUtils::ScalarLambda      aFunc(aCubic);
  MathInteg::KronrodConfig     aConfig(1.0e-6, 1000);
  const MathInteg::IntegResult aResult = MathInteg::Kronrod(aFunc, -1.0, 2.0, aConfig);

  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-13);
  EXPECT_LT(aNbCalls, 200u);
}

//==================================================================================================

TEST(MathInteg_KronrodTest, RuleAboveTheTableIsExact)
{
  // 63 points are exact for polynomials of degree 94 at least.
  constexpr size_t THE_NB_POINTS = MathUtils::THE_KRONROD_TABLE_MAX_NB_POINTS + 2;
  MathUtils_Vector aPoints(THE_NB_POINTS);
  MathUtils_Vector aWeights(THE_NB_POINTS);
  ASSERT_TRUE(MathUtils::GetKronrodPointsAndWeights(THE_NB_POINTS, aPoints, aWeights));

  for (const int aDegree : {0, 2, 30, 94})
  {
    double aSum = 0.0;
    for (size_t anIndex = 0; anIndex < aPoints.Size(); ++anIndex)
    {
      aSum += aWeights.At(anIndex) * std::pow(aPoints.At(anIndex), aDegree);
    }
    EXPECT_NEAR(aSum, 2.0 / (aDegree + 1), 1.0e-13 / (aDegree + 1)) << "degree " << aDegree;
  }
}

//==================================================================================================

TEST(MathInteg_KronrodTest, TabulatedWeightsAreAccurateToDoublePrecision)
{
  // Reference values from a computation with 70 decimal digits.
  MathUtils_Vector aPoints(size_t{61});
  MathUtils_Vector aWeights(size_t{61});
  ASSERT_TRUE(MathUtils::GetGaussPointsAndWeights(61, aPoints, aWeights));
  EXPECT_DOUBLE_EQ(aWeights.At(3), 9.7254618303561340e-03);

  MathUtils_Vector aKronrodPoints(size_t{41});
  MathUtils_Vector aKronrodWeights(size_t{41});
  ASSERT_TRUE(MathUtils::GetKronrodPointsAndWeights(41, aKronrodPoints, aKronrodWeights));
  EXPECT_DOUBLE_EQ(aKronrodWeights.At(0), 3.0735837185205317e-03);
}

//==================================================================================================

TEST(MathInteg_GaussTest, SymmetricRuleAgreesWithTheAscendingRule)
{
  // Order 61 is last tabulated one; both odd and even orders are checked.
  for (const size_t anOrder : {1, 8, 9, 62, 63})
  {
    MathUtils_Vector aPoints(anOrder), aWeights(anOrder), aSymPoints(anOrder), aSymWeights(anOrder);
    ASSERT_TRUE(MathUtils::GetGaussPointsAndWeights(anOrder, aPoints, aWeights));
    ASSERT_TRUE(MathUtils::GetSymmetricGaussPointsAndWeights(anOrder, aSymPoints, aSymWeights));
    const size_t aNbHalf = (anOrder + 1) / 2;
    for (size_t i = 0; i < aNbHalf; ++i)
    {
      EXPECT_EQ(aSymPoints.At(i), std::abs(aPoints.At(i))) << anOrder << " " << i;
      EXPECT_EQ(aSymWeights.At(i), aWeights.At(i)) << anOrder << " " << i;
      if (i + aNbHalf < anOrder)
      {
        EXPECT_EQ(aSymPoints.At(i + aNbHalf), -aSymPoints.At(i));
        EXPECT_EQ(aSymWeights.At(i + aNbHalf), aSymWeights.At(i));
      }
    }
  }
}

//==================================================================================================

namespace
{
//! Scale * sqrt(|x - 0.3|), with a kink inside [0, 1].
struct ScaledRootKinkFunc
{
  double Scale = 1.0;

  bool Value(const double theX, double& theF)
  {
    theF = Scale * std::sqrt(std::abs(theX - 0.3));
    return true;
  }
};

//! Scale * exp(x).
struct ScaledExpFunc
{
  double Scale = 1.0;

  bool Value(const double theX, double& theF)
  {
    theF = Scale * std::exp(theX);
    return true;
  }
};
} // namespace

TEST(MathInteg_ConvergenceTest, ToleranceIsRelativeForSmallValues)
{
  constexpr double   THE_SCALE = 1.0e-18;
  ScaledRootKinkFunc aKink{THE_SCALE};
  const double       anExact = THE_SCALE * 2.0 / 3.0 * (std::pow(0.3, 1.5) + std::pow(0.7, 1.5));

  MathInteg::KronrodConfig aKronrodConfig(1.0e-8, 1000);
  const auto               aKronrod = MathInteg::Kronrod(aKink, 0.0, 1.0, aKronrodConfig);
  ASSERT_TRUE(aKronrod.IsDone());
  EXPECT_NEAR(*aKronrod.Value, anExact, 1.0e-6 * anExact);

  MathInteg::GaussAdaptiveConfig aConfig;
  aConfig.Tolerance     = 1.0e-8;
  aConfig.MaxIterations = 1000;
  const auto aGauss     = MathInteg::GaussAdaptive(aKink, 0.0, 1.0, aConfig);
  ASSERT_TRUE(aGauss.IsDone());
  EXPECT_NEAR(*aGauss.Value, anExact, 1.0e-6 * anExact);

  ScaledExpFunc anExp{THE_SCALE};
  const double  anExpExact = THE_SCALE * (std::exp(1.0) - 1.0);
  const auto aTanhSinh = MathInteg::TanhSinh(anExp, 0.0, 1.0, MathInteg::DoubleExpConfig(1.0e-10));
  ASSERT_TRUE(aTanhSinh.IsDone());
  EXPECT_NEAR(*aTanhSinh.Value, anExpExact, 1.0e-8 * anExpExact);
}

//==================================================================================================

TEST(MathInteg_ConvergenceTest, ZeroIntegralIsMeasuredAgainstTheIntegralOfTheModulus)
{
  struct LargeOddFunc
  {
    bool Value(const double theX, double& theF)
    {
      theF = 1.0e6 * std::sin(2.0 * MathUtils::THE_PI * theX) * std::sqrt(theX * (1.0 - theX));
      return true;
    }
  } aFunc;

  const auto aGauss = MathInteg::GaussAdaptive(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aGauss.IsDone());
  EXPECT_NEAR(*aGauss.Value, 0.0, 1.0e-3);
  EXPECT_LT(aGauss.NbPoints, 500u);

  const auto aKronrod = MathInteg::Kronrod(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aKronrod.IsDone());
  EXPECT_NEAR(*aKronrod.Value, 0.0, 1.0e-3);
}

//==================================================================================================

TEST(MathInteg_DoubleExpTest, PointLimitAfterFirstLevel_ReportsError)
{
  // First two levels stay below limit and give an error estimate, third one exceeds it.
  ConstantFunc               aFunc;
  MathInteg::DoubleExpConfig aConfig(1.0e-15);
  aConfig.MaxPointsPerLevel = 30;

  const MathInteg::IntegResult aResult = MathInteg::TanhSinh(aFunc, 0.0, 1.0, aConfig);

  ASSERT_EQ(aResult.Status, MathInteg::Status::MaxIterations);
  ASSERT_TRUE(aResult.Value.has_value());
  ASSERT_TRUE(aResult.AbsoluteError.has_value());
}

//==================================================================================================

TEST(MathInteg_KronrodTest, UnresolvedOscillation_IsRefinedUntilConverged)
{
  // First intervals hold many periods, so bisections do not reduce error at once.
  auto         aFunc   = MathUtils::MakeScalar([](const double theX, double& theF) {
    theF = 1.0 + std::sin(2000.0 * theX);
    return true;
  });
  const double anExact = 1.0 + (1.0 - std::cos(2000.0)) / 2000.0;

  const MathInteg::IntegResult aResult =
    MathInteg::Kronrod(aFunc, 0.0, 1.0, MathInteg::KronrodConfig(1.0e-8, 100000));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Value, anExact, 1.0e-8 * anExact);

  MathInteg::KronrodConfig aStopConfig(1.0e-8, 100000);
  aStopConfig.StopIfUnresolved          = true;
  const MathInteg::IntegResult aStopped = MathInteg::Kronrod(aFunc, 0.0, 1.0, aStopConfig);
  EXPECT_EQ(aStopped.Status, MathInteg::Status::NotConverged);
  EXPECT_LT(aStopped.NbIterations, 100u);
}

//==================================================================================================

TEST(MathInteg_KronrodTest, NoiseAboveTolerance_EndsRefinementEarly)
{
  // Noise of relative size 1e-6, which depends only on argument.
  auto aFunc = MathUtils::MakeScalar([](const double theX, double& theF) {
    const double aHash = std::sin(theX * 12345.678) * 43758.5453;
    theF               = std::exp(theX) * (1.0 + 1.0e-6 * (aHash - std::floor(aHash) - 0.5));
    return true;
  });

  const MathInteg::IntegResult aResult =
    MathInteg::Kronrod(aFunc, 0.0, 1.0, MathInteg::KronrodConfig(1.0e-12, 100000));

  EXPECT_EQ(aResult.Status, MathInteg::Status::NotConverged);
  EXPECT_LT(aResult.NbIterations, 100u);
  EXPECT_NEAR(aResult.Value.value_or(0.0), std::exp(1.0) - 1.0, 1.0e-5);
}

TEST(MathInteg_KronrodTest, KronrodAuto_IterationLimit_IsAnArgument)
{
  auto                         aFunc  = MathUtils::MakeScalar([](const double theX, double& theF) {
    theF = 1.0 + std::sin(500.0 * theX);
    return true;
  });
  const MathInteg::IntegResult aShort = MathInteg::KronrodAuto(aFunc, 0.0, 1.0, 1.0e-8);
  EXPECT_EQ(aShort.Status, MathInteg::Status::MaxIterations);

  const MathInteg::IntegResult aLong =
    MathInteg::KronrodAuto(aFunc, 0.0, 1.0, 1.0e-8, MathInteg::THE_KRONROD_MAX_GAUSS_ORDER, 200);
  ASSERT_TRUE(aLong.IsDone());
  EXPECT_NEAR(*aLong.Value, 1.0 + (1.0 - std::cos(500.0)) / 500.0, 1.0e-8);
  EXPECT_EQ(MathInteg::KronrodAuto(aFunc, 0.0, 1.0, 1.0e-8, 7, 0).Status,
            MathInteg::Status::InvalidInput);
}

TEST(MathInteg_DoubleExpTest, MaxIterationsIsTheNumberOfLevels)
{
  auto aNoise = MathUtils::MakeScalar([](const double theX, double& theF) {
    theF = theX < 1.0 / 3.0 ? 0.0 : 1.0;
    return true;
  });
  for (const uint32_t aNbLevels : {3u, 7u})
  {
    const MathInteg::IntegResult aResult =
      MathInteg::TanhSinh(aNoise, 0.0, 1.0, MathInteg::DoubleExpConfig(1.0e-14, aNbLevels));
    EXPECT_EQ(aResult.Status, MathInteg::Status::MaxIterations);
    EXPECT_EQ(aResult.NbIterations, aNbLevels);
  }
  EXPECT_EQ(MathInteg::DoubleExpConfig().MaxIterations,
            MathInteg::DoubleExpConfig(1.0e-8).MaxIterations);
}
