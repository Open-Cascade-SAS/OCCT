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

#ifndef _MathInteg_DoubleExp_HeaderFile
#define _MathInteg_DoubleExp_HeaderFile

#include <MathUtils_Core.hxx>
#include <MathInteg_Utils.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_FunctorScalar.hxx>

#include <cmath>
#include <optional>

namespace MathInteg
{
using MathUtils::IntegConfig;
using MathUtils::IntegResult;
using MathUtils::Status;

//! Default callback-evaluation limit for one double-exponential refinement level.
inline constexpr size_t THE_DOUBLE_EXP_DEFAULT_MAX_POINTS_PER_LEVEL = 10000;

//! Default number of refinement levels; enough for singular end points.
inline constexpr uint32_t THE_DOUBLE_EXP_DEFAULT_MAX_LEVELS = 10;

//! Configuration for double exponential integration. MaxIterations is number of refinement levels;
//! each level doubles number of points.
struct DoubleExpConfig : IntegConfig
{
  double StepFactor = 0.5; //!< Initial transformed-coordinate step size
  size_t MaxPointsPerLevel =
    THE_DOUBLE_EXP_DEFAULT_MAX_POINTS_PER_LEVEL; //!< Maximum evaluations at one level

  //! Default constructor.
  DoubleExpConfig() { MaxIterations = THE_DOUBLE_EXP_DEFAULT_MAX_LEVELS; }

  //! Constructor with tolerance and number of refinement levels.
  explicit DoubleExpConfig(double   theTolerance,
                           uint32_t theMaxLevels = THE_DOUBLE_EXP_DEFAULT_MAX_LEVELS)
      : IntegConfig(theTolerance, theMaxLevels)
  {
  }
};

//! Largest safe argument used by the hyperbolic transformations.
inline constexpr double THE_DOUBLE_EXP_MAX_TRANSFORM_ARGUMENT = 700.0;

namespace DoubleExpDetail
{

//! Returns true if configuration can be used for integration.
inline bool IsValidConfig(const DoubleExpConfig& theConfig)
{
  return theConfig.IsValid() && std::isfinite(theConfig.StepFactor) && theConfig.StepFactor > 0.0
         && theConfig.MaxPointsPerLevel != 0;
}

//! Trapezoidal rule in transformed variable over whole axis, halving step per level.
//! @tparam Function type with Value(double theX, double& theF) method
//! @tparam NodeFunction callable bool(double theT, double& theX, double& theWeight) giving abscissa
//!         and dx/dt at theT; false if abscissa cannot be represented
//! @param[in] theFunc function to integrate
//! @param[in] theConfig valid configuration
//! @param[in] thePositiveFirst true to sum side t > 0 before side t < 0
//! @param[in] theNode node function
template <typename Function, typename NodeFunction>
IntegResult Integrate(Function&              theFunc,
                      const DoubleExpConfig& theConfig,
                      const bool             thePositiveFirst,
                      const NodeFunction&    theNode)
{
  IntegResult           aResult;
  double                aH       = theConfig.StepFactor;
  double                aPrevSum = 0.0;
  double                aPrevAbs = 0.0;
  std::optional<double> aLastError;
  size_t                aTotalPoints = 0;

  for (uint32_t aLevel = 0; aLevel < theConfig.MaxIterations; ++aLevel)
  {
    double       aSum          = 0.0;
    double       anAbsSum      = 0.0;
    const size_t aPointsBefore = aTotalPoints;
    size_t       aLevelPoints  = 0;
    const size_t aStep         = (aLevel == 0) ? 1 : 2;

    const auto aFinish = [&](const Status theStatus) {
      aResult.Status       = theStatus;
      aResult.NbPoints     = aTotalPoints;
      aResult.NbIterations = aLevel + 1;
      return aResult;
    };

    const double aFirstSign = thePositiveFirst ? 1.0 : -1.0;
    for (const double aSign : {aFirstSign, -aFirstSign})
    {
      // Point t = 0 of level 0 belongs to positive side.
      for (size_t k = (aLevel != 0 || aSign < 0.0) ? 1 : 0;; k += aStep)
      {
        double aX      = 0.0;
        double aWeight = 0.0;
        if (!theNode(aSign * static_cast<double>(k) * aH, aX, aWeight) || !(aWeight > 0.0)
            || !std::isfinite(aWeight))
        {
          break;
        }

        if (aLevelPoints >= theConfig.MaxPointsPerLevel)
        {
          if (aLevel > 0)
          {
            aResult.Value         = aPrevSum;
            aResult.AbsoluteError = aLastError;
          }
          return aFinish(Status::MaxIterations);
        }
        double aF = 0.0;
        ++aLevelPoints;
        ++aTotalPoints;
        if (!std::isfinite(aX))
        {
          return aFinish(Status::NumericalError);
        }
        if (!theFunc.Value(aX, aF))
        {
          return aFinish(Status::CallbackError);
        }
        if (!std::isfinite(aF))
        {
          return aFinish(Status::NumericalError);
        }

        aSum += aWeight * aF;
        anAbsSum += aWeight * std::abs(aF);
        if (!std::isfinite(aSum))
        {
          return aFinish(Status::NumericalError);
        }
      }
    }

    const double aLevelSum = aH * aSum;
    if (!std::isfinite(aLevelSum))
    {
      return aFinish(Status::NumericalError);
    }
    // Trapezoidal refinement: S_new = S_old/2 + h_new * new_points_sum
    const double aNewSum = (aLevel == 0) ? aLevelSum : 0.5 * aPrevSum + aLevelSum;
    const double aNewAbs = (aLevel == 0) ? aH * anAbsSum : 0.5 * aPrevAbs + aH * anAbsSum;

    if (aLevel > 0 && aTotalPoints > aPointsBefore)
    {
      const double aAbsError = std::abs(aNewSum - aPrevSum);
      aLastError             = aAbsError;

      if (Utils::IsConverged(aAbsError, aNewSum, aNewAbs, theConfig.Tolerance))
      {
        aResult.Value         = aNewSum;
        aResult.AbsoluteError = aAbsError;
        return aFinish(Status::OK);
      }
    }

    aPrevSum = aNewSum;
    aPrevAbs = aNewAbs;
    aH *= 0.5;
  }

  // Did not converge, return best estimate
  aResult.Status        = Status::MaxIterations;
  aResult.Value         = aPrevSum;
  aResult.AbsoluteError = aLastError;
  aResult.NbPoints      = aTotalPoints;
  aResult.NbIterations  = theConfig.MaxIterations;
  return aResult;
}

} // namespace DoubleExpDetail

//! Tanh-Sinh (Double Exponential) quadrature for finite interval [a,b].
//!
//! The double exponential transformation maps [a,b] to (-inf, +inf):
//!   x = (b+a)/2 + (b-a)/2 * tanh(pi/2 * sinh(t))
//!
//! The integrand is multiplied by the Jacobian:
//!   dx/dt = (b-a)/2 * (pi/2) * cosh(t) / cosh^2(pi/2 * sinh(t))
//!
//! Handles singularities at end points.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower integration bound
//! @param theUpper upper integration bound
//! @param theConfig integration configuration
//! @return integration result with error estimate
template <typename Function>
IntegResult TanhSinh(Function&              theFunc,
                     double                 theLower,
                     double                 theUpper,
                     const DoubleExpConfig& theConfig = DoubleExpConfig())
{
  if (const std::optional<IntegResult> aSpecial = Utils::IntegrateSpecialBounds(
        theLower,
        theUpper,
        DoubleExpDetail::IsValidConfig(theConfig),
        [&] { return TanhSinh(theFunc, theUpper, theLower, theConfig); }))
  {
    return *aSpecial;
  }

  const double aHalfPi = MathUtils::THE_PI / 2.0;
  const double aHalf   = 0.5 * (theUpper - theLower);
  const double aMid    = theLower + aHalf;

  const auto aNode = [&](const double theT, double& theX, double& theWeight) {
    const double aU = aHalfPi * std::sinh(theT);
    if (std::abs(aU) > THE_DOUBLE_EXP_MAX_TRANSFORM_ARGUMENT)
    {
      return false;
    }
    // Near an end point close to zero x is computed from distance to it, because numbers are denser
    // there.
    const double anEnd = aU < 0.0 ? theLower : theUpper;
    if (std::abs(anEnd) < 0.5 * aHalf)
    {
      const double aDistance = aHalf * (2.0 / (1.0 + std::exp(2.0 * std::abs(aU))));
      theX                   = aU < 0.0 ? theLower + aDistance : theUpper - aDistance;
    }
    else
    {
      theX = aMid + aHalf * std::tanh(aU);
    }

    // dx/dt = (b-a)/2 * pi/2 * cosh(t) * sech^2(u)
    const double aCoshU = std::cosh(aU);
    theWeight           = aHalf * aHalfPi * std::cosh(theT) * (1.0 / (aCoshU * aCoshU));
    return theX > theLower && theX < theUpper;
  };
  return DoubleExpDetail::Integrate(theFunc, theConfig, true, aNode);
}

//! Exp-Sinh quadrature for semi-infinite interval [a, +infinity).
//!
//! The transformation maps [0, +infinity) to (-infinity, +infinity):
//!   x = a + exp(pi/2 * sinh(t))
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower bound a
//! @param theConfig integration configuration
//! @return integration result
template <typename Function>
IntegResult ExpSinh(Function&              theFunc,
                    double                 theLower,
                    const DoubleExpConfig& theConfig = DoubleExpConfig())
{
  if (!std::isfinite(theLower) || !DoubleExpDetail::IsValidConfig(theConfig))
  {
    IntegResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  const double aHalfPi = MathUtils::THE_PI / 2.0;

  const auto aNode = [&](const double theT, double& theX, double& theWeight) {
    const double aU = aHalfPi * std::sinh(theT);
    if (aU > THE_DOUBLE_EXP_MAX_TRANSFORM_ARGUMENT)
    {
      return false; // Overflow
    }
    // x = a + exp(u), dx/dt = pi/2 * cosh(t) * exp(u)
    const double aExpU = std::exp(aU);
    theX               = theLower + aExpU;
    theWeight          = aHalfPi * std::cosh(theT) * aExpU;
    // Side t < 0 ends where x is equal to end point within rounding.
    return !(theX <= theLower);
  };
  return DoubleExpDetail::Integrate(theFunc, theConfig, false, aNode);
}

//! Sinh-Sinh quadrature for infinite interval (-infinity, +infinity).
//!
//! The transformation maps (-infinity, +infinity) to (-infinity, +infinity):
//!   x = sinh(pi/2 * sinh(t))
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theConfig integration configuration
//! @return integration result
template <typename Function>
IntegResult SinhSinh(Function& theFunc, const DoubleExpConfig& theConfig = DoubleExpConfig())
{
  if (!DoubleExpDetail::IsValidConfig(theConfig))
  {
    IntegResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  const double aHalfPi = MathUtils::THE_PI / 2.0;

  const auto aNode = [&](const double theT, double& theX, double& theWeight) {
    const double aU = aHalfPi * std::sinh(theT);
    if (std::abs(aU) > THE_DOUBLE_EXP_MAX_TRANSFORM_ARGUMENT)
    {
      return false;
    }
    // x = sinh(u), dx/dt = pi/2 * cosh(t) * cosh(u)
    theX      = std::sinh(aU);
    theWeight = aHalfPi * std::cosh(theT) * std::cosh(aU);
    return true;
  };
  return DoubleExpDetail::Integrate(theFunc, theConfig, false, aNode);
}

//! Double exponential integration with automatic interval detection.
//!
//! Selects the appropriate DE quadrature based on the interval:
//! - Finite [a,b]: TanhSinh
//! - Semi-infinite [a, +infinity): ExpSinh
//! - Infinite (-infinity, +infinity): SinhSinh
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower bound (use -HUGE_VAL for -infinity)
//! @param theUpper upper bound (use HUGE_VAL for +infinity)
//! @param theConfig integration configuration
//! @return integration result
template <typename Function>
IntegResult DoubleExponential(Function&              theFunc,
                              double                 theLower,
                              double                 theUpper,
                              const DoubleExpConfig& theConfig = DoubleExpConfig())
{
  IntegResult anInvalidResult;
  if (std::isnan(theLower) || std::isnan(theUpper)
      || (theLower > theUpper && (!std::isfinite(theLower) || !std::isfinite(theUpper))))
  {
    anInvalidResult.Status = Status::InvalidInput;
    return anInvalidResult;
  }

  const bool aIsLowerInf = std::isinf(theLower) && theLower < 0.0;
  const bool aIsUpperInf = std::isinf(theUpper) && theUpper > 0.0;
  if ((std::isinf(theLower) && !aIsLowerInf) || (std::isinf(theUpper) && !aIsUpperInf))
  {
    anInvalidResult.Status = Status::InvalidInput;
    return anInvalidResult;
  }

  if (aIsLowerInf && aIsUpperInf)
  {
    // (-infinity, +infinity)
    return SinhSinh(theFunc, theConfig);
  }
  if (aIsUpperInf)
  {
    // [a, +infinity)
    return ExpSinh(theFunc, theLower, theConfig);
  }
  if (aIsLowerInf)
  {
    // (-infinity, b] - transform to [b, +infinity) with x -> -x
    auto aNegated = MathUtils::MakeScalar(
      [&](const double theX, double& theF) { return theFunc.Value(-theX, theF); });
    return ExpSinh(aNegated, -theUpper, theConfig);
  }
  // [a, b]
  return TanhSinh(theFunc, theLower, theUpper, theConfig);
}

//! Integrates a function with a known singularity at an interior point.
//!
//! Splits the interval at the singularity and integrates each part.
//! If a part fails, result has status of first failed part. Value is sum of both parts if both have
//! one.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to integrate
//! @param theLower lower bound
//! @param theUpper upper bound
//! @param theSingularity location of interior singularity
//! @param theConfig integration configuration
//! @return combined integration result
template <typename Function>
IntegResult TanhSinhWithSingularity(Function&              theFunc,
                                    double                 theLower,
                                    double                 theUpper,
                                    double                 theSingularity,
                                    const DoubleExpConfig& theConfig = DoubleExpConfig())
{
  const bool isValidConfig =
    std::isfinite(theSingularity) && DoubleExpDetail::IsValidConfig(theConfig);
  if (const std::optional<IntegResult> aSpecial =
        Utils::IntegrateSpecialBounds(theLower, theUpper, isValidConfig, [&] {
          return TanhSinhWithSingularity(theFunc, theUpper, theLower, theSingularity, theConfig);
        }))
  {
    return *aSpecial;
  }

  if (theSingularity <= theLower || theSingularity >= theUpper)
  {
    // Singularity is at or outside bounds, use regular integration
    return TanhSinh(theFunc, theLower, theUpper, theConfig);
  }

  const IntegResult aLeft  = TanhSinh(theFunc, theLower, theSingularity, theConfig);
  const IntegResult aRight = TanhSinh(theFunc, theSingularity, theUpper, theConfig);

  IntegResult aResult;
  aResult.Status       = aLeft.IsDone() ? aRight.Status : aLeft.Status;
  aResult.NbPoints     = aLeft.NbPoints + aRight.NbPoints;
  aResult.NbIterations = aLeft.NbIterations + aRight.NbIterations;
  if (aLeft.Value && aRight.Value)
  {
    aResult.Value = *aLeft.Value + *aRight.Value;
    if (aLeft.AbsoluteError && aRight.AbsoluteError)
    {
      aResult.AbsoluteError = *aLeft.AbsoluteError + *aRight.AbsoluteError;
    }
  }

  return aResult;
}

} // namespace MathInteg

#endif // _MathInteg_DoubleExp_HeaderFile
