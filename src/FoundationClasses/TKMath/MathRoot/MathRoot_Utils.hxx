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

#ifndef _MathRoot_Utils_HeaderFile
#define _MathRoot_Utils_HeaderFile

#include <MathUtils_Core.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Types.hxx>

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

namespace MathRoot
{
using MathUtils::Config;
using MathUtils::ScalarResult;
using MathUtils::Status;
using MathUtils::THE_PI;

namespace Utils
{

//! True if configuration is usable; only MaxIterations, XTolerance and FTolerance are read.
inline bool IsValidConfig(const MathUtils::Config& theConfig)
{
  return theConfig.MaxIterations > 0 && std::isfinite(theConfig.XTolerance)
         && theConfig.XTolerance > 0.0 && std::isfinite(theConfig.FTolerance)
         && theConfig.FTolerance >= 0.0;
}

//! Return true when bounds form a finite, non-empty ordered interval.
inline bool IsValidBounds(double theLower, double theUpper)
{
  return std::isfinite(theLower) && std::isfinite(theUpper) && theLower < theUpper;
}

//! True if sign bits differ; use IsStrictSignChange() if a value can be zero.
inline bool HaveDifferentSignBits(double theFirst, double theSecond)
{
  return std::signbit(theFirst) != std::signbit(theSecond);
}

//! True if both are non-zero with opposite signs (no product, which could underflow).
inline bool IsStrictSignChange(double theFirst, double theSecond)
{
  return (theFirst < 0.0 && theSecond > 0.0) || (theFirst > 0.0 && theSecond < 0.0);
}

//! Compute a midpoint without overflowing when the endpoints have extreme magnitudes.
inline double Midpoint(double theFirst, double theSecond)
{
  return 0.5 * theFirst + 0.5 * theSecond;
}

//! True if bracket is within 2 * theXTolerance or holds no other number.
inline bool IsBracketClosed(double theFirst, double theSecond, double theXTolerance)
{
  if (0.5 * std::abs(theSecond - theFirst) <= theXTolerance)
  {
    return true;
  }
  const double aMiddle = Midpoint(theFirst, theSecond);
  return aMiddle == theFirst || aMiddle == theSecond;
}

//! Evaluates value of a function.
//! @tparam Function type with Value(double theX, double& theF) method
//! @return OK, CallbackError, or NumericalError if value is not finite
template <typename Function>
MathUtils::Status Evaluate(Function& theFunc, double theX, double& theF)
{
  if (!theFunc.Value(theX, theF))
  {
    return MathUtils::Status::CallbackError;
  }
  return std::isfinite(theF) ? MathUtils::Status::OK : MathUtils::Status::NumericalError;
}

//! Evaluates value and derivative of a function.
//! @tparam Function type with Values(double theX, double& theF, double& theDF) method
//! @return OK, CallbackError, or NumericalError if one of two numbers is not finite
template <typename Function>
MathUtils::Status Evaluate(Function& theFunc, double theX, double& theF, double& theDF)
{
  if (!theFunc.Values(theX, theF, theDF))
  {
    return MathUtils::Status::CallbackError;
  }
  return std::isfinite(theF) && std::isfinite(theDF) ? MathUtils::Status::OK
                                                     : MathUtils::Status::NumericalError;
}

//! Compute how many periodic representatives starting at theFirst lie in an upper-bounded domain.
//! @param[in] theFirst first representative, already mapped to the domain lower bound
//! @param[in] theUpper domain upper bound
//! @param[in] thePeriod positive period
//! @param[in] theTolerance tolerance applied at the upper bound
//! @param[in] theExcludeUpperTolerance true to stop before upper-tolerance; false to include
//! upper+tolerance
//! @return number of periodic roots, no value if inputs, count, or floating-point step cannot be
//! represented safely
inline std::optional<size_t> ComputePeriodicRootCount(double theFirst,
                                                      double theUpper,
                                                      double thePeriod,
                                                      double theTolerance,
                                                      bool   theExcludeUpperTolerance)
{
  constexpr size_t THE_MAX_COUNT = std::numeric_limits<size_t>::max();

  if (!std::isfinite(theFirst) || !std::isfinite(theUpper) || !std::isfinite(thePeriod)
      || thePeriod <= 0.0 || !std::isfinite(theTolerance) || theTolerance < 0.0)
  {
    return std::nullopt;
  }

  const double aLimit =
    theExcludeUpperTolerance ? theUpper - theTolerance : theUpper + theTolerance;
  if (!std::isfinite(aLimit))
  {
    return std::nullopt;
  }
  if (theExcludeUpperTolerance ? theFirst >= aLimit : theFirst > aLimit)
  {
    return 0;
  }

  const long double aSpan = static_cast<long double>(aLimit) - theFirst;
  const long double aCount =
    theExcludeUpperTolerance ? std::ceil(aSpan / thePeriod) : std::floor(aSpan / thePeriod) + 1.0L;
  if (aCount < 1.0L || aCount >= static_cast<long double>(THE_MAX_COUNT))
  {
    return std::nullopt;
  }
  size_t       aNbRoots   = static_cast<size_t>(aCount);
  const double anEstimate = theFirst + static_cast<double>(aNbRoots - 1) * thePeriod;
  if (theExcludeUpperTolerance ? anEstimate >= aLimit : anEstimate > aLimit)
  {
    --aNbRoots;
  }
  const double aNext        = theFirst + static_cast<double>(aNbRoots) * thePeriod;
  const bool   isNextInside = theExcludeUpperTolerance ? aNext < aLimit : aNext <= aLimit;
  if (aNbRoots < THE_MAX_COUNT - 1 && isNextInside)
  {
    ++aNbRoots;
  }
  if (aNbRoots < 2)
  {
    return aNbRoots;
  }

  // Period must be large enough to change first root and last but one root.
  const double aLast     = theFirst + static_cast<double>(aNbRoots - 1) * thePeriod;
  const double aPrevious = theFirst + static_cast<double>(aNbRoots - 2) * thePeriod;
  if (theFirst + thePeriod <= theFirst || !std::isfinite(aLast) || aLast <= aPrevious)
  {
    return std::nullopt;
  }
  return aNbRoots;
}

} // namespace Utils
} // namespace MathRoot

#endif // _MathRoot_Utils_HeaderFile
