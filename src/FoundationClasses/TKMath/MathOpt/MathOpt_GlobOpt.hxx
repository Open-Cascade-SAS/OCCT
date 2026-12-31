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

#ifndef _MathOpt_GlobOpt_HeaderFile
#define _MathOpt_GlobOpt_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Random.hxx>
#include <MathOpt_PSO.hxx>
#include <MathOpt_Powell.hxx>
#include <MathUtils_Core.hxx>
#include <MathOpt_Utils.hxx>

#include <NCollection_LinearVector.hxx>

#include <algorithm>
#include <cmath>
#include <optional>

namespace MathOpt
{
using MathUtils::Config;
using MathUtils::Status;
using MathUtils::VectorResult;

//! Global optimization strategy selection.
enum class GlobalStrategy
{
  PSO,                  //!< Particle Swarm Optimization only
  MultiStart,           //!< Multiple local optimizations from random starts
  PSOHybrid,            //!< PSO followed by local refinement
  DifferentialEvolution //!< Differential Evolution algorithm
};

//! Configuration for global optimization.
//! Only MaxIterations and Tolerance of common settings are read.
struct GlobalConfig : Config
{
  GlobalStrategy Strategy           = GlobalStrategy::PSOHybrid; //!< Algorithm to use
  size_t         NbPopulation       = 40;                        //!< Population/swarm size
  size_t         NbStarts           = 10;  //!< Number of random starts (for MultiStart)
  double         MutationScale      = 0.8; //!< Mutation scale (for DE)
  double         CrossoverProb      = 0.9; //!< Crossover probability (for DE)
  uint32_t       Seed               = 6;   //!< Random seed
  uint32_t       PolishBudgetPerDim = 50;  //!< Max polishing evals per dimension (0 = no polishing)

  //! Default constructor.
  GlobalConfig()
      : Config(1.0e-8, 200)
  {
  }

  //! Constructor with strategy.
  GlobalConfig(GlobalStrategy theStrategy, uint32_t theMaxIter = 200)
      : Config(1.0e-8, theMaxIter),
        Strategy(theStrategy)
  {
  }
};

namespace Utils
{
//! Converts settings of GlobalMinimum() to swarm settings.
inline PSOConfig SwarmConfig(const GlobalConfig& theConfig,
                             uint32_t            theMaxIterations,
                             double              theTolerance)
{
  PSOConfig aConfig;
  aConfig.NbParticles        = theConfig.NbPopulation;
  aConfig.MaxIterations      = theMaxIterations;
  aConfig.Tolerance          = theTolerance;
  aConfig.Seed               = theConfig.Seed;
  aConfig.PolishBudgetPerDim = theConfig.PolishBudgetPerDim;
  return aConfig;
}
} // namespace Utils

//! Differential Evolution (DE/rand/1) in a box. It stops when all member values are within
//! GlobalConfig::Tolerance (absolute, units of function) of best one.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc function to minimize
//! @param theLowerBounds lower bounds
//! @param theUpperBounds upper bounds
//! @param theConfig optimization configuration
//! @return result containing best solution found
template <typename Function>
VectorResult DifferentialEvolution(Function&               theFunc,
                                   const MathUtils_Vector& theLowerBounds,
                                   const MathUtils_Vector& theUpperBounds,
                                   const GlobalConfig&     theConfig = GlobalConfig())
{
  VectorResult aResult;

  const size_t aNbDims = theLowerBounds.Size();

  if (!theConfig.IsValid() || !Utils::IsValidBounds(theLowerBounds, theUpperBounds)
      || !std::isfinite(theConfig.MutationScale) || theConfig.MutationScale < 0.0
      || !std::isfinite(theConfig.CrossoverProb) || theConfig.CrossoverProb < 0.0
      || theConfig.CrossoverProb > 1.0)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  const size_t aNbPop = theConfig.NbPopulation;
  if (aNbPop < 4)
  {
    // DE requires at least 4 population members for mutation (3 distinct + target)
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  const double                     aMutScale  = theConfig.MutationScale;
  const double                     aCrossProb = theConfig.CrossoverProb;
  Utils::CheckedFunction<Function> aCheckedFunc(theFunc);

  MathUtils::RandomGenerator aRNG(theConfig.Seed);

  const size_t aPopulationSize = aNbPop * aNbDims;
  if (aPopulationSize / aNbDims != aNbPop)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  // Candidate vectors are non-owning row views of this contiguous population.
  NCollection_LinearVector<double>                aPopulation(aPopulationSize, 0.0);
  NCollection_LinearVector<std::optional<double>> aFitness(aNbPop, std::nullopt);

  // Initialize population
  for (size_t aMemberIdx = 0; aMemberIdx < aNbPop; ++aMemberIdx)
  {
    MathUtils_Vector aMember = Utils::RowView(aPopulation, aMemberIdx, aNbDims);
    for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
    {
      const double aRandVal = aRNG.NextReal();
      aMember.ChangeAt(aDimIdx) =
        theLowerBounds.At(aDimIdx)
        + aRandVal * (theUpperBounds.At(aDimIdx) - theLowerBounds.At(aDimIdx));
    }

    double aFitVal = 0.0;
    if (aCheckedFunc.Value(aMember, aFitVal))
    {
      aFitness.ChangeValue(aMemberIdx) = aFitVal;
    }
  }

  std::optional<size_t> aBestIdx;
  std::optional<double> aBestValue;
  for (size_t aMemberIdx = 0; aMemberIdx < aNbPop; ++aMemberIdx)
  {
    const std::optional<double>& aMemberFitness = aFitness.Value(aMemberIdx);
    if (aMemberFitness.has_value() && (!aBestValue || *aMemberFitness < *aBestValue))
    {
      aBestValue = *aMemberFitness;
      aBestIdx   = aMemberIdx;
    }
  }
  if (!aBestIdx)
  {
    aResult.Status = aCheckedFunc.FailureStatus() != Status::OK ? aCheckedFunc.FailureStatus()
                                                                : Status::NumericalError;
    return aResult;
  }

  MathUtils_Vector aTrial(aNbDims);

  bool hasConverged = false;
  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    aResult.NbIterations = anIter + 1;

    for (size_t aMemberIdx = 0; aMemberIdx < aNbPop; ++aMemberIdx)
    {
      // Select 3 distinct random indices different from current member
      size_t anIdxA, anIdxB, anIdxC;
      do
      {
        anIdxA = static_cast<size_t>(aRNG.NextReal() * aNbPop);
      } while (anIdxA == aMemberIdx);
      do
      {
        anIdxB = static_cast<size_t>(aRNG.NextReal() * aNbPop);
      } while (anIdxB == aMemberIdx || anIdxB == anIdxA);
      do
      {
        anIdxC = static_cast<size_t>(aRNG.NextReal() * aNbPop);
      } while (anIdxC == aMemberIdx || anIdxC == anIdxA || anIdxC == anIdxB);

      // Mutation and crossover
      const size_t     aJRand   = static_cast<size_t>(aRNG.NextReal() * aNbDims);
      MathUtils_Vector aMember  = Utils::RowView(aPopulation, aMemberIdx, aNbDims);
      MathUtils_Vector aMemberA = Utils::RowView(aPopulation, anIdxA, aNbDims);
      MathUtils_Vector aMemberB = Utils::RowView(aPopulation, anIdxB, aNbDims);
      MathUtils_Vector aMemberC = Utils::RowView(aPopulation, anIdxC, aNbDims);

      for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
      {
        if (aRNG.NextReal() < aCrossProb || aDimIdx == aJRand)
        {
          // Mutation: DE/rand/1
          const double aMutVal =
            aMemberA.At(aDimIdx) + aMutScale * (aMemberB.At(aDimIdx) - aMemberC.At(aDimIdx));
          // Clamp to bounds
          aTrial.ChangeAt(aDimIdx) =
            MathUtils::Clamp(aMutVal, theLowerBounds.At(aDimIdx), theUpperBounds.At(aDimIdx));
        }
        else
        {
          aTrial.ChangeAt(aDimIdx) = aMember.At(aDimIdx);
        }
      }

      // Selection
      double     aTrialFitness = 0.0;
      const bool isTrialValid  = aCheckedFunc.Value(aTrial, aTrialFitness);

      if (isTrialValid
          && (!aFitness.Value(aMemberIdx) || aTrialFitness <= *aFitness.Value(aMemberIdx)))
      {
        aMember                          = aTrial;
        aFitness.ChangeValue(aMemberIdx) = aTrialFitness;

        if (aTrialFitness < *aBestValue)
        {
          aBestValue = aTrialFitness;
          aBestIdx   = aMemberIdx;
        }
      }
    }

    // Check convergence
    double aMaxDiff = 0.0;
    size_t aNbValid = 0;
    for (size_t aMemberIdx = 0; aMemberIdx < aNbPop; ++aMemberIdx)
    {
      if (aFitness.Value(aMemberIdx))
      {
        ++aNbValid;
        aMaxDiff = std::max(aMaxDiff, std::abs(*aFitness.Value(aMemberIdx) - *aBestValue));
      }
    }

    if (aNbValid == aNbPop && aMaxDiff <= theConfig.Tolerance)
    {
      hasConverged = true;
      break;
    }
  }

  // Polish the best solution using coordinate-wise Brent's method
  MathUtils_Vector aBestMember    = Utils::RowView(aPopulation, *aBestIdx, aNbDims);
  MathUtils_Vector aPolished      = aBestMember;
  double           aPolishedValue = *aBestValue;
  if (theConfig.PolishBudgetPerDim > 0)
  {
    size_t aPolishEvals = 0;
    PolishCoordinateWise(aCheckedFunc,
                         aPolished,
                         aPolishedValue,
                         theLowerBounds,
                         theUpperBounds,
                         theConfig.Tolerance,
                         theConfig.PolishBudgetPerDim * aNbDims,
                         aPolishEvals);
  }

  aResult.Status   = hasConverged ? Status::OK : Status::MaxIterations;
  aResult.Solution = aPolished;
  aResult.Value    = aPolishedValue;
  return aResult;
}

//! Runs Powell() from random starts. Result has status of best run and total number of iterations.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc function to minimize
//! @param theLowerBounds lower bounds
//! @param theUpperBounds upper bounds
//! @param theConfig optimization configuration
//! @return result containing best solution found
template <typename Function>
VectorResult MultiStart(Function&               theFunc,
                        const MathUtils_Vector& theLowerBounds,
                        const MathUtils_Vector& theUpperBounds,
                        const GlobalConfig&     theConfig = GlobalConfig())
{
  VectorResult aResult;

  const size_t aNbDims = theLowerBounds.Size();

  if (!theConfig.IsValid() || !Utils::IsValidBounds(theLowerBounds, theUpperBounds)
      || theConfig.NbStarts == 0)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  MathUtils::RandomGenerator                               aRNG(theConfig.Seed);
  Utils::CheckedFunction<Function>                         aCheckedFunc(theFunc);
  Utils::BoundedFunction<Utils::CheckedFunction<Function>> aBoundedFunc(aCheckedFunc,
                                                                        theLowerBounds,
                                                                        theUpperBounds);

  // Best point found, with status of run which found it.
  struct Candidate
  {
    MathUtils_Vector Point;
    double           Value;
    Status           RunStatus;
  };

  std::optional<Candidate> aBest;

  // Iteration limit is divided between starts, but each has at least 10 iterations.
  const uint32_t aNbStartIterations =
    static_cast<uint32_t>(theConfig.MaxIterations / theConfig.NbStarts);
  const PowellConfig aPowellConfig(theConfig.Tolerance, std::max(uint32_t{10}, aNbStartIterations));

  MathUtils_Vector aStart(aNbDims);
  for (size_t aStartIdx = 0; aStartIdx < theConfig.NbStarts; ++aStartIdx)
  {
    // Random starting point within bounds
    for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
    {
      const double aRandVal = aRNG.NextReal();
      aStart.ChangeAt(aDimIdx) =
        theLowerBounds.At(aDimIdx)
        + aRandVal * (theUpperBounds.At(aDimIdx) - theLowerBounds.At(aDimIdx));
    }

    // Run local optimization from this starting point
    VectorResult aLocalResult = Powell(aBoundedFunc, aStart, aPowellConfig);
    aResult.NbIterations += aLocalResult.NbIterations;

    if (aLocalResult.Solution && aLocalResult.Value
        && (!aBest || *aLocalResult.Value < aBest->Value))
    {
      // Powell's internal coordinates are unconstrained; map its result back to the box.
      MathUtils_Vector& aSol = *aLocalResult.Solution;
      aBoundedFunc.Restrict(aSol);
      aBest = Candidate{aSol, *aLocalResult.Value, aLocalResult.Status};
    }
  }

  if (!aBest)
  {
    aResult.Status = aCheckedFunc.FailureStatus() != Status::OK ? aCheckedFunc.FailureStatus()
                                                                : Status::NumericalError;
    return aResult;
  }

  aResult.Status   = aBest->RunStatus;
  aResult.Solution = aBest->Point;
  aResult.Value    = aBest->Value;
  return aResult;
}

//! Global minimization in a box. PSO arguments are read only by PSO strategies.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc function to minimize
//! @param theLowerBounds lower bounds for each variable
//! @param theUpperBounds upper bounds for each variable
//! @param theConfig solver configuration
//! @param thePSOConfig optional PSO-specific configuration (overrides auto-generated)
//! @param theSeeds optional seed particles for PSO initialization
//! @param theStats optional PSO statistics output
//! @return result containing best solution found
template <typename Function>
VectorResult GlobalMinimum(Function&               theFunc,
                           const MathUtils_Vector& theLowerBounds,
                           const MathUtils_Vector& theUpperBounds,
                           const GlobalConfig&     theConfig    = GlobalConfig(),
                           const PSOConfig*        thePSOConfig = nullptr,
                           const NCollection_DynamicArray<PSOSeedParticle>* theSeeds = nullptr,
                           PSOStats*                                        theStats = nullptr)
{
  if (!theConfig.IsValid() || !Utils::IsValidBounds(theLowerBounds, theUpperBounds))
  {
    VectorResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  switch (theConfig.Strategy)
  {
    case GlobalStrategy::PSO: {
      const PSOConfig aPSOConfig =
        thePSOConfig != nullptr
          ? *thePSOConfig
          : Utils::SwarmConfig(theConfig, theConfig.MaxIterations, theConfig.Tolerance);
      return PSO(theFunc, theLowerBounds, theUpperBounds, aPSOConfig, theSeeds, theStats);
    }

    case GlobalStrategy::MultiStart:
      return MultiStart(theFunc, theLowerBounds, theUpperBounds, theConfig);

    case GlobalStrategy::PSOHybrid: {
      // Default swarm uses half of iterations and a ten times larger tolerance. Powell() refines
      // its best point.
      const PSOConfig aPSOConfig =
        thePSOConfig != nullptr
          ? *thePSOConfig
          : Utils::SwarmConfig(theConfig,
                               std::max(uint32_t{1}, theConfig.MaxIterations / 2),
                               theConfig.Tolerance * 10.0);

      VectorResult aPSOResult =
        PSO(theFunc, theLowerBounds, theUpperBounds, aPSOConfig, theSeeds, theStats);

      if (!aPSOResult.Solution.has_value() || !aPSOResult.Value.has_value())
      {
        return aPSOResult;
      }

      // Local refinement using Powell (gradient-free)
      const PowellConfig aPowellConfig(theConfig.Tolerance,
                                       std::max(uint32_t{1}, theConfig.MaxIterations / 2));

      Utils::BoundedFunction<Function> aBoundedFunc(theFunc, theLowerBounds, theUpperBounds);
      VectorResult aLocalResult = Powell(aBoundedFunc, *aPSOResult.Solution, aPowellConfig);

      // Refined point is used also if refinement has not converged.
      aPSOResult.NbIterations += aLocalResult.NbIterations;
      if (aLocalResult.Solution && aLocalResult.Value)
      {
        if (*aLocalResult.Value < *aPSOResult.Value)
        {
          MathUtils_Vector aSol = *aLocalResult.Solution;
          aBoundedFunc.Restrict(aSol);
          aPSOResult.Solution = aSol;
          aPSOResult.Value    = *aLocalResult.Value;
        }
        if (aLocalResult.IsDone())
        {
          aPSOResult.Status = Status::OK;
        }
      }

      return aPSOResult;
    }

    case GlobalStrategy::DifferentialEvolution:
      return DifferentialEvolution(theFunc, theLowerBounds, theUpperBounds, theConfig);

    default:
      VectorResult aResult;
      aResult.Status = Status::InvalidInput;
      return aResult;
  }
}

} // namespace MathOpt

#endif // _MathOpt_GlobOpt_HeaderFile
