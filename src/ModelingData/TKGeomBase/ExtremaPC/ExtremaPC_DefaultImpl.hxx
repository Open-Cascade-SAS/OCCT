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

#ifndef _ExtremaPC_DefaultImpl_HeaderFile
#define _ExtremaPC_DefaultImpl_HeaderFile

#include <ExtremaPC_GDefaultImpl.pxx>
#include <ExtremaPC_Impl.hxx>
#include <Extrema_ExtPC.hxx>
#include <Extrema_LocateExtPC.hxx>
#include <Extrema_POnCurv.hxx>

//! Types used by ExtremaPC_GDefaultImpl for ExtremaPC.
struct ExtremaPC_DefaultTraits
{
  using Base           = ExtremaPC_Impl;            //!< Implemented interface
  using Domain1D       = ExtremaPC::Domain1D;       //!< Parameter range
  using Config         = ExtremaPC::Config;         //!< Settings
  using Status         = ExtremaPC::Status;         //!< State of result
  using SearchMode     = ExtremaPC::SearchMode;     //!< Needed extrema
  using ExtremumResult = ExtremaPC::ExtremumResult; //!< One extremum
  using Result         = ExtremaPC::Result;         //!< Extrema of query
  using Adaptor        = Adaptor3d_Curve;           //!< Curve
  using Point          = gp_Pnt;                    //!< Point
  using Vector         = gp_Vec;                    //!< Vector
  using Search         = Extrema_ExtPC;             //!< Search
  using Locator        = Extrema_LocateExtPC;       //!< Local search

  //! Parameter tolerance used if Config has none.
  static constexpr double THE_EXTREMA_TOLERANCE = ExtremaPC::THE_EXTREMA_TOLERANCE;

  //! Returns true if a tolerance of distance is finite and positive.
  //! @param[in] theTolerance tolerance of distance
  //! @return true if tolerance can be used
  static bool IsValidTolerance(const double theTolerance)
  {
    return ExtremaPC::IsValidTolerance(theTolerance);
  }

  //! Returns true if coordinates of a point are finite.
  //! @param[in] thePoint point
  //! @return true if point is finite
  static bool IsFinite(const Point& thePoint) { return ExtremaPC::IsFinitePoint(thePoint.XYZ()); }
};

//! Default implementation of ExtremaPC_Impl.
using ExtremaPC_DefaultImpl = ExtremaPC_GDefaultImpl<ExtremaPC_DefaultTraits>;

#endif // _ExtremaPC_DefaultImpl_HeaderFile
