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

#ifndef _ExtremaPC2d_DefaultImpl_HeaderFile
#define _ExtremaPC2d_DefaultImpl_HeaderFile

#include <ExtremaPC_GDefaultImpl.pxx>
#include <ExtremaPC2d_Impl.hxx>
#include <Extrema_ExtPC2d.hxx>
#include <Extrema_LocateExtPC2d.hxx>
#include <Extrema_POnCurv2d.hxx>

//! Types used by ExtremaPC_GDefaultImpl for ExtremaPC2d.
struct ExtremaPC2d_DefaultTraits
{
  using Base           = ExtremaPC2d_Impl;            //!< Implemented interface
  using Domain1D       = ExtremaPC2d::Domain1D;       //!< Parameter range
  using Config         = ExtremaPC2d::Config;         //!< Settings
  using Status         = ExtremaPC2d::Status;         //!< State of result
  using SearchMode     = ExtremaPC2d::SearchMode;     //!< Needed extrema
  using ExtremumResult = ExtremaPC2d::ExtremumResult; //!< One extremum
  using Result         = ExtremaPC2d::Result;         //!< Extrema of query
  using Adaptor        = Adaptor2d_Curve2d;           //!< Curve
  using Point          = gp_Pnt2d;                    //!< Point
  using Vector         = gp_Vec2d;                    //!< Vector
  using Search         = Extrema_ExtPC2d;             //!< Search
  using Locator        = Extrema_LocateExtPC2d;       //!< Local search

  //! Parameter tolerance used if Config has none.
  static constexpr double THE_EXTREMA_TOLERANCE = ExtremaPC2d::THE_EXTREMA_TOLERANCE;

  //! Returns true if a tolerance of distance is finite and positive.
  //! @param[in] theTolerance tolerance of distance
  //! @return true if tolerance can be used
  static bool IsValidTolerance(const double theTolerance)
  {
    return ExtremaPC2d::IsValidTolerance(theTolerance);
  }

  //! Returns true if coordinates of a point are finite.
  //! @param[in] thePoint point
  //! @return true if point is finite
  static bool IsFinite(const Point& thePoint) { return ExtremaPC2d::IsFinitePoint(thePoint); }
};

//! Default implementation of ExtremaPC2d_Impl.
using ExtremaPC2d_DefaultImpl = ExtremaPC_GDefaultImpl<ExtremaPC2d_DefaultTraits>;

#endif // _ExtremaPC2d_DefaultImpl_HeaderFile
