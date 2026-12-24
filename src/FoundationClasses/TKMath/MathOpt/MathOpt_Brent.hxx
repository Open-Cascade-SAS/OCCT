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

#ifndef _MathOpt_Brent_HeaderFile
#define _MathOpt_Brent_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_Bracket.hxx>
#include <MathOpt_Utils.hxx>

#include <cmath>
#include <optional>

//! Optimization algorithms for scalar and vector functions.
namespace MathOpt
{
using MathUtils::Config;
using MathUtils::ScalarResult;
using MathUtils::Status;

namespace Utils
{
//! Default absolute tolerance of BrentConfig, smallest step near x = 0.
inline constexpr double THE_BRENT_ABSOLUTE_TOLERANCE = MathUtils::THE_ZERO_TOL / 10.0;
} // namespace Utils

//! Configuration of Brent() with a chosen starting point. Iteration stops when minimum is known
//! within 2 * (XTolerance * |x| + AbsoluteTolerance). Other tolerances are not read.
struct BrentConfig : Config
{
  //! Point inside range at which search starts; a golden section point by default.
  std::optional<double> InitialPoint;
  //! Value of function at InitialPoint, if already known; not allowed without InitialPoint.
  std::optional<double> InitialValue;
  double                AbsoluteTolerance = Utils::THE_BRENT_ABSOLUTE_TOLERANCE;
};

//! Brent() from a chosen starting point, with an absolute tolerance.
template <typename Function>
ScalarResult Brent(Function&          theFunc,
                   double             theLower,
                   double             theUpper,
                   const BrentConfig& theConfig)
{
  ScalarResult aResult;

  if (!theConfig.IsValid() || !std::isfinite(theLower) || !std::isfinite(theUpper)
      || theLower > theUpper || (theLower == theUpper && !theConfig.InitialPoint.has_value()))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  double aA = theLower;
  double aB = theUpper;

  // Initial point using golden section
  double aX = theConfig.InitialPoint.value_or(aA + MathUtils::THE_GOLDEN_SECTION * (aB - aA));
  if (!(aX >= aA && aX <= aB) || !(theConfig.AbsoluteTolerance >= 0.0)
      || (theConfig.InitialValue
          && (!theConfig.InitialPoint || !std::isfinite(*theConfig.InitialValue))))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  double aW = aX;
  double aV = aX;

  double       aFx = theConfig.InitialValue.value_or(0.0);
  const Status aValueStatus =
    theConfig.InitialValue.has_value() ? Status::OK : Utils::ValueStatus(theFunc, aX, aFx);
  if (aValueStatus != Status::OK)
  {
    aResult.Status = aValueStatus;
    return aResult;
  }
  double aFw = aFx;
  double aFv = aFx;

  double aD = 0.0; // Current step
  double aE = 0.0; // Previous step

  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    const double aXm   = 0.5 * (aA + aB);
    const double aTol1 = theConfig.XTolerance * std::abs(aX) + theConfig.AbsoluteTolerance;
    const double aTol2 = 2.0 * aTol1;

    aResult.NbIterations = anIter + 1;

    // Check convergence
    if (std::abs(aX - aXm) <= (aTol2 - 0.5 * (aB - aA)))
    {
      aResult.Status = Status::OK;
      aResult.Root   = aX;
      aResult.Value  = aFx;
      return aResult;
    }

    double aU            = 0.0;
    bool   aUseParabolic = false;

    // Try parabolic interpolation if step is large enough
    if (std::abs(aE) > aTol1)
    {
      // Parabolic fit through x, w, v
      const double aR = (aX - aW) * (aFx - aFv);
      double       aQ = (aX - aV) * (aFx - aFw);
      double       aP = (aX - aV) * aQ - (aX - aW) * aR;
      aQ              = 2.0 * (aQ - aR);

      if (aQ > 0.0)
      {
        aP = -aP;
      }
      else
      {
        aQ = -aQ;
      }

      const double aETmp = aE;
      aE                 = aD;

      // Check if parabolic step is acceptable
      if (std::abs(aP) < std::abs(0.5 * aQ * aETmp) && aP > aQ * (aA - aX) && aP < aQ * (aB - aX))
      {
        aD = aP / aQ;
        aU = aX + aD;

        // Don't evaluate too close to bounds
        if ((aU - aA) < aTol2 || (aB - aU) < aTol2)
        {
          aD = MathUtils::SignTransfer(aTol1, aXm - aX);
        }
        aUseParabolic = true;
      }
    }

    if (!aUseParabolic)
    {
      // Golden section step
      aE = (aX < aXm) ? (aB - aX) : (aA - aX);
      aD = MathUtils::THE_GOLDEN_SECTION * aE;
    }

    // Ensure step is at least aTol1
    if (std::abs(aD) >= aTol1)
    {
      aU = aX + aD;
    }
    else
    {
      aU = aX + MathUtils::SignTransfer(aTol1, aD);
    }

    double       aFu          = 0.0;
    const Status aTrialStatus = Utils::ValueStatus(theFunc, aU, aFu);
    if (aTrialStatus != Status::OK)
    {
      aResult.Status = aTrialStatus;
      aResult.Root   = aX;
      aResult.Value  = aFx;
      return aResult;
    }

    // Update bracket and best points
    if (aFu <= aFx)
    {
      if (aU < aX)
      {
        aB = aX;
      }
      else
      {
        aA = aX;
      }

      aV  = aW;
      aW  = aX;
      aX  = aU;
      aFv = aFw;
      aFw = aFx;
      aFx = aFu;
    }
    else
    {
      if (aU < aX)
      {
        aA = aU;
      }
      else
      {
        aB = aU;
      }

      if (aFu <= aFw || aW == aX)
      {
        aV  = aW;
        aW  = aU;
        aFv = aFw;
        aFw = aFu;
      }
      else if (aFu <= aFv || aV == aX || aV == aW)
      {
        aV  = aU;
        aFv = aFu;
      }
    }
  }

  // Maximum iterations reached
  aResult.Status = Status::MaxIterations;
  aResult.Root   = aX;
  aResult.Value  = aFx;
  return aResult;
}

//! Brent minimization in [theLower, theUpper]; converges for unimodal functions.
//!
//! @tparam Function type with bool Value(double theX, double& theF)
//! @param[in] theFunc function
//! @param[in] theLower lower bound
//! @param[in] theUpper upper bound
//! @param[in] theConfig XTolerance (relative) and iteration limit
//! @return location and value of minimum
template <typename Function>
ScalarResult Brent(Function&     theFunc,
                   double        theLower,
                   double        theUpper,
                   const Config& theConfig = Config())
{
  BrentConfig aConfig;
  static_cast<Config&>(aConfig) = theConfig;
  return Brent(theFunc, theLower, theUpper, aConfig);
}

//! Brackets a minimum and refines it by Brent().
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to minimize
//! @param theGuess initial guess
//! @param theStep initial step size for bracket search
//! @param theConfig solver configuration; MaxIterations limits bracket search and Brent()
//!   separately
//! @return result containing minimum location and value
template <typename Function>
ScalarResult BrentWithBracket(Function&     theFunc,
                              double        theGuess,
                              double        theStep   = 1.0,
                              const Config& theConfig = Config())
{
  ScalarResult aResult;

  if (!theConfig.IsValid() || !std::isfinite(theGuess) || !std::isfinite(theStep) || theStep == 0.0
      || !std::isfinite(theGuess + theStep))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  // Try to bracket minimum
  MathUtils::MinBracketOptions aBracketOptions;
  aBracketOptions.MaxIterations = theConfig.MaxIterations;
  const MathUtils::MinBracketResult aBracket =
    MathUtils::BracketMinimum(theFunc, theGuess, theGuess + theStep, aBracketOptions);

  if (!aBracket.IsDone())
  {
    aResult.Status = aBracket.Status;
    return aResult;
  }
  if (!std::isfinite(aBracket.A) || !std::isfinite(aBracket.C) || aBracket.A == aBracket.C)
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }

  // Search starts at middle point of bracket, whose value is known.
  BrentConfig aConfig;
  static_cast<Config&>(aConfig) = theConfig;
  aConfig.InitialPoint          = aBracket.B;
  aConfig.InitialValue          = aBracket.Fb;
  return Brent(theFunc, aBracket.A, aBracket.C, aConfig);
}

} // namespace MathOpt

#endif // _MathOpt_Brent_HeaderFile
