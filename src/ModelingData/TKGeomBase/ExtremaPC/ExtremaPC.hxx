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

#ifndef _ExtremaPC_HeaderFile
#define _ExtremaPC_HeaderFile

#include <gp_Pnt.hxx>
#include <gp_XYZ.hxx>
#include <MathUtils_Domain.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>
#include <Standard_Macro.hxx>

#include <cmath>
#include <cstddef>
#include <optional>

//! @file ExtremaPC.hxx
//! @brief Common types and utilities for Point-Curve extrema computation.
//!
//! Common properties of results:
//! - Extrema are sorted by increasing parameter.
//! - Results belong to solver and are valid until its next call.
//! - Use one solver per thread.

namespace ExtremaPC
{

//! Default tolerance for root finding and distance comparison.
//! Used when no explicit tolerance is provided.
constexpr double THE_DEFAULT_TOLERANCE = Precision::Confusion();

//! Parameter tolerance equal to default of constructors of Extrema package classes.
constexpr double THE_EXTREMA_TOLERANCE = 1.0e-10;

//! Returns true if a 3D tolerance is finite and positive.
//! @param[in] theTolerance 3D tolerance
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

//! Returns true when all point coordinates are finite OCCT values.
//! @param[in] thePoint point
//! @return true if point is finite
inline bool IsFinitePoint(const gp_XYZ& thePoint)
{
  return std::isfinite(thePoint.X()) && !Precision::IsInfinite(thePoint.X())
         && std::isfinite(thePoint.Y()) && !Precision::IsInfinite(thePoint.Y())
         && std::isfinite(thePoint.Z()) && !Precision::IsInfinite(thePoint.Z());
}

//! Largest parameter tolerance derived from a 3D tolerance, except for a line.
constexpr double THE_PARAM_TOLERANCE = Precision::PConfusion();

//! 1D parameter domain for curves (alias for MathUtils::Domain1D).
using Domain1D = MathUtils::Domain1D;

//! Returns true when a finite domain spans an integral number of periods.
inline bool IsClosedPeriodicDomain(const Domain1D& theDomain, double thePeriod, double theTolerance)
{
  if (!theDomain.IsValid() || !std::isfinite(thePeriod) || thePeriod <= 0.0
      || !std::isfinite(theTolerance) || theTolerance < 0.0)
  {
    return false;
  }

  const double aNbPeriods = std::round(theDomain.Length() / thePeriod);
  return aNbPeriods >= 1.0 && std::abs(theDomain.Length() - aNbPeriods * thePeriod) <= theTolerance;
}

//! Returns true when a parameter can be evaluated as a finite endpoint.
inline bool IsFiniteParameter(double theParameter)
{
  return std::isfinite(theParameter) && !Precision::IsInfinite(theParameter);
}

//! Status of extrema computation.
enum class Status
{
  OK,                //!< Extrema are found
  NotDone,           //!< No curve is given or search is not performed
  InfiniteSolutions, //!< At least one returned extremum is a stretch of constant distance
  NoSolution,        //!< There are no extrema
  InvalidInput,      //!< Invalid tolerance, configuration, point or domain
  NumericalError     //!< A limit is reached, extrema can be missing
};

//! Kinds of extrema to find.
enum class SearchMode
{
  MinMax, //!< All extrema
  Min,    //!< Local minima
  Max,    //!< Local maxima
  Nearest //!< One minimum with smallest distance
};

//! Settings of a search. Default values fit all curves.
struct Config
{
  //! Tolerance of domain ends. Stationary points closer than this are moved to end.
  std::optional<double> ParameterTolerance;

  double SamplingTolerance = 1.0e-2; //!< Error of cells of a general curve relative to their size
  size_t MaxNbCells        = 20000;  //!< Cells of a general curve or parts of an offset cell
  size_t MaxDepth          = 50;     //!< Halvings of an interval while roots are separated
  size_t MaxNbIterations   = 200;    //!< Iterations for one root
  size_t MaxCuspDepth      = 16;     //!< Halvings of a planar offset cell while cusps are separated
  size_t MaxNbCuspParts    = 512;    //!< Parts of a planar offset cell, then a general way is used

  //! Returns true if all values can be used.
  Standard_EXPORT bool IsValid() const;

  //! Returns default settings with a given parameter tolerance.
  //! @param[in] theTolerance parameter tolerance, not negative
  //! @return settings
  static Config FromTolerance(const double theTolerance)
  {
    Config aConfig;
    aConfig.ParameterTolerance = theTolerance;
    return aConfig;
  }
};

//! One extremum of a 3D or 2D curve.
template <class PointType>
struct Extremum
{
  double    Parameter = 0.0;        //!< Parameter on curve
  PointType Point;                  //!< Curve point at parameter
  double    SquareDistance = 0.0;   //!< Squared distance to query point
  bool      IsMinimum      = false; //!< True if it is a local minimum
  bool      IsMaximum      = false; //!< True if it is a local maximum
  //! True if distance is constant around parameter. Flags tell how distance continues outside.
  bool IsConstant = false;
};

//! Extrema of one query on a 3D or 2D curve.
template <class PointType>
struct ExtremaList
{
  ExtremaPC::Status Status = ExtremaPC::Status::NotDone; //!< Status of search
  NCollection_LinearVector<Extremum<PointType>> Extrema; //!< Extrema by increasing parameter

  ExtremaList()                                  = default;
  ExtremaList(const ExtremaList&)                = delete;
  ExtremaList& operator=(const ExtremaList&)     = delete;
  ExtremaList(ExtremaList&&) noexcept            = default;
  ExtremaList& operator=(ExtremaList&&) noexcept = default;

  //! Returns true if search completed and has no constant stretch.
  bool IsDone() const
  {
    return Status == ExtremaPC::Status::OK || Status == ExtremaPC::Status::NoSolution;
  }

  //! Returns true if a stretch of constant distance is found.
  bool IsInfinite() const { return Status == ExtremaPC::Status::InfiniteSolutions; }

  //! Returns number of extrema.
  size_t NbExt() const { return Extrema.Size(); }

  //! Returns an extremum by its index from 0.
  //! @param[in] theIndex index from 0
  //! @return extremum
  const Extremum<PointType>& operator[](size_t theIndex) const { return Extrema.Value(theIndex); }

  //! Returns index of nearest extremum, or empty if there are none.
  std::optional<size_t> MinIndex() const
  {
    return extremeIndex(
      [](const double theLeft, const double theRight) { return theLeft < theRight; });
  }

  //! Returns index of farthest extremum, or empty if there are none.
  std::optional<size_t> MaxIndex() const
  {
    return extremeIndex(
      [](const double theLeft, const double theRight) { return theLeft > theRight; });
  }

  //! Returns squared distance of nearest extremum, or empty if there are none.
  std::optional<double> MinSquareDistance() const { return squareDistance(MinIndex()); }

  //! Returns squared distance of farthest extremum, or empty if there are none.
  std::optional<double> MaxSquareDistance() const { return squareDistance(MaxIndex()); }

  //! Clears result for reuse and keeps allocated memory.
  void Clear()
  {
    Status = ExtremaPC::Status::NotDone;
    Extrema.Clear();
  }

private:
  //! Returns first extremum whose squared distance is before all others by a comparison.
  template <class Comparison>
  std::optional<size_t> extremeIndex(const Comparison& theIsBefore) const
  {
    std::optional<size_t> aBest;
    for (size_t anIndex = 0; anIndex < Extrema.Size(); ++anIndex)
    {
      if (!aBest.has_value()
          || theIsBefore(Extrema[anIndex].SquareDistance, Extrema[*aBest].SquareDistance))
      {
        aBest = anIndex;
      }
    }
    return aBest;
  }

  //! Returns squared distance of an extremum if there is one.
  std::optional<double> squareDistance(const std::optional<size_t>& theIndex) const
  {
    return theIndex.has_value() ? std::make_optional(Extrema[*theIndex].SquareDistance)
                                : std::nullopt;
  }
};

//! One extremum of a 3D curve.
using ExtremumResult = Extremum<gp_Pnt>;

//! Extrema of one query on a 3D curve.
using Result = ExtremaList<gp_Pnt>;

} // namespace ExtremaPC

#endif // _ExtremaPC_HeaderFile
