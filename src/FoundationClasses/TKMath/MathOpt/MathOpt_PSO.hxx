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

#ifndef _MathOpt_PSO_HeaderFile
#define _MathOpt_PSO_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_Random.hxx>
#include <MathOpt_Brent.hxx>
#include <MathOpt_Utils.hxx>

#include <NCollection_DynamicArray.hxx>
#include <NCollection_LinearVector.hxx>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

namespace MathOpt
{
using MathUtils::Config;
using MathUtils::ScalarResult;
using MathUtils::Status;
using MathUtils::VectorResult;

namespace Utils
{
//! Velocity factor of a particle which hits a bound: it turns back with half speed.
inline constexpr double THE_PSO_BOUNCE_FACTOR = -0.5;
} // namespace Utils

//! Boundary handling mode for particles leaving the search space.
enum class PSOBoundaryMode
{
  Clamp,   //!< Clamp to bound, reverse velocity with -0.5 damping (default)
  Reflect, //!< Reflect coordinate, damp velocity by -0.5
  Wrap     //!< Periodic wrap into bounds
};

//! Seed particle for PSO initialization.
struct PSOSeedParticle
{
  MathUtils_Vector      Position; //!< Initial position (will be clamped to bounds)
  std::optional<double> Value;    //!< Value at Position, used with PSOConfig::TrustSeedValues
  std::optional<MathUtils_Vector>
    Velocity; //!< Initial velocity (nullopt = generate bounded random)

  explicit PSOSeedParticle(MathUtils_Vector thePos)
      : Position(std::move(thePos))
  {
  }

  PSOSeedParticle(MathUtils_Vector thePos, const double theValue)
      : Position(std::move(thePos)),
        Value(theValue)
  {
  }
};

//! Statistics collected during PSO execution.
struct PSOStats
{
  size_t                NbFunctionEvals       = 0; //!< Total function evaluations
  uint32_t              NbIterations          = 0; //!< Iterations performed
  size_t                NbBoundaryCorrections = 0; //!< Boundary corrections applied
  uint32_t              NbStagnationEvents    = 0; //!< Times stagnation was detected
  uint32_t              NbRestarts            = 0; //!< Restarts performed
  std::optional<double> InitialBest;               //!< Best value after initialization
  std::optional<double> FinalBest;                 //!< Best value at termination
};

//! Configuration for Particle Swarm Optimization.
//! Only MaxIterations and Tolerance of common settings are read; Tolerance limits improvement
//! relative to spread of present values.
struct PSOConfig : Config
{
  size_t   NbParticles   = 40;  //!< Number of particles in the swarm
  double   Omega         = 0.7; //!< Inertia weight (velocity decay)
  double   PhiPersonal   = 1.5; //!< Personal best attraction coefficient
  double   PhiGlobal     = 1.5; //!< Global best attraction coefficient
  double   VelocityClamp = 0.5; //!< Max velocity as fraction of search space
  uint32_t Seed          = 6;   //!< Random seed for reproducibility

  //! If true, particles without own seed start near seeds, not at random; requires seeds.
  bool            IsFilledFromSeeds = false;
  PSOBoundaryMode BoundaryMode      = PSOBoundaryMode::Clamp;
  //! If set, inertia changes linearly from Omega to this value over MaxIterations.
  std::optional<double> OmegaMin;
  uint32_t              MinIterations = 0; //!< Completed updates before stagnation checks
  std::optional<double> TargetValue;       //!< Early stop if best <= target (nullopt = disabled)
  bool     AllowPartialDomain = true;      //!< Accept a best point despite rejected evaluations
  uint32_t NoImproveIters     = 10;        //!< Stagnation iteration threshold
  double   RestartFraction    = 0.0;       //!< Fraction of particles to reinitialize (0 = none)
  //! Largest number of restarts; not limited if not set.
  std::optional<uint32_t> MaxRestarts;
  uint32_t                PolishBudgetPerDim = 50; //!< Max polishing evals per dimension (0 = none)

  //! Largest initial speed along each coordinate, not above limit given by VelocityClamp.
  std::optional<MathUtils_Vector> InitialVelocityScale;

  //! If true, given values of seeds inside bounds are used without evaluation.
  bool TrustSeedValues = false;

  //! Default constructor.
  PSOConfig()
      : Config(1.0e-8, 100)
  {
  }

  //! Constructor with parameters.
  PSOConfig(size_t theNbParticles, uint32_t theMaxIter = 100, double theTolerance = 1.0e-8)
      : Config(theTolerance, theMaxIter),
        NbParticles(theNbParticles)
  {
  }
};

//! Returns best points of a regular grid as seeds; failed points are skipped.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param[in] theFunc function to minimize
//! @param[in] theLowerBounds first grid point
//! @param[in] theUpperBounds largest grid coordinates
//! @param[in] theSteps positive grid step of each dimension
//! @param[in] theNbSeeds largest number of seeds
//! @param[out] theSeeds receives seeds, previous contents are removed
//! @return number of function evaluations, also if no seed was found; no value for invalid input
template <typename Function>
std::optional<size_t> PSOGridSeeds(Function&                                  theFunc,
                                   const MathUtils_Vector&                    theLowerBounds,
                                   const MathUtils_Vector&                    theUpperBounds,
                                   const MathUtils_Vector&                    theSteps,
                                   size_t                                     theNbSeeds,
                                   NCollection_DynamicArray<PSOSeedParticle>& theSeeds)
{
  // Smaller steps do not change a coordinate of unit size.
  constexpr double THE_MIN_STEP = 1.0e-15;
  // A coordinate which cannot be advanced is set above every upper bound.
  constexpr double THE_EXHAUSTED = std::numeric_limits<double>::infinity();

  theSeeds.Clear(true);
  const size_t aNbDims = theLowerBounds.Size();
  if (aNbDims == 0 || theUpperBounds.Size() != aNbDims || theSteps.Size() != aNbDims
      || theNbSeeds == 0 || !Utils::IsFinite(theLowerBounds) || !Utils::IsFinite(theUpperBounds)
      || !Utils::IsFinite(theSteps))
  {
    return std::nullopt;
  }

  NCollection_LinearVector<double> aValues(theNbSeeds, 0.0);
  NCollection_LinearVector<double> aPositions(theNbSeeds * aNbDims, 0.0);
  size_t                           aWorst         = 0;
  size_t                           aNbStored      = 0;
  size_t                           aNbEvaluations = 0;
  MathUtils_Vector                 aPoint         = theLowerBounds;

  for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
  {
    if (!(theSteps.At(aDimIdx) > 0.0))
    {
      return std::nullopt;
    }
  }

  const auto anAdvance = [&](size_t theDim) {
    const double aNext      = aPoint.At(theDim) + std::max(theSteps.At(theDim), THE_MIN_STEP);
    aPoint.ChangeAt(theDim) = aNext > aPoint.At(theDim) ? aNext : THE_EXHAUSTED;
  };

  do
  {
    double aValue = 0.0;
    ++aNbEvaluations;
    if (theFunc.Value(aPoint, aValue) && std::isfinite(aValue)
        && (aNbStored < theNbSeeds || aValue < aValues.Value(aWorst)))
    {
      // Free slots are filled first, then largest value is replaced.
      if (aNbStored < theNbSeeds)
      {
        aWorst = aNbStored++;
      }
      aValues.ChangeValue(aWorst) = aValue;
      for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
      {
        aPositions.ChangeValue(aWorst * aNbDims + aDimIdx) = aPoint.At(aDimIdx);
      }
      if (aNbStored == theNbSeeds)
      {
        aWorst = static_cast<size_t>(std::max_element(aValues.cbegin(), aValues.cend())
                                     - aValues.cbegin());
      }
    }

    anAdvance(0);
    for (size_t aDimIdx = 0; aDimIdx + 1 < aNbDims; ++aDimIdx)
    {
      if (!(aPoint.At(aDimIdx) > theUpperBounds.At(aDimIdx)))
      {
        break;
      }
      aPoint.ChangeAt(aDimIdx) = theLowerBounds.At(aDimIdx);
      anAdvance(aDimIdx + 1);
    }
  } while (!(aPoint.At(aNbDims - 1) > theUpperBounds.At(aNbDims - 1)));

  if (aNbStored > 0)
  {
    theSeeds.SetIncrement(aNbStored);
  }
  for (size_t aSeedIdx = 0; aSeedIdx < aNbStored; ++aSeedIdx)
  {
    MathUtils_Vector aPosition(aNbDims);
    for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
    {
      aPosition.ChangeAt(aDimIdx) = aPositions.Value(aSeedIdx * aNbDims + aDimIdx);
    }
    theSeeds.EmplaceAppend(std::move(aPosition), aValues.Value(aSeedIdx));
  }
  return aNbEvaluations;
}

namespace Utils
{
//! Function of one coordinate of a point, with other coordinates kept.
template <typename Function>
struct AlongCoordinate
{
  Function&         Func;
  MathUtils_Vector& Point;
  size_t            Index;
  size_t&           NbEvaluations;

  bool Value(double theX, double& theValue)
  {
    Point.ChangeAt(Index) = theX;
    ++NbEvaluations;
    return Func.Value(Point, theValue);
  }
};
} // namespace Utils

//! Improves one coordinate at a time by Brent minimization, without allocations.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc function to minimize
//! @param thePosition current best position (updated in place)
//! @param theValue current best value (updated in place)
//! @param theLowerBounds lower bounds for each variable
//! @param theUpperBounds upper bounds for each variable
//! @param theTolerance convergence tolerance for Brent's method
//! @param theMaxPolishEvals maximum total function evaluations for polishing
//! @param theEvalCount output: number of function evaluations used
template <typename Function>
void PolishCoordinateWise(Function&               theFunc,
                          MathUtils_Vector&       thePosition,
                          double&                 theValue,
                          const MathUtils_Vector& theLowerBounds,
                          const MathUtils_Vector& theUpperBounds,
                          double                  theTolerance,
                          size_t                  theMaxPolishEvals,
                          size_t&                 theEvalCount)
{
  theEvalCount = 0;

  const size_t aNbDims = thePosition.Size();

  // Fair per-coordinate cap: total budget split across dimensions and passes
  const size_t   aNbPasses = (aNbDims > 1) ? 2 : 1;
  const uint32_t aPerCoordLimit =
    static_cast<uint32_t>(std::max<size_t>(1, theMaxPolishEvals / (aNbDims * aNbPasses)));

  // Second pass is for non-separable functions, where dimensions interact.
  for (size_t aPass = 0; aPass < aNbPasses; ++aPass)
  {
    for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
    {
      if (theEvalCount >= theMaxPolishEvals)
      {
        break;
      }

      const uint32_t aMaxIter =
        static_cast<uint32_t>(std::min<size_t>(aPerCoordLimit, theMaxPolishEvals - theEvalCount));
      const double aStart = thePosition.At(aDimIdx);
      BrentConfig  aConfig;
      aConfig.XTolerance    = theTolerance;
      aConfig.MaxIterations = aMaxIter;
      aConfig.InitialPoint  = aStart;
      aConfig.InitialValue  = theValue;
      Utils::AlongCoordinate<Function> aFunction{theFunc, thePosition, aDimIdx, theEvalCount};
      const ScalarResult               aResult =
        Brent(aFunction, theLowerBounds.At(aDimIdx), theUpperBounds.At(aDimIdx), aConfig);
      // Best point is kept also if a later evaluation fails.
      const bool isImproved         = aResult.Value && *aResult.Value < theValue;
      thePosition.ChangeAt(aDimIdx) = isImproved ? *aResult.Root : aStart;
      if (isImproved)
      {
        theValue = *aResult.Value;
      }
    }
  }
}

//! Particle swarm minimization in a box; result depends on random seed.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc function to minimize
//! @param theLowerBounds lower bounds for each variable
//! @param theUpperBounds upper bounds for each variable
//! @param theConfig PSO configuration
//! @param theSeeds optional starting points of first particles
//! @param theStats optional output statistics
//! @return result containing best solution found
template <typename Function>
VectorResult PSO(Function&                                        theFunc,
                 const MathUtils_Vector&                          theLowerBounds,
                 const MathUtils_Vector&                          theUpperBounds,
                 const PSOConfig&                                 theConfig = PSOConfig(),
                 const NCollection_DynamicArray<PSOSeedParticle>* theSeeds  = nullptr,
                 PSOStats*                                        theStats  = nullptr)
{
  // Half width of random shift of a repeated seed, relative to box.
  constexpr double THE_SEED_JITTER = 0.1;

  VectorResult aResult;

  const size_t aNbDims = theLowerBounds.Size();

  if (!theConfig.IsValid() || !Utils::IsValidBounds(theLowerBounds, theUpperBounds))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  const size_t aNbParticles        = theConfig.NbParticles;
  const bool   isBoundaryModeValid = theConfig.BoundaryMode == PSOBoundaryMode::Clamp
                                   || theConfig.BoundaryMode == PSOBoundaryMode::Reflect
                                   || theConfig.BoundaryMode == PSOBoundaryMode::Wrap;
  if (aNbParticles == 0 || !isBoundaryModeValid || !std::isfinite(theConfig.Omega)
      || (theConfig.OmegaMin && !std::isfinite(*theConfig.OmegaMin))
      || !std::isfinite(theConfig.PhiPersonal) || theConfig.PhiPersonal < 0.0
      || !std::isfinite(theConfig.PhiGlobal) || theConfig.PhiGlobal < 0.0
      || !std::isfinite(theConfig.VelocityClamp) || theConfig.VelocityClamp < 0.0
      || theConfig.MinIterations > theConfig.MaxIterations || theConfig.NoImproveIters == 0
      || !std::isfinite(theConfig.RestartFraction) || theConfig.RestartFraction < 0.0
      || theConfig.RestartFraction > 1.0
      || (theConfig.TargetValue.has_value() && !std::isfinite(*theConfig.TargetValue)))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  if (theConfig.InitialVelocityScale.has_value())
  {
    const MathUtils_Vector& aScale = *theConfig.InitialVelocityScale;
    if (aScale.Size() != aNbDims || !Utils::IsFinite(aScale))
    {
      aResult.Status = Status::InvalidInput;
      return aResult;
    }
    for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
    {
      if (aScale.At(aDimIdx) < 0.0)
      {
        aResult.Status = Status::InvalidInput;
        return aResult;
      }
    }
  }

  PSOStats                         aLocalStats;
  Utils::CheckedFunction<Function> aCheckedFunc(theFunc);

  const size_t aSwarmSize = aNbParticles * aNbDims;
  if (aSwarmSize / aNbDims != aNbParticles)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  NCollection_LinearVector<double>                aPositions(aSwarmSize, 0.0);
  NCollection_LinearVector<double>                aVelocities(aSwarmSize, 0.0);
  NCollection_LinearVector<double>                aBestPositions(aSwarmSize, 0.0);
  NCollection_LinearVector<std::optional<double>> aBestValues(aNbParticles, std::nullopt);
  // Function value at present position of each particle.
  NCollection_LinearVector<std::optional<double>> aValues(aNbParticles, std::nullopt);

  MathUtils::RandomGenerator aRNG(theConfig.Seed);

  // Compute velocity limits
  MathUtils_Vector aVelMax(aNbDims);
  MathUtils_Vector aRange(aNbDims);
  for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
  {
    aRange.ChangeAt(aDimIdx)  = theUpperBounds.At(aDimIdx) - theLowerBounds.At(aDimIdx);
    aVelMax.ChangeAt(aDimIdx) = theConfig.VelocityClamp * aRange.At(aDimIdx);
  }

  MathUtils_Vector aVelInit = aVelMax;
  if (theConfig.InitialVelocityScale.has_value())
  {
    for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
    {
      aVelInit.ChangeAt(aDimIdx) =
        std::min(theConfig.InitialVelocityScale->At(aDimIdx), aVelMax.At(aDimIdx));
    }
  }

  // Initialize particles
  MathUtils_Vector      aGlobalBest(aNbDims);
  std::optional<double> aGlobalBestValue;

  // Determine how many particles are seeded
  const size_t aNbSeeds = (theSeeds != nullptr) ? theSeeds->Size() : 0;
  size_t       aSeeded  = 0;

  for (size_t aSeedIdx = 0; aSeedIdx < aNbSeeds; ++aSeedIdx)
  {
    const PSOSeedParticle& aSeed = theSeeds->Value(aSeedIdx);
    if (aSeed.Position.Size() != aNbDims || !Utils::IsFinite(aSeed.Position)
        || (aSeed.Velocity.has_value()
            && (aSeed.Velocity->Size() != aNbDims || !Utils::IsFinite(*aSeed.Velocity)))
        || (aSeed.Value.has_value() && !std::isfinite(*aSeed.Value)))
    {
      aResult.Status = Status::InvalidInput;
      return aResult;
    }
  }

  if (theConfig.IsFilledFromSeeds && aNbSeeds == 0)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  // Evaluates function; theValue is reset if evaluation fails.
  const auto anEvaluate = [&](const MathUtils_Vector& thePosition,
                              std::optional<double>&  theValue) {
    double aFunctionValue = 0.0;
    if (aCheckedFunc.Value(thePosition, aFunctionValue))
    {
      theValue = aFunctionValue;
    }
    else
    {
      theValue.reset();
    }
    ++aLocalStats.NbFunctionEvals;
  };
  // Makes position of a new particle its personal best and updates global best.
  const auto aSetPersonalBest = [&](const MathUtils_Vector&      thePosition,
                                    const std::optional<double>& theValue,
                                    MathUtils_Vector&            theBestPosition) {
    theBestPosition = thePosition;
    if (theValue && (!aGlobalBestValue || *theValue < *aGlobalBestValue))
    {
      aGlobalBestValue = *theValue;
      aGlobalBest      = theBestPosition;
    }
  };

  if (aNbSeeds > 0)
  {
    // Initialize from seeds
    const size_t aNbDirect = std::min(aNbSeeds, aNbParticles);
    for (size_t aSeedIdx = 0; aSeedIdx < aNbDirect; ++aSeedIdx)
    {
      const PSOSeedParticle& aSeed         = theSeeds->Value(aSeedIdx);
      MathUtils_Vector       aPosition     = Utils::RowView(aPositions, aSeedIdx, aNbDims);
      MathUtils_Vector       aVelocity     = Utils::RowView(aVelocities, aSeedIdx, aNbDims);
      MathUtils_Vector       aBestPosition = Utils::RowView(aBestPositions, aSeedIdx, aNbDims);
      std::optional<double>& aBestValue    = aBestValues.ChangeValue(aSeedIdx);

      for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
      {
        const double aClamped       = MathUtils::Clamp(aSeed.Position.At(aDimIdx),
                                                 theLowerBounds.At(aDimIdx),
                                                 theUpperBounds.At(aDimIdx));
        aPosition.ChangeAt(aDimIdx) = aClamped;
      }

      // Use seed velocity or generate random
      if (aSeed.Velocity.has_value())
      {
        const MathUtils_Vector& aSeedVel = *aSeed.Velocity;
        for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
        {
          aVelocity.ChangeAt(aDimIdx) =
            MathUtils::Clamp(aSeedVel.At(aDimIdx), -aVelMax.At(aDimIdx), aVelMax.At(aDimIdx));
        }
      }
      else
      {
        for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
        {
          aVelocity.ChangeAt(aDimIdx) = (2.0 * aRNG.NextReal() - 1.0) * aVelInit.At(aDimIdx);
        }
      }

      bool isTrusted = theConfig.TrustSeedValues && aSeed.Value.has_value();
      for (size_t aDimIdx = 0; isTrusted && aDimIdx < aNbDims; ++aDimIdx)
      {
        isTrusted = aPosition.At(aDimIdx) == aSeed.Position.At(aDimIdx);
      }
      if (isTrusted)
      {
        aBestValue = *aSeed.Value;
      }
      else
      {
        anEvaluate(aPosition, aBestValue);
      }
      aValues.ChangeValue(aSeedIdx) = aBestValue;
      aSetPersonalBest(aPosition, aBestValue, aBestPosition);
    }
    aSeeded = aNbDirect;

    if (theConfig.IsFilledFromSeeds && aSeeded < aNbParticles)
    {
      for (size_t aPartIdx = aSeeded; aPartIdx < aNbParticles; ++aPartIdx)
      {
        MathUtils_Vector       aPosition     = Utils::RowView(aPositions, aPartIdx, aNbDims);
        MathUtils_Vector       aVelocity     = Utils::RowView(aVelocities, aPartIdx, aNbDims);
        MathUtils_Vector       aBestPosition = Utils::RowView(aBestPositions, aPartIdx, aNbDims);
        std::optional<double>& aBestValue    = aBestValues.ChangeValue(aPartIdx);
        // Pick a seed to jitter (round-robin)
        const size_t           aSrcIdx = aPartIdx % aSeeded;
        const PSOSeedParticle& aSrc    = theSeeds->Value(aSrcIdx);

        for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
        {
          const double aJitter =
            (2.0 * aRNG.NextReal() - 1.0) * THE_SEED_JITTER * aRange.At(aDimIdx);
          aPosition.ChangeAt(aDimIdx) = MathUtils::Clamp(aSrc.Position.At(aDimIdx) + aJitter,
                                                         theLowerBounds.At(aDimIdx),
                                                         theUpperBounds.At(aDimIdx));
          aVelocity.ChangeAt(aDimIdx) = (2.0 * aRNG.NextReal() - 1.0) * aVelInit.At(aDimIdx);
        }

        anEvaluate(aPosition, aBestValue);
        aValues.ChangeValue(aPartIdx) = aBestValue;
        aSetPersonalBest(aPosition, aBestValue, aBestPosition);
      }
      aSeeded = aNbParticles;
    }
  }

  // Fill remaining particles randomly
  for (size_t aPartIdx = aSeeded; aPartIdx < aNbParticles; ++aPartIdx)
  {
    MathUtils_Vector       aPosition     = Utils::RowView(aPositions, aPartIdx, aNbDims);
    MathUtils_Vector       aVelocity     = Utils::RowView(aVelocities, aPartIdx, aNbDims);
    MathUtils_Vector       aBestPosition = Utils::RowView(aBestPositions, aPartIdx, aNbDims);
    std::optional<double>& aBestValue    = aBestValues.ChangeValue(aPartIdx);
    for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
    {
      aPosition.ChangeAt(aDimIdx) =
        theLowerBounds.At(aDimIdx) + aRNG.NextReal() * aRange.At(aDimIdx);
      aVelocity.ChangeAt(aDimIdx) = (2.0 * aRNG.NextReal() - 1.0) * aVelInit.At(aDimIdx);
    }

    anEvaluate(aPosition, aBestValue);
    aValues.ChangeValue(aPartIdx) = aBestValue;
    aSetPersonalBest(aPosition, aBestValue, aBestPosition);
  }

  aLocalStats.InitialBest = aGlobalBestValue;

  if (!aGlobalBestValue)
  {
    aResult.Status = aCheckedFunc.FailureStatus() != Status::OK ? aCheckedFunc.FailureStatus()
                                                                : Status::NumericalError;
    if (theStats != nullptr)
    {
      *theStats = aLocalStats;
    }
    return aResult;
  }

  // Restart selection uses the same storage for every restart.
  NCollection_LinearVector<size_t> aWorstIndices;
  if (theConfig.RestartFraction > 0.0)
  {
    aWorstIndices.Reserve(aNbParticles - 1);
  }

  // Main PSO loop
  double   aPrevBest        = *aGlobalBestValue;
  uint32_t aStagnationCount = 0;
  bool     isConverged      = false;

  // A starting particle may already meet target value.
  isConverged = theConfig.TargetValue.has_value() && *aGlobalBestValue <= *theConfig.TargetValue;
  for (uint32_t anIter = 0; !isConverged && anIter < theConfig.MaxIterations
                            && (theConfig.AllowPartialDomain || !aCheckedFunc.HadFailure());
       ++anIter)
  {
    aResult.NbIterations = anIter + 1;

    // Compute inertia weight
    double anOmega = theConfig.Omega;
    if (theConfig.OmegaMin)
    {
      anOmega = theConfig.Omega
                - (theConfig.Omega - *theConfig.OmegaMin) * static_cast<double>(anIter)
                    / static_cast<double>(theConfig.MaxIterations);
    }

    std::optional<double> aCurrentMin;
    std::optional<double> aCurrentMax;

    // Update each particle
    for (size_t aPartIdx = 0; aPartIdx < aNbParticles; ++aPartIdx)
    {
      MathUtils_Vector       aPosition     = Utils::RowView(aPositions, aPartIdx, aNbDims);
      MathUtils_Vector       aVelocity     = Utils::RowView(aVelocities, aPartIdx, aNbDims);
      MathUtils_Vector       aBestPosition = Utils::RowView(aBestPositions, aPartIdx, aNbDims);
      std::optional<double>& aBestValue    = aBestValues.ChangeValue(aPartIdx);

      // Update velocity
      for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
      {
        const double aRand1 = aRNG.NextReal();
        const double aRand2 = aRNG.NextReal();

        double aVnew =
          anOmega * aVelocity.At(aDimIdx)
          + theConfig.PhiPersonal * aRand1 * (aBestPosition.At(aDimIdx) - aPosition.At(aDimIdx))
          + theConfig.PhiGlobal * aRand2 * (aGlobalBest.At(aDimIdx) - aPosition.At(aDimIdx));

        // Clamp velocity
        aVnew = MathUtils::Clamp(aVnew, -aVelMax.At(aDimIdx), aVelMax.At(aDimIdx));
        aVelocity.ChangeAt(aDimIdx) = aVnew;
      }

      // Update position with boundary handling
      bool isMoved = false;
      for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
      {
        double aXnew = aPosition.At(aDimIdx) + aVelocity.At(aDimIdx);

        if (aXnew < theLowerBounds.At(aDimIdx) || aXnew > theUpperBounds.At(aDimIdx))
        {
          ++aLocalStats.NbBoundaryCorrections;

          switch (theConfig.BoundaryMode)
          {
            case PSOBoundaryMode::Clamp: {
              aXnew =
                MathUtils::Clamp(aXnew, theLowerBounds.At(aDimIdx), theUpperBounds.At(aDimIdx));
              aVelocity.ChangeAt(aDimIdx) = Utils::THE_PSO_BOUNCE_FACTOR * aVelocity.At(aDimIdx);
              break;
            }
            case PSOBoundaryMode::Reflect: {
              if (aXnew < theLowerBounds.At(aDimIdx))
              {
                aXnew = 2.0 * theLowerBounds.At(aDimIdx) - aXnew;
              }
              else
              {
                aXnew = 2.0 * theUpperBounds.At(aDimIdx) - aXnew;
              }
              // Re-clamp in case reflection overshoots the other bound
              aXnew =
                MathUtils::Clamp(aXnew, theLowerBounds.At(aDimIdx), theUpperBounds.At(aDimIdx));
              aVelocity.ChangeAt(aDimIdx) = Utils::THE_PSO_BOUNCE_FACTOR * aVelocity.At(aDimIdx);
              break;
            }
            case PSOBoundaryMode::Wrap: {
              const double aRangeSize = aRange.At(aDimIdx);
              aXnew                   = aXnew - theLowerBounds.At(aDimIdx);
              aXnew                   = std::fmod(aXnew, aRangeSize);
              if (aXnew < 0.0)
              {
                aXnew += aRangeSize;
              }
              aXnew += theLowerBounds.At(aDimIdx);
              break;
            }
          }
        }

        isMoved                     = isMoved || aXnew != aPosition.At(aDimIdx);
        aPosition.ChangeAt(aDimIdx) = aXnew;
      }

      // A particle which does not move keeps its value.
      std::optional<double>& aValue = aValues.ChangeValue(aPartIdx);
      if (isMoved)
      {
        anEvaluate(aPosition, aValue);
      }

      if (aValue)
      {
        aCurrentMin = aCurrentMin ? std::min(*aCurrentMin, *aValue) : *aValue;
        aCurrentMax = aCurrentMax ? std::max(*aCurrentMax, *aValue) : *aValue;
      }

      if (aValue && (!aBestValue || *aValue < *aBestValue))
      {
        aBestValue    = aValue;
        aBestPosition = aPosition;
      }

      // Update global best
      if (aBestValue && *aBestValue < *aGlobalBestValue)
      {
        aGlobalBestValue = *aBestValue;
        aGlobalBest      = aBestPosition;
      }
    }

    // Check for target value early stop
    if (theConfig.TargetValue.has_value() && *aGlobalBestValue <= *theConfig.TargetValue)
    {
      isConverged = true;
      break;
    }

    // Factor 0.5 avoids overflow.
    const double aFitnessSpread =
      aCurrentMin && aCurrentMax ? std::max(0.0, 0.5 * *aCurrentMax - 0.5 * *aCurrentMin) : 0.0;
    const double aBestImprovement = std::max(0.0, 0.5 * aPrevBest - 0.5 * *aGlobalBestValue);

    // Check for convergence (stagnation) after minimum iterations
    if (aResult.NbIterations > theConfig.MinIterations)
    {
      if (aCurrentMin && aBestImprovement <= theConfig.Tolerance * aFitnessSpread)
      {
        ++aStagnationCount;
        if (aStagnationCount >= theConfig.NoImproveIters)
        {
          ++aLocalStats.NbStagnationEvents;

          // Restart logic
          if (theConfig.RestartFraction > 0.0
              && (!theConfig.MaxRestarts || aLocalStats.NbRestarts < *theConfig.MaxRestarts))
          {
            // Reinitialize the requested worst particles while preserving one best particle.
            size_t aNbRestart =
              static_cast<size_t>(std::ceil(theConfig.RestartFraction * aNbParticles));
            aNbRestart = std::min(aNbRestart, aNbParticles - 1);
            if (aNbRestart == 0)
            {
              // A one-particle swarm cannot be restarted without discarding its best point.
              isConverged = true;
              break;
            }

            ++aLocalStats.NbRestarts;
            aStagnationCount = 0;

            // Find best particle index
            std::optional<size_t> aBestIdx;
            for (size_t aFindIdx = 0; aFindIdx < aNbParticles; ++aFindIdx)
            {
              const std::optional<double>& aBestValue = aBestValues.Value(aFindIdx);
              if (aBestValue && (!aBestIdx || *aBestValue < *aBestValues.Value(*aBestIdx)))
              {
                aBestIdx = aFindIdx;
              }
            }

            // Collect every particle except the preserved best.
            aWorstIndices.Clear(false);
            for (size_t aCollIdx = 0; aCollIdx < aNbParticles; ++aCollIdx)
            {
              if (aBestIdx != aCollIdx)
              {
                aWorstIndices.Append(aCollIdx);
              }
            }
            // Select only the requested worst particles, with deterministic ties.
            std::partial_sort(aWorstIndices.begin(),
                              aWorstIndices.begin() + aNbRestart,
                              aWorstIndices.end(),
                              [&](size_t theLeft, size_t theRight) {
                                const auto& aLeft  = aBestValues.Value(theLeft);
                                const auto& aRight = aBestValues.Value(theRight);
                                if (aLeft == aRight)
                                {
                                  return theLeft < theRight;
                                }
                                return !aLeft || (aRight && *aLeft > *aRight);
                              });

            for (size_t aRestIdx = 0; aRestIdx < aNbRestart; ++aRestIdx)
            {
              const size_t     aRestartIdx   = aWorstIndices.Value(aRestIdx);
              MathUtils_Vector aPosition     = Utils::RowView(aPositions, aRestartIdx, aNbDims);
              MathUtils_Vector aVelocity     = Utils::RowView(aVelocities, aRestartIdx, aNbDims);
              MathUtils_Vector aBestPosition = Utils::RowView(aBestPositions, aRestartIdx, aNbDims);
              std::optional<double>& aBestValue = aBestValues.ChangeValue(aRestartIdx);
              for (size_t aDimIdx = 0; aDimIdx < aNbDims; ++aDimIdx)
              {
                aPosition.ChangeAt(aDimIdx) =
                  theLowerBounds.At(aDimIdx) + aRNG.NextReal() * aRange.At(aDimIdx);
                aVelocity.ChangeAt(aDimIdx) = (2.0 * aRNG.NextReal() - 1.0) * aVelInit.At(aDimIdx);
              }

              anEvaluate(aPosition, aBestValue);
              aValues.ChangeValue(aRestartIdx) = aBestValue;
              aSetPersonalBest(aPosition, aBestValue, aBestPosition);
            }
          }
          else
          {
            // No restart budget - converged
            isConverged = true;
            break;
          }
        }
      }
      else
      {
        aStagnationCount = 0;
      }
    }
    aPrevBest = *aGlobalBestValue;
  }

  // Polish the global best using coordinate-wise Brent's method
  size_t aPolishEvals = 0;
  if (theConfig.PolishBudgetPerDim > 0
      && (theConfig.AllowPartialDomain || !aCheckedFunc.HadFailure()))
  {
    PolishCoordinateWise(aCheckedFunc,
                         aGlobalBest,
                         *aGlobalBestValue,
                         theLowerBounds,
                         theUpperBounds,
                         theConfig.Tolerance,
                         theConfig.PolishBudgetPerDim * aNbDims,
                         aPolishEvals);
    aLocalStats.NbFunctionEvals += aPolishEvals;
  }

  aLocalStats.NbIterations = aResult.NbIterations;
  aLocalStats.FinalBest    = *aGlobalBestValue;

  if (theStats != nullptr)
  {
    *theStats = aLocalStats;
  }

  aResult.Status   = !theConfig.AllowPartialDomain && aCheckedFunc.HadFailure()
                       ? aCheckedFunc.FailureStatus()
                       : (isConverged ? Status::OK : Status::MaxIterations);
  aResult.Solution = aGlobalBest;
  aResult.Value    = *aGlobalBestValue;
  return aResult;
}

} // namespace MathOpt

#endif // _MathOpt_PSO_HeaderFile
