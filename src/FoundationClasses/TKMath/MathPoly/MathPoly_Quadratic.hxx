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

#ifndef _MathPoly_Quadratic_HeaderFile
#define _MathPoly_Quadratic_HeaderFile

#include <MathPoly_Utils.hxx>

#include <array>

//! Polynomial root finding algorithms.
namespace MathPoly
{
//! Solve linear equation: a*x + b = 0
//! Handles degenerate cases (a = 0).
//! @param theA coefficient of x
//! @param theB constant term
//! @return result containing 0 or 1 root, or infinite solutions flag
inline PolyResult Linear(double theA, double theB)
{
  const std::array<double, LowDegree::THE_MAX_DEGREE + 1> aCoefficients = {theB, theA};
  return Utils::SolveDirect(aCoefficients, 1);
}

//! Solve quadratic equation: a*x^2 + b*x + c = 0
//! Coefficients are scaled by an exact power of two. The discriminant is evaluated with
//! compensated products, and distinct roots use a cancellation-resistant formula.
//!
//! @param theA coefficient of x^2
//! @param theB coefficient of x
//! @param theC constant term
//! @param theCriterion decides when nearly equal roots are one double root; pass
//! RootCriterion::WithinCoefficientRounding to report a tangency of rounded coefficients
//! @return result containing 0, 1, or 2 real roots (sorted in ascending order)
inline PolyResult Quadratic(double        theA,
                            double        theB,
                            double        theC,
                            RootCriterion theCriterion = RootCriterion::Exact)
{
  const std::array<double, LowDegree::THE_MAX_DEGREE + 1> aCoefficients = {theC, theB, theA};
  return Utils::SolveDirect(aCoefficients, 2, theCriterion);
}

} // namespace MathPoly

#endif // _MathPoly_Quadratic_HeaderFile
