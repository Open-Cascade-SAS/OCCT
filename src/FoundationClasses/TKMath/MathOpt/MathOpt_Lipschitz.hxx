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

#ifndef _MathOpt_Lipschitz_HeaderFile
#define _MathOpt_Lipschitz_HeaderFile

#include <MathUtils_Deriv.hxx>
#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathOpt_Descent.hxx>
#include <MathOpt_BFGS.hxx>
#include <MathOpt_Newton.hxx>
#include <MathOpt_Powell.hxx>

#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>

namespace MathOpt
{
using MathUtils::Config;

//! Settings of Lipschitz global minimization, see LipschitzSolver.
struct LipschitzConfig
{
  //! Positive Lipschitz constant; a larger value gives a denser mesh.
  double LipschitzConstant = 9.0;

  //! Positive bounds of estimated constant, function units per unit of x.
  double MinLipschitzConstant = 0.01;
  double MaxLipschitzConstant = 1000.0;

  //! Minimal mesh step relative to box size. Must be positive.
  double MeshTolerance = 1.0e-2;

  //! Points closer than SameTolerance * box size in each coordinate are one solution.
  double SameTolerance = 1.0e-7;

  //! All points with values this close to best one are solutions.
  double ValueTolerance = 1.0e-9;

  //! Values closer than max(ValueTolerance, RelativeValueTolerance * |best|) are equal.
  double RelativeValueTolerance = 0.0;

  //! With IsSingleSolution, stop below TargetValue + ValueTolerance.
  std::optional<double> TargetValue;

  //! Highest derivative order local search may use: 0, 1 or 2.
  uint32_t MaxDerivativeOrder = 2;

  //! If false, each sweep corrects constant by an estimate along box diagonal.
  bool IsLipschitzLocked = false;

  //! After a sweep, run local search from best point if it is a mesh point.
  bool IsBestPolished = true;

  //! Keep only one solution instead of all solutions.
  bool IsSingleSolution = false;
};

//! Solutions of Lipschitz global minimization.
struct LipschitzResult
{
  //! InvalidInput for a bad box or settings, NotConverged before first sweep.
  MathUtils::Status Status = MathUtils::Status::NotConverged;

  //! Best function value found; not set if no point was evaluated.
  std::optional<double> Value;

  //! Number of variables of function.
  size_t NbVariables = 0;

  //! Coordinates of all solutions, NbVariables values per solution, in discovery order.
  NCollection_LinearVector<double> Points;

  //! Returns true if last sweep was completed.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Returns number of stored solutions.
  size_t NbSolutions() const { return NbVariables == 0 ? 0 : Points.Size() / NbVariables; }

  //! Returns one coordinate of one solution.
  //! @param[in] theSolution zero-based solution index, less than NbSolutions()
  //! @param[in] theVariable zero-based variable index, less than NbVariables
  double Coordinate(size_t theSolution, size_t theVariable) const
  {
    return Points.Value(theSolution * NbVariables + theVariable);
  }

  //! Copies one solution into a vector of NbVariables elements.
  //! @param[in] theSolution zero-based solution index, less than NbSolutions()
  //! @param[out] thePoint receives coordinates
  void Point(size_t theSolution, MathUtils_Vector& thePoint) const
  {
    for (size_t anIdx = 0; anIdx < NbVariables; ++anIdx)
    {
      thePoint.ChangeAt(anIdx) = Coordinate(theSolution, anIdx);
    }
  }
};

namespace Utils
{

//! Largest finite number, start value of minima and of values not yet computed.
inline constexpr double THE_LIPSCHITZ_HUGE = std::numeric_limits<double>::max();

//! Returns true if point is inside of box or on its boundary.
inline bool IsInsideBox(const MathUtils_Vector& theX,
                        const MathUtils_Vector& theLower,
                        const MathUtils_Vector& theUpper)
{
  for (size_t anIdx = 0; anIdx < theX.Size(); ++anIdx)
  {
    if (!(theX.At(anIdx) >= theLower.At(anIdx) && theX.At(anIdx) <= theUpper.At(anIdx)))
    {
      return false;
    }
  }
  return true;
}

//! Function with a gradient from central differences, one sided on faces of a box.
template <typename Function>
class DifferenceFunction
{
public:
  DifferenceFunction(Function&               theFunction,
                     const MathUtils_Vector& theLower,
                     const MathUtils_Vector& theUpper)
      : myFunction(theFunction),
        myLower(theLower),
        myUpper(theUpper)
  {
  }

  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    return myFunction.Value(theX, theValue);
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    MathUtils_Vector aPoint = theX;
    for (size_t anIdx = 0; anIdx < theX.Size(); ++anIdx)
    {
      // Step is proportional to coordinate and limited by box side, but not below floating-point
      // spacing.
      const double aMagnitude = std::abs(theX.At(anIdx));
      const double aScale =
        std::min(std::max(1.0, aMagnitude), myUpper.At(anIdx) - myLower.At(anIdx));
      const double aStep       = std::max(MathUtils::THE_FIRST_DERIVATIVE_STEP * aScale,
                                    4.0 * std::numeric_limits<double>::epsilon() * aMagnitude);
      const double aFirst      = std::max(myLower.At(anIdx), theX.At(anIdx) - aStep);
      const double aLast       = std::min(myUpper.At(anIdx), theX.At(anIdx) + aStep);
      double       aFirstValue = 0.0;
      double       aLastValue  = 0.0;
      aPoint.ChangeAt(anIdx)   = aFirst;
      if (!myFunction.Value(aPoint, aFirstValue))
      {
        return false;
      }
      aPoint.ChangeAt(anIdx) = aLast;
      if (!myFunction.Value(aPoint, aLastValue))
      {
        return false;
      }
      aPoint.ChangeAt(anIdx) = theX.At(anIdx);
      // A variable without room to move has no slope.
      theGradient.ChangeAt(anIdx) =
        aLast > aFirst ? (aLastValue - aFirstValue) / (aLast - aFirst) : 0.0;
    }
    return true;
  }

private:
  Function&               myFunction; //!< Wrapped function.
  const MathUtils_Vector& myLower;    //!< Lower corner of box.
  const MathUtils_Vector& myUpper;    //!< Upper corner of box.
};

} // namespace Utils

//! Default local search of LipschitzSolver.
//!
//! Tries NewtonBounded(), BFGSBounded() and Powell() in this order inside global box. A replacement
//! needs same call operator: it returns true if theResult is inside box and has value theValue;
//! theStart and theResult may be one object.
struct LipschitzLocalSearch
{
  template <typename Function>
  bool operator()(Function&               theFunc,
                  const MathUtils_Vector& theStart,
                  const MathUtils_Vector& theLower,
                  const MathUtils_Vector& theUpper,
                  uint32_t                theMaxDerivativeOrder,
                  double&                 theValue,
                  MathUtils_Vector&       theResult) const
  {
    // Best point of methods which stopped without convergence.
    struct Candidate
    {
      MathUtils_Vector Point;
      double           Value;
    };

    std::optional<Candidate> aBest;
    std::optional<double>    aStartValue;

    const auto anAccept = [&](const MathUtils::VectorResult& theLocal) {
      if (!theLocal.Solution || !theLocal.Value
          || !Utils::IsInsideBox(*theLocal.Solution, theLower, theUpper))
      {
        return false;
      }
      if (theLocal.IsDone())
      {
        theResult = *theLocal.Solution;
        theValue  = *theLocal.Value;
        return true;
      }
      if (theLocal.Status != MathUtils::Status::NotConverged)
      {
        return false;
      }
      if (!aStartValue)
      {
        double aValue = 0.0;
        aStartValue   = theFunc.Value(theStart, aValue) ? aValue : Precision::Infinite();
      }
      if (*theLocal.Value < (aBest ? aBest->Value : *aStartValue))
      {
        aBest = Candidate{*theLocal.Solution, *theLocal.Value};
      }
      return false;
    };

    if constexpr (Utils::HasGradient<Function>::value && Utils::HasHessian<Function>::value)
    {
      if (theMaxDerivativeOrder >= 2
          && anAccept(NewtonBounded(theFunc, theStart, theLower, theUpper)))
      {
        return true;
      }
    }
    bool isBFGSDone = false;
    if constexpr (Utils::HasGradient<Function>::value)
    {
      if (theMaxDerivativeOrder >= 1)
      {
        isBFGSDone = true;
        if (anAccept(BFGSBounded(theFunc, theStart, theLower, theUpper)))
        {
          return true;
        }
      }
    }
    if (!isBFGSDone)
    {
      Utils::DifferenceFunction<Function> aDifference(theFunc, theLower, theUpper);
      if (anAccept(BFGSBounded(aDifference, theStart, theLower, theUpper)))
      {
        return true;
      }
    }
    if (!aBest)
    {
      if (anAccept(Powell(theFunc, theStart)))
      {
        return true;
      }
      Utils::BoundedFunction<Function> aRestricted(theFunc, theLower, theUpper);
      MathUtils::VectorResult          aLocal = Powell(aRestricted, theStart);
      if (aLocal.Solution)
      {
        aRestricted.Restrict(*aLocal.Solution);
      }
      if (anAccept(aLocal))
      {
        return true;
      }
    }
    if (!aBest)
    {
      return false;
    }
    theResult = aBest->Point;
    theValue  = aBest->Value;
    return true;
  }
};

//! Deterministic global minimization of a Lipschitz continuous function on a box, method of Yu.
//! Evtushenko. Solutions are points within LipschitzConfig::ValueTolerance of best value known when
//! they were found.
//!
//! Constructor takes global box, which limits local search. Perform() may be called for several
//! boxes; solutions are accumulated until Reset(). Repeated points are not removed above max(200, 2
//! * 3^N) solutions. Function must outlive solver.
//!
//! Function is any type with
//! @code
//! bool Value(const MathUtils_Vector& theX, double& theValue);
//! // optional, used by local search
//! bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient);
//! bool Hessian(const MathUtils_Vector& theX, MathUtils_Matrix& theHessian);
//! @endcode
//! Vectors are zero-based. A mesh point where function fails is never a solution.
//!
//! Sample:
//! @code
//! MathOpt::LipschitzConfig aConfig;
//! aConfig.ValueTolerance = 1.0e-10;
//! MathOpt::LipschitzSolver aSolver(aFunc, aLower, anUpper, aConfig);
//! const MathOpt::LipschitzResult& aResult = aSolver.Perform(aLower, anUpper);
//! for (size_t i = 0; aResult.IsDone() && i < aResult.NbSolutions(); ++i)
//! {
//!   const double aU = aResult.Coordinate(i, 0);
//! }
//! @endcode
template <typename Function, typename LocalSearch = LipschitzLocalSearch>
class LipschitzSolver
{
public:
  //! Stores global box and runs local search from its lower, middle and upper points.
  //! @param[in] theFunc function to minimize, referenced by solver
  //! @param[in] theLower lower corner of global box
  //! @param[in] theUpper upper corner of global box
  //! @param[in] theConfig settings
  //! @param[in] theLocalSearch local search, see LipschitzLocalSearch
  LipschitzSolver(Function&               theFunc,
                  const MathUtils_Vector& theLower,
                  const MathUtils_Vector& theUpper,
                  const LipschitzConfig&  theConfig      = LipschitzConfig(),
                  LocalSearch             theLocalSearch = LocalSearch())
      : myFunc(theFunc),
        mySearch(std::move(theLocalSearch)),
        myConfig(theConfig),
        myNbVars(theLower.Size()),
        myGlobalLower(theLower),
        myGlobalUpper(theUpper),
        myLower(theLower),
        myUpper(theUpper),
        myPoint(std::max<size_t>(1, theLower.Size())),
        myLocalPoint(std::max<size_t>(1, theLower.Size())),
        myStep(std::max<size_t>(1, theLower.Size())),
        myMaxStep(std::max<size_t>(1, theLower.Size())),
        myConstant(theConfig.LipschitzConstant)
  {
    myResult.NbVariables = myNbVars;
    myIsValid            = myNbVars > 0 && theUpper.Size() == myNbVars && Utils::IsFinite(theLower)
                && Utils::IsFinite(theUpper);
    if (!myIsValid || !isValidConfig(myConfig))
    {
      myResult.Status = MathUtils::Status::InvalidInput;
      return;
    }
    // Solutions are compared one by one only up to this number, because cost is quadratic.
    size_t aNbNeighbors = 1;
    for (size_t anIdx = 0; anIdx < myNbVars && anIdx < 20; ++anIdx)
    {
      aNbNeighbors *= 3;
    }
    myMaxNbCompared = std::max<size_t>(2 * aNbNeighbors, 200);
    myResult.Points.Reserve(32 * myNbVars);
    addInitialSolutions();
  }

  //! Replaces settings; solutions and best value are kept. Estimated constant is kept only while
  //! LipschitzConfig::LipschitzConstant is unchanged.
  void SetConfig(const LipschitzConfig& theConfig)
  {
    if (theConfig.LipschitzConstant != myConfig.LipschitzConstant)
    {
      myConstant = theConfig.LipschitzConstant;
    }
    myConfig = theConfig;
  }

  //! Returns current settings.
  const LipschitzConfig& Config() const { return myConfig; }

  //! Forgets all results and repeats initial local searches.
  void Reset()
  {
    myResult.Points.Clear();
    myResult.Value.reset();
    myConstant      = myConfig.LipschitzConstant;
    myResult.Status = myIsValid ? MathUtils::Status::NotConverged : MathUtils::Status::InvalidInput;
    if (myIsValid && isValidConfig(myConfig))
    {
      myLower = myGlobalLower;
      myUpper = myGlobalUpper;
      addInitialSolutions();
    }
  }

  //! Sweeps a box and adds its solutions to result; status is InvalidInput if a side is too short.
  const LipschitzResult& Perform(const MathUtils_Vector& theLower, const MathUtils_Vector& theUpper)
  {
    myResult.Status = MathUtils::Status::InvalidInput;
    if (!myIsValid || !isValidConfig(myConfig) || theLower.Size() != myNbVars
        || theUpper.Size() != myNbVars || !Utils::IsFinite(theLower) || !Utils::IsFinite(theUpper))
    {
      return myResult;
    }
    myLower = theLower;
    myUpper = theUpper;

    bool   hasEmptySide = false;
    double aMinLength   = Utils::THE_LIPSCHITZ_HUGE;
    double aMaxLength   = -Utils::THE_LIPSCHITZ_HUGE;
    for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
    {
      const double aLength = myUpper.At(anIdx) - myLower.At(anIdx);
      // A side must be longer than a few floating-point spacings at its ends.
      const double aMagnitude = std::max(std::abs(myLower.At(anIdx)), std::abs(myUpper.At(anIdx)));
      hasEmptySide =
        hasEmptySide || !(aLength > 4.0 * std::numeric_limits<double>::epsilon() * aMagnitude);
      aMinLength = std::min(aMinLength, aLength);
      aMaxLength = std::max(aMaxLength, aLength);
      // At least three steps on each side.
      myMaxStep.ChangeAt(anIdx) = aLength / 3.0;
      myStep.ChangeAt(anIdx)    = 0.0;
    }
    if (hasEmptySide)
    {
      return myResult;
    }

    if (!myConfig.IsLipschitzLocked)
    {
      estimateConstant();
    }

    myBorderDistance = aMinLength * myConfig.MeshTolerance;
    myMinStep        = aMaxLength * myConfig.MeshTolerance;
    // Half of a mesh step must change coordinates, otherwise sweep does not advance.
    for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
    {
      if (myLower.At(anIdx) + myMinStep * 0.5 == myLower.At(anIdx)
          || myUpper.At(anIdx) + myMinStep * 0.5 == myUpper.At(anIdx))
      {
        return myResult;
      }
    }

    // Estimates above this threshold start a local search.
    if (myConfig.IsSingleSolution)
    {
      myThreshold = 0.0;
    }
    else if (myConstant > 1.0)
    {
      myThreshold = -aMaxLength * myConfig.MeshTolerance / 4.0;
    }
    else
    {
      myThreshold = -aMaxLength * myConfig.MeshTolerance * myConstant / 4.0;
    }

    myResult.Status = MathUtils::Status::OK;
    if (!isTargetReached())
    {
      myLastStep = 0.0;
      sweep(myNbVars - 1);
      polishBest();
    }
    return myResult;
  }

  //! Returns accumulated result.
  const LipschitzResult& Result() const { return myResult; }

  //! Moves result out; Reset() is required before further use.
  LipschitzResult TakeResult() { return std::move(myResult); }

private:
  //! Checks that settings can be used.
  static bool isValidConfig(const LipschitzConfig& theConfig)
  {
    return std::isfinite(theConfig.LipschitzConstant) && theConfig.LipschitzConstant > 0.0
           && std::isfinite(theConfig.MeshTolerance) && theConfig.MeshTolerance > 0.0
           && std::isfinite(theConfig.SameTolerance) && std::isfinite(theConfig.ValueTolerance)
           && theConfig.RelativeValueTolerance >= 0.0 && theConfig.MinLipschitzConstant > 0.0
           && theConfig.MinLipschitzConstant <= theConfig.MaxLipschitzConstant
           && std::isfinite(theConfig.MaxLipschitzConstant);
  }

  //! Returns true if single requested solution has reached target value.
  bool isTargetReached() const
  {
    return myConfig.IsSingleSolution && myConfig.TargetValue && myResult.Value
           && *myResult.Value - *myConfig.TargetValue < myConfig.ValueTolerance;
  }

  //! Runs local search from a point.
  bool localSearch(const MathUtils_Vector& theStart, double& theValue, MathUtils_Vector& theResult)
  {
    return mySearch(myFunc,
                    theStart,
                    myGlobalLower,
                    myGlobalUpper,
                    myConfig.MaxDerivativeOrder,
                    theValue,
                    theResult);
  }

  //! Adds local minima from three points of box and global middle point.
  void addInitialSolutions()
  {
    // Middle point is used if all local searches fail.
    for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
    {
      const double aSum       = myGlobalLower.At(anIdx) + myGlobalUpper.At(anIdx);
      myPoint.ChangeAt(anIdx) = aSum * 0.5;
    }
    double aValue = Precision::Infinite();
    if (myFunc.Value(myPoint, aValue))
    {
      addCandidate(myPoint, aValue);
    }

    for (uint32_t aCorner = 0; aCorner < 3; ++aCorner)
    {
      for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
      {
        const double aLength    = myUpper.At(anIdx) - myLower.At(anIdx);
        const double aShift     = aLength * static_cast<double>(aCorner) * 0.5;
        myPoint.ChangeAt(anIdx) = myLower.At(anIdx) + aShift;
      }
      // Local search is allowed to receive one object as start and result.
      if (localSearch(myPoint, aValue, myPoint))
      {
        addCandidate(myPoint, aValue);
      }
    }
  }

  //! Estimates Lipschitz constant from differences along box diagonal.
  void estimateConstant()
  {
    // Sampled slope is below true one, so constant is corrected only outside of these ratios.
    constexpr uint32_t THE_NB_POINTS = 13;
    constexpr double   THE_MIN_RATIO = 0.1;
    constexpr double   THE_MAX_RATIO = 100.0;

    MathUtils_Vector& aStepVec = myLocalPoint;
    for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
    {
      aStepVec.ChangeAt(anIdx) = myUpper.At(anIdx) - myLower.At(anIdx);
    }
    const double aStep = aStepVec.Norm() / THE_NB_POINTS;
    aStepVec *= 1.0 / THE_NB_POINTS;

    // Differences are taken between neighboring points at which function can be evaluated.
    double                aCurrent = 0.0;
    std::optional<double> aPrevDiag;
    if (myFunc.Value(myLower, aCurrent) && std::isfinite(aCurrent))
    {
      aPrevDiag = aCurrent;
    }
    std::optional<double> aPrevProj     = aPrevDiag;
    double                aConstant     = 0.0;
    bool                  hasDifference = false;
    const auto            aCompare      = [&](std::optional<double>& thePrevious) {
      if (!myFunc.Value(myPoint, aCurrent) || !std::isfinite(aCurrent))
      {
        thePrevious.reset();
        return;
      }
      if (thePrevious)
      {
        aConstant     = std::max(std::abs(aCurrent - *thePrevious), aConstant);
        hasDifference = true;
      }
      thePrevious = aCurrent;
    };
    for (uint32_t i = 1; i <= THE_NB_POINTS; ++i)
    {
      for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
      {
        const double aShift     = aStepVec.At(anIdx) * static_cast<double>(i);
        myPoint.ChangeAt(anIdx) = myLower.At(anIdx) + aShift;
      }
      aCompare(aPrevDiag);

      // For one variable, projected point is lower corner and difference is zero.
      if (myNbVars > 1)
      {
        myPoint.ChangeAt(0) = myLower.At(0);
        aCompare(aPrevProj);
      }
    }

    myConstant = myConfig.LipschitzConstant;
    if (!hasDifference)
    {
      return;
    }
    aConstant *= std::sqrt(static_cast<double>(myNbVars)) / aStep;
    if (aConstant < myConstant * THE_MIN_RATIO)
    {
      myConstant = std::max(aConstant * THE_MIN_RATIO, myConfig.MinLipschitzConstant);
    }
    else if (aConstant > myConstant * THE_MAX_RATIO)
    {
      myConstant = std::min(myConstant * THE_MAX_RATIO, myConfig.MaxLipschitzConstant);
    }
  }

  //! Returns distance from mesh point to nearest face of box.
  double distanceToBorder() const
  {
    double aDist = Utils::THE_LIPSCHITZ_HUGE;
    for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
    {
      const double aDist1 = std::abs(myPoint.At(anIdx) - myLower.At(anIdx));
      const double aDist2 = std::abs(myPoint.At(anIdx) - myUpper.At(anIdx));
      aDist               = std::min(aDist, std::min(aDist1, aDist2));
    }
    return aDist;
  }

  //! Sweeps coordinate theDim and lower ones; myStep is step allowed per coordinate.
  void sweep(size_t theDim)
  {
    std::optional<double> aValue; // at previous mesh point
    bool                  isReached = false;
    for (myPoint.ChangeAt(theDim) = myLower.At(theDim) + myBorderDistance; !isReached;
         myPoint.ChangeAt(theDim) += myStep.At(theDim))
    {
      if (myPoint.At(theDim) > myUpper.At(theDim))
      {
        myPoint.ChangeAt(theDim) = myUpper.At(theDim);
        isReached                = true;
      }

      if (isTargetReached())
      {
        return;
      }

      if (theDim == 0)
      {
        sweepPoint(aValue);
        if (isTargetReached())
        {
          return;
        }
      }
      else
      {
        myStep.ChangeAt(theDim) = Utils::THE_LIPSCHITZ_HUGE / 2.0;
        sweep(theDim - 1);
        for (size_t anIdx = 0; anIdx < theDim; ++anIdx)
        {
          myStep.ChangeAt(anIdx) = 0.0;
        }
      }

      if (theDim + 1 < myNbVars)
      {
        const double anAllowed = std::max(myStep.At(theDim), myMinStep);
        if (myStep.At(theDim + 1) > anAllowed)
        {
          myStep.ChangeAt(theDim + 1) = std::min(anAllowed, myMaxStep.At(theDim + 1));
        }
      }
    }
  }

  //! Processes one mesh point of first coordinate.
  //! @param[in,out] theValue value at previous point, replaced by value at this point if function
  //!   does not fail
  void sweepPoint(std::optional<double>& theValue)
  {
    const std::optional<double> aPrevious   = theValue;
    double                      aCurrent    = 0.0;
    const bool                  isEvaluated = myFunc.Value(myPoint, aCurrent);
    if (isEvaluated)
    {
      theValue = aCurrent;
    }
    // If no value is known yet, there is no local search and step is largest.
    const double aValue     = theValue.value_or(Utils::THE_LIPSCHITZ_HUGE);
    const double aPrevValue = aPrevious.value_or(Utils::THE_LIPSCHITZ_HUGE);

    const double aBest = myResult.Value.value_or(Precision::Infinite());
    // Possible improvement of best value on last step, Evtushenko estimate.
    const double anEstimate1 = aBest - (aValue - myConstant * myLastStep);
    // Shubert / Piyavsky estimate.
    const double anEstimate2 = aBest - (aValue + aPrevValue - myConstant * myLastStep) * 0.5;

    bool   isLocal     = false;
    double aLocalValue = 0.0;
    if (std::min(anEstimate1, anEstimate2) > myThreshold)
    {
      // Evaluate Piyavsky middle point of last step.
      const double aSaved = myPoint.At(0);
      double aParam = (2 * aSaved - myStep.At(0)) * 0.5 + (aPrevValue - aValue) * 0.5 / myConstant;
      if (!aPrevious)
      {
        aParam = aSaved - myStep.At(0) * 0.5;
      }
      // Middle point can be outside of last step if constant is too small.
      myPoint.ChangeAt(0) =
        std::max(std::max(aSaved - myStep.At(0), myLower.At(0)), std::min(aSaved, aParam));
      double     aMidValue = 0.0;
      const bool isMidLower =
        myFunc.Value(myPoint, aMidValue) && aMidValue < aValue && aMidValue < aPrevValue;
      myPoint.ChangeAt(0) = aSaved;

      if (isMidLower || distanceToBorder() < myBorderDistance)
      {
        isLocal = localSearch(myPoint, aLocalValue, myLocalPoint);
      }
    }

    if (isLocal && aLocalValue < aValue)
    {
      addCandidate(myLocalPoint, aLocalValue);
    }
    else if (isEvaluated)
    {
      addCandidate(myPoint, aValue, true);
    }

    const double aNewBest = myResult.Value.value_or(Precision::Infinite());
    double aStep = std::min(myMinStep + std::abs(aNewBest - aValue) / myConstant, myMaxStep.At(0));
    // A value which is not a number must not stop sweep.
    if (!(aStep > 0.0))
    {
      aStep = myMinStep;
    }
    myStep.ChangeAt(0) = aStep;
    myLastStep         = aStep;
  }

  //! True if point is already stored; always false from myMaxNbCompared solutions on.
  bool isStored(const MathUtils_Vector& thePoint) const
  {
    const size_t aNbSolutions = myResult.NbSolutions();
    if (aNbSolutions >= myMaxNbCompared)
    {
      return false;
    }
    const double* aStored = myResult.Points.Data();
    for (size_t aSol = 0; aSol < aNbSolutions; ++aSol, aStored += myNbVars)
    {
      size_t anIdx = 0;
      for (; anIdx < myNbVars; ++anIdx)
      {
        const double aTol = (myUpper.At(anIdx) - myLower.At(anIdx)) * myConfig.SameTolerance;
        if (std::abs(thePoint.At(anIdx) - aStored[anIdx]) > aTol)
        {
          break;
        }
      }
      if (anIdx == myNbVars)
      {
        return true;
      }
    }
    return false;
  }

  //! Appends coordinates of a point to solutions.
  void appendPoint(const MathUtils_Vector& thePoint)
  {
    for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
    {
      myResult.Points.Append(thePoint.At(anIdx));
    }
  }

  //! Local search from best mesh point; a lower value replaces solutions.
  void polishBest()
  {
    if (!myConfig.IsBestPolished || !myIsBestMeshPoint || myResult.NbSolutions() == 0)
    {
      return;
    }
    for (size_t anIdx = 0; anIdx < myNbVars; ++anIdx)
    {
      myPoint.ChangeAt(anIdx) = myResult.Coordinate(0, anIdx);
    }
    double aValue = 0.0;
    if (localSearch(myPoint, aValue, myLocalPoint) && aValue < *myResult.Value)
    {
      addCandidate(myLocalPoint, aValue);
    }
  }

  //! Updates best value and solutions with a candidate point.
  void addCandidate(const MathUtils_Vector& thePoint, double theValue, bool theIsMeshPoint = false)
  {
    if (!std::isfinite(theValue))
    {
      return;
    }
    if (!myResult.Value)
    {
      myResult.Value = theValue;
      myResult.Points.Clear();
      appendPoint(thePoint);
      myIsBestMeshPoint = theIsMeshPoint;
      return;
    }
    double&      aBestValue = *myResult.Value;
    const double aTolerance =
      std::max(myConfig.ValueTolerance, myConfig.RelativeValueTolerance * std::abs(aBestValue));
    if (std::abs(theValue - aBestValue) < aTolerance && !myConfig.IsSingleSolution)
    {
      if (!isStored(thePoint))
      {
        aBestValue = std::min(aBestValue, theValue);
        appendPoint(thePoint);
      }
    }

    // A new best value outside of tolerance replaces all solutions.
    const double aDecrease = aBestValue - theValue;
    if (aDecrease > aTolerance || (aDecrease > 0.0 && myConfig.IsSingleSolution))
    {
      aBestValue = theValue;
      myResult.Points.Clear();
      appendPoint(thePoint);
      myIsBestMeshPoint = theIsMeshPoint;
    }
  }

private:
  Function&        myFunc;                   //!< Minimized function.
  LocalSearch      mySearch;                 //!< Local search started from mesh points.
  LipschitzConfig  myConfig;                 //!< Copy of configuration.
  size_t           myNbVars;                 //!< Number of variables.
  MathUtils_Vector myGlobalLower;            //!< Lower corner of box of local search.
  MathUtils_Vector myGlobalUpper;            //!< Upper corner of box of local search.
  MathUtils_Vector myLower;                  //!< Lower corner of swept box.
  MathUtils_Vector myUpper;                  //!< Upper corner of swept box.
  MathUtils_Vector myPoint;                  //!< Current mesh point.
  MathUtils_Vector myLocalPoint;             //!< Result of local search.
  MathUtils_Vector myStep;                   //!< Current step of each coordinate.
  MathUtils_Vector myMaxStep;                //!< Largest step of each coordinate.
  double           myConstant;               //!< Lipschitz constant in use.
  double           myBorderDistance = 0.0;   //!< Offset of first mesh point from box.
  double           myMinStep        = 0.0;   //!< Smallest mesh step.
  double           myThreshold      = 0.0;   //!< Smallest estimate which starts a local search.
  double           myLastStep       = 0.0;   //!< Last step of first coordinate.
  size_t           myMaxNbCompared  = 0;     //!< Largest number of solutions compared one by one.
  bool             myIsValid        = false; //!< True if global box is usable.
  bool myIsBestMeshPoint = false; //!< True if best value was found on mesh, not by local search.
  LipschitzResult myResult;       //!< Accumulated solutions.
};

//! Finds all global minima on one box, see LipschitzSolver.
template <typename Function>
LipschitzResult Lipschitz(Function&               theFunc,
                          const MathUtils_Vector& theLower,
                          const MathUtils_Vector& theUpper,
                          const LipschitzConfig&  theConfig = LipschitzConfig())
{
  LipschitzSolver<Function> aSolver(theFunc, theLower, theUpper, theConfig);
  aSolver.Perform(theLower, theUpper);
  return aSolver.TakeResult();
}

} // namespace MathOpt

#endif // _MathOpt_Lipschitz_HeaderFile
