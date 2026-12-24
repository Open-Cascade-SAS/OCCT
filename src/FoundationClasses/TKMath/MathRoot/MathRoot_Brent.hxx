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

#ifndef _MathRoot_Brent_HeaderFile
#define _MathRoot_Brent_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathRoot_Utils.hxx>

#include <cmath>
#include <limits>

namespace MathRoot
{

//! Configuration of Brent() with a relative tolerance on root.
struct BrentConfig : MathUtils::Config
{
  //! Stops when half bracket is not above 2 * RelativeStep * |x| + XTolerance / 2.
  double RelativeStep = std::numeric_limits<double>::epsilon();
};

namespace Utils
{

//! Brent() for a bracket whose end values are known.
//! @param[in] theEvaluate function object Status(double theX, double& theF); a status which is not
//! OK ends iterations and is returned
//! @param[in] theA first end of bracket
//! @param[in] theFa value at theA, finite
//! @param[in] theB second end of bracket
//! @param[in] theFb value at theB, finite, its sign differs from that of theFa
//! @param[in] theConfig tolerances and iteration limit
template <typename TheEvaluator>
MathUtils::ScalarResult BrentLoop(TheEvaluator&&     theEvaluate,
                                  double             theA,
                                  double             theFa,
                                  double             theB,
                                  double             theFb,
                                  const BrentConfig& theConfig)
{
  double aA  = theA;
  double aB  = theB;
  double aC  = theB;
  double aFa = theFa;
  double aFb = theFb;
  double aFc = theFb;
  double aD  = 0.0;
  double anE = 0.0;

  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    if (!Utils::HaveDifferentSignBits(aFb, aFc))
    {
      aC  = aA;
      aFc = aFa;
      aD  = aB - aA;
      anE = aD;
    }
    if (std::abs(aFc) < std::abs(aFb))
    {
      aA  = aB;
      aB  = aC;
      aC  = aA;
      aFa = aFb;
      aFb = aFc;
      aFc = aFa;
    }

    const double aTol = 2.0 * theConfig.RelativeStep * std::abs(aB) + 0.5 * theConfig.XTolerance;
    const double aXm  = Utils::Midpoint(aC, -aB);
    if (std::abs(aXm) <= aTol || std::abs(aFb) <= theConfig.FTolerance)
    {
      return {MathUtils::Status::OK, anIter + 1, aB, aFb, {}};
    }

    if (std::abs(anE) >= aTol && std::abs(aFa) > std::abs(aFb))
    {
      const double aS = aFb / aFa;
      double       aP = 0.0;
      double       aQ = 0.0;
      if (aA == aC)
      {
        aP = 2.0 * aXm * aS;
        aQ = 1.0 - aS;
      }
      else
      {
        aQ              = aFa / aFc;
        const double aR = aFb / aFc;
        aP              = aS * (2.0 * aXm * aQ * (aQ - aR) - (aB - aA) * (aR - 1.0));
        aQ              = (aQ - 1.0) * (aR - 1.0) * (aS - 1.0);
      }
      if (aP > 0.0)
      {
        aQ = -aQ;
      }
      aP                 = std::abs(aP);
      const double aMin1 = 3.0 * aXm * aQ - std::abs(aTol * aQ);
      const double aMin2 = std::abs(anE * aQ);
      if (2.0 * aP < (aMin1 < aMin2 ? aMin1 : aMin2))
      {
        anE = aD;
        aD  = aP / aQ;
      }
      else
      {
        aD  = aXm;
        anE = aD;
      }
    }
    else
    {
      aD  = aXm;
      anE = aD;
    }

    aA  = aB;
    aFa = aFb;
    if (std::abs(aD) > aTol)
    {
      aB += aD;
    }
    else
    {
      aB += aXm > 0.0 ? std::abs(aTol) : -std::abs(aTol);
    }

    const MathUtils::Status aStatus =
      std::isfinite(aB) ? theEvaluate(aB, aFb) : MathUtils::Status::NumericalError;
    if (aStatus != MathUtils::Status::OK)
    {
      return {aStatus, anIter + 1, aA, aFa, {}};
    }
  }

  // Point of last step has not been tested yet.
  const MathUtils::Status aStatus = std::abs(aFb) <= theConfig.FTolerance
                                      ? MathUtils::Status::OK
                                      : MathUtils::Status::MaxIterations;
  return {aStatus, theConfig.MaxIterations, aB, aFb, {}};
}

} // namespace Utils

//! Brent's method for a continuous function with a valid bracket. Ends when residual or bracket is
//! within its tolerance.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to find root of
//! @param theLower lower bound of bracket (f(theLower) and f(theUpper) must have opposite signs)
//! @param theUpper upper bound of bracket
//! @param theConfig solver configuration
//! @return result containing root location and convergence status
template <typename Function>
MathUtils::ScalarResult Brent(Function&          theFunc,
                              double             theLower,
                              double             theUpper,
                              const BrentConfig& theConfig)
{
  MathUtils::ScalarResult aResult;

  if (!Utils::IsValidBounds(theLower, theUpper) || !Utils::IsValidConfig(theConfig))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  double aFa = 0.0;
  double aFb = 0.0;

  aResult.Status = Utils::Evaluate(theFunc, theLower, aFa);
  if (aResult.Status == MathUtils::Status::OK)
  {
    aResult.Status = Utils::Evaluate(theFunc, theUpper, aFb);
  }
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  if (std::abs(aFa) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, theLower, aFa, {}};
  }
  if (std::abs(aFb) <= theConfig.FTolerance)
  {
    return {MathUtils::Status::OK, 0, theUpper, aFb, {}};
  }
  if (!Utils::HaveDifferentSignBits(aFa, aFb))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  return Utils::BrentLoop(
    [&](double theX, double& theF) { return Utils::Evaluate(theFunc, theX, theF); },
    theLower,
    aFa,
    theUpper,
    aFb,
    theConfig);
}

//! Brent() with default RelativeStep.
//! @tparam Function type with bool Value(double theX, double& theF)
//! @param[in] theConfig XTolerance, FTolerance and iteration limit
//! @return InvalidInput if bounds are not ordered or function does not change sign
template <typename Function>
MathUtils::ScalarResult Brent(Function&                theFunc,
                              double                   theLower,
                              double                   theUpper,
                              const MathUtils::Config& theConfig = MathUtils::Config())
{
  BrentConfig aConfig;
  static_cast<MathUtils::Config&>(aConfig) = theConfig;
  return Brent(theFunc, theLower, theUpper, aConfig);
}

} // namespace MathRoot

#endif // _MathRoot_Brent_HeaderFile
