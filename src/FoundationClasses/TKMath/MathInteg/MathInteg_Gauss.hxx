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

#ifndef _MathInteg_Gauss_HeaderFile
#define _MathInteg_Gauss_HeaderFile

#include <MathInteg_Utils.hxx>
#include <MathUtils_Config.hxx>

#include <NCollection_LinearVector.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <type_traits>

//! Numerical integration algorithms.
namespace MathInteg
{
using MathUtils::IntegConfig;
using MathUtils::IntegResult;
using MathUtils::QuadratureHalfRule;
using MathUtils::Status;

//! Result of Gauss() with integral of |f|.
struct GaussAbsResult : IntegResult
{
  double AbsIntegral = 0.0; //!< Integral of |f| by same rule, set if Status is OK
};

//! Gauss-Legendre quadrature for definite integrals.
//! Computes integral of f(x) from theLower to theUpper using n-point Gauss-Legendre rule.
//!
//! Algorithm:
//! 1. Transform interval [theLower, theUpper] to [-1, 1]
//! 2. Evaluate f at Gauss-Legendre points
//! 3. Sum weighted function values
//!
//! Exact for polynomials of degree up to 2n-1.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower integration bound
//! @param theUpper upper integration bound
//! @param theNbPoints number of quadrature points (>= 1, values above 61 are clamped)
//! @tparam Result IntegResult, or GaussAbsResult to compute integral of |f| as well
//! @return result containing integral value
template <typename Result = IntegResult, typename Function>
Result Gauss(Function& theFunc, double theLower, double theUpper, size_t theNbPoints = 15)
{
  if (const std::optional<Result> aSpecial =
        Utils::IntegrateSpecialBounds<Result>(theLower, theUpper, theNbPoints != 0, [&] {
          return Gauss<Result>(theFunc, theUpper, theLower, theNbPoints);
        }))
  {
    return *aSpecial;
  }

  constexpr bool THE_HAS_ABS = std::is_base_of_v<GaussAbsResult, Result>;

  Result aResult;
  theNbPoints = std::min(theNbPoints, THE_GAUSS_MAX_ORDER);

  // Rule exists for every order up to THE_GAUSS_MAX_ORDER.
  const QuadratureHalfRule aRule = MathUtils::GetGaussHalfRule(theNbPoints);

  // Transform from [-1, 1] to [theLower, theUpper]
  const double aHalfLen = 0.5 * (theUpper - theLower);
  const double aMid     = theLower + aHalfLen;

  double                  aSum     = 0.0;
  [[maybe_unused]] double anAbsSum = 0.0;
  for (size_t i = 0; i < theNbPoints; ++i)
  {
    const double aX = aMid + aHalfLen * aRule.Point(i, theNbPoints);
    double       aF = 0.0;
    ++aResult.NbPoints;
    if (!std::isfinite(aX))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
    if (!theFunc.Value(aX, aF))
    {
      aResult.Status = Status::CallbackError;
      return aResult;
    }
    if (!std::isfinite(aF))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
    aSum += aRule.Weight(i, theNbPoints) * aF;
    if constexpr (THE_HAS_ABS)
    {
      anAbsSum += aRule.Weight(i, theNbPoints) * std::abs(aF);
    }
    if (!std::isfinite(aSum))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
  }

  const double aValue = aHalfLen * aSum;
  if (!std::isfinite(aValue))
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }

  if constexpr (THE_HAS_ABS)
  {
    aResult.AbsIntegral = aHalfLen * anAbsSum;
  }
  aResult.Status       = Status::OK;
  aResult.Value        = aValue;
  aResult.NbIterations = 1;
  return aResult;
}

//! Settings of GaussAdaptive().
struct GaussAdaptiveConfig : IntegConfig
{
  size_t InitialOrder = 15;              //!< lower order of two rules of a subinterval
  size_t MaxOrder = THE_GAUSS_MAX_ORDER; //!< limit of higher order, not above THE_GAUSS_MAX_ORDER

  GaussAdaptiveConfig() = default;

  //! @param theTolerance relative tolerance
  //! @param theMaxIter maximum number of subdivisions
  explicit GaussAdaptiveConfig(double theTolerance, uint32_t theMaxIter = 100)
      : IntegConfig(theTolerance, theMaxIter)
  {
  }
};

//! Adaptive Gauss-Legendre integration: bisects interval with largest error estimate.
//! Estimate is difference of orders InitialOrder (n) and min(2n, MaxOrder); if both are equal,
//! lower one is n - 1.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower integration bound
//! @param theUpper upper integration bound
//! @param theConfig integration configuration
//! @return result containing integral value and error estimate
template <typename Function>
IntegResult GaussAdaptive(Function&                  theFunc,
                          double                     theLower,
                          double                     theUpper,
                          const GaussAdaptiveConfig& theConfig = GaussAdaptiveConfig())
{
  const bool isValidConfig = theConfig.IsValid() && theConfig.InitialOrder >= 1
                             && theConfig.MaxOrder >= theConfig.InitialOrder
                             && theConfig.MaxOrder >= 2
                             && theConfig.MaxOrder <= THE_GAUSS_MAX_ORDER;
  if (const std::optional<IntegResult> aSpecial =
        Utils::IntegrateSpecialBounds(theLower, theUpper, isValidConfig, [&] {
          return GaussAdaptive(theFunc, theUpper, theLower, theConfig);
        }))
  {
    return *aSpecial;
  }

  IntegResult aResult;

  size_t       aCoarseOrder = theConfig.InitialOrder;
  const size_t aFineOrder   = std::min(theConfig.MaxOrder, 2 * aCoarseOrder);
  // Equal orders are possible only above 1, since MaxOrder >= 2.
  if (aFineOrder == aCoarseOrder)
  {
    aCoarseOrder -= 1;
  }

  const auto anEvaluate =
    [&](double theA, double theB, Utils::Interval& theInterval) -> GaussAbsResult {
    IntegResult aCoarse = Gauss(theFunc, theA, theB, aCoarseOrder);
    if (!aCoarse.IsDone())
    {
      return {aCoarse};
    }
    GaussAbsResult aFine = Gauss<GaussAbsResult>(theFunc, theA, theB, aFineOrder);
    aFine.NbPoints += aCoarse.NbPoints;
    if (!aFine.IsDone())
    {
      return aFine;
    }
    theInterval = {theA, theB, *aFine.Value, std::abs(*aFine.Value - *aCoarse.Value)};
    return aFine;
  };

  Utils::Interval anInitial;
  GaussAbsResult  anInitialResult = anEvaluate(theLower, theUpper, anInitial);
  if (!anInitialResult.IsDone())
  {
    return anInitialResult;
  }

  // Integral of |f| over whole interval is scale of error if integral is near zero.
  const double anAbsIntegral = anInitialResult.AbsIntegral;

  // Filled at first bisection only.
  NCollection_LinearVector<Utils::Interval> anIntervals;
  double                                    aTotalValue  = anInitial.Value;
  double                                    aTotalError  = anInitial.Error;
  size_t                                    aTotalPoints = anInitialResult.NbPoints;
  uint32_t                                  aWork        = 1;

  while (!Utils::IsConverged(aTotalError, aTotalValue, anAbsIntegral, theConfig.Tolerance))
  {
    if (aWork >= theConfig.MaxIterations)
    {
      aResult.Status = Status::MaxIterations;
      break;
    }

    if (anIntervals.IsEmpty())
    {
      anIntervals.Append(anInitial);
    }
    size_t aWorstIndex = 0;
    for (size_t i = 1; i < anIntervals.Size(); ++i)
    {
      if (anIntervals.Value(i).Error > anIntervals.Value(aWorstIndex).Error)
      {
        aWorstIndex = i;
      }
    }

    const Utils::Interval aWorst = anIntervals.Value(aWorstIndex);
    const double          aMid   = aWorst.Lower + 0.5 * (aWorst.Upper - aWorst.Lower);
    if (!(aMid > aWorst.Lower && aMid < aWorst.Upper))
    {
      aResult.Status = Status::NotConverged;
      break;
    }

    Utils::Interval aLeft;
    IntegResult     aLeftResult = anEvaluate(aWorst.Lower, aMid, aLeft);
    aTotalPoints += aLeftResult.NbPoints;
    if (!aLeftResult.IsDone())
    {
      aResult.Status = aLeftResult.Status;
      break;
    }

    Utils::Interval aRight;
    IntegResult     aRightResult = anEvaluate(aMid, aWorst.Upper, aRight);
    aTotalPoints += aRightResult.NbPoints;
    if (!aRightResult.IsDone())
    {
      aResult.Status = aRightResult.Status;
      break;
    }

    aTotalValue += aLeft.Value + aRight.Value - aWorst.Value;
    aTotalError = std::max(0.0, aTotalError + aLeft.Error + aRight.Error - aWorst.Error);
    anIntervals.ChangeValue(aWorstIndex) = aLeft;
    anIntervals.Append(aRight);
    ++aWork;
  }

  if (aResult.Status == Status::NotConverged
      && Utils::IsConverged(aTotalError, aTotalValue, anAbsIntegral, theConfig.Tolerance))
  {
    aResult.Status = Status::OK;
  }
  aResult.Value         = aTotalValue;
  aResult.AbsoluteError = aTotalError;
  aResult.NbPoints      = aTotalPoints;
  aResult.NbIterations  = aWork;
  return aResult;
}

//! Composite Gauss-Legendre integration.
//! Divides interval into subintervals and applies Gauss-Legendre to each.
//! Simple alternative to adaptive integration.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower integration bound
//! @param theUpper upper integration bound
//! @param theNbIntervals number of subintervals
//! @param theNbPoints Gauss points per interval (>= 1)
//! @return result containing integral value
template <typename Function>
IntegResult GaussComposite(Function& theFunc,
                           double    theLower,
                           double    theUpper,
                           uint32_t  theNbIntervals,
                           size_t    theNbPoints = 7)
{
  if (const std::optional<IntegResult> aSpecial = Utils::IntegrateSpecialBounds(
        theLower,
        theUpper,
        theNbIntervals != 0 && theNbPoints != 0,
        [&] { return GaussComposite(theFunc, theUpper, theLower, theNbIntervals, theNbPoints); }))
  {
    return *aSpecial;
  }

  theNbPoints = std::min(theNbPoints, THE_GAUSS_MAX_ORDER);

  IntegResult aResult;

  const double aH           = (theUpper - theLower) / theNbIntervals;
  double       aSum         = 0.0;
  size_t       aTotalPoints = 0;

  for (uint32_t i = 0; i < theNbIntervals; ++i)
  {
    const double aA = theLower + i * aH;
    const double aB = aA + aH;

    IntegResult aSubResult = Gauss(theFunc, aA, aB, theNbPoints);
    if (!aSubResult.IsDone())
    {
      aResult.Status       = aSubResult.Status;
      aResult.Value        = aSum;
      aResult.NbPoints     = aTotalPoints + aSubResult.NbPoints;
      aResult.NbIterations = i + 1;
      return aResult;
    }

    aSum += *aSubResult.Value;
    aTotalPoints += aSubResult.NbPoints;
  }

  aResult.Status       = Status::OK;
  aResult.Value        = aSum;
  aResult.NbPoints     = aTotalPoints;
  aResult.NbIterations = theNbIntervals;
  return aResult;
}

} // namespace MathInteg

#endif // _MathInteg_Gauss_HeaderFile
