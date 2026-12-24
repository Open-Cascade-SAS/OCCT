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

#include <initializer_list>

#include <MathOpt_PSO.hxx>
#include <MathUtils_Vector.hxx>

#include "MathTest_Functions.hxx"

#include <cmath>

namespace
{
constexpr double THE_TOLERANCE            = 1.0e-6;
constexpr double THE_STOCHASTIC_TOLERANCE = 1.0e-3;

// ============================================================================
// Test functions
// ============================================================================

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

//! Checks status and known minimum point and value.
void expectMinimum(const MathOpt::VectorResult&        theResult,
                   const std::initializer_list<double> thePoint,
                   const double                        theValue,
                   const MathUtils::Status             theStatus)
{
  EXPECT_EQ(theResult.Status, theStatus);
  ASSERT_TRUE(theResult.Solution.has_value());
  ASSERT_TRUE(theResult.Value.has_value());
  ASSERT_EQ(theResult.Solution->Size(), thePoint.size());
  size_t anIndex = 0;
  for (const double aCoordinate : thePoint)
  {
    EXPECT_NEAR(theResult.Solution->At(anIndex++), aCoordinate, 1.0e-6);
  }
  EXPECT_NEAR(*theResult.Value, theValue, 1.0e-6);
}
} // namespace

// ============================================================================
// Basic PSO tests
// ============================================================================

TEST(MathOpt_PSOTest, Sphere2D)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 50;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_PSOTest, Sphere3D)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{3}, -5.0);
  MathUtils_Vector aUpper(size_t{3}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 40;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  for (int i = 1; i <= 3; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(static_cast<size_t>(i - 1)), 0.0, THE_TOLERANCE);
  }
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

TEST(MathOpt_PSOTest, ContiguousStorageBeyondLocalVectorCapacity)
{
  constexpr size_t aNbDims = 40;
  MathTest::Sphere aFunc;
  MathUtils_Vector aLower(aNbDims, -1.0);
  MathUtils_Vector aUpper(aNbDims, 1.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles        = 8;
  aConfig.MaxIterations      = 1;
  aConfig.PolishBudgetPerDim = 0;

  const MathUtils::VectorResult aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_EQ(aResult.Solution->Size(), aNbDims);
  for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
  {
    EXPECT_GE(aResult.Solution->At(aDimIdx), aLower.At(aDimIdx));
    EXPECT_LE(aResult.Solution->At(aDimIdx), aUpper.At(aDimIdx));
  }
}

TEST(MathOpt_PSOTest, Booth)
{
  MathTest::Booth aFunc;

  MathUtils_Vector aLower(size_t{2}, -10.0);
  MathUtils_Vector aUpper(size_t{2}, 10.0);

  // PSO with larger search space needs more exploration
  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 60;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_STOCHASTIC_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, THE_STOCHASTIC_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_STOCHASTIC_TOLERANCE);
}

TEST(MathOpt_PSOTest, Rosenbrock)
{
  MathTest::Rosenbrock aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 50;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 0.1);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 0.1);
  EXPECT_LT(*aResult.Value, 0.1);
}

// ============================================================================
// Multimodal function tests
// ============================================================================

TEST(MathOpt_PSOTest, Rastrigin2D)
{
  MathTest::Rastrigin aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.12);
  MathUtils_Vector aUpper(size_t{2}, 5.12);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 60;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  // PSO should find the global minimum at origin
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 0.5);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 0.5);
  EXPECT_LT(*aResult.Value, 1.0);
}

TEST(MathOpt_PSOTest, Ackley2D)
{
  MathTest::Ackley aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 60;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  // Global minimum at origin with f = 0
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 0.5);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 0.5);
  EXPECT_LT(*aResult.Value, 1.0);
}

// ============================================================================
// Parameter sensitivity tests
// ============================================================================

TEST(MathOpt_PSOTest, ParameterSensitivity_Omega)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  // Test different inertia weights
  double aOmegas[] = {0.4, 0.7, 0.9};

  for (double aOmega : aOmegas)
  {
    MathOpt::PSOConfig aConfig;
    aConfig.NbParticles   = 30;
    aConfig.MaxIterations = 100;
    aConfig.Tolerance     = 1.0e-6;
    aConfig.Omega         = aOmega;

    auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

    ASSERT_TRUE(aResult.IsDone()) << "Failed with omega = " << aOmega;
    EXPECT_LT(*aResult.Value, 0.01) << "Failed with omega = " << aOmega;
  }
}

TEST(MathOpt_PSOTest, ParameterSensitivity_SwarmSize)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  // Test different swarm sizes
  int aSizes[] = {10, 30, 50, 100};

  for (int aSize : aSizes)
  {
    MathOpt::PSOConfig aConfig;
    aConfig.NbParticles   = aSize;
    aConfig.MaxIterations = 100;
    aConfig.Tolerance     = 1.0e-6;

    auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

    ASSERT_TRUE(aResult.IsDone()) << "Failed with swarm size = " << aSize;
    EXPECT_LT(*aResult.Value, 0.01) << "Failed with swarm size = " << aSize;
  }
}

// ============================================================================
// Reproducibility test
// ============================================================================

TEST(MathOpt_PSOTest, Reproducibility)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 30;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult1 = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);
  auto aResult2 = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  // A fixed budget may expire; both runs must retain the same valid result.
  EXPECT_EQ(aResult1.Status, aResult2.Status);
  ASSERT_TRUE(aResult1.Value);
  ASSERT_TRUE(aResult2.Value);
  ASSERT_TRUE(aResult1.Solution);
  ASSERT_TRUE(aResult2.Solution);

  // With same seed, results should be identical
  EXPECT_DOUBLE_EQ(*aResult1.Value, *aResult2.Value);
  EXPECT_DOUBLE_EQ(aResult1.Solution->At(0), aResult2.Solution->At(0));
  EXPECT_DOUBLE_EQ(aResult1.Solution->At(1), aResult2.Solution->At(1));
}

// ============================================================================
// Known minima
// ============================================================================

TEST(MathOpt_PSOTest, Sphere_KnownMinimum)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector anUpper(size_t{2}, 5.0);

  MathUtils_Vector aStep(1, 2, 0.5);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 30;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-8;
  auto aResult          = MathOpt::PSO(aFunc, aLower, anUpper, aConfig);

  expectMinimum(aResult, {0.0, 0.0}, 0.0, MathUtils::Status::OK);
}

// ============================================================================
// Higher dimensional test
// ============================================================================

TEST(MathOpt_PSOTest, Sphere5D)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{5}, -5.0);
  MathUtils_Vector aUpper(size_t{5}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 60;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  for (int i = 1; i <= 5; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(static_cast<size_t>(i - 1)), 0.0, 0.1);
  }
  EXPECT_LT(*aResult.Value, 0.1);
}

// ============================================================================
// Asymmetric bounds test
// ============================================================================

TEST(MathOpt_PSOTest, AsymmetricBounds)
{
  MathTest::Booth aFunc;

  // Asymmetric bounds that still contain the minimum (1, 3)
  MathUtils_Vector aLower(2);
  aLower.ChangeAt(0) = -5.0;
  aLower.ChangeAt(1) = 0.0;

  MathUtils_Vector aUpper(2);
  aUpper.ChangeAt(0) = 5.0;
  aUpper.ChangeAt(1) = 10.0;

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 40;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-6;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_STOCHASTIC_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, THE_STOCHASTIC_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_STOCHASTIC_TOLERANCE);
}

// ============================================================================
// Seeded initialization tests
// ============================================================================

TEST(MathOpt_PSOTest, SeededInit_Sphere2D_ImprovesEvalCount)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  // Unseeded run
  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 40;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;

  MathOpt::PSOStats aStatsUnseeded;
  auto aResultUnseeded = MathOpt::PSO(aFunc, aLower, aUpper, aConfig, nullptr, &aStatsUnseeded);
  ASSERT_TRUE(aResultUnseeded.IsDone());

  // Seeded run - seed near the origin
  MathOpt::PSOConfig aConfigSeeded = aConfig;

  MathUtils_Vector aSeedPos(size_t{2}, 0.0);
  aSeedPos.ChangeAt(0) = 0.1;
  aSeedPos.ChangeAt(1) = -0.1;
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(aSeedPos));

  MathOpt::PSOStats aStatsSeeded;
  auto aResultSeeded = MathOpt::PSO(aFunc, aLower, aUpper, aConfigSeeded, &aSeeds, &aStatsSeeded);
  ASSERT_TRUE(aResultSeeded.IsDone());

  // Seeded should converge at least as well
  EXPECT_LE(*aResultSeeded.Value, *aResultUnseeded.Value + 0.01);
  // Stats should be populated
  EXPECT_GT(aStatsSeeded.NbFunctionEvals, 0);
  EXPECT_GT(aStatsSeeded.NbIterations, 0);
}

TEST(MathOpt_PSOTest, SeededInit_Rastrigin2D_StableQuality)
{
  MathTest::Rastrigin aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.12);
  MathUtils_Vector aUpper(size_t{2}, 5.12);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 60;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;

  // Seed near global minimum
  MathUtils_Vector                                   aSeedPos(size_t{2}, 0.0);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(aSeedPos, 0.0));

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig, &aSeeds);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 0.5);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 0.5);
  EXPECT_LT(*aResult.Value, 1.0);
}

// ============================================================================
// Boundary mode tests
// ============================================================================

TEST(MathOpt_PSOTest, BoundaryMode_Reflect_NearBoundMinimum)
{
  MathTest::Booth aFunc;

  // Tight bounds around minimum (1, 3)
  MathUtils_Vector aLower(2);
  aLower.ChangeAt(0) = 0.0;
  aLower.ChangeAt(1) = 2.0;

  MathUtils_Vector aUpper(2);
  aUpper.ChangeAt(0) = 2.0;
  aUpper.ChangeAt(1) = 4.0;

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 40;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;
  aConfig.BoundaryMode  = MathOpt::PSOBoundaryMode::Reflect;

  MathOpt::PSOStats aStats;
  auto              aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig, nullptr, &aStats);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 0.1);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 0.1);
  EXPECT_LT(*aResult.Value, 0.1);
  // Tight bounds should trigger boundary corrections
  EXPECT_GT(aStats.NbBoundaryCorrections, 0);
}

// ============================================================================
// Restart tests
// ============================================================================

TEST(MathOpt_PSOTest, Restart_Ackley_RecoversAfterStagnation)
{
  MathTest::Ackley aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles     = 30;
  aConfig.MaxIterations   = 300;
  aConfig.Tolerance       = 1.0e-8;
  aConfig.RestartFraction = 0.5;
  aConfig.NoImproveIters  = 5;

  MathOpt::PSOStats aStats;
  auto              aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig, nullptr, &aStats);

  ASSERT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_LT(*aResult.Value, 1.0);
  // With tight convergence and restart enabled, stats should show activity
  EXPECT_GT(aStats.NbFunctionEvals, 0);
  EXPECT_GT(aStats.NbRestarts, 0u);
  EXPECT_GT(aStats.NbStagnationEvents, 0u);
}

TEST(MathOpt_PSOTest, Restart_MaxRestartsZero_DoesNotRestart)
{
  MathTest::Ackley aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles     = 30;
  aConfig.MaxIterations   = 300;
  aConfig.Tolerance       = 1.0e-8;
  aConfig.RestartFraction = 0.5;
  aConfig.NoImproveIters  = 5;
  aConfig.MaxRestarts     = 0;

  MathOpt::PSOStats             aStats;
  const MathUtils::VectorResult aResult =
    MathOpt::PSO(aFunc, aLower, aUpper, aConfig, nullptr, &aStats);

  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_EQ(aStats.NbRestarts, 0u);
  EXPECT_GT(aStats.NbStagnationEvents, 0u);
}

// ============================================================================
// Target value early stop
// ============================================================================

TEST(MathOpt_PSOTest, TargetValue_EarlyStop)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  // Run without target value
  MathOpt::PSOConfig aConfigFull;
  aConfigFull.NbParticles   = 40;
  aConfigFull.MaxIterations = 200;
  aConfigFull.Tolerance     = 1.0e-10; // very tight - force many iterations

  MathOpt::PSOStats aStatsFull;
  auto aResultFull = MathOpt::PSO(aFunc, aLower, aUpper, aConfigFull, nullptr, &aStatsFull);
  ASSERT_TRUE(aResultFull.IsDone());

  // Run with target value - should stop early
  MathOpt::PSOConfig aConfigTarget = aConfigFull;
  aConfigTarget.TargetValue        = 0.1;

  MathOpt::PSOStats aStatsTarget;
  auto aResultTarget = MathOpt::PSO(aFunc, aLower, aUpper, aConfigTarget, nullptr, &aStatsTarget);
  ASSERT_TRUE(aResultTarget.IsDone());

  // Target run should use fewer iterations
  EXPECT_LE(aStatsTarget.NbIterations, aStatsFull.NbIterations);
  EXPECT_LE(*aResultTarget.Value, 0.1);
}

// ============================================================================
// Inertia schedule tests
// ============================================================================

TEST(MathOpt_PSOTest, OmegaMin_LinearDecay_NonRegression)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 40;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-6;
  aConfig.OmegaMin      = 0.3;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_TOLERANCE);
}

// ============================================================================
// Stats reproducibility
// ============================================================================

TEST(MathOpt_PSOTest, Stats_Reproducibility_FixedSeed)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 30;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-6;

  MathOpt::PSOStats aStats1;
  auto              aResult1 = MathOpt::PSO(aFunc, aLower, aUpper, aConfig, nullptr, &aStats1);

  MathOpt::PSOStats aStats2;
  auto              aResult2 = MathOpt::PSO(aFunc, aLower, aUpper, aConfig, nullptr, &aStats2);

  // A fixed budget may expire; both runs must retain the same valid result.
  EXPECT_EQ(aResult1.Status, aResult2.Status);
  ASSERT_TRUE(aResult1.Value);
  ASSERT_TRUE(aResult2.Value);
  ASSERT_TRUE(aResult1.Solution);
  ASSERT_TRUE(aResult2.Solution);

  // With same seed, stats should be identical
  EXPECT_EQ(aStats1.NbFunctionEvals, aStats2.NbFunctionEvals);
  EXPECT_EQ(aStats1.NbIterations, aStats2.NbIterations);
  EXPECT_EQ(aStats1.NbBoundaryCorrections, aStats2.NbBoundaryCorrections);
  ASSERT_TRUE(aStats1.InitialBest.has_value());
  ASSERT_TRUE(aStats2.InitialBest.has_value());
  ASSERT_TRUE(aStats1.FinalBest.has_value());
  ASSERT_TRUE(aStats2.FinalBest.has_value());
  EXPECT_DOUBLE_EQ(*aStats1.InitialBest, *aStats2.InitialBest);
  EXPECT_DOUBLE_EQ(*aStats1.FinalBest, *aStats2.FinalBest);
  EXPECT_DOUBLE_EQ(*aResult1.Value, *aResult2.Value);
}

// ============================================================================
// Polishing precision tests
// ============================================================================

TEST(MathOpt_PSOTest, Polishing_Sphere2D_ReachesHighPrecision)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 30;
  aConfig.MaxIterations = 50;
  aConfig.Tolerance     = 1.0e-10;

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  ASSERT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  // After polishing, component precision should be better than 1e-8
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-14);
}

// ============================================================================
// Missing seeds test
// ============================================================================

TEST(MathOpt_PSOTest, IsFilledFromSeeds_NoSeeds_ReturnsInvalidInput)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles       = 20;
  aConfig.MaxIterations     = 50;
  aConfig.IsFilledFromSeeds = true;

  // No seeds provided
  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig);

  EXPECT_FALSE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
}

// ============================================================================
// Clamped seed re-evaluation test
// ============================================================================

TEST(MathOpt_PSOTest, ClampedSeed_ReEvaluates_StaleValue)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aLower(size_t{2}, -5.0);
  MathUtils_Vector aUpper(size_t{2}, 5.0);

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles   = 10;
  aConfig.MaxIterations = 100;
  aConfig.Tolerance     = 1.0e-8;

  // Seed at out-of-bounds position with incorrect stale value
  MathUtils_Vector aSeedPos(2);
  aSeedPos.ChangeAt(0) = 10.0;  // out of bounds (will be clamped to 5.0)
  aSeedPos.ChangeAt(1) = -10.0; // out of bounds (will be clamped to -5.0)

  // Provide a stale value of 0.0 which is wrong for (5, -5)
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  MathOpt::PSOSeedParticle                           aSeed(aSeedPos, 0.0);
  aSeeds.Append(aSeed);

  auto aResult = MathOpt::PSO(aFunc, aLower, aUpper, aConfig, &aSeeds);

  ASSERT_TRUE(aResult.IsDone());
  // The result should be correct (near origin), not misled by the stale value
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, THE_STOCHASTIC_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, THE_STOCHASTIC_TOLERANCE);
  EXPECT_NEAR(*aResult.Value, 0.0, THE_STOCHASTIC_TOLERANCE);
}

TEST(MathOpt_PSOTest, InBoundsSeed_ReEvaluates_StaleValue)
{
  MathTest::Sphere aFunc;
  MathUtils_Vector aLower(size_t{1}, -2.0);
  MathUtils_Vector anUpper(size_t{1}, 2.0);
  MathUtils_Vector aSeedPos(size_t{1}, 1.0);

  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(aSeedPos, -100.0));

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles        = 1;
  aConfig.MaxIterations      = 1;
  aConfig.IsFilledFromSeeds  = true;
  aConfig.VelocityClamp      = 0.0;
  aConfig.PhiPersonal        = 0.0;
  aConfig.PhiGlobal          = 0.0;
  aConfig.NoImproveIters     = 10;
  aConfig.PolishBudgetPerDim = 0;

  MathOpt::PSOStats             aStats;
  const MathUtils::VectorResult aResult =
    MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds, &aStats);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_DOUBLE_EQ(*aResult.Value, 1.0);
  // Seed is evaluated once, and particle does not move afterwards.
  EXPECT_EQ(aStats.NbFunctionEvals, size_t{1});
}

TEST(MathOpt_PSOTest, MinIterationsUsesCompletedIterationCount)
{
  MathTest::Sphere                                   aFunc;
  MathUtils_Vector                                   aLower(size_t{1}, -1.0);
  MathUtils_Vector                                   anUpper(size_t{1}, 1.0);
  MathUtils_Vector                                   aSeedPos(size_t{1}, 0.0);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(aSeedPos));

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles        = 1;
  aConfig.MaxIterations      = 10;
  aConfig.MinIterations      = 3;
  aConfig.NoImproveIters     = 1;
  aConfig.IsFilledFromSeeds  = true;
  aConfig.VelocityClamp      = 0.0;
  aConfig.PhiPersonal        = 0.0;
  aConfig.PhiGlobal          = 0.0;
  aConfig.PolishBudgetPerDim = 0;

  const MathUtils::VectorResult aResult = MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds);

  EXPECT_EQ(aResult.Status, MathUtils::Status::OK);
  EXPECT_EQ(aResult.NbIterations, uint32_t{4});
}

TEST(MathOpt_PSOTest, RejectedParticleDoesNotPoisonValidBest)
{
  PartiallyDefinedFunc                               aFunc;
  MathUtils_Vector                                   aLower(size_t{1}, -1.0);
  MathUtils_Vector                                   anUpper(size_t{1}, 1.0);
  MathUtils_Vector                                   aValidPos(size_t{1}, 0.25);
  MathUtils_Vector                                   anInvalidPos(size_t{1}, -0.25);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(aValidPos));
  aSeeds.Append(MathOpt::PSOSeedParticle(anInvalidPos));

  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles        = 2;
  aConfig.MaxIterations      = 3;
  aConfig.NoImproveIters     = 1;
  aConfig.IsFilledFromSeeds  = true;
  aConfig.VelocityClamp      = 0.0;
  aConfig.PhiPersonal        = 0.0;
  aConfig.PhiGlobal          = 0.0;
  aConfig.PolishBudgetPerDim = 0;

  const MathUtils::VectorResult aResult = MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds);

  EXPECT_GT(aFunc.NbRejectedCalls, 0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_DOUBLE_EQ(*aResult.Value, 0.0);
}

TEST(MathOpt_PSOTest, AllRejectedParticlesPreserveCallbackStatus)
{
  RejectAllFunc      aFunc;
  MathUtils_Vector   aLower(size_t{1}, -1.0);
  MathUtils_Vector   anUpper(size_t{1}, 1.0);
  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles = 4;

  EXPECT_EQ(MathOpt::PSO(aFunc, aLower, anUpper, aConfig).Status, MathUtils::Status::CallbackError);
}

TEST(MathOpt_PSOTest, BudgetExhaustionRetainsBest)
{
  MathTest::Sphere   aFunc;
  MathUtils_Vector   aLower(size_t{1}, -1.0);
  MathUtils_Vector   anUpper(size_t{1}, 1.0);
  MathOpt::PSOConfig aConfig;
  aConfig.NbParticles        = 4;
  aConfig.MaxIterations      = 1;
  aConfig.NoImproveIters     = 10;
  aConfig.PolishBudgetPerDim = 0;

  const MathUtils::VectorResult aResult = MathOpt::PSO(aFunc, aLower, anUpper, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_TRUE(aResult.Solution.has_value());
  EXPECT_TRUE(aResult.Value.has_value());
}

TEST(MathOpt_PSOTest, StagnationIsIndependentOfObjectiveScale)
{
  struct ScaledSphere
  {
    double Scale;

    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      theValue = Scale * (theX.At(0) * theX.At(0) + theX.At(1) * theX.At(1));
      return true;
    }
  };

  MathUtils_Vector   aLower(size_t{2}, -5.0), anUpper(size_t{2}, 5.0);
  MathOpt::PSOConfig aConfig(30, 200, 1.e-10);
  aConfig.PolishBudgetPerDim = 0;
  ScaledSphere                aReference{1.0};
  const MathOpt::VectorResult aResult = MathOpt::PSO(aReference, aLower, anUpper, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  for (const int anExponent : {-80, 80})
  {
    ScaledSphere                aScaled{std::ldexp(1.0, anExponent)};
    const MathOpt::VectorResult aScaledResult = MathOpt::PSO(aScaled, aLower, anUpper, aConfig);
    ASSERT_TRUE(aScaledResult.IsDone());
    EXPECT_EQ(aScaledResult.NbIterations, aResult.NbIterations);
    EXPECT_DOUBLE_EQ(aScaledResult.Solution->At(0), aResult.Solution->At(0));
    EXPECT_DOUBLE_EQ(aScaledResult.Solution->At(1), aResult.Solution->At(1));
  }
}

TEST(MathOpt_PSOTest, StrictDomainPreservesEvaluationFailure)
{
  PartiallyDefinedFunc aFunc;
  MathUtils_Vector     aLower(size_t{1}, -1.0), anUpper(size_t{1}, 1.0);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(MathUtils_Vector(size_t{1}, 0.25)));
  aSeeds.Append(MathOpt::PSOSeedParticle(MathUtils_Vector(size_t{1}, -0.25)));
  MathOpt::PSOConfig aConfig(2);
  aConfig.IsFilledFromSeeds           = true;
  aConfig.AllowPartialDomain          = false;
  const MathOpt::VectorResult aResult = MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds);
  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
  ASSERT_TRUE(aResult.Value);
  EXPECT_DOUBLE_EQ(*aResult.Value, 0.0);
  EXPECT_EQ(aResult.NbIterations, 0u);
}

TEST(MathOpt_PSOTest, ObjectiveOffsetDoesNotCausePrematureStagnation)
{
  struct OffsetBooth
  {
    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      const double a = theX.At(0) + 2.0 * theX.At(1) - 7.0;
      const double b = 2.0 * theX.At(0) + theX.At(1) - 5.0;
      theValue       = 1.e8 + a * a + b * b;
      return true;
    }
  } aFunc;

  MathUtils_Vector   aLower(size_t{2}, -5.0), anUpper(size_t{2}, 5.0);
  MathOpt::PSOConfig aConfig(40, 200, 1.e-8);
  aConfig.PolishBudgetPerDim          = 0;
  const MathOpt::VectorResult aResult = MathOpt::PSO(aFunc, aLower, anUpper, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 1.e-3);
}

namespace
{
//! |x - 0.5| rounded down to steps of 0.25: many grid points with same value.
struct StepFunc
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = std::floor(std::abs(theX.At(0) - 0.5) * 4.0) * 0.25;
    return true;
  }
};

//! x^2 which cannot be evaluated for x < 0. Counts evaluations.
struct HalfDomainFunc
{
  size_t NbEvaluations = 0;

  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    ++NbEvaluations;
    theF = theX.At(0) * theX.At(0);
    return theX.At(0) >= 0.0;
  }
};
} // namespace

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeds_EqualValues_KeepFirstMetPoints)
{
  StepFunc               aFunc;
  const MathUtils_Vector aLower(size_t{1}, 0.0), anUpper(size_t{1}, 1.0), aStep(size_t{1}, 0.125);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  const std::optional<size_t>                        aNbEvaluations =
    MathOpt::PSOGridSeeds(aFunc, aLower, anUpper, aStep, 2, aSeeds);
  ASSERT_TRUE(aNbEvaluations.has_value());

  EXPECT_EQ(*aNbEvaluations, 9u);
  ASSERT_EQ(aSeeds.Size(), 2);
  // Values on grid: 0.5 0.25 0.25 0 0 0 0.25 0.25 0.5. First two of equal smallest values are kept.
  EXPECT_EQ(aSeeds.Value(0).Position.At(0), 0.375);
  EXPECT_EQ(aSeeds.Value(1).Position.At(0), 0.5);
  EXPECT_EQ(*aSeeds.Value(0).Value, 0.0);
  EXPECT_EQ(*aSeeds.Value(1).Value, 0.0);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeds_FailuresAndSmallGrid_ReturnFewerSeeds)
{
  HalfDomainFunc         aFunc;
  const MathUtils_Vector aLower(size_t{1}, -1.0), anUpper(size_t{1}, 1.0), aStep(size_t{1}, 0.5);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  ASSERT_TRUE(MathOpt::PSOGridSeeds(aFunc, aLower, anUpper, aStep, 10, aSeeds));

  EXPECT_EQ(aFunc.NbEvaluations, 5u);
  ASSERT_EQ(aSeeds.Size(), 3);
  for (const MathOpt::PSOSeedParticle& aSeed : aSeeds)
  {
    EXPECT_GE(aSeed.Position.At(0), 0.0);
  }
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeds_StepNotPositive_ReturnsNothing)
{
  MathTest::Sphere       aFunc;
  const MathUtils_Vector aLower(size_t{2}, 1.0e+6), anUpper(size_t{2}, 2.0e+6);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  for (const double aStepValue : {0.0, -1.0})
  {
    const MathUtils_Vector aStep(size_t{2}, aStepValue);
    EXPECT_FALSE(MathOpt::PSOGridSeeds(aFunc, aLower, anUpper, aStep, 4, aSeeds).has_value());
  }
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeds_InfiniteValue_IsSkipped)
{
  // f = log(x) is -infinity at 0.
  struct LogarithmFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      theF = std::log(theX.At(0));
      return true;
    }
  } aFunc;

  const MathUtils_Vector aLower(size_t{1}, 0.0), anUpper(size_t{1}, 1.0), aStep(size_t{1}, 0.5);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;

  ASSERT_TRUE(MathOpt::PSOGridSeeds(aFunc, aLower, anUpper, aStep, 4, aSeeds));
  EXPECT_EQ(aSeeds.Size(), 2);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeds_UnusableInput_ReturnsFalse)
{
  MathTest::Sphere       aFunc;
  const MathUtils_Vector aLower(size_t{2}, 0.0), anUpper(size_t{2}, 1.0), aShort(size_t{1}, 0.1);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  EXPECT_FALSE(MathOpt::PSOGridSeeds(aFunc, aLower, anUpper, aShort, 4, aSeeds));
  EXPECT_FALSE(MathOpt::PSOGridSeeds(aFunc, aLower, anUpper, aLower, 0, aSeeds));
}

//==================================================================================================

TEST(MathOpt_PSOTest, TrustedSeedValues_AreNotEvaluatedAgain)
{
  MathTest::Sphere       aFunc;
  const MathUtils_Vector aLower(size_t{2}, -1.0), anUpper(size_t{2}, 1.0), aStep(size_t{2}, 0.5);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  ASSERT_TRUE(MathOpt::PSOGridSeeds(aFunc, aLower, anUpper, aStep, 8, aSeeds));
  ASSERT_EQ(aSeeds.Size(), 8);

  MathOpt::PSOConfig aConfig(8, 1);
  aConfig.PolishBudgetPerDim = 0;

  MathOpt::PSOStats aStats;
  const auto        aPlain   = MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds, &aStats);
  const size_t      aNbPlain = aStats.NbFunctionEvals;
  aConfig.TrustSeedValues    = true;
  const auto aTrusted        = MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds, &aStats);

  ASSERT_TRUE(aPlain.Value.has_value());
  ASSERT_TRUE(aTrusted.Value.has_value());
  EXPECT_EQ(*aPlain.Value, *aTrusted.Value);
  EXPECT_EQ(aStats.NbFunctionEvals + 8, aNbPlain);
}

//==================================================================================================

TEST(MathOpt_PSOTest, ZeroInitialVelocity_SingleParticleStaysAtSeed)
{
  HalfDomainFunc         aFunc;
  const MathUtils_Vector aLower(size_t{1}, 0.0), anUpper(size_t{1}, 1.0);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(MathUtils_Vector(size_t{1}, 0.5)));

  MathOpt::PSOConfig aConfig(1, 20);
  aConfig.IsFilledFromSeeds    = true;
  aConfig.PolishBudgetPerDim   = 0;
  aConfig.InitialVelocityScale = MathUtils_Vector(size_t{1}, 0.0);

  MathOpt::PSOStats aStats;
  const auto        aResult = MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds, &aStats);
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_EQ(*aResult.Value, 0.25);
  // Particle does not move: its seed position is evaluated once.
  EXPECT_EQ(aFunc.NbEvaluations, 1u);
  EXPECT_EQ(aStats.NbFunctionEvals, 1u);
  EXPECT_EQ(aResult.Solution->At(0), 0.5);
}

//==================================================================================================

TEST(MathOpt_PSOTest, ZeroInitialVelocity_TrustedSeedIsNeverEvaluated)
{
  HalfDomainFunc         aFunc;
  const MathUtils_Vector aLower(size_t{1}, 0.0), anUpper(size_t{1}, 1.0);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(MathUtils_Vector(size_t{1}, 0.5), 5.0));

  MathOpt::PSOConfig aConfig(1, 20);
  aConfig.IsFilledFromSeeds    = true;
  aConfig.TrustSeedValues      = true;
  aConfig.PolishBudgetPerDim   = 0;
  aConfig.InitialVelocityScale = MathUtils_Vector(size_t{1}, 0.0);

  const auto aResult = MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds);
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_EQ(*aResult.Value, 5.0);
  EXPECT_EQ(aFunc.NbEvaluations, 0u);
}

//==================================================================================================

TEST(MathOpt_PSOTest, ZeroInitialVelocity_ClampedSeedIsEvaluatedAtTheBound)
{
  HalfDomainFunc         aFunc;
  const MathUtils_Vector aLower(size_t{1}, 0.0), anUpper(size_t{1}, 1.0);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  // Seed is outside of bounds, so its stored value must not be used at bound.
  aSeeds.Append(MathOpt::PSOSeedParticle(MathUtils_Vector(size_t{1}, 3.0), -100.0));

  MathOpt::PSOConfig aConfig(1, 20);
  aConfig.IsFilledFromSeeds    = true;
  aConfig.PolishBudgetPerDim   = 0;
  aConfig.InitialVelocityScale = MathUtils_Vector(size_t{1}, 0.0);

  double aBoundValue = 0.0;
  ASSERT_TRUE(aFunc.Value(anUpper, aBoundValue));
  aFunc.NbEvaluations = 0;

  const auto aResult = MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds);
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_EQ(*aResult.Value, aBoundValue);
  EXPECT_EQ(aResult.Solution->At(0), 1.0);
  EXPECT_EQ(aFunc.NbEvaluations, 1u);
}

//==================================================================================================

TEST(MathOpt_PSOTest, InitialVelocityScale_UnusableValues_ReturnInvalidInput)
{
  MathTest::Sphere       aFunc;
  const MathUtils_Vector aLower(size_t{2}, -1.0), anUpper(size_t{2}, 1.0);
  MathOpt::PSOConfig     aConfig;
  aConfig.InitialVelocityScale = MathUtils_Vector(size_t{1}, 0.1);
  EXPECT_EQ(MathOpt::PSO(aFunc, aLower, anUpper, aConfig).Status, MathUtils::Status::InvalidInput);
  MathOpt::PSOConfig aNegative;
  aNegative.InitialVelocityScale = MathUtils_Vector(size_t{2}, -0.1);
  EXPECT_EQ(MathOpt::PSO(aFunc, aLower, anUpper, aNegative).Status,
            MathUtils::Status::InvalidInput);
}

namespace
{
struct MultiModal
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    theF             = -std::cos(aX0) * std::cos(aX1)
           * std::exp(-((aX0 - M_PI) * (aX0 - M_PI) + (aX1 - M_PI) * (aX1 - M_PI)));
    return true;
  }
};

//! Minimizes by a swarm seeded with best points of a regular grid.
template <typename Function>
MathOpt::VectorResult gridSeededPSO(Function&               theFunc,
                                    const MathUtils_Vector& theLower,
                                    const MathUtils_Vector& theUpper,
                                    double                  theStep,
                                    size_t                  theNbParticles,
                                    uint32_t                theNbIterations = 100)
{
  const MathUtils_Vector                             aSteps(theLower.Size(), theStep);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  EXPECT_TRUE(MathOpt::PSOGridSeeds(theFunc, theLower, theUpper, aSteps, theNbParticles, aSeeds));
  MathOpt::PSOConfig aConfig(theNbParticles, theNbIterations);
  return MathOpt::PSO(theFunc, theLower, theUpper, aConfig, &aSeeds);
}
} // namespace

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_Quadratic2D)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.1, 20, 50);

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_Quadratic1D)
{
  MathTest::Shifted1D aFunc;
  MathUtils_Vector    aLower(size_t{1});
  aLower.ChangeAt(0) = 0.0;
  MathUtils_Vector anUpper(size_t{1});
  anUpper.ChangeAt(0) = 6.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.1, 15, 30);

  expectMinimum(aResult, {3.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_Paraboloid3D)
{
  MathTest::Paraboloid3D aFunc;
  MathUtils_Vector       aLower(size_t{3});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -2.0;
  aLower.ChangeAt(2) = -2.0;
  MathUtils_Vector anUpper(size_t{3});
  anUpper.ChangeAt(0) = 2.0;
  anUpper.ChangeAt(1) = 2.0;
  anUpper.ChangeAt(2) = 2.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.1, 25, 40);

  expectMinimum(aResult, {0.0, 0.0, 0.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_FewParticles)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.2, 5, 20);

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_ManyParticles)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.2, 50, 30);

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_FewIterations)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.1, 20, 5);

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::MaxIterations);

  const MathOpt::VectorResult aLonger = gridSeededPSO(aFunc, aLower, anUpper, 0.1, 20, 100);
  expectMinimum(aLonger, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_Rosenbrock)
{
  MathTest::Rosenbrock aFunc;
  MathUtils_Vector     aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 2.0;
  anUpper.ChangeAt(1) = 3.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.1, 40, 100);

  expectMinimum(aResult, {1.0, 1.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_MultiModal)
{
  MultiModal       aFunc;
  MathUtils_Vector aLower(size_t{2});
  aLower.ChangeAt(0) = 0.0;
  aLower.ChangeAt(1) = 0.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 2.0 * M_PI;
  anUpper.ChangeAt(1) = 2.0 * M_PI;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.2, 30, 50);

  // Number of iterations until convergence depends on rounding.
  EXPECT_TRUE(aResult.Status == MathUtils::Status::OK
              || aResult.Status == MathUtils::Status::MaxIterations);
  expectMinimum(aResult, {M_PI, M_PI}, -1.0, aResult.Status);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_LargeSteps)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.5, 15, 20);

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_SmallSteps)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.05, 15, 20);

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, RandomSwarm_StaysInsideBox)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;

  const MathOpt::VectorResult aResult =
    MathOpt::PSO(aFunc, aLower, anUpper, MathOpt::PSOConfig(20, 30));

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_SmallSearchSpace)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = 0.8;
  aLower.ChangeAt(1) = 1.8;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 1.2;
  anUpper.ChangeAt(1) = 2.2;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.05, 10, 20);

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_AsymmetricBounds)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -5.0;
  aLower.ChangeAt(1) = 1.5;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 2.0;
  anUpper.ChangeAt(1) = 10.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.2, 25, 40);

  expectMinimum(aResult, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_MinimalSettings)
{
  MathTest::Shifted1D aFunc;
  MathUtils_Vector    aLower(size_t{1});
  aLower.ChangeAt(0) = 0.0;
  MathUtils_Vector anUpper(size_t{1});
  anUpper.ChangeAt(0) = 6.0;

  const MathOpt::VectorResult aResult = gridSeededPSO(aFunc, aLower, anUpper, 0.5, 3, 3);

  expectMinimum(aResult, {3.0}, 0.0, MathUtils::Status::MaxIterations);
}

//==================================================================================================

TEST(MathOpt_PSOTest, GridSeeded_RepeatedSolves_GiveSameResult)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = -2.0;
  aLower.ChangeAt(1) = -1.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;

  const MathOpt::VectorResult aFirst  = gridSeededPSO(aFunc, aLower, anUpper, 0.1, 15, 20);
  const MathOpt::VectorResult aSecond = gridSeededPSO(aFunc, aLower, anUpper, 0.1, 15, 20);

  expectMinimum(aFirst, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
  expectMinimum(aSecond, {1.0, 2.0}, 0.0, MathUtils::Status::OK);
  EXPECT_EQ(*aFirst.Value, *aSecond.Value);
}

//==================================================================================================

TEST(MathOpt_PSOTest, SeededParticle_MotionInOneCoordinate_ValueMatchesPosition)
{
  MathTest::Shifted2D    aFunc;
  const MathUtils_Vector aLower(size_t{2}, -4.0), anUpper(size_t{2}, 4.0);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  aSeeds.Append(MathOpt::PSOSeedParticle(MathUtils_Vector(size_t{2}, 0.0)));

  for (size_t anAxis = 0; anAxis < 2; ++anAxis)
  {
    SCOPED_TRACE(anAxis);
    MathOpt::PSOConfig aConfig(1, 1);
    aConfig.IsFilledFromSeeds  = true;
    aConfig.PolishBudgetPerDim = 0;
    MathUtils_Vector aScale(size_t{2}, 0.0);
    aScale.ChangeAt(anAxis)      = 0.1;
    aConfig.InitialVelocityScale = aScale;

    MathOpt::PSOStats           aStats;
    const MathOpt::VectorResult aResult =
      MathOpt::PSO(aFunc, aLower, anUpper, aConfig, &aSeeds, &aStats);

    ASSERT_TRUE(aResult.Solution.has_value());
    EXPECT_GT(aStats.NbFunctionEvals, 0u);
    EXPECT_LE(*aResult.Value, 5.0);
    EXPECT_EQ(aResult.Solution->At(1 - anAxis), 0.0);
    double anExpected = 0.0;
    aFunc.Value(*aResult.Solution, anExpected);
    EXPECT_EQ(*aResult.Value, anExpected);
  }
}

//==================================================================================================

TEST(MathOpt_PSOTest, AllEvaluationsFail_NoSeedAndNoValue)
{
  RejectAllFunc          aFunc;
  const MathUtils_Vector aLower(size_t{2}, -1.0), anUpper(size_t{2}, 1.0), aStep(size_t{2}, 1.0);
  NCollection_DynamicArray<MathOpt::PSOSeedParticle> aSeeds;
  MathOpt::PSOGridSeeds(aFunc, aLower, anUpper, aStep, 4, aSeeds);
  EXPECT_EQ(aSeeds.Size(), 0);

  const MathOpt::VectorResult aResult =
    MathOpt::PSO(aFunc, aLower, anUpper, MathOpt::PSOConfig(4, 1), &aSeeds);

  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
  EXPECT_FALSE(aResult.Value.has_value());
}

//==================================================================================================

TEST(MathOpt_PSOTest, PolishCoordinateWise_FailedTrialKeepsTheBestPoint)
{
  // f = x, defined for x >= 0.
  struct HalfLineFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      theF = theX.At(0);
      return theF >= 0.0;
    }
  } aFunc;

  MathUtils_Vector aPosition(size_t{1}, 0.9);
  double           aValue         = 0.9;
  size_t           aNbEvaluations = 0;
  MathOpt::PolishCoordinateWise(aFunc,
                                aPosition,
                                aValue,
                                MathUtils_Vector(size_t{1}, -1.0),
                                MathUtils_Vector(size_t{1}, 1.0),
                                1.0e-8,
                                50,
                                aNbEvaluations);

  // First trial is better, second one is outside of domain and fails.
  EXPECT_LT(aValue, 0.2);
  EXPECT_EQ(aPosition.At(0), aValue);
  EXPECT_EQ(aNbEvaluations, 2u);
}

TEST(MathOpt_PSOTest, TargetMetByTheStartingParticles_EvaluatesThemOnly)
{
  struct Function
  {
    size_t NbCalls = 0; //!< Number of evaluations

    bool Value(const MathUtils_Vector& theX, double& theValue)
    {
      ++NbCalls;
      theValue = theX.At(0) * theX.At(0);
      return true;
    }
  } aFunction;

  MathOpt::PSOConfig aConfig;
  aConfig.TargetValue = 1.0e30;
  const MathUtils_Vector        aLower(size_t{1}, -1.0), anUpper(size_t{1}, 1.0);
  const MathUtils::VectorResult aResult = MathOpt::PSO(aFunction, aLower, anUpper, aConfig);
  EXPECT_TRUE(aResult.IsDone());
  // No iteration is made; other evaluations belong to final polishing.
  EXPECT_EQ(aResult.NbIterations, 0u);
  EXPECT_LT(aFunction.NbCalls, 2 * aConfig.NbParticles);
}
