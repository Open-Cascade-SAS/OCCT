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

#ifndef _MathInteg_Kronrod_HeaderFile
#define _MathInteg_Kronrod_HeaderFile

#include <MathUtils_Core.hxx>
#include <MathInteg_Utils.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_FunctorScalar.hxx>
#include <MathUtils_Gauss.hxx>
#include <MathUtils_GaussKronrodWeights.hxx>
#include <Standard_Real.hxx>

#include <NCollection_LinearVector.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace MathInteg
{
using MathUtils::IntegConfig;
using MathUtils::IntegResult;
using MathUtils::QuadratureHalfRule;
using MathUtils::Status;

//! Largest Gauss order accepted by Gauss-Kronrod solvers.
inline constexpr size_t THE_KRONROD_MAX_GAUSS_ORDER =
  (MathUtils::THE_KRONROD_TABLE_MAX_NB_POINTS - 1) / 2;
//! Initial Gauss order used by automatic order selection.
inline constexpr size_t THE_KRONROD_AUTO_INITIAL_ORDER = 7;
//! Default iteration limit of adaptive part of KronrodAuto().
inline constexpr uint32_t THE_KRONROD_AUTO_MAX_ITERATIONS = 50;
//! Smallest error estimate relative to integral of |f| (QUADPACK).
inline constexpr double THE_KRONROD_ROUNDOFF_LIMIT = 50.0 * MathUtils::THE_EPSILON;

//! Configuration for Gauss-Kronrod integration.
struct KronrodConfig : IntegConfig
{
  size_t NbGaussPoints     = THE_KRONROD_AUTO_INITIAL_ORDER; //!< Gauss points, Kronrod uses 2n+1
  double AbsoluteTolerance = 0.0; //!< Absolute error target, zero for relative error only

  //! If true, stops early when noise limits accuracy; integral of a fast oscillation can then be
  //! inaccurate.
  bool StopIfUnresolved = false;

  //! Default constructor.
  KronrodConfig() = default;

  //! Constructor with tolerance.
  explicit KronrodConfig(double theTolerance, uint32_t theMaxIter = 100)
      : IntegConfig(theTolerance, theMaxIter)
  {
  }
};

//! Result of KronrodRule().
struct KronrodRuleResult : IntegResult
{
  //! Integral of |f|, if done
  double AbsIntegral = 0.0;
  //! Integral of |f - mean of f|, if done; equal to error if rule does not resolve f
  double Variation = 0.0;
};

//! QUADPACK error estimate of a Kronrod rule on one interval.
//! @param[in] theDifference absolute difference of Kronrod and embedded Gauss values
//! @param[in] theVariation integral of |f - mean of f| by Kronrod rule
//! @param[in] theAbsIntegral integral of |f| by Kronrod rule
//! @return absolute error estimate, not below roundoff limit of theAbsIntegral
inline double KronrodError(const double theDifference,
                           const double theVariation,
                           const double theAbsIntegral)
{
  // QUADPACK factor of ratio of Gauss-Kronrod difference to variation of function.
  constexpr double THE_ERROR_SCALE = 200.0;
  // QUADPACK exponent of scaled ratio.
  constexpr double THE_ERROR_EXPONENT = 1.5;

  double anError = theDifference;
  if (theVariation != 0.0 && anError != 0.0)
  {
    const double aScale = std::pow(THE_ERROR_SCALE * anError / theVariation, THE_ERROR_EXPONENT);
    anError             = theVariation * std::min(1.0, aScale);
  }
  if (theAbsIntegral > RealSmall() / THE_KRONROD_ROUNDOFF_LIMIT)
  {
    anError = std::max(anError, THE_KRONROD_ROUNDOFF_LIMIT * theAbsIntegral);
  }
  return anError;
}

//! Apply Gauss-Kronrod rule to a single interval.
//!
//! The Gauss-Kronrod rule uses n Gauss points embedded in 2n+1 Kronrod points.
//! The difference between the Gauss and Kronrod estimates provides
//! an error estimate without additional function evaluations.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower integration bound
//! @param theUpper upper integration bound
//! @param theNbGauss number of Gauss points, 1 to 30 (determines rule order)
//! @return integral with error estimate, see KronrodRuleResult
template <typename Function>
KronrodRuleResult KronrodRule(Function& theFunc,
                              double    theLower,
                              double    theUpper,
                              size_t    theNbGauss = 7)
{
  KronrodRuleResult aResult;
  if (const std::optional<KronrodRuleResult> aSpecial =
        Utils::IntegrateSpecialBounds<KronrodRuleResult>(
          theLower,
          theUpper,
          theNbGauss != 0 && theNbGauss <= THE_KRONROD_MAX_GAUSS_ORDER,
          [&] { return KronrodRule(theFunc, theUpper, theLower, theNbGauss); }))
  {
    return *aSpecial;
  }

  // Number of Kronrod points = 2*n + 1
  const size_t aNbKronrod = 2 * theNbGauss + 1;

  // Index i of a half rule is its point -Points[i]; last one is zero.
  const QuadratureHalfRule aGauss   = MathUtils::GetGaussHalfRule(theNbGauss);
  const QuadratureHalfRule aKronrod = MathUtils::GetKronrodHalfRule(aNbKronrod);

  // Transform interval [theLower, theUpper] to [-1, 1]
  const double aHalfLen = 0.5 * (theUpper - theLower);
  const double aMid     = theLower + aHalfLen;

  // Compute Gauss and Kronrod quadratures simultaneously
  const size_t aHalfCount = (aNbKronrod + 1) / 2;

  double aGaussVal   = 0.0;
  double aKronrodVal = 0.0;
  double anAbsVal    = 0.0;

  const auto anEvaluate = [&](double theX, double& theValue) -> Status {
    ++aResult.NbPoints;
    theValue = 0.0;
    if (!std::isfinite(theX))
    {
      return Status::NumericalError;
    }
    if (!theFunc.Value(theX, theValue))
    {
      return Status::CallbackError;
    }
    return std::isfinite(theValue) ? Status::OK : Status::NumericalError;
  };

  // Function values at symmetric points
  std::array<double, THE_KRONROD_MAX_GAUSS_ORDER> aF1;
  std::array<double, THE_KRONROD_MAX_GAUSS_ORDER> aF2;

  // Offsets corresponding to Gauss points embedded in the Kronrod rule.
  for (size_t i = 1; i + 1 < aHalfCount; i += 2)
  {
    const double aDx   = -aHalfLen * aKronrod.HalfPoint(i);
    double       aVal1 = 0.0, aVal2 = 0.0;

    const Status aStatus1 = anEvaluate(aMid + aDx, aVal1);
    if (aStatus1 != Status::OK)
    {
      aResult.Status = aStatus1;
      return aResult;
    }
    const Status aStatus2 = anEvaluate(aMid - aDx, aVal2);
    if (aStatus2 != Status::OK)
    {
      aResult.Status = aStatus2;
      return aResult;
    }

    aF1[i] = aVal1;
    aF2[i] = aVal2;
    aGaussVal += (aVal1 + aVal2) * aGauss.HalfWeight(i / 2);
    aKronrodVal += (aVal1 + aVal2) * aKronrod.HalfWeight(i);
    anAbsVal += (std::abs(aVal1) + std::abs(aVal2)) * aKronrod.HalfWeight(i);
  }

  // Center point
  double       aFc           = 0.0;
  const Status aCenterStatus = anEvaluate(aMid, aFc);
  if (aCenterStatus != Status::OK)
  {
    aResult.Status = aCenterStatus;
    return aResult;
  }

  aKronrodVal += aFc * aKronrod.HalfWeight(aHalfCount - 1);
  anAbsVal += std::abs(aFc) * aKronrod.HalfWeight(aHalfCount - 1);

  // Check if center is also a Gauss point
  if (aHalfCount % 2 == 0)
  {
    aGaussVal += aFc * aGauss.HalfWeight(aHalfCount / 2 - 1);
  }

  // Offsets corresponding to Kronrod-only points.
  for (size_t i = 0; i + 1 < aHalfCount; i += 2)
  {
    const double aDx   = -aHalfLen * aKronrod.HalfPoint(i);
    double       aVal1 = 0.0, aVal2 = 0.0;

    const Status aStatus1 = anEvaluate(aMid + aDx, aVal1);
    if (aStatus1 != Status::OK)
    {
      aResult.Status = aStatus1;
      return aResult;
    }
    const Status aStatus2 = anEvaluate(aMid - aDx, aVal2);
    if (aStatus2 != Status::OK)
    {
      aResult.Status = aStatus2;
      return aResult;
    }

    aF1[i] = aVal1;
    aF2[i] = aVal2;
    aKronrodVal += (aVal1 + aVal2) * aKronrod.HalfWeight(i);
    anAbsVal += (std::abs(aVal1) + std::abs(aVal2)) * aKronrod.HalfWeight(i);
  }

  // QUADPACK-style error estimation:
  // Compute asc = integral of |f(x) - mean|, which measures function variability
  const double aMean = 0.5 * aKronrodVal;
  double       aAsc  = std::abs(aFc - aMean) * aKronrod.HalfWeight(aHalfCount - 1);
  for (size_t i = 0; i + 1 < aHalfCount; ++i)
  {
    aAsc += aKronrod.HalfWeight(i) * (std::abs(aF1[i] - aMean) + std::abs(aF2[i] - aMean));
  }

  // Scale by interval half-length
  aAsc *= aHalfLen;
  anAbsVal *= aHalfLen;
  aKronrodVal *= aHalfLen;
  aGaussVal *= aHalfLen;

  if (!std::isfinite(aAsc) || !std::isfinite(anAbsVal) || !std::isfinite(aKronrodVal)
      || !std::isfinite(aGaussVal))
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }

  const double aAbsError = KronrodError(std::abs(aKronrodVal - aGaussVal), aAsc, anAbsVal);

  aResult.AbsIntegral   = anAbsVal;
  aResult.Variation     = aAsc;
  aResult.Status        = Status::OK;
  aResult.Value         = aKronrodVal;
  aResult.AbsoluteError = aAbsError;
  aResult.NbIterations  = 1;
  return aResult;
}

//! Gauss-Kronrod adaptive integration.
//!
//! Uses adaptive bisection to achieve the requested tolerance.
//! At each subdivision, the interval with the largest error estimate
//! is bisected, and both halves are reintegrated.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower integration bound
//! @param theUpper upper integration bound
//! @param theConfig integration configuration
//! @return integration result with error estimate
template <typename Function>
IntegResult Kronrod(Function&            theFunc,
                    double               theLower,
                    double               theUpper,
                    const KronrodConfig& theConfig = KronrodConfig())
{
  // Number of bisections without a change of value and error which end refinement, QUADPACK.
  constexpr uint32_t THE_KRONROD_MAX_UNCHANGED = 6;
  // Number of bisections with a larger error which end refinement, QUADPACK.
  constexpr uint32_t THE_KRONROD_MAX_GROWN = 20;
  // Number of intervals up to which a larger error is not counted, QUADPACK.
  constexpr size_t THE_KRONROD_NB_FIRST_INTERVALS = 10;
  // Relative change of value of an interval which counts as none, QUADPACK.
  constexpr double THE_KRONROD_SAME_VALUE = 1.0e-5;
  // Ratio of errors above which error is not reduced, QUADPACK.
  constexpr double THE_KRONROD_SAME_ERROR = 0.99;

  const bool isValidConfig = theConfig.IsValid() && theConfig.NbGaussPoints != 0
                             && theConfig.NbGaussPoints <= THE_KRONROD_MAX_GAUSS_ORDER;
  if (const std::optional<IntegResult> aSpecial =
        Utils::IntegrateSpecialBounds(theLower, theUpper, isValidConfig, [&] {
          return Kronrod(theFunc, theUpper, theLower, theConfig);
        }))
  {
    return *aSpecial;
  }

  const KronrodRuleResult anInitResult =
    KronrodRule(theFunc, theLower, theUpper, theConfig.NbGaussPoints);
  if (!anInitResult.IsDone())
  {
    return anInitResult;
  }

  const double anAbsIntegral = anInitResult.AbsIntegral;
  if (Utils::IsConverged(*anInitResult.AbsoluteError,
                         *anInitResult.Value,
                         anAbsIntegral,
                         theConfig.Tolerance,
                         theConfig.AbsoluteTolerance))
  {
    return anInitResult;
  }

  // Worst interval is found by a linear search.
  NCollection_LinearVector<Utils::Interval> anIntervals;
  anIntervals.Append({theLower, theUpper, *anInitResult.Value, *anInitResult.AbsoluteError});

  double   aTotalValue  = *anInitResult.Value;
  double   aTotalError  = *anInitResult.AbsoluteError;
  size_t   aTotalPoints = anInitResult.NbPoints;
  uint32_t aIterations  = 1;
  bool     isStagnated  = false;

  // Bisections which do not reduce error show that rounding limits accuracy (QUADPACK).
  uint32_t aNbUnchanged = 0;
  uint32_t aNbGrown     = 0;

  // Current sums with given status.
  const auto aFinish = [&](const Status theStatus) {
    IntegResult aResult;
    aResult.Status        = theStatus;
    aResult.Value         = aTotalValue;
    aResult.AbsoluteError = aTotalError;
    aResult.NbPoints      = aTotalPoints;
    aResult.NbIterations  = aIterations;
    return aResult;
  };

  while (aIterations < theConfig.MaxIterations)
  {
    if (Utils::IsConverged(aTotalError,
                           aTotalValue,
                           anAbsIntegral,
                           theConfig.Tolerance,
                           theConfig.AbsoluteTolerance))
    {
      break;
    }
    if (aTotalError <= 2.0 * THE_KRONROD_ROUNDOFF_LIMIT * anAbsIntegral
        || aNbUnchanged >= THE_KRONROD_MAX_UNCHANGED || aNbGrown >= THE_KRONROD_MAX_GROWN)
    {
      isStagnated = true;
      break;
    }

    size_t aMaxIdx   = 0;
    double aMaxError = 0.0;
    for (size_t i = 0; i < anIntervals.Size(); ++i)
    {
      if (anIntervals.Value(i).Error > aMaxError)
      {
        aMaxError = anIntervals.Value(i).Error;
        aMaxIdx   = i;
      }
    }

    // Copy is needed, because appending below can relocate elements.
    const Utils::Interval aWorst  = anIntervals.Value(aMaxIdx);
    const double          aBisMid = aWorst.Lower + 0.5 * (aWorst.Upper - aWorst.Lower);
    if (!(aBisMid > aWorst.Lower && aBisMid < aWorst.Upper))
    {
      isStagnated = true;
      break;
    }

    const KronrodRuleResult aLeftResult =
      KronrodRule(theFunc, aWorst.Lower, aBisMid, theConfig.NbGaussPoints);
    aTotalPoints += aLeftResult.NbPoints;
    if (!aLeftResult.IsDone())
    {
      return aFinish(aLeftResult.Status);
    }

    const KronrodRuleResult aRightResult =
      KronrodRule(theFunc, aBisMid, aWorst.Upper, theConfig.NbGaussPoints);
    aTotalPoints += aRightResult.NbPoints;
    if (!aRightResult.IsDone())
    {
      return aFinish(aRightResult.Status);
    }

    const double aBothValue = *aLeftResult.Value + *aRightResult.Value;
    const double aBothError = *aLeftResult.AbsoluteError + *aRightResult.AbsoluteError;
    const bool   isCounted  = theConfig.StopIfUnresolved
                           || (*aLeftResult.AbsoluteError != aLeftResult.Variation
                               && *aRightResult.AbsoluteError != aRightResult.Variation);
    if (isCounted
        && std::abs(aBothValue - aWorst.Value) <= THE_KRONROD_SAME_VALUE * std::abs(aBothValue)
        && aBothError >= THE_KRONROD_SAME_ERROR * aWorst.Error)
    {
      ++aNbUnchanged;
    }
    if (isCounted && anIntervals.Size() > THE_KRONROD_NB_FIRST_INTERVALS
        && aBothError > aWorst.Error)
    {
      ++aNbGrown;
    }

    aTotalValue -= aWorst.Value;
    aTotalError -= aWorst.Error;
    aTotalValue += aBothValue;
    aTotalError += aBothError;
    aTotalError = std::max(0.0, aTotalError);
    ++aIterations;

    anIntervals.ChangeValue(
      aMaxIdx) = {aWorst.Lower, aBisMid, *aLeftResult.Value, *aLeftResult.AbsoluteError};
    anIntervals.Append({aBisMid, aWorst.Upper, *aRightResult.Value, *aRightResult.AbsoluteError});
  }

  const bool hasConverged = Utils::IsConverged(aTotalError,
                                               aTotalValue,
                                               anAbsIntegral,
                                               theConfig.Tolerance,
                                               theConfig.AbsoluteTolerance);
  return aFinish(hasConverged ? Status::OK
                              : (isStagnated ? Status::NotConverged : Status::MaxIterations));
}

//! Gauss-Kronrod integration with automatic order selection.
//! Applies single rules of Gauss order 7, 11, ... up to theMaxOrder, then adaptive Kronrod().
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower integration bound
//! @param theUpper upper integration bound
//! @param theTolerance relative tolerance
//! @param theMaxOrder largest Gauss order to try, 7 to 30; orders grow by 4
//! @param theMaxIterations iteration limit of adaptive integration
//! @param theAbsoluteTolerance absolute error target in integral units
//! @return integration result
template <typename Function>
IntegResult KronrodAuto(Function&      theFunc,
                        double         theLower,
                        double         theUpper,
                        const double   theTolerance         = IntegConfig().Tolerance,
                        const size_t   theMaxOrder          = THE_KRONROD_MAX_GAUSS_ORDER,
                        const uint32_t theMaxIterations     = THE_KRONROD_AUTO_MAX_ITERATIONS,
                        const double   theAbsoluteTolerance = 0.0)
{
  // Order increment used by automatic order selection.
  constexpr size_t THE_KRONROD_AUTO_ORDER_STEP = 4;

  KronrodConfig aConfig(theTolerance, theMaxIterations);
  aConfig.AbsoluteTolerance = theAbsoluteTolerance;
  const bool isValidConfig  = aConfig.IsValid() && theMaxOrder >= THE_KRONROD_AUTO_INITIAL_ORDER
                             && theMaxOrder <= THE_KRONROD_MAX_GAUSS_ORDER;
  if (const std::optional<IntegResult> aSpecial =
        Utils::IntegrateSpecialBounds(theLower, theUpper, isValidConfig, [&] {
          return KronrodAuto(theFunc,
                             theUpper,
                             theLower,
                             theTolerance,
                             theMaxOrder,
                             theMaxIterations,
                             theAbsoluteTolerance);
        }))
  {
    return *aSpecial;
  }

  // Try increasing orders
  size_t aTotalPoints = 0;
  for (size_t aOrder = THE_KRONROD_AUTO_INITIAL_ORDER; aOrder <= theMaxOrder;
       aOrder += THE_KRONROD_AUTO_ORDER_STEP)
  {
    KronrodRuleResult aResult = KronrodRule(theFunc, theLower, theUpper, aOrder);
    aTotalPoints += aResult.NbPoints;
    if (!aResult.IsDone())
    {
      aResult.NbPoints = aTotalPoints;
      return aResult;
    }

    // Check if tolerance is met
    if (Utils::IsConverged(*aResult.AbsoluteError,
                           *aResult.Value,
                           aResult.AbsIntegral,
                           theTolerance,
                           theAbsoluteTolerance))
    {
      aResult.NbPoints = aTotalPoints;
      return aResult;
    }
  }

  IntegResult aResult = Kronrod(theFunc, theLower, theUpper, aConfig);
  aResult.NbPoints += aTotalPoints;
  return aResult;
}

//! Gauss-Kronrod integration over semi-infinite interval [a, +infinity).
//!
//! Uses the substitution x = a + t / (1 - t) to map [a, +infinity) to [0, 1).
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower bound a
//! @param theConfig integration configuration
//! @return integration result
template <typename Function>
IntegResult KronrodSemiInfinite(Function&            theFunc,
                                double               theLower,
                                const KronrodConfig& theConfig = KronrodConfig())
{
  if (!std::isfinite(theLower))
  {
    IntegResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  auto aTransformed = MathUtils::MakeScalar([&](const double theT, double& theF) {
    if (theT >= 1.0)
    {
      theF = 0.0;
      return true;
    }
    const double aRest = 1.0 - theT;
    double       aFx   = 0.0;
    if (!theFunc.Value(theLower + theT / aRest, aFx))
    {
      return false;
    }
    theF = aFx * (1.0 / MathUtils::Sqr(aRest));
    return true;
  });
  return Kronrod(aTransformed, 0.0, 1.0, theConfig);
}

//! Gauss-Kronrod integration over infinite interval (-infinity, +infinity).
//!
//! Uses the substitution x = t / (1 - t^2) to map (-infinity, +infinity) to (-1, 1).
//! The function must decay sufficiently fast at infinity.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theConfig integration configuration
//! @return integration result
template <typename Function>
IntegResult KronrodInfinite(Function& theFunc, const KronrodConfig& theConfig = KronrodConfig())
{
  auto aTransformed = MathUtils::MakeScalar([&](const double theT, double& theF) {
    if (std::abs(theT) >= 1.0)
    {
      theF = 0.0;
      return true;
    }
    const double aT2 = theT * theT;
    double       aFx = 0.0;
    if (!theFunc.Value(theT / (1.0 - aT2), aFx))
    {
      return false;
    }
    theF = aFx * ((1.0 + aT2) / MathUtils::Sqr(1.0 - aT2));
    return true;
  });
  return Kronrod(aTransformed, -1.0, 1.0, theConfig);
}

} // namespace MathInteg

#endif // _MathInteg_Kronrod_HeaderFile
