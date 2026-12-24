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

#ifndef _MathUtils_Core_HeaderFile
#define _MathUtils_Core_HeaderFile

#include <cmath>
#include <algorithm>
#include <limits>
#include <optional>

namespace MathUtils
{

//! Machine epsilon for double precision.
inline constexpr double THE_EPSILON = std::numeric_limits<double>::epsilon();

//! Default absolute part of a tolerance for values near zero, in units of value.
inline constexpr double THE_ZERO_TOL = 1.0e-15;

//! Pi constant.
inline constexpr double THE_PI = 3.14159265358979323846;

//! Two Pi constant.
inline constexpr double THE_2PI = 6.28318530717958647692;

//! Golden ratio for optimization algorithms.
inline constexpr double THE_GOLDEN_RATIO = 1.618033988749895;

//! Smaller part of golden section of unit interval, 2 - THE_GOLDEN_RATIO.
inline constexpr double THE_GOLDEN_SECTION = 0.381966011250105;

//! Clamp value to range [theLower, theUpper].
//! @param theValue value to clamp
//! @param theLower lower bound
//! @param theUpper upper bound
//! @return clamped value
inline constexpr double Clamp(double theValue, double theLower, double theUpper)
{
  return (theValue < theLower) ? theLower : ((theValue > theUpper) ? theUpper : theValue);
}

//! Test a difference against coherent absolute and relative tolerances.
inline bool IsWithinTolerance(double theA,
                              double theB,
                              double theAbsTolerance,
                              double theRelTolerance)
{
  if (!std::isfinite(theA) || !std::isfinite(theB) || !std::isfinite(theAbsTolerance)
      || !std::isfinite(theRelTolerance) || theAbsTolerance < 0.0 || theRelTolerance < 0.0)
  {
    return false;
  }
  const double aDiff = std::abs(theA - theB);
  if (!std::isfinite(aDiff))
  {
    return false;
  }
  const double aScale = std::max(std::abs(theA), std::abs(theB));
  if (aScale == 0.0)
  {
    return true;
  }
  if (aDiff <= theAbsTolerance)
  {
    return true;
  }
  return (aDiff - theAbsTolerance) / aScale <= theRelTolerance;
}

//! Sign transfer function: returns |theA| with sign of theB.
//! Unlike std::copysign, a theB of -0.0 counts as positive.
//! @param theA value whose magnitude is used
//! @param theB value whose sign is used
//! @return |theA| * sign(theB)
inline double SignTransfer(double theA, double theB)
{
  return (theB >= 0.0) ? std::abs(theA) : -std::abs(theA);
}

//! Square of a value.
//! @param theValue input value
//! @return theValue * theValue
inline constexpr double Sqr(double theValue)
{
  return theValue * theValue;
}

} // namespace MathUtils

#endif // _MathUtils_Core_HeaderFile
