// Copyright (c) 2018 OPEN CASCADE SAS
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

#ifndef _BSplCLib_CacheParams_Headerfile
#define _BSplCLib_CacheParams_Headerfile

#include <BSplCLib.hxx>
#include <ElCLib.hxx>

//! Simple structure containing parameters describing parameterization
//! of a B-spline curve or a surface in one direction (U or V),
//! and data of the current span for its caching
struct BSplCLib_CacheParams
{
  const int    Degree;         ///< degree of Bezier/B-spline
  const bool   IsPeriodic;     ///< true of the B-spline is periodic
  const double FirstParameter; ///< first valid parameter
  const double LastParameter;  ///< last valid parameter

  const int SpanIndexMin; ///< minimal index of span
  const int SpanIndexMax; ///< maximal index of span

  double SpanStart;  ///< parameter for the frst point of the span
  double SpanEnd;    ///< parameter for the last point of the span
  double SpanLength; ///< length of the span
  int    SpanIndex;  ///< index of the span

  //! Constructor, prepares data structures for caching.
  //! \param theDegree     degree of the B-spline (or Bezier)
  //! \param thePeriodic   identify whether the B-spline is periodic
  //! \param theFlatKnots  knots of Bezier / B-spline parameterization
  BSplCLib_CacheParams(int                               theDegree,
                       bool                              thePeriodic,
                       const NCollection_Array1<double>& theFlatKnots)
      : Degree(theDegree),
        IsPeriodic(thePeriodic),
        FirstParameter(theFlatKnots.Value(theFlatKnots.Lower() + theDegree)),
        LastParameter(theFlatKnots.Value(theFlatKnots.Upper() - theDegree)),
        SpanIndexMin(endSpan(theFlatKnots, theDegree, thePeriodic, true)),
        SpanIndexMax(endSpan(theFlatKnots, theDegree, thePeriodic, false)),
        SpanStart(0.0),
        SpanEnd(0.0),
        SpanLength(0.0),
        SpanIndex(0)
  {
  }

  //! Normalizes the parameter for periodic B-splines
  //! \param theParameter the value to be normalized into the knots array
  double PeriodicNormalization(double theParameter) const noexcept
  {
    if (IsPeriodic && (theParameter < FirstParameter || theParameter > LastParameter))
    {
      return ElCLib::InPeriod(theParameter, FirstParameter, LastParameter);
    }
    return theParameter;
  }

  //! Verifies validity of the cache using flat parameter of the point
  //! \param theParameter parameter of the point placed in the span
  bool IsCacheValid(double theParameter) const noexcept
  {
    const double aNewParam = PeriodicNormalization(theParameter);
    if ((aNewParam < SpanStart && SpanIndex != SpanIndexMin)
        || (aNewParam >= SpanEnd && SpanIndex != SpanIndexMax))
    {
      return false;
    }

    return true;
  }

  //! Computes span for the specified parameter
  //! \param theParameter parameter of the point placed in the span
  //! \param theFlatKnots  knots of Bezier / B-spline parameterization
  void LocateParameter(double& theParameter, const NCollection_Array1<double>& theFlatKnots)
  {
    SpanIndex = 0;
    BSplCLib::LocateParameter(Degree,
                              theFlatKnots,
                              BSplCLib::NoMults(),
                              theParameter,
                              IsPeriodic,
                              SpanIndex,
                              theParameter);
    SpanStart  = theFlatKnots.Value(SpanIndex);
    SpanEnd    = theFlatKnots.Value(SpanIndex + 1);
    SpanLength = SpanEnd - SpanStart;
  }

  // copying is prohibited
  BSplCLib_CacheParams(const BSplCLib_CacheParams&)            = delete;
  BSplCLib_CacheParams& operator=(const BSplCLib_CacheParams&) = delete;

private:
  //! Returns the end span, skipping repeated end knots in a nonperiodic domain.
  static int endSpan(const NCollection_Array1<double>& theFlatKnots,
                     const int                         theDegree,
                     const bool                        thePeriodic,
                     const bool                        theIsFirst) noexcept
  {
    const int aFirst = theFlatKnots.Lower() + theDegree;
    const int aLast  = theFlatKnots.Upper() - theDegree - 1;
    if (thePeriodic || aFirst > aLast)
    {
      return theIsFirst ? aFirst : aLast;
    }
    if (theIsFirst)
    {
      for (int anIndex = aFirst; anIndex <= aLast; ++anIndex)
      {
        if (theFlatKnots.Value(anIndex) < theFlatKnots.Value(anIndex + 1))
        {
          return anIndex;
        }
      }
      return aFirst;
    }
    for (int anIndex = aLast; anIndex >= aFirst; --anIndex)
    {
      if (theFlatKnots.Value(anIndex) < theFlatKnots.Value(anIndex + 1))
      {
        return anIndex;
      }
    }
    return aLast;
  }
};

#endif
