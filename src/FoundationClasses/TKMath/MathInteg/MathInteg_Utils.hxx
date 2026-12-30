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

#ifndef _MathInteg_Utils_HeaderFile
#define _MathInteg_Utils_HeaderFile

#include <MathUtils_Gauss.hxx>
#include <MathUtils_Types.hxx>

#include <algorithm>
#include <cmath>
#include <optional>

namespace MathInteg
{

//! Largest Gauss order: fixed rules clamp to it, adaptive ones return InvalidInput.
inline constexpr size_t THE_GAUSS_MAX_ORDER =
  static_cast<size_t>(MathUtils::THE_GAUSS_TABLE_MAX_ORDER);

namespace Utils
{

//! Handles invalid, equal and swapped bounds of a quadrature rule.
//! @param[in] theLower lower bound
//! @param[in] theUpper upper bound
//! @param[in] theIsValidConfig false if another argument of rule is invalid
//! @param[in] theIntegrateSwapped callable returning integral from theUpper to theLower
//! @return InvalidInput for an invalid argument or a non-finite bound or length, zero with zero
//!         error for equal bounds, negated integral of swapped bounds if theLower > theUpper; no
//!         value if theLower < theUpper
//! @tparam Result IntegResult or a structure derived from it
template <typename Result = MathUtils::IntegResult, typename IntegrateSwapped>
std::optional<Result> IntegrateSpecialBounds(const double            theLower,
                                             const double            theUpper,
                                             const bool              theIsValidConfig,
                                             const IntegrateSwapped& theIntegrateSwapped)
{
  // Length is not finite if one of bounds is not.
  const bool isValid = theIsValidConfig && std::isfinite(theUpper - theLower);
  if (isValid && theLower < theUpper)
  {
    return std::nullopt;
  }

  Result aResult;
  if (!isValid)
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }
  if (theLower == theUpper)
  {
    aResult.Status        = MathUtils::Status::OK;
    aResult.Value         = 0.0;
    aResult.AbsoluteError = 0.0;
    return aResult;
  }
  aResult = theIntegrateSwapped();
  if (aResult.Value)
  {
    *aResult.Value = -*aResult.Value;
  }
  return aResult;
}

//! Subinterval of an adaptive quadrature.
struct Interval
{
  double Lower; //!< lower bound
  double Upper; //!< upper bound
  double Value; //!< integral over subinterval
  double Error; //!< estimated absolute error of Value
};

//! Checks integration error against tolerance.
//! @param[in] theError estimated absolute error
//! @param[in] theValue integral value
//! @param[in] theAbsIntegral integral of |f|, used if value is near zero
//! @param[in] theTolerance relative tolerance
//! @param[in] theAbsoluteTolerance absolute error target, replaces near zero fallback if positive
//! @return true if error is within tolerance
inline bool IsConverged(const double theError,
                        const double theValue,
                        const double theAbsIntegral,
                        const double theTolerance,
                        const double theAbsoluteTolerance = 0.0)
{
  const double anAbsValue = std::abs(theValue);
  if (theAbsoluteTolerance > 0.0)
  {
    return theError <= std::max(theAbsoluteTolerance, theTolerance * anAbsValue);
  }
  const double aScale = anAbsValue > theTolerance * theAbsIntegral ? anAbsValue : theAbsIntegral;
  return theError <= theTolerance * aScale;
}

} // namespace Utils
} // namespace MathInteg

#endif // _MathInteg_Utils_HeaderFile
