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

#include <MathOpt_Brent.hxx>
#include <MathUtils_Core.hxx>

#include <cmath>
#include <limits>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-7;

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

//! Parabola with negative minimum: f(x) = x^2 - 4x + 3
//! Minimum at x = 2, f(2) = -1
class ParabolaFunc2
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = theX * theX - 4.0 * theX + 3.0;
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

//! Quartic: f(x) = x^4 - 2x^2
//! Local minima at x = -1 and x = 1
class QuarticFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    const double aX2 = theX * theX;
    theF             = aX2 * aX2 - 2.0 * aX2;
    return true;
  }
};

//! Exponential: f(x) = e^x + e^(-x)
//! Minimum at x = 0, f(0) = 2
class CoshLikeFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::exp(theX) + std::exp(-theX);
    return true;
  }
};

//! Rosenbrock-like 1D: f(x) = (1 - x)^2 + 100*(x^2 - x)^2
//! Minimum at x = 1
class Rosenbrock1DFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    const double a = 1.0 - theX;
    const double b = theX * theX - theX;
    theF           = a * a + 100.0 * b * b;
    return true;
  }
};

//! Absolute value shifted: f(x) = |x - 2| + 1
//! Minimum at x = 2, f(2) = 1 (non-smooth)
class AbsShiftedFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::abs(theX - 2.0) + 1.0;
    return true;
  }
};

//! Sinusoidal with noise: f(x) = sin(x) + 0.5*sin(3x)
//! Multiple local minima
class SinWithHarmonicFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::sin(theX) + 0.5 * std::sin(3.0 * theX);
    return true;
  }
};

//! Parabola: f(x) = (x - 2)^2 + 1
//! Minimum at x = 2, f(2) = 1
class ParabolaAtTwoFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = (theX - 2.0) * (theX - 2.0) + 1.0;
    return true;
  }
};

//! Flat minimum: f(x) = (x - 1)^4 + 2
//! Minimum at x = 1, f(1) = 2
class FlatQuarticFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    const double aDelta = theX - 1.0;
    theF                = aDelta * aDelta * aDelta * aDelta + 2.0;
    return true;
  }
};

//! Monotonic function: f(x) = e^(x - 3)
class ShiftedExponentialFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = std::exp(theX - 3.0);
    return true;
  }
};

//! Brent configuration with a starting point inside range.
MathOpt::BrentConfig startedAt(const double   thePoint,
                               const double   theXTolerance,
                               const uint32_t theMaxIterations     = 100,
                               const double   theAbsoluteTolerance = 1.0e-12)
{
  MathOpt::BrentConfig aConfig;
  aConfig.InitialPoint      = thePoint;
  aConfig.XTolerance        = theXTolerance;
  aConfig.MaxIterations     = theMaxIterations;
  aConfig.AbsoluteTolerance = theAbsoluteTolerance;
  return aConfig;
}

class SquareFunc
{
public:
  bool Value(double theX, double& theF) const
  {
    theF = theX * theX;
    return true;
  }
};
} // namespace

// ============================================================================
// Brent minimization tests
// ============================================================================

TEST(MathOpt_1D_BrentTest, SimpleParabola)
{
  ParabolaFunc          aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 10.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 3.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 1.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentTest, ParabolaWithNegativeMinimum)
{
  ParabolaFunc2         aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 5.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, -1.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentTest, CosineMinimum)
{
  CosFunc               aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 2.0, 4.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, -1.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentTest, QuarticMinimumRight)
{
  QuarticFunc aFunc;
  // Search for right minimum at x = 1
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 2.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 1.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, -1.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentTest, QuarticMinimumLeft)
{
  QuarticFunc aFunc;
  // Search for left minimum at x = -1
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, -2.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, -1.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, -1.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentTest, CoshLikeMinimum)
{
  CoshLikeFunc          aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, -5.0, 5.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 2.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentTest, NarrowInterval)
{
  ParabolaFunc          aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 2.9, 3.1);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 3.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentTest, WideInterval)
{
  ParabolaFunc          aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, -100.0, 100.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 3.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentTest, CustomTolerance)
{
  ParabolaFunc    aFunc;
  MathOpt::Config aConfig;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.MaxIterations = 200;

  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 10.0, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 3.0, 1.0e-9);
}

TEST(MathOpt_1D_BrentTest, NonSmoothFunction)
{
  AbsShiftedFunc        aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 5.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-6); // Lower tolerance for non-smooth
  EXPECT_NEAR(*aResult.Value, 1.0, 1.0e-6);
}

TEST(MathOpt_1D_BrentTest, MinimumAtZeroIsReached)
{
  struct SquareAtZero
  {
    bool Value(double theX, double& theF)
    {
      theF = theX * theX;
      return true;
    }
  } aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, -1.0, 1.5);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, FlatMinimum_NeedsNoMoreStepsThanGoldenSection)
{
  // Parabolic steps are poor near a flat minimum of high order.
  struct TenthPower
  {
    bool Value(double theX, double& theF)
    {
      theF = std::pow(theX - 0.3, 10);
      return true;
    }
  } aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, -1.0, 2.0);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.3, 1.0e-8);
  // Golden section steps alone reduce 3.0 to tolerance 1.0e-10 in 51 steps.
  EXPECT_LE(aResult.NbIterations, 51u);
}

// ============================================================================
// Brent with automatic bracket tests
// ============================================================================

TEST(MathOpt_1D_BrentWithBracketTest, SimpleParabola)
{
  ParabolaFunc          aFunc;
  MathOpt::ScalarResult aResult = MathOpt::BrentWithBracket(aFunc, 0.0, 1.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 3.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 1.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentWithBracketTest, StartNearMinimum)
{
  ParabolaFunc          aFunc;
  MathOpt::ScalarResult aResult = MathOpt::BrentWithBracket(aFunc, 2.5, 0.5);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 3.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentWithBracketTest, CoshLike)
{
  CoshLikeFunc aFunc;
  // Start from a point closer to the minimum with a small step
  // The algorithm expands to find a bracket containing the minimum
  MathOpt::ScalarResult aResult = MathOpt::BrentWithBracket(aFunc, 0.1, 0.2);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_BrentWithBracketTest, BracketFailureStatusIsPreserved)
{
  struct CallbackFailure
  {
    bool Value(double, double&) const { return false; }
  } aCallbackFailure;

  EXPECT_EQ(MathOpt::BrentWithBracket(aCallbackFailure, 0.0, 1.0).Status,
            MathUtils::Status::CallbackError);

  struct MonotonicFunction
  {
    bool Value(double theX, double& theF) const
    {
      theF = -theX;
      return true;
    }
  } aMonotonicFunction;

  EXPECT_EQ(MathOpt::BrentWithBracket(aMonotonicFunction, 0.0, 1.0).Status,
            MathUtils::Status::MaxIterations);
}

TEST(MathOpt_1D_BrentTest, CallbackFailureIsCallbackError)
{
  struct CallbackFailure
  {
    bool Value(double, double&) const { return false; }
  } aFunc;

  EXPECT_EQ(MathOpt::Brent(aFunc, 0.0, 1.0).Status, MathUtils::Status::CallbackError);
}

// ============================================================================
// Edge cases and robustness tests
// ============================================================================

TEST(MathOpt_1D_RobustnessTest, MinimumAtLeftBoundary)
{
  // f(x) = x^2 on [0, 10] - minimum at x = 0
  class SquareFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = theX * theX;
      return true;
    }
  };

  SquareFunc            aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 10.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_RobustnessTest, MinimumAtRightBoundary)
{
  // f(x) = (10 - x)^2 on [0, 10] - minimum at x = 10
  class ShiftedSquareFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      theF = (10.0 - theX) * (10.0 - theX);
      return true;
    }
  };

  ShiftedSquareFunc     aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 10.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 10.0, THE_TOLERANCE);
}

TEST(MathOpt_1D_RobustnessTest, VeryFlatFunction)
{
  // f(x) = (x - 5)^4 - very flat near minimum
  class FlatQuarticFunc
  {
  public:
    bool Value(double theX, double& theF) const
    {
      const double aDiff = theX - 5.0;
      theF               = aDiff * aDiff * aDiff * aDiff;
      return true;
    }
  };

  FlatQuarticFunc       aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 10.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 5.0, 1.0e-5); // Lower tolerance for flat function
}

// ============================================================================
// Boolean conversion tests
// ============================================================================

TEST(MathOpt_1D_BoolConversionTest, SuccessfulResultIsTrue)
{
  ParabolaFunc          aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 10.0);
  EXPECT_TRUE(static_cast<bool>(aResult));
}

// ============================================================================
// Iteration count tests
// ============================================================================

TEST(MathOpt_1D_IterationTest, BrentConvergesQuickly)
{
  ParabolaFunc          aFunc;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 10.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LT(aResult.NbIterations, 50);
}

// ============================================================================
// Brent with a chosen starting point
// ============================================================================

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_Parabola)
{
  ParabolaAtTwoFunc aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 4.0, startedAt(1.5, 1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, 1.0, 1.0e-10);
  EXPECT_GT(aResult.NbIterations, 0u);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_FlatQuartic)
{
  FlatQuarticFunc aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 2.0, startedAt(0.8, 1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 1.0, 1.0e-4);
  EXPECT_NEAR(*aResult.Value, 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_Cosine)
{
  CosFunc aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 2.5, 4.0, startedAt(3.1, 1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, -1.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_KnownValue)
{
  ParabolaAtTwoFunc aFunc;

  MathOpt::BrentConfig aConfig        = startedAt(1.5, 1.0e-10);
  aConfig.InitialValue                = 1.25;
  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 4.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_LooseAndTightTolerance)
{
  ParabolaAtTwoFunc aFunc;

  const MathOpt::ScalarResult aLoose = MathOpt::Brent(aFunc, 0.0, 4.0, startedAt(1.5, 1.0e-3));
  ASSERT_TRUE(aLoose.IsDone());
  EXPECT_NEAR(*aLoose.Root, 2.0, 1.0e-2);

  const MathOpt::ScalarResult aTight = MathOpt::Brent(aFunc, 0.0, 4.0, startedAt(1.5, 1.0e-12));
  ASSERT_TRUE(aTight.IsDone());
  EXPECT_NEAR(*aTight.Root, 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_IterationLimit)
{
  Rosenbrock1DFunc aFunc;

  const MathOpt::ScalarResult aShort = MathOpt::Brent(aFunc, 0.0, 2.0, startedAt(0.5, 1.0e-10, 5));
  EXPECT_EQ(aShort.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aShort.NbIterations, 5u);

  const MathOpt::ScalarResult aLong = MathOpt::Brent(aFunc, 0.0, 2.0, startedAt(0.5, 1.0e-12, 200));
  EXPECT_TRUE(aLong.IsDone());
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_OutsideRangeIsInvalidInput)
{
  ParabolaAtTwoFunc aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 1.5, startedAt(4.0, 1.0e-10));

  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
  EXPECT_FALSE(aResult.Root.has_value());
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_NarrowRangeAtFlatMinimum)
{
  FlatQuarticFunc aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.99, 1.01, startedAt(1.0, 1.0e-12));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 1.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_MonotonicFunction)
{
  ShiftedExponentialFunc aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 2.0, startedAt(1.0, 1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 0.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_CustomAbsoluteTolerance)
{
  ParabolaAtTwoFunc aFunc;

  const MathOpt::ScalarResult aResult =
    MathOpt::Brent(aFunc, 0.0, 4.0, startedAt(1.5, 1.0e-10, 100, 1.0e-15));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_HighPrecision)
{
  CosFunc aFunc;

  const MathOpt::ScalarResult aResult =
    MathOpt::Brent(aFunc, 2.5, 4.0, startedAt(3.1, 1.0e-15, 200));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, MathUtils::THE_PI, 1.0e-8);
  EXPECT_GT(aResult.NbIterations, 10u);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_NarrowRange)
{
  ParabolaAtTwoFunc aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 1.99, 2.01, startedAt(2.0, 1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, StartingPoint_MinimumAtLowerBound)
{
  ParabolaAtTwoFunc aFunc;

  const MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 2.0, 3.0, startedAt(2.1, 1.0e-10));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, ShortRangeParabola)
{
  ParabolaFunc aFunc;

  // f(x) = (x-3)^2 + 1, minimum at x=3
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 6.0);

  ASSERT_TRUE(aResult.IsDone());

  EXPECT_NEAR(*aResult.Root, 3.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 1.0, THE_TOLERANCE);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, SquareInSymmetricRange)
{
  SquareFunc aFunc;

  // x^2, minimum at x=0, f(0)=0
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, -10.0, 10.0);

  ASSERT_TRUE(aResult.IsDone());

  EXPECT_NEAR(*aResult.Root, 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, TightTolerance)
{
  ParabolaFunc aFunc;

  // Test with tighter tolerance
  const double aTightTol = 1.0e-12;

  MathOpt::Config aConfig;
  aConfig.XTolerance            = aTightTol;
  aConfig.MaxIterations         = 200;
  MathOpt::ScalarResult aResult = MathOpt::Brent(aFunc, 0.0, 10.0, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  EXPECT_NEAR(*aResult.Root, 3.0, 1.0e-8);
}

//==================================================================================================

namespace
{
//! (t - 25)^2, not defined for t > Limit. Search() starts at t = 0 with a given value.
struct DistantMinimumAlongLine
{
  double Limit = 1.0e10;

  bool Value(const double theT, double& theValue) const
  {
    theValue = (theT - 25.0) * (theT - 25.0);
    return theT <= Limit;
  }

  MathUtils::ScalarResult Search(const double theStepMax)
  {
    MathOpt::BrentConfig aConfig;
    aConfig.XTolerance   = 1.0e-10;
    aConfig.InitialPoint = 0.0;
    aConfig.InitialValue = 625.0;
    return MathOpt::Brent(*this, -theStepMax, theStepMax, aConfig);
  }
};
} // namespace

//==================================================================================================

TEST(MathOpt_1D_BrentTest, AlongLine_FindsDistantMinimum)
{
  DistantMinimumAlongLine       aFunction;
  const MathUtils::ScalarResult aResult = aFunction.Search(100.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Root, 25.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, AlongLine_StaysWithinStepLimit)
{
  DistantMinimumAlongLine       aFunction;
  const MathUtils::ScalarResult aResult = aFunction.Search(10.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LE(std::abs(*aResult.Root), 10.0);
  EXPECT_NEAR(*aResult.Root, 10.0, 1.0e-6);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, AlongLine_ReportsCallbackFailure)
{
  DistantMinimumAlongLine aFunction;
  aFunction.Limit = 3.0;
  EXPECT_EQ(aFunction.Search(10.0).Status, MathUtils::Status::CallbackError);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, Brent_InitialValueWithoutPoint_IsInvalidInput)
{
  ParabolaFunc         aFunc;
  MathOpt::BrentConfig aConfig;
  aConfig.InitialValue = 0.0;

  const MathUtils::ScalarResult aResult = MathOpt::Brent(aFunc, -10.0, 10.0, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, Brent_ZeroTolerances_AreValid)
{
  ParabolaFunc      aFunc;
  MathUtils::Config aConfig;
  aConfig.XTolerance = 0.0;
  aConfig.FTolerance = 0.0;

  const MathUtils::ScalarResult aResult = MathOpt::Brent(aFunc, -10.0, 10.0, aConfig);

  // With zero tolerances search can end at iteration limit.
  EXPECT_NE(aResult.Status, MathUtils::Status::InvalidInput);
  ASSERT_TRUE(aResult.Root.has_value());
  EXPECT_NEAR(*aResult.Root, 3.0, 1.0e-7);
}

//==================================================================================================

TEST(MathOpt_1D_BrentTest, BrentWithBracket_IterationLimit_LimitsBracketSearch)
{
  ParabolaFunc      aFunc;
  MathUtils::Config aConfig;
  aConfig.MaxIterations = 1;

  // Minimum at 3 is many expansions away from initial points.
  const MathUtils::ScalarResult aResult = MathOpt::BrentWithBracket(aFunc, -100.0, 0.1, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_FALSE(aResult.Root.has_value());
}

TEST(MathOpt_BrentTest, NotFiniteInitialValue_IsInvalidInput)
{
  struct Function
  {
    bool Value(double theX, double& theValue)
    {
      theValue = theX * theX;
      return true;
    }
  } aFunction;

  MathOpt::BrentConfig aConfig;
  aConfig.InitialPoint = 0.5;
  aConfig.InitialValue = std::numeric_limits<double>::quiet_NaN();
  EXPECT_EQ(MathOpt::Brent(aFunction, -1.0, 1.0, aConfig).Status, MathUtils::Status::InvalidInput);
}
