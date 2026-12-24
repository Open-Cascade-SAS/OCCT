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

#ifndef _MathRoot_Secant_HeaderFile
#define _MathRoot_Secant_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathRoot_Utils.hxx>

#include <cmath>

namespace MathRoot
{

//! Secant method from two initial points. Ends when residual is within FTolerance; XTolerance is
//! not used.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function object providing only value
//! @param theX0 first initial point
//! @param theX1 second initial point (different from theX0)
//! @param theConfig solver configuration
//! @return result containing root location and convergence status
template <typename Function>
MathUtils::ScalarResult Secant(Function&                theFunc,
                               double                   theX0,
                               double                   theX1,
                               const MathUtils::Config& theConfig = MathUtils::Config())
{
  MathUtils::ScalarResult aResult;

  if (!std::isfinite(theX0) || !std::isfinite(theX1) || theX0 == theX1
      || !Utils::IsValidConfig(theConfig))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  double aX0 = theX0;
  double aX1 = theX1;
  double aF0 = 0.0;
  double aF1 = 0.0;

  // Evaluate at initial points
  aResult.Status = Utils::Evaluate(theFunc, aX0, aF0);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }
  aResult.Status = Utils::Evaluate(theFunc, aX1, aF1);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  if (std::abs(aF0) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, aX0, aF0, {}};
  }

  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    // Check convergence
    if (std::abs(aF1) <= theConfig.FTolerance)
    {
      return {MathUtils::Status::OK, anIter + 1, aX1, aF1, {}};
    }

    // Secant step
    const double aDenom = aF1 - aF0;
    if (!std::isfinite(aDenom) || aDenom == 0.0)
    {
      return {MathUtils::Status::NumericalError, anIter + 1, aX1, aF1, {}};
    }

    const double aXNew = aX1 - (aF1 / aDenom) * (aX1 - aX0);
    if (!std::isfinite(aXNew))
    {
      return {MathUtils::Status::NumericalError, anIter + 1, aX1, aF1, {}};
    }

    if (aXNew == aX1)
    {
      return {MathUtils::Status::NotConverged, anIter + 1, aX1, aF1, {}};
    }

    // Update for next iteration
    aX0 = aX1;
    aF0 = aF1;
    aX1 = aXNew;

    const MathUtils::Status aStatus = Utils::Evaluate(theFunc, aX1, aF1);
    if (aStatus != MathUtils::Status::OK)
    {
      return {aStatus, anIter + 1, aX0, aF0, {}};
    }
  }

  // Point of last step has not been tested yet.
  aResult.Status = std::abs(aF1) <= theConfig.FTolerance ? MathUtils::Status::OK
                                                         : MathUtils::Status::MaxIterations;
  return {aResult.Status, theConfig.MaxIterations, aX1, aF1, {}};
}

//! Secant method with automatic initial points.
//! Second point is next to initial guess.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function object providing only value
//! @param theX0 initial guess
//! @param theConfig solver configuration
//! @param theFirstStep distance of second point, relative to theX0 if |theX0| > 1; it must be small
//!   compared with features of function
//! @return result containing root location and convergence status; InvalidInput if second point is
//!   not finite or is equal to first one
template <typename Function>
MathUtils::ScalarResult SecantAuto(Function&                theFunc,
                                   double                   theX0,
                                   const MathUtils::Config& theConfig    = MathUtils::Config(),
                                   double                   theFirstStep = 0.01)
{
  const double aX1 = theX0 + (std::abs(theX0) > 1.0 ? theFirstStep * theX0 : theFirstStep);
  if (!std::isfinite(aX1) || aX1 == theX0)
  {
    MathUtils::ScalarResult aResult;
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }
  return Secant(theFunc, theX0, aX1, theConfig);
}

} // namespace MathRoot

#endif // _MathRoot_Secant_HeaderFile
