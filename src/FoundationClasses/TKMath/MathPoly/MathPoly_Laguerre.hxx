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

#ifndef _MathPoly_Laguerre_HeaderFile
#define _MathPoly_Laguerre_HeaderFile

#include <MathPoly_Quartic.hxx>
#include <NCollection_Array1.hxx>
#include <MathUtils_Core.hxx>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <complex>
#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>

namespace MathPoly
{
namespace Utils
{

//! Number of deterministic complex starts used to recover a Laguerre root.
inline constexpr size_t THE_LAGUERRE_NB_STARTS = 16;

//! Iteration cap for refining a candidate through a multiple derivative root.
inline constexpr uint32_t THE_MULTIPLICITY_REFINEMENT_MAX_ITERATIONS = 64;

//! Smallest and largest radius of starts after first one, which is at origin.
inline constexpr double THE_LAGUERRE_MIN_START_RADIUS = 0.25;
inline constexpr double THE_LAGUERRE_MAX_START_RADIUS = 2.0;

//! Number of different radii of starts.
inline constexpr size_t THE_LAGUERRE_NB_START_RADII = 4;

//! Limit of remainder after division by a real root, as a multiple of tolerance.
inline constexpr double THE_REAL_DEFLATION_FACTOR = 32.0;

//! Limit of remainder after division by a conjugate pair, as a multiple of tolerance.
inline constexpr double THE_COMPLEX_DEFLATION_FACTOR = 64.0;

//! Limit of final residual of every root, as a multiple of tolerance.
inline constexpr double THE_ROOT_VERIFICATION_FACTOR = 128.0;

//! Iteration cap of Newton polishing of simple real roots.
inline constexpr uint32_t THE_POLISH_MAX_ITERATIONS = 12;

//! Default relative residual tolerance of Laguerre().
inline constexpr double THE_LAGUERRE_TOLERANCE = 1.0e-12;

//! Default iteration limit of Laguerre() for each start.
inline constexpr uint32_t THE_LAGUERRE_MAX_ITERATIONS = 100;

//! Result of search for one root.
struct IterationResult
{
  MathUtils::Status    Status    = MathUtils::Status::NotConverged;
  std::complex<double> Root      = {};
  double               RootError = 0.0; //!< estimated error of Root, set if Status is OK
};

inline bool IsFinite(const long double theValue)
{
  return std::isfinite(theValue);
}

inline bool IsFinite(const std::complex<long double>& theValue)
{
  return std::isfinite(theValue.real()) && std::isfinite(theValue.imag());
}

inline bool IsFinite(const std::complex<double>& theValue)
{
  return std::isfinite(theValue.real()) && std::isfinite(theValue.imag());
}

//! Scales x = 2^theVariableExponent*y and normalizes coefficients by a common power of two.
inline bool ScalePolynomial(const std::array<double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
                            size_t                                             theDegree,
                            std::array<long double, THE_MAX_POLY_DEGREE + 1>&  theScaled,
                            int&                                               theVariableExponent)
{
  if (theCoefficients[theDegree] == 0.0)
  {
    return false;
  }

  const int   aLeadingExponent = std::ilogb(std::abs(theCoefficients[theDegree]));
  long double aScaleExponent   = -static_cast<long double>(LowDegree::THE_MAX_VARIABLE_EXPONENT);
  for (size_t anIndex = 0; anIndex < theDegree; ++anIndex)
  {
    if (theCoefficients[anIndex] == 0.0)
    {
      continue;
    }
    const int anExponent = std::ilogb(std::abs(theCoefficients[anIndex]));
    aScaleExponent       = std::max(aScaleExponent,
                              static_cast<long double>(anExponent - aLeadingExponent)
                                / static_cast<long double>(theDegree - anIndex));
  }
  theVariableExponent = std::max(
    -LowDegree::THE_MAX_VARIABLE_EXPONENT,
    std::min(LowDegree::THE_MAX_VARIABLE_EXPONENT, static_cast<int>(std::ceil(aScaleExponent))));

  int aCommonExponent = aLeadingExponent + static_cast<int>(theDegree) * theVariableExponent;
  for (size_t anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    if (theCoefficients[anIndex] != 0.0)
    {
      aCommonExponent = std::max(aCommonExponent,
                                 std::ilogb(std::abs(theCoefficients[anIndex]))
                                   + static_cast<int>(anIndex) * theVariableExponent);
    }
  }
  for (size_t anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    theScaled[anIndex] =
      std::scalbn(static_cast<long double>(theCoefficients[anIndex]),
                  static_cast<int>(anIndex) * theVariableExponent - aCommonExponent);
  }
  return true;
}

//! Value, first derivative and sum |a_i x^i| of a polynomial in long double.
struct LongEvaluation
{
  long double Value;
  long double Derivative;
  long double Magnitude;
};

//! Evaluates by Horner scheme.
inline LongEvaluation Evaluate(
  const std::array<long double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
  const size_t                                            theDegree,
  const long double                                       theX)
{
  LongEvaluation    aResult{theCoefficients[theDegree], 0.0L, std::abs(theCoefficients[theDegree])};
  const long double anAbsX = std::abs(theX);
  for (size_t anIndex = theDegree; anIndex-- > 0;)
  {
    aResult.Derivative = aResult.Derivative * theX + aResult.Value;
    aResult.Value      = aResult.Value * theX + theCoefficients[anIndex];
    aResult.Magnitude  = aResult.Magnitude * anAbsX + std::abs(theCoefficients[anIndex]);
  }
  return aResult;
}

//! Value, two derivatives and sum |a_i x^i| of a polynomial at a complex point.
struct ComplexEvaluation
{
  std::complex<double> Value;
  std::complex<double> Derivative;
  std::complex<double> SecondDerivative;
  double               Magnitude;

  //! Returns true if all members are finite.
  bool IsFinite() const
  {
    return Utils::IsFinite(Value) && Utils::IsFinite(Derivative)
           && Utils::IsFinite(SecondDerivative) && std::isfinite(Magnitude);
  }
};

//! Evaluates by Horner scheme.
inline ComplexEvaluation EvaluateComplex(
  const std::array<double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
  const size_t                                       theDegree,
  const std::complex<double>&                        theX)
{
  ComplexEvaluation aResult{theCoefficients[theDegree],
                            0.0,
                            0.0,
                            std::abs(theCoefficients[theDegree])};
  const double      anAbsX = std::abs(theX);
  for (size_t anIndex = theDegree; anIndex-- > 0;)
  {
    aResult.SecondDerivative = aResult.SecondDerivative * theX + 2.0 * aResult.Derivative;
    aResult.Derivative       = aResult.Derivative * theX + aResult.Value;
    aResult.Value            = aResult.Value * theX + theCoefficients[anIndex];
    aResult.Magnitude        = aResult.Magnitude * anAbsX + std::abs(theCoefficients[anIndex]);
  }
  return aResult;
}

//! Returns true if |p(theRoot)| <= theTolerance * sum |a_i x^i|.
inline bool HasSmallResidual(const std::array<double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
                             size_t                                             theDegree,
                             const std::complex<double>&                        theRoot,
                             double                                             theTolerance)
{
  const ComplexEvaluation anEval = EvaluateComplex(theCoefficients, theDegree, theRoot);
  return IsFinite(anEval.Value) && std::isfinite(anEval.Magnitude)
         && std::abs(anEval.Value) <= theTolerance * anEval.Magnitude;
}

//! Relative backward error for the final check in the scaled polynomial.
//! A unit floor would accept nonroots when all Horner terms are small.
inline bool HasRelativeResidual(
  const std::array<long double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
  size_t                                                  theDegree,
  long double                                             theRoot,
  long double                                             theTolerance)
{
  const LongEvaluation anEval = Evaluate(theCoefficients, theDegree, theRoot);
  return std::isfinite(anEval.Value) && std::isfinite(anEval.Magnitude)
         && std::abs(anEval.Value) <= theTolerance * anEval.Magnitude;
}

inline IterationResult LaguerreIteration(
  const std::array<double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
  size_t                                             theDegree,
  std::complex<double>                               theStart,
  double                                             theTolerance,
  uint32_t                                           theMaxIterations)
{
  std::optional<IterationResult> aBestResult;
  std::complex<double>           aRoot   = theStart;
  const double                   aDegree = static_cast<double>(theDegree);
  // Best root found before iteration ended, or reason why it ended.
  const auto aBestOr = [&](const MathUtils::Status theStatus) {
    return aBestResult.has_value() ? *aBestResult : IterationResult{theStatus, aRoot, 0.0};
  };

  for (uint32_t anIteration = 0; anIteration < theMaxIterations; ++anIteration)
  {
    const ComplexEvaluation anEval = EvaluateComplex(theCoefficients, theDegree, aRoot);
    if (!anEval.IsFinite())
    {
      return aBestOr(MathUtils::Status::NumericalError);
    }
    if (anEval.Value == std::complex<double>(0.0, 0.0))
    {
      return IterationResult{MathUtils::Status::OK,
                             aRoot,
                             MathUtils::THE_EPSILON * std::max(1.0, std::abs(aRoot))};
    }

    const std::complex<double> aG           = anEval.Derivative / anEval.Value;
    const std::complex<double> aH           = aG * aG - anEval.SecondDerivative / anEval.Value;
    const std::complex<double> aSquareRoot  = std::sqrt((aDegree - 1.0) * (aDegree * aH - aG * aG));
    const std::complex<double> aPlus        = aG + aSquareRoot;
    const std::complex<double> aMinus       = aG - aSquareRoot;
    const std::complex<double> aDenominator = std::abs(aPlus) >= std::abs(aMinus) ? aPlus : aMinus;
    if (!IsFinite(aDenominator) || std::abs(aDenominator) == 0.0)
    {
      return aBestOr(MathUtils::Status::NumericalError);
    }
    const std::complex<double> aStep = aDegree / aDenominator;
    const std::complex<double> aNext = aRoot - aStep;
    if (!IsFinite(aStep) || !IsFinite(aNext))
    {
      return aBestOr(MathUtils::Status::NumericalError);
    }
    const double aRootScale = std::max(1.0, std::abs(aRoot));
    if (std::abs(anEval.Value) <= theTolerance * anEval.Magnitude)
    {
      const IterationResult aCandidate{MathUtils::Status::OK,
                                       aRoot,
                                       std::abs(aStep) + MathUtils::THE_EPSILON * aRootScale};
      if (!aBestResult.has_value() || aCandidate.RootError < aBestResult->RootError)
      {
        aBestResult = aCandidate;
      }
      if (std::abs(aStep) <= theTolerance * aRootScale)
      {
        return aCandidate;
      }
    }
    aRoot = aNext;
  }
  return aBestOr(MathUtils::Status::MaxIterations);
}

inline IterationResult FindRoot(const std::array<double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
                                size_t                                             theDegree,
                                double                                             theTolerance,
                                uint32_t                                           theMaxIterations)
{
  for (size_t aStartIndex = 0; aStartIndex < THE_LAGUERRE_NB_STARTS; ++aStartIndex)
  {
    const double aRadius =
      aStartIndex == 0
        ? 0.0
        : (THE_LAGUERRE_MIN_START_RADIUS
           + (THE_LAGUERRE_MAX_START_RADIUS - THE_LAGUERRE_MIN_START_RADIUS)
               * (aStartIndex % THE_LAGUERRE_NB_START_RADII) / (THE_LAGUERRE_NB_START_RADII - 1.0));
    const double anAngle =
      MathUtils::THE_2PI * static_cast<double>(aStartIndex) / THE_LAGUERRE_NB_STARTS;
    const std::complex<double> aStart = std::polar(aRadius, anAngle);
    IterationResult            aResult =
      LaguerreIteration(theCoefficients, theDegree, aStart, theTolerance, theMaxIterations);
    if (aResult.Status == MathUtils::Status::OK)
    {
      return aResult;
    }
  }
  IterationResult aResult;
  aResult.Status = MathUtils::Status::MaxIterations;
  return aResult;
}

inline bool DeflateReal(std::array<double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
                        size_t&                                      theDegree,
                        double                                       theRoot,
                        double                                       theTolerance)
{
  std::array<double, THE_MAX_POLY_DEGREE + 1> aQuotient = {};
  aQuotient[theDegree - 1]                              = theCoefficients[theDegree];
  for (size_t anIndex = theDegree - 1; anIndex-- > 0;)
  {
    aQuotient[anIndex] = theCoefficients[anIndex + 1] + theRoot * aQuotient[anIndex + 1];
  }
  const double aRemainder = theCoefficients[0] + theRoot * aQuotient[0];
  double       aMagnitude = std::abs(theCoefficients[theDegree]);
  for (size_t anIndex = theDegree; anIndex-- > 0;)
  {
    aMagnitude = aMagnitude * std::abs(theRoot) + std::abs(theCoefficients[anIndex]);
  }
  if (!std::isfinite(aRemainder) || !std::isfinite(aMagnitude)
      || std::abs(aRemainder) > THE_REAL_DEFLATION_FACTOR * theTolerance * aMagnitude)
  {
    return false;
  }
  for (size_t anIndex = 0; anIndex < theDegree; ++anIndex)
  {
    theCoefficients[anIndex] = aQuotient[anIndex];
  }
  --theDegree;
  return true;
}

inline bool DeflateComplex(std::array<double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
                           size_t&                                      theDegree,
                           const std::complex<double>&                  theRoot,
                           double                                       theTolerance)
{
  const double aB = -2.0 * theRoot.real();
  const double aC = std::norm(theRoot);
  if (!std::isfinite(aB) || !std::isfinite(aC))
  {
    return false;
  }
  std::array<double, THE_MAX_POLY_DEGREE + 1> aQuotient = {};
  aQuotient[theDegree - 2]                              = theCoefficients[theDegree];
  if (theDegree > 2)
  {
    aQuotient[theDegree - 3] = theCoefficients[theDegree - 1] - aB * aQuotient[theDegree - 2];
  }
  for (size_t anIndex = theDegree - 2; anIndex >= 2; --anIndex)
  {
    aQuotient[anIndex - 2] =
      theCoefficients[anIndex] - aB * aQuotient[anIndex - 1] - aC * aQuotient[anIndex];
  }
  const double aRemainder1 =
    theCoefficients[1] - aB * aQuotient[0] - (theDegree > 2 ? aC * aQuotient[1] : 0.0);
  const double aRemainder0 = theCoefficients[0] - aC * aQuotient[0];
  double       aNorm       = 0.0;
  for (size_t anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    aNorm = std::max(aNorm, std::abs(theCoefficients[anIndex]));
  }
  if (!std::isfinite(aRemainder0) || !std::isfinite(aRemainder1)
      || std::max(std::abs(aRemainder0), std::abs(aRemainder1))
           > THE_COMPLEX_DEFLATION_FACTOR * theTolerance * std::max(1.0, aNorm))
  {
    return false;
  }
  for (size_t anIndex = 0; anIndex < theDegree - 1; ++anIndex)
  {
    theCoefficients[anIndex] = aQuotient[anIndex];
  }
  theDegree -= 2;
  return true;
}

//! Refines theRoot and tests that it has given multiplicity, in long double.
//! @tparam TheNumber double or std::complex<double>
//! @return true if theRoot has at least given multiplicity; theRoot is changed only then
template <typename TheNumber>
inline bool HasMultiplicity(const std::array<double, THE_MAX_POLY_DEGREE + 1>& theCoefficients,
                            size_t                                             theDegree,
                            TheNumber&                                         theRoot,
                            size_t                                             theMultiplicity)
{
  using LongNumber =
    std::conditional_t<std::is_same_v<TheNumber, double>, long double, std::complex<long double>>;
  if (theDegree > THE_MAX_POLY_DEGREE || theMultiplicity == 0 || theMultiplicity > theDegree + 1)
  {
    return false;
  }
  std::array<long double, THE_MAX_POLY_DEGREE + 1> aDerivative = {};
  for (size_t anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    aDerivative[anIndex] = theCoefficients[anIndex];
  }
  std::array<long double, THE_MAX_POLY_DEGREE + 1> aMultiplicityDerivative = aDerivative;
  size_t                                           aMultiplicityDegree     = theDegree;
  for (size_t anOrder = 1; anOrder < theMultiplicity; ++anOrder)
  {
    for (size_t anIndex = 1; anIndex <= aMultiplicityDegree; ++anIndex)
    {
      aMultiplicityDerivative[anIndex - 1] =
        static_cast<long double>(anIndex) * aMultiplicityDerivative[anIndex];
    }
    --aMultiplicityDegree;
  }

  LongNumber aRoot(theRoot);
  for (uint32_t anIteration = 0; anIteration < THE_MULTIPLICITY_REFINEMENT_MAX_ITERATIONS;
       ++anIteration)
  {
    LongNumber aValue           = aMultiplicityDerivative[aMultiplicityDegree];
    LongNumber aDerivativeValue = 0.0L;
    for (size_t anIndex = aMultiplicityDegree; anIndex-- > 0;)
    {
      aDerivativeValue = aDerivativeValue * aRoot + aValue;
      aValue           = aValue * aRoot + aMultiplicityDerivative[anIndex];
    }
    if (!IsFinite(aValue) || !IsFinite(aDerivativeValue))
    {
      return false;
    }
    if (std::abs(aDerivativeValue) == 0.0L)
    {
      break;
    }
    const LongNumber aRefinedRoot = aRoot - aValue / aDerivativeValue;
    if (!IsFinite(aRefinedRoot))
    {
      return false;
    }
    if (aRefinedRoot == aRoot)
    {
      break;
    }
    aRoot = aRefinedRoot;
  }

  size_t aDegree = theDegree;
  for (size_t anOrder = 0; anOrder < theMultiplicity; ++anOrder)
  {
    LongNumber        aValue     = aDerivative[aDegree];
    long double       aMagnitude = std::abs(aValue);
    const long double anAbsRoot  = std::abs(aRoot);
    for (size_t anIndex = aDegree; anIndex-- > 0;)
    {
      aValue     = aValue * aRoot + aDerivative[anIndex];
      aMagnitude = aMagnitude * anAbsRoot + std::abs(aDerivative[anIndex]);
    }
    if (!IsFinite(aValue) || !std::isfinite(aMagnitude)
        || std::abs(aValue) > MathUtils::THE_EPSILON * aMagnitude)
    {
      return false;
    }
    for (size_t anIndex = 1; anIndex <= aDegree; ++anIndex)
    {
      aDerivative[anIndex - 1] = static_cast<long double>(anIndex) * aDerivative[anIndex];
    }
    --aDegree;
  }
  theRoot = static_cast<TheNumber>(aRoot);
  return true;
}

//! Replaces clusters of roots by multiple roots if their mean passes HasMultiplicity().
//! @tparam TheNumber double or std::complex<double>
//! @param[in,out] theRoots sorted roots on input, distinct roots on output
//! @param[out] theMultiplicities multiplicities of distinct roots
//! @param[in] theNbRoots number of roots on input
//! @param[in] theOriginal scaled coefficients of polynomial
//! @param[in] theVariableExponent binary exponent of scaling of variable
//! @return number of distinct roots
template <typename TheNumber, size_t theSize>
size_t ConsolidateRoots(std::array<TheNumber, theSize>&                    theRoots,
                        std::array<size_t, theSize>&                       theMultiplicities,
                        const size_t                                       theNbRoots,
                        const double                                       theTolerance,
                        const std::array<double, THE_MAX_POLY_DEGREE + 1>& theOriginal,
                        const size_t                                       theDegree,
                        const int                                          theVariableExponent)
{
  using LongNumber =
    std::conditional_t<std::is_same_v<TheNumber, double>, long double, std::complex<long double>>;
  const double aMaxDistance = std::pow(theTolerance, 1.0 / theDegree);
  const double aToScaled    = std::scalbn(1.0, -theVariableExponent);
  const double aFromScaled  = std::scalbn(1.0, theVariableExponent);
  size_t       aSource      = 0;
  size_t       aCount       = 0;
  while (aSource < theNbRoots)
  {
    size_t aClusterEnd = aSource + 1;
    while (aClusterEnd < theNbRoots
           && std::abs(theRoots[aClusterEnd] * aToScaled - theRoots[aClusterEnd - 1] * aToScaled)
                <= aMaxDistance)
    {
      ++aClusterEnd;
    }

    TheNumber aRoot         = theRoots[aSource];
    size_t    aMultiplicity = aClusterEnd - aSource;
    for (; aMultiplicity > 1; --aMultiplicity)
    {
      LongNumber aSum = 0.0L;
      for (size_t anIndex = 0; anIndex < aMultiplicity; ++anIndex)
      {
        aSum += LongNumber(theRoots[aSource + anIndex]);
      }
      TheNumber aScaledMean =
        static_cast<TheNumber>(aSum / static_cast<long double>(aMultiplicity)) * aToScaled;
      if (HasMultiplicity(theOriginal, theDegree, aScaledMean, aMultiplicity))
      {
        aRoot = aScaledMean * aFromScaled;
        break;
      }
    }
    theRoots[aCount]          = aRoot;
    theMultiplicities[aCount] = aMultiplicity;
    ++aCount;
    aSource += aMultiplicity;
  }
  return aCount;
}

//! Consolidates real roots of a result.
inline void ConsolidateRealRoots(GeneralPolyResult&                                 theResult,
                                 double                                             theTolerance,
                                 const std::array<double, THE_MAX_POLY_DEGREE + 1>& theOriginal,
                                 size_t                                             theDegree,
                                 int theVariableExponent)
{
  std::sort(theResult.Roots.begin(), theResult.Roots.begin() + theResult.NbRoots);
  theResult.NbRoots = ConsolidateRoots(theResult.Roots,
                                       theResult.Multiplicities,
                                       theResult.NbRoots,
                                       theTolerance,
                                       theOriginal,
                                       theDegree,
                                       theVariableExponent);
}

//! Consolidates pairs of conjugate roots of a result.
inline void ConsolidateComplexRoots(GeneralPolyResult&                                 theResult,
                                    double                                             theTolerance,
                                    const std::array<double, THE_MAX_POLY_DEGREE + 1>& theOriginal,
                                    size_t                                             theDegree,
                                    int theVariableExponent)
{
  std::array<std::complex<double>, THE_MAX_POLY_DEGREE / 2> aPositiveRoots{};
  std::array<size_t, THE_MAX_POLY_DEGREE / 2>               aMultiplicities{};
  size_t                                                    aNbPositiveRoots = 0;
  for (size_t anIndex = 0; anIndex < theResult.NbComplexRoots; ++anIndex)
  {
    if (theResult.ComplexRoots[anIndex].imag() > 0.0)
    {
      aPositiveRoots[aNbPositiveRoots++] = theResult.ComplexRoots[anIndex];
    }
  }
  std::sort(aPositiveRoots.begin(),
            aPositiveRoots.begin() + aNbPositiveRoots,
            [](const std::complex<double>& theLeft, const std::complex<double>& theRight) {
              return theLeft.real() < theRight.real()
                     || (theLeft.real() == theRight.real() && theLeft.imag() < theRight.imag());
            });
  aNbPositiveRoots = ConsolidateRoots(aPositiveRoots,
                                      aMultiplicities,
                                      aNbPositiveRoots,
                                      theTolerance,
                                      theOriginal,
                                      theDegree,
                                      theVariableExponent);
  for (size_t anIndex = 0; anIndex < aNbPositiveRoots; ++anIndex)
  {
    theResult.ComplexRoots[2 * anIndex]              = aPositiveRoots[anIndex];
    theResult.ComplexRoots[2 * anIndex + 1]          = std::conj(aPositiveRoots[anIndex]);
    theResult.ComplexMultiplicities[2 * anIndex]     = aMultiplicities[anIndex];
    theResult.ComplexMultiplicities[2 * anIndex + 1] = aMultiplicities[anIndex];
  }
  theResult.NbComplexRoots = 2 * aNbPositiveRoots;
}

} // namespace Utils

//! Solves a real-coefficient polynomial using checked Laguerre iteration and deflation.
//! @param theCoefficients coefficients, constant term first; degree is their number less one and is
//! from 1 to THE_MAX_POLY_DEGREE
//! @param theTolerance positive relative residual tolerance
//! @param theMaxIterations maximum iterations for each start
inline GeneralPolyResult Laguerre(const NCollection_Array1<double>& theCoefficients,
                                  double   theTolerance     = Utils::THE_LAGUERRE_TOLERANCE,
                                  uint32_t theMaxIterations = Utils::THE_LAGUERRE_MAX_ITERATIONS)
{
  GeneralPolyResult aResult;
  if (theCoefficients.Size() < 2 || theCoefficients.Size() > THE_MAX_POLY_DEGREE + 1
      || !std::isfinite(theTolerance) || theTolerance <= 0.0)
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  const size_t                                aFullDegree   = theCoefficients.Size() - 1;
  std::array<double, THE_MAX_POLY_DEGREE + 1> aCoefficients = {};
  std::copy(theCoefficients.cbegin(), theCoefficients.cend(), aCoefficients.begin());
  if (!Utils::AreFinite(aCoefficients, aFullDegree) || aCoefficients[aFullDegree] == 0.0)
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  std::array<long double, THE_MAX_POLY_DEGREE + 1> aLongScaled       = {};
  int                                              aVariableExponent = 0;
  Utils::ScalePolynomial(aCoefficients, aFullDegree, aLongScaled, aVariableExponent);
  std::array<double, THE_MAX_POLY_DEGREE + 1> aWork      = {};
  std::array<double, THE_MAX_POLY_DEGREE + 1> anOriginal = {};
  for (size_t anIndex = 0; anIndex <= aFullDegree; ++anIndex)
  {
    aWork[anIndex]      = static_cast<double>(aLongScaled[anIndex]);
    anOriginal[anIndex] = aWork[anIndex];
  }

  // Stores a simple real root given in scaled variable; false if it is not representable.
  const auto aStoreReal = [&](const double theRoot) {
    const std::optional<double> anUnscaled =
      Utils::ToDouble(std::scalbn(static_cast<long double>(theRoot), aVariableExponent));
    if (!anUnscaled.has_value())
    {
      return false;
    }
    aResult.Roots[aResult.NbRoots]            = *anUnscaled;
    aResult.Multiplicities[aResult.NbRoots++] = 1;
    return true;
  };

  size_t aDegree = aFullDegree;
  while (aDegree > 0)
  {
    Utils::IterationResult anIteration =
      Utils::FindRoot(aWork, aDegree, theTolerance, theMaxIterations);
    if (anIteration.Status != MathUtils::Status::OK || !Utils::IsFinite(anIteration.Root))
    {
      aResult.Status = anIteration.Status;
      return aResult;
    }
    const double anImaginaryUncertainty =
      anIteration.RootError + MathUtils::THE_EPSILON * std::max(1.0, std::abs(anIteration.Root));
    if (std::abs(anIteration.Root.imag()) <= anImaginaryUncertainty)
    {
      double       aRoot         = anIteration.Root.real();
      double       aRepeatedRoot = aRoot;
      const double aRootScale    = std::max(1.0, std::abs(aRoot));
      if (anIteration.RootError > theTolerance * aRootScale && aDegree > 1
          && Utils::HasMultiplicity(aWork, aDegree, aRepeatedRoot, 2))
      {
        aRoot = aRepeatedRoot;
      }
      if (!Utils::HasSmallResidual(aWork, aDegree, aRoot, theTolerance)
          || !Utils::DeflateReal(aWork, aDegree, aRoot, theTolerance) || !aStoreReal(aRoot))
      {
        aResult.Status = MathUtils::Status::NumericalError;
        return aResult;
      }
    }
    else
    {
      if (aDegree < 2 || !Utils::HasSmallResidual(aWork, aDegree, anIteration.Root, theTolerance))
      {
        aResult.Status = MathUtils::Status::NumericalError;
        return aResult;
      }
      double aRealRoot         = anIteration.Root.real();
      double aRepeatedRealRoot = aRealRoot;
      if (Utils::HasMultiplicity(aWork, aDegree, aRepeatedRealRoot, 2))
      {
        aRealRoot = aRepeatedRealRoot;
      }

      std::array<double, THE_MAX_POLY_DEGREE + 1> aRealWork   = aWork;
      size_t                                      aRealDegree = aDegree;
      if (Utils::HasSmallResidual(aWork, aDegree, aRealRoot, theTolerance)
          && Utils::DeflateReal(aRealWork, aRealDegree, aRealRoot, theTolerance))
      {
        if (!aStoreReal(aRealRoot))
        {
          aResult.Status = MathUtils::Status::NumericalError;
          return aResult;
        }
        aWork   = aRealWork;
        aDegree = aRealDegree;
      }
      else
      {
        if (!Utils::DeflateComplex(aWork, aDegree, anIteration.Root, theTolerance))
        {
          aResult.Status = MathUtils::Status::NumericalError;
          return aResult;
        }
        const std::complex<double> anUnscaled =
          anIteration.Root * std::scalbn(1.0, aVariableExponent);
        if (!Utils::IsFinite(anUnscaled))
        {
          aResult.Status = MathUtils::Status::NumericalError;
          return aResult;
        }
        const std::complex<double> aPositiveRoot =
          anUnscaled.imag() > 0.0 ? anUnscaled : std::conj(anUnscaled);
        aResult.ComplexRoots[aResult.NbComplexRoots]            = aPositiveRoot;
        aResult.ComplexMultiplicities[aResult.NbComplexRoots++] = 1;
        aResult.ComplexRoots[aResult.NbComplexRoots]            = std::conj(aPositiveRoot);
        aResult.ComplexMultiplicities[aResult.NbComplexRoots++] = 1;
      }
    }
  }

  Utils::ConsolidateRealRoots(aResult, theTolerance, anOriginal, aFullDegree, aVariableExponent);
  Utils::ConsolidateComplexRoots(aResult, theTolerance, anOriginal, aFullDegree, aVariableExponent);
  for (size_t aRootIndex = 0; aRootIndex < aResult.NbRoots; ++aRootIndex)
  {
    if (aResult.Multiplicities[aRootIndex] > 1)
    {
      continue;
    }
    long double aRoot =
      std::scalbn(static_cast<long double>(aResult.Roots[aRootIndex]), -aVariableExponent);
    for (uint32_t anIteration = 0; anIteration < Utils::THE_POLISH_MAX_ITERATIONS; ++anIteration)
    {
      const Utils::LongEvaluation anEval = Utils::Evaluate(aLongScaled, aFullDegree, aRoot);
      if (anEval.Derivative == 0.0L || !std::isfinite(anEval.Derivative))
      {
        break;
      }
      const long double aStep = anEval.Value / anEval.Derivative;
      if (!std::isfinite(aStep))
      {
        break;
      }
      aRoot -= aStep;
      if (std::abs(aStep) <= LDBL_EPSILON * std::max(1.0L, std::abs(aRoot)))
      {
        break;
      }
    }
    aResult.Roots[aRootIndex] = static_cast<double>(std::scalbn(aRoot, aVariableExponent));
  }
  // Polishing moves each root alone, so order of roots can change.
  for (size_t i = 1; i < aResult.NbRoots; ++i)
  {
    for (size_t j = i; j > 0 && aResult.Roots[j - 1] > aResult.Roots[j]; --j)
    {
      std::swap(aResult.Roots[j - 1], aResult.Roots[j]);
      std::swap(aResult.Multiplicities[j - 1], aResult.Multiplicities[j]);
    }
  }

  for (size_t aRootIndex = 0; aRootIndex < aResult.NbRoots; ++aRootIndex)
  {
    const long double aScaledRoot =
      std::scalbn(static_cast<long double>(aResult.Roots[aRootIndex]), -aVariableExponent);
    if (!Utils::HasRelativeResidual(aLongScaled,
                                    aFullDegree,
                                    aScaledRoot,
                                    static_cast<long double>(Utils::THE_ROOT_VERIFICATION_FACTOR)
                                      * theTolerance))
    {
      aResult.Status = MathUtils::Status::NumericalError;
      return aResult;
    }
  }
  for (size_t aRootIndex = 0; aRootIndex < aResult.NbComplexRoots; ++aRootIndex)
  {
    const std::complex<double> aScaledRoot =
      aResult.ComplexRoots[aRootIndex] * std::scalbn(1.0, -aVariableExponent);
    if (!Utils::HasSmallResidual(anOriginal,
                                 aFullDegree,
                                 aScaledRoot,
                                 Utils::THE_ROOT_VERIFICATION_FACTOR * theTolerance))
    {
      aResult.Status = MathUtils::Status::NumericalError;
      return aResult;
    }
  }

  aResult.Status = MathUtils::Status::OK;
  return aResult;
}

//! Real and complex roots of a*x^5 + b*x^4 + c*x^3 + d*x^2 + e*x + f; only real ones if a = 0.
inline GeneralPolyResult Quintic(double theA,
                                 double theB,
                                 double theC,
                                 double theD,
                                 double theE,
                                 double theF)
{
  const double aCoefficients[6] = {theF, theE, theD, theC, theB, theA};
  if (theA == 0.0)
  {
    return Quartic(theB, theC, theD, theE, theF);
  }
  return Laguerre(NCollection_Array1<double>(aCoefficients[0], 0, 5));
}

//! Real and complex roots of a*x^6 + b*x^5 + ... + f*x + g; see Quintic() if a = 0.
inline GeneralPolyResult Sextic(double theA,
                                double theB,
                                double theC,
                                double theD,
                                double theE,
                                double theF,
                                double theG)
{
  const double aCoefficients[7] = {theG, theF, theE, theD, theC, theB, theA};
  if (theA == 0.0)
  {
    return Quintic(theB, theC, theD, theE, theF, theG);
  }
  return Laguerre(NCollection_Array1<double>(aCoefficients[0], 0, 6));
}

} // namespace MathPoly

#endif // _MathPoly_Laguerre_HeaderFile
