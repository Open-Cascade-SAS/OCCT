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

#ifndef _MathPoly_Utils_HeaderFile
#define _MathPoly_Utils_HeaderFile

#include <MathUtils_Core.hxx>
#include <MathPoly_LowDegree.hxx>
#include <MathPoly_Types.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

namespace MathPoly
{
namespace Utils
{

//! Discriminant of a quadratic, relative to b^2 + |4*a*c|, up to which two roots are one.
inline constexpr double THE_DOUBLE_ROOT_DISCRIMINANT_TOLERANCE = 3.0 * MathUtils::THE_EPSILON;

inline std::optional<double> ToDouble(long double theValue)
{
  if (!std::isfinite(theValue))
  {
    return std::nullopt;
  }
  const double aValue = static_cast<double>(theValue);
  return std::isfinite(aValue) ? std::optional<double>(aValue) : std::nullopt;
}

//! Returns true if coefficients up to that of theDegree exist and are finite.
template <typename CoefficientArray>
bool AreFinite(const CoefficientArray& theCoefficients, const size_t theDegree)
{
  if (theDegree >= theCoefficients.size())
  {
    return false;
  }
  for (size_t anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    if (!std::isfinite(theCoefficients[anIndex]))
    {
      return false;
    }
  }
  return true;
}

//! True if quartic term is within rounding at every root of remaining polynomial, and roots that it
//! adds are far from them by the same ratio. Constant term is first.
inline bool IsNegligibleQuarticLeading(
  const std::array<double, LowDegree::THE_MAX_DEGREE + 1>& theCoefficients)
{
  size_t aDegree = 3;
  while (aDegree > 0 && theCoefficients[aDegree] == 0.0)
  {
    --aDegree;
  }
  // Quartic term adds 4 - aDegree roots of this scale. They are real roots of the equation unless
  // they are far from roots of remaining polynomial.
  const double aFarRootScale =
    std::pow(std::abs(theCoefficients[aDegree] / theCoefficients[4]), 1.0 / (4 - aDegree));
  const auto isNegligible = [&](const double theRootScale) {
    return theRootScale <= 4.0 * MathUtils::THE_EPSILON * aFarRootScale;
  };
  // Ratio of two highest remaining terms is a lower limit of root scale. It is tested first,
  // because most quartic terms are not negligible already there.
  double aRootScale =
    aDegree > 0 ? std::abs(theCoefficients[aDegree - 1] / theCoefficients[aDegree]) : 0.0;
  if (aRootScale > 0.0 && !isNegligible(aRootScale))
  {
    return false;
  }
  for (size_t anIndex = 0; anIndex + 1 < aDegree; ++anIndex)
  {
    const double aRatio = std::abs(theCoefficients[anIndex] / theCoefficients[aDegree]);
    aRootScale          = std::max(aRootScale, std::pow(aRatio, 1.0 / (aDegree - anIndex)));
  }
  return aRootScale > 0.0 && isNegligible(aRootScale);
}

//! Shared solver of degree 1 to 4, constant term first.
inline PolyResult SolveDirect(
  const std::array<double, LowDegree::THE_MAX_DEGREE + 1>& theCoefficients,
  size_t                                                   theDegree,
  RootCriterion theCriterion = RootCriterion::WithinCoefficientRounding)
{
  const bool isRounded = theCriterion == RootCriterion::WithinCoefficientRounding;
  PolyResult aResult;
  if (!AreFinite(theCoefficients, theDegree))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }
  while (theDegree > 0 && theCoefficients[theDegree] == 0.0)
  {
    --theDegree;
  }
  if (theDegree == 0)
  {
    aResult.Status = theCoefficients[0] == 0.0 ? MathUtils::Status::InfiniteSolutions
                                               : MathUtils::Status::NoSolution;
    return aResult;
  }

  if (theDegree == 1)
  {
    const std::optional<double> aRoot = ToDouble(-static_cast<long double>(theCoefficients[0])
                                                 / static_cast<long double>(theCoefficients[1]));
    if (!aRoot.has_value())
    {
      aResult.Status = MathUtils::Status::NumericalError;
      return aResult;
    }
    aResult.Roots[0]          = *aRoot;
    aResult.Multiplicities[0] = 1;
    aResult.NbRoots           = 1;
    aResult.Status            = MathUtils::Status::OK;
    return aResult;
  }

  if (theDegree == 2)
  {
    // Scale by powers of two (exact) so that b^2 and 4ac stay in range.
    const int anExponentA = LowDegree::Exponent(theCoefficients[2]);
    const int aRootExponent =
      theCoefficients[0] != 0.0   ? (LowDegree::Exponent(theCoefficients[0]) - anExponentA) / 2
      : theCoefficients[1] != 0.0 ? LowDegree::Exponent(theCoefficients[1]) - anExponentA
                                  : 0;
    int aScaleExponent = anExponentA + 2 * aRootExponent;
    for (size_t aPower = 0; aPower < 2; ++aPower)
    {
      if (theCoefficients[aPower] != 0.0)
      {
        aScaleExponent = std::max(aScaleExponent,
                                  LowDegree::Exponent(theCoefficients[aPower])
                                    + static_cast<int>(aPower) * aRootExponent);
      }
    }
    const double aA =
      LowDegree::ScaleByPowerOfTwo(theCoefficients[2], 2 * aRootExponent - aScaleExponent);
    const double aB =
      LowDegree::ScaleByPowerOfTwo(theCoefficients[1], aRootExponent - aScaleExponent);
    const double aC            = LowDegree::ScaleByPowerOfTwo(theCoefficients[0], -aScaleExponent);
    const double aFourAC       = 4.0 * aA * aC;
    const double aDiscriminant = LowDegree::Discriminant(aA, aB, aC);
    aResult.Status             = MathUtils::Status::OK;
    const bool isDoubleRoot =
      aDiscriminant == 0.0
      || (isRounded
          && std::abs(aDiscriminant)
               <= THE_DOUBLE_ROOT_DISCRIMINANT_TOLERANCE * (aB * aB + std::abs(aFourAC)));
    if (aDiscriminant < 0.0 && !isDoubleRoot)
    {
      return aResult;
    }
    if (isDoubleRoot)
    {
      const std::optional<double> aRoot =
        ToDouble(LowDegree::ScaleByPowerOfTwo(-aB / (2.0 * aA), aRootExponent));
      if (!aRoot.has_value())
      {
        aResult.Status = MathUtils::Status::NumericalError;
        return aResult;
      }
      aResult.Roots[0]          = *aRoot;
      aResult.Multiplicities[0] = 2;
      aResult.NbRoots           = 1;
      return aResult;
    }
    const std::array<double, 2> aRoots = LowDegree::QuadraticRoots(aA, aB, aC, aDiscriminant);
    for (const double aScaledRoot : aRoots)
    {
      const double aDoubleRoot = LowDegree::ScaleByPowerOfTwo(aScaledRoot, aRootExponent);
      if (!std::isfinite(aDoubleRoot))
      {
        aResult.Status  = MathUtils::Status::NumericalError;
        aResult.NbRoots = 0;
        return aResult;
      }
      aResult.Roots[aResult.NbRoots]            = aDoubleRoot;
      aResult.Multiplicities[aResult.NbRoots++] = 1;
    }
    if (aResult.Roots[0] > aResult.Roots[1])
    {
      std::swap(aResult.Roots[0], aResult.Roots[1]);
    }
    return aResult;
  }

  return LowDegree::Solve(theCoefficients, theDegree, theCriterion);
}

} // namespace Utils
} // namespace MathPoly

#endif // _MathPoly_Utils_HeaderFile
