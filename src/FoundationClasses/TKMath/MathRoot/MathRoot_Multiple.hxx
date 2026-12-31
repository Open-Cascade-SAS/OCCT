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

#ifndef _MathRoot_Multiple_HeaderFile
#define _MathRoot_Multiple_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathRoot_Brent.hxx>
#include <MathRoot_Utils.hxx>
#include <MathUtils_Vector.hxx>

#include <NCollection_LinearVector.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>

//! @file MathRoot_Multiple.hxx
//! @brief Algorithms for finding all roots of a function in a given range.
//!
//! These algorithms sample the function to find sign changes, then refine
//! each root using Brent's method. They can find multiple roots in a single call.

namespace MathRoot
{

//! Result for multiple root finding.
//! Contains all found roots sorted in ascending order.
struct MultipleResult
{
  MathUtils::Status                Status = MathUtils::Status::NotConverged; //!< Computation status
  uint32_t                         NbIterations = 0; //!< Total iterations across all roots
  NCollection_LinearVector<double> Roots;            //!< Found roots (sorted)
  NCollection_LinearVector<double> Values;           //!< Function values at roots
  bool IsAllNull = false; //!< True if all samples are zero within null tolerance

  //! Returns true if computation succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }

  //! Returns the number of roots found.
  size_t NbRoots() const { return Roots.Size(); }

  //! Access root by index (0-based).
  double operator[](size_t theIndex) const { return Roots.Value(theIndex); }
};

//! Configuration for multiple root finding.
struct MultipleConfig
{
  //! Range is divided into max(2 * NbSamples, 20) sampling steps.
  size_t   NbSamples     = 100;
  double   XTolerance    = 1e-10; //!< Tolerance on X for convergence
  double   FTolerance    = 1e-10; //!< Largest |f| at a root, added to rounding error of f
  double   NullTolerance = 1e-12; //!< Tolerance to consider function as null
  uint32_t MaxIterations = 100;   //!< Max iterations per root refinement
  double   Offset        = 0.0;   //!< Find roots of f(x) - Offset = 0
  //! Smallest XTolerance and distance of two roots, relative to |lower| + |upper|. Use a smaller
  //! value for a short range far from zero.
  double RelativeXTolerance = 1.0e-10;
};

namespace Utils
{

//! Newton steps allowed to polish a root already isolated by Brent's method.
inline constexpr uint32_t THE_MAX_NEWTON_POLISH_ITERATIONS = 6;

//! True if a range and configuration can be sampled; equal bounds and zero XTolerance are allowed.
inline bool IsValidMultipleInput(double theLower, double theUpper, const MultipleConfig& theConfig)
{
  // Sum is not finite if any of its terms is not finite.
  return std::isfinite(theLower) && std::isfinite(theUpper) && theLower <= theUpper
         && theConfig.NbSamples >= 2 && theConfig.MaxIterations > 0 && theConfig.XTolerance >= 0.0
         && theConfig.FTolerance >= 0.0 && theConfig.NullTolerance >= 0.0
         && theConfig.RelativeXTolerance >= 0.0
         && std::isfinite(theConfig.XTolerance + theConfig.FTolerance + theConfig.NullTolerance
                          + theConfig.RelativeXTolerance + theConfig.Offset);
}

//! Number of uniform sampling steps for requested number of samples, at least 20.
inline size_t NbSamplingSteps(size_t theNbSamples)
{
  return std::max<size_t>(2 * theNbSamples, 20);
}

//! Return true if every sample is within theTolerance of zero.
inline bool IsNullSampled(const MathUtils_Vector& theValues, double theTolerance)
{
  for (size_t anIndex = 0; anIndex < theValues.Size(); ++anIndex)
  {
    if (std::abs(theValues.At(anIndex)) > theTolerance)
    {
      return false;
    }
  }
  return true;
}

//! Smallest tolerance on x and smallest distance of two roots for magnitude of bounds.
inline double MinXTolerance(double theLower, double theUpper, const MultipleConfig& theConfig)
{
  return std::max(theConfig.RelativeXTolerance, std::numeric_limits<double>::epsilon())
         * (std::abs(theLower) + std::abs(theUpper));
}

//! Detects a member bool Derivative(double, double&).
template <typename Function, typename = void>
struct HasDerivative : std::false_type
{
};

template <typename Function>
struct HasDerivative<
  Function,
  std::void_t<decltype(std::declval<Function&>().Derivative(0.0, std::declval<double&>()))>>
    : std::true_type
{
};

//! Detects a member bool Values(double, double&, double&).
template <typename Function, typename = void>
struct HasValues : std::false_type
{
};

template <typename Function>
struct HasValues<
  Function,
  std::void_t<decltype(std::declval<Function&>()
                         .Values(0.0, std::declval<double&>(), std::declval<double&>()))>>
    : std::true_type
{
};

//! Exposes derivative of a function as Value(), so that its zeros can be searched. Uses
//! Derivative() if function has one and Values() otherwise.
//! @tparam Function type with Values(double theX, double& theF, double& theDF) method
template <typename Function>
struct MultipleDerivativeValueWrapper
{
  Function&         Func;
  MathUtils::Status Status = MathUtils::Status::OK;

  bool Value(double theX, double& theY)
  {
    bool isDone = false;
    if constexpr (HasDerivative<Function>::value)
    {
      isDone = Func.Derivative(theX, theY);
    }
    else
    {
      double aF = 0.0;
      isDone    = Func.Values(theX, aF, theY);
    }
    if (!isDone)
    {
      Status = MathUtils::Status::CallbackError;
    }
    else if (!std::isfinite(theY))
    {
      Status = MathUtils::Status::NumericalError;
    }
    return Status == MathUtils::Status::OK;
  }
};

//! Evaluate the function value shifted by the requested offset.
//! @tparam Function type with Value(double theX, double& theF) method
//! @return OK, CallbackError, or NumericalError
template <typename Function>
MathUtils::Status EvaluateShiftedValue(Function& theFunc,
                                       double    theX,
                                       double    theOffset,
                                       double&   theValue)
{
  const MathUtils::Status aStatus = Evaluate(theFunc, theX, theValue);
  if (aStatus != MathUtils::Status::OK)
  {
    return aStatus;
  }
  theValue -= theOffset;
  return std::isfinite(theValue) ? MathUtils::Status::OK : MathUtils::Status::NumericalError;
}

//! Evaluates value, shifted by requested offset, and derivative.
//! @tparam Function type with Values(double theX, double& theF, double& theDF) method
//! @return OK, CallbackError, or NumericalError
template <typename Function>
MathUtils::Status EvaluateShiftedValues(Function& theFunc,
                                        double    theX,
                                        double    theOffset,
                                        double&   theValue,
                                        double&   theDerivative)
{
  const MathUtils::Status aStatus = Evaluate(theFunc, theX, theValue, theDerivative);
  if (aStatus != MathUtils::Status::OK)
  {
    return aStatus;
  }
  theValue -= theOffset;
  return std::isfinite(theValue) ? MathUtils::Status::OK : MathUtils::Status::NumericalError;
}

//! Evaluates f(x) - theOffset at all sample points.
//! @param[in] theParameter returns sample point of an index of theValues
//! @param[out] theValues values at samples, already of size of sampling
//! @return OK, CallbackError, or NumericalError
template <typename Function, typename Parameter>
MathUtils::Status SampleFunction(Function&         theFunc,
                                 const Parameter&  theParameter,
                                 double            theOffset,
                                 MathUtils_Vector& theValues)
{
  for (size_t anIndex = 0; anIndex < theValues.Size(); ++anIndex)
  {
    double                  aValue = 0.0;
    const MathUtils::Status aStatus =
      EvaluateShiftedValue(theFunc, theParameter(anIndex), theOffset, aValue);
    theValues.ChangeAt(anIndex) = aValue;
    if (aStatus != MathUtils::Status::OK)
    {
      return aStatus;
    }
  }
  return MathUtils::Status::OK;
}

//! Appends a root unless one is stored within theTolerance, evaluating function there.
//! @tparam Function type with Value(double theX, double& theF) method
template <typename Function>
MathUtils::Status AppendEvaluatedRoot(Function&       theFunc,
                                      double          theRoot,
                                      double          theTolerance,
                                      MultipleResult& theResult)
{
  for (size_t anIndex = 0; anIndex < theResult.Roots.Size(); ++anIndex)
  {
    if (std::abs(theRoot - theResult.Roots.Value(anIndex)) <= theTolerance)
    {
      return MathUtils::Status::OK;
    }
  }
  double                  aValue  = 0.0;
  const MathUtils::Status aStatus = Evaluate(theFunc, theRoot, aValue);
  if (aStatus != MathUtils::Status::OK)
  {
    return aStatus;
  }
  theResult.Roots.Append(theRoot);
  theResult.Values.Append(aValue);
  return MathUtils::Status::OK;
}

//! Sorts roots together with their values.
inline void SortRoots(MultipleResult& theResult)
{
  for (size_t i = 1; i < theResult.Roots.Size(); ++i)
  {
    for (size_t j = i; j > 0 && theResult.Roots.Value(j - 1) > theResult.Roots.Value(j); --j)
    {
      std::swap(theResult.Roots.ChangeValue(j - 1), theResult.Roots.ChangeValue(j));
      std::swap(theResult.Values.ChangeValue(j - 1), theResult.Values.ChangeValue(j));
    }
  }
}

//! Decides which points are roots of f(x) - theOffset.
//!
//! A root has |f| within FTolerance plus rounding error of f, or lies in a change of sign narrowed
//! to tolerance on x. Roots are merged if they are closer than this tolerance or if f between them
//! does not exceed its rounding error. If merged roots have a sample between them, f vanishes on a
//! range and both its ends are kept.
//!
//! Rounding error of f is estimated from deviation of its values at neighbouring arguments from a
//! straight line.
//! @tparam Function type with Value(double theX, double& theF) method
template <typename Function>
class MultipleAcceptance
{
public:
  //! @param theSamples values of f - theOffset at samples
  //! @param theXTolerance roots closer than this are one root
  MultipleAcceptance(Function&               theFunc,
                     const MultipleConfig&   theConfig,
                     const MathUtils_Vector& theSamples,
                     double                  theLower,
                     double                  theUpper,
                     double                  theXTolerance)
      : myFunc(theFunc),
        myLower(theLower),
        myUpper(theUpper),
        myOffset(theConfig.Offset),
        myFTolerance(theConfig.FTolerance),
        myXTolerance(theXTolerance),
        myStep(noiseStep(theLower, theUpper, theXTolerance))
  {
    double aMaxSample = 0.0;
    for (size_t anIndex = 0; anIndex < theSamples.Size(); ++anIndex)
    {
      aMaxSample = std::max(aMaxSample, std::abs(theSamples.At(anIndex)));
    }
    // A value above this limit is not a rounding error.
    myScreen =
      std::max(myFTolerance, std::sqrt(std::numeric_limits<double>::epsilon()) * aMaxSample);
  }

  //! True if a value of this size can still be zero within its error.
  bool IsSmall(double theSize) const { return theSize <= myScreen; }

  //! Returns true if theValue at theX is zero within FTolerance or rounding error of f.
  bool IsZero(double theX, double theValue) const
  {
    const double aSize = std::abs(theValue);
    return aSize <= myFTolerance || IsRounding(theX, aSize);
  }

  //! Returns true if a value of size theSize at theX is zero within its rounding error.
  bool IsRounding(double theX, double theSize) const
  {
    // Without a known rounding error only an exact zero is accepted.
    return theSize <= myScreen && theSize <= roundingError(theX).value_or(0.0);
  }

  //! Merges roots which are not separate from their neighbours; theResult must be sorted.
  //! @param theParameter returns sample point of an index of theSamples
  template <typename Parameter>
  MathUtils::Status Merge(const MathUtils_Vector& theSamples,
                          const Parameter&        theParameter,
                          MultipleResult&         theResult) const
  {
    const size_t aNbRoots = theResult.Roots.Size();
    if (aNbRoots < 2)
    {
      return MathUtils::Status::OK;
    }

    size_t     aNbKept = 0;
    size_t     aSample = 0;
    const auto aKeep   = [&](size_t theIndex) {
      theResult.Roots.ChangeValue(aNbKept)  = theResult.Roots.Value(theIndex);
      theResult.Values.ChangeValue(aNbKept) = theResult.Values.Value(theIndex);
      ++aNbKept;
    };

    for (size_t aFirst = 0; aFirst < aNbRoots;)
    {
      size_t aLast         = aFirst;
      size_t aBest         = aFirst;
      bool   isOverASample = false;
      for (; aLast + 1 < aNbRoots; ++aLast)
      {
        const double aLeft  = theResult.Roots.Value(aLast);
        const double aRight = theResult.Roots.Value(aLast + 1);
        // Largest value met between two roots.
        double aBarrier  = 0.0;
        bool   hasSample = false;
        while (aSample < theSamples.Size() && theParameter(aSample) <= aLeft)
        {
          ++aSample;
        }
        for (size_t i = aSample; i < theSamples.Size() && theParameter(i) < aRight; ++i)
        {
          aBarrier  = std::max(aBarrier, std::abs(theSamples.At(i)));
          hasSample = true;
        }
        if (aRight - aLeft > myXTolerance)
        {
          const double aMiddle = 0.5 * aLeft + 0.5 * aRight;
          if (!hasSample)
          {
            double                  aValue = 0.0;
            const MathUtils::Status aStatus =
              EvaluateShiftedValue(myFunc, aMiddle, myOffset, aValue);
            if (aStatus != MathUtils::Status::OK)
            {
              return aStatus;
            }
            aBarrier = std::abs(aValue);
          }
          if (!IsRounding(aMiddle, aBarrier))
          {
            break;
          }
        }
        isOverASample = isOverASample || hasSample;
        if (std::abs(theResult.Values.Value(aLast + 1) - myOffset)
            < std::abs(theResult.Values.Value(aBest) - myOffset))
        {
          aBest = aLast + 1;
        }
      }
      if (isOverASample
          && theResult.Roots.Value(aLast) - theResult.Roots.Value(aFirst) > myXTolerance)
      {
        aKeep(aFirst);
        aKeep(aLast);
      }
      else if (theResult.Roots.Value(aLast) >= myUpper)
      {
        // End of range is kept, so a root next to it does not replace it.
        aKeep(aLast);
      }
      else
      {
        aKeep(theResult.Roots.Value(aFirst) <= myLower ? aFirst : aBest);
      }
      aFirst = aLast + 1;
    }

    while (theResult.Roots.Size() > aNbKept)
    {
      theResult.Roots.EraseLast();
      theResult.Values.EraseLast();
    }
    return MathUtils::Status::OK;
  }

private:
  //! Returns step on which rounding errors differ, but curvature of f is not visible.
  static double noiseStep(double theLower, double theUpper, double theXTolerance)
  {
    constexpr double anEpsilon = std::numeric_limits<double>::epsilon();
    const double     aSize     = std::max(std::abs(theLower), std::abs(theUpper));
    const double     aStep =
      std::min({0.5 * theXTolerance, std::sqrt(anEpsilon) * aSize, 0.125 * (theUpper - theLower)});
    return std::max(aStep, 2.0 * anEpsilon * aSize);
  }

  //! Twice deviation of f from a straight line around theX; no value if function fails.
  std::optional<double> roundingError(double theX) const
  {
    const double aReach  = 2.0 * myStep;
    const double aCenter = std::max(myLower + aReach, std::min(theX, myUpper - aReach));
    // Offsets from center, in steps.
    constexpr std::array<double, 5> THE_OFFSETS = {-2.0, -1.0, 0.0, 1.0, 2.0};
    std::array<double, 5>           aValues;
    for (size_t i = 0; i < aValues.size(); ++i)
    {
      if (EvaluateShiftedValue(myFunc, aCenter + THE_OFFSETS[i] * myStep, myOffset, aValues[i])
          != MathUtils::Status::OK)
      {
        return std::nullopt;
      }
    }
    const double aSlope     = 0.25 * (aValues[4] - aValues[0]);
    double       aDeviation = 0.0;
    for (size_t i = 0; i < aValues.size(); ++i)
    {
      aDeviation =
        std::max(aDeviation, std::abs(aValues[i] - aValues[2] - THE_OFFSETS[i] * aSlope));
    }
    return 2.0 * aDeviation;
  }

  Function& myFunc;         //!< Function searched for roots.
  double    myLower;        //!< Lower bound of range.
  double    myUpper;        //!< Upper bound of range.
  double    myOffset;       //!< Value subtracted from function.
  double    myFTolerance;   //!< Accepted size of function at a root.
  double    myXTolerance;   //!< Roots closer than this are one root.
  double    myStep;         //!< Step between arguments used to measure rounding error.
  double    myScreen = 0.0; //!< Rounding error is measured only for values up to this size.
};

//! Refines a sign change by Brent, then up to six Newton steps while residual decreases.
//! @tparam Function type with Value() and Values() methods
//! @param theY1 f(theX1) - theOffset
//! @param theY2 f(theX2) - theOffset
//! @param theTolerance absolute tolerance on root; roots closer than this are one root
template <typename Function>
MathUtils::Status RefineBracketedRoot(Function&       theFunc,
                                      double          theOffset,
                                      double          theX1,
                                      double          theY1,
                                      double          theX2,
                                      double          theY2,
                                      double          theTolerance,
                                      uint32_t        theMaxIterations,
                                      MultipleResult& theResult)
{
  if (!std::isfinite(theY1) || !std::isfinite(theY2))
  {
    return MathUtils::Status::NumericalError;
  }

  // Close to machine epsilon, so theTolerance decides except for large roots.
  constexpr double THE_ROOT_RELATIVE_STEP = 1.0e-14;

  BrentConfig aConfig;
  aConfig.XTolerance    = theTolerance;
  aConfig.FTolerance    = 0.0;
  aConfig.MaxIterations = theMaxIterations;
  aConfig.RelativeStep  = THE_ROOT_RELATIVE_STEP;
  const MathUtils::ScalarResult aBrent =
    BrentLoop([&](const double theX,
                  double& theF) { return EvaluateShiftedValue(theFunc, theX, theOffset, theF); },
              theX1,
              theY1,
              theX2,
              theY2,
              aConfig);
  theResult.NbIterations += aBrent.NbIterations;
  if (!aBrent.IsDone())
  {
    return aBrent.Status;
  }

  // Value and derivative at best point. An accepted step brings both for next one.
  double                  aRoot       = *aBrent.Root;
  double                  aBest       = *aBrent.Value;
  double                  aValue      = 0.0;
  double                  aDerivative = 0.0;
  const MathUtils::Status aRootStatus =
    EvaluateShiftedValues(theFunc, aRoot, theOffset, aValue, aDerivative);
  if (aRootStatus != MathUtils::Status::OK)
  {
    return aRootStatus;
  }
  double aCandidate = aRoot;
  for (uint32_t aStep = 0; aStep < THE_MAX_NEWTON_POLISH_ITERATIONS; ++aStep)
  {
    // A bad step is rejected below; here only division by zero is excluded.
    if (aDerivative == 0.0)
    {
      break;
    }
    aCandidate -= aValue / aDerivative;
    if (!(aCandidate <= theX2 && aCandidate >= theX1))
    {
      break;
    }
    const MathUtils::Status aCandidateStatus =
      EvaluateShiftedValues(theFunc, aCandidate, theOffset, aValue, aDerivative);
    if (aCandidateStatus != MathUtils::Status::OK)
    {
      return aCandidateStatus;
    }
    if (!(std::abs(aValue) < std::abs(aBest)))
    {
      break;
    }
    aRoot = aCandidate;
    aBest = aValue;
  }
  return AppendEvaluatedRoot(theFunc, aRoot, theTolerance, theResult);
}

//==================================================================================================

//! Bisects from a zero sample to a sign change against its neighbour and refines that root.
//! @param theRefine Status(x1, y1, x2, y2) refining a sign change
//! @param theAppend Status(x) appending a root
//! @return first status of an evaluation, theRefine or theAppend which is not OK
template <typename Function, typename Refine, typename Append>
MathUtils::Status RefineCrossingNextToZero(Function&     theFunc,
                                           double        theOffset,
                                           double        theZero,
                                           double        theNeighbor,
                                           double        theNeighborValue,
                                           double        theTolerance,
                                           const Refine& theRefine,
                                           const Append& theAppend)
{
  double anOuter = theNeighbor;
  while (std::abs(anOuter - theZero) > theTolerance)
  {
    const double aMiddle = 0.5 * theZero + 0.5 * anOuter;
    if (aMiddle == theZero || aMiddle == anOuter)
    {
      break;
    }
    double                  aValue  = 0.0;
    const MathUtils::Status aStatus = EvaluateShiftedValue(theFunc, aMiddle, theOffset, aValue);
    if (aStatus != MathUtils::Status::OK)
    {
      return aStatus;
    }
    if (aValue == 0.0)
    {
      return theAppend(aMiddle);
    }
    if ((aValue < 0.0) != (theNeighborValue < 0.0))
    {
      const bool isOrdered = aMiddle <= theNeighbor;
      return theRefine(isOrdered ? aMiddle : theNeighbor,
                       isOrdered ? aValue : theNeighborValue,
                       isOrdered ? theNeighbor : aMiddle,
                       isOrdered ? theNeighborValue : aValue);
    }
    anOuter = aMiddle;
  }
  return MathUtils::Status::OK;
}

//! Point of a function with its value.
struct SamplePoint
{
  double X     = 0.0; //!< sample point
  double Value = 0.0; //!< f(X) - offset
};

//! Golden section search of bracketed extremum; refines roots on both sides of a sign change.
//! @param[in] theRefine Status(x1, y1, x2, y2) refining a sign change
//! @param[out] theExtremum extremum, set if status is OK
//! @return first status of an evaluation or theRefine which is not OK
template <typename Function, typename Refine>
MathUtils::Status SearchExtremum(Function&     theFunc,
                                 double        theOffset,
                                 SamplePoint   theLow,
                                 SamplePoint   theMiddle,
                                 SamplePoint   theHigh,
                                 double        theTolerance,
                                 const Refine& theRefine,
                                 SamplePoint&  theExtremum)
{
  constexpr double THE_SECTION    = 0.61803399;
  constexpr double THE_COMPLEMENT = 1.0 - THE_SECTION;
  // Smallest distance of two inner points, relative to merge tolerance.
  constexpr double THE_SEPARATION_FACTOR = 0.001;

  double     aX0       = theLow.X;
  double     aX3       = theHigh.X;
  double     aF0       = theLow.Value;
  double     aF3       = theHigh.Value;
  const bool isMinimum = aF0 > 0.0;
  double     aX1       = 0.0;
  double     aX2       = 0.0;
  double     aF1       = 0.0;
  double     aF2       = 0.0;
  if (std::abs(aX3 - theMiddle.X) > std::abs(aX0 - theMiddle.X))
  {
    aX1 = theMiddle.X;
    aX2 = theMiddle.X + THE_COMPLEMENT * (aX3 - theMiddle.X);
  }
  else
  {
    aX2 = theMiddle.X;
    aX1 = theMiddle.X - THE_COMPLEMENT * (theMiddle.X - aX0);
  }
  MathUtils::Status aStatus    = MathUtils::Status::OK;
  const auto        anEvaluate = [&](double theX, double& theValue) {
    aStatus = EvaluateShiftedValue(theFunc, theX, theOffset, theValue);
    return aStatus == MathUtils::Status::OK;
  };
  if (!anEvaluate(aX1, aF1) || !anEvaluate(aX2, aF2))
  {
    return aStatus;
  }
  // Roots closer than theTolerance are one root, so a narrower bracket is not needed.
  const double aMinSeparation = THE_SEPARATION_FACTOR * theTolerance;
  // Rounding can move an inner point onto an end when bracket reaches number resolution.
  while (aX3 - aX0 > theTolerance && aX2 - aX1 > aMinSeparation && aX0 < aX1 && aX2 < aX3)
  {
    if (isMinimum ? aF2 < aF1 : aF2 > aF1)
    {
      aX0 = aX1;
      aX1 = aX2;
      aX2 = THE_SECTION * aX1 + THE_COMPLEMENT * aX3;
      aF0 = aF1;
      aF1 = aF2;
      if (!anEvaluate(aX2, aF2))
      {
        return aStatus;
      }
    }
    else
    {
      aX3 = aX2;
      aX2 = aX1;
      aX1 = THE_SECTION * aX2 + THE_COMPLEMENT * aX0;
      aF3 = aF2;
      aF2 = aF1;
      if (!anEvaluate(aX1, aF1))
      {
        return aStatus;
      }
    }
    if (IsStrictSignChange(aF0, aF1))
    {
      aStatus = theRefine(aX0, aF0, aX1, aF1);
    }
    if (aStatus == MathUtils::Status::OK && IsStrictSignChange(aF2, aF3))
    {
      aStatus = theRefine(aX2, aF2, aX3, aF3);
    }
    if (aStatus != MathUtils::Status::OK)
    {
      return aStatus;
    }
  }
  const bool isFirstBest = (isMinimum && aF1 < aF2) || (!isMinimum && aF1 > aF2);
  theExtremum            = isFirstBest ? SamplePoint{aX1, aF1} : SamplePoint{aX2, aF2};
  return MathUtils::Status::OK;
}

} // namespace Utils

//! Finds real roots of a function in [theLower, theUpper] from changes of sign of its samples. A
//! root without a change of sign is found only if a sample itself has an acceptable residual.
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function object to find roots of
//! @param theLower lower bound of search interval
//! @param theUpper upper bound of search interval
//! @param theConfig configuration parameters
//! @return result containing all found roots
template <typename Function>
MultipleResult FindAllRoots(Function&             theFunc,
                            double                theLower,
                            double                theUpper,
                            const MultipleConfig& theConfig = MultipleConfig())
{
  MultipleResult aResult;
  if (!Utils::IsValidMultipleInput(theLower, theUpper, theConfig))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  const size_t aNbSamples = Utils::NbSamplingSteps(theConfig.NbSamples);
  const double aEpsX =
    std::max(theConfig.XTolerance, Utils::MinXTolerance(theLower, theUpper, theConfig));
  const auto aParameter = [&](const size_t theIndex) {
    const double aRatio = static_cast<double>(theIndex) / aNbSamples;
    return (1.0 - aRatio) * theLower + aRatio * theUpper;
  };

  MathUtils_Vector aValues(aNbSamples + 1);
  aResult.Status = Utils::SampleFunction(theFunc, aParameter, theConfig.Offset, aValues);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  aResult.IsAllNull = Utils::IsNullSampled(aValues, theConfig.NullTolerance);
  if (aResult.IsAllNull)
  {
    return aResult;
  }

  const Utils::MultipleAcceptance<Function> anAcceptance(theFunc,
                                                         theConfig,
                                                         aValues,
                                                         theLower,
                                                         theUpper,
                                                         aEpsX);

  // Stores a root with value of function without offset.
  const auto anAppend = [&](const double theRoot) {
    return Utils::AppendEvaluatedRoot(theFunc, theRoot, aEpsX, aResult);
  };
  const auto anEvaluate = [&](const double theX, double& theF) {
    return Utils::EvaluateShiftedValue(theFunc, theX, theConfig.Offset, theF);
  };

  BrentConfig aBrentConfig;
  aBrentConfig.XTolerance    = aEpsX;
  aBrentConfig.FTolerance    = theConfig.FTolerance;
  aBrentConfig.MaxIterations = theConfig.MaxIterations;

  for (size_t i = 0; i <= aNbSamples; ++i)
  {
    const double aF0 = aValues.At(i);
    if (anAcceptance.IsZero(aParameter(i), aF0))
    {
      aResult.Status = anAppend(aParameter(i));
    }
    // Next sample within FTolerance is handled by next pass.
    else if (i < aNbSamples && Utils::HaveDifferentSignBits(aF0, aValues.At(i + 1))
             && std::abs(aValues.At(i + 1)) > theConfig.FTolerance)
    {
      const MathUtils::ScalarResult aBrent = Utils::BrentLoop(anEvaluate,
                                                              aParameter(i),
                                                              aF0,
                                                              aParameter(i + 1),
                                                              aValues.At(i + 1),
                                                              aBrentConfig);
      aResult.NbIterations += aBrent.NbIterations;
      aResult.Status = aBrent.IsDone() ? anAppend(*aBrent.Root) : aBrent.Status;
    }
    if (aResult.Status != MathUtils::Status::OK)
    {
      return aResult;
    }
  }

  Utils::SortRoots(aResult);
  aResult.Status = anAcceptance.Merge(aValues, aParameter, aResult);
  return aResult;
}

//==================================================================================================

//! Finds all real roots of a function with derivative within [theLower, theUpper].
//! Also finds roots without a change of sign and pairs of roots between two samples.
//!
//! @tparam Function type with Values(double theX, double& theF, double& theDF) method
//! @param theFunc function object with derivative
//! @param theLower lower bound of search interval
//! @param theUpper upper bound of search interval
//! @param theConfig configuration parameters
//! @return result containing all found roots
template <typename Function>
MultipleResult FindAllRootsWithDerivative(Function&             theFunc,
                                          double                theLower,
                                          double                theUpper,
                                          const MultipleConfig& theConfig = MultipleConfig())
{
  // A sampled extremum is searched if a tangent reaches zero within this many sampling steps.
  constexpr double THE_TANGENT_REACH = 5.0;
  // Relative step of search for a zero of derivative.
  constexpr double THE_EXTREMUM_RELATIVE_STEP = 1.0e-12;

  MultipleResult aResult;
  if (!Utils::IsValidMultipleInput(theLower, theUpper, theConfig))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  const size_t aNbSamples = Utils::NbSamplingSteps(theConfig.NbSamples);
  const double aDx        = (theUpper - theLower) / static_cast<double>(aNbSamples);
  // Roots closer than this are one root; also lower limit of tolerance on x.
  const double aMergeTolerance = Utils::MinXTolerance(theLower, theUpper, theConfig);
  const double aTolerance      = std::max(theConfig.XTolerance, aMergeTolerance);
  const double aMajorDx        = THE_TANGENT_REACH * aDx;
  const auto   aParameter      = [&](const size_t theIndex) {
    return theIndex == aNbSamples ? theUpper : theLower + static_cast<double>(theIndex) * aDx;
  };

  MathUtils_Vector aValues(aNbSamples + 1);
  aResult.Status = Utils::SampleFunction(theFunc, aParameter, theConfig.Offset, aValues);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  aResult.IsAllNull = Utils::IsNullSampled(aValues, theConfig.NullTolerance);
  if (aResult.IsAllNull)
  {
    return aResult;
  }

  const Utils::MultipleAcceptance<Function> anAcceptance(theFunc,
                                                         theConfig,
                                                         aValues,
                                                         theLower,
                                                         theUpper,
                                                         aTolerance);

  const auto aRefine = [&](double theX1, double theY1, double theX2, double theY2) {
    return Utils::RefineBracketedRoot(theFunc,
                                      theConfig.Offset,
                                      theX1,
                                      theY1,
                                      theX2,
                                      theY2,
                                      aTolerance,
                                      theConfig.MaxIterations,
                                      aResult);
  };
  const auto anAppend = [&](double theRoot) {
    return Utils::AppendEvaluatedRoot(theFunc, theRoot, aTolerance, aResult);
  };

  // Strict changes of sign.
  for (size_t i = 0; i < aNbSamples; ++i)
  {
    const double aF1 = aValues.At(i);
    const double aF2 = aValues.At(i + 1);
    if ((aF1 < 0.0 && aF2 > 0.0) || (aF1 >= 0.0 && aF2 < 0.0))
    {
      // A change of sign within rounding error is not refined.
      if (std::abs(aF1) <= theConfig.FTolerance && std::abs(aF2) <= theConfig.FTolerance
          && anAcceptance.IsRounding(aParameter(i), std::abs(aF1))
          && anAcceptance.IsRounding(aParameter(i + 1), std::abs(aF2)))
      {
        aResult.Status = anAppend(aParameter(std::abs(aF1) <= std::abs(aF2) ? i : i + 1));
      }
      else
      {
        aResult.Status = aRefine(aParameter(i), aF1, aParameter(i + 1), aF2);
      }
      if (aResult.Status != MathUtils::Status::OK)
      {
        return aResult;
      }
    }
  }

  // Isolated samples with value zero, and crossings back to zero in neighbor intervals.
  for (size_t i = 0; i <= aNbSamples; ++i)
  {
    if (aValues.At(i) != 0.0
        || ((i == 0 || aValues.At(i - 1) == 0.0) && (i == aNbSamples || aValues.At(i + 1) == 0.0)))
    {
      continue;
    }
    const double aX = aParameter(i);
    aResult.Status  = anAppend(aX);
    if (aResult.Status != MathUtils::Status::OK)
    {
      return aResult;
    }
    Utils::MultipleDerivativeValueWrapper<Function> aSlope{theFunc};
    double                                          aDerivative = 0.0;
    if (!aSlope.Value(aX, aDerivative))
    {
      aResult.Status = aSlope.Status;
      return aResult;
    }
    if (aDerivative == 0.0)
    {
      continue;
    }
    for (const int aSide : {-1, 1})
    {
      if ((aSide < 0 && i == 0) || (aSide > 0 && i == aNbSamples))
      {
        continue;
      }
      const size_t aNeighbor    = aSide < 0 ? i - 1 : i + 1;
      const double anOuterValue = aValues.At(aNeighbor);
      if (anOuterValue == 0.0 || (aSide * aDerivative < 0.0) == (anOuterValue < 0.0))
      {
        continue;
      }
      aResult.Status = Utils::RefineCrossingNextToZero(theFunc,
                                                       theConfig.Offset,
                                                       aX,
                                                       aParameter(aNeighbor),
                                                       anOuterValue,
                                                       aMergeTolerance,
                                                       aRefine,
                                                       anAppend);
      if (aResult.Status != MathUtils::Status::OK)
      {
        return aResult;
      }
    }
  }

  if (anAcceptance.IsZero(theLower, aValues.At(0)))
  {
    aResult.Status = anAppend(theLower);
  }
  if (aResult.Status == MathUtils::Status::OK
      && anAcceptance.IsZero(theUpper, aValues.At(aNbSamples)))
  {
    aResult.Status = anAppend(theUpper);
  }
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  // Searches extremum between two same-sign points and roots at or next to it.
  const auto aSearchExtremum = [&](const Utils::SamplePoint&         theLow,
                                   std::optional<Utils::SamplePoint> theMiddle,
                                   const Utils::SamplePoint&         theHigh) {
    double aNearest =
      std::abs(theHigh.Value) < std::abs(theLow.Value) ? theHigh.Value : theLow.Value;
    if (theMiddle)
    {
      aNearest = theMiddle->Value;
    }

    // First candidate: a zero of derivative.
    struct StationaryRoot
    {
      double X;     // parameter
      double Value; // |f|
      double Slope; // |f'|
    };

    std::optional<StationaryRoot>                   aStationary;
    Utils::MultipleDerivativeValueWrapper<Function> aSlope{theFunc};
    MathRoot::BrentConfig                           aConfig;
    aConfig.XTolerance    = theConfig.XTolerance > 0.0 ? theConfig.XTolerance : aTolerance;
    aConfig.RelativeStep  = THE_EXTREMUM_RELATIVE_STEP;
    aConfig.FTolerance    = 0.0;
    aConfig.MaxIterations = theConfig.MaxIterations;
    const MathUtils::ScalarResult aDerivativeRoot = Brent(aSlope, theLow.X, theHigh.X, aConfig);
    aResult.NbIterations += aDerivativeRoot.NbIterations;
    if (aSlope.Status != MathUtils::Status::OK)
    {
      return aSlope.Status;
    }
    if (aDerivativeRoot.IsDone())
    {
      const double            aRoot1  = *aDerivativeRoot.Root;
      double                  aSigned = 0.0;
      const MathUtils::Status aStatus =
        Utils::EvaluateShiftedValue(theFunc, aRoot1, theConfig.Offset, aSigned);
      if (aStatus != MathUtils::Status::OK)
      {
        return aStatus;
      }
      const double aVal1 = std::abs(aSigned);
      if (anAcceptance.IsZero(aRoot1, aVal1))
      {
        aStationary = {aRoot1, aVal1, std::abs(*aDerivativeRoot.Value)};
      }
      // Extremum has sign of samples: there is no pair of roots.
      else if (!anAcceptance.IsSmall(aVal1) && (aSigned < 0.0) == (aNearest < 0.0)
               && aVal1 <= std::abs(aNearest))
      {
        return MathUtils::Status::OK;
      }
      if (!theMiddle)
      {
        if (Utils::IsStrictSignChange(theLow.Value, aSigned))
        {
          const MathUtils::Status aLowStatus = aRefine(theLow.X, theLow.Value, aRoot1, aSigned);
          return aLowStatus == MathUtils::Status::OK
                   ? aRefine(aRoot1, aSigned, theHigh.X, theHigh.Value)
                   : aLowStatus;
        }
        theMiddle = {aRoot1, aSigned};
      }
    }
    if (!theMiddle)
    {
      return MathUtils::Status::OK;
    }

    // Second candidate: golden section search of extremum, which also finds pairs of roots.
    Utils::SamplePoint      anExtremum;
    const MathUtils::Status aStatus = Utils::SearchExtremum(theFunc,
                                                            theConfig.Offset,
                                                            theLow,
                                                            *theMiddle,
                                                            theHigh,
                                                            aMergeTolerance,
                                                            aRefine,
                                                            anExtremum);
    if (aStatus != MathUtils::Status::OK)
    {
      return aStatus;
    }
    const double aRoot2   = anExtremum.X;
    const double aVal2    = std::abs(anExtremum.Value);
    const bool   hasRoot2 = anAcceptance.IsZero(aRoot2, aVal2);
    if (!aStationary && !hasRoot2)
    {
      return MathUtils::Status::OK;
    }

    bool isFirst = aStationary.has_value();
    if (isFirst && hasRoot2)
    {
      isFirst = aVal2 - aStationary->Value > theConfig.FTolerance;
      if (!isFirst && !(aStationary->Value - aVal2 > theConfig.FTolerance))
      {
        double aDer2 = 0.0;
        if (!aSlope.Value(aRoot2, aDer2))
        {
          return aSlope.Status;
        }
        isFirst = aStationary->Slope < std::abs(aDer2);
      }
    }
    return anAppend(isFirst ? aStationary->X : aRoot2);
  };

  // Sampled minima above and maxima below zero; of two equal samples first is taken.
  for (size_t i = 1; i < aNbSamples; ++i)
  {
    const double aMidX      = aParameter(i);
    const double aPrevious  = aValues.At(i - 1);
    const double aCurrent   = aValues.At(i);
    const double aNext      = aValues.At(i + 1);
    const bool   isExtremum = (aCurrent > 0.0 && aPrevious > aCurrent && aNext >= aCurrent)
                            || (aCurrent < 0.0 && aPrevious < aCurrent && aNext <= aCurrent);
    if (!isExtremum)
    {
      continue;
    }
    // Three samples are zero within rounding, so a search finds nothing better.
    const double aLargest = std::max({std::abs(aPrevious), std::abs(aCurrent), std::abs(aNext)});
    if (aLargest <= theConfig.FTolerance && anAcceptance.IsRounding(aMidX, aLargest))
    {
      aResult.Status = anAppend(aMidX);
      if (aResult.Status != MathUtils::Status::OK)
      {
        return aResult;
      }
      continue;
    }

    // Search only if tangent at a neighbor sample reaches zero nearby.
    const double aLowX     = std::max(theLower, aMidX - aDx);
    const double aHighX    = std::min(theUpper, aMidX + aDx);
    bool         isRefined = false;
    for (const double aSideX : {aLowX, aHighX})
    {
      double aSideY  = 0.0;
      double aSideDy = 0.0;
      aResult.Status =
        Utils::EvaluateShiftedValues(theFunc, aSideX, theConfig.Offset, aSideY, aSideDy);
      if (aResult.Status != MathUtils::Status::OK)
      {
        return aResult;
      }
      if (std::abs(aSideY) < aMajorDx * std::abs(aSideDy))
      {
        isRefined = true;
        break;
      }
    }
    if (!isRefined)
    {
      continue;
    }

    aResult.Status =
      aSearchExtremum({aLowX, aPrevious}, Utils::SamplePoint{aMidX, aCurrent}, {aHighX, aNext});
    if (aResult.Status != MathUtils::Status::OK)
    {
      return aResult;
    }
  }

  // Extremum between a bound and its sample, searched only if f can reach zero there.
  for (const bool isLower : {true, false})
  {
    const size_t aBound      = isLower ? 0 : aNbSamples;
    const size_t aNeighbor   = isLower ? 1 : aNbSamples - 1;
    const double aBoundValue = aValues.At(aBound);
    const double anInner     = aValues.At(aNeighbor);
    const double aSecond     = aValues.At(isLower ? 2 : aNbSamples - 2);
    const bool   isCandidate =
      (aBoundValue > 0.0 && anInner >= aBoundValue && aSecond >= 2.0 * anInner)
      || (aBoundValue < 0.0 && anInner <= aBoundValue && aSecond <= 2.0 * anInner);
    if (!isCandidate)
    {
      continue;
    }
    double aValue = 0.0;
    double aSlope = 0.0;
    aResult.Status =
      Utils::EvaluateShiftedValues(theFunc, aParameter(aBound), theConfig.Offset, aValue, aSlope);
    if (aResult.Status != MathUtils::Status::OK)
    {
      return aResult;
    }
    const bool isTowardsZero = ((isLower ? aSlope : -aSlope) < 0.0) == (aBoundValue > 0.0);
    if (!isTowardsZero || !(std::abs(aBoundValue) < aMajorDx * std::abs(aSlope)))
    {
      continue;
    }
    const Utils::SamplePoint aBoundPoint{aParameter(aBound), aBoundValue};
    const Utils::SamplePoint anInnerPoint{aParameter(aNeighbor), anInner};
    aResult.Status = isLower ? aSearchExtremum(aBoundPoint, std::nullopt, anInnerPoint)
                             : aSearchExtremum(anInnerPoint, std::nullopt, aBoundPoint);
    if (aResult.Status != MathUtils::Status::OK)
    {
      return aResult;
    }
  }

  Utils::SortRoots(aResult);
  aResult.Status = anAcceptance.Merge(aValues, aParameter, aResult);
  return aResult;
}

} // namespace MathRoot

#endif // _MathRoot_Multiple_HeaderFile
