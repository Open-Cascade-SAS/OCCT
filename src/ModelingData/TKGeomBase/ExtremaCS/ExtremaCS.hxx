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

#ifndef _ExtremaCS_HeaderFile
#define _ExtremaCS_HeaderFile

#include <gp_Pnt.hxx>
#include <MathUtils_Domain.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

//! Common types of extrema between a curve C(t) and a surface S(u, v).
//!
//! An extremum has segment between points perpendicular to curve and surface, or zero distance.
//! On domain bounds it is a local minimum or maximum among domain points.
namespace ExtremaCS
{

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

//! Default 3D tolerance.
constexpr double THE_DEFAULT_TOLERANCE = Precision::Confusion();

//! Parameter ranges of curve and surface. Bounds can be infinite in sense of Precision.
struct Domain3D
{
  MathUtils::Domain1D Curve;    //!< Range of curve parameter
  MathUtils::Domain1D SurfaceU; //!< Range of surface parameter U
  MathUtils::Domain1D SurfaceV; //!< Range of surface parameter V
};

//! Status of extrema computation.
enum class Status
{
  OK,                //!< Search is complete, at least one extremum is found
  NotDone,           //!< No geometry is given or no search is performed
  InfiniteSolutions, //!< Search is complete, at least one returned entry is constant
  NoSolution,        //!< Search is complete, there are no needed extrema
  InvalidInput,      //!< Tolerance, domain or configuration is not valid
  NumericalError     //!< A limit is reached, extrema can be missing
};

//! Which extrema are searched.
enum class SearchMode
{
  MinMax, //!< All stationary solutions, saddle points included
  Min,    //!< All local minima
  Max,    //!< All local maxima
  Nearest //!< One solution with smallest distance, any of equal ones
};

//! One extremum. A saddle point is neither minimum nor maximum.
struct ExtremumResult
{
  double ParameterOnCurve    = 0.0; //!< Parameter t
  double ParameterOnSurfaceU = 0.0; //!< Parameter u
  double ParameterOnSurfaceV = 0.0; //!< Parameter v
  gp_Pnt PointOnCurve;              //!< Point C(t)
  gp_Pnt PointOnSurface;            //!< Point S(u, v)
  double SquareDistance = 0.0;      //!< Square distance between both points
  bool   IsMinimum      = false;    //!< Local minimum in all parameters of domain
  bool   IsMaximum      = false;    //!< Local maximum in all parameters of domain
  bool   IsConstant     = false;    //!< One of a continuous set of solutions with equal distance
};

//! Found extrema, sorted by t, then by u and v.
struct Result
{
  ExtremaCS::Status                        Status = ExtremaCS::Status::NotDone; //!< Status
  NCollection_LinearVector<ExtremumResult> Extrema;                             //!< Extrema

  //! Square distance of parallel geometry, set even if no pair of points is found.
  std::optional<double> ConstantSquareDistance;

  Result()                         = default;
  Result(const Result&)            = delete;
  Result& operator=(const Result&) = delete;
  Result(Result&&)                 = default;
  Result& operator=(Result&&)      = default;

  //! Returns true if search is complete and has a finite number of extrema, possibly none.
  bool IsDone() const { return Status == Status::OK || Status == Status::NoSolution; }

  //! Returns true if at least one entry is constant.
  bool IsInfinite() const { return Status == Status::InfiniteSolutions; }

  //! Returns number of extrema.
  size_t NbExt() const { return Extrema.Size(); }

  //! Returns extremum with given 0-based index.
  //! @param[in] theIndex index from 0
  //! @return extremum
  const ExtremumResult& operator[](const size_t theIndex) const { return Extrema.Value(theIndex); }

  //! Returns 0-based index of nearest extremum, empty if there are no extrema.
  std::optional<size_t> MinIndex() const
  {
    std::optional<size_t> aFound;
    for (size_t i = 0; i < Extrema.Size(); ++i)
    {
      if (!aFound.has_value() || Extrema[i].SquareDistance < Extrema[*aFound].SquareDistance)
      {
        aFound = i;
      }
    }
    return aFound;
  }

  //! Returns 0-based index of farthest extremum, empty if there are no extrema.
  std::optional<size_t> MaxIndex() const
  {
    std::optional<size_t> aFound;
    for (size_t i = 0; i < Extrema.Size(); ++i)
    {
      if (!aFound.has_value() || Extrema[i].SquareDistance > Extrema[*aFound].SquareDistance)
      {
        aFound = i;
      }
    }
    return aFound;
  }

  //! Returns smallest square distance, empty if there are no extrema.
  std::optional<double> MinSquareDistance() const
  {
    const std::optional<size_t> anIndex = MinIndex();
    return anIndex.has_value() ? std::optional<double>(Extrema[*anIndex].SquareDistance)
                               : std::nullopt;
  }

  //! Returns largest square distance, empty if there are no extrema.
  std::optional<double> MaxSquareDistance() const
  {
    const std::optional<size_t> anIndex = MaxIndex();
    return anIndex.has_value() ? std::optional<double>(Extrema[*anIndex].SquareDistance)
                               : std::nullopt;
  }

  //! Removes all extrema and keeps allocated memory.
  void Clear()
  {
    Status = ExtremaCS::Status::NotDone;
    Extrema.Clear();
    ConstantSquareDistance.reset();
  }
};

//! Settings of search which rarely need a change.
struct Config
{
  //! Tolerance of parameters. If it is empty, it follows from 3D tolerance and speed of curve.
  std::optional<double> ParameterTolerance;
  //! Extrema with a larger distance are not needed. A small value makes search faster.
  std::optional<double> MaxDistance;
  //! Limit of examined (curve part, surface part) pairs and a twentieth of surface evaluations.
  uint32_t MaxNbPairs = 100000;
  //! Largest searched parameter of an infinite curve against an infinite non-elementary surface.
  double MaxCurveParameter = 1.0e4;
  //! Factor (at least 1) of estimated third derivative bounds of non-polynomial general geometry.
  double DerivativeSafety = 1.5;
  //! Search from samples only. Surface data is kept while surface and ranges do not change.
  bool IsSampledSearch = false;
};

} // namespace ExtremaCS

#endif // _ExtremaCS_HeaderFile
