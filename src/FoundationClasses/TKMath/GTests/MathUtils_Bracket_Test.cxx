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

#include <MathUtils_Vector.hxx>
#include <MathUtils_Bracket.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Deriv.hxx>
#include <MathUtils_Domain.hxx>
#include <MathUtils_FunctorScalar.hxx>
#include <MathUtils_FunctorVector.hxx>
#include <MathUtils_Poly.hxx>
#include <Standard_OutOfMemory.hxx>

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
class QuadraticMinimum
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = (theX - 2.0) * (theX - 2.0);
    return true;
  }
};

class QuadraticWithPrecomputedEndpoints
{
public:
  bool Value(double theX, double& theF) const
  {
    if (std::abs(theX - 0.0) < 1.0e-15 || std::abs(theX - 1.0) < 1.0e-15)
    {
      return false;
    }
    theF = (theX - 2.0) * (theX - 2.0);
    return true;
  }
};

class FailingScalar
{
public:
  bool Value(double, double&) const { return false; }
};

class NonFiniteScalar
{
public:
  bool Value(double, double& theF) const
  {
    theF = std::numeric_limits<double>::quiet_NaN();
    return true;
  }
};

class LinearVectorFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF) const
  {
    theF = theX.At(0);
    return true;
  }
};

} // namespace

TEST(MathUtils_BracketTest, BracketMinimum_WithLimits_Succeeds)
{
  QuadraticMinimum aFunc;

  MathUtils::MinBracketOptions anOptions;
  anOptions.MaxIterations = 50;
  anOptions.Limits        = MathUtils::Domain1D(0.0, 5.0);

  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 0.0, 1.0, anOptions);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GE(aResult.A, anOptions.Limits->Min);
  EXPECT_LE(aResult.C, anOptions.Limits->Max);
  EXPECT_LT(*aResult.Fb, *aResult.Fa);
  EXPECT_LT(*aResult.Fb, *aResult.Fc);
}

TEST(MathUtils_BracketTest, BracketMinimum_WithRestrictiveLimits_Fails)
{
  QuadraticMinimum aFunc;

  MathUtils::MinBracketOptions anOptions;
  anOptions.MaxIterations = 50;
  anOptions.Limits        = MathUtils::Domain1D(0.0, 1.0);

  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 0.0, 0.5, anOptions);
  EXPECT_FALSE(aResult.IsDone());
}

TEST(MathUtils_BracketTest, BracketMinimum_UsesPrecomputedEndpointValues)
{
  QuadraticWithPrecomputedEndpoints aFunc;

  MathUtils::MinBracketOptions anOptions;
  anOptions.MaxIterations = 50;
  anOptions.FA            = 4.0;
  anOptions.FB            = 1.0;

  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 0.0, 1.0, anOptions);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LT(*aResult.Fb, *aResult.Fa);
  EXPECT_LT(*aResult.Fb, *aResult.Fc);
}

TEST(MathUtils_CoreTest, NormAndDotProduct_HandleScaleExtremes)
{
  MathUtils_Vector aLarge(1, 2);
  aLarge(1) = 3.0e300;
  aLarge(2) = 4.0e300;
  EXPECT_DOUBLE_EQ(aLarge.Norm(), 5.0e300);

  MathUtils_Vector aSmall(1, 2);
  aSmall(1) = 3.0e-300;
  aSmall(2) = 4.0e-300;
  EXPECT_DOUBLE_EQ(aSmall.Norm(), 5.0e-300);

  MathUtils_Vector aA(1, 3);
  MathUtils_Vector aB(-2, 0, 1.0);
  aA(1) = 1.0e16;
  aA(2) = 1.0;
  aA(3) = -1.0e16;
  EXPECT_EQ(MathUtils::DotProduct(aA, aB), 1.0);
  aA(1) = std::numeric_limits<double>::infinity();
  EXPECT_FALSE(MathUtils::DotProduct(aA, aB).has_value());
  EXPECT_FALSE(MathUtils::DotProduct(aA, MathUtils_Vector(1, 2, 1.0)).has_value());
}

TEST(MathUtils_CoreTest, RejectsNonFiniteValuesAndInvalidConfiguration)
{
  EXPECT_FALSE(
    MathUtils::IsWithinTolerance(std::numeric_limits<double>::quiet_NaN(), 0.0, 1.0, 1.0));
  EXPECT_FALSE(MathUtils::IsWithinTolerance(-std::numeric_limits<double>::max(),
                                            std::numeric_limits<double>::max(),
                                            0.0,
                                            2.0));

  MathUtils::Config aConfig;
  aConfig.RelativeTolerance = std::numeric_limits<double>::quiet_NaN();
  EXPECT_FALSE(aConfig.IsValid());

  const MathUtils::Domain1D aReversed(2.0, -2.0);
  EXPECT_FALSE(aReversed.IsValid());
  EXPECT_FALSE(aReversed.Contains(0.0));
}

TEST(MathUtils_ToleranceTest, CombinesAbsoluteAndRelativeTolerance)
{
  EXPECT_TRUE(MathUtils::IsWithinTolerance(1.0e12, 1.0e12 + 1.0, 1.0e-12, 1.0e-8));
  EXPECT_FALSE(MathUtils::IsWithinTolerance(0.0, 1.0e-6, 1.0e-12, 1.0e-8));
}

TEST(MathUtils_DerivTest, AdaptiveGradientUsesRepresentablePerVariableStep)
{
  LinearVectorFunction aFunc;
  MathUtils_Vector     aX(5, 5);
  MathUtils_Vector     aGradient(-2, -2);
  aX(5) = 1.0e300;

  ASSERT_TRUE(MathUtils::NumericalGradientAdaptive(aFunc, aX, aGradient, 1.0e-8));
  EXPECT_NEAR(aGradient(-2), 1.0, 1.0e-8);
  EXPECT_DOUBLE_EQ(aX(5), 1.0e300);
  EXPECT_FALSE(MathUtils::NumericalGradientAdaptive(aFunc, aX, aGradient, 0.0));
}

TEST(MathUtils_DerivTest, CallbackFailureRestoresInput)
{
  auto aFunc = MathUtils::MakeVector([](const MathUtils_Vector&, double&) { return false; });
  MathUtils_Vector aX(3, 3);
  MathUtils_Vector aGradient(3, 3);
  aX(3) = 7.0;
  EXPECT_FALSE(MathUtils::NumericalGradientAdaptive(aFunc, aX, aGradient));
  EXPECT_DOUBLE_EQ(aX(3), 7.0);
}

TEST(MathUtils_BracketTest, ReportsInvalidAndCallbackFailures)
{
  QuadraticMinimum aQuadratic;
  EXPECT_EQ(
    MathUtils::BracketRoot(aQuadratic, std::numeric_limits<double>::quiet_NaN(), 1.0).Status,
    MathUtils::Status::InvalidInput);

  FailingScalar                  aFailing;
  const MathUtils::BracketResult aFailure = MathUtils::BracketRoot(aFailing, -1.0, 1.0);
  EXPECT_FALSE(aFailure.IsDone());
  EXPECT_EQ(aFailure.Status, MathUtils::Status::CallbackError);

  NonFiniteScalar aNonFinite;
  EXPECT_EQ(MathUtils::BracketRoot(aNonFinite, -1.0, 1.0).Status,
            MathUtils::Status::NumericalError);
}

TEST(MathUtils_BracketTest, SupportsArbitraryFiniteLimits)
{
  QuadraticMinimum             aFunc;
  MathUtils::MinBracketOptions anOptions;
  anOptions.Limits = MathUtils::Domain1D(-7.0, 11.0);
  const MathUtils::MinBracketResult aResult =
    MathUtils::BracketMinimum(aFunc, 9.0, -3.0, anOptions);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LT(aResult.A, aResult.B);
  EXPECT_LT(aResult.B, aResult.C);
  EXPECT_GE(aResult.A, anOptions.Limits->Min);
  EXPECT_LE(aResult.C, anOptions.Limits->Max);
}

TEST(MathUtils_DomainTest, InterpolationPreservesEndpointsAndBounds)
{
  const double aLimit = std::numeric_limits<double>::max();
  for (const MathUtils::Domain1D& aDomain : {MathUtils::Domain1D(-1.0, 0.1),
                                             MathUtils::Domain1D(-0.1, -0.01),
                                             MathUtils::Domain1D(1.0, std::nextafter(1.0, 2.0)),
                                             MathUtils::Domain1D(-aLimit, aLimit),
                                             MathUtils::Domain1D(aLimit, aLimit),
                                             MathUtils::Domain1D(0.0, 0.0)})
  {
    SCOPED_TRACE(aDomain.Min);
    SCOPED_TRACE(aDomain.Max);
    EXPECT_EQ(aDomain.Lerp(0.0), aDomain.Min);
    EXPECT_EQ(aDomain.Lerp(1.0), aDomain.Max);
    double        aPrevious = aDomain.Min;
    constexpr int aNbSteps  = 1024;
    for (int anIndex = 0; anIndex <= aNbSteps; ++anIndex)
    {
      const double aValue = aDomain.Lerp(double(anIndex) / aNbSteps);
      ASSERT_TRUE(std::isfinite(aValue));
      EXPECT_GE(aValue, aPrevious);
      EXPECT_GE(aValue, aDomain.Min);
      EXPECT_LE(aValue, aDomain.Max);
      aPrevious = aValue;
    }
  }
}

TEST(MathUtils_BracketTest, BracketMinimum_EqualEndValues_FindsInteriorMinimum)
{
  QuadraticMinimum aFunc;
  // Minimum of (x - 2)^2 is between two points with same value.
  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 1.0, 3.0);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LT(*aResult.Fb, *aResult.Fa);
  EXPECT_LT(*aResult.Fb, *aResult.Fc);
  EXPECT_LE(aResult.A, 2.0);
  EXPECT_GE(aResult.C, 2.0);
}

TEST(MathUtils_BracketTest, BracketMinimum_FlatFunction_HasNoStrictMinimum)
{
  struct Constant
  {
    bool Value(const double, double& theF) const
    {
      theF = 1.0;
      return true;
    }
  } aFunc;

  EXPECT_FALSE(MathUtils::BracketMinimum(aFunc, 0.0, 1.0).IsDone());
}

TEST(MathUtils_BracketTest, BracketMinimum_VertexAtLastPoint_StaysInDomain)
{
  // First parabolic step reaches minimum exactly. Function is not defined far behind it.
  struct Bounded
  {
    bool Value(const double theX, double& theF) const
    {
      theF = (theX - 4.0) * (theX - 4.0);
      return theX <= 5.0;
    }
  } aFunc;

  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 0.0, 1.0);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.B, 4.0, 1.0e-12);
  EXPECT_LT(*aResult.Fb, *aResult.Fa);
  EXPECT_LT(*aResult.Fb, *aResult.Fc);
}

//==================================================================================================

TEST(MathUtils_DerivTest, DefaultStepsOfTheCentralDifferences)
{
  auto aVectorExp = MathUtils::MakeVector([](const MathUtils_Vector& theX, double& theF) {
    theF = std::exp(theX.At(0));
    return true;
  });
  MathUtils_Vector aX(size_t{1}, 1.0);
  MathUtils_Vector aGradient(size_t{1}, 0.0);
  ASSERT_TRUE(MathUtils::NumericalGradientAdaptive(aVectorExp, aX, aGradient));
  EXPECT_NEAR(aGradient.At(0), std::exp(1.0), 1.0e-9);

  auto                        aScalarExp = MathUtils::MakeScalar([](double theX, double& theF) {
    theF = std::exp(theX);
    return true;
  });
  const std::optional<double> aSecond = MathUtils::SecondDerivative(aScalarExp, 1.0, std::exp(1.0));
  ASSERT_TRUE(aSecond.has_value());
  EXPECT_NEAR(*aSecond, std::exp(1.0), 1.0e-7);
}

//==================================================================================================

TEST(MathUtils_DerivTest, CentralDifference_SmallNormalLargeArgument)
{
  auto aCubic = MathUtils::MakeScalar([](double theX, double& theF) {
    theF = theX * theX * theX + theX;
    return true;
  });
  for (const double aX : {0.0, 1.0e-12, -0.5, 3.0, 1.0e6, -1.0e12, 1.0e60})
  {
    const std::optional<double> aDeriv = MathUtils::CentralDifference(aCubic, aX);
    ASSERT_TRUE(aDeriv.has_value()) << aX;
    const double anExact = 3.0 * aX * aX + 1.0;
    EXPECT_NEAR(*aDeriv / anExact, 1.0, 1.0e-9) << aX;
  }
}

//==================================================================================================

TEST(MathUtils_DerivTest, ForwardDifference_BothDirections)
{
  auto anExp = MathUtils::MakeScalar([](double theX, double& theF) {
    theF = std::exp(theX);
    return true;
  });
  for (const double aX : {1.0e-12, 1.0, -3.0, 300.0})
  {
    const double anExact = std::exp(aX);
    for (const double aStep :
         {MathUtils::THE_FORWARD_DERIVATIVE_STEP, -MathUtils::THE_FORWARD_DERIVATIVE_STEP})
    {
      const std::optional<double> aDeriv = MathUtils::ForwardDifference(anExp, aX, anExact, aStep);
      ASSERT_TRUE(aDeriv.has_value()) << aX;
      // Truncation error is h * f'' / 2 with step h = |aStep| * max(1, |x|).
      EXPECT_NEAR(*aDeriv / anExact, 1.0, 1.0e-7 * std::max(1.0, std::abs(aX))) << aX;
    }
  }
}

//==================================================================================================

TEST(MathUtils_DerivTest, ForwardDifference_AtUpperBound_NeedsNegativeStep)
{
  // Function is defined only for x <= 1.
  auto aFunc = MathUtils::MakeScalar([](double theX, double& theF) {
    theF = theX * theX;
    return theX <= 1.0;
  });
  EXPECT_FALSE(MathUtils::CentralDifference(aFunc, 1.0).has_value());
  EXPECT_FALSE(MathUtils::ForwardDifference(aFunc, 1.0, 1.0).has_value());

  const std::optional<double> aDeriv =
    MathUtils::ForwardDifference(aFunc, 1.0, 1.0, -MathUtils::THE_FORWARD_DERIVATIVE_STEP);
  ASSERT_TRUE(aDeriv.has_value());
  EXPECT_NEAR(*aDeriv, 2.0, 1.0e-7);
}

//==================================================================================================

TEST(MathUtils_DerivTest, ScalarDifferences_StepLostInRounding_UseNeighborNumbers)
{
  auto                        aLinear  = MathUtils::MakeScalar([](double theX, double& theF) {
    theF = 2.0 * theX;
    return true;
  });
  const std::optional<double> aCentral = MathUtils::CentralDifference(aLinear, 5.0, 1.0e-20);
  const std::optional<double> aRight   = MathUtils::ForwardDifference(aLinear, 5.0, 10.0, 1.0e-20);
  const std::optional<double> aLeft    = MathUtils::ForwardDifference(aLinear, 5.0, 10.0, -1.0e-20);
  ASSERT_TRUE(aCentral && aRight && aLeft);
  EXPECT_DOUBLE_EQ(*aCentral, 2.0);
  EXPECT_DOUBLE_EQ(*aRight, 2.0);
  EXPECT_DOUBLE_EQ(*aLeft, 2.0);
}

//==================================================================================================

TEST(MathUtils_DerivTest, ScalarDifferences_InvalidInput_NoValue)
{
  const double anInf   = std::numeric_limits<double>::infinity();
  const double aNaN    = std::numeric_limits<double>::quiet_NaN();
  auto         aLinear = MathUtils::MakeScalar([](double theX, double& theF) {
    theF = theX;
    return true;
  });
  for (const double aBad : {0.0, anInf, aNaN})
  {
    EXPECT_FALSE(MathUtils::CentralDifference(aLinear, 1.0, aBad).has_value());
    EXPECT_FALSE(MathUtils::ForwardDifference(aLinear, 1.0, 1.0, aBad).has_value());
  }
  EXPECT_FALSE(MathUtils::CentralDifference(aLinear, 1.0, -1.0e-6).has_value());
  EXPECT_FALSE(MathUtils::CentralDifference(aLinear, anInf).has_value());
  EXPECT_FALSE(MathUtils::ForwardDifference(aLinear, aNaN, 1.0).has_value());
  EXPECT_FALSE(MathUtils::ForwardDifference(aLinear, 1.0, anInf).has_value());

  auto aFailing   = MathUtils::MakeScalar([](double, double&) { return false; });
  auto aNotFinite = MathUtils::MakeScalar([anInf](double, double& theF) {
    theF = anInf;
    return true;
  });
  EXPECT_FALSE(MathUtils::CentralDifference(aFailing, 1.0).has_value());
  EXPECT_FALSE(MathUtils::ForwardDifference(aFailing, 1.0, 1.0).has_value());
  EXPECT_FALSE(MathUtils::CentralDifference(aNotFinite, 1.0).has_value());
  EXPECT_FALSE(MathUtils::ForwardDifference(aNotFinite, 1.0, 1.0).has_value());
}

//==================================================================================================

TEST(MathUtils_DerivTest, NumericalJacobian_Rectangular)
{
  // Three functions of two variables with different magnitudes.
  auto aFunc = MathUtils::MakeSystem(
    [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
      const double aU  = theX.At(0);
      const double aV  = theX.At(1);
      theF.ChangeAt(0) = aU * aV;
      theF.ChangeAt(1) = std::sin(aU);
      theF.ChangeAt(2) = aV * aV;
      return true;
    },
    3);
  MathUtils_Vector aX(3, 4);
  aX(3) = 0.7;
  aX(4) = -2.0e8;
  MathUtils_Matrix aJac(0, 2, 5, 6);
  ASSERT_TRUE(MathUtils::NumericalJacobian(aFunc, aX, aJac));

  EXPECT_NEAR(aJac(0, 5) / -2.0e8, 1.0, 1.0e-9);
  EXPECT_NEAR(aJac(0, 6), 0.7, 1.0e-9);
  EXPECT_NEAR(aJac(1, 5), std::cos(0.7), 1.0e-9);
  EXPECT_DOUBLE_EQ(aJac(1, 6), 0.0);
  EXPECT_DOUBLE_EQ(aJac(2, 5), 0.0);
  EXPECT_NEAR(aJac(2, 6) / -4.0e8, 1.0, 1.0e-9);
  EXPECT_DOUBLE_EQ(aX(3), 0.7);
  EXPECT_DOUBLE_EQ(aX(4), -2.0e8);
}

//==================================================================================================

TEST(MathUtils_DerivTest, NumericalJacobian_FailureRestoresInput)
{
  // Function fails at given call: at plus and minus point of each variable.
  for (int aFailingCall = 1; aFailingCall <= 4; ++aFailingCall)
  {
    for (const bool isNotFinite : {false, true})
    {
      int  aNbCalls = 0;
      auto aFunc    = MathUtils::MakeSystem(
        [&](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
          const bool isBad = ++aNbCalls == aFailingCall;
          theF.ChangeAt(0) =
            isBad && isNotFinite ? std::numeric_limits<double>::quiet_NaN() : theX.At(0);
          return !isBad || isNotFinite;
        },
        1);
      MathUtils_Vector aX(1, 2);
      aX(1) = 7.0;
      aX(2) = -3.0;
      MathUtils_Matrix aJac(1, 1, 1, 2);
      EXPECT_FALSE(MathUtils::NumericalJacobian(aFunc, aX, aJac));
      EXPECT_EQ(aNbCalls, aFailingCall);
      EXPECT_DOUBLE_EQ(aX(1), 7.0);
      EXPECT_DOUBLE_EQ(aX(2), -3.0);
    }
  }
}

//==================================================================================================

TEST(MathUtils_DerivTest, NumericalJacobian_InvalidInput_Fails)
{
  auto aFunc = MathUtils::MakeSystem(
    [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
      theF.ChangeAt(0) = theX.At(0);
      return true;
    },
    1);
  MathUtils_Vector aX(1, 2, 1.0);
  MathUtils_Matrix aWrongJac(1, 1, 1, 3);
  MathUtils_Matrix aJac(1, 1, 1, 2);
  EXPECT_FALSE(MathUtils::NumericalJacobian(aFunc, aX, aWrongJac));
  EXPECT_FALSE(MathUtils::NumericalJacobian(aFunc, aX, aJac, 0.0));
  EXPECT_FALSE(MathUtils::NumericalJacobian(aFunc, aX, aJac, -1.0e-6));
  aX(2) = std::numeric_limits<double>::infinity();
  EXPECT_FALSE(MathUtils::NumericalJacobian(aFunc, aX, aJac));
}

//==================================================================================================

TEST(MathUtils_PolyTest, DepressCubic_KeepsRoots)
{
  // (x - 1)(x - 2)(x - 6), roots of depressed cubic are -2, -1 and 3.
  const MathUtils::DepressedCubic aCubic = MathUtils::DepressCubic(-9.0, 20.0, -12.0);
  EXPECT_DOUBLE_EQ(aCubic.Shift, -3.0);
  EXPECT_DOUBLE_EQ(aCubic.P, -7.0);
  EXPECT_DOUBLE_EQ(aCubic.Q, -6.0);
}

//==================================================================================================

TEST(MathUtils_PolyTest, DepressQuartic_KeepsRoots)
{
  // (x - 1)(x - 2)(x - 3)(x - 6), roots of depressed quartic are -2, -1, 0 and 3.
  const MathUtils::DepressedQuartic aQuartic = MathUtils::DepressQuartic(-12.0, 47.0, -72.0, 36.0);
  EXPECT_DOUBLE_EQ(aQuartic.Shift, -3.0);
  EXPECT_DOUBLE_EQ(aQuartic.P, -7.0);
  EXPECT_DOUBLE_EQ(aQuartic.Q, -6.0);
  EXPECT_DOUBLE_EQ(aQuartic.R, 0.0);
}

//==================================================================================================

namespace
{
//! Parabola: f(x) = (x - 3)^2 + 1
//! Minimum at x = 3, f(3) = 1
class ParabolaFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = (theX - 3.0) * (theX - 3.0) + 1.0;
    return true;
  }
};

//! Cosine function: f(x) = cos(x)
//! Local minimum at x = PI
class CosFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::cos(theX);
    return true;
  }
};

//! f(x) = sin(x) + 0.1*x, several local minima
class SinWithSlopeFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::sin(theX) + 0.1 * theX;
    return true;
  }
};

//! Checks that three points are ordered and that middle value is strictly lowest.
void expectStrictBracket(const MathUtils::MinBracketResult& theResult)
{
  EXPECT_LT(theResult.A, theResult.B);
  EXPECT_LT(theResult.B, theResult.C);
  EXPECT_LT(*theResult.Fb, *theResult.Fa);
  EXPECT_LT(*theResult.Fb, *theResult.Fc);
}
} // namespace

//==================================================================================================

TEST(MathUtils_BracketTest, Parabola)
{
  ParabolaFunc                      aFunc;
  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  expectStrictBracket(aResult);
  EXPECT_LT(aResult.A, 3.0);
  EXPECT_GT(aResult.C, 3.0);
}

TEST(MathUtils_BracketTest, ShiftedParabola)
{
  struct Func
  {
    bool Value(double theX, double& theF) const
    {
      theF = (theX - 2.0) * (theX - 2.0) + 1.0;
      return true;
    }
  } aFunc;

  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  expectStrictBracket(aResult);
  EXPECT_GT(aResult.B, 1.0);
  EXPECT_LT(aResult.B, 3.0);

  // Values of both initial points given.
  MathUtils::MinBracketOptions anOptions;
  anOptions.FA                            = 5.0;
  anOptions.FB                            = 2.0;
  const MathUtils::MinBracketResult aBoth = MathUtils::BracketMinimum(aFunc, 0.0, 1.0, anOptions);
  ASSERT_TRUE(aBoth.IsDone());
  expectStrictBracket(aBoth);

  // Value of first point given.
  anOptions.FB.reset();
  const MathUtils::MinBracketResult aFirst = MathUtils::BracketMinimum(aFunc, 0.0, 1.0, anOptions);
  ASSERT_TRUE(aFirst.IsDone());
  expectStrictBracket(aFirst);

  // Initial points in descending order.
  const MathUtils::MinBracketResult aReversed = MathUtils::BracketMinimum(aFunc, 4.0, 0.0);
  ASSERT_TRUE(aReversed.IsDone());
  expectStrictBracket(aReversed);
  EXPECT_GT(aReversed.B, -1.0);
  EXPECT_LT(aReversed.B, 5.0);

  // Close initial points around minimum.
  const MathUtils::MinBracketResult aNarrow = MathUtils::BracketMinimum(aFunc, 1.99, 2.01);
  ASSERT_TRUE(aNarrow.IsDone());
  expectStrictBracket(aNarrow);
  EXPECT_GT(aNarrow.A, 1.5);
  EXPECT_LT(aNarrow.C, 2.5);

  // Initial points outside limits of expansion.
  MathUtils::MinBracketOptions aLimits;
  aLimits.Limits                             = MathUtils::Domain1D(1.5, 3.0);
  const MathUtils::MinBracketResult aLimited = MathUtils::BracketMinimum(aFunc, 0.0, 1.0, aLimits);
  ASSERT_TRUE(aLimited.IsDone());
  expectStrictBracket(aLimited);
  EXPECT_GE(aLimited.A, 0.5);
  EXPECT_LE(aLimited.C, 3.5);
}

TEST(MathUtils_BracketTest, QuarticWithFlatMinimum)
{
  // (x - 1)^4 + 4, minimum at x = 1
  struct Func
  {
    bool Value(double theX, double& theF) const
    {
      const double aX2 = theX * theX;
      theF             = aX2 * aX2 - 4.0 * aX2 * theX + 6.0 * aX2 - 4.0 * theX + 5.0;
      return true;
    }
  } aFunc;

  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 0.0, 0.5);
  ASSERT_TRUE(aResult.IsDone());
  expectStrictBracket(aResult);
  EXPECT_GT(aResult.B, 0.5);
  EXPECT_LT(aResult.B, 1.5);
}

TEST(MathUtils_BracketTest, Cosine)
{
  CosFunc                           aFunc;
  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, 2.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  expectStrictBracket(aResult);
  EXPECT_GT(aResult.B, 2.5);
  EXPECT_LT(aResult.B, 4.5);
}

TEST(MathUtils_BracketTest, SeveralLocalMinima)
{
  SinWithSlopeFunc                  aFunc;
  const MathUtils::MinBracketResult aResult = MathUtils::BracketMinimum(aFunc, -2.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  expectStrictBracket(aResult);
}

TEST(MathUtils_BracketTest, MonotonicExponentialHasNoBracket)
{
  struct Func
  {
    bool Value(double theX, double& theF) const
    {
      theF = std::exp(theX);
      return true;
    }
  } aFunc;

  EXPECT_FALSE(MathUtils::BracketMinimum(aFunc, -1.0, 0.0).IsDone());
}

TEST(MathUtils_BracketTest, DefaultResultIsNotValid)
{
  const MathUtils::MinBracketResult aResult;
  EXPECT_FALSE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::NotConverged);
}
