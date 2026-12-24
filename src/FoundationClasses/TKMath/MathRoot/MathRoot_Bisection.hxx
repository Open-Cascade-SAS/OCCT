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

#ifndef _MathRoot_Bisection_HeaderFile
#define _MathRoot_Bisection_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathRoot_Utils.hxx>

#include <cmath>

namespace MathRoot
{

//! Bisection for a continuous function with a valid bracket.
//! Ends when residual is within FTolerance, bracket is within XTolerance, or no number is left
//! between its ends.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to find root of
//! @param theLower lower bound of bracket
//! @param theUpper upper bound of bracket
//! @param theConfig solver configuration
//! @return result containing root location and convergence status
template <typename Function>
MathUtils::ScalarResult Bisection(Function&                theFunc,
                                  double                   theLower,
                                  double                   theUpper,
                                  const MathUtils::Config& theConfig = MathUtils::Config())
{
  MathUtils::ScalarResult aResult;

  if (!Utils::IsValidBounds(theLower, theUpper) || !Utils::IsValidConfig(theConfig))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  double aA  = theLower;
  double aB  = theUpper;
  double aFa = 0.0;
  double aFb = 0.0;

  // Evaluate at endpoints
  aResult.Status = Utils::Evaluate(theFunc, aA, aFa);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }
  aResult.Status = Utils::Evaluate(theFunc, aB, aFb);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  if (std::abs(aFa) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, aA, aFa, {}};
  }
  if (std::abs(aFb) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, aB, aFb, {}};
  }

  if (!Utils::HaveDifferentSignBits(aFa, aFb))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  MathUtils::ScalarResult aLast;
  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    const double aM  = Utils::Midpoint(aA, aB);
    double       aFm = 0.0;

    const MathUtils::Status aStatus = Utils::Evaluate(theFunc, aM, aFm);
    if (aStatus != MathUtils::Status::OK)
    {
      aLast.Status       = aStatus;
      aLast.NbIterations = anIter + 1;
      return aLast;
    }
    aLast.Root  = aM;
    aLast.Value = aFm;

    // Check convergence on function value
    if (std::abs(aFm) <= theConfig.FTolerance)
    {
      return {MathUtils::Status::OK, anIter + 1, aM, aFm, {}};
    }

    if (Utils::IsBracketClosed(aA, aB, theConfig.XTolerance))
    {
      return {MathUtils::Status::OK, anIter + 1, aM, aFm, {}};
    }

    if (Utils::HaveDifferentSignBits(aFa, aFm))
    {
      aB  = aM;
      aFb = aFm;
    }
    else
    {
      aA  = aM;
      aFa = aFm;
    }
  }

  // Maximum iterations reached
  const bool isA = std::abs(aFa) <= std::abs(aFb);
  return {MathUtils::Status::MaxIterations,
          theConfig.MaxIterations,
          isA ? aA : aB,
          isA ? aFa : aFb,
          {}};
}

//! Newton steps, replaced by bisection if they leave bracket or shrink too slowly.
//! Stop conditions are those of Bisection().
//!
//! @tparam Function type with Values(double theX, double& theF, double& theDf) method
//! @param theFunc function with value and derivative
//! @param theLower lower bound of bracket
//! @param theUpper upper bound of bracket
//! @param theConfig solver configuration
//! @return result containing root location and convergence status
template <typename Function>
MathUtils::ScalarResult BisectionNewton(Function&                theFunc,
                                        double                   theLower,
                                        double                   theUpper,
                                        const MathUtils::Config& theConfig = MathUtils::Config())
{
  MathUtils::ScalarResult aResult;

  if (!Utils::IsValidBounds(theLower, theUpper) || !Utils::IsValidConfig(theConfig))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  double aA  = theLower;
  double aB  = theUpper;
  double aFa = 0.0;
  double aFb = 0.0;
  double aDa = 0.0;

  // Evaluate at endpoints
  aResult.Status = Utils::Evaluate(theFunc, aA, aFa, aDa);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }
  double aDb     = 0.0;
  aResult.Status = Utils::Evaluate(theFunc, aB, aFb, aDb);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  if (std::abs(aFa) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, aA, aFa, aDa};
  }
  if (std::abs(aFb) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, aB, aFb, aDb};
  }

  if (!Utils::HaveDifferentSignBits(aFa, aFb))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  // Start from midpoint
  double aX   = Utils::Midpoint(aA, aB);
  double aFx  = 0.0;
  double aDfx = 0.0;
  // Length of step before last one; a Newton step must at least halve it.
  double aPreviousStep = std::abs(aB - aA);
  double aLastStep     = aPreviousStep;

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

    if (Utils::HaveDifferentSignBits(aFa, aFx))
    {
      aB  = aX;
      aFb = aFx;
      aDb = aDfx;
    }
    else
    {
      aA  = aX;
      aFa = aFx;
      aDa = aDfx;
    }

    // A closed bracket is accepted with any residual; a small Newton step alone is not accepted.
    if (Utils::IsBracketClosed(aA, aB, theConfig.XTolerance))
    {
      const bool isA = std::abs(aFa) < std::abs(aFb);
      return {MathUtils::Status::OK, anIter + 1, isA ? aA : aB, isA ? aFa : aFb, isA ? aDa : aDb};
    }

    // Try Newton step
    double aXNew = Utils::Midpoint(aA, aB);
    if (aDfx != 0.0)
    {
      const double aStep    = -aFx / aDfx;
      const double aNewtonX = aX + aStep;
      if (std::isfinite(aNewtonX) && aNewtonX > aA && aNewtonX < aB
          && std::abs(aStep) <= 0.5 * aPreviousStep)
      {
        if (std::abs(aStep) > theConfig.XTolerance)
        {
          aXNew = aNewtonX;
        }
        else
        {
          // Make next step just across root, so that bracket closes around it.
          const double anAcross = aX + std::copysign(theConfig.XTolerance, aStep);
          if (anAcross > aA && anAcross < aB)
          {
            aXNew = anAcross;
          }
        }
      }
    }
    aPreviousStep = aLastStep;
    aLastStep     = std::abs(aXNew - aX);

    if (anIter + 1 < theConfig.MaxIterations)
    {
      aX = aXNew;
    }
  }

  // Maximum iterations reached
  return {MathUtils::Status::MaxIterations, theConfig.MaxIterations, aX, aFx, aDfx};
}

} // namespace MathRoot

#endif // _MathRoot_Bisection_HeaderFile
