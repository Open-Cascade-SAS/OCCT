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

#ifndef _MathRoot_Newton_HeaderFile
#define _MathRoot_Newton_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathRoot_Utils.hxx>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>

//! Root finding algorithms for scalar functions.
namespace MathRoot
{

//! Newton's method from an initial guess. Ends at an exact zero, or when last step is within
//! XTolerance and |f| within FTolerance. Status is NumericalError if derivative is zero at a point
//! which is not a root.
//!
//! @tparam Function type with Values(double theX, double& theF, double& theDf) method
//!         returning bool (true if evaluation succeeded)
//! @param theFunc function object providing value and derivative
//! @param theGuess initial guess for the root
//! @param theConfig solver configuration (tolerances, max iterations)
//! @return result containing root location and convergence status
template <typename Function>
MathUtils::ScalarResult Newton(Function&                theFunc,
                               double                   theGuess,
                               const MathUtils::Config& theConfig = MathUtils::Config())
{
  MathUtils::ScalarResult aResult;
  if (!std::isfinite(theGuess) || !Utils::IsValidConfig(theConfig))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  double                aX   = theGuess;
  double                aFx  = 0.0;
  double                aDfx = 0.0;
  std::optional<double> aDx;

  MathUtils::ScalarResult aLast;
  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    const MathUtils::Status aStatus = Utils::Evaluate(theFunc, aX, aFx, aDfx);
    if (aStatus != MathUtils::Status::OK)
    {
      aLast.Status       = aStatus;
      aLast.NbIterations = anIter + 1;
      return aLast;
    }
    aLast.Root       = aX;
    aLast.Value      = aFx;
    aLast.Derivative = aDfx;
    if (aFx == 0.0
        || (aDx.has_value() && std::abs(*aDx) <= theConfig.XTolerance
            && std::abs(aFx) <= theConfig.FTolerance))
    {
      return {MathUtils::Status::OK, anIter + 1, aX, aFx, aDfx};
    }

    if (aDfx == 0.0)
    {
      return {MathUtils::Status::NumericalError, anIter + 1, aX, aFx, aDfx};
    }

    aDx                = aFx / aDfx;
    const double aXNew = aX - *aDx;
    if (!std::isfinite(aXNew))
    {
      return {MathUtils::Status::NumericalError, anIter + 1, aX, aFx, aDfx};
    }
    if (anIter + 1 < theConfig.MaxIterations)
    {
      aX = aXNew;
    }
  }

  // Maximum iterations reached
  return {MathUtils::Status::MaxIterations, theConfig.MaxIterations, aX, aFx, aDfx};
}

//! Newton's method in a range. After a change of sign is found, a step out of bracket is replaced
//! by bisection. Ends when residual is within FTolerance or bracket is within XTolerance. Status is
//! NotConverged if point stops without a change of sign.
//!
//! @tparam Function type with Values(double theX, double& theF, double& theDf) method
//! @param theFunc function object providing value and derivative
//! @param theGuess initial guess for the root
//! @param theLower lower bound of search interval
//! @param theUpper upper bound of search interval
//! @param theConfig solver configuration
//! @return result containing root location and convergence status
template <typename Function>
MathUtils::ScalarResult NewtonBounded(Function&                theFunc,
                                      double                   theGuess,
                                      double                   theLower,
                                      double                   theUpper,
                                      const MathUtils::Config& theConfig = MathUtils::Config())
{
  MathUtils::ScalarResult aResult;

  if (!std::isfinite(theLower) || !std::isfinite(theUpper) || theLower == theUpper
      || !std::isfinite(theGuess) || !Utils::IsValidConfig(theConfig))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  if (theLower > theUpper)
  {
    std::swap(theLower, theUpper);
  }

  double aX   = MathUtils::Clamp(theGuess, theLower, theUpper);
  double aXLo = theLower;
  double aXHi = theUpper;

  double aFx  = 0.0;
  double aDfx = 0.0;
  double aFLo = 0.0;
  double aFHi = 0.0;
  double aDLo = 0.0;

  // Initialize bounds with function values
  aResult.Status = Utils::Evaluate(theFunc, aXLo, aFLo, aDLo);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }
  double aDHi    = 0.0;
  aResult.Status = Utils::Evaluate(theFunc, aXHi, aFHi, aDHi);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  if (std::abs(aFLo) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, aXLo, aFLo, aDLo};
  }
  if (std::abs(aFHi) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, aXHi, aFHi, aDHi};
  }

  const bool isBracketed = Utils::HaveDifferentSignBits(aFLo, aFHi);

  MathUtils::ScalarResult aLast;
  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    const MathUtils::Status aStatus = Utils::Evaluate(theFunc, aX, aFx, aDfx);
    if (aStatus != MathUtils::Status::OK)
    {
      aLast.Status       = aStatus;
      aLast.NbIterations = anIter + 1;
      return aLast;
    }
    aLast.Root       = aX;
    aLast.Value      = aFx;
    aLast.Derivative = aDfx;

    // Check convergence
    if (std::abs(aFx) <= theConfig.FTolerance)
    {
      return {MathUtils::Status::OK, anIter + 1, aX, aFx, aDfx};
    }

    if (isBracketed)
    {
      if (Utils::HaveDifferentSignBits(aFLo, aFx))
      {
        aXHi = aX;
        aFHi = aFx;
        aDHi = aDfx;
      }
      else
      {
        aXLo = aX;
        aFLo = aFx;
        aDLo = aDfx;
      }
    }

    const double aStep = aDfx != 0.0 ? -aFx / aDfx : 0.0;
    double       aXNew = aX + aStep;
    if (!isBracketed)
    {
      aXNew = MathUtils::Clamp(aXNew, aXLo, aXHi);
    }
    else if (!(aXNew > aXLo && aXNew < aXHi))
    {
      if (Utils::IsBracketClosed(aXLo, aXHi, theConfig.XTolerance))
      {
        const bool isLow = std::abs(aFLo) < std::abs(aFHi);
        return {MathUtils::Status::OK,
                anIter + 1,
                isLow ? aXLo : aXHi,
                isLow ? aFLo : aFHi,
                isLow ? aDLo : aDHi};
      }
      aXNew = Utils::Midpoint(aXLo, aXHi);
      if (aDfx != 0.0 && std::abs(aStep) <= theConfig.XTolerance)
      {
        // Make next step just across root, so that bracket closes around it.
        const double anAcross = aX + std::copysign(theConfig.XTolerance, aStep);
        if (anAcross > aXLo && anAcross < aXHi)
        {
          aXNew = anAcross;
        }
      }
    }

    if (aXNew == aX)
    {
      return {MathUtils::Status::NotConverged, anIter + 1, aX, aFx, aDfx};
    }
    if (anIter + 1 < theConfig.MaxIterations)
    {
      aX = aXNew;
    }
  }

  // Maximum iterations reached
  return {MathUtils::Status::MaxIterations, theConfig.MaxIterations, aX, aFx, aDfx};
}

//! Configuration of NewtonInBounds().
struct NewtonInBoundsConfig
{
  double   XTolerance    = 1.0e-10; //!< Largest last step of a converged solve; may be zero.
  uint32_t MaxIterations = 100;     //!< Largest number of iterations.
  //! Largest length of a Newton step; not limited if not set.
  std::optional<double> MaxStep;
  //! Largest |f(x)| of a root; if not set, see NewtonInBounds().
  std::optional<double> ResidualTolerance;
};

//! Damped Newton iteration in [theLower, theUpper], with bisection after a change of sign.
//! Status is NotConverged at a minimum of |f| above zero. Last evaluation is always at returned
//! point.
//!
//! @tparam Function type with bool Values(double theX, double& theF, double& theDF)
//! @param[in] theFunc function
//! @param[in] theGuess starting point, moved into range
//! @param[in] theLower lower bound, may be -infinity
//! @param[in] theUpper upper bound, may be +infinity or equal to lower one
//! @param[in] theConfig XTolerance, iteration limit, step limit and residual tolerance
//! @return OK, MaxIterations, NotConverged if point found is no root, CallbackError, NumericalError
//!         or InvalidInput
template <typename Function>
MathUtils::ScalarResult NewtonInBounds(Function&                   theFunc,
                                       double                      theGuess,
                                       double                      theLower,
                                       double                      theUpper,
                                       const NewtonInBoundsConfig& theConfig)
{
  // Range of ratio of two successive steps which indicates a repeated root.
  constexpr double THE_MIN_REPEATED_ROOT_RATIO = 0.3;
  constexpr double THE_MAX_REPEATED_ROOT_RATIO = 0.9;
  // Rounding moves a triple root by about cbrt(epsilon).
  static const double THE_REPEATED_ROOT_ERROR = std::cbrt(MathUtils::THE_EPSILON);

  const double aMaxStep = theConfig.MaxStep.value_or(std::numeric_limits<double>::infinity());

  MathUtils::ScalarResult aResult;
  if (std::isnan(theLower) || std::isnan(theUpper) || theLower > theUpper
      || !std::isfinite(theGuess) || !(theConfig.XTolerance >= 0.0) || theConfig.MaxIterations == 0
      || !(aMaxStep > 0.0 || (aMaxStep == 0.0 && theLower == theUpper)))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  double     aX = std::max(theLower, std::min(theUpper, theGuess));
  double     aF = 0.0, aDF = 0.0;
  double     aLastEvaluated = aX;
  const auto anEvaluate     = [&](double theX, double& theF, double& theDF) {
    aLastEvaluated = theX;
    aResult.Status = Utils::Evaluate(theFunc, theX, theF, theDF);
    return aResult.Status == MathUtils::Status::OK;
  };
  bool       isBracketed  = false;
  bool       isNearRoot   = false; // a Newton step within tolerance was found
  const auto hasSmallStep = [&]() {
    const double aTolerance =
      std::max(theConfig.XTolerance, THE_REPEATED_ROOT_ERROR * std::abs(aX));
    return std::abs(aF) <= std::abs(aDF) * aTolerance;
  };
  // After a failed evaluation last accepted point is returned.
  const auto aFail = [&]() {
    aResult.Root       = aX;
    aResult.Value      = aF;
    aResult.Derivative = aDF;
    return aResult;
  };
  // Stores current point as result.
  const auto aFinish = [&]() {
    if (aLastEvaluated != aX && !anEvaluate(aX, aF, aDF))
    {
      return aResult;
    }
    aResult.Root       = aX;
    aResult.Value      = aF;
    aResult.Derivative = aDF;
    // Derivative near a repeated root has a large rounding error, so an earlier small step is
    // enough.
    const bool isRoot = theConfig.ResidualTolerance.has_value()
                          ? std::abs(aF) <= *theConfig.ResidualTolerance
                          : aF == 0.0 || isBracketed || isNearRoot || hasSmallStep();
    aResult.Status    = isRoot ? MathUtils::Status::OK : MathUtils::Status::NotConverged;
    return aResult;
  };

  if (!anEvaluate(aX, aF, aDF))
  {
    return aResult;
  }

  double aNegative     = 0.0; // end of bracket with f < 0
  double aPositive     = 0.0; // end of bracket with f > 0
  double aPreviousStep = std::numeric_limits<double>::infinity();
  double aLastMove     = 0.0; // signed length of last step
  // Stores bracket of a sign change between aX and theNext.
  const auto aBracket = [&](double theNext) {
    isBracketed = true;
    aNegative   = aF < 0.0 ? aX : theNext;
    aPositive   = aF < 0.0 ? theNext : aX;
  };
  for (uint32_t anIteration = 0; anIteration < theConfig.MaxIterations; ++anIteration)
  {
    aResult.NbIterations = anIteration + 1;
    if (aF == 0.0)
    {
      return aFinish();
    }

    isNearRoot   = isNearRoot || hasSmallStep();
    double aStep = aDF != 0.0 ? -aF / aDF : 0.0;
    aStep        = std::max(-aMaxStep, std::min(aMaxStep, aStep));
    double aNext = std::max(theLower, std::min(theUpper, aX + aStep));
    if (isBracketed)
    {
      const double aLow  = std::min(aNegative, aPositive);
      const double aHigh = std::max(aNegative, aPositive);
      // A step within tolerance is final, even if it rounds to current end of bracket.
      const bool isSmall = aDF != 0.0 && std::abs(aStep) <= theConfig.XTolerance;
      aNext              = std::max(aLow, std::min(aHigh, aX + aStep));
      if (!isSmall
          && (aDF == 0.0 || !(aX + aStep > aLow && aX + aStep < aHigh)
              || std::abs(aStep) > 0.5 * aPreviousStep))
      {
        aNext = 0.5 * aLow + 0.5 * aHigh;
      }
      if (aNext == aX)
      {
        return aFinish();
      }
    }
    else if (aNext == aX || !std::isfinite(aNext))
    {
      // No descent direction: a stationary point, or step points out of range at its bound.
      return aFinish();
    }

    double aNextF = 0.0, aNextDF = 0.0;
    if (!anEvaluate(aNext, aNextF, aNextDF))
    {
      return aFail();
    }

    if (!isBracketed && Utils::IsStrictSignChange(aNextF, aF))
    {
      aBracket(aNext);
    }
    else if (!isBracketed)
    {
      // Halve step until residual decreases.
      while (!(std::abs(aNextF) < std::abs(aF)) && !isBracketed
             && std::abs(aNext - aX) > theConfig.XTolerance)
      {
        const double aHalf = 0.5 * aX + 0.5 * aNext;
        if (aHalf == aX || aHalf == aNext)
        {
          break;
        }
        aNext = aHalf;
        if (!anEvaluate(aNext, aNextF, aNextDF))
        {
          return aFail();
        }
        if (Utils::IsStrictSignChange(aNextF, aF))
        {
          aBracket(aNext);
        }
      }
      if (!isBracketed && !(std::abs(aNextF) < std::abs(aF)))
      {
        // Local minimum of |f| within tolerance.
        return aFinish();
      }
    }
    if (isBracketed)
    {
      (aNextF < 0.0 ? aNegative : aPositive) = aNext;
    }

    const double aPreviousMove = aLastMove;
    aLastMove                  = aNext - aX;
    aPreviousStep              = std::abs(aLastMove);
    aX                         = aNext;
    aF                         = aNextF;
    aDF                        = aNextDF;
    if (aPreviousStep <= theConfig.XTolerance)
    {
      if (!theConfig.ResidualTolerance.has_value() || std::abs(aF) <= *theConfig.ResidualTolerance
          || aPreviousStep == 0.0)
      {
        // Steps near a repeated root shrink by a constant factor: try sum of remaining geometric
        // series.
        const double aRatio = aPreviousMove != 0.0 ? aLastMove / aPreviousMove : 0.0;
        if (aF != 0.0 && aRatio > THE_MIN_REPEATED_ROOT_RATIO
            && aRatio < THE_MAX_REPEATED_ROOT_RATIO)
        {
          const double aLimit =
            std::max(theLower, std::min(theUpper, aX + aLastMove * aRatio / (1.0 - aRatio)));
          double aLimitF = 0.0, aLimitDF = 0.0;
          if (!anEvaluate(aLimit, aLimitF, aLimitDF))
          {
            return aFail();
          }
          if (std::abs(aLimitF) < std::abs(aF))
          {
            aX  = aLimit;
            aF  = aLimitF;
            aDF = aLimitDF;
          }
        }
        return aFinish();
      }
    }
  }

  // Point of last step has not been tested yet.
  const bool              isRoot = theConfig.ResidualTolerance.has_value()
                                     ? std::abs(aF) <= *theConfig.ResidualTolerance
                                     : aF == 0.0;
  const MathUtils::Status aStatus =
    isRoot ? MathUtils::Status::OK : MathUtils::Status::MaxIterations;
  return {aStatus, theConfig.MaxIterations, aX, aF, aDF};
}

} // namespace MathRoot

#endif // _MathRoot_Newton_HeaderFile
