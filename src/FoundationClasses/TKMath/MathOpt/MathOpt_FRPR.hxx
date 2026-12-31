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

#ifndef _MathOpt_FRPR_HeaderFile
#define _MathOpt_FRPR_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_Deriv.hxx>
#include <MathOpt_Descent.hxx>
#include <MathOpt_Utils.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <type_traits>
#include <utility>

namespace MathOpt
{
using MathUtils::Config;
using MathUtils::Status;
using MathUtils::VectorResult;

//! Conjugate gradient formula selection.
enum class ConjugateGradientFormula
{
  FletcherReeves,  //!< beta = g_new^T g_new / g^T g (original, guaranteed descent)
  PolakRibiere,    //!< beta = g_new^T (g_new - g) / g^T g (often faster, may need restarts)
  HestenesStiefel, //!< beta = g_new^T (g_new - g) / d^T (g_new - g)
  DaiYuan          //!< beta = g_new^T g_new / d^T (g_new - g)
};

//! Configuration for FRPR conjugate gradient method.
//! FTolerance bounds gradient norm. StepMin limits only steps which do not satisfy curvature
//! condition. Tolerance, XTolerance and RelativeTolerance are not read.
struct FRPRConfig : Config
{
  ConjugateGradientFormula Formula = ConjugateGradientFormula::PolakRibiere; //!< Beta formula
  //! Curvature constant of strong Wolfe condition, in (0, 0.5).
  double CurvatureCoefficient = 0.1;
  //! Number of iterations between restarts, positive; number of variables if not set.
  std::optional<uint32_t> RestartInterval;
  //! If set, stops with OK when |f(previous) - f| <= ValueTolerance * max(|f(previous)|, |f|).
  std::optional<double> ValueTolerance;

  //! Default constructor.
  FRPRConfig() = default;

  //! Constructor with tolerance.
  explicit FRPRConfig(double theTolerance, uint32_t theMaxIter = 100)
      : Config(theTolerance, theMaxIter)
  {
  }
};

//! Nonlinear conjugate gradient method, O(n) storage. Result holds best accepted point also on
//! failure, except for invalid input and a failed first evaluation.
//!
//! @tparam Function type with:
//!   - Value(const MathUtils_Vector&, double&) for function value
//!   - Gradient(const MathUtils_Vector&, MathUtils_Vector&) for gradient
//!   - optionally Values(const MathUtils_Vector&, double&, MathUtils_Vector&)
//! @param theFunc function object with value and gradient
//! @param theStartingPoint initial guess
//! @param theConfig solver configuration
//! @param theHook stop hook, see IterationState
//! @return result containing minimum location and value
template <typename Function, typename StopHook = NoStop>
VectorResult FRPR(Function&               theFunc,
                  const MathUtils_Vector& theStartingPoint,
                  const FRPRConfig&       theConfig = FRPRConfig(),
                  StopHook                theHook   = StopHook())
{
  VectorResult aResult;

  const size_t aN = theStartingPoint.Size();

  if (!theConfig.IsValid() || !Utils::IsFinite(theStartingPoint)
      || (theConfig.ValueTolerance && !(*theConfig.ValueTolerance >= 0.0))
      || theConfig.RestartInterval == 0u || !(theConfig.CurvatureCoefficient > 0.0)
      || !(theConfig.CurvatureCoefficient < 0.5))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  switch (theConfig.Formula)
  {
    case ConjugateGradientFormula::FletcherReeves:
    case ConjugateGradientFormula::PolakRibiere:
    case ConjugateGradientFormula::HestenesStiefel:
    case ConjugateGradientFormula::DaiYuan:
      break;
    default:
      aResult.Status = Status::InvalidInput;
      return aResult;
  }

  const size_t aRestartInterval =
    theConfig.RestartInterval ? size_t{*theConfig.RestartInterval} : aN;

  MathUtils_Vector aX(aN);
  aX = theStartingPoint;

  Utils::Objective<Function> anObjective(theFunc, aN);
  MathUtils_Vector           aGrad(aN);
  double                     aFx    = 0.0;
  const Status               aStart = anObjective.ValueGradient(aX, aFx, aGrad);
  if (aStart != Status::OK)
  {
    aResult.Status = aStart;
    return aResult;
  }

  const auto aFinish = [&](Status theStatus, const MathUtils_Vector* theGradient) {
    Utils::SetResult(aResult, theStatus, aX, aFx, theGradient);
    return std::move(aResult);
  };

  double aGradNorm = Utils::Norm(aGrad);
  if (aGradNorm <= theConfig.FTolerance)
  {
    return aFinish(Status::OK, &aGrad);
  }

  MathUtils_Vector aDir(aN);
  MathUtils_Vector aPreviousX(aN);

  Utils::LineSearch        aSearch(aN);
  Utils::LineSearchOptions anOptions;
  anOptions.Curvature = theConfig.CurvatureCoefficient;
  anOptions.IsStrong  = true;
  anOptions.StepMin   = theConfig.StepMin;

  double     aSlope     = 0.0;
  bool       isSteepest = true;
  const auto aSteepest  = [&]() {
    aSlope     = Utils::SteepestDescent(aGrad, aDir);
    isSteepest = true;
  };
  aSteepest();

  double aFirstStep = 1.0;

  const auto aLineSearch = [&]() {
    return aSearch
      .Perform(anObjective, aX, aDir, aFx, aSlope, aFirstStep, Utils::THE_NO_STEP_LIMIT, anOptions);
  };

  uint32_t aRestartCount = 0;
  // Decrease predicted by slope for last accepted step.
  double aLastDecrement = 0.0;

  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    aResult.NbIterations = anIter + 1;

    Status aSearchStatus = aLineSearch();
    if (aSearchStatus != Status::OK && !isSteepest)
    {
      aSteepest();
      aFirstStep             = 1.0;
      aRestartCount          = 0;
      const Status aFallback = aLineSearch();
      aSearchStatus =
        aFallback == Status::OK ? aFallback : Utils::FallbackStatus(aSearchStatus, aFallback);
    }
    if (aSearchStatus != Status::OK)
    {
      // Last accepted step changed value only at rounding level: a failed search means convergence.
      if (aSearchStatus == Status::NotConverged && anIter > 0
          && Utils::IsBelowRounding(aLastDecrement, aFx))
      {
        aSearchStatus = Status::OK;
      }
      return aFinish(aSearchStatus, &aGrad);
    }

    const double aPreviousValue = aFx;
    const double aPreviousSlope = aSlope;
    const double anAccepted     = aSearch.Step();
    aPreviousX                  = aX;
    aX                          = aSearch.Point();
    aFx                         = aSearch.Value();

    if constexpr (!std::is_same_v<std::decay_t<StopHook>, NoStop>)
    {
      anObjective.Settle(aX);
      const double         aStepNorm = Utils::Distance(aX, aPreviousX);
      const IterationState aState{anIter + 1, aX, aFx, aPreviousValue, aStepNorm, aStepNorm};
      if (theHook(aState))
      {
        return aFinish(Status::OK, &aSearch.Gradient());
      }
    }

    const MathUtils_Vector& aGradNew = aSearch.Gradient();

    const double aGradNewNorm = Utils::Norm(aGradNew);
    const double aNewNormSq   = Utils::Dot(aGradNew, aGradNew);
    const double aNormSq      = Utils::Dot(aGrad, aGrad);
    const double aCross       = Utils::Dot(aGradNew, aGrad);

    double aDirOld = 0.0; // d^T (g_new - g)
    for (size_t i = 0; i < aN; ++i)
    {
      aDirOld += aDir.At(i) * (aGradNew.At(i) - aGrad.At(i));
    }

    aLastDecrement = -0.5 * anAccepted * aPreviousSlope;
    const bool isNoProgress =
      Utils::IsStalled(aFx, aPreviousValue, aGradNewNorm, aGradNorm, aLastDecrement);
    const bool isSameValue = theConfig.ValueTolerance
                             && Utils::IsSameValue(aFx, aPreviousValue, *theConfig.ValueTolerance);

    aGrad     = aGradNew;
    aGradNorm = aGradNewNorm;

    if (aGradNorm <= theConfig.FTolerance || isSameValue || isNoProgress)
    {
      return aFinish(Status::OK, &aGrad);
    }

    // Compute beta based on selected formula
    double aBeta = 0.0;
    switch (theConfig.Formula)
    {
      case ConjugateGradientFormula::FletcherReeves:
        aBeta = aNewNormSq / aNormSq;
        break;
      case ConjugateGradientFormula::PolakRibiere:
        aBeta = std::max(0.0, (aNewNormSq - aCross) / aNormSq);
        break;
      case ConjugateGradientFormula::HestenesStiefel:
        aBeta = std::max(0.0, (aNewNormSq - aCross) / aDirOld);
        break;
      case ConjugateGradientFormula::DaiYuan:
        aBeta = aNewNormSq / aDirOld;
        break;
    }

    ++aRestartCount;
    // Powell's criterion: restart when successive gradients are far from orthogonal.
    constexpr double THE_ORTHOGONALITY_LIMIT = 0.2;
    if (!std::isfinite(aBeta) || aRestartCount >= aRestartInterval
        || std::abs(aCross) >= THE_ORTHOGONALITY_LIMIT * aNewNormSq)
    {
      aBeta = 0.0;
    }

    isSteepest = aBeta == 0.0;
    for (size_t i = 0; i < aN; ++i)
    {
      aDir.ChangeAt(i) = -aGrad.At(i) + aBeta * aDir.At(i);
    }
    aSlope = Utils::Dot(aGrad, aDir);
    if (!std::isfinite(aSlope) || aSlope >= 0.0)
    {
      aSteepest();
    }
    if (isSteepest)
    {
      aRestartCount = 0;
    }

    // First trial step has same predicted decrease as last accepted step.
    aFirstStep = anAccepted * aPreviousSlope / aSlope;
    if (!std::isfinite(aFirstStep) || !(aFirstStep > 0.0))
    {
      aFirstStep = 1.0;
    }
  }

  return aFinish(Status::MaxIterations, &aGrad);
}

//! FRPR with a gradient from central differences.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method only
//! @param theFunc function object
//! @param theStartingPoint initial guess
//! @param theGradStep step size for numerical gradient
//!        One step is used for all variables.
//! @param theConfig solver configuration
//! @return result containing minimum location and value
template <typename Function>
VectorResult FRPRNumerical(Function&               theFunc,
                           const MathUtils_Vector& theStartingPoint,
                           double            theGradStep = MathUtils::THE_FIRST_DERIVATIVE_STEP,
                           const FRPRConfig& theConfig   = FRPRConfig())
{
  if (!std::isfinite(theGradStep) || theGradStep <= 0.0)
  {
    VectorResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  Utils::NumericalGradientFunction<Function> aWrapper(theFunc, theGradStep);
  return FRPR(aWrapper, theStartingPoint, theConfig);
}

} // namespace MathOpt

#endif // _MathOpt_FRPR_HeaderFile
