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

#ifndef _ExtremaPC2d_HeaderFile
#define _ExtremaPC2d_HeaderFile

#include <ExtremaPC.hxx>
#include <gp_Pnt2d.hxx>
#include <MathUtils_Domain.hxx>
#include <Precision.hxx>

#include <cmath>
#include <optional>

//! @file ExtremaPC2d.hxx
//! @brief Common types and utilities for 2D Point-Curve extrema computation.
//!
//! Results have properties listed in ExtremaPC.hxx.

namespace ExtremaPC2d
{

//! Default tolerance for root finding and distance comparison.
constexpr double THE_DEFAULT_TOLERANCE = Precision::Confusion();

//! Largest parameter tolerance derived from a tolerance of distance, except for a line.
constexpr double THE_PARAM_TOLERANCE = Precision::PConfusion();

//! Parameter tolerance equal to default of constructors of Extrema package classes.
constexpr double THE_EXTREMA_TOLERANCE = 1.0e-10;

//! Returns true if a tolerance of distance is finite and positive.
//! @param[in] theTolerance tolerance of distance
//! @return true if tolerance can be used
inline bool IsValidTolerance(const double theTolerance)
{
  return std::isfinite(theTolerance) && theTolerance > 0.0;
}

//! Returns true if a parameter tolerance is not set, or is finite and not negative.
//! @param[in] theTolerance parameter tolerance of a Config
//! @return true if tolerance can be used
inline bool IsValidParameterTolerance(const std::optional<double>& theTolerance)
{
  return !theTolerance.has_value() || (std::isfinite(*theTolerance) && *theTolerance >= 0.0);
}

//! Returns true when a parameter can be evaluated as a finite endpoint.
//! @param[in] theParameter curve parameter
//! @return true if parameter is finite
inline bool IsFiniteParameter(const double theParameter)
{
  return std::isfinite(theParameter) && !Precision::IsInfinite(theParameter);
}

//! Returns true when a finite domain spans an integral number of periods.
//! @param[in] theDomain parameter range
//! @param[in] thePeriod period of curve
//! @param[in] theTolerance parameter tolerance
//! @return true if range is closed
inline bool IsClosedPeriodicDomain(const MathUtils::Domain1D& theDomain,
                                   const double               thePeriod,
                                   const double               theTolerance)
{
  if (!theDomain.IsValid() || !std::isfinite(thePeriod) || thePeriod <= 0.0
      || !std::isfinite(theTolerance) || theTolerance < 0.0)
  {
    return false;
  }

  const double aNbPeriods = std::round(theDomain.Length() / thePeriod);
  return aNbPeriods >= 1.0 && std::abs(theDomain.Length() - aNbPeriods * thePeriod) <= theTolerance;
}

//! Returns true when all point coordinates are finite OCCT values.
//! @param[in] thePoint point
//! @return true if point is finite
inline bool IsFinitePoint(const gp_Pnt2d& thePoint)
{
  return IsFiniteParameter(thePoint.X()) && IsFiniteParameter(thePoint.Y());
}

//! 1D parameter domain for curves.
using Domain1D = ExtremaPC::Domain1D;

//! Status of extrema computation.
using Status = ExtremaPC::Status;

//! Kinds of extrema to find.
using SearchMode = ExtremaPC::SearchMode;

//! Settings of a search.
using Config = ExtremaPC::Config;

//! One extremum of a 2D curve.
using ExtremumResult = ExtremaPC::Extremum<gp_Pnt2d>;

//! Extrema of one query on a 2D curve.
using Result = ExtremaPC::ExtremaList<gp_Pnt2d>;

} // namespace ExtremaPC2d

#endif // _ExtremaPC2d_HeaderFile
