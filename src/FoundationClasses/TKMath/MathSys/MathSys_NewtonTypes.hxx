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

#ifndef _MathSys_NewtonTypes_HeaderFile
#define _MathSys_NewtonTypes_HeaderFile

#include <MathSys_LinearAlgebra.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Types.hxx>
#include <Precision.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

//! Shared types for specialized small-dimension Newton solvers.
namespace MathSys
{
using MathUtils::Status;

//! Result of N-dimensional Newton solver.
template <size_t N>
struct NewtonResultN
{
  MathUtils::Status     Status       = MathUtils::Status::NotConverged; //!< Final solver status
  std::array<double, N> X            = {};                              //!< Solution estimate
  uint32_t              NbIterations = 0;                               //!< Performed iterations
  std::optional<double> ResidualNorm;   //!< ||F|| at X; not set if F could not be evaluated there
  double                StepNorm = 0.0; //!< Final step norm ||dX||

  //! Returns true if computation converged.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

//! Box bounds for N-dimensional solver.
template <size_t N>
struct NewtonBoundsN
{
  std::array<double, N> Min = {}; //!< Lower bounds
  std::array<double, N> Max = {}; //!< Upper bounds
};

//! Solver options for small-dimension Newton methods.
struct NewtonOptions
{
  uint32_t MaxIterations    = 100;     //!< Limit of number of steps
  double   XTolerance       = 1.0e-16; //!< Step of each variable at which iteration ends
  double   FTolerance       = 1.0e-10; //!< Limit of ||F|| at a root
  double   MaxStepRatio     = 0.5;     //!< Longest step, as a fraction of max(1, widest range)
  bool     EnableLineSearch = true;    //!< Halve a step which does not reduce ||F|| enough
};

namespace Utils
{

inline constexpr size_t THE_LINE_SEARCH_MAX = 8;
//! Relative pivot threshold used by fixed-size Newton linear solves.
inline constexpr double THE_NEWTON_PIVOT_TOL = 64.0 * Precision::Computational();

//! Check that NewtonOptions fields are positive and valid.
inline bool IsOptionsValid(const NewtonOptions& theOptions)
{
  return std::isfinite(theOptions.FTolerance) && theOptions.FTolerance > 0.0
         && std::isfinite(theOptions.XTolerance) && theOptions.XTolerance > 0.0
         && theOptions.MaxIterations > 0 && std::isfinite(theOptions.MaxStepRatio)
         && theOptions.MaxStepRatio > 0.0;
}

template <size_t N>
inline bool IsFiniteArray(const std::array<double, N>& theValues)
{
  for (double aValue : theValues)
  {
    if (!std::isfinite(aValue))
    {
      return false;
    }
  }
  return true;
}

template <size_t N>
inline double SafeNormN(const double (&theValues)[N])
{
  double aNorm = 0.0;
  for (double aValue : theValues)
  {
    aNorm = std::hypot(aNorm, aValue);
  }
  return aNorm;
}

template <size_t N>
inline double SafeDistanceN(const std::array<double, N>& theLeft,
                            const std::array<double, N>& theRight)
{
  double aNorm = 0.0;
  for (size_t anIndex = 0; anIndex < N; ++anIndex)
  {
    aNorm = std::hypot(aNorm, theLeft[anIndex] - theRight[anIndex]);
  }
  return aNorm;
}

template <size_t N>
inline bool IsStepWithinTolerance(const std::array<double, N>& theLeft,
                                  const std::array<double, N>& theRight,
                                  double                       theTolerance)
{
  for (size_t anIndex = 0; anIndex < N; ++anIndex)
  {
    if (std::abs(theLeft[anIndex] - theRight[anIndex]) > theTolerance)
    {
      return false;
    }
  }
  return true;
}

template <size_t N>
inline long double MeritDirectionalDerivative(const double (&theF)[N],
                                              const double (&theJ)[N][N],
                                              const std::array<double, N>& theStep)
{
  long double aDerivative = 0.0L;
  for (size_t aRow = 0; aRow < N; ++aRow)
  {
    long double aRowDerivative = 0.0L;
    for (size_t aCol = 0; aCol < N; ++aCol)
    {
      aRowDerivative += static_cast<long double>(theJ[aRow][aCol]) * theStep[aCol];
    }
    aDerivative += static_cast<long double>(theF[aRow]) * aRowDerivative;
  }
  return aDerivative;
}

//! Step of least norm to minimum of |F + J*x|, for a singular Jacobian.
//! @return false if it cannot be computed or is zero
template <size_t N>
inline bool LeastNormStep(const double (&theJ)[N][N], const double (&theF)[N], double (&theStep)[N])
{
  MathUtils_Matrix aJacobian(N, N);
  MathUtils_Vector aRight(N);
  for (size_t aRow = 0; aRow < N; ++aRow)
  {
    aRight.ChangeAt(aRow) = -theF[aRow];
    for (size_t aCol = 0; aCol < N; ++aCol)
    {
      aJacobian.ChangeAt(aRow, aCol) = theJ[aRow][aCol];
    }
  }
  const LinearStep aResult = SolveLinearized(aJacobian, aRight);
  if (!aResult.Solution)
  {
    return false;
  }
  bool isZero = true;
  for (size_t aCol = 0; aCol < N; ++aCol)
  {
    theStep[aCol] = aResult.Solution->At(aCol);
    isZero        = isZero && theStep[aCol] == 0.0;
  }
  return !isZero;
}

//! Test the Armijo condition after scaling by the current residual norm.
inline bool IsArmijoAccepted(double      theCurrentNorm,
                             double      theTrialNorm,
                             long double theDirectionalDerivative)
{
  if (!(theCurrentNorm > 0.0) || !(theDirectionalDerivative < 0.0L))
  {
    return false;
  }

  const long double aCurrentNorm          = theCurrentNorm;
  const long double aRatio                = static_cast<long double>(theTrialNorm) / aCurrentNorm;
  const long double aNormalizedDerivative = theDirectionalDerivative / aCurrentNorm / aCurrentNorm;
  const long double aBound = 1.0L + 2.0L * MathUtils::THE_ARMIJO_C1 * aNormalizedDerivative;
  return aBound >= 0.0L && aRatio <= std::sqrt(aBound);
}

template <size_t N>
inline bool IsFiniteSystemN(const double (&theF)[N], const double (&theJ)[N][N])
{
  for (size_t aRow = 0; aRow < N; ++aRow)
  {
    if (!std::isfinite(theF[aRow]))
    {
      return false;
    }
    for (size_t aCol = 0; aCol < N; ++aCol)
    {
      if (!std::isfinite(theJ[aRow][aCol]))
      {
        return false;
      }
    }
  }
  return true;
}

//! True if there are no bounds or they give finite ranges with min <= max.
template <size_t N>
inline bool IsBoundsValid(const std::optional<NewtonBoundsN<N>>& theBounds)
{
  if (!theBounds)
  {
    return true;
  }
  if (!IsFiniteArray(theBounds->Min) || !IsFiniteArray(theBounds->Max))
  {
    return false;
  }
  for (size_t anIndex = 0; anIndex < N; ++anIndex)
  {
    if (theBounds->Min[anIndex] > theBounds->Max[anIndex])
    {
      return false;
    }
  }
  return true;
}

//! Step limit of a bounded problem; no value means no limit.
template <size_t N>
inline std::optional<double> MaxStep(const std::optional<NewtonBoundsN<N>>& theBounds,
                                     double                                 theMaxStepRatio)
{
  if (!theBounds)
  {
    return std::nullopt;
  }

  double aWidest = 1.0;
  for (size_t anIndex = 0; anIndex < N; ++anIndex)
  {
    aWidest = std::max(aWidest, theBounds->Max[anIndex] - theBounds->Min[anIndex]);
  }
  return theMaxStepRatio * aWidest;
}

//! Clamp a point to bounds, if any.
template <size_t N>
inline void Clamp(std::array<double, N>& theX, const std::optional<NewtonBoundsN<N>>& theBounds)
{
  if (!theBounds)
  {
    return;
  }

  for (size_t anIndex = 0; anIndex < N; ++anIndex)
  {
    theX[anIndex] = std::clamp(theX[anIndex], theBounds->Min[anIndex], theBounds->Max[anIndex]);
  }
}

//! Solve J*x = -F by Gaussian elimination with row scaling and partial pivoting.
//! @return false if J is singular or solution is not finite
template <size_t N>
inline bool SolveScaled(const double (&theJ)[N][N], const double (&theF)[N], double (&theDelta)[N])
{
  double aJ[N][N];
  double aRight[N];
  for (size_t aRow = 0; aRow < N; ++aRow)
  {
    double aRowScale = 0.0;
    for (size_t aCol = 0; aCol < N; ++aCol)
    {
      aRowScale = std::max(aRowScale, std::abs(theJ[aRow][aCol]));
    }
    if (!(aRowScale > 0.0))
    {
      return false;
    }
    for (size_t aCol = 0; aCol < N; ++aCol)
    {
      aJ[aRow][aCol] = theJ[aRow][aCol] / aRowScale;
    }
    aRight[aRow] = -theF[aRow] / aRowScale;
    if (!std::isfinite(aRight[aRow]))
    {
      return false;
    }
  }

  for (size_t aPivot = 0; aPivot < N; ++aPivot)
  {
    size_t aPivotRow = aPivot;
    for (size_t aRow = aPivot + 1; aRow < N; ++aRow)
    {
      if (std::abs(aJ[aRow][aPivot]) > std::abs(aJ[aPivotRow][aPivot]))
      {
        aPivotRow = aRow;
      }
    }
    if (!(std::abs(aJ[aPivotRow][aPivot]) > THE_NEWTON_PIVOT_TOL))
    {
      return false;
    }
    if (aPivotRow != aPivot)
    {
      for (size_t aCol = aPivot; aCol < N; ++aCol)
      {
        std::swap(aJ[aPivot][aCol], aJ[aPivotRow][aCol]);
      }
      std::swap(aRight[aPivot], aRight[aPivotRow]);
    }
    for (size_t aRow = aPivot + 1; aRow < N; ++aRow)
    {
      const double aFactor = aJ[aRow][aPivot] / aJ[aPivot][aPivot];
      for (size_t aCol = aPivot + 1; aCol < N; ++aCol)
      {
        aJ[aRow][aCol] -= aFactor * aJ[aPivot][aCol];
      }
      aRight[aRow] -= aFactor * aRight[aPivot];
    }
  }

  for (size_t aRow = N; aRow-- > 0;)
  {
    double aValue = aRight[aRow];
    for (size_t aCol = aRow + 1; aCol < N; ++aCol)
    {
      aValue -= aJ[aRow][aCol] * theDelta[aCol];
    }
    theDelta[aRow] = aValue / aJ[aRow][aRow];
    if (!std::isfinite(theDelta[aRow]))
    {
      return false;
    }
  }
  return true;
}

//! Newton iteration of fixed size solvers with an optional step halving line search. X and
//! ResidualNorm of result always belong to one successfully evaluated point.
//! @param[in] theEvaluate gives F and J at a point; returns OK, CallbackError or NumericalError
//! @param[in] theTrial same, for line search and last point, where J is not needed
//! @param[in] theTrialHasJacobian true if theTrial fills J too
template <size_t N, typename Evaluation, typename Trial>
NewtonResultN<N> IterateNewton(const Evaluation&                      theEvaluate,
                               const Trial&                           theTrial,
                               bool                                   theTrialHasJacobian,
                               const std::array<double, N>&           theX0,
                               const std::optional<NewtonBoundsN<N>>& theBounds,
                               const NewtonOptions&                   theOptions)
{
  NewtonResultN<N> aRes;
  aRes.X = theX0;

  if (!IsOptionsValid(theOptions) || !IsBoundsValid(theBounds) || !IsFiniteArray(theX0))
  {
    aRes.Status = MathUtils::Status::InvalidInput;
    return aRes;
  }

  Clamp(aRes.X, theBounds);

  const std::optional<double> aMaxStep = MaxStep(theBounds, theOptions.MaxStepRatio);

  double aF[N];
  double aJ[N][N];
  aRes.NbIterations                    = 1;
  const MathUtils::Status aStartStatus = theEvaluate(aRes.X, aF, aJ);
  if (aStartStatus != MathUtils::Status::OK)
  {
    aRes.Status = aStartStatus;
    return aRes;
  }
  double aNorm      = SafeNormN(aF);
  aRes.ResidualNorm = aNorm;

  for (uint32_t anIter = 0; anIter < theOptions.MaxIterations; ++anIter)
  {
    aRes.NbIterations = anIter + 1;
    if (aNorm <= theOptions.FTolerance)
    {
      aRes.Status = MathUtils::Status::OK;
      return aRes;
    }

    double aStep[N] = {};
    if (!SolveScaled(aJ, aF, aStep) && !LeastNormStep(aJ, aF, aStep))
    {
      aRes.Status = MathUtils::Status::Singular;
      return aRes;
    }

    const double aStepNorm = SafeNormN(aStep);
    if (aMaxStep && aStepNorm > *aMaxStep)
    {
      const double aScale = *aMaxStep / aStepNorm;
      for (double& aComponent : aStep)
      {
        aComponent *= aScale;
      }
    }

    std::array<double, N> aNewX = aRes.X;
    double                aNewF[N];
    double                aNewJ[N][N];
    bool                  isEvaluated = false;
    if (theOptions.EnableLineSearch)
    {
      bool              hasValues = false;
      MathUtils::Status aFailure  = MathUtils::Status::OK;
      for (size_t aLineIter = 0; aLineIter < THE_LINE_SEARCH_MAX && !isEvaluated; ++aLineIter)
      {
        const double          anAlpha = std::ldexp(1.0, -static_cast<int>(aLineIter));
        std::array<double, N> aProjectedStep;
        for (size_t anIndex = 0; anIndex < N; ++anIndex)
        {
          aNewX[anIndex] = aRes.X[anIndex] + anAlpha * aStep[anIndex];
        }
        Clamp(aNewX, theBounds);
        for (size_t anIndex = 0; anIndex < N; ++anIndex)
        {
          aProjectedStep[anIndex] = aNewX[anIndex] - aRes.X[anIndex];
        }
        const long double aDerivative = MeritDirectionalDerivative(aF, aJ, aProjectedStep);
        if (!(aDerivative < 0.0L))
        {
          continue;
        }

        const MathUtils::Status aTrialStatus = theTrial(aNewX, aNewF, aNewJ);
        if (aTrialStatus != MathUtils::Status::OK)
        {
          aFailure = aTrialStatus;
          continue;
        }
        hasValues   = true;
        isEvaluated = IsArmijoAccepted(aNorm, SafeNormN(aNewF), aDerivative);
      }
      if (!isEvaluated)
      {
        aRes.Status = (hasValues || aFailure == MathUtils::Status::OK)
                        ? MathUtils::Status::NonDescentDirection
                        : aFailure;
        return aRes;
      }
    }
    else
    {
      for (size_t anIndex = 0; anIndex < N; ++anIndex)
      {
        aNewX[anIndex] = aRes.X[anIndex] + aStep[anIndex];
      }
      Clamp(aNewX, theBounds);
    }

    const bool isSmallStep = IsStepWithinTolerance(aNewX, aRes.X, theOptions.XTolerance);
    const bool isLast      = isSmallStep || anIter + 1 == theOptions.MaxIterations;
    bool       hasJacobian = theTrialHasJacobian;
    if (!isEvaluated)
    {
      const MathUtils::Status aStatus =
        isLast ? theTrial(aNewX, aNewF, aNewJ) : theEvaluate(aNewX, aNewF, aNewJ);
      if (aStatus != MathUtils::Status::OK)
      {
        aRes.Status = aStatus;
        return aRes;
      }
      hasJacobian = hasJacobian || !isLast;
    }

    aRes.StepNorm     = SafeDistanceN(aNewX, aRes.X);
    aRes.X            = aNewX;
    aNorm             = SafeNormN(aNewF);
    aRes.ResidualNorm = aNorm;
    if (isLast)
    {
      aRes.Status = aNorm <= theOptions.FTolerance ? MathUtils::Status::OK
                    : isSmallStep                  ? MathUtils::Status::NotConverged
                                                   : MathUtils::Status::MaxIterations;
      return aRes;
    }

    if (!hasJacobian)
    {
      const MathUtils::Status aStatus = theEvaluate(aNewX, aNewF, aNewJ);
      if (aStatus != MathUtils::Status::OK)
      {
        aRes.Status = aStatus;
        return aRes;
      }
      aNorm             = SafeNormN(aNewF);
      aRes.ResidualNorm = aNorm;
    }
    for (size_t aRow = 0; aRow < N; ++aRow)
    {
      aF[aRow] = aNewF[aRow];
      for (size_t aCol = 0; aCol < N; ++aCol)
      {
        aJ[aRow][aCol] = aNewJ[aRow][aCol];
      }
    }
  }
  return aRes;
}

} // namespace Utils

} // namespace MathSys

#endif // _MathSys_NewtonTypes_HeaderFile
