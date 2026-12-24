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

#ifndef _MathRoot_All_HeaderFile
#define _MathRoot_All_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathRoot_Multiple.hxx>
#include <MathOpt_Brent.hxx>
#include <MathRoot_Utils.hxx>
#include <MathUtils_Vector.hxx>

#include <NCollection_LinearVector.hxx>

#include <cmath>
#include <algorithm>

namespace MathRoot
{

//! Represents an interval where the function is null (within tolerance).
struct NullInterval
{
  double A = 0.0; //!< Interval start
  double B = 0.0; //!< Interval end
};

//! Result for all roots finder including null intervals.
struct AllRootsResult
{
  MathUtils::Status                      Status = MathUtils::Status::NotConverged;
  NCollection_LinearVector<double>       Roots;         //!< Isolated root locations
  NCollection_LinearVector<NullInterval> NullIntervals; //!< Intervals where function is null

  bool IsDone() const { return Status == MathUtils::Status::OK; }

  explicit operator bool() const { return IsDone(); }

  size_t NbRoots() const { return Roots.Size(); }

  size_t NbIntervals() const { return NullIntervals.Size(); }
};

namespace Utils
{

//! Default tolerance on x, on value and of a null interval.
inline constexpr double THE_ALL_ROOTS_TOLERANCE = 1.0e-10;

//! Number of samples used to find end of a null interval.
inline constexpr size_t THE_NB_BAND_SAMPLES = 10;

//! Smallest number of samples of a range between two null intervals.
inline constexpr size_t THE_MIN_RANGE_SAMPLES = 3;

//! Roots of f(x) - theOffset in [theA, theB], with derivatives if function has Values().
template <typename Func>
MultipleResult FindRootsOnRange(Func&  theFunc,
                                double theA,
                                double theB,
                                size_t theNbSamples,
                                double theEpsX,
                                double theEpsF,
                                double theOffset)
{
  MultipleConfig aConfig;
  aConfig.NbSamples     = std::max<size_t>(theNbSamples, 2);
  aConfig.XTolerance    = theEpsX;
  aConfig.FTolerance    = theEpsF;
  aConfig.NullTolerance = 0.0;
  aConfig.Offset        = theOffset;
  if constexpr (HasValues<Func>::value)
  {
    return FindAllRootsWithDerivative(theFunc, theA, theB, aConfig);
  }
  else
  {
    return FindAllRoots(theFunc, theA, theB, aConfig);
  }
}

//! End of a null interval.
struct BandBoundary
{
  MathUtils::Status Status    = MathUtils::Status::NoSolution; //!< Status of search
  double            Parameter = 0.0;                           //!< Parameter of interval end
};

//! Searches end of a null interval between two samples: innermost point where |f(x)| equals
//! theEpsNul within theEpsF.
//! @param[in] theOutsideValue value of function outside of band, gives side
//! @param[in] theIsStart true for start of a null interval, false for its end
//! @return NoSolution if no root is found at level of theOutsideValue
template <typename Func>
BandBoundary FindBandBoundary(Func&  theFunc,
                              double theA,
                              double theB,
                              double theOutsideValue,
                              bool   theIsStart,
                              double theEpsX,
                              double theEpsF,
                              double theEpsNul)
{
  const auto aSearch = [&](const double theLevel) {
    const MultipleResult aRoots =
      FindRootsOnRange(theFunc, theA, theB, THE_NB_BAND_SAMPLES, theEpsX, theEpsF, theLevel);
    BandBoundary aBoundary;
    if (!aRoots.IsDone())
    {
      aBoundary.Status = aRoots.Status;
    }
    else if (aRoots.NbRoots() > 0)
    {
      const size_t anIndex = theIsStart ? aRoots.NbRoots() - 1 : 0;
      aBoundary.Status     = MathUtils::Status::OK;
      aBoundary.Parameter  = aRoots.Roots.Value(anIndex);
    }
    return aBoundary;
  };

  const double       aLevel = theOutsideValue > 0.0 ? theEpsNul : -theEpsNul;
  const BandBoundary aNear  = aSearch(aLevel);
  if (aNear.Status != MathUtils::Status::OK || theEpsNul == 0.0)
  {
    return aNear;
  }
  // Function may cross whole band between two samples.
  const BandBoundary aFar = aSearch(-aLevel);
  if (aFar.Status == MathUtils::Status::NoSolution)
  {
    return aNear;
  }
  const bool isFarInner =
    theIsStart ? aFar.Parameter > aNear.Parameter : aFar.Parameter < aNear.Parameter;
  return aFar.Status != MathUtils::Status::OK || isFarInner ? aFar : aNear;
}

} // namespace Utils

//! Finds all roots of a function and intervals on which it vanishes. Samples of a null interval
//! have |f(x)| <= theEpsNul; limit between samples and at interval ends is theEpsNul + theEpsF.
//!
//! @tparam Func function type with:
//!   - bool Value(double, double&)
//!   - optionally bool Values(double, double&, double&)
//! @param theFunc function to analyze
//! @param theSamples increasing sample points
//! @param theEpsX tolerance for root x-value
//! @param theEpsF tolerance for function value at root
//! @param theEpsNul tolerance for null interval detection
//! @return AllRootsResult with roots and null intervals
template <typename Func>
AllRootsResult FindAllRootsWithIntervals(Func&                   theFunc,
                                         const MathUtils_Vector& theSamples,
                                         double theEpsX   = Utils::THE_ALL_ROOTS_TOLERANCE,
                                         double theEpsF   = Utils::THE_ALL_ROOTS_TOLERANCE,
                                         double theEpsNul = Utils::THE_ALL_ROOTS_TOLERANCE)
{
  AllRootsResult aResult;

  const size_t aNbp = theSamples.Size();
  if (aNbp < 2 || !std::isfinite(theEpsX) || theEpsX < 0.0 || !std::isfinite(theEpsF)
      || theEpsF < 0.0 || !std::isfinite(theEpsNul) || theEpsNul < 0.0)
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  for (size_t i = 0; i < aNbp; ++i)
  {
    if (!std::isfinite(theSamples.At(i)) || (i > 0 && theSamples.At(i) <= theSamples.At(i - 1)))
    {
      aResult.Status = MathUtils::Status::InvalidInput;
      return aResult;
    }
  }

  const double aSampleFirst = theSamples.At(0);
  const double aSampleLast  = theSamples.At(aNbp - 1);

  double aPreviousValue = 0.0;
  aResult.Status        = Utils::Evaluate(theFunc, aSampleFirst, aPreviousValue);
  if (aResult.Status != MathUtils::Status::OK)
  {
    return aResult;
  }

  // Last point outside of band: a sample or middle of a sampling step.
  Utils::SamplePoint anOutside{aSampleFirst, aPreviousValue};
  bool               isPreviousNull = std::abs(aPreviousValue) <= theEpsNul;
  bool               isInInterval   = false;
  bool               isNullAtFirst  = false;
  bool               isNullAtLast   = false;
  NullInterval       anInterval;

  for (size_t i = 1; i < aNbp; ++i)
  {
    const double       aSample = theSamples.At(i - 1);
    Utils::SamplePoint aNext{theSamples.At(i), 0.0};
    aResult.Status = Utils::Evaluate(theFunc, aNext.X, aNext.Value);
    if (aResult.Status != MathUtils::Status::OK)
    {
      return aResult;
    }
    const bool isNull     = std::abs(aNext.Value) <= theEpsNul;
    bool       isNullStep = isPreviousNull && isNull;
    if (isNullStep)
    {
      // Two separate roots may lie on neighbouring samples.
      aNext.X        = 0.5 * aSample + 0.5 * aNext.X;
      aResult.Status = Utils::Evaluate(theFunc, aNext.X, aNext.Value);
      if (aResult.Status != MathUtils::Status::OK)
      {
        return aResult;
      }
      isNullStep = std::abs(aNext.Value) <= theEpsNul + theEpsF;
    }

    if (isInInterval && !isNullStep)
    {
      isInInterval                    = false;
      const Utils::BandBoundary anEnd = Utils::FindBandBoundary(theFunc,
                                                                aSample,
                                                                aNext.X,
                                                                aNext.Value,
                                                                false,
                                                                theEpsX,
                                                                theEpsF,
                                                                theEpsNul);
      if (anEnd.Status != MathUtils::Status::OK)
      {
        aResult.Status = anEnd.Status;
        return aResult;
      }
      anInterval.B = anEnd.Parameter;
      aResult.NullIntervals.Append(anInterval);
    }
    else if (!isInInterval && isNullStep)
    {
      isInInterval = true;
      anInterval   = NullInterval();
      if (i == 1)
      {
        isNullAtFirst = true;
        anInterval.A  = aSampleFirst;
      }
      else
      {
        const Utils::BandBoundary aStart = Utils::FindBandBoundary(theFunc,
                                                                   anOutside.X,
                                                                   aSample,
                                                                   anOutside.Value,
                                                                   true,
                                                                   theEpsX,
                                                                   theEpsF,
                                                                   theEpsNul);
        if (aStart.Status != MathUtils::Status::OK)
        {
          aResult.Status = aStart.Status;
          return aResult;
        }
        anInterval.A = aStart.Parameter;
      }
    }
    if (std::abs(aNext.Value) > theEpsNul)
    {
      anOutside = aNext;
    }
    isPreviousNull = isNull;
  }

  if (isInInterval)
  {
    anInterval.B = aSampleLast;
    aResult.NullIntervals.Append(anInterval);
    isNullAtLast = true;
  }

  const auto aSearch = [&](double theStart, double theEnd, size_t theNbSamples) {
    const MultipleResult aRoots =
      Utils::FindRootsOnRange(theFunc, theStart, theEnd, theNbSamples, theEpsX, theEpsF, 0.0);
    if (!aRoots.IsDone() || aRoots.IsAllNull)
    {
      aResult.Status = aRoots.IsDone() ? MathUtils::Status::InfiniteSolutions : aRoots.Status;
      return false;
    }
    for (size_t j = 0; j < aRoots.NbRoots(); ++j)
    {
      // End of a null interval is not a separate root; its value can exceed theEpsF by rounding.
      const double aRoot = aRoots.Roots.Value(j);
      if ((aRoot == theStart && theStart != aSampleFirst)
          || (aRoot == theEnd && theEnd != aSampleLast))
      {
        continue;
      }
      aResult.Roots.Append(aRoot);
    }
    return true;
  };
  const auto aNbRangeSamples = [&](double theStart, double theEnd) {
    return std::max<size_t>(
      Utils::THE_MIN_RANGE_SAMPLES,
      static_cast<size_t>(std::abs((theEnd - theStart) / (aSampleLast - aSampleFirst)) * aNbp));
  };

  if (aResult.NullIntervals.IsEmpty())
  {
    if (!aSearch(aSampleFirst, aSampleLast, aNbp))
    {
      return aResult;
    }
  }
  else
  {
    const size_t aNbIntervals = aResult.NullIntervals.Size();
    for (size_t k = 0; k <= aNbIntervals; ++k)
    {
      if ((k == 0 && isNullAtFirst) || (k == aNbIntervals && isNullAtLast))
      {
        continue;
      }
      const double aStart = k == 0 ? aSampleFirst : aResult.NullIntervals.Value(k - 1).B;
      const double anEnd  = k == aNbIntervals ? aSampleLast : aResult.NullIntervals.Value(k).A;
      if (!aSearch(aStart, anEnd, aNbRangeSamples(aStart, anEnd)))
      {
        return aResult;
      }
    }
  }

  aResult.Status = MathUtils::Status::OK;
  return aResult;
}

//! FindAllRootsWithIntervals() for uniform samples, both ends included.
//!
//! @tparam Func function type as in overload with sample points
//! @param theFunc function to analyze
//! @param theA interval start
//! @param theB interval end
//! @param theNbSamples number of sample points
//! @param theEpsX tolerance for root x-value
//! @param theEpsF tolerance for function value
//! @param theEpsNul tolerance for null interval detection
//! @return AllRootsResult with roots and null intervals
template <typename Func>
AllRootsResult FindAllRootsWithIntervals(Func&  theFunc,
                                         double theA,
                                         double theB,
                                         size_t theNbSamples,
                                         double theEpsX   = Utils::THE_ALL_ROOTS_TOLERANCE,
                                         double theEpsF   = Utils::THE_ALL_ROOTS_TOLERANCE,
                                         double theEpsNul = Utils::THE_ALL_ROOTS_TOLERANCE)
{
  AllRootsResult aResult;
  if (!Utils::IsValidBounds(theA, theB) || theNbSamples < 2 || !std::isfinite(theEpsX)
      || theEpsX < 0.0 || !std::isfinite(theEpsF) || theEpsF < 0.0 || !std::isfinite(theEpsNul)
      || theEpsNul < 0.0)
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  MathUtils_Vector aSamples(theNbSamples);
  for (size_t i = 0; i < theNbSamples; ++i)
  {
    const double aRatio  = static_cast<double>(i) / (theNbSamples - 1);
    aSamples.ChangeAt(i) = (1.0 - aRatio) * theA + aRatio * theB;
  }
  // Ensure last point is exactly theB
  aSamples.ChangeAt(theNbSamples - 1) = theB;

  return FindAllRootsWithIntervals(theFunc, aSamples, theEpsX, theEpsF, theEpsNul);
}

//! Adds to roots a point of least |f| for every null interval which covers only a part of range.
//! @tparam Func function type as in FindAllRootsWithIntervals()
//! @param[in] theFunc analyzed function
//! @param[in] theA range start
//! @param[in] theB range end
//! @param[in] theEpsX tolerance for parameter
//! @param[in,out] theResult result of search of same function in same range
template <typename Func>
void AddTouchPoints(Func&           theFunc,
                    const double    theA,
                    const double    theB,
                    const double    theEpsX,
                    AllRootsResult& theResult)
{
  struct Square
  {
    Func& Source;

    bool Value(const double theX, double& theValue)
    {
      if (!Source.Value(theX, theValue))
      {
        return false;
      }
      theValue *= theValue;
      return true;
    }
  } aSquare{theFunc};

  MathOpt::BrentConfig aConfig;
  aConfig.XTolerance = theEpsX;
  for (const NullInterval& anInterval : theResult.NullIntervals)
  {
    if (anInterval.A - theA <= theEpsX && theB - anInterval.B <= theEpsX)
    {
      continue;
    }
    const MathUtils::ScalarResult aNearest =
      MathOpt::Brent(aSquare, anInterval.A, anInterval.B, aConfig);
    if (aNearest.IsDone())
    {
      theResult.Roots.Append(*aNearest.Root);
    }
  }
}

} // namespace MathRoot

#endif // _MathRoot_All_HeaderFile
