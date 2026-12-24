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

#include <MathOpt_GlobOpt.hxx>
#include <MathUtils_Vector.hxx>

#include "MathTest_Functions.hxx"

#include <cmath>
#include <limits>

namespace
{
constexpr double THE_TOLERANCE            = 1.0e-6;
constexpr double THE_STOCHASTIC_TOLERANCE = 1.0e-2;

// ============================================================================
// Test function classes
// ============================================================================

//! Box-local minimum at 0.25 and a lower unbounded minimum outside the box.
struct OutsideMinimumFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX = theX.At(0);
    if (aX < 0.0 || aX > 1.0)
    {
      ++NbOutsideCalls;
      const double anOutsideDelta = aX - 2.0;
      theF                        = anOutsideDelta * anOutsideDelta - 1.0;
      return true;
    }
    const double aDelta = aX - 0.25;
    theF                = aDelta * aDelta;
    return true;
  }

  int NbOutsideCalls = 0;
};

//! Objective with an implicit feasible half-box.
struct PartiallyDefinedFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    if (theX.At(0) < 0.0)
    {
      ++NbRejectedCalls;
      return false;
    }
    const double aDelta = theX.At(0) - 0.25;
    theF                = aDelta * aDelta;
    return true;
  }

  int NbRejectedCalls = 0;
};

struct RejectAllFunc
{
  bool Value(const MathUtils_Vector&, double&) { return false; }
};

//! Goldstein-Price function - complex multimodal
struct GoldsteinPriceFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX = theX.At(0);
    const double aY = theX.At(1);

    const double aA =
      1.0
      + (aX + aY + 1.0) * (aX + aY + 1.0)
          * (19.0 - 14.0 * aX + 3.0 * aX * aX - 14.0 * aY + 6.0 * aX * aY + 3.0 * aY * aY);

    const double aB =
      30.0
      + (2.0 * aX - 3.0 * aY) * (2.0 * aX - 3.0 * aY)
          * (18.0 - 32.0 * aX + 12.0 * aX * aX + 48.0 * aY - 36.0 * aX * aY + 27.0 * aY * aY);

    theF = aA * aB;
    return true;
  }
};

} // namespace

// ============================================================================
// GlobalMinimum unified interface tests
// ============================================================================

TEST(MathOpt_GlobOptTest, GlobalMinimum_PSO_Sphere)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::PSO, 100);
  aConfig.NbPopulation = 40;

  auto aResult = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_GlobOptTest, GlobalMinimum_MultiStart_Sphere)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::MultiStart, 100);
  aConfig.NbStarts = 20;

  auto aResult = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_GlobOptTest, GlobalMinimum_PSOHybrid_Booth)
{
  MathTest::Booth aFunc;

  MathUtils_Vector aLower(size_t{2}, -10.0);
  MathUtils_Vector aUpper(size_t{2}, 10.0);

  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::PSOHybrid, 100);
  aConfig.NbPopulation = 40;

  auto aResult = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_GlobOptTest, GlobalMinimum_DE_Sphere)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::DifferentialEvolution, 100);
  aConfig.NbPopulation  = 40;
  aConfig.MutationScale = 0.8;
  aConfig.CrossoverProb = 0.9;

  auto aResult = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

// ============================================================================
// Differential Evolution tests
// ============================================================================

TEST(MathOpt_GlobOptTest, DifferentialEvolution_Sphere)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.NbPopulation  = 40;
  aConfig.MutationScale = 0.8;
  aConfig.CrossoverProb = 0.9;

  auto aResult = MathOpt::DifferentialEvolution(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_GlobOptTest, DifferentialEvolution_Rosenbrock)
{
  MathTest::Rosenbrock aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig;
  aConfig.MaxIterations = 200;
  aConfig.NbPopulation  = 50;
  aConfig.MutationScale = 0.8;
  aConfig.CrossoverProb = 0.9;

  auto aResult = MathOpt::DifferentialEvolution(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 0.1);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 0.1);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_GlobOptTest, DifferentialEvolution_Rastrigin)
{
  MathTest::Rastrigin aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.12);
  MathUtils_Vector aUpper(size_t{2}, 5.12);

  MathOpt::GlobalConfig aConfig;
  aConfig.MaxIterations = 200;
  aConfig.NbPopulation  = 60;
  aConfig.MutationScale = 0.5;
  aConfig.CrossoverProb = 0.9;

  auto aResult = MathOpt::DifferentialEvolution(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  // Should find global minimum at origin
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 0.5);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 0.5);
  EXPECT_LT(*aResult.Value, 1.0);
}

TEST(MathOpt_GlobOptTest, DifferentialEvolutionRejectsInvalidCandidatesWithoutPoisoningBest)
{
  PartiallyDefinedFunc  aFunc;
  MathUtils_Vector      aLower(size_t{1}, -1.0);
  MathUtils_Vector      anUpper(size_t{1}, 1.0);
  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::DifferentialEvolution, 100);
  aConfig.NbPopulation       = 20;
  aConfig.PolishBudgetPerDim = 0;

  const MathUtils::VectorResult aResult =
    MathOpt::DifferentialEvolution(aFunc, aLower, anUpper, aConfig);

  EXPECT_GT(aFunc.NbRejectedCalls, 0);
  EXPECT_NE(aResult.Status, MathUtils::Status::CallbackError);
  EXPECT_NE(aResult.Status, MathUtils::Status::NumericalError);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
}

TEST(MathOpt_GlobOptTest, DifferentialEvolutionBudgetExhaustionRetainsBest)
{
  MathTest::Sphere      aFunc;
  MathUtils_Vector      aLower(size_t{1}, -1.0);
  MathUtils_Vector      anUpper(size_t{1}, 1.0);
  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::DifferentialEvolution, 1);
  aConfig.NbPopulation       = 4;
  aConfig.Tolerance          = 1.0e-30;
  aConfig.PolishBudgetPerDim = 0;

  const MathUtils::VectorResult aResult =
    MathOpt::DifferentialEvolution(aFunc, aLower, anUpper, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_TRUE(aResult.Solution.has_value());
  EXPECT_TRUE(aResult.Value.has_value());
}

TEST(MathOpt_GlobOptTest, DifferentialEvolutionPreservesAllRejectedCallbackStatus)
{
  RejectAllFunc         aFunc;
  MathUtils_Vector      aLower(size_t{1}, -1.0);
  MathUtils_Vector      anUpper(size_t{1}, 1.0);
  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::DifferentialEvolution, 10);
  aConfig.NbPopulation = 4;

  EXPECT_EQ(MathOpt::DifferentialEvolution(aFunc, aLower, anUpper, aConfig).Status,
            MathUtils::Status::CallbackError);
}

// ============================================================================
// MultiStart tests
// ============================================================================

TEST(MathOpt_GlobOptTest, MultiStart_Sphere)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig;
  aConfig.NbStarts = 20;

  auto aResult = MathOpt::MultiStart(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_GlobOptTest, MultiStart_Booth)
{
  MathTest::Booth aFunc;

  MathUtils_Vector aLower(size_t{2}, -10.0);
  MathUtils_Vector aUpper(size_t{2}, 10.0);

  MathOpt::GlobalConfig aConfig;
  aConfig.NbStarts = 30;

  auto aResult = MathOpt::MultiStart(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 0.5);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 0.5);
  EXPECT_LT(*aResult.Value, 1.0);
}

TEST(MathOpt_GlobOptTest, MultiStartEvaluatesAndSolvesInsideBounds)
{
  OutsideMinimumFunc    aFunc;
  MathUtils_Vector      aLower(size_t{1}, 0.0);
  MathUtils_Vector      anUpper(size_t{1}, 1.0);
  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::MultiStart, 100);
  aConfig.NbStarts = 10;

  const MathUtils::VectorResult aResult = MathOpt::MultiStart(aFunc, aLower, anUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_EQ(aFunc.NbOutsideCalls, 0);
  EXPECT_NEAR(aResult.Solution->At(0), 0.25, 1.0e-4);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
}

// ============================================================================
// Himmelblau function (multiple global minima)
// ============================================================================

TEST(MathOpt_GlobOptTest, Himmelblau_FindsOneMinimum)
{
  MathTest::Himmelblau aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::DifferentialEvolution, 200);
  aConfig.NbPopulation = 50;

  auto aResult = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  // Himmelblau has 4 global minima, all with f = 0
  // The algorithm should find one of them
  EXPECT_NEAR(*aResult.Value, 0.0, THE_STOCHASTIC_TOLERANCE);
}

// ============================================================================
// Goldstein-Price function
// ============================================================================

TEST(MathOpt_GlobOptTest, GoldsteinPrice)
{
  GoldsteinPriceFunc aFunc;

  MathUtils_Vector aLower(size_t{2}, -2.0);
  MathUtils_Vector aUpper(size_t{2}, 2.0);

  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::DifferentialEvolution, 200);
  aConfig.NbPopulation = 60;

  auto aResult = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  // Global minimum at (0, -1) with f = 3
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), -1.0, 0.1);
  EXPECT_NEAR(*aResult.Value, 3.0, 0.5);
}

// ============================================================================
// Higher dimensional tests
// ============================================================================

TEST(MathOpt_GlobOptTest, DifferentialEvolution_Sphere5D)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{5}, -5.0);
  MathUtils_Vector aUpper(size_t{5}, 5.0);

  MathOpt::GlobalConfig aConfig;
  aConfig.MaxIterations = 300;
  aConfig.NbPopulation  = 80;
  aConfig.MutationScale = 0.7;
  aConfig.CrossoverProb = 0.9;

  auto aResult = MathOpt::DifferentialEvolution(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  for (int i = 1; i <= 5; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(static_cast<size_t>(i - 1)), 0.0, THE_TOLERANCE);
  }
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

// ============================================================================
// Strategy comparison tests
// ============================================================================

TEST(MathOpt_GlobOptTest, StrategyComparison_Rosenbrock)
{
  MathTest::Rosenbrock aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  // Test PSO
  MathOpt::GlobalConfig aConfigPSO(MathOpt::GlobalStrategy::PSO, 200);
  aConfigPSO.NbPopulation = 50;

  auto aResultPSO = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfigPSO);

  // Test DE
  MathOpt::GlobalConfig aConfigDE(MathOpt::GlobalStrategy::DifferentialEvolution, 200);
  aConfigDE.NbPopulation = 50;

  auto aResultDE = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfigDE);

  ASSERT_TRUE(aResultPSO.IsDone());
  ASSERT_TRUE(aResultDE.IsDone());

  // Both should find reasonable solutions
  EXPECT_LT(*aResultPSO.Value, 1.0);
  EXPECT_LT(*aResultDE.Value, 1.0);
}

// ============================================================================
// Reproducibility test
// ============================================================================

TEST(MathOpt_GlobOptTest, Reproducibility_DE)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.NbPopulation  = 40;

  auto aResult1 = MathOpt::DifferentialEvolution(aFunc, aLower, aUpper, aConfig);
  auto aResult2 = MathOpt::DifferentialEvolution(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult1.IsDone());
  ASSERT_TRUE(aResult2.IsDone());

  // With same seed, results should be identical
  EXPECT_DOUBLE_EQ(*aResult1.Value, *aResult2.Value);
}

// ============================================================================
// Known minima
// ============================================================================

TEST(MathOpt_GlobOptTest, Sphere_KnownMinimum)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::PSOHybrid, 100);
  aConfig.NbPopulation = 40;

  auto aResult = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);

  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
}

// ============================================================================
// New GlobalMinimum overload tests
// ============================================================================

TEST(MathOpt_GlobOptTest, GlobalMinimum_PSO_CustomPSOConfig)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::GlobalConfig aGlobConfig(MathOpt::GlobalStrategy::PSO, 200);
  aGlobConfig.NbPopulation = 40;

  MathOpt::PSOConfig aPSOConfig;
  aPSOConfig.NbParticles   = 60;
  aPSOConfig.MaxIterations = 150;
  aPSOConfig.Tolerance     = 1.0e-6;

  aPSOConfig.OmegaMin = 0.3;

  MathOpt::PSOStats aStats;
  auto              aResult =
    MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aGlobConfig, &aPSOConfig, nullptr, &aStats);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
  EXPECT_GT(aStats.NbFunctionEvals, 0);
  EXPECT_GT(aStats.NbIterations, 0);
}

TEST(MathOpt_GlobOptTest, GlobalMinimum_PSOHybrid_WithSeeds)
{
  MathTest::Booth aFunc;

  MathUtils_Vector aLower(size_t{2}, -10.0);
  MathUtils_Vector aUpper(size_t{2}, 10.0);

  MathOpt::GlobalConfig aGlobConfig(MathOpt::GlobalStrategy::PSOHybrid, 100);
  aGlobConfig.NbPopulation = 40;

  MathOpt::PSOConfig aPSOConfig;
  aPSOConfig.NbParticles   = 40;
  aPSOConfig.MaxIterations = 100;
  aPSOConfig.Tolerance     = 1.0e-6;

  // Seed near the minimum (1, 3)
  MathUtils_Vector aSeedPos(2);
  aSeedPos.ChangeAt(0) = 1.5;
  aSeedPos.ChangeAt(1) = 2.5;
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(aSeedPos));

  MathOpt::PSOStats aStats;
  auto              aResult =
    MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aGlobConfig, &aPSOConfig, &aSeeds, &aStats);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
  EXPECT_GT(aStats.NbFunctionEvals, 0);
}

TEST(MathOpt_GlobOptTest, PSOHybridKeepsBetterPSOCandidateAfterClamping)
{
  OutsideMinimumFunc aFunc;
  MathUtils_Vector   aLower(size_t{1}, 0.0);
  MathUtils_Vector   anUpper(size_t{1}, 1.0);

  MathUtils_Vector                                   aSeedPosition(size_t{1}, 0.25);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(aSeedPosition, 0.0));

  MathOpt::PSOConfig aPSOConfig;
  aPSOConfig.NbParticles        = 1;
  aPSOConfig.MaxIterations      = 1;
  aPSOConfig.IsFilledFromSeeds  = true;
  aPSOConfig.VelocityClamp      = 0.0;
  aPSOConfig.PhiPersonal        = 0.0;
  aPSOConfig.PhiGlobal          = 0.0;
  aPSOConfig.PolishBudgetPerDim = 0;

  MathOpt::GlobalConfig         aConfig(MathOpt::GlobalStrategy::PSOHybrid, 2);
  const MathUtils::VectorResult aResult =
    MathOpt::GlobalMinimum(aFunc, aLower, anUpper, aConfig, &aPSOConfig, &aSeeds);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_DOUBLE_EQ(aResult.Solution->At(0), 0.25);
  EXPECT_DOUBLE_EQ(*aResult.Value, 0.0);
  EXPECT_EQ(aFunc.NbOutsideCalls, 0);
}

TEST(MathOpt_GlobOptTest, PSOHybridAcceptsSingleIterationBudget)
{
  MathTest::Sphere      aFunc;
  MathUtils_Vector      aLower(size_t{1}, -1.0);
  MathUtils_Vector      anUpper(size_t{1}, 1.0);
  MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::PSOHybrid, 1);
  aConfig.NbPopulation       = 4;
  aConfig.PolishBudgetPerDim = 0;

  const MathUtils::VectorResult aResult = MathOpt::GlobalMinimum(aFunc, aLower, anUpper, aConfig);

  EXPECT_NE(aResult.Status, MathUtils::Status::InvalidInput);
}

TEST(MathOpt_GlobOptTest, GlobalMinimum_NonPSOStrategies_UnchangedWithPSOOptions)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  // MultiStart - PSO params should be ignored
  MathOpt::GlobalConfig aConfigMS(MathOpt::GlobalStrategy::MultiStart, 100);
  aConfigMS.NbStarts = 20;

  MathOpt::PSOConfig aPSOConfig;
  aPSOConfig.NbParticles = 100;

  auto aResultMS = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfigMS, &aPSOConfig);
  ASSERT_TRUE(aResultMS.IsDone());
  EXPECT_NEAR(*aResultMS.Value, 0.0, THE_TOLERANCE);

  // DE - PSO params should be ignored
  MathOpt::GlobalConfig aConfigDE(MathOpt::GlobalStrategy::DifferentialEvolution, 100);
  aConfigDE.NbPopulation = 40;

  auto aResultDE = MathOpt::GlobalMinimum(aFunc, aLower, aUpper, aConfigDE, &aPSOConfig);
  ASSERT_TRUE(aResultDE.IsDone());
  EXPECT_NEAR(*aResultDE.Value, 0.0, THE_TOLERANCE);
}

//==================================================================================================

TEST(MathOpt_GlobOptTest, PSOHybridKeepsSwarmResultWhenRefinementFails)
{
  struct LimitedFunc
  {
    size_t NbCalls = 0;
    size_t Limit   = std::numeric_limits<size_t>::max();

    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      theF = theX.At(0) * theX.At(0);
      return ++NbCalls <= Limit;
    }
  };

  const MathUtils_Vector aLower(size_t{1}, -1.0);
  const MathUtils_Vector anUpper(size_t{1}, 2.0);
  MathOpt::GlobalConfig  aConfig(MathOpt::GlobalStrategy::PSOHybrid, 20);
  aConfig.NbPopulation = 8;

  // Same settings as those which hybrid strategy gives to its swarm.
  MathOpt::PSOConfig aSwarmConfig;
  aSwarmConfig.NbParticles        = aConfig.NbPopulation;
  aSwarmConfig.MaxIterations      = aConfig.MaxIterations / 2;
  aSwarmConfig.Tolerance          = aConfig.Tolerance * 10.0;
  aSwarmConfig.Seed               = aConfig.Seed;
  aSwarmConfig.PolishBudgetPerDim = aConfig.PolishBudgetPerDim;

  LimitedFunc                   aSwarmFunc;
  const MathUtils::VectorResult aSwarm = MathOpt::PSO(aSwarmFunc, aLower, anUpper, aSwarmConfig);
  ASSERT_TRUE(aSwarm.Value.has_value());

  LimitedFunc aFunc;
  aFunc.Limit                           = aSwarmFunc.NbCalls;
  const MathUtils::VectorResult aResult = MathOpt::GlobalMinimum(aFunc, aLower, anUpper, aConfig);

  EXPECT_GT(aFunc.NbCalls, aFunc.Limit);
  EXPECT_EQ(aResult.Status, aSwarm.Status);
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_EQ(*aResult.Value, *aSwarm.Value);
}

//==================================================================================================

TEST(MathOpt_GlobOptTest, SeedsWithAndWithoutConfiguration_AreUsed)
{
  // Minimum is in a narrow hole which random particles do not find.
  struct NarrowHoleFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      const double aDistance = std::hypot(theX.At(0) - 0.3, theX.At(1) + 0.7);
      theF                   = aDistance < 1.0e-3 ? aDistance - 1.0 : 1.0;
      return true;
    }
  } aFunc;

  const MathUtils_Vector aLower(size_t{2}, -10.0), anUpper(size_t{2}, 10.0);
  MathUtils_Vector       aSeedPoint(2);
  aSeedPoint.ChangeAt(0) = 0.3;
  aSeedPoint.ChangeAt(1) = -0.7;
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(aSeedPoint));

  for (const MathOpt::GlobalStrategy aStrategy :
       {MathOpt::GlobalStrategy::PSO, MathOpt::GlobalStrategy::PSOHybrid})
  {
    const MathOpt::PSOConfig aSwarmConfig;
    for (const MathOpt::PSOConfig* aConfig :
         {static_cast<const MathOpt::PSOConfig*>(nullptr), &aSwarmConfig})
    {
      const MathOpt::VectorResult aResult = MathOpt::GlobalMinimum(aFunc,
                                                                   aLower,
                                                                   anUpper,
                                                                   MathOpt::GlobalConfig(aStrategy),
                                                                   aConfig,
                                                                   &aSeeds);
      ASSERT_TRUE(aResult.Value.has_value());
      EXPECT_LT(*aResult.Value, -0.99);
    }
  }
}

//==================================================================================================

TEST(MathOpt_GlobOptTest, MultiStart_IterationLimit_IsReported)
{
  MathTest::Rosenbrock   aFunc;
  const MathUtils_Vector aLower(size_t{2}, -2.0), anUpper(size_t{2}, 2.0);
  MathOpt::GlobalConfig  aConfig(MathOpt::GlobalStrategy::MultiStart, 1);
  aConfig.NbStarts = 1;

  const MathOpt::VectorResult aResult = MathOpt::MultiStart(aFunc, aLower, anUpper, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aResult.NbIterations, 10u);
  EXPECT_TRUE(aResult.Value.has_value());
}

//==================================================================================================

TEST(MathOpt_GlobOptTest, PSOHybrid_UnconvergedRefinement_LowerValueIsKept)
{
  MathTest::Rosenbrock   aFunc;
  const MathUtils_Vector aLower(size_t{2}, -2.0), anUpper(size_t{2}, 2.0);
  MathOpt::PSOConfig     aSwarmConfig;
  aSwarmConfig.NbParticles        = 4;
  aSwarmConfig.MaxIterations      = 1;
  aSwarmConfig.PolishBudgetPerDim = 0;
  // One iteration of refinement does not converge.
  const MathOpt::GlobalConfig aConfig(MathOpt::GlobalStrategy::PSOHybrid, 2);

  const MathOpt::VectorResult aSwarm = MathOpt::PSO(aFunc, aLower, anUpper, aSwarmConfig);
  const MathOpt::VectorResult aHybrid =
    MathOpt::GlobalMinimum(aFunc, aLower, anUpper, aConfig, &aSwarmConfig);

  ASSERT_TRUE(aSwarm.Value.has_value() && aHybrid.Value.has_value());
  EXPECT_LT(*aHybrid.Value, *aSwarm.Value);
  EXPECT_EQ(aHybrid.Status, MathUtils::Status::MaxIterations);
}

TEST(MathOpt_GlobOptTest, PSOHybridCountsTheRefinementIterations)
{
  struct Function
  {
    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      theValue = (theX.At(0) - 0.3) * (theX.At(0) - 0.3);
      return true;
    }
  } aFunction;

  // One iteration of swarm and one of refinement.
  const MathOpt::GlobalConfig   aConfig(MathOpt::GlobalStrategy::PSOHybrid, 2);
  const MathUtils_Vector        aLower(size_t{1}, -1.0), anUpper(size_t{1}, 1.0);
  const MathUtils::VectorResult aResult =
    MathOpt::GlobalMinimum(aFunction, aLower, anUpper, aConfig);
  EXPECT_EQ(aResult.NbIterations, 2u);
}
