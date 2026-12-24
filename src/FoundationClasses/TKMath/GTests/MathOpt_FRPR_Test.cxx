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

#include <MathOpt_FRPR.hxx>
#include <MathOpt_BFGS.hxx>
#include <MathUtils_Vector.hxx>

#include "MathTest_Functions.hxx"

#include <cmath>
#include <limits>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-6;

// ============================================================================
// Test function classes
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
};

struct FRPRLineSearchFailure
{
  explicit FRPRLineSearchFailure(bool theReturnNonFinite = false)
      : ReturnNonFinite(theReturnNonFinite)
  {
  }

  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    if (++NbValueCalls > 1)
    {
      if (!ReturnNonFinite)
      {
        return false;
      }
      theF = std::numeric_limits<double>::quiet_NaN();
      return true;
    }
    theF = theX.At(0) * theX.At(0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = 2.0 * theX.At(0);
    return true;
  }

  bool ReturnNonFinite = false;
  int  NbValueCalls    = 0;
};

} // namespace

// ============================================================================
// Basic FRPR tests
// ============================================================================

TEST(MathOpt_FRPRTest, Quadratic_FletcherReeves)
{
  QuadraticFunc aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::FRPRConfig aConfig(1.0e-8, 100);
  aConfig.Formula = MathOpt::ConjugateGradientFormula::FletcherReeves;

  auto aResult = MathOpt::FRPR(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_FRPRTest, Quadratic_PolakRibiere)
{
  QuadraticFunc aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::FRPRConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-8;
  aConfig.Formula       = MathOpt::ConjugateGradientFormula::PolakRibiere;

  auto aResult = MathOpt::FRPR(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_FRPRTest, Booth)
{
  MathTest::Booth aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  MathOpt::FRPRConfig aConfig(1.0e-8, 100);

  auto aResult = MathOpt::FRPR(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_FRPRTest, Rosenbrock)
{
  MathTest::Rosenbrock aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = -1.0;
  aStart.ChangeAt(1) = 1.0;

  MathOpt::FRPRConfig aConfig;
  aConfig.MaxIterations = 2000;
  aConfig.Tolerance     = 1.0e-6;
  aConfig.Formula       = MathOpt::ConjugateGradientFormula::PolakRibiere;

  auto aResult = MathOpt::FRPR(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-3);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-4);
}

TEST(MathOpt_FRPRTest, Sphere3D)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aStart(3);
  aStart.ChangeAt(0) = 3.0;
  aStart.ChangeAt(1) = -2.0;
  aStart.ChangeAt(2) = 4.0;

  MathOpt::FRPRConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-8;

  auto aResult = MathOpt::FRPR(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  for (int i = 1; i <= 3; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(static_cast<size_t>(i - 1)), 0.0, THE_TOLERANCE);
  }
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_FRPRTest, Sphere5D)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aStart(5);
  for (size_t i = 0; i < aStart.Size(); ++i)
  {
    aStart.ChangeAt(i) = static_cast<double>(i + 1);
  }

  MathOpt::FRPRConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-8;

  auto aResult = MathOpt::FRPR(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  for (int i = 1; i <= 5; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(static_cast<size_t>(i - 1)), 0.0, THE_TOLERANCE);
  }
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

// ============================================================================
// Numerical gradient tests
// ============================================================================

TEST(MathOpt_FRPRTest, NumericalGradient_Quadratic)
{
  // Value-only function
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

  MathOpt::FRPRConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::FRPRNumerical(aFunc, aStart, 1.0e-8, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-4);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-4);
}

TEST(MathOpt_FRPRStatusTest, LineSearchEvaluationStatusIsPreserved)
{
  MathUtils_Vector aStart(size_t{1}, 1.0);

  FRPRLineSearchFailure aCallbackFailure;
  EXPECT_EQ(MathOpt::FRPR(aCallbackFailure, aStart).Status, MathUtils::Status::CallbackError);

  FRPRLineSearchFailure aNonFiniteFailure(true);
  EXPECT_EQ(MathOpt::FRPR(aNonFiniteFailure, aStart).Status, MathUtils::Status::NumericalError);
}

// ============================================================================
// Comparison with BFGS
// ============================================================================

TEST(MathOpt_FRPRTest, CompareWithBFGS)
{
  QuadraticFunc aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  MathOpt::FRPRConfig aFRPRConfig;
  aFRPRConfig.MaxIterations = 100;
  aFRPRConfig.Tolerance     = 1.0e-8;

  auto aFRPRResult = MathOpt::FRPR(aFunc, aStart, aFRPRConfig);
  auto aBFGSResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  ASSERT_TRUE(aFRPRResult.IsDone());
  ASSERT_TRUE(aBFGSResult.IsDone());

  // Both should find the same minimum
  EXPECT_NEAR(*aFRPRResult.Value, *aBFGSResult.Value, THE_TOLERANCE);
  EXPECT_NEAR(aFRPRResult.Solution->At(0), aBFGSResult.Solution->At(0), THE_TOLERANCE);
  EXPECT_NEAR(aFRPRResult.Solution->At(1), aBFGSResult.Solution->At(1), THE_TOLERANCE);
}

// ============================================================================
// Formula comparison tests
// ============================================================================

TEST(MathOpt_FRPRTest, FormulaComparison)
{
  QuadraticFunc aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  MathOpt::FRPRConfig aConfigFR;
  aConfigFR.MaxIterations = 100;
  aConfigFR.Tolerance     = 1.0e-8;
  aConfigFR.Formula       = MathOpt::ConjugateGradientFormula::FletcherReeves;

  MathOpt::FRPRConfig aConfigPR;
  aConfigPR.MaxIterations = 100;
  aConfigPR.Tolerance     = 1.0e-8;
  aConfigPR.Formula       = MathOpt::ConjugateGradientFormula::PolakRibiere;

  MathOpt::FRPRConfig aConfigHS;
  aConfigHS.MaxIterations = 100;
  aConfigHS.Tolerance     = 1.0e-8;
  aConfigHS.Formula       = MathOpt::ConjugateGradientFormula::HestenesStiefel;

  auto aResultFR = MathOpt::FRPR(aFunc, aStart, aConfigFR);
  auto aResultPR = MathOpt::FRPR(aFunc, aStart, aConfigPR);
  auto aResultHS = MathOpt::FRPR(aFunc, aStart, aConfigHS);

  ASSERT_TRUE(aResultFR.IsDone());
  ASSERT_TRUE(aResultPR.IsDone());
  ASSERT_TRUE(aResultHS.IsDone());

  // All should find the same minimum
  EXPECT_NEAR(*aResultFR.Value, *aResultPR.Value, THE_TOLERANCE);
  EXPECT_NEAR(*aResultFR.Value, *aResultHS.Value, THE_TOLERANCE);
  EXPECT_NEAR(aResultFR.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResultFR.Solution->At(1), 2.0, THE_TOLERANCE);
}

namespace
{
struct Shifted3D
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
};

struct Linear
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theF             = 2.0 * aX0 + 3.0 * aX1;
    return true;
  }

  bool Gradient(const MathUtils_Vector&, MathUtils_Vector& theG)
  {
    theG.ChangeAt(0) = 2.0;
    theG.ChangeAt(1) = 3.0;
    return true;
  }
};

struct Quartic
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theF             = (aX0 - 1.0) * (aX0 - 1.0) * (aX0 - 1.0) * (aX0 - 1.0)
           + (aX1 - 2.0) * (aX1 - 2.0) * (aX1 - 2.0) * (aX1 - 2.0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theG.ChangeAt(0) = 4.0 * (aX0 - 1.0) * (aX0 - 1.0) * (aX0 - 1.0);
    theG.ChangeAt(1) = 4.0 * (aX1 - 2.0) * (aX1 - 2.0) * (aX1 - 2.0);
    return true;
  }
};

} // namespace

//==================================================================================================

TEST(MathOpt_FRPRTest, QuadraticBowlOptimization)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::VectorResult aResult =
    MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-10, 200));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
  EXPECT_GT(aResult.NbIterations, 0u);
  ASSERT_TRUE(aResult.Gradient.has_value());
  EXPECT_NEAR(aResult.Gradient->At(0), 0.0, 1.0e-8);
  EXPECT_NEAR(aResult.Gradient->At(1), 0.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_FRPRTest, RosenbrockFromOrigin)
{
  MathTest::Rosenbrock aFunc;
  MathUtils_Vector     aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::VectorResult aResult =
    MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-8, 500));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-3);
  EXPECT_LT(*aResult.Value, 1.0e-4);
}

//==================================================================================================

TEST(MathOpt_FRPRTest, ThreeDimensionalOptimization)
{
  Shifted3D        aFunc;
  MathUtils_Vector aStart(size_t{3});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;
  aStart.ChangeAt(2) = 0.0;

  const MathOpt::VectorResult aResult =
    MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-10, 200));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(2), 3.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_FRPRTest, LooseTolerance)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::VectorResult aResult =
    MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-3, 200));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-2);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-2);
}

//==================================================================================================

TEST(MathOpt_FRPRTest, VeryTightTolerance)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::VectorResult aResult =
    MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-12, 200));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_FRPRTest, IterationLimit)
{
  MathTest::Rosenbrock aFunc;
  MathUtils_Vector     aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::VectorResult aFew = MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-10, 10));
  EXPECT_EQ(aFew.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aFew.NbIterations, 10u);

  EXPECT_TRUE(MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-10, 1000)).IsDone());
}

//==================================================================================================

TEST(MathOpt_FRPRTest, StartingNearMinimum)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 1.001;
  aStart.ChangeAt(1) = 1.999;

  const MathOpt::VectorResult aResult =
    MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-10, 200));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_FRPRTest, QuarticFlatMinimum)
{
  // Gradient is 4 * e^3, so position error e is about cube root of gradient tolerance.
  Quartic          aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::VectorResult aResult =
    MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-12, 200));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-4);
}

//==================================================================================================

TEST(MathOpt_FRPRTest, QuarticFlatMinimum_GradientToleranceBoundsCubeRootOfError)
{
  // Gradient 4 * e^3 reaches tolerance of 1e-8 at a distance e of about 1.4e-3 from minimum.
  Quartic          aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  const MathOpt::VectorResult aResult =
    MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-8, 200));

  ASSERT_TRUE(aResult.IsDone());
  MathUtils_Vector aGradient(size_t{2});
  ASSERT_TRUE(aFunc.Gradient(*aResult.Solution, aGradient));
  EXPECT_LE(std::hypot(aGradient.At(0), aGradient.At(1)), 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.5e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.5e-3);
}

//==================================================================================================

TEST(MathOpt_FRPRTest, LinearFunction_IsNotReportedConverged)
{
  Linear           aFunc;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  EXPECT_FALSE(MathOpt::FRPR(aFunc, aStart, MathOpt::FRPRConfig(1.0e-10, 50)).IsDone());
}

//==================================================================================================

TEST(MathOpt_FRPRTest, FunctionsOfDifferentDimension)
{
  MathTest::Shifted2D aFunc2;
  Shifted3D           aFunc3;

  const MathOpt::VectorResult aResult2 =
    MathOpt::FRPR(aFunc2, MathUtils_Vector(size_t{2}, 0.0), MathOpt::FRPRConfig(1.0e-10, 200));
  const MathOpt::VectorResult aResult3 =
    MathOpt::FRPR(aFunc3, MathUtils_Vector(size_t{3}, 0.0), MathOpt::FRPRConfig(1.0e-10, 200));

  ASSERT_TRUE(aResult2.IsDone());
  ASSERT_TRUE(aResult3.IsDone());
  EXPECT_NEAR(aResult2.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult3.Solution->At(0), 1.0, 1.0e-6);
}
