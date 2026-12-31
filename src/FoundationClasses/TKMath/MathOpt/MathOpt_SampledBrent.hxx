// Copyright (c) 2026 OPEN CASCADE SAS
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

#ifndef _MathOpt_SampledBrent_HeaderFile
#define _MathOpt_SampledBrent_HeaderFile

#include <MathOpt_Brent.hxx>
#include <NCollection_LocalArray.hxx>

#include <algorithm>
#include <cmath>
#include <limits>

namespace MathOpt
{

//! Global 1D minimization: Brent() around each local minimum of uniform samples.
//! A minimum narrower than sampling step can be missed.
//!
//! @code
//! auto aFunc = MathUtils::MakeScalar([&](double theX, double& theValue) {
//!   theValue = std::sin(theX);
//!   return true;
//! });
//! const MathUtils::ScalarResult aMin = MathOpt::SampledBrent(aFunc, 0.0, 10.0, 16);
//! @endcode
//!
//! @tparam Function type with bool Value(double theX, double& theValue) method
//! @param[in] theFunc function to minimize; points where it fails are skipped
//! @param[in] theLower lower bound of interval
//! @param[in] theUpper upper bound of interval, above theLower
//! @param[in] theNbSteps number of sampling steps, at least 2 are used
//! @param[in] theConfig XTolerance (relative) and iteration limit of each refinement
//! @return best point and its value, number of refinements in NbIterations; InvalidInput for a bad
//!   interval or configuration; NumericalError if function fails at all samples
template <typename Function>
ScalarResult SampledBrent(Function&     theFunc,
                          const double  theLower,
                          const double  theUpper,
                          const size_t  theNbSteps,
                          const Config& theConfig = Config())
{
  ScalarResult aResult;
  if (!std::isfinite(theLower) || !std::isfinite(theUpper) || !(theLower < theUpper)
      || !theConfig.IsValid())
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  const size_t aNbUsed = std::max<size_t>(theNbSteps, 2);
  const double aStep   = (theUpper - theLower) / static_cast<double>(aNbUsed);
  const auto   aPoint  = [&](const size_t theIndex) {
    return theIndex == aNbUsed ? theUpper : theLower + static_cast<double>(theIndex) * aStep;
  };

  constexpr double THE_FAILED = std::numeric_limits<double>::infinity();

  NCollection_LocalArray<double, 64> aValues(aNbUsed + 1);
  double                             aBestX     = theLower;
  double                             aBestValue = THE_FAILED;
  for (size_t i = 0; i <= aNbUsed; ++i)
  {
    const double aX     = aPoint(i);
    double       aValue = 0.0;
    aValues[i]          = theFunc.Value(aX, aValue) && std::isfinite(aValue) ? aValue : THE_FAILED;
    if (aValues[i] < aBestValue)
    {
      aBestValue = aValues[i];
      aBestX     = aX;
    }
  }
  if (aBestValue == THE_FAILED)
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }

  BrentConfig aConfig;
  static_cast<Config&>(aConfig) = theConfig;
  for (size_t i = 0; i <= aNbUsed; ++i)
  {
    // Strict on left side only, so that a flat run of samples is refined once.
    if (aValues[i] == THE_FAILED || (i > 0 && !(aValues[i] < aValues[i - 1]))
        || (i < aNbUsed && !(aValues[i] <= aValues[i + 1])))
    {
      continue;
    }
    aConfig.InitialPoint = aPoint(i);
    aConfig.InitialValue = aValues[i];
    const ScalarResult aLocal =
      Brent(theFunc, aPoint(i > 0 ? i - 1 : 0), aPoint(std::min(i + 1, aNbUsed)), aConfig);
    ++aResult.NbIterations;
    if (aLocal.Root.has_value() && aLocal.Value.has_value() && *aLocal.Value < aBestValue)
    {
      aBestValue = *aLocal.Value;
      aBestX     = *aLocal.Root;
    }
  }

  aResult.Status = Status::OK;
  aResult.Root   = aBestX;
  aResult.Value  = aBestValue;
  return aResult;
}

} // namespace MathOpt

#endif // _MathOpt_SampledBrent_HeaderFile
