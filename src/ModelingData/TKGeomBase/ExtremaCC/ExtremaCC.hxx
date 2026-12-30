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

#ifndef _ExtremaCC_HeaderFile
#define _ExtremaCC_HeaderFile

#include <gp_Pnt.hxx>
#include <MathUtils_Domain.hxx>
#include <NCollection_LinearVector.hxx>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

//! Common types of curve-curve extrema computation.
namespace ExtremaCC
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

//! Parameter ranges of both curves. Bounds can be infinite in sense of Precision.
struct Domain2D
{
  MathUtils::Domain1D Curve1; //!< Range of first curve
  MathUtils::Domain1D Curve2; //!< Range of second curve
};

//! Status of extrema computation.
enum class Status
{
  OK,                //!< Search is completed, there is at least one extremum
  NotDone,           //!< Curves are not given or search is not performed
  InfiniteSolutions, //!< Search is completed, at least one returned extremum is constant
  NoSolution,        //!< Search is completed, there are no extrema of requested kind
  InvalidInput,      //!< Tolerance, parameter range or configuration is not valid
  NumericalError     //!< A limit of Config was reached, some extrema can be missing
};

//! Search mode for extrema computation.
enum class SearchMode
{
  MinMax, //!< Find all stationary solutions, saddle points included
  Min,    //!< Find all local minima
  Max,    //!< Find all local maxima
  Nearest //!< Find one nearest solution, any one of solutions equal within tolerance
};

//! One extremum of distance between two curves.
//! A saddle point (minimum along one curve, maximum along other) has both flags unset.
struct ExtremumResult
{
  double Parameter1 = 0.0;       //!< Parameter on first curve
  double Parameter2 = 0.0;       //!< Parameter on second curve
  gp_Pnt Point1;                 //!< Point on first curve
  gp_Pnt Point2;                 //!< Point on second curve
  double SquareDistance = 0.0;   //!< Square distance between points
  bool   IsMinimum      = false; //!< True if this is a local minimum
  bool   IsMaximum      = false; //!< True if this is a local maximum
  bool   IsConstant     = false; //!< True if this is one pair of a stretch with constant distance
};

//! Result of extrema computation, not copyable.
struct Result
{
  ExtremaCC::Status Status = ExtremaCC::Status::NotDone; //!< Computation status

  //! Extrema sorted by parameter on first curve, then on second one.
  NCollection_LinearVector<ExtremumResult> Extrema;

  //! Square distance of parallel geometry, set even if no pair of points is found.
  std::optional<double> ConstantSquareDistance;

  Result() = default;

  Result(const Result&)            = delete;
  Result& operator=(const Result&) = delete;
  Result(Result&&)                 = default;
  Result& operator=(Result&&)      = default;

  //! Returns true if search is completed and number of solutions is finite, possibly zero.
  bool IsDone() const { return Status == Status::OK || Status == Status::NoSolution; }

  //! Returns true if at least one found extremum is constant.
  bool IsInfinite() const { return Status == Status::InfiniteSolutions; }

  //! Returns number of found extrema.
  size_t NbExt() const { return Extrema.Size(); }

  //! Returns extremum by 0-based index.
  //! @param[in] theIndex index from 0
  //! @return extremum
  const ExtremumResult& operator[](const size_t theIndex) const { return Extrema.Value(theIndex); }

  //! Returns index of extremum with least distance, or nullopt if there are no extrema.
  std::optional<size_t> MinIndex() const
  {
    std::optional<size_t> anIndex;
    for (size_t i = 0; i < Extrema.Size(); ++i)
    {
      if (!anIndex || Extrema[i].SquareDistance < Extrema[*anIndex].SquareDistance)
      {
        anIndex = i;
      }
    }
    return anIndex;
  }

  //! Returns index of extremum with greatest distance, or nullopt if there are no extrema.
  std::optional<size_t> MaxIndex() const
  {
    std::optional<size_t> anIndex;
    for (size_t i = 0; i < Extrema.Size(); ++i)
    {
      if (!anIndex || Extrema[i].SquareDistance > Extrema[*anIndex].SquareDistance)
      {
        anIndex = i;
      }
    }
    return anIndex;
  }

  //! Returns least square distance of extrema, or nullopt if there are no extrema.
  std::optional<double> MinSquareDistance() const
  {
    const std::optional<size_t> anIndex = MinIndex();
    return anIndex ? std::optional<double>(Extrema[*anIndex].SquareDistance) : std::nullopt;
  }

  //! Returns greatest square distance of extrema, or nullopt if there are no extrema.
  std::optional<double> MaxSquareDistance() const
  {
    const std::optional<size_t> anIndex = MaxIndex();
    return anIndex ? std::optional<double>(Extrema[*anIndex].SquareDistance) : std::nullopt;
  }

  //! Removes extrema, keeps allocated memory.
  void Clear()
  {
    Status = Status::NotDone;
    Extrema.Clear();
    ConstantSquareDistance.reset();
  }
};

//! Settings of search. Tolerance and limits must be positive.
struct Config
{
  //! Parameter tolerance. An extremum outside of range by less is moved to end of range.
  //! If empty, it is computed from 3D tolerance and speed of curve.
  std::optional<double> ParameterTolerance;

  //! Search may skip solutions of same distance.
  bool IsSingleSolution = false;

  //! Search may skip solutions farther than this distance. It must be finite and not negative.
  std::optional<double> MaxDistance;

  //! Number of pieces of both curves for which MaxNbCells is given.
  static constexpr size_t THE_NB_USUAL_PIECES = 100;

  //! Limit of examined pairs of curve parts, scaled up for more than THE_NB_USUAL_PIECES pieces.
  size_t MaxNbCells = 200000;

  //! Limit of polynomial pieces of curves other than lines, conics, splines and spline offsets.
  size_t MaxNbPieces = 2000;

  //! Limit of number of Newton iterations for one solution.
  uint32_t MaxNbIterations = 20;

  //! Two infinite conics are searched up to this distance, relative to their size and position.
  double InfiniteRangeFactor = 1.0e3;
};

} // namespace ExtremaCC

#endif // _ExtremaCC_HeaderFile
