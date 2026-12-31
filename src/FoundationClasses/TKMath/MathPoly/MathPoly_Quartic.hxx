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

#ifndef _MathPoly_Quartic_HeaderFile
#define _MathPoly_Quartic_HeaderFile

#include <MathPoly_Cubic.hxx>

#include <array>

namespace MathPoly
{

//! Distinct real roots of a*x^4 + b*x^3 + c*x^2 + d*x + e = 0 with their multiplicities.
//! @param theA coefficient of x^4
//! @param theB coefficient of x^3
//! @param theC coefficient of x^2
//! @param theD coefficient of x
//! @param theE constant term
//! @param theCriterion decides when nearly equal roots are one repeated root; pass
//! RootCriterion::Exact only if coefficients have no rounding errors
//! @return result containing distinct real roots in ascending order
inline PolyResult Quartic(double        theA,
                          double        theB,
                          double        theC,
                          double        theD,
                          double        theE,
                          RootCriterion theCriterion = RootCriterion::WithinCoefficientRounding)
{
  const std::array<double, LowDegree::THE_MAX_DEGREE + 1> aCoefficients = {theE,
                                                                           theD,
                                                                           theC,
                                                                           theB,
                                                                           theA};
  return Utils::SolveDirect(aCoefficients, 4, theCriterion);
}

} // namespace MathPoly

#endif // _MathPoly_Quartic_HeaderFile
