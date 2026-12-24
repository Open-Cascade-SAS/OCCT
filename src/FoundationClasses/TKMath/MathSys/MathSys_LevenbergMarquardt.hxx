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

#ifndef _MathSys_LevenbergMarquardt_HeaderFile
#define _MathSys_LevenbergMarquardt_HeaderFile

#include <MathUtils_Config.hxx>
#include <MathUtils_Finite.hxx>
#include <MathSys_LinearAlgebra.hxx>
#include <MathSys_Types.hxx>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>

namespace MathSys
{

//! Configuration for the scaled, gain-ratio Levenberg-Marquardt algorithm.
struct LMConfig : MathUtils::Config
{
  double LambdaInit     = 1.0e-3;  //!< Damping of first trial step
  double LambdaIncrease = 10.0;    //!< Factor of damping after a rejected step, above one
  double LambdaDecrease = 0.1;     //!< Factor of damping after a good step, below one
  double LambdaMax      = 1.0e16;  //!< A step rejected with this damping ends iteration
  double LambdaMin      = 1.0e-15; //!< Lower limit of damping
  bool   IsRankRequired = false;   //!< Computes SystemResult::Rank, by one more decomposition
  double RankTolerance  = Utils::THE_RANK_TOL; //!< Relative limit of a singular value

  LMConfig() = default;

  explicit LMConfig(double theTolerance, uint32_t theMaxIter = 100)
      : MathUtils::Config(theTolerance, theMaxIter)
  {
  }
};

namespace Utils
{

//! Levenberg-Marquardt iteration. Bounds are both given or both null.
template <typename FuncSetType>
SystemResult LMImpl(FuncSetType&            theFunc,
                    const MathUtils_Vector& theStart,
                    const LMConfig&         theConfig,
                    const MathUtils_Vector* theInfBound,
                    const MathUtils_Vector* theSupBound)
{
  SystemResult aResult;
  const bool   hasBounds = theInfBound != nullptr && theSupBound != nullptr;
  if (theFunc.NbVariables() <= 0 || theFunc.NbEquations() <= 0)
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }
  const size_t aN = static_cast<size_t>(theFunc.NbVariables());
  const size_t aM = static_cast<size_t>(theFunc.NbEquations());
  if (theStart.Size() != aN || !MathUtils::IsFinite(theStart) || theConfig.MaxIterations == 0
      || !std::isfinite(theConfig.Tolerance) || !(theConfig.Tolerance > 0.0)
      || !std::isfinite(theConfig.XTolerance) || !(theConfig.XTolerance > 0.0)
      || !std::isfinite(theConfig.FTolerance) || !(theConfig.FTolerance > 0.0)
      || !std::isfinite(theConfig.RelativeTolerance) || theConfig.RelativeTolerance < 0.0
      || !std::isfinite(theConfig.StepMin) || !(theConfig.StepMin > 0.0)
      || !std::isfinite(theConfig.LambdaInit) || !(theConfig.LambdaInit > 0.0)
      || !std::isfinite(theConfig.LambdaIncrease) || !(theConfig.LambdaIncrease > 1.0)
      || !std::isfinite(theConfig.LambdaDecrease) || !(theConfig.LambdaDecrease > 0.0)
      || !(theConfig.LambdaDecrease < 1.0) || !std::isfinite(theConfig.LambdaMin)
      || !(theConfig.LambdaMin > 0.0) || !(theConfig.LambdaMin <= theConfig.LambdaInit)
      || !std::isfinite(theConfig.LambdaMax) || !(theConfig.LambdaInit <= theConfig.LambdaMax)
      || !std::isfinite(theConfig.RankTolerance) || !(theConfig.RankTolerance > 0.0)
      || (hasBounds
          && (theInfBound->Size() != aN || theSupBound->Size() != aN
              || !MathUtils::IsFinite(*theInfBound) || !MathUtils::IsFinite(*theSupBound))))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  MathUtils_Vector aSolution(aN);
  for (size_t anOffset = 0; anOffset < aN; ++anOffset)
  {
    aSolution.ChangeAt(anOffset) = theStart.At(anOffset);
    if (hasBounds)
    {
      const double aMin = theInfBound->At(anOffset);
      const double aMax = theSupBound->At(anOffset);
      if (aMin > aMax)
      {
        aResult.Status = MathUtils::Status::InvalidInput;
        return aResult;
      }
      aSolution.ChangeAt(anOffset) = std::clamp(aSolution.At(anOffset), aMin, aMax);
    }
  }

  // Each damping trial solves a system of triangle of Jacobian with damping diagonal below it.
  const size_t     aNbTriangle = std::min(aM, aN);
  const size_t     aNbStacked  = aNbTriangle + aN;
  MathUtils_Vector aResidual(aM, 0.0);
  MathUtils_Vector aTrialResidual(aM, 0.0);
  MathUtils_Vector aTrial(aN);
  MathUtils_Vector aStep(aN);
  MathUtils_Vector aGradient(aN);
  MathUtils_Matrix aJacobian(aM, aN, 0.0);
  MathUtils_Matrix aTriangle(aM, aN);
  MathUtils_Vector aRotated(aM);
  MathUtils_Vector aColumnNorms(aN);
  MathUtils_Matrix aStacked(aNbStacked, aN);
  MathUtils_Vector aStackedRhs(aNbStacked);

  if (!theFunc.Value(aSolution, aResidual))
  {
    aResult.Status = MathUtils::Status::CallbackError;
    return aResult;
  }
  if (!MathUtils::IsFinite(aResidual))
  {
    aResult.Status = MathUtils::Status::NumericalError;
    return aResult;
  }

  // Norm of projected gradient; set only while last call of function was at aSolution. Final call
  // has to be there too, because function can keep data for caller.
  std::optional<double> aGradientNorm;
  const auto            anEvaluateGradient = [&]() {
    if (!theFunc.Derivatives(aSolution, aJacobian))
    {
      return MathUtils::Status::CallbackError;
    }
    if (!MathUtils::IsFinite(aJacobian))
    {
      return MathUtils::Status::NumericalError;
    }
    aGradient.Init(0.0);
    for (size_t aRow = 0; aRow < aM; ++aRow)
    {
      for (size_t aCol = 0; aCol < aN; ++aCol)
      {
        aGradient.ChangeAt(aCol) += aJacobian.At(aRow, aCol) * aResidual.At(aRow);
      }
    }
    if (!MathUtils::IsFinite(aGradient))
    {
      return MathUtils::Status::NumericalError;
    }
    double aNorm = 0.0;
    for (size_t aCol = 0; aCol < aN; ++aCol)
    {
      const double aComponent = aGradient.At(aCol);
      const bool   isBlocked =
        hasBounds
        && ((aSolution.At(aCol) <= theInfBound->At(aCol) && aComponent > 0.0)
            || (aSolution.At(aCol) >= theSupBound->At(aCol) && aComponent < 0.0));
      aNorm = std::hypot(aNorm, isBlocked ? 0.0 : aComponent);
    }
    aGradientNorm = aNorm;
    return MathUtils::Status::OK;
  };

  double aLambda = std::clamp(theConfig.LambdaInit, theConfig.LambdaMin, theConfig.LambdaMax);
  // Returns false if damping cannot grow, at its limit or by rounding.
  const auto aRaiseDamping = [&](const double theFactor) {
    const double aPrevious = aLambda;
    aLambda                = std::min(theConfig.LambdaMax, aLambda * theFactor);
    return aLambda > aPrevious;
  };
  // Writes triangle, damping diagonal below it and right hand side.
  const auto aFillStacked = [&]() {
    aStacked.Init(0.0);
    aStackedRhs.Init(0.0);
    for (size_t aRow = 0; aRow < aNbTriangle; ++aRow)
    {
      aStackedRhs.ChangeAt(aRow) = aRotated.At(aRow);
      for (size_t aCol = aRow; aCol < aN; ++aCol)
      {
        aStacked.ChangeAt(aRow, aCol) = aTriangle.At(aRow, aCol);
      }
    }
    for (size_t aCol = 0; aCol < aN; ++aCol)
    {
      aStacked.ChangeAt(aNbTriangle + aCol, aCol) =
        std::sqrt(aLambda) * std::max(aColumnNorms.At(aCol), 1.0);
    }
  };

  const double aResidualNorm = SafeNorm(aResidual);
  long double  aMerit        = 0.5L * aResidualNorm * aResidualNorm;
  uint32_t     anIter        = 0;
  for (; anIter < theConfig.MaxIterations; ++anIter)
  {
    aResult.NbIterations                    = anIter;
    const MathUtils::Status aGradientStatus = anEvaluateGradient();
    if (aGradientStatus != MathUtils::Status::OK)
    {
      aResult.Status = aGradientStatus;
      break;
    }
    if (*aGradientNorm <= theConfig.Tolerance)
    {
      break;
    }

    aTriangle = aJacobian;
    for (size_t aRow = 0; aRow < aM; ++aRow)
    {
      aRotated.ChangeAt(aRow) = -aResidual.At(aRow);
    }
    for (size_t aCol = 0; aCol < aN; ++aCol)
    {
      aColumnNorms.ChangeAt(aCol) =
        EuclideanNorm(aM, [&](const size_t theRow) { return aJacobian.At(theRow, aCol); });
    }
    ReduceToTriangle(aTriangle, aRotated);

    bool isAccepted = false;
    // Status of last trial evaluation.
    MathUtils::Status aTrialStatus = MathUtils::Status::OK;
    // Ends when a step is accepted or damping cannot grow.
    for (;;)
    {
      aFillStacked();
      if (!SolveFullRank(&aStacked.ChangeAt(0, 0),
                         &aStackedRhs.ChangeAt(0),
                         aNbStacked,
                         aN,
                         &aStep.ChangeAt(0)))
      {
        // Matrix is rank deficient within rounding: use solution of least norm.
        aFillStacked();
        const LinearStep aLeastNorm =
          SolveLinearized(aStacked, aStackedRhs, theConfig.RankTolerance);
        if (!aLeastNorm.Solution)
        {
          if (!aRaiseDamping(theConfig.LambdaIncrease))
          {
            break;
          }
          continue;
        }
        aStep = *aLeastNorm.Solution;
      }
      for (size_t anOffset = 0; anOffset < aN; ++anOffset)
      {
        aTrial.ChangeAt(anOffset) = aSolution.At(anOffset) + aStep.At(anOffset);
        if (hasBounds)
        {
          aTrial.ChangeAt(anOffset) =
            std::clamp(aTrial.At(anOffset), theInfBound->At(anOffset), theSupBound->At(anOffset));
        }
      }
      if (!MathUtils::IsFinite(aTrial))
      {
        aResult.Status = MathUtils::Status::NumericalError;
        break;
      }
      // A point outside of domain is rejected and damping is raised.
      aGradientNorm.reset();
      aTrialStatus = !theFunc.Value(aTrial, aTrialResidual) ? MathUtils::Status::CallbackError
                     : !MathUtils::IsFinite(aTrialResidual) ? MathUtils::Status::NumericalError
                                                            : MathUtils::Status::OK;
      if (aTrialStatus != MathUtils::Status::OK)
      {
        if (!aRaiseDamping(theConfig.LambdaIncrease))
        {
          break;
        }
        continue;
      }

      const double      aTrialNorm  = SafeNorm(aTrialResidual);
      const long double aTrialMerit = 0.5L * aTrialNorm * aTrialNorm;
      long double       aPredicted  = 0.0L;
      for (size_t aCol = 0; aCol < aN; ++aCol)
      {
        const double aProjectedStep = aTrial.At(aCol) - aSolution.At(aCol);
        aPredicted -= static_cast<long double>(aGradient.At(aCol)) * aProjectedStep;
      }
      const double aLinearNorm = EuclideanNorm(aM, [&](const size_t theRow) {
        double aValue = 0.0;
        for (size_t aCol = 0; aCol < aN; ++aCol)
        {
          aValue += aJacobian.At(theRow, aCol) * (aTrial.At(aCol) - aSolution.At(aCol));
        }
        return aValue;
      });
      aPredicted -= 0.5L * aLinearNorm * aLinearNorm;
      const long double aRho = (aPredicted > 0.0L) ? (aMerit - aTrialMerit) / aPredicted : -1.0L;
      if (aRho > 0.0 && aTrialMerit < aMerit)
      {
        aResult.StepNorm = 0.0;
        for (size_t aCol = 0; aCol < aN; ++aCol)
        {
          aResult.StepNorm = std::hypot(aResult.StepNorm, aTrial.At(aCol) - aSolution.At(aCol));
        }
        aSolution = aTrial;
        aResidual = aTrialResidual;
        aMerit    = aTrialMerit;
        aLambda =
          std::max(theConfig.LambdaMin, aLambda * ((aRho > 0.75) ? theConfig.LambdaDecrease : 1.0));
        isAccepted = true;
        break;
      }
      if (!aRaiseDamping(aRho < 0.25 ? theConfig.LambdaIncrease : 2.0))
      {
        break;
      }
    }

    aResult.NbIterations = anIter + 1;
    if (aResult.Status == MathUtils::Status::NumericalError)
    {
      break;
    }
    if (!isAccepted)
    {
      if (aTrialStatus != MathUtils::Status::OK)
      {
        aResult.Status = aTrialStatus;
      }
      break;
    }
    double aSolutionScale = 1.0;
    for (size_t anOffset = 0; anOffset < aN; ++anOffset)
    {
      aSolutionScale = std::max(aSolutionScale, std::abs(aSolution.At(anOffset)));
    }
    const double aStepTolerance =
      std::max(theConfig.StepMin,
               theConfig.XTolerance + theConfig.RelativeTolerance * aSolutionScale);
    if (aResult.StepNorm <= aStepTolerance)
    {
      break;
    }
  }

  // Iteration succeeded if its last point is a root or stationary.
  if (aResult.Status == MathUtils::Status::NotConverged && !aGradientNorm)
  {
    const MathUtils::Status aGradientStatus = anEvaluateGradient();
    if (aGradientStatus != MathUtils::Status::OK)
    {
      aResult.Status = aGradientStatus;
    }
  }
  if (aResult.Status != MathUtils::Status::NotConverged)
  {
    aResult.Solution = std::move(aSolution);
    return aResult;
  }

  if (theConfig.IsRankRequired)
  {
    aResult.Rank = ScaledRank(aJacobian, theConfig.RankTolerance);
  }
  const double aFinalNorm = SafeNorm(aResidual);
  aResult.ResidualNorm    = aFinalNorm;
  aResult.IsRoot = aFinalNorm <= theConfig.FTolerance + theConfig.RelativeTolerance * aResidualNorm;
  aResult.IsStationary = *aGradientNorm <= theConfig.Tolerance;
  if (aResult.IsRoot || aResult.IsStationary)
  {
    aResult.Status = MathUtils::Status::OK;
  }
  else if (anIter == theConfig.MaxIterations)
  {
    aResult.Status = MathUtils::Status::MaxIterations;
  }
  aResult.Solution = std::move(aSolution);
  aResult.Residual = std::move(aResidual);
  aResult.Jacobian = std::move(aJacobian);
  return aResult;
}

} // namespace Utils

//! Minimize the squared residual norm using scaled Levenberg-Marquardt.
template <typename FuncSetType>
SystemResult LevenbergMarquardt(FuncSetType&            theFunc,
                                const MathUtils_Vector& theStart,
                                const LMConfig&         theConfig = LMConfig())
{
  return Utils::LMImpl(theFunc, theStart, theConfig, nullptr, nullptr);
}

//! Minimize the squared residual norm subject to box constraints.
template <typename FuncSetType>
SystemResult LevenbergMarquardtBounded(FuncSetType&            theFunc,
                                       const MathUtils_Vector& theStart,
                                       const MathUtils_Vector& theInfBound,
                                       const MathUtils_Vector& theSupBound,
                                       const LMConfig&         theConfig = LMConfig())
{
  return Utils::LMImpl(theFunc, theStart, theConfig, &theInfBound, &theSupBound);
}

} // namespace MathSys

#endif // _MathSys_LevenbergMarquardt_HeaderFile
