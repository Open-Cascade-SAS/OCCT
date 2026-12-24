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

#ifndef _MathPoly_LowDegree_HeaderFile
#define _MathPoly_LowDegree_HeaderFile

#include <MathPoly_Types.hxx>
#include <MathUtils_Core.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

//! Real roots of polynomials of degree 3 and 4 in double arithmetic.
//!
//! SolveCertified() is fast and returns a result only if all roots are clearly simple.
//! SolveIsolated() handles all other cases: nearly multiple roots and coefficients of very
//! different magnitude. It evaluates polynomials by a compensated Horner scheme.
//!
//! All functions of this namespace expect coefficients ordered from constant term upwards and
//! scaled by ScaleLow(), so that leading coefficient is in [1, 2) and no coefficient exceeds 2.
namespace MathPoly
{
namespace LowDegree
{

//! Highest degree of these solvers.
inline constexpr size_t THE_MAX_DEGREE = 4;

//! Largest magnitude of binary exponent of variable scaling.
inline constexpr int THE_MAX_VARIABLE_EXPONENT = 1000;

//! Fast path is used only if scaled coefficients are not below this magnitude.
inline constexpr double THE_MIN_SCALED_COEFFICIENT = 0x1p-500;

//! Relative size of a Newton step after which error is at rounding level.
inline constexpr double THE_NEWTON_STEP_TOLERANCE = 1.0e-8;

//! Relative size of a compensated Newton step which ends polishing of a root.
inline constexpr double THE_POLISH_STEP_TOLERANCE = 1.0e-12;

//! Factor of Kahan's start point of a monotonic cubic: real root of x^3 = x + 1.
inline constexpr double THE_KAHAN_START_FACTOR = 1.324718;

//! Smallest relative residual accepted by final verification of an isolated root.
inline constexpr double THE_MIN_RESIDUAL_TOLERANCE = 0x1p-55;

//! |p(x)| / sum |a_i x^i| above which sign of p(x) is certain.
inline constexpr double THE_CERTAIN_VALUE = 128.0 * MathUtils::THE_EPSILON;

//! |x p'(x)| relative to sum |a_i x^i| above which a root x is clearly simple.
inline constexpr double THE_CERTAIN_SLOPE = 1.0e-12;

//! Value, first derivative and sum |a_i x^i| of a polynomial.
struct Evaluation
{
  double Value;
  double Derivative;
  double Magnitude;
};

//! Evaluates by Horner scheme.
inline Evaluation Evaluate(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                           const size_t                                  theDegree,
                           const double                                  theX)
{
  Evaluation   aResult{theCoefficients[theDegree], 0.0, std::abs(theCoefficients[theDegree])};
  const double anAbsX = std::abs(theX);
  for (size_t anIndex = theDegree; anIndex-- > 0;)
  {
    const double aCoefficient = theCoefficients[anIndex];
    aResult.Derivative        = aResult.Derivative * theX + aResult.Value;
    aResult.Value             = aResult.Value * theX + aCoefficient;
    aResult.Magnitude         = aResult.Magnitude * anAbsX + std::abs(aCoefficient);
  }
  return aResult;
}

//! p(x) by compensated Horner scheme.
inline double CompensatedValue(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                               const size_t                                  theDegree,
                               const double                                  theX)
{
  double aValue  = theCoefficients[theDegree];
  double anError = 0.0;
  for (size_t anIndex = theDegree; anIndex-- > 0;)
  {
    const double aCoefficient  = theCoefficients[anIndex];
    const double aProduct      = aValue * theX;
    const double aProductError = std::fma(aValue, theX, -aProduct);
    const double aSum          = aProduct + aCoefficient;
    const double aRest         = aSum - aProduct;
    const double aSumError     = (aProduct - (aSum - aRest)) + (aCoefficient - aRest);
    aValue                     = aSum;
    anError                    = anError * theX + (aProductError + aSumError);
  }
  return aValue + anError;
}

//! Binary exponent, same as std::ilogb().
inline int Exponent(const double theValue)
{
  uint64_t aBits = 0;
  std::memcpy(&aBits, &theValue, sizeof(aBits));
  const int aBiased = static_cast<int>((aBits >> 52) & 0x7FF);
  return aBiased != 0 ? aBiased - 1023 : std::ilogb(theValue);
}

//! Returns theValue * 2^thePower.
inline double ScaleByPowerOfTwo(const double theValue, const int thePower)
{
  if (thePower < -1022 || thePower > 1023)
  {
    return std::scalbn(theValue, thePower);
  }
  const uint64_t aBits   = static_cast<uint64_t>(thePower + 1023) << 52;
  double         aFactor = 0.0;
  std::memcpy(&aFactor, &aBits, sizeof(aFactor));
  return theValue * aFactor;
}

//! Scales x = 2^theExponent * y and coefficients so leading one is in [1, 2).
//! @return false if a scaled coefficient is too small to be represented exactly
inline bool ScaleLow(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                     const size_t                                  theDegree,
                     std::array<double, THE_MAX_DEGREE + 1>&       theScaled,
                     int&                                          theExponent)
{
  std::array<int, THE_MAX_DEGREE + 1> anExponents{};
  for (size_t anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    if (theCoefficients[anIndex] != 0.0)
    {
      anExponents[anIndex] = Exponent(theCoefficients[anIndex]);
    }
  }
  const int aLeading  = anExponents[theDegree];
  int       aVariable = -THE_MAX_VARIABLE_EXPONENT;
  for (size_t anIndex = 0; anIndex < theDegree; ++anIndex)
  {
    if (theCoefficients[anIndex] != 0.0)
    {
      // Integer division rounded upwards.
      const int aDifference = anExponents[anIndex] - aLeading;
      const int aDivisor    = static_cast<int>(theDegree - anIndex);
      aVariable             = std::max(aVariable,
                           aDifference >= 0 ? (aDifference + aDivisor - 1) / aDivisor
                                                        : -((-aDifference) / aDivisor));
    }
  }
  theExponent       = std::min(THE_MAX_VARIABLE_EXPONENT, aVariable);
  const int aCommon = aLeading + static_cast<int>(theDegree) * theExponent;
  bool      isExact = true;
  theScaled         = {};
  for (size_t anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    if (theCoefficients[anIndex] != 0.0)
    {
      const double aValue = ScaleByPowerOfTwo(theCoefficients[anIndex],
                                              static_cast<int>(anIndex) * theExponent - aCommon);
      isExact             = isExact && std::abs(aValue) >= THE_MIN_SCALED_COEFFICIENT;
      theScaled[anIndex]  = aValue;
    }
  }
  return isExact;
}

//! Returns a bound on absolute values of all roots.
inline double RootBound(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                        const size_t                                  theDegree)
{
  double aMaximum = 0.0;
  for (size_t anIndex = 0; anIndex < theDegree; ++anIndex)
  {
    aMaximum = std::max(aMaximum, std::abs(theCoefficients[anIndex]));
  }
  return 1.0 + aMaximum / std::abs(theCoefficients[theDegree]);
}

//! Coefficients of derivative.
inline std::array<double, THE_MAX_DEGREE + 1> Derivative(
  const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
  const size_t                                  theDegree)
{
  std::array<double, THE_MAX_DEGREE + 1> aResult{};
  for (size_t anIndex = 1; anIndex <= theDegree; ++anIndex)
  {
    aResult[anIndex - 1] = static_cast<double>(anIndex) * theCoefficients[anIndex];
  }
  return aResult;
}

//! Returns b^2 - 4*a*c; rounding error of product 4*a*c is computed and added.
inline double Discriminant(const double theA, const double theB, const double theC)
{
  const double aFourAC       = 4.0 * theA * theC;
  const double aProductError = std::fma(-4.0 * theA, theC, aFourAC);
  return std::fma(theB, theB, -aFourAC) + aProductError;
}

//! Two real roots of a*x^2 + b*x + c in no particular order.
//! @param theDiscriminant positive discriminant, see Discriminant()
inline std::array<double, 2> QuadraticRoots(const double theA,
                                            const double theB,
                                            const double theC,
                                            const double theDiscriminant)
{
  // Sum has no cancellation; other root follows from product of roots.
  const double aSum = -0.5 * (theB + std::copysign(std::sqrt(theDiscriminant), theB));
  return {aSum / theA, theC / aSum};
}

//! Ascending real roots of a*x^2 + b*x + c (a != 0); 0 if discriminant is not positive.
inline size_t SimpleQuadraticRoots(const double                        theA,
                                   const double                        theB,
                                   const double                        theC,
                                   std::array<double, THE_MAX_DEGREE>& theRoots)
{
  const double aDiscriminant = Discriminant(theA, theB, theC);
  if (!(aDiscriminant > 0.0))
  {
    return 0;
  }
  const std::array<double, 2> aRoots = QuadraticRoots(theA, theB, theC, aDiscriminant);
  theRoots[0]                        = std::min(aRoots[0], aRoots[1]);
  theRoots[1]                        = std::max(aRoots[0], aRoots[1]);
  return 2;
}

//! Approximate root of a polynomial with a sign change in [theLeft, theRight]; verify it.
//! @return false if iteration did not converge
inline bool BracketedNewton(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                            const size_t                                  theDegree,
                            double                                        theLeft,
                            double                                        theRight,
                            const bool                                    theIsNegativeAtLeft,
                            double                                        theStart,
                            double&                                       theRoot)
{
  constexpr uint32_t THE_MAX_ITERATIONS = 100;
  double aRoot = theStart > theLeft && theStart < theRight ? theStart : 0.5 * (theLeft + theRight);
  for (uint32_t anIteration = 0; anIteration < THE_MAX_ITERATIONS; ++anIteration)
  {
    const Evaluation anEval = Evaluate(theCoefficients, theDegree, aRoot);
    if (std::abs(anEval.Value) <= 2.0 * MathUtils::THE_EPSILON * anEval.Magnitude)
    {
      theRoot = aRoot;
      return true;
    }
    if ((anEval.Value < 0.0) == theIsNegativeAtLeft)
    {
      theLeft = aRoot;
    }
    else
    {
      theRight = aRoot;
    }
    double     aNext    = aRoot - anEval.Value / anEval.Derivative;
    const bool isNewton = aNext > theLeft && aNext < theRight;
    if (!isNewton)
    {
      aNext = 0.5 * (theLeft + theRight);
    }
    if (std::abs(aNext - aRoot)
        <= (isNewton ? THE_NEWTON_STEP_TOLERANCE : 4.0 * MathUtils::THE_EPSILON) * std::abs(aNext))
    {
      theRoot = aNext;
      return true;
    }
    aRoot = aNext;
  }
  return false;
}

//! Finds one root between consecutive (ascending) critical points where sign changes.
//! @param[out] theRoots ascending roots
//! @return false if an iteration did not converge
inline bool RootsBetween(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                         const size_t                                  theDegree,
                         const std::array<double, THE_MAX_DEGREE>&     theCritical,
                         const std::array<double, THE_MAX_DEGREE>&     theValues,
                         const size_t                                  theNbCritical,
                         std::array<double, THE_MAX_DEGREE>&           theRoots,
                         size_t&                                       theNbRoots)
{
  const bool   isNegativeAtPlus  = theCoefficients[theDegree] < 0.0;
  const bool   isNegativeAtMinus = (theDegree % 2 == 0) == isNegativeAtPlus;
  const double aBound            = RootBound(theCoefficients, theDegree);
  theNbRoots                     = 0;
  for (size_t aPiece = 0; aPiece <= theNbCritical; ++aPiece)
  {
    const bool hasLeft           = aPiece > 0;
    const bool hasRight          = aPiece < theNbCritical;
    const bool isNegativeAtLeft  = hasLeft ? theValues[aPiece - 1] < 0.0 : isNegativeAtMinus;
    const bool isNegativeAtRight = hasRight ? theValues[aPiece] < 0.0 : isNegativeAtPlus;
    if (isNegativeAtLeft == isNegativeAtRight)
    {
      continue;
    }
    const double aLeft  = hasLeft ? theCritical[aPiece - 1] : -aBound;
    const double aRight = hasRight ? theCritical[aPiece] : aBound;
    double       aStart = 0.5 * (aLeft + aRight);
    if (hasLeft || hasRight)
    {
      // Start at root of parabola that osculates at nearer critical point.
      const bool isFromLeft =
        hasLeft && (!hasRight || std::abs(theValues[aPiece - 1]) < std::abs(theValues[aPiece]));
      const size_t anIndex = isFromLeft ? aPiece - 1 : aPiece;
      const double aPoint  = theCritical[anIndex];
      double       aSecond = 0.0;
      for (size_t aPower = theDegree; aPower >= 2; --aPower)
      {
        aSecond =
          aSecond * aPoint + static_cast<double>(aPower * (aPower - 1)) * theCoefficients[aPower];
      }
      const double aSquare = -2.0 * theValues[anIndex] / aSecond;
      if (aSquare > 0.0)
      {
        aStart = isFromLeft ? aPoint + std::sqrt(aSquare) : aPoint - std::sqrt(aSquare);
      }
    }
    else if (theDegree == 3)
    {
      // Monotonic cubic: Kahan's start point beyond root, from inflection point.
      const double     anInflection = -theCoefficients[2] / (3.0 * theCoefficients[3]);
      const Evaluation anEval       = Evaluate(theCoefficients, theDegree, anInflection);
      const double     aValue       = anEval.Value / theCoefficients[3];
      const double     aSlope       = -anEval.Derivative / theCoefficients[3];
      const double     aDistance =
        std::max(std::cbrt(std::abs(aValue)), aSlope > 0.0 ? std::sqrt(aSlope) : 0.0);
      aStart = anInflection - std::copysign(THE_KAHAN_START_FACTOR * aDistance, aValue);
    }
    double aRoot = 0.0;
    if (!BracketedNewton(theCoefficients,
                         theDegree,
                         aLeft,
                         aRight,
                         isNegativeAtLeft,
                         aStart,
                         aRoot))
    {
      return false;
    }
    theRoots[theNbRoots++] = aRoot;
  }
  return true;
}

//! Ascending points where derivative of a degree 3 or 4 polynomial changes sign.
//! @return false if an iteration did not converge
inline bool CriticalPoints(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                           const size_t                                  theDegree,
                           std::array<double, THE_MAX_DEGREE>&           theCritical,
                           size_t&                                       theNbCritical,
                           std::array<double, THE_MAX_DEGREE>&           theInflections,
                           size_t&                                       theNbInflections)
{
  if (theDegree == 3)
  {
    theNbCritical = SimpleQuadraticRoots(3.0 * theCoefficients[3],
                                         2.0 * theCoefficients[2],
                                         theCoefficients[1],
                                         theCritical);
    return true;
  }
  const std::array<double, THE_MAX_DEGREE + 1> aDerivative = Derivative(theCoefficients, theDegree);
  theNbInflections = SimpleQuadraticRoots(3.0 * aDerivative[3],
                                          2.0 * aDerivative[2],
                                          aDerivative[1],
                                          theInflections);
  std::array<double, THE_MAX_DEGREE> aValues{};
  for (size_t anIndex = 0; anIndex < theNbInflections; ++anIndex)
  {
    aValues[anIndex] = Evaluate(aDerivative, 3, theInflections[anIndex]).Value;
  }
  return RootsBetween(aDerivative,
                      3,
                      theInflections,
                      aValues,
                      theNbInflections,
                      theCritical,
                      theNbCritical);
}

//! True if polynomial and its derivative may both vanish at an inflection point.
inline bool IsFlatRootAt(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                         const size_t                                  theDegree,
                         const double                                  theX)
{
  const Evaluation anEval = Evaluate(theCoefficients, theDegree, theX);
  return std::abs(anEval.Derivative * theX) <= THE_CERTAIN_SLOPE * anEval.Magnitude
         && std::abs(anEval.Value) <= THE_CERTAIN_VALUE * anEval.Magnitude;
}

//! Fast path for simple roots.
//! @param[out] theRoots ascending roots, all distinct and simple
//! @return false if result is not certain and SolveIsolated() has to be used
inline bool SolveCertified(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                           const size_t                                  theDegree,
                           std::array<double, THE_MAX_DEGREE>&           theRoots,
                           size_t&                                       theNbRoots)
{
  if (theCoefficients[0] == 0.0)
  {
    return false;
  }
  std::array<double, THE_MAX_DEGREE> aCritical{};
  size_t                             aNbCritical = 0;
  // Filled for degree 4 only.
  std::array<double, THE_MAX_DEGREE> anInflections{};
  size_t                             aNbInflections = 0;
  if (!CriticalPoints(theCoefficients,
                      theDegree,
                      aCritical,
                      aNbCritical,
                      anInflections,
                      aNbInflections))
  {
    return false;
  }
  std::array<double, THE_MAX_DEGREE> aValues{};
  for (size_t anIndex = 0; anIndex < aNbCritical; ++anIndex)
  {
    const Evaluation anEval = Evaluate(theCoefficients, theDegree, aCritical[anIndex]);
    if (!(std::abs(anEval.Value) > THE_CERTAIN_VALUE * anEval.Magnitude))
    {
      return false;
    }
    aValues[anIndex] = anEval.Value;
  }
  if (theDegree == 3)
  {
    if (IsFlatRootAt(theCoefficients, theDegree, -theCoefficients[2] / (3.0 * theCoefficients[3])))
    {
      return false;
    }
  }
  else if (theDegree == 4)
  {
    for (size_t anIndex = 0; anIndex < aNbInflections; ++anIndex)
    {
      if (IsFlatRootAt(theCoefficients, theDegree, anInflections[anIndex]))
      {
        return false;
      }
    }
  }
  if (!RootsBetween(theCoefficients,
                    theDegree,
                    aCritical,
                    aValues,
                    aNbCritical,
                    theRoots,
                    theNbRoots))
  {
    return false;
  }

  // Newton steps with compensated values give roots to last digits.
  constexpr uint32_t THE_MAX_POLISH = 4;
  for (size_t anIndex = 0; anIndex < theNbRoots; ++anIndex)
  {
    double aRoot       = theRoots[anIndex];
    bool   isConverged = false;
    for (uint32_t anIteration = 0; anIteration < THE_MAX_POLISH && !isConverged; ++anIteration)
    {
      const Evaluation anEval = Evaluate(theCoefficients, theDegree, aRoot);
      if (!(std::abs(anEval.Derivative * aRoot) > THE_CERTAIN_SLOPE * anEval.Magnitude))
      {
        return false;
      }
      const double aStep = CompensatedValue(theCoefficients, theDegree, aRoot) / anEval.Derivative;
      aRoot -= aStep;
      // Error after a step is of order of step squared.
      isConverged = std::abs(aStep) <= THE_POLISH_STEP_TOLERANCE * std::abs(aRoot);
    }
    if (!isConverged)
    {
      return false;
    }
    theRoots[anIndex] = aRoot;
  }
  return true;
}

//! |p(x)| relative to sum |a_i x^i| up to which a critical point is a root, RootCriterion::Exact.
inline constexpr double THE_DISTINCT_ROOT_TOLERANCE = 0x1p-70;

//! Same for RootCriterion::WithinCoefficientRounding.
inline constexpr double THE_ROUNDED_ROOT_TOLERANCE = 4.0 * MathUtils::THE_EPSILON;

//! Relative residual of successive derivatives up to which a root is repeated.
inline constexpr double THE_MULTIPLICITY_TOLERANCE = 0x1p-48;

//! True if |p(x)| <= theTolerance * sum |a_i x^i|; relative, so roots near zero stay distinct.
inline bool HasSmallValue(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                          const size_t                                  theDegree,
                          const double                                  theX,
                          const double                                  theTolerance)
{
  const double aMagnitude = Evaluate(theCoefficients, theDegree, theX).Magnitude;
  const double aValue     = CompensatedValue(theCoefficients, theDegree, theX);
  return std::isfinite(aValue) && std::abs(aValue) <= theTolerance * aMagnitude;
}

//! Root of a monotonic polynomial with a sign change: Newton steps with bisection fallback.
inline double IsolatedRoot(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                           const size_t                                  theDegree,
                           double                                        theLeft,
                           double                                        theRight,
                           const bool                                    theIsNegativeAtLeft)
{
  // Bound covers bisection towards roots many binary orders smaller than initial interval.
  constexpr uint32_t THE_MAX_BISECTIONS = 2400;
  double             aRoot              = 0.5 * (theLeft + theRight);
  double             aPreviousStep      = theRight - theLeft;
  for (uint32_t anIteration = 0; anIteration < THE_MAX_BISECTIONS; ++anIteration)
  {
    const double aValue = CompensatedValue(theCoefficients, theDegree, aRoot);
    if (aValue == 0.0)
    {
      break;
    }
    if ((aValue < 0.0) == theIsNegativeAtLeft)
    {
      theLeft = aRoot;
    }
    else
    {
      theRight = aRoot;
    }
    double aNext = aRoot - aValue / Evaluate(theCoefficients, theDegree, aRoot).Derivative;
    if (!(aNext > theLeft && aNext < theRight) || std::abs(aNext - aRoot) > 0.5 * aPreviousStep)
    {
      aNext = 0.5 * (theLeft + theRight);
      if (aNext == theLeft || aNext == theRight)
      {
        break;
      }
    }
    aPreviousStep = std::abs(aNext - aRoot);
    aRoot         = aNext;
    if (aPreviousStep <= MathUtils::THE_EPSILON * std::abs(aRoot))
    {
      break;
    }
  }
  return aRoot;
}

//! Appends a root unless it equals one already stored up to last digits.
inline void AppendDistinct(std::array<double, THE_MAX_DEGREE>& theRoots,
                           size_t&                             theNbRoots,
                           const double                        theRoot)
{
  const double aTolerance = 2.0 * MathUtils::THE_EPSILON * std::abs(theRoot);
  for (size_t anIndex = 0; anIndex < theNbRoots; ++anIndex)
  {
    if (std::abs(theRoots[anIndex] - theRoot) <= aTolerance)
    {
      return;
    }
  }
  if (theNbRoots < theRoots.size())
  {
    theRoots[theNbRoots++] = theRoot;
  }
}

//! Appends distinct real roots, isolated between roots of derivative.
//! @return false if a root is not finite
inline bool DistinctRoots(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                          const size_t                                  theDegree,
                          std::array<double, THE_MAX_DEGREE>&           theRoots,
                          size_t&                                       theNbRoots,
                          const double                                  theTolerance)
{
  if (theDegree == 1)
  {
    const double aRoot = -theCoefficients[0] / theCoefficients[1];
    if (!std::isfinite(aRoot))
    {
      return false;
    }
    AppendDistinct(theRoots, theNbRoots, aRoot);
    return true;
  }

  if (theCoefficients[0] == 0.0)
  {
    // Bisection cannot reach an exact zero root with relative accuracy, so it is divided out.
    std::array<double, THE_MAX_DEGREE + 1> aQuotient{};
    for (size_t anIndex = 1; anIndex <= theDegree; ++anIndex)
    {
      aQuotient[anIndex - 1] = theCoefficients[anIndex];
    }
    if (!DistinctRoots(aQuotient, theDegree - 1, theRoots, theNbRoots, theTolerance))
    {
      return false;
    }
    AppendDistinct(theRoots, theNbRoots, 0.0);
    return true;
  }

  if (theDegree == 2)
  {
    const double aCritical = -theCoefficients[1] / (2.0 * theCoefficients[2]);
    if (HasSmallValue(theCoefficients, theDegree, aCritical, theTolerance))
    {
      AppendDistinct(theRoots, theNbRoots, aCritical);
      return true;
    }
    std::array<double, THE_MAX_DEGREE> aSimple{};
    const size_t                       aNbSimple =
      SimpleQuadraticRoots(theCoefficients[2], theCoefficients[1], theCoefficients[0], aSimple);
    for (size_t anIndex = 0; anIndex < aNbSimple; ++anIndex)
    {
      AppendDistinct(theRoots, theNbRoots, aSimple[anIndex]);
    }
    return true;
  }

  std::array<double, THE_MAX_DEGREE> aCritical{};
  size_t                             aNbCritical = 0;
  if (!DistinctRoots(Derivative(theCoefficients, theDegree),
                     theDegree - 1,
                     aCritical,
                     aNbCritical,
                     theTolerance))
  {
    return false;
  }
  std::sort(aCritical.begin(), aCritical.begin() + aNbCritical);

  // Points which divide range, flags of values within rounding and signs of values.
  std::array<double, THE_MAX_DEGREE + 2> aPoints{};
  std::array<bool, THE_MAX_DEGREE + 2>   anIsRoot{};
  std::array<bool, THE_MAX_DEGREE + 2>   anIsNegative{};
  size_t                                 aNbPoints = 0;
  const double                           aBound    = RootBound(theCoefficients, theDegree);
  aPoints[aNbPoints++]                             = -aBound;
  for (size_t anIndex = 0; anIndex < aNbCritical; ++anIndex)
  {
    if (anIndex != 0 && aCritical[anIndex] == aCritical[anIndex - 1])
    {
      continue;
    }
    anIsRoot[aNbPoints] =
      HasSmallValue(theCoefficients, theDegree, aCritical[anIndex], theTolerance);
    if (anIsRoot[aNbPoints])
    {
      AppendDistinct(theRoots, theNbRoots, aCritical[anIndex]);
    }
    aPoints[aNbPoints++] = aCritical[anIndex];
  }
  aPoints[aNbPoints++] = aBound;

  for (size_t anIndex = 0; anIndex < aNbPoints; ++anIndex)
  {
    anIsNegative[anIndex] = CompensatedValue(theCoefficients, theDegree, aPoints[anIndex]) < 0.0;
  }
  for (size_t anIndex = 1; anIndex < aNbPoints; ++anIndex)
  {
    const double aLeft = aPoints[anIndex - 1], aRight = aPoints[anIndex];
    if (anIsRoot[anIndex - 1] || anIsRoot[anIndex]
        || anIsNegative[anIndex - 1] == anIsNegative[anIndex])
    {
      continue;
    }
    AppendDistinct(
      theRoots,
      theNbRoots,
      IsolatedRoot(theCoefficients, theDegree, aLeft, aRight, anIsNegative[anIndex - 1]));
  }
  return true;
}

//! Distributes degree among distinct roots by signs between them.
//! @param[in] theRoots ascending distinct roots, at most theDegree
//! @param[in] theSuggested multiplicity of each root according to its derivatives
//! @param[out] theMultiplicities multiplicity of each root, their sum is at most theDegree
inline void AssignMultiplicities(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                                 const size_t                                  theDegree,
                                 const std::array<double, THE_MAX_DEGREE>&     theRoots,
                                 const size_t                                  theNbRoots,
                                 const std::array<uint8_t, THE_MAX_DEGREE>&    theSuggested,
                                 std::array<uint8_t, THE_MAX_DEGREE>&          theMultiplicities)
{
  const bool isNegativeAtPlus = theCoefficients[theDegree] < 0.0;
  // |p(x)| between two neighbouring roots, relative to sum of absolute values of its terms.
  std::array<double, THE_MAX_DEGREE> aGaps{};
  bool                               isNegative = (theDegree % 2 == 0) == isNegativeAtPlus;
  size_t                             aSum       = 0;
  for (size_t anIndex = 0; anIndex < theNbRoots; ++anIndex)
  {
    bool isNegativeAfter = isNegativeAtPlus;
    if (anIndex + 1 < theNbRoots)
    {
      const double aMiddle = 0.5 * (theRoots[anIndex] + theRoots[anIndex + 1]);
      const double aValue  = CompensatedValue(theCoefficients, theDegree, aMiddle);
      aGaps[anIndex]  = std::abs(aValue) / Evaluate(theCoefficients, theDegree, aMiddle).Magnitude;
      isNegativeAfter = aValue == 0.0 ? isNegative : aValue < 0.0;
    }
    theMultiplicities[anIndex] = isNegativeAfter == isNegative ? 2 : 1;
    aSum += theMultiplicities[anIndex];
    isNegative = isNegativeAfter;
  }

  // Sum has parity of degree. If it is too large, two double roots with smallest value between them
  // become simple.
  for (; aSum > theDegree; aSum -= 2)
  {
    size_t aFirst = 0, aSecond = 0;
    double aSmallest = std::numeric_limits<double>::infinity();
    for (size_t aLeft = 0; aLeft < theNbRoots; ++aLeft)
    {
      double aLargest = 0.0;
      for (size_t aRight = aLeft + 1; aRight < theNbRoots; ++aRight)
      {
        aLargest = std::max(aLargest, aGaps[aRight - 1]);
        if (theMultiplicities[aLeft] == 2 && theMultiplicities[aRight] == 2 && aLargest < aSmallest)
        {
          aFirst    = aLeft;
          aSecond   = aRight;
          aSmallest = aLargest;
        }
      }
    }
    theMultiplicities[aFirst]  = 1;
    theMultiplicities[aSecond] = 1;
  }

  for (; aSum + 2 <= theDegree; aSum += 2)
  {
    size_t aChosen  = theNbRoots;
    size_t anExcess = 0;
    for (size_t anIndex = 0; anIndex < theNbRoots; ++anIndex)
    {
      if (theSuggested[anIndex] > theMultiplicities[anIndex] + anExcess)
      {
        aChosen  = anIndex;
        anExcess = theSuggested[anIndex] - theMultiplicities[anIndex];
      }
    }
    if (aChosen == theNbRoots)
    {
      break;
    }
    theMultiplicities[aChosen] += 2;
  }
}

//! General path, including repeated roots.
//! @param[out] theRoots ascending distinct roots of scaled polynomial
//! @param[out] theMultiplicities multiplicity of each root
//! @return false if roots could not be computed and verified
inline bool SolveIsolated(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                          const size_t                                  theDegree,
                          const RootCriterion                           theCriterion,
                          std::array<double, THE_MAX_DEGREE>&           theRoots,
                          std::array<uint8_t, THE_MAX_DEGREE>&          theMultiplicities,
                          size_t&                                       theNbRoots)
{
  const bool   isRounded  = theCriterion == RootCriterion::WithinCoefficientRounding;
  const double aTolerance = isRounded ? THE_ROUNDED_ROOT_TOLERANCE : THE_DISTINCT_ROOT_TOLERANCE;
  theNbRoots              = 0;
  if (!DistinctRoots(theCoefficients, theDegree, theRoots, theNbRoots, aTolerance))
  {
    return false;
  }
  std::sort(theRoots.begin(), theRoots.begin() + theNbRoots);

  std::array<uint8_t, THE_MAX_DEGREE> aSuggested{};
  for (size_t aRootIndex = 0; aRootIndex < theNbRoots; ++aRootIndex)
  {
    const double                           aRoot             = theRoots[aRootIndex];
    std::array<double, THE_MAX_DEGREE + 1> aDerivative       = theCoefficients;
    size_t                                 aDerivativeDegree = theDegree;
    uint8_t                                aMultiplicity     = 1;
    while (aMultiplicity < theDegree && aDerivativeDegree > 0)
    {
      const std::array<double, THE_MAX_DEGREE + 1> aNext =
        Derivative(aDerivative, aDerivativeDegree);
      --aDerivativeDegree;
      if (!HasSmallValue(aNext, aDerivativeDegree, aRoot, THE_MULTIPLICITY_TOLERANCE))
      {
        break;
      }
      ++aMultiplicity;
      aDerivative = aNext;
    }

    // Root is rounded to double, which contributes |p'(x)| * ulp(x) to residual.
    const Evaluation anEval = Evaluate(theCoefficients, theDegree, aRoot);
    const double     aLimit = std::max(THE_MIN_RESIDUAL_TOLERANCE, aTolerance) * anEval.Magnitude
                          + 2.0 * MathUtils::THE_EPSILON * std::abs(aRoot * anEval.Derivative);
    if (!(std::abs(CompensatedValue(theCoefficients, theDegree, aRoot)) <= aLimit))
    {
      return false;
    }
    aSuggested[aRootIndex] = aMultiplicity;
  }
  AssignMultiplicities(theCoefficients,
                       theDegree,
                       theRoots,
                       theNbRoots,
                       aSuggested,
                       theMultiplicities);
  return true;
}

//! Solves degree 3 or 4 with finite coefficients and a non-zero leading one, constant term first.
inline PolyResult Solve(const std::array<double, THE_MAX_DEGREE + 1>& theCoefficients,
                        const size_t                                  theDegree,
                        const RootCriterion                           theCriterion)
{
  PolyResult                             aResult;
  std::array<double, THE_MAX_DEGREE + 1> aScaled{};
  int                                    anExponent = 0;
  const bool isExact = ScaleLow(theCoefficients, theDegree, aScaled, anExponent);

  std::array<double, THE_MAX_DEGREE>  aRoots{};
  std::array<uint8_t, THE_MAX_DEGREE> aMultiplicities{1, 1, 1, 1};
  size_t                              aNbRoots = 0;
  if (!isExact || !SolveCertified(aScaled, theDegree, aRoots, aNbRoots))
  {
    if (!SolveIsolated(aScaled, theDegree, theCriterion, aRoots, aMultiplicities, aNbRoots))
    {
      aResult.Status = MathUtils::Status::NumericalError;
      return aResult;
    }
  }
  for (size_t anIndex = 0; anIndex < aNbRoots; ++anIndex)
  {
    const double aRoot = ScaleByPowerOfTwo(aRoots[anIndex], anExponent);
    if (!std::isfinite(aRoot))
    {
      aResult.Status  = MathUtils::Status::NumericalError;
      aResult.NbRoots = 0;
      return aResult;
    }
    aResult.Roots[anIndex]          = aRoot;
    aResult.Multiplicities[anIndex] = aMultiplicities[anIndex];
    aResult.NbRoots                 = anIndex + 1;
  }
  aResult.Status = MathUtils::Status::OK;
  return aResult;
}

} // namespace LowDegree
} // namespace MathPoly

#endif // _MathPoly_LowDegree_HeaderFile
