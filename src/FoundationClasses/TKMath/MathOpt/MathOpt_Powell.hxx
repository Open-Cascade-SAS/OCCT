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

#ifndef _MathOpt_Powell_HeaderFile
#define _MathOpt_Powell_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathOpt_Descent.hxx>
#include <MathOpt_Utils.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <type_traits>

namespace MathOpt
{
using MathUtils::Config;
using MathUtils::Status;
using MathUtils::VectorResult;

//! Configuration of Powell() and PowellWithDirections().
//! FTolerance bounds relative value change of one sweep, XTolerance coordinate change.
//! Tolerance, RelativeTolerance and StepMin are not read.
struct PowellConfig : Config
{
  //! Largest step factor along a direction in one line minimization.
  double MaxStep = 10.0;

  //! Default constructor.
  PowellConfig() = default;

  //! Conversion from common settings.
  explicit PowellConfig(const Config& theConfig)
      : Config(theConfig)
  {
  }

  //! Constructor with tolerance.
  explicit PowellConfig(double theTolerance, uint32_t theMaxIter = 100)
      : Config(theTolerance, theMaxIter)
  {
  }
};

namespace Utils
{
//! Returns true if no step of 2 * sqrt(FTolerance) along one or two coordinates decreases function.
//! @param theObjective function to evaluate
//! @param theX point being checked
//! @param theFx function value at point
//! @param theConfig solver tolerances
template <typename Function>
bool IsStationary(Objective<Function>&     theObjective,
                  const MathUtils_Vector&  theX,
                  double                   theFx,
                  const MathUtils::Config& theConfig)
{
  const size_t     aNbDims   = theX.Size();
  MathUtils_Vector aNeighbor = theX;
  MathUtils_Vector aSteps(aNbDims);
  const double     aDecreaseTol = theConfig.FTolerance * (1.0 + std::abs(theFx));
  const auto       isLower      = [&]() {
    double aValue = 0.0;
    return theObjective.Value(aNeighbor, aValue) == MathUtils::Status::OK
           && aValue < theFx - aDecreaseTol;
  };

  for (size_t anIdx = 0; anIdx < aNbDims; ++anIdx)
  {
    aSteps.ChangeAt(anIdx) =
      std::max(theConfig.XTolerance,
               2.0 * std::sqrt(theConfig.FTolerance) * (1.0 + std::abs(theX.At(anIdx))));
    for (int aSign = -1; aSign <= 1; aSign += 2)
    {
      aNeighbor.ChangeAt(anIdx) = theX.At(anIdx) + aSign * aSteps.At(anIdx);
      if (isLower())
      {
        return false;
      }
    }
    aNeighbor.ChangeAt(anIdx) = theX.At(anIdx);
  }

  // Coordinate steps cannot detect negative curvature such as f(x,y) = x*y at origin.
  for (size_t aFirstIdx = 0; aFirstIdx < aNbDims; ++aFirstIdx)
  {
    for (size_t aSecondIdx = aFirstIdx + 1; aSecondIdx < aNbDims; ++aSecondIdx)
    {
      for (int aFirstSign = -1; aFirstSign <= 1; aFirstSign += 2)
      {
        for (int aSecondSign = -1; aSecondSign <= 1; aSecondSign += 2)
        {
          aNeighbor.ChangeAt(aFirstIdx) = theX.At(aFirstIdx) + aFirstSign * aSteps.At(aFirstIdx);
          aNeighbor.ChangeAt(aSecondIdx) =
            theX.At(aSecondIdx) + aSecondSign * aSteps.At(aSecondIdx);
          if (isLower())
          {
            return false;
          }
        }
      }
      aNeighbor.ChangeAt(aFirstIdx)  = theX.At(aFirstIdx);
      aNeighbor.ChangeAt(aSecondIdx) = theX.At(aSecondIdx);
    }
  }
  return true;
}

//==================================================================================================

//! Powell iterations; theStartDirections holds initial directions as rows.
template <typename Function, typename StopHook>
VectorResult MinimizePowell(Function&               theFunc,
                            const MathUtils_Vector& theStartingPoint,
                            const MathUtils_Matrix& theStartDirections,
                            const PowellConfig&     theConfig,
                            StopHook&               theHook)
{
  VectorResult aResult;
  const size_t aN = theStartingPoint.Size();

  MathUtils_Vector aX(aN);
  aX = theStartingPoint;

  Objective<Function> anObjective(theFunc, aN);
  double              aFx    = 0.0;
  const Status        aStart = anObjective.Value(aX, aFx);
  if (aStart != Status::OK)
  {
    aResult.Status = aStart;
    return aResult;
  }

  const auto aFinish = [&](Status theStatus) {
    SetResult(aResult, theStatus, aX, aFx);
    return std::move(aResult);
  };
  const auto aFinishStationary = [&]() {
    const bool isStationary = IsStationary(anObjective, aX, aFx, theConfig);
    return aFinish(isStationary ? Status::OK : Status::NotConverged);
  };

  MathUtils_Vector aDir(aN);
  MathUtils_Vector aXOld(aN);
  MathUtils_Vector aPtt(aN);
  MathUtils_Vector aXit(aN);
  LineMinimization aLine(aN);

  // Every line search starts with a full step.
  const double aFirstStep = std::min(1.0, theConfig.MaxStep);
  // Replaced directions can become nearly dependent, so initial set is restored regularly.
  MathUtils_Matrix aDirections  = theStartDirections;
  const size_t     aResetPeriod = 2 * (aN + 1);

  // Minimizes along aDir and moves aX.
  const auto aMinimize = [&]() {
    const Status aStatus =
      aLine
        .Perform(anObjective, aX, aDir, aFx, aFirstStep, theConfig.MaxStep, theConfig.XTolerance);
    if (aStatus == Status::OK)
    {
      for (size_t j = 0; j < aN; ++j)
      {
        aX.ChangeAt(j) += aLine.Step() * aDir.At(j);
      }
      aFx = aLine.Value();
    }
    return aStatus;
  };

  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    aResult.NbIterations = anIter + 1;
    if (anIter > 0 && anIter % aResetPeriod == 0)
    {
      aDirections = theStartDirections;
    }

    const double aFp = aFx;
    aXOld            = aX;

    // Track largest decrease and its direction index
    double                aDel = 0.0;
    std::optional<size_t> aBiggest;

    for (size_t i = 0; i < aN; ++i)
    {
      for (size_t j = 0; j < aN; ++j)
      {
        aDir.ChangeAt(j) = aDirections.At(i, j);
      }
      const double aFpPrev = aFx;
      const Status aStatus = aMinimize();
      if (aStatus != Status::OK)
      {
        return aFinish(aStatus);
      }
      const double aDecrease = aFpPrev - aFx;
      if (aDecrease > aDel)
      {
        aDel     = aDecrease;
        aBiggest = i;
      }
    }

    if constexpr (!std::is_same_v<std::decay_t<StopHook>, NoStop>)
    {
      anObjective.Settle(aX);
      const double         aStepNorm = Distance(aX, aXOld);
      const IterationState aState{anIter + 1, aX, aFx, aFp, aStepNorm, aStepNorm};
      if (theHook(aState))
      {
        return aFinish(Status::OK);
      }
    }

    // Check convergence
    if (2.0 * std::abs(aFp - aFx)
        <= theConfig.FTolerance * (std::abs(aFp) + std::abs(aFx) + MathUtils::THE_ZERO_TOL))
    {
      return aFinishStationary();
    }

    // Construct extrapolated point and new direction
    for (size_t j = 0; j < aN; ++j)
    {
      aPtt.ChangeAt(j) = 2.0 * aX.At(j) - aXOld.At(j);
      aXit.ChangeAt(j) = aX.At(j) - aXOld.At(j);
    }

    // Extrapolated point may be outside of domain of function.
    double aFptt = 0.0;
    if (anObjective.Value(aPtt, aFptt) == Status::OK && aFptt < aFp)
    {
      const double aT = 2.0 * (aFp - 2.0 * aFx + aFptt) * MathUtils::Sqr(aFp - aFx - aDel)
                        - aDel * MathUtils::Sqr(aFp - aFptt);
      if (aT < 0.0)
      {
        aDir                 = aXit;
        const Status aStatus = aMinimize();
        if (aStatus != Status::OK)
        {
          return aFinish(aStatus);
        }
        // Replace direction with largest decrease
        if (aBiggest)
        {
          for (size_t j = 0; j < aN; ++j)
          {
            aDirections.ChangeAt(*aBiggest, j) = aDirections.At(aN - 1, j);
            aDirections.ChangeAt(aN - 1, j)    = aXit.At(j);
          }
        }
      }
    }

    // Check X convergence
    double aMaxDiff = 0.0;
    for (size_t j = 0; j < aN; ++j)
    {
      aMaxDiff = std::max(aMaxDiff, std::abs(aX.At(j) - aXOld.At(j)));
    }
    if (aMaxDiff <= theConfig.XTolerance)
    {
      return aFinishStationary();
    }
  }

  return aFinish(Status::MaxIterations);
}
} // namespace Utils

//! Powell conjugate direction minimization without a gradient. Points where function fails count as
//! very high values. Result holds best accepted point also on failure, except for invalid input and
//! a failed first evaluation.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc function to minimize
//! @param theStartingPoint initial guess (N-dimensional)
//! @param theConfig solver configuration
//! @param theHook stop hook, see IterationState
//! @return result containing minimum location and value
template <typename Function, typename StopHook = NoStop>
VectorResult Powell(Function&               theFunc,
                    const MathUtils_Vector& theStartingPoint,
                    const PowellConfig&     theConfig = PowellConfig(),
                    StopHook                theHook   = StopHook())
{
  const size_t aN = theStartingPoint.Size();
  if (!theConfig.IsValid() || !(theConfig.MaxStep > 0.0) || !Utils::IsFinite(theStartingPoint))
  {
    VectorResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  MathUtils_Matrix aDirections(aN, aN, 0.0);
  for (size_t i = 0; i < aN; ++i)
  {
    aDirections.ChangeAt(i, i) = 1.0;
  }
  return Utils::MinimizePowell(theFunc, theStartingPoint, aDirections, theConfig, theHook);
}

//! Powell() with given initial directions.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc function to minimize
//! @param theStartingPoint initial guess
//! @param theInitialDirections initial direction set (N x N matrix, directions as rows)
//! @param theConfig solver configuration
//! @param theHook stop hook, see IterationState
//! @return result containing minimum location and value
template <typename Function, typename StopHook = NoStop>
VectorResult PowellWithDirections(Function&               theFunc,
                                  const MathUtils_Vector& theStartingPoint,
                                  const MathUtils_Matrix& theInitialDirections,
                                  const PowellConfig&     theConfig = PowellConfig(),
                                  StopHook                theHook   = StopHook())
{
  const size_t aN = theStartingPoint.Size();
  if (!theConfig.IsValid() || !(theConfig.MaxStep > 0.0) || !Utils::IsFinite(theStartingPoint)
      || theInitialDirections.RowSize() != aN || theInitialDirections.ColSize() != aN
      || !Utils::IsFinite(theInitialDirections))
  {
    VectorResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  return Utils::MinimizePowell(theFunc, theStartingPoint, theInitialDirections, theConfig, theHook);
}

} // namespace MathOpt

#endif // _MathOpt_Powell_HeaderFile
