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

#ifndef _MathPoly_General_HeaderFile
#define _MathPoly_General_HeaderFile

#include <MathUtils_Core.hxx>
#include <MathPoly_Utils.hxx>

#include <algorithm>
#include <array>
#include <cmath>

namespace MathPoly
{

namespace Utils
{

//! Solves an equation of degree 1 to 4, highest degree first.
//! @param[in] theCoefficients 2 to 5 coefficients, highest degree first
//! @param[in] theToDropNegligibleQuartic if true, a quartic term within rounding of others is
//! dropped, see IsNegligibleQuarticLeading()
template <size_t theSize>
PolyResult SolveGeneral(const double (&theCoefficients)[theSize],
                        const bool theToDropNegligibleQuartic)
{
  static_assert(theSize >= 2 && theSize <= 5, "degree from 1 to 4");
  std::array<double, LowDegree::THE_MAX_DEGREE + 1> aCoefficients = {};
  for (size_t anIndex = 0; anIndex < theSize; ++anIndex)
  {
    aCoefficients[anIndex] = theCoefficients[theSize - 1 - anIndex];
  }

  size_t aDegree = theSize - 1;
  if constexpr (theSize == 5)
  {
    if (theToDropNegligibleQuartic && AreFinite(aCoefficients, aDegree)
        && IsNegligibleQuarticLeading(aCoefficients))
    {
      aDegree = 3;
    }
  }
  return SolveDirect(aCoefficients, aDegree);
}

} // namespace Utils

//! Solves an equation of degree 1 to 4 with computed coefficients, highest degree first. A quartic
//! term within rounding of others is dropped. Any other small leading coefficient gives a far root,
//! which caller has to reject.
//!
//! @code
//!   const MathPoly::PolyResult aRoots = MathPoly::General({theA, theB, theC});
//! @endcode
//! @param[in] theCoefficients 2 to 5 coefficients, highest degree first
//! @return distinct real roots in ascending order with their multiplicities. Status is
//! InfiniteSolutions if all coefficients are zero and NoSolution for a non-zero constant.
template <size_t theSize>
PolyResult General(const double (&theCoefficients)[theSize])
{
  return Utils::SolveGeneral(theCoefficients, true);
}

//! Solves an equation of degree 2 to 4 whose coefficients have known errors. A leading coefficient
//! within its error is zero, and an extremum with a value within its error is a double root.
//! No other term is dropped: errors already tell which coefficients are rounding noise.
//!
//! @code
//!   const MathPoly::PolyResult aRoots =
//!     MathPoly::General({theA, theB, theC}, {theEA, theEB, theEC});
//! @endcode
//! @param[in] theCoefficients 3 to 5 coefficients, highest degree first
//! @param[in] theErrors       non-negative bounds of absolute errors of coefficients
template <size_t theSize>
PolyResult General(const double (&theCoefficients)[theSize], const double (&theErrors)[theSize])
{
  static_assert(theSize >= 3 && theSize <= 5, "degree from 2 to 4");
  double aCoefficients[theSize];
  std::copy_n(theCoefficients, theSize, aCoefficients);
  for (size_t anIndex = 0;
       anIndex < theSize && std::abs(aCoefficients[anIndex]) <= theErrors[anIndex];
       ++anIndex)
  {
    aCoefficients[anIndex] = 0.0;
  }

  PolyResult aResult = Utils::SolveGeneral(aCoefficients, false);
  if (!aResult.IsDone() && aResult.Status != MathUtils::Status::NoSolution)
  {
    return aResult;
  }
  // A contact counts as two roots. Return if degree does not allow two more.
  if (aResult.NbRealRootsWithMultiplicity() + 2 > theSize - 1)
  {
    return aResult;
  }

  // Value, second derivative and error bound of value at a point.
  const auto anEvaluate =
    [&](const double theX, double& theValue, double& theSecond, double& theBound) {
      double aSlope = 0.0;
      theValue      = 0.0;
      theSecond     = 0.0;
      theBound      = 0.0;
      for (size_t anIndex = 0; anIndex < theSize; ++anIndex)
      {
        theSecond = theSecond * theX + 2.0 * aSlope;
        aSlope    = aSlope * theX + theValue;
        theValue  = theValue * theX + aCoefficients[anIndex];
        // Each step of Horner's scheme adds its own rounding to error of coefficient.
        theBound = theBound * std::abs(theX) + theErrors[anIndex]
                   + 4.0 * MathUtils::THE_EPSILON * std::abs(aCoefficients[anIndex]);
      }
    };

  PolyResult anExtrema;
  if constexpr (theSize == 3)
  {
    // There is no extremum if vertex is not finite because of a zero leading coefficient.
    anExtrema.Roots[0] = -aCoefficients[1] / (2.0 * aCoefficients[0]);
    anExtrema.NbRoots  = std::isfinite(anExtrema.Roots[0]) ? 1 : 0;
  }
  else
  {
    double aDerivative[theSize - 1];
    for (size_t anIndex = 0; anIndex < theSize - 1; ++anIndex)
    {
      aDerivative[anIndex] = (theSize - 1 - anIndex) * aCoefficients[anIndex];
    }
    anExtrema = General(aDerivative);
    if (!anExtrema.IsDone())
    {
      return aResult;
    }
  }
  for (size_t anExtremum = 0; anExtremum < anExtrema.NbRoots; ++anExtremum)
  {
    const double aX = anExtrema.Roots[anExtremum];
    double       aValue, aSecond, aBound;
    anEvaluate(aX, aValue, aSecond, aBound);
    if (aValue * aSecond < 0.0 || !(std::abs(aValue) <= aBound)
        || aResult.NbRealRootsWithMultiplicity() + 2 > theSize - 1)
    {
      continue;
    }
    // Contact is already listed if no value above error separates it from a root.
    bool isListed = false;
    for (size_t aRoot = 0; aRoot < aResult.NbRoots && !isListed; ++aRoot)
    {
      double aMiddleValue, aMiddleSecond, aMiddleBound;
      anEvaluate(0.5 * (aX + aResult.Roots[aRoot]), aMiddleValue, aMiddleSecond, aMiddleBound);
      isListed = std::abs(aMiddleValue) <= aMiddleBound;
    }
    if (isListed)
    {
      continue;
    }
    size_t aPlace = aResult.NbRoots;
    for (; aPlace > 0 && aResult.Roots[aPlace - 1] > aX; --aPlace)
    {
      aResult.Roots[aPlace]          = aResult.Roots[aPlace - 1];
      aResult.Multiplicities[aPlace] = aResult.Multiplicities[aPlace - 1];
    }
    aResult.Roots[aPlace]          = aX;
    aResult.Multiplicities[aPlace] = 2;
    ++aResult.NbRoots;
    aResult.Status = MathUtils::Status::OK;
  }
  return aResult;
}

} // namespace MathPoly

#endif // _MathPoly_General_HeaderFile
