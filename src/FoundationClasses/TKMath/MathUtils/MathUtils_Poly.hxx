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

#ifndef _MathUtils_Poly_HeaderFile
#define _MathUtils_Poly_HeaderFile

//! Substitutions which remove second highest term of a polynomial.
namespace MathUtils
{

//! Cubic t^3 + P*t + Q with x = t - Shift.
struct DepressedCubic
{
  double P     = 0.0; //!< Coefficient of t
  double Q     = 0.0; //!< Constant term
  double Shift = 0.0; //!< Shift of variable: t = x + Shift
};

//! Quartic t^4 + P*t^2 + Q*t + R with x = t - Shift.
struct DepressedQuartic
{
  double P     = 0.0; //!< Coefficient of t^2
  double Q     = 0.0; //!< Coefficient of t
  double R     = 0.0; //!< Constant term
  double Shift = 0.0; //!< Shift of variable: t = x + Shift
};

//! Removes quadratic term of x^3 + theB*x^2 + theC*x + theD.
inline DepressedCubic DepressCubic(const double theB, const double theC, const double theD)
{
  const double aB2 = theB * theB;
  return {theC - aB2 / 3.0, theD - theB * theC / 3.0 + 2.0 * aB2 * theB / 27.0, theB / 3.0};
}

//! Removes cubic term of x^4 + theB*x^3 + theC*x^2 + theD*x + theE.
inline DepressedQuartic DepressQuartic(const double theB,
                                       const double theC,
                                       const double theD,
                                       const double theE)
{
  const double aB2 = theB * theB;
  return {theC - 3.0 * aB2 / 8.0,
          theD - theB * theC / 2.0 + aB2 * theB / 8.0,
          theE - theB * theD / 4.0 + aB2 * theC / 16.0 - 3.0 * aB2 * aB2 / 256.0,
          theB / 4.0};
}

} // namespace MathUtils

#endif // _MathUtils_Poly_HeaderFile
