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

#ifndef _MathOpt_Descent_HeaderFile
#define _MathOpt_Descent_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_Deriv.hxx>
#include <MathOpt_Brent.hxx>
#include <MathOpt_Utils.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <limits>
#include <type_traits>
#include <utility>

namespace MathOpt
{

//! State passed to stop hook of iterative minimizers.
//! Hook has form bool(const IterationState&); true stops solver with Status::OK. It is called after
//! an accepted line search (after a sweep over all directions for Powell()), before convergence
//! tests. Last evaluation of function is at X, so data cached by function describes X.
struct IterationState
{
  uint32_t                Iteration;     //!< number of iteration, starting from 1
  const MathUtils_Vector& X;             //!< accepted point
  double                  Value;         //!< value at X
  double                  PreviousValue; //!< value at point before this iteration
  double                  StepNorm;      //!< Euclidean length of accepted step
  //! Length of step before line search (StepNorm for Powell() and FRPR()).
  double FullStepNorm;
};

//! Default stop hook, which is never called.
struct NoStop
{
};

namespace Utils
{

//! Detects Gradient(X, G).
template <typename Function, typename = void>
struct HasGradient : std::false_type
{
};

template <typename Function>
struct HasGradient<
  Function,
  std::void_t<decltype(std::declval<Function&>().Gradient(std::declval<const MathUtils_Vector&>(),
                                                          std::declval<MathUtils_Vector&>()))>>
    : std::true_type
{
};

//! Detects Hessian(X, H).
template <typename Function, typename = void>
struct HasHessian : std::false_type
{
};

template <typename Function>
struct HasHessian<
  Function,
  std::void_t<decltype(std::declval<Function&>().Hessian(std::declval<const MathUtils_Vector&>(),
                                                         std::declval<MathUtils_Matrix&>()))>>
    : std::true_type
{
};

//! Detects Values(X, F, G) returning value and gradient at once.
template <typename Function, typename = void>
struct HasValues : std::false_type
{
};

template <typename Function>
struct HasValues<
  Function,
  std::void_t<decltype(std::declval<Function&>().Values(std::declval<const MathUtils_Vector&>(),
                                                        std::declval<double&>(),
                                                        std::declval<MathUtils_Vector&>()))>>
    : std::true_type
{
};

//! Detects Values(X, F, G, H) returning value, gradient and Hessian at once.
template <typename Function, typename = void>
struct HasValuesHessian : std::false_type
{
};

template <typename Function>
struct HasValuesHessian<
  Function,
  std::void_t<decltype(std::declval<Function&>().Values(std::declval<const MathUtils_Vector&>(),
                                                        std::declval<double&>(),
                                                        std::declval<MathUtils_Vector&>(),
                                                        std::declval<MathUtils_Matrix&>()))>>
    : std::true_type
{
};

//! Scalar product of two vectors of equal size.
inline double Dot(const MathUtils_Vector& theFirst, const MathUtils_Vector& theSecond)
{
  double aSum = 0.0;
  for (size_t i = 0; i < theFirst.Size(); ++i)
  {
    aSum += theFirst.At(i) * theSecond.At(i);
  }
  return aSum;
}

//! Euclidean length of difference of two vectors of equal size.
inline double Distance(const MathUtils_Vector& theFirst, const MathUtils_Vector& theSecond)
{
  double aNorm = 0.0;
  for (size_t i = 0; i < theFirst.Size(); ++i)
  {
    aNorm = std::hypot(aNorm, theFirst.At(i) - theSecond.At(i));
  }
  return aNorm;
}

//! Largest change of a value which counts as rounding: a few units of its last place.
inline double RoundingNoise(double theValue)
{
  return 4.0 * std::numeric_limits<double>::epsilon() * std::abs(theValue);
}

//! True if decrease is below rounding level of theValue.
inline bool IsBelowRounding(double theDecrease, double theValue)
{
  return theDecrease >= 0.0 && theDecrease <= RoundingNoise(theValue);
}

//! True if neither value nor gradient norm decreased and no decrease is predicted.
inline bool IsStalled(double theValue,
                      double thePreviousValue,
                      double theGradientNorm,
                      double thePreviousGradientNorm,
                      double theDecrease)
{
  return theValue >= thePreviousValue && theGradientNorm >= thePreviousGradientNorm
         && IsBelowRounding(theDecrease, theValue);
}

//! Returns true if two values differ by no more than relative theTolerance.
inline bool IsSameValue(double theValue, double thePreviousValue, double theTolerance)
{
  return std::abs(thePreviousValue - theValue)
         <= theTolerance * std::max(std::abs(thePreviousValue), std::abs(theValue));
}

//! Box constraints of descent iterations. It refers to corner vectors of caller.
struct SearchBox
{
  const MathUtils_Vector& Lower; //!< lower corner
  const MathUtils_Vector& Upper; //!< upper corner
};

//! Moves a point to nearest point of box. Does nothing without bounds.
inline void Restrict(MathUtils_Vector& thePoint, const std::optional<SearchBox>& theBounds)
{
  if (!theBounds)
  {
    return;
  }
  for (size_t i = 0; i < thePoint.Size(); ++i)
  {
    thePoint.ChangeAt(i) =
      std::max(theBounds->Lower.At(i), std::min(theBounds->Upper.At(i), thePoint.At(i)));
  }
}

//! Sets thePoint to theX + theStep * theDirection, moved into box.
inline void PointAlong(const MathUtils_Vector&         theX,
                       const MathUtils_Vector&         theDirection,
                       double                          theStep,
                       const std::optional<SearchBox>& theBounds,
                       MathUtils_Vector&               thePoint)
{
  for (size_t i = 0; i < theX.Size(); ++i)
  {
    thePoint.ChangeAt(i) = theX.At(i) + theStep * theDirection.At(i);
  }
  Restrict(thePoint, theBounds);
}

//! Sets theDirection to negated gradient and returns slope along it.
inline double SteepestDescent(const MathUtils_Vector& theGradient, MathUtils_Vector& theDirection)
{
  for (size_t i = 0; i < theGradient.Size(); ++i)
  {
    theDirection.ChangeAt(i) = -theGradient.At(i);
  }
  return Dot(theGradient, theDirection);
}

//! Returns true if variable is at a bound and theDirection points outward.
inline bool IsBlockedByBound(double theX, double theLower, double theUpper, double theDirection)
{
  const double aTolerance = MathUtils::THE_EPSILON * std::max(1.0, std::abs(theX));
  return (theX - theLower < aTolerance && theDirection < 0.0)
         || (theUpper - theX < aTolerance && theDirection > 0.0);
}

//! Zeroes direction components leaving box; does nothing without bounds.
inline void ProjectOnBounds(const MathUtils_Vector&         theX,
                            const std::optional<SearchBox>& theBounds,
                            MathUtils_Vector&               theDirection)
{
  if (!theBounds)
  {
    return;
  }
  for (size_t i = 0; i < theX.Size(); ++i)
  {
    if (IsBlockedByBound(theX.At(i),
                         theBounds->Lower.At(i),
                         theBounds->Upper.At(i),
                         theDirection.At(i)))
    {
      theDirection.ChangeAt(i) = 0.0;
    }
  }
}

//! Sets to zero gradient components whose descent direction leaves box.
inline void ProjectGradientOnBounds(const MathUtils_Vector&         theX,
                                    const std::optional<SearchBox>& theBounds,
                                    MathUtils_Vector&               theGradient)
{
  if (!theBounds)
  {
    return;
  }
  for (size_t i = 0; i < theX.Size(); ++i)
  {
    if (IsBlockedByBound(theX.At(i),
                         theBounds->Lower.At(i),
                         theBounds->Upper.At(i),
                         -theGradient.At(i)))
    {
      theGradient.ChangeAt(i) = 0.0;
    }
  }
}

//! Sets to zero direction of variables which gradient holds at a bound.
inline void FixActiveVariables(const MathUtils_Vector&         theX,
                               const std::optional<SearchBox>& theBounds,
                               const MathUtils_Vector&         theGradient,
                               const MathUtils_Vector&         theProjectedGradient,
                               MathUtils_Vector&               theDirection)
{
  if (!theBounds)
  {
    return;
  }
  for (size_t i = 0; i < theX.Size(); ++i)
  {
    if (theProjectedGradient.At(i) == 0.0 && theGradient.At(i) != 0.0)
    {
      theDirection.ChangeAt(i) = 0.0;
    }
  }
}

//! Largest step factor, not larger than theLimit, which keeps x + a*d inside box.
inline double StepToBounds(const MathUtils_Vector&         theX,
                           const MathUtils_Vector&         theDirection,
                           const std::optional<SearchBox>& theBounds,
                           double                          theLimit)
{
  double aStep = theLimit;
  if (!theBounds)
  {
    return aStep;
  }
  for (size_t i = 0; i < theX.Size(); ++i)
  {
    if (theDirection.At(i) < -MathUtils::THE_EPSILON)
    {
      aStep = std::min(aStep, (theBounds->Lower.At(i) - theX.At(i)) / theDirection.At(i));
    }
    else if (theDirection.At(i) > MathUtils::THE_EPSILON)
    {
      aStep = std::min(aStep, (theBounds->Upper.At(i) - theX.At(i)) / theDirection.At(i));
    }
  }
  return aStep;
}

//! A function of values only, with a gradient from central differences.
template <typename Function>
class NumericalGradientFunction
{
public:
  NumericalGradientFunction(Function& theFunction, double theStep)
      : myFunction(theFunction),
        myStep(theStep)
  {
  }

  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    return myFunction.Value(theX, theValue);
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    myPoint = theX;
    return MathUtils::NumericalGradientAdaptive(myFunction, *myPoint, theGradient, myStep);
  }

private:
  Function&                       myFunction;
  std::optional<MathUtils_Vector> myPoint; //!< Work point of numerical differences.
  double                          myStep;
};

//! Calls objective, reports failures and remembers last evaluated point.
template <typename Function>
class Objective
{
public:
  Objective(Function& theFunction, size_t theNbVariables)
      : myFunction(theFunction),
        myLast(theNbVariables)
  {
  }

  //! Records theX as last evaluated point, for calls made directly on function.
  void Remember(const MathUtils_Vector& theX)
  {
    myLast    = theX;
    myHasLast = true;
  }

  MathUtils::Status Value(const MathUtils_Vector& theX, double& theValue)
  {
    Remember(theX);
    return ValueStatus(myFunction, theX, theValue);
  }

  MathUtils::Status Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    Remember(theX);
    return GradientStatus(myFunction, theX, theGradient);
  }

  MathUtils::Status ValueGradient(const MathUtils_Vector& theX,
                                  double&                 theValue,
                                  MathUtils_Vector&       theGradient)
  {
    if constexpr (HasValues<Function>::value)
    {
      Remember(theX);
      if (!myFunction.Values(theX, theValue, theGradient))
      {
        return MathUtils::Status::CallbackError;
      }
      return std::isfinite(theValue) && IsFinite(theGradient) ? MathUtils::Status::OK
                                                              : MathUtils::Status::NumericalError;
    }
    else
    {
      const MathUtils::Status aStatus = Value(theX, theValue);
      return aStatus == MathUtils::Status::OK ? Gradient(theX, theGradient) : aStatus;
    }
  }

  //! Evaluates value at theX unless last evaluation was there.
  void Settle(const MathUtils_Vector& theX)
  {
    bool isSame = myHasLast;
    for (size_t i = 0; isSame && i < theX.Size(); ++i)
    {
      isSame = theX.At(i) == myLast.At(i);
    }
    if (!isSame)
    {
      double aValue = 0.0;
      Value(theX, aValue);
    }
  }

private:
  Function&        myFunction;
  MathUtils_Vector myLast;
  bool             myHasLast = false;
};

//! Conditions of LineSearch.
struct LineSearchOptions
{
  double                Armijo = MathUtils::THE_ARMIJO_C1; //!< sufficient decrease coefficient c1
  std::optional<double> Curvature;     //!< curvature coefficient c2; no condition if not set
  double                StepMin = 0.0; //!< smallest step accepted without curvature condition
  //! Largest number of trial points.
  uint32_t MaxTrials = 50;
  bool     IsStrong  = false; //!< require |f'(a)| <= c2*|f'(0)| instead of f'(a) >= c2*f'(0)
};

//! Line search along a descent direction. Accepted step satisfies Wolfe conditions, or only Armijo
//! condition if curvature coefficient is not set. A trial point where function fails or is not
//! finite shortens step. If curvature condition is not met within trial limit, best point with
//! sufficient decrease is accepted. Buffers are allocated by constructor.
class LineSearch
{
public:
  explicit LineSearch(size_t theNbVariables)
      : myPoint(theNbVariables),
        myGradient(theNbVariables),
        myBestPoint(theNbVariables),
        myBestGradient(theNbVariables)
  {
  }

  //! Searches a step in (0, theMaxStep] from theFirstStep; points are clamped to given bounds.
  //! @return OK if a point with sufficient decrease was found; CallbackError or NumericalError if
  //! no trial point could be evaluated; NotConverged otherwise
  template <typename Function>
  MathUtils::Status Perform(Objective<Function>&            theObjective,
                            const MathUtils_Vector&         theX,
                            const MathUtils_Vector&         theDirection,
                            double                          theValue,
                            double                          theSlope,
                            double                          theFirstStep,
                            double                          theMaxStep,
                            const LineSearchOptions&        theOptions,
                            const std::optional<SearchBox>& theBounds = std::nullopt)
  {
    myBest.reset();
    myIsCurvatureMet   = false;
    const bool isWolfe = theOptions.Curvature.has_value();
    double     aLow    = 0.0;
    double     aLowF   = theValue;
    double     aLowS   = theSlope;
    double     aHigh   = std::numeric_limits<double>::infinity();
    // Value and slope at aHigh, where they are known.
    std::optional<double> aHighF;
    std::optional<double> aHighS;
    double                aStep      = std::min(theFirstStep, theMaxStep);
    bool                  isAnyValue = false;
    MathUtils::Status     aFailure   = MathUtils::Status::OK;

    for (uint32_t aTrial = 0; aTrial < theOptions.MaxTrials; ++aTrial)
    {
      if (!(aStep > aLow) || !(aStep < aHigh) || !std::isfinite(aStep))
      {
        break;
      }
      PointAlong(theX, theDirection, aStep, theBounds, myPoint);
      bool isMoved = false;
      for (size_t i = 0; !isMoved && i < theX.Size(); ++i)
      {
        isMoved = myPoint.At(i) != theX.At(i) + aLow * theDirection.At(i);
      }
      if (!isMoved)
      {
        break;
      }

      double            aValue      = 0.0;
      bool              hasGradient = false;
      MathUtils::Status aStatus     = MathUtils::Status::OK;
      if constexpr (HasValues<Function>::value)
      {
        if (isWolfe)
        {
          aStatus     = theObjective.ValueGradient(myPoint, aValue, myGradient);
          hasGradient = aStatus == MathUtils::Status::OK;
        }
        else
        {
          aStatus = theObjective.Value(myPoint, aValue);
        }
      }
      else
      {
        aStatus = theObjective.Value(myPoint, aValue);
      }

      const bool isDecrease = aStatus == MathUtils::Status::OK
                              && aValue <= theValue + theOptions.Armijo * aStep * theSlope;
      if (isDecrease && isWolfe && !hasGradient)
      {
        aStatus     = theObjective.Gradient(myPoint, myGradient);
        hasGradient = aStatus == MathUtils::Status::OK;
      }

      if (aStatus != MathUtils::Status::OK)
      {
        aFailure = aFailure == MathUtils::Status::OK ? aStatus : aFailure;
        aHigh    = aStep;
        aHighF.reset();
        aHighS.reset();
        aStep = aLow + 0.5 * (aStep - aLow);
        continue;
      }
      isAnyValue = true;

      if (!isDecrease)
      {
        aHigh  = aStep;
        aHighF = aValue;
        aHighS.reset();
        aStep = interpolate(aLow, aLowF, aLowS, aHigh, aHighF, aHighS);
        continue;
      }

      if (!myBest || aValue <= myBest->Value)
      {
        myBest      = AcceptedStep{aStep, aValue};
        myBestPoint = myPoint;
        if (hasGradient)
        {
          myBestGradient = myGradient;
        }
      }
      if (!isWolfe)
      {
        return MathUtils::Status::OK;
      }

      const double aSlope      = Dot(myGradient, theDirection);
      const bool   isCurvature = theOptions.IsStrong
                                   ? std::abs(aSlope) <= -*theOptions.Curvature * theSlope
                                   : aSlope >= *theOptions.Curvature * theSlope;
      if (isCurvature || (aSlope < 0.0 && aStep >= theMaxStep))
      {
        // An equal step means that current trial is stored already.
        if (myBest->Step != aStep)
        {
          myBest         = AcceptedStep{aStep, aValue};
          myBestPoint    = myPoint;
          myBestGradient = myGradient;
        }
        myIsCurvatureMet = isCurvature;
        return MathUtils::Status::OK;
      }

      if (aSlope > 0.0)
      {
        aHigh  = aStep;
        aHighF = aValue;
        aHighS = aSlope;
        aStep  = interpolate(aLow, aLowF, aLowS, aHigh, aHighF, aHighS);
        continue;
      }

      const double aPrevious      = aLow;
      const double aPreviousSlope = aLowS;
      aLow                        = aStep;
      aLowF                       = aValue;
      aLowS                       = aSlope;
      if (std::isfinite(aHigh))
      {
        aStep = interpolate(aLow, aLowF, aLowS, aHigh, aHighF, aHighS);
      }
      else
      {
        // Secant step on slopes. Growth is at least 2 to find an interval soon, and at most 10 to
        // stay in region of model.
        constexpr double THE_MIN_GROWTH = 2.0;
        constexpr double THE_MAX_GROWTH = 10.0;
        const double     aSecant = aLow - aLowS * (aLow - aPrevious) / (aLowS - aPreviousSlope);
        aStep                    = std::isfinite(aSecant) && aSecant > aLow
                                     ? std::max(THE_MIN_GROWTH * aLow, std::min(THE_MAX_GROWTH * aLow, aSecant))
                                     : THE_MAX_GROWTH * aLow;
        aStep                    = std::min(aStep, theMaxStep);
      }
    }

    if (myBest && myBest->Step >= theOptions.StepMin)
    {
      return MathUtils::Status::OK;
    }
    myBest.reset();
    return !isAnyValue && aFailure != MathUtils::Status::OK ? aFailure
                                                            : MathUtils::Status::NotConverged;
  }

  //! True if accepted point also satisfies curvature condition.
  bool IsCurvatureMet() const { return myIsCurvatureMet; }

  //! Accepted step factor. Step(), Value() and Point() are valid after Perform() returned OK.
  double Step() const { return myBest->Step; }

  //! Value at accepted point.
  double Value() const { return myBest->Value; }

  //! Accepted point.
  const MathUtils_Vector& Point() const { return myBestPoint; }

  //! Gradient at accepted point, computed if LineSearchOptions::Curvature was set.
  const MathUtils_Vector& Gradient() const { return myBestGradient; }

private:
  //! A point with sufficient decrease.
  struct AcceptedStep
  {
    double Step  = 0.0; //!< step factor
    double Value = 0.0; //!< value at point
  };

  //! Step inside (theLow, theHigh) from minimum of a cubic or parabola model.
  static double interpolate(double                theLow,
                            double                theLowF,
                            double                theLowS,
                            double                theHigh,
                            std::optional<double> theHighF,
                            std::optional<double> theHighS)
  {
    const double          aWidth = theHigh - theLow;
    std::optional<double> aStep;
    if (theHighF && theHighS && std::isfinite(*theHighS))
    {
      const double aD1 = theLowS + *theHighS - 3.0 * (*theHighF - theLowF) / aWidth;
      const double aD2 = aD1 * aD1 - theLowS * *theHighS;
      if (aD2 >= 0.0)
      {
        const double aRoot = std::sqrt(aD2);
        aStep = theHigh - aWidth * (*theHighS + aRoot - aD1) / (*theHighS - theLowS + 2.0 * aRoot);
      }
    }
    else if (theHighF)
    {
      const double aCurvature = *theHighF - theLowF - theLowS * aWidth;
      if (aCurvature > 0.0)
      {
        aStep = theLow - 0.5 * theLowS * aWidth * aWidth / aCurvature;
      }
    }
    if (!aStep || !std::isfinite(*aStep))
    {
      return theLow + 0.5 * aWidth;
    }
    // A tenth of interval at each end is excluded, so that interval shrinks.
    constexpr double THE_MIN_FRACTION = 0.1;
    return std::max(theLow + THE_MIN_FRACTION * aWidth,
                    std::min(theLow + (1.0 - THE_MIN_FRACTION) * aWidth, *aStep));
  }

private:
  MathUtils_Vector            myPoint;
  MathUtils_Vector            myGradient;
  MathUtils_Vector            myBestPoint;
  MathUtils_Vector            myBestGradient;
  std::optional<AcceptedStep> myBest;
  bool                        myIsCurvatureMet = false; //!< see IsCurvatureMet()
};

//! Writes accepted point into result of a minimizer.
inline void SetResult(MathUtils::VectorResult& theResult,
                      MathUtils::Status        theStatus,
                      const MathUtils_Vector&  theX,
                      double                   theValue,
                      const MathUtils_Vector*  theGradient = nullptr)
{
  theResult.Status   = theStatus;
  theResult.Solution = theX;
  theResult.Value    = theValue;
  if (theGradient != nullptr)
  {
    theResult.Gradient = *theGradient;
  }
}

//! Status after both directions failed: an evaluation error, else NotConverged.
inline MathUtils::Status FallbackStatus(MathUtils::Status theFirst, MathUtils::Status theFallback)
{
  const auto isEvaluationError = [](MathUtils::Status theStatus) {
    return theStatus == MathUtils::Status::CallbackError
           || theStatus == MathUtils::Status::NumericalError;
  };
  if (isEvaluationError(theFallback))
  {
    return theFallback;
  }
  return isEvaluationError(theFirst) ? theFirst : MathUtils::Status::NotConverged;
}

//! One-dimensional minimization of f(x + a*d) without derivatives for |a| <= theMaxStep. Minimum is
//! bracketed in both directions and refined by Brent(). Points where function fails count as very
//! high values. Buffers are allocated by constructor.
class LineMinimization
{
public:
  explicit LineMinimization(size_t theNbVariables)
      : myPoint(theNbVariables)
  {
  }

  //! Smallest meaningful change of step; no value for a zero direction.
  static std::optional<double> Resolution(const MathUtils_Vector& theX,
                                          const MathUtils_Vector& theDirection)
  {
    double aPoint     = 1.0;
    double aDirection = 0.0;
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      aPoint     = std::max(aPoint, std::abs(theX.At(i)));
      aDirection = std::max(aDirection, std::abs(theDirection.At(i)));
    }
    if (!(aDirection > 0.0))
    {
      return std::nullopt;
    }
    return THE_SQRT_EPSILON * aPoint / aDirection;
  }

  //! @param[in] theValue value at theX
  //! @param[in] theFirstStep positive first trial step
  //! @param[in] theXTolerance relative tolerance of step, at least sqrt(machine epsilon)
  //! @return OK, or CallbackError or NumericalError if no trial point could be evaluated
  template <typename Function>
  MathUtils::Status Perform(Objective<Function>&    theObjective,
                            const MathUtils_Vector& theX,
                            const MathUtils_Vector& theDirection,
                            double                  theValue,
                            double                  theFirstStep,
                            double                  theMaxStep,
                            double                  theXTolerance)
  {
    myStep                                  = 0.0;
    myValue                                 = theValue;
    const std::optional<double> aResolution = Resolution(theX, theDirection);
    // A limit below resolution leaves no meaningful step.
    if (!aResolution || theMaxStep < 2.0 * *aResolution)
    {
      return MathUtils::Status::OK;
    }
    Along<Function> aFunction{*this, theObjective, theX, theDirection};

    const double aFirst       = std::max(std::min(theFirstStep, theMaxStep), 2.0 * *aResolution);
    double       aLower       = -aFirst;
    double       anUpper      = aFirst;
    double       aMiddle      = 0.0;
    double       aMiddleValue = theValue;
    double       aStep        = aFirst;
    double       aStepValue   = 0.0;
    aFunction.Value(aStep, aStepValue);
    if (!(aStepValue < theValue))
    {
      double anOpposite = 0.0;
      aFunction.Value(-aFirst, anOpposite);
      if (anOpposite < theValue)
      {
        aStep      = -aFirst;
        aStepValue = anOpposite;
      }
    }
    if (aStepValue < theValue)
    {
      double aPrevious = 0.0;
      for (;;)
      {
        double aNext = aStep + MathUtils::THE_GOLDEN_RATIO * (aStep - aPrevious);
        aNext        = std::max(-theMaxStep, std::min(theMaxStep, aNext));
        if (aNext == aStep)
        {
          // Function still decreases at largest allowed step.
          return MathUtils::Status::OK;
        }
        double aNextValue = 0.0;
        aFunction.Value(aNext, aNextValue);
        if (!(aNextValue < aStepValue))
        {
          aLower       = std::min(aPrevious, aNext);
          anUpper      = std::max(aPrevious, aNext);
          aMiddle      = aStep;
          aMiddleValue = aStepValue;
          break;
        }
        aPrevious  = aStep;
        aStep      = aNext;
        aStepValue = aNextValue;
      }
    }

    BrentConfig aConfig;
    aConfig.XTolerance        = std::max(theXTolerance, THE_SQRT_EPSILON);
    aConfig.AbsoluteTolerance = *aResolution;
    aConfig.InitialPoint      = aMiddle;
    aConfig.InitialValue      = aMiddleValue;
    Brent(aFunction, aLower, anUpper, aConfig);
    return aFunction.IsAnyValue || aFunction.Failure == MathUtils::Status::OK
             ? MathUtils::Status::OK
             : aFunction.Failure;
  }

  //! Step with lowest value found; zero if no point is at least as low as start.
  double Step() const { return myStep; }

  //! Value at Step().
  double Value() const { return myValue; }

private:
  //! Function of step, in form expected by Brent().
  template <typename Function>
  struct Along
  {
    LineMinimization&       Owner;
    Objective<Function>&    Target;
    const MathUtils_Vector& X;
    const MathUtils_Vector& Direction;
    bool                    IsAnyValue = false;
    MathUtils::Status       Failure    = MathUtils::Status::OK;

    bool Value(double theStep, double& theResult)
    {
      for (size_t i = 0; i < X.Size(); ++i)
      {
        Owner.myPoint.ChangeAt(i) = X.At(i) + theStep * Direction.At(i);
      }
      const MathUtils::Status aStatus = Target.Value(Owner.myPoint, theResult);
      if (aStatus != MathUtils::Status::OK)
      {
        Failure   = Failure == MathUtils::Status::OK ? aStatus : Failure;
        theResult = std::numeric_limits<double>::max();
        return true;
      }
      IsAnyValue = true;
      // Equal values move point, so that flat directions do not stall search.
      if (theResult <= Owner.myValue)
      {
        Owner.myValue = theResult;
        Owner.myStep  = theStep;
      }
      return true;
    }
  };

private:
  MathUtils_Vector myPoint;
  double           myStep  = 0.0;
  double           myValue = 0.0;
};

} // namespace Utils
} // namespace MathOpt

#endif // _MathOpt_Descent_HeaderFile
