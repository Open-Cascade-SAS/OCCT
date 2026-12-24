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

#ifndef _MathOpt_BFGS_HeaderFile
#define _MathOpt_BFGS_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_Deriv.hxx>
#include <MathOpt_Descent.hxx>
#include <MathOpt_Utils.hxx>

#include <NCollection_LinearVector.hxx>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>
#include <type_traits>

namespace MathOpt
{
using MathUtils::Config;
using MathUtils::Status;
using MathUtils::VectorResult;

namespace Utils
{
//! Default curvature coefficient c2 of Wolfe line search.
inline constexpr double THE_BFGS_CURVATURE = 0.9;
} // namespace Utils

//! Configuration of BFGS(), BFGSBounded() and LBFGS().
//! FTolerance bounds gradient norm. After a step within XTolerance this bound is FTolerance +
//! RelativeTolerance * initial gradient norm. StepMin limits only steps which do not satisfy
//! curvature condition. Tolerance is not read.
struct BFGSConfig : Config
{
  //! If set, stops with OK when |f(previous) - f| <= ValueTolerance * max(|f(previous)|, |f|).
  std::optional<double> ValueTolerance;
  //! Curvature coefficient c2 of Wolfe line search; smaller values give a more exact search.
  double CurvatureCoefficient = Utils::THE_BFGS_CURVATURE;
  //! If true, line search also rejects points with a large positive slope (strong Wolfe).
  bool IsStrongCurvature = false;

  //! Default constructor.
  BFGSConfig() = default;

  //! Conversion from common settings.
  explicit BFGSConfig(const Config& theConfig)
      : Config(theConfig)
  {
  }

  //! Constructor with tolerance.
  explicit BFGSConfig(double theTolerance, uint32_t theMaxIter = 100)
      : Config(theTolerance, theMaxIter)
  {
  }
};

namespace Utils
{
//! Detects InitialInverseHessian(X, D).
template <typename Function, typename = void>
struct HasInitialInverseHessian : std::false_type
{
};

template <typename Function>
struct HasInitialInverseHessian<
  Function,
  std::void_t<decltype(std::declval<Function&>().InitialInverseHessian(
    std::declval<const MathUtils_Vector&>(),
    std::declval<MathUtils_Vector&>()))>> : std::true_type
{
};

//! Inverse Hessian approximation of BFGS(), stored as a dense matrix.
class DenseInverseHessian
{
public:
  //! Second argument is history size of LimitedInverseHessian, not used here.
  DenseInverseHessian(size_t theNbVariables, size_t)
      : myMatrix(theNbVariables, theNbVariables, 0.0),
        myProduct(theNbVariables)
  {
  }

  //! Sets matrix to identity.
  void Reset()
  {
    for (size_t i = 0; i < myProduct.Size(); ++i)
    {
      for (size_t j = 0; j < myProduct.Size(); ++j)
      {
        myMatrix.ChangeAt(i, j) = (i == j) ? 1.0 : 0.0;
      }
    }
    myIsInitial   = true;
    myHasDiagonal = false;
  }

  //! Sets initial diagonal; values which are not positive and finite are ignored.
  void SetDiagonal(const MathUtils_Vector& theDiagonal)
  {
    for (size_t i = 0; i < myProduct.Size(); ++i)
    {
      const double aValue = theDiagonal.At(i);
      if (aValue > 0.0 && std::isfinite(aValue))
      {
        myMatrix.ChangeAt(i, i) = aValue;
      }
    }
    myHasDiagonal = true;
  }

  //! True if no curvature has been measured since Reset().
  bool IsInitial() const { return myIsInitial; }

  //! True if matrix differs from identity.
  bool HasModel() const { return !myIsInitial || myHasDiagonal; }

  //! Sets theDirection to -H * theGradient.
  void Direction(const MathUtils_Vector& theGradient, MathUtils_Vector& theDirection)
  {
    for (size_t i = 0; i < myProduct.Size(); ++i)
    {
      double aSum = 0.0;
      for (size_t j = 0; j < myProduct.Size(); ++j)
      {
        aSum += myMatrix.At(i, j) * theGradient.At(j);
      }
      theDirection.ChangeAt(i) = -aSum;
    }
  }

  //! Adds step theS with change theY of gradient; theSY = theS * theY is positive.
  void Update(const MathUtils_Vector& theS, const MathUtils_Vector& theY, double theSY)
  {
    const size_t aN = myProduct.Size();
    if (myIsInitial && !myHasDiagonal)
    {
      // Scale identity by measured curvature.
      const double aScale = theSY / Dot(theY, theY);
      if (std::isfinite(aScale) && aScale > 0.0)
      {
        for (size_t i = 0; i < aN; ++i)
        {
          myMatrix.ChangeAt(i, i) = aScale;
        }
      }
    }
    myIsInitial = false;
    for (size_t i = 0; i < aN; ++i)
    {
      double aSum = 0.0;
      for (size_t j = 0; j < aN; ++j)
      {
        aSum += myMatrix.At(i, j) * theY.At(j);
      }
      myProduct.ChangeAt(i) = aSum;
    }
    // H = H - (Hy*s^T + s*y^T*H)/(s^T*y) + (1 + y^T*H*y/(s^T*y)) * s*s^T/(s^T*y)
    const double aRho    = 1.0 / theSY;
    const double aFactor = 1.0 + aRho * Dot(theY, myProduct);
    for (size_t i = 0; i < aN; ++i)
    {
      for (size_t j = 0; j < aN; ++j)
      {
        myMatrix.ChangeAt(i, j) =
          myMatrix.At(i, j) - aRho * (myProduct.At(i) * theS.At(j) + theS.At(i) * myProduct.At(j))
          + aFactor * aRho * theS.At(i) * theS.At(j);
      }
    }
  }

private:
  MathUtils_Matrix myMatrix;
  MathUtils_Vector myProduct; //!< H * y of update.
  bool             myIsInitial   = true;
  bool             myHasDiagonal = false;
};

//! Inverse Hessian approximation of LBFGS(). Latest pairs of step and gradient change are kept in a
//! ring.
class LimitedInverseHessian
{
public:
  //! Product of arguments must fit into size_t.
  LimitedInverseHessian(size_t theNbVariables, size_t theNbPairs)
      : myNbVariables(theNbVariables),
        myNbPairs(theNbPairs),
        mySteps(theNbVariables * theNbPairs, 0.0),
        myChanges(theNbVariables * theNbPairs, 0.0),
        myRho(theNbPairs, 0.0),
        myAlpha(theNbPairs, 0.0)
  {
  }

  //! Removes all pairs and initial diagonal.
  void Reset()
  {
    myCount = 0;
    myDiagonal.reset();
  }

  //! Sets initial diagonal; values which are not positive and finite are replaced by 1.
  void SetDiagonal(const MathUtils_Vector& theDiagonal)
  {
    myDiagonal = theDiagonal;
    for (size_t i = 0; i < myNbVariables; ++i)
    {
      const double aValue = myDiagonal->At(i);
      if (!(aValue > 0.0) || !std::isfinite(aValue))
      {
        myDiagonal->ChangeAt(i) = 1.0;
      }
    }
  }

  bool IsInitial() const { return myCount == 0; }

  bool HasModel() const { return myCount > 0 || myDiagonal.has_value(); }

  void Direction(const MathUtils_Vector& theGradient, MathUtils_Vector& theDirection)
  {
    theDirection = theGradient;
    for (size_t k = myCount; k-- > 0;)
    {
      const size_t           aPair  = (myHead + k) % myNbPairs;
      const MathUtils_Vector aS     = RowView(mySteps, aPair, myNbVariables);
      const MathUtils_Vector aY     = RowView(myChanges, aPair, myNbVariables);
      const double           aAlpha = myRho.Value(aPair) * Dot(aS, theDirection);
      myAlpha.ChangeValue(aPair)    = aAlpha;
      for (size_t i = 0; i < myNbVariables; ++i)
      {
        theDirection.ChangeAt(i) -= aAlpha * aY.At(i);
      }
    }

    // Initial matrix is myDiagonal, or identity scaled by latest curvature.
    double aGamma = 1.0;
    if (myCount > 0 && !myDiagonal)
    {
      const size_t           aLast = (myHead + myCount - 1) % myNbPairs;
      const MathUtils_Vector aY    = RowView(myChanges, aLast, myNbVariables);
      const double           aYY   = Dot(aY, aY);
      if (aYY > 0.0)
      {
        aGamma = 1.0 / (myRho.Value(aLast) * aYY);
      }
    }
    for (size_t i = 0; i < myNbVariables; ++i)
    {
      theDirection.ChangeAt(i) *= myDiagonal ? myDiagonal->At(i) : aGamma;
    }

    for (size_t k = 0; k < myCount; ++k)
    {
      const size_t           aPair = (myHead + k) % myNbPairs;
      const MathUtils_Vector aS    = RowView(mySteps, aPair, myNbVariables);
      const MathUtils_Vector aY    = RowView(myChanges, aPair, myNbVariables);
      const double           aBeta = myRho.Value(aPair) * Dot(aY, theDirection);
      for (size_t i = 0; i < myNbVariables; ++i)
      {
        theDirection.ChangeAt(i) += (myAlpha.Value(aPair) - aBeta) * aS.At(i);
      }
    }
    for (size_t i = 0; i < myNbVariables; ++i)
    {
      theDirection.ChangeAt(i) = -theDirection.At(i);
    }
  }

  void Update(const MathUtils_Vector& theS, const MathUtils_Vector& theY, double theSY)
  {
    const size_t     aPair   = (myHead + myCount) % myNbPairs;
    MathUtils_Vector aS      = RowView(mySteps, aPair, myNbVariables);
    MathUtils_Vector aY      = RowView(myChanges, aPair, myNbVariables);
    aS                       = theS;
    aY                       = theY;
    myRho.ChangeValue(aPair) = 1.0 / theSY;
    if (myCount < myNbPairs)
    {
      ++myCount;
    }
    else
    {
      myHead = (myHead + 1) % myNbPairs;
    }
  }

private:
  size_t                           myNbVariables;
  size_t                           myNbPairs;
  NCollection_LinearVector<double> mySteps;   //!< Steps s, one row for each pair.
  NCollection_LinearVector<double> myChanges; //!< Changes y of gradient, one row for each pair.
  NCollection_LinearVector<double> myRho;     //!< 1 / (s * y) of each pair.
  NCollection_LinearVector<double> myAlpha;   //!< Work values of recursion.
  std::optional<MathUtils_Vector>  myDiagonal;
  size_t                           myHead  = 0; //!< Row of oldest pair.
  size_t                           myCount = 0; //!< Number of stored pairs.
};

//! Quasi-Newton iterations with an optional box; theNbPairs is history size of LBFGS().
template <typename InverseHessian, typename Function, typename StopHook>
VectorResult MinimizeBFGS(Function&                       theFunc,
                          const MathUtils_Vector&         theStartingPoint,
                          const std::optional<SearchBox>& theBounds,
                          const BFGSConfig&               theConfig,
                          StopHook&                       theHook,
                          size_t                          theNbPairs = 0)
{
  VectorResult aResult;
  const size_t aN = theStartingPoint.Size();

  MathUtils_Vector aX(aN);
  aX = theStartingPoint;
  Restrict(aX, theBounds);

  Objective<Function> anObjective(theFunc, aN);
  MathUtils_Vector    aRawGrad(aN); // gradient of function
  double              aFx    = 0.0;
  const Status        aStart = anObjective.ValueGradient(aX, aFx, aRawGrad);
  if (aStart != Status::OK)
  {
    aResult.Status = aStart;
    return aResult;
  }

  MathUtils_Vector aGrad(aN); // gradient without components blocked by active bounds
  aGrad = aRawGrad;
  ProjectGradientOnBounds(aX, theBounds, aGrad);
  double       aGradNorm         = Norm(aGrad);
  const double anInitialGradNorm = aGradNorm;

  const auto aFinish = [&](Status theStatus, const MathUtils_Vector* theGradient) {
    SetResult(aResult, theStatus, aX, aFx, theGradient);
    return std::move(aResult);
  };

  if (aGradNorm <= theConfig.FTolerance)
  {
    return aFinish(Status::OK, &aGrad);
  }

  InverseHessian anInverse(aN, theNbPairs);
  const auto     aReset = [&]() {
    anInverse.Reset();
    if constexpr (HasInitialInverseHessian<Function>::value)
    {
      // Last evaluation of function must be at aX.
      anObjective.Settle(aX);
      MathUtils_Vector aDiagonal(aN, 1.0);
      if (theFunc.InitialInverseHessian(aX, aDiagonal))
      {
        anInverse.SetDiagonal(aDiagonal);
      }
    }
  };
  aReset();

  MathUtils_Vector aDir(aN);
  MathUtils_Vector aS(aN);
  MathUtils_Vector aY(aN);
  LineSearch       aSearch(aN);

  LineSearchOptions anOptions;
  anOptions.Curvature = theConfig.CurvatureCoefficient;
  anOptions.IsStrong  = theConfig.IsStrongCurvature;
  anOptions.StepMin   = theConfig.StepMin;

  double     aSlope      = 0.0;
  const auto aLineSearch = [&]() {
    const double aMaxStep = StepToBounds(aX, aDir, theBounds, THE_NO_STEP_LIMIT);
    if (!(aMaxStep > 0.0))
    {
      return Status::NotConverged;
    }
    return aSearch.Perform(anObjective, aX, aDir, aFx, aSlope, 1.0, aMaxStep, anOptions, theBounds);
  };

  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    aResult.NbIterations = anIter + 1;

    anInverse.Direction(aGrad, aDir);
    FixActiveVariables(aX, theBounds, aRawGrad, aGrad, aDir);
    ProjectOnBounds(aX, theBounds, aDir);
    aSlope = Dot(aGrad, aDir);
    if (!(aSlope < 0.0) || !std::isfinite(aSlope))
    {
      aReset();
      aSlope = SteepestDescent(aGrad, aDir);
    }
    // Decrease predicted by quadratic model, valid only if a curvature was measured.
    const bool   isModel    = !anInverse.IsInitial();
    const double aDecrement = -0.5 * aSlope;

    Status aSearchStatus = aLineSearch();
    if (aSearchStatus != Status::OK && anInverse.HasModel())
    {
      aReset();
      aSlope                 = SteepestDescent(aGrad, aDir);
      const Status aFallback = aLineSearch();
      aSearchStatus =
        aFallback == Status::OK ? aFallback : FallbackStatus(aSearchStatus, aFallback);
    }
    if (aSearchStatus != Status::OK)
    {
      if (aSearchStatus == Status::NotConverged && isModel && IsBelowRounding(aDecrement, aFx))
      {
        aSearchStatus = Status::OK;
      }
      return aFinish(aSearchStatus, &aGrad);
    }

    const MathUtils_Vector& aXNew    = aSearch.Point();
    double                  aMaxDiff = 0.0;
    for (size_t i = 0; i < aN; ++i)
    {
      aS.ChangeAt(i) = aXNew.At(i) - aX.At(i);
      aMaxDiff       = std::max(aMaxDiff, std::abs(aS.At(i)));
    }
    const double aPreviousValue = aFx;
    // Only stop hook reads length of full step.
    [[maybe_unused]] double aFullStep = 0.0;
    if constexpr (!std::is_same_v<std::decay_t<StopHook>, NoStop>)
    {
      aFullStep = Norm(aDir) * StepToBounds(aX, aDir, theBounds, 1.0);
    }
    aX  = aXNew;
    aFx = aSearch.Value();

    if constexpr (!std::is_same_v<std::decay_t<StopHook>, NoStop>)
    {
      anObjective.Settle(aX);
      const IterationState aState{anIter + 1, aX, aFx, aPreviousValue, Norm(aS), aFullStep};
      if (theHook(aState))
      {
        aGrad = aSearch.Gradient();
        ProjectGradientOnBounds(aX, theBounds, aGrad);
        return aFinish(Status::OK, &aGrad);
      }
    }

    // y is change of gradient before its projection on bounds.
    aY       = aRawGrad;
    aRawGrad = aSearch.Gradient();
    for (size_t i = 0; i < aN; ++i)
    {
      aY.ChangeAt(i) = aRawGrad.At(i) - aY.At(i);
    }
    aGrad = aRawGrad;
    ProjectGradientOnBounds(aX, theBounds, aGrad);
    const double aPreviousGradNorm = aGradNorm;
    aGradNorm                      = Norm(aGrad);

    if (aGradNorm <= theConfig.FTolerance)
    {
      return aFinish(Status::OK, &aGrad);
    }
    if (theConfig.ValueTolerance && IsSameValue(aFx, aPreviousValue, *theConfig.ValueTolerance))
    {
      return aFinish(Status::OK, &aGrad);
    }
    if (isModel && IsStalled(aFx, aPreviousValue, aGradNorm, aPreviousGradNorm, aDecrement))
    {
      return aFinish(Status::OK, &aGrad);
    }
    // Small step: done if gradient is small or value does not decrease.
    if (aMaxDiff <= theConfig.XTolerance)
    {
      const double aGradientTolerance =
        theConfig.FTolerance + theConfig.RelativeTolerance * anInitialGradNorm;
      if (aGradNorm <= aGradientTolerance)
      {
        return aFinish(Status::OK, &aGrad);
      }
      if (!(aFx < aPreviousValue))
      {
        return aFinish(Status::NotConverged, &aGrad);
      }
    }

    // With bounds, gradient change is ignored for variables held at a bound.
    if (theBounds)
    {
      for (size_t i = 0; i < aN; ++i)
      {
        if (aS.At(i) == 0.0 && aGrad.At(i) == 0.0)
        {
          aY.ChangeAt(i) = 0.0;
        }
      }
    }

    // Update keeps H positive definite only for a positive curvature s^T*y.
    const double aSY = Dot(aS, aY);
    if (!(aSY > std::numeric_limits<double>::epsilon() * Norm(aS) * Norm(aY)))
    {
      continue;
    }
    anInverse.Update(aS, aY, aSY);
  }

  return aFinish(Status::MaxIterations, &aGrad);
}

//! Returns true if settings of BFGS() are usable.
inline bool IsValidBFGSConfig(const BFGSConfig& theConfig)
{
  return theConfig.IsValid() && (!theConfig.ValueTolerance || *theConfig.ValueTolerance >= 0.0)
         && theConfig.CurvatureCoefficient > 0.0 && theConfig.CurvatureCoefficient < 1.0;
}
} // namespace Utils

//! BFGS quasi-Newton method with a Wolfe line search. Result holds best accepted point also on
//! failure, except for invalid input and a failed first evaluation.
//!
//! @tparam Function type with:
//!   - Value(const MathUtils_Vector&, double&) for function value
//!   - Gradient(const MathUtils_Vector&, MathUtils_Vector&) for gradient
//!   - optionally Values(const MathUtils_Vector&, double&, MathUtils_Vector&), used instead of two
//!     calls
//! @param theFunc function object with value and gradient
//! @param theStartingPoint initial guess
//! @param theConfig solver configuration
//! @param theHook stop hook, see IterationState
//! @return result containing minimum location and value
//!
//! @code
//!   MathOpt::BFGSConfig aConfig;
//!   aConfig.ValueTolerance = 1.0e-8;
//!   const MathUtils::VectorResult aResult = MathOpt::BFGS(
//!     aFunc, aStart, aConfig, [&](const MathOpt::IterationState&) { return aFunc.IsGood(); });
//! @endcode
template <typename Function, typename StopHook = NoStop>
VectorResult BFGS(Function&               theFunc,
                  const MathUtils_Vector& theStartingPoint,
                  const BFGSConfig&       theConfig = BFGSConfig(),
                  StopHook                theHook   = StopHook())
{
  if (!Utils::IsValidBFGSConfig(theConfig) || !Utils::IsFinite(theStartingPoint))
  {
    VectorResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  return Utils::MinimizeBFGS<Utils::DenseInverseHessian>(theFunc,
                                                         theStartingPoint,
                                                         std::nullopt,
                                                         theConfig,
                                                         theHook);
}

//! BFGS with a gradient from central differences.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method only
//! @param theFunc function object
//! @param theStartingPoint initial guess
//! @param theGradStep step size for numerical gradient, same for all variables
//! @param theConfig solver configuration
//! @return result containing minimum location and value
template <typename Function>
VectorResult BFGSNumerical(Function&               theFunc,
                           const MathUtils_Vector& theStartingPoint,
                           double            theGradStep = MathUtils::THE_FIRST_DERIVATIVE_STEP,
                           const BFGSConfig& theConfig   = BFGSConfig())
{
  if (!std::isfinite(theGradStep) || theGradStep <= 0.0)
  {
    VectorResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  Utils::NumericalGradientFunction<Function> aWrapper(theFunc, theGradStep);
  return BFGS(aWrapper, theStartingPoint, theConfig);
}

//! L-BFGS: as BFGS(), with O(theMemorySize * n) memory.
//!
//! @tparam Function type as for BFGS()
//! @param theFunc function object
//! @param theStartingPoint initial guess
//! @param theMemorySize number of pairs to store
//! @param theConfig solver configuration
//! @param theHook stop hook, see IterationState
//! @return result containing minimum location and value
template <typename Function, typename StopHook = NoStop>
VectorResult LBFGS(Function&               theFunc,
                   const MathUtils_Vector& theStartingPoint,
                   size_t                  theMemorySize = 10,
                   const BFGSConfig&       theConfig     = BFGSConfig(),
                   StopHook                theHook       = StopHook())
{
  const size_t aN = theStartingPoint.Size();
  if (!Utils::IsValidBFGSConfig(theConfig) || !Utils::IsFinite(theStartingPoint)
      || theMemorySize == 0
      || theMemorySize > std::numeric_limits<size_t>::max() / std::max<size_t>(1, aN))
  {
    VectorResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  return Utils::MinimizeBFGS<Utils::LimitedInverseHessian>(theFunc,
                                                           theStartingPoint,
                                                           std::nullopt,
                                                           theConfig,
                                                           theHook,
                                                           theMemorySize);
}

//! BFGS with box constraints theLowerBounds <= x <= theUpperBounds. See BFGS() for parameters.
template <typename Function, typename StopHook = NoStop>
VectorResult BFGSBounded(Function&               theFunc,
                         const MathUtils_Vector& theStartingPoint,
                         const MathUtils_Vector& theLowerBounds,
                         const MathUtils_Vector& theUpperBounds,
                         const BFGSConfig&       theConfig = BFGSConfig(),
                         StopHook                theHook   = StopHook())
{
  if (!Utils::IsValidBFGSConfig(theConfig) || !Utils::IsFinite(theStartingPoint)
      || theLowerBounds.Size() != theStartingPoint.Size()
      || !Utils::IsValidBounds(theLowerBounds, theUpperBounds))
  {
    VectorResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  return Utils::MinimizeBFGS<Utils::DenseInverseHessian>(
    theFunc,
    theStartingPoint,
    Utils::SearchBox{theLowerBounds, theUpperBounds},
    theConfig,
    theHook);
}

} // namespace MathOpt

#endif // _MathOpt_BFGS_HeaderFile
