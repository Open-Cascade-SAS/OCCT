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

#ifndef _MathUtils_Domain_HeaderFile
#define _MathUtils_Domain_HeaderFile

#include <cmath>
#include <limits>

//! @file MathUtils_Domain.hxx
//! @brief Parameter range with bounds checking and clamping.

namespace MathUtils
{

//! @brief 1D parameter domain for curves.
//!
//! Represents a parameter range [Min, Max] with utility methods for:
//! - Bounds checking (Contains)
//! - Parameter clamping (Clamp)
//!
//! All methods are inline, and constexpr where possible.
struct Domain1D
{
  double Min = 0.0; //!< Lower bound of the domain
  double Max = 0.0; //!< Upper bound of the domain

  //! Default constructor - creates empty domain [0, 0].
  constexpr Domain1D() = default;

  //! Construct from bounds.
  //! @param theMin lower bound
  //! @param theMax upper bound
  constexpr Domain1D(double theMin, double theMax)
      : Min(theMin),
        Max(theMax)
  {
  }

  //! Returns the length of the domain.
  constexpr double Length() const { return Max - Min; }

  //! Return true for finite, ordered bounds.
  bool IsValid() const { return std::isfinite(Min) && std::isfinite(Max) && Min <= Max; }

  //! Returns the midpoint of the domain.
  constexpr double Mid() const
  {
    constexpr double aHalfMax = std::numeric_limits<double>::max() * 0.5;
    return Min >= -aHalfMax && Min <= aHalfMax && Max >= -aHalfMax && Max <= aHalfMax
             ? (Min + Max) * 0.5
             : Min * 0.5 + Max * 0.5;
  }

  //! Check if value is within domain.
  //! @param theU parameter value to check
  //! @param theTol tolerance for boundary check
  //! @return true if theU is in [Min - theTol, Max + theTol]
  bool Contains(double theU, double theTol = 0.0) const
  {
    return IsValid() && std::isfinite(theU) && std::isfinite(theTol) && theTol >= 0.0
           && theU >= Min - theTol && theU <= Max + theTol;
  }

  //! Clamp value to domain bounds.
  //! @param theU parameter value to clamp
  //! @return clamped value in [Min, Max]
  double Clamp(double theU) const { return theU < Min ? Min : (theU > Max ? Max : theU); }

  //! Interpolate within domain.
  //! @param theT interpolation parameter in [0, 1]
  //! @return Min + theT * Length()
  constexpr double Lerp(double theT) const
  {
    if ((Min <= 0.0 && Max >= 0.0) || (Min >= 0.0 && Max <= 0.0))
    {
      return (1.0 - theT) * Min + theT * Max;
    }
    const double aLength = Max - Min;
    return theT <= 0.5 ? Min + theT * aLength : Max - (1.0 - theT) * aLength;
  }

  //! Normalize parameter to [0, 1] range.
  //! @param theU parameter value
  //! @return (theU - Min) / Length(), or 0.5 if Length() == 0
  double Normalize(double theU) const
  {
    double aLen = Length();
    return aLen > 0.0 ? (theU - Min) / aLen : 0.5;
  }

  //! Check if domain has finite bounds (not effectively infinite).
  //! @param theInfLimit threshold for "infinity" (default 1e100)
  //! @return true if both Min and Max are within finite range
  bool IsFinite(double theInfLimit = 1.0e100) const
  {
    return IsValid() && std::isfinite(theInfLimit) && theInfLimit > 0.0 && Min > -theInfLimit
           && Max < theInfLimit;
  }
};

} // namespace MathUtils

#endif // _MathUtils_Domain_HeaderFile
