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

#ifndef _MathOpt_Newton_HeaderFile
#define _MathOpt_Newton_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathLin_Jacobi.hxx>
#include <MathUtils_Core.hxx>
#include <MathUtils_Deriv.hxx>
#include <MathOpt_Descent.hxx>
#include <MathOpt_Utils.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_LocalArray.hxx>
#include <Standard_Macro.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <limits>
#include <type_traits>
#include <utility>

namespace MathOpt
{
using MathUtils::Config;
using MathUtils::Status;
using MathUtils::VectorResult;

//! How a Hessian with eigenvalues below floor is changed.
enum class NonConvexHessian : uint8_t
{
  //! Each eigenvalue is replaced by max(|lambda|, floor).
  MirrorEigenvalues,
  //! All eigenvalues get same shift; use it to follow a branch of stationary points.
  ShiftEigenvalues
};

//! Configuration for Newton minimization with Hessian.
//! RelativeTolerance bounds gradient reduction relative to its initial norm.
//! FTolerance accepts an absolute gradient only together with a step below XTolerance.
//! An exactly zero (projected) starting gradient is accepted at once. Tolerance and StepMin are
//! not read.
struct NewtonConfig : Config
{
  //! Eigenvalue floor of scaled Hessian, see Utils::NewtonStep.
  double Regularization = 1.0e-8;
  //! Eigenvalue floor in units of Hessian; larger of both floors is used.
  double CurvatureFloor = 0.0;
  //! Step for a Hessian which is not convex.
  NonConvexHessian NonConvex = NonConvexHessian::MirrorEigenvalues;
  //! If false, every full step is accepted, even if value grows.
  bool UseLineSearch = true;
  //! If true, search continues from saddle points and maxima; if false, they are accepted.
  bool LeaveSaddlePoints = true;

  //! Default constructor.
  NewtonConfig() = default;

  //! Constructor with tolerance.
  explicit NewtonConfig(double theTolerance, uint32_t theMaxIter = 100)
      : Config(theTolerance, theMaxIter)
  {
  }
};

//! Result of Newton() and NewtonBounded().
struct NewtonResult : VectorResult
{
  bool IsConvex = true; //!< false if any Hessian met during solve was not convex
};

namespace Utils
{
//! Up to this number of variables Newton() stores its flags on stack.
inline constexpr int THE_NB_LOCAL_VARIABLES = 32;

//! Computes Newton direction d from H * d = -g for a symmetric H. Variables are scaled inside, so
//! result does not depend on units. H with eigenvalues below floor is changed as NonConvexHessian
//! tells, so d is always a descent direction. There are no allocations while H is convex.
class NewtonStep
{
public:
  Standard_EXPORT explicit NewtonStep(
    size_t           theNbVariables,
    NonConvexHessian theNonConvex = NonConvexHessian::MirrorEigenvalues);

  //! Computes Newton direction of variables which are not fixed.
  //! @param[in] theHessian Hessian of function
  //! @param[in] theGradient gradient, zero for fixed variables
  //! @param[in] theIsFixed variables which do not move
  //! @param[out] theDirection direction d
  //! @param[out] theIsConvex false if H is not convex with respect to floor
  //! @return false if no direction can be computed
  Standard_EXPORT bool Perform(const MathUtils_Matrix&         theHessian,
                               const MathUtils_Vector&         theGradient,
                               const NCollection_Array1<bool>& theIsFixed,
                               double                          theRegularization,
                               double                          theCurvatureFloor,
                               MathUtils_Vector&               theDirection,
                               bool&                           theIsConvex);

  //! Second-order test of a stationary point.
  //! @return false if Hessian of free variables is positive definite with a margin, true if Eigen()
  //!   holds directions to examine
  Standard_EXPORT bool HasFlatOrNegativeCurvature(const MathUtils_Matrix&         theHessian,
                                                  const NCollection_Array1<bool>& theIsFixed);

  //! Eigen decomposition of matrix of last test, divided by Scale().
  const MathUtils::EigenResult& Eigen() const { return myEigen; }

  //! Largest entry of Hessian of last test.
  double Scale() const { return myScale; }

private:
  //! Largest absolute value of entries of free variables.
  Standard_EXPORT double largestFreeEntry(const MathUtils_Matrix&         theHessian,
                                          const NCollection_Array1<bool>& theIsFixed) const;

  //! Symmetric part of Hessian over theScale, identity for fixed variables.
  Standard_EXPORT void fillScaled(const MathUtils_Matrix&         theHessian,
                                  const NCollection_Array1<bool>& theIsFixed,
                                  double                          theScale);

  //! Scales rows and columns by powers of two (no rounding); myUnit receives factors.
  //! Rows within rounding of matrix are kept, so that noise is not amplified.
  Standard_EXPORT void balance();

  //! Converts direction from balanced units to units of variables.
  //! @return false if a component is not finite
  Standard_EXPORT bool restoreUnits(MathUtils_Vector& theDirection) const;

  //! Cholesky factorization of shifted scaled matrix; false if not positive definite.
  Standard_EXPORT bool factorize(double theShift, double theFloor);

  //! Solves L * L^T * x = right-hand side.
  Standard_EXPORT void substitute(MathUtils_Vector& theX) const;

private:
  MathUtils_Matrix       myScaled;
  MathUtils_Matrix       myFactor;
  MathUtils_Vector       myRight;
  MathUtils_Vector       myUnit;    //!< Unit of each variable, see balance().
  MathUtils_Vector       myRowUnit; //!< Factors of one pass of balance().
  MathUtils::EigenResult myEigen;
  NonConvexHessian       myNonConvex; //!< Step for a Hessian which is not convex.
  double                 myScale = 0.0;
};

//! True if a relative change of theX by sqrt(machine epsilon) can produce such a gradient.
Standard_EXPORT bool IsGradientBelowResolution(const MathUtils_Vector&         theGradient,
                                               const MathUtils_Matrix&         theHessian,
                                               const NCollection_Array1<bool>& theIsFixed,
                                               const MathUtils_Vector&         theX);

//! Bounds of iterations and variables fixed on them.
struct NewtonBox
{
  const std::optional<SearchBox>& Bounds;  //!< bounds of iterations, if any
  const NCollection_Array1<bool>& IsFixed; //!< true for a variable which does not move
};

//==================================================================================================

//! Searches a lower value along directions of negative or vanishing curvature.
//! @param[in] theObjective function
//! @param[in] thePoint start point
//! @param[in] theValue value at thePoint
//! @param[in] theStep holds eigen decomposition of Hessian at thePoint
//! @param[in] theBox bounds and fixed variables
//! @param[in] theToLeave if false, only theHasNegative is set
//! @param[in] theIsFlatExamined true if directions of vanishing curvature were already searched
//! @param[out] theHasNegative true if a curvature is negative
//! @param[in,out] theTrial work vector
//! @param[out] theBest lower point, if one is found
//! @return lowest value found, theValue if there is none
template <typename Function>
double FindLowerPoint(Objective<Function>&    theObjective,
                      const MathUtils_Vector& thePoint,
                      const double            theValue,
                      NewtonStep&             theStep,
                      const NewtonBox&        theBox,
                      const bool              theToLeave,
                      const bool              theIsFlatExamined,
                      bool&                   theHasNegative,
                      MathUtils_Vector&       theTrial,
                      MathUtils_Vector&       theBest)
{
  const size_t aN    = thePoint.Size();
  double       aSize = 1.0;
  for (size_t i = 0; i < aN; ++i)
  {
    aSize = std::max(aSize, std::abs(thePoint.At(i)));
  }
  const double aNoise  = RoundingNoise(theValue);
  double       aLowest = theValue;
  for (size_t k = 0; k < aN; ++k)
  {
    const double aLambda    = theStep.Eigen().EigenValues->At(k);
    const bool   isNegative = aLambda < -THE_SQRT_EPSILON;
    theHasNegative          = theHasNegative || isNegative;
    // Vanishing curvature is examined once, with a few step lengths.
    if (!theToLeave || aLambda > THE_SQRT_EPSILON || (!isNegative && theIsFlatExamined))
    {
      continue;
    }
    // Negative curvature gives a decrease at any small length, so length is halved down to
    // rounding. A flat direction is tried at three lengths only.
    const double aFirstLength = (isNegative ? 1.0 : 0.1) * aSize;
    const double aFactor      = isNegative ? 0.5 : 0.1;
    const double aLastLength  = (isNegative ? THE_SQRT_EPSILON : 1.0e-3) * aSize;
    for (double aLength = aFirstLength; aLength >= aLastLength && !(aLowest < theValue);
         aLength *= aFactor)
    {
      for (const double aSign : {1.0, -1.0})
      {
        for (size_t i = 0; i < aN; ++i)
        {
          double aCoordinate =
            theBox.IsFixed.At(i)
              ? thePoint.At(i)
              : thePoint.At(i) + aSign * aLength * theStep.Eigen().EigenVectors->At(i, k);
          if (theBox.Bounds)
          {
            aCoordinate = std::max(theBox.Bounds->Lower.At(i),
                                   std::min(theBox.Bounds->Upper.At(i), aCoordinate));
          }
          theTrial.ChangeAt(i) = aCoordinate;
        }
        double aTrialValue = 0.0;
        if (theObjective.Value(theTrial, aTrialValue) != Status::OK)
        {
          continue;
        }
        // Decrease must be at least half of that predicted by negative curvature.
        const double aRequired =
          isNegative ? 0.25 * aLambda * theStep.Scale() * aLength * aLength : 0.0;
        if (aTrialValue < aLowest && aTrialValue - theValue < std::min(aRequired, -aNoise))
        {
          aLowest = aTrialValue;
          theBest = theTrial;
        }
      }
    }
    if (aLowest < theValue)
    {
      break;
    }
  }
  return aLowest;
}

//==================================================================================================

//! A point of Newton iterations with its value and projected gradient.
struct NewtonPoint
{
  explicit NewtonPoint(size_t theNbVariables)
      : X(theNbVariables),
        Gradient(theNbVariables)
  {
  }

  MathUtils_Vector X;
  MathUtils_Vector Gradient;
  double           Value        = 0.0;
  double           GradientNorm = 0.0;
};

//==================================================================================================

//! Newton iterations with optional box constraints.
template <typename Function, typename StopHook>
NewtonResult MinimizeNewton(Function&                       theFunc,
                            const MathUtils_Vector&         theStartingPoint,
                            const std::optional<SearchBox>& theBounds,
                            const NewtonConfig&             theConfig,
                            StopHook&                       theHook)
{
  NewtonResult aResult;
  const size_t aN = theStartingPoint.Size();

  MathUtils_Vector aX(aN);
  aX = theStartingPoint;
  Restrict(aX, theBounds);

  Objective<Function> anObjective(theFunc, aN);
  MathUtils_Vector    aGrad(aN);
  MathUtils_Matrix    aHessian(aN, aN);
  double              aFx = 0.0;

  // True if function computes Hessian only together with value and gradient.
  static constexpr bool isHessianJoint =
    HasValuesHessian<Function>::value && !HasHessian<Function>::value;

  // Updates aGrad at aX; also aFx if theWithValue is set, and aHessian if Values() is called.
  const auto aDerivatives = [&](bool theWithValue) {
    if constexpr (HasValuesHessian<Function>::value)
    {
      if (theWithValue || isHessianJoint)
      {
        double aValue = 0.0;
        anObjective.Remember(aX);
        if (!theFunc.Values(aX, aValue, aGrad, aHessian))
        {
          return Status::CallbackError;
        }
        if (theWithValue)
        {
          aFx = aValue;
        }
        return std::isfinite(aValue) && IsFinite(aGrad) && IsFinite(aHessian)
                 ? Status::OK
                 : Status::NumericalError;
      }
      return anObjective.Gradient(aX, aGrad);
    }
    else
    {
      return theWithValue ? anObjective.ValueGradient(aX, aFx, aGrad)
                          : anObjective.Gradient(aX, aGrad);
    }
  };

  const Status aStart = aDerivatives(true);
  if (aStart != Status::OK)
  {
    aResult.Status = aStart;
    return aResult;
  }
  MathUtils_Vector aRawGrad(aN);
  // Variables at a bound with a gradient pointing out of box are fixed there.
  NCollection_LocalArray<bool, Utils::THE_NB_LOCAL_VARIABLES> aFixedFlags(aN);
  NCollection_Array1<bool>                                    anIsFixed(aFixedFlags, aN);
  const auto                                                  aProject = [&]() {
    aRawGrad = aGrad;
    ProjectGradientOnBounds(aX, theBounds, aGrad);
    for (size_t i = 0; i < aN; ++i)
    {
      anIsFixed.ChangeAt(i) = aGrad.At(i) == 0.0 && aRawGrad.At(i) != 0.0;
    }
  };
  aProject();
  // True while aHessian is Hessian at aX.
  bool hasHessian = HasValuesHessian<Function>::value;

  double anInitialGradNorm = Norm(aGrad);
  double aGradNorm         = anInitialGradNorm;

  const auto aFinish = [&](Status theStatus, bool theWithGradient) {
    SetResult(aResult, theStatus, aX, aFx, theWithGradient ? &aGrad : nullptr);
    return std::move(aResult);
  };

  if (!std::isfinite(anInitialGradNorm))
  {
    return aFinish(Status::NumericalError, true);
  }
  MathUtils_Vector  aDir(aN);
  MathUtils_Vector  aPrevious(aN);
  NewtonStep        aStep(aN, theConfig.NonConvex);
  LineSearch        aSearch(aN);
  LineSearchOptions anOptions;

  const auto aUpdateHessian = [&]() {
    if (hasHessian)
    {
      return Status::OK;
    }
    Status aStatus = Status::OK;
    if constexpr (isHessianJoint)
    {
      aStatus = aDerivatives(false);
      if (aStatus == Status::OK)
      {
        aProject();
      }
    }
    else
    {
      anObjective.Remember(aX);
      aStatus = HessianStatus(theFunc, aX, aHessian);
    }
    hasHessian = aStatus == Status::OK;
    return aStatus;
  };

  // A stationary point is accepted only if no lower value is found along directions of negative or
  // vanishing curvature. Otherwise iterations continue from lower point.
  MathUtils_Vector aTrial(aN);
  MathUtils_Vector aBest(aN);
  // Accepted point, restored if a move from it is rejected.
  NewtonPoint aSaved(aN);
  const auto  aSave = [&]() {
    aSaved.X            = aX;
    aSaved.Gradient     = aGrad;
    aSaved.Value        = aFx;
    aSaved.GradientNorm = aGradNorm;
  };
  const auto aRestore = [&]() {
    aX        = aSaved.X;
    aGrad     = aSaved.Gradient;
    aFx       = aSaved.Value;
    aGradNorm = aSaved.GradientNorm;
  };
  bool       hasNegative    = false;
  bool       isFlatExamined = false;
  const auto aLeaveSaddle   = [&](Status& theStatus) {
    theStatus   = aUpdateHessian();
    hasNegative = false;
    if (theStatus != Status::OK || !aStep.HasFlatOrNegativeCurvature(aHessian, anIsFixed))
    {
      return false;
    }
    const double aLowest = FindLowerPoint(anObjective,
                                          aX,
                                          aFx,
                                          aStep,
                                            {theBounds, anIsFixed},
                                          theConfig.LeaveSaddlePoints,
                                          isFlatExamined,
                                          hasNegative,
                                          aTrial,
                                          aBest);
    isFlatExamined       = true;
    if (!(aLowest < aFx))
    {
      return false;
    }
    aResult.IsConvex = aResult.IsConvex && !hasNegative;
    // Old point is restored if derivatives at new one cannot be computed.
    aSave();
    aX         = aBest;
    theStatus  = aDerivatives(true);
    hasHessian = HasValuesHessian<Function>::value && theStatus == Status::OK;
    if (theStatus != Status::OK)
    {
      aRestore();
      return false;
    }
    aProject();
    aGradNorm = Norm(aGrad);
    return true;
  };

  // True if a further decrease of value would be below rounding level.
  const auto isAtPrecision = [&](double theDecrement, bool theIsConvex) {
    return (theIsConvex && IsBelowRounding(theDecrement, aFx))
           || (!hasNegative && aUpdateHessian() == Status::OK
               && IsGradientBelowResolution(aGrad, aHessian, anIsFixed, aX));
  };

  if (aGradNorm == 0.0)
  {
    Status aStatus = Status::OK;
    if (!aLeaveSaddle(aStatus))
    {
      return aFinish(aStatus, true);
    }
    // Relative gradient test refers to point where descent starts.
    anInitialGradNorm = aGradNorm;
  }

  double     aSlope      = 0.0;
  const auto aLineSearch = [&]() {
    const double aMaxStep = StepToBounds(aX, aDir, theBounds, 1.0);
    if (!(aMaxStep > 0.0))
    {
      return Status::NotConverged;
    }
    return aSearch
      .Perform(anObjective, aX, aDir, aFx, aSlope, aMaxStep, aMaxStep, anOptions, theBounds);
  };

  // Makes one more full step if it is shorter than half of theLastStep. Step is kept if gradient
  // decreases and value does not grow. aHessian must be Hessian at aX.
  const auto aPolish = [&](const double theLastStep) {
    // Relative rise of value treated as rounding; a sum of squared differences loses many units of
    // its last place.
    constexpr double THE_POLISH_VALUE_NOISE = 256.0 * MathUtils::THE_EPSILON;
    bool             isConvex               = true;
    if (!aStep.Perform(aHessian,
                       aGrad,
                       anIsFixed,
                       theConfig.Regularization,
                       theConfig.CurvatureFloor,
                       aDir,
                       isConvex)
        || !isConvex)
    {
      return;
    }
    ProjectOnBounds(aX, theBounds, aDir);
    bool   isBelowRounding = true;
    double aNextStep       = 0.0;
    for (size_t i = 0; i < aN; ++i)
    {
      const double aMove = std::abs(aDir.At(i));
      aNextStep          = std::max(aNextStep, aMove);
      isBelowRounding =
        isBelowRounding && aMove <= MathUtils::THE_EPSILON * std::max(1.0, std::abs(aX.At(i)));
    }
    if (isBelowRounding || aNextStep >= 0.5 * theLastStep)
    {
      return;
    }
    aSave();
    aPrevious = aX;
    PointAlong(aPrevious, aDir, 1.0, theBounds, aX);
    hasHessian      = false;
    bool isImproved = aDerivatives(true) == Status::OK;
    if (isImproved)
    {
      aProject();
      aGradNorm  = Norm(aGrad);
      isImproved = aGradNorm < aSaved.GradientNorm
                   && aFx - aSaved.Value <= THE_POLISH_VALUE_NOISE * std::abs(aSaved.Value);
    }
    if (!isImproved)
    {
      aRestore();
    }
  };

  for (uint32_t anIter = 0; anIter < theConfig.MaxIterations; ++anIter)
  {
    aResult.NbIterations = anIter + 1;

    const Status aHessianStatus = aUpdateHessian();
    if (aHessianStatus != Status::OK)
    {
      return aFinish(aHessianStatus, !isHessianJoint);
    }

    bool isConvex = true;
    if (!aStep.Perform(aHessian,
                       aGrad,
                       anIsFixed,
                       theConfig.Regularization,
                       theConfig.CurvatureFloor,
                       aDir,
                       isConvex))
    {
      return aFinish(Status::NumericalError, true);
    }
    aResult.IsConvex = aResult.IsConvex && isConvex;
    // With ShiftEigenvalues and without LeaveSaddlePoints, stop tests treat Hessian as convex,
    // because shifted system is positive definite.
    isConvex = isConvex
               || (theConfig.NonConvex == NonConvexHessian::ShiftEigenvalues
                   && !theConfig.LeaveSaddlePoints);
    ProjectOnBounds(aX, theBounds, aDir);
    aSlope = Dot(aGrad, aDir);
    if (!(aSlope < 0.0))
    {
      aSlope = SteepestDescent(aGrad, aDir);
    }
    const double aDecrement = -0.5 * aSlope;

    aPrevious                   = aX;
    const double aPreviousValue = aFx;
    if (theConfig.UseLineSearch)
    {
      Status aSearchStatus = aLineSearch();
      if (aSearchStatus != Status::OK)
      {
        aSlope                 = SteepestDescent(aGrad, aDir);
        const Status aFallback = aLineSearch();
        aSearchStatus =
          aFallback == Status::OK ? aFallback : FallbackStatus(aSearchStatus, aFallback);
      }
      if (aSearchStatus == Status::NotConverged)
      {
        Status aStatus = Status::OK;
        if (aLeaveSaddle(aStatus))
        {
          continue;
        }
        if (aStatus != Status::OK)
        {
          return aFinish(aStatus, true);
        }
        if (!isAtPrecision(aDecrement, isConvex))
        {
          return aFinish(aSearchStatus, true);
        }
        // Changes of value are below rounding, so continue with gradient only.
        if (aGradNorm > 0.0 && aUpdateHessian() == Status::OK)
        {
          aPolish(THE_SQRT_EPSILON * std::max(1.0, Norm(aX)));
        }
        return aFinish(Status::OK, true);
      }
      if (aSearchStatus != Status::OK)
      {
        return aFinish(aSearchStatus, true);
      }
      aX         = aSearch.Point();
      aFx        = aSearch.Value();
      hasHessian = false;
    }
    else
    {
      PointAlong(aPrevious, aDir, 1.0, theBounds, aX);
      const Status aStatus = anObjective.Value(aX, aFx);
      if (aStatus != Status::OK)
      {
        aX  = aPrevious;
        aFx = aPreviousValue;
        return aFinish(aStatus, true);
      }
      hasHessian = false;
    }

    double aMaxDiff = 0.0;
    for (size_t i = 0; i < aN; ++i)
    {
      aMaxDiff = std::max(aMaxDiff, std::abs(aX.At(i) - aPrevious.At(i)));
    }

    if constexpr (!std::is_same_v<std::decay_t<StopHook>, NoStop>)
    {
      anObjective.Settle(aX);
      // Direction is that of accepted step, also after steepest descent fallback.
      const double         aFullStep = Norm(aDir) * StepToBounds(aPrevious, aDir, theBounds, 1.0);
      const IterationState aState{anIter + 1,
                                  aX,
                                  aFx,
                                  aPreviousValue,
                                  Distance(aX, aPrevious),
                                  aFullStep};
      if (theHook(aState))
      {
        if (!theConfig.LeaveSaddlePoints)
        {
          return aFinish(Status::OK, false);
        }
        Status aStatus = aDerivatives(false);
        hasHessian     = isHessianJoint && aStatus == Status::OK;
        if (aStatus == Status::OK)
        {
          aProject();
          aGradNorm = Norm(aGrad);
          if (aLeaveSaddle(aStatus))
          {
            continue;
          }
        }
        return aFinish(aStatus, aStatus == Status::OK);
      }
    }

    const double aPreviousGradNorm = aGradNorm;
    const Status aStatus           = aDerivatives(false);
    hasHessian                     = isHessianJoint && aStatus == Status::OK;
    if (aStatus != Status::OK)
    {
      return aFinish(aStatus, false);
    }
    aProject();
    aGradNorm = Norm(aGrad);
    if (!std::isfinite(aGradNorm))
    {
      return aFinish(Status::NumericalError, true);
    }

    const bool isConverged =
      aGradNorm <= theConfig.RelativeTolerance * anInitialGradNorm
      || (aMaxDiff <= theConfig.XTolerance && aGradNorm <= theConfig.FTolerance)
      || (isConvex && IsStalled(aFx, aPreviousValue, aGradNorm, aPreviousGradNorm, aDecrement));
    if (isConverged || aMaxDiff <= theConfig.XTolerance)
    {
      Status aSaddleStatus = Status::OK;
      if (aLeaveSaddle(aSaddleStatus))
      {
        continue;
      }
      if (aSaddleStatus != Status::OK)
      {
        return aFinish(aSaddleStatus, true);
      }
      const Status aFinal =
        isConverged || isAtPrecision(aDecrement, isConvex) ? Status::OK : Status::NotConverged;
      // Stop tests do not limit error of point; one more step brings it to rounding level.
      if (aFinal == Status::OK && aGradNorm > 0.0 && aUpdateHessian() == Status::OK)
      {
        aPolish(std::max(aMaxDiff, THE_SQRT_EPSILON * std::max(1.0, Norm(aX))));
      }
      return aFinish(aFinal, true);
    }
  }

  return aFinish(Status::MaxIterations, true);
}

//! Returns true if settings of Newton() are usable.
inline bool IsValidNewtonConfig(const NewtonConfig& theConfig)
{
  return theConfig.IsValid() && std::isfinite(theConfig.Regularization)
         && theConfig.Regularization > 0.0 && std::isfinite(theConfig.CurvatureFloor)
         && theConfig.CurvatureFloor >= 0.0;
}
} // namespace Utils

//! Newton minimization with a Hessian. With UseLineSearch, result holds best accepted point also on
//! failure, except for invalid input and a failed first evaluation.
//!
//! @tparam Function type with:
//!   - Value(const MathUtils_Vector&, double&) for function value
//!   - Gradient(const MathUtils_Vector&, MathUtils_Vector&) for gradient
//!   - Hessian(const MathUtils_Vector&, MathUtils_Matrix&) for Hessian
//!   - optionally Values(x, value, gradient, Hessian), used instead of three calls
//! @param theFunc function object with value, gradient, and Hessian
//! @param theStartingPoint initial guess
//! @param theConfig solver configuration
//! @param theHook stop hook, see IterationState
//! @return result containing minimum location and value
template <typename Function, typename StopHook = NoStop>
NewtonResult Newton(Function&               theFunc,
                    const MathUtils_Vector& theStartingPoint,
                    const NewtonConfig&     theConfig = NewtonConfig(),
                    StopHook                theHook   = StopHook())
{
  if (!Utils::IsValidNewtonConfig(theConfig) || !Utils::IsFinite(theStartingPoint))
  {
    NewtonResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  return Utils::MinimizeNewton(theFunc, theStartingPoint, std::nullopt, theConfig, theHook);
}

//! Newton minimization with a Hessian from finite differences.
//!
//! @tparam Function type with:
//!   - Value(const MathUtils_Vector&, double&) for function value
//!   - Gradient(const MathUtils_Vector&, MathUtils_Vector&) for gradient
//! @param theFunc function object
//! @param theStartingPoint initial guess
//! @param theHessStep step size for numerical Hessian, relative to max(1, |x|)
//! @param theConfig solver configuration
//! @return result containing minimum location and value
template <typename Function>
NewtonResult NewtonNumericalHessian(Function&               theFunc,
                                    const MathUtils_Vector& theStartingPoint,
                                    double theHessStep = MathUtils::THE_SECOND_DERIVATIVE_STEP,
                                    const NewtonConfig& theConfig = NewtonConfig())
{
  if (!std::isfinite(theHessStep) || theHessStep <= 0.0)
  {
    NewtonResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  // Wrapper that adds numerical Hessian
  class FuncWithHessian
  {
  public:
    FuncWithHessian(Function& theF, double theStep)
        : myFunc(theF),
          myStep(theStep)
    {
    }

    bool Value(const MathUtils_Vector& theX, double& theF) { return myFunc.Value(theX, theF); }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
    {
      return myFunc.Gradient(theX, theGrad);
    }

    bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHess)
    {
      MathUtils_Vector aXMod = theX;
      return MathUtils::NumericalHessian(myFunc, aXMod, theHess, myStep);
    }

  private:
    Function& myFunc;
    double    myStep;
  };

  FuncWithHessian aWrapper(theFunc, theHessStep);
  return Newton(aWrapper, theStartingPoint, theConfig);
}

//! Newton minimization with gradient and Hessian from finite differences.
//!
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method only
//! @param theFunc function object
//! @param theStartingPoint initial guess
//! @param theGradStep step size for numerical gradient
//! @param theHessStep step size for numerical Hessian, relative to max(1, |x|)
//! @param theConfig solver configuration
//! @return result containing minimum location and value
template <typename Function>
NewtonResult NewtonNumerical(Function&               theFunc,
                             const MathUtils_Vector& theStartingPoint,
                             double theGradStep            = MathUtils::THE_FIRST_DERIVATIVE_STEP,
                             double theHessStep            = MathUtils::THE_SECOND_DERIVATIVE_STEP,
                             const NewtonConfig& theConfig = NewtonConfig())
{
  if (!std::isfinite(theGradStep) || theGradStep <= 0.0 || !std::isfinite(theHessStep)
      || theHessStep <= 0.0)
  {
    NewtonResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  // Wrapper that adds numerical gradient and Hessian
  class FuncWithDerivatives : public Utils::NumericalGradientFunction<Function>
  {
  public:
    FuncWithDerivatives(Function& theF, double theGStep, double theHStep)
        : Utils::NumericalGradientFunction<Function>(theF, theGStep),
          myFunc(theF),
          myHessStep(theHStep)
    {
    }

    bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHess)
    {
      MathUtils_Vector aXMod = theX;
      return MathUtils::NumericalHessian(myFunc, aXMod, theHess, myHessStep);
    }

  private:
    Function& myFunc;
    double    myHessStep;
  };

  FuncWithDerivatives aWrapper(theFunc, theGradStep, theHessStep);
  return Newton(aWrapper, theStartingPoint, theConfig);
}

//! Newton() with box constraints theLowerBounds <= x <= theUpperBounds.
template <typename Function, typename StopHook = NoStop>
NewtonResult NewtonBounded(Function&               theFunc,
                           const MathUtils_Vector& theStartingPoint,
                           const MathUtils_Vector& theLowerBounds,
                           const MathUtils_Vector& theUpperBounds,
                           const NewtonConfig&     theConfig = NewtonConfig(),
                           StopHook                theHook   = StopHook())
{
  if (!Utils::IsValidNewtonConfig(theConfig) || !Utils::IsFinite(theStartingPoint)
      || theLowerBounds.Size() != theStartingPoint.Size()
      || !Utils::IsValidBounds(theLowerBounds, theUpperBounds))
  {
    NewtonResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  return Utils::MinimizeNewton(theFunc,
                               theStartingPoint,
                               Utils::SearchBox{theLowerBounds, theUpperBounds},
                               theConfig,
                               theHook);
}

} // namespace MathOpt

#endif // _MathOpt_Newton_HeaderFile
