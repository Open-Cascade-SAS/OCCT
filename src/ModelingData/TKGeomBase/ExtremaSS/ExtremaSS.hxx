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

#ifndef _ExtremaSS_HeaderFile
#define _ExtremaSS_HeaderFile

#include <gp_Pnt.hxx>
#include <MathUtils_Domain.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

//! @file ExtremaSS.hxx
//! @brief Common types of surface/surface extrema.

namespace ExtremaSS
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

//! Status of extrema computation.
enum class Status
{
  OK,                //!< Finite number of extrema is found
  NotDone,           //!< Surfaces are not set or computation is not performed
  InfiniteSolutions, //!< At least one returned extremum is constant, for example parallel planes
  NoSolution,        //!< Search is completed, there are no extrema in domain
  InvalidInput,      //!< Tolerance, domain or configuration is not valid
  NumericalError     //!< A limit is reached or a surface fails, some extrema can be missing
};

//! Kinds of extrema to find.
enum class SearchMode
{
  MinMax, //!< All extrema: local minima, local maxima and saddles (both flags are false)
  Min,    //!< All local minima
  Max,    //!< All local maxima
  Nearest //!< One nearest local minimum, any of equal ones, fastest mode
};

//! Rectangular parameter domain of one surface. Bounds can be infinite in sense of Precision.
struct Domain2D
{
  MathUtils::Domain1D U; //!< Range of U
  MathUtils::Domain1D V; //!< Range of V

  //! Empty domain.
  constexpr Domain2D() = default;

  //! Domain from bounds.
  //! @param[in] theUMin first U parameter
  //! @param[in] theUMax last U parameter
  //! @param[in] theVMin first V parameter
  //! @param[in] theVMax last V parameter
  constexpr Domain2D(const double theUMin,
                     const double theUMax,
                     const double theVMin,
                     const double theVMax)
      : U(theUMin, theUMax),
        V(theVMin, theVMax)
  {
  }
};

//! Parameter domains of both surfaces.
struct Domain4D
{
  Domain2D Domain1; //!< Domain of surface 1
  Domain2D Domain2; //!< Domain of surface 2
};

//! Limits of numerical search. Elementary pairs do not use them.
struct Config
{
  //! Largest turn of tangents in a cell, in radians, which allows a local solver to start.
  double FlatAngle = 0.25;
  //! Number of angular cells per full turn.
  uint32_t NbAngularCells = 6;
  //! Number of cells per C2 interval of a surface of unknown type.
  uint32_t NbGeneralCells = 4;
  //! Limit of examined cells or cell pairs of one search. Status is NumericalError then.
  size_t MaxNbPairs = 3500000;
  //! Same limit for one retry of all extrema if nearest pair search is slow, 0 disables.
  size_t MaxNbSecondPairs = 400000;
  //! Largest number of cells in one search of nearest points for a cell, 0 disables.
  size_t MaxNbFeet = 2048;
  //! Largest number of cells in such searches without success before they are not tried any more.
  size_t MaxNbLostFeet = 20000;
  //! Largest number of bisections of one cell.
  uint32_t MaxDepth = 48;
  //! Largest number of iterations of a local solver.
  uint32_t MaxNbIterations = 50;
  //! Largest number of C0 lines and seams which a local search can cross.
  uint32_t MaxNbCrossings = 32;
  //! Extrema outside of a domain by not more than this are moved to its bound.
  //! If empty, it is 3D tolerance divided by speed of surface along parameter.
  std::optional<double> ParameterTolerance;
};

//! One extremum.
struct ExtremumResult
{
  double U1 = 0.0;               //!< U parameter on surface 1
  double V1 = 0.0;               //!< V parameter on surface 1
  double U2 = 0.0;               //!< U parameter on surface 2
  double V2 = 0.0;               //!< V parameter on surface 2
  gp_Pnt Point1;                 //!< Point on surface 1
  gp_Pnt Point2;                 //!< Point on surface 2
  double SquareDistance = 0.0;   //!< Square distance between points
  bool   IsMinimum      = false; //!< True for local minimum
  bool   IsMaximum      = false; //!< True for local maximum
  bool   IsConstant     = false; //!< True for one of infinitely many connected equal extrema
};

//! Extrema in order of increasing U1, then V1, U2 and V2.
struct Result
{
  ExtremaSS::Status                        Status = ExtremaSS::Status::NotDone; //!< Status
  NCollection_LinearVector<ExtremumResult> Extrema;                             //!< Extrema

  //! Square distance of parallel geometry, set even if no pair of points is found.
  std::optional<double> ConstantSquareDistance;

  Result()                             = default;
  Result(const Result&)                = delete;
  Result& operator=(const Result&)     = delete;
  Result(Result&&) noexcept            = default;
  Result& operator=(Result&&) noexcept = default;

  //! Returns true if search is completed and number of extrema is finite, possibly zero.
  bool IsDone() const { return Status == Status::OK || Status == Status::NoSolution; }

  //! Returns true if at least one extremum is constant.
  bool IsInfinite() const { return Status == Status::InfiniteSolutions; }

  //! Returns number of extrema.
  size_t NbExt() const { return Extrema.Size(); }

  //! Returns extremum by 0-based index.
  //! @param[in] theIndex index from 0
  //! @return extremum
  const ExtremumResult& operator[](const size_t theIndex) const { return Extrema.Value(theIndex); }

  //! Returns index of nearest extremum, empty if there are no extrema.
  std::optional<size_t> MinIndex() const
  {
    std::optional<size_t> aFound;
    for (size_t anIndex = 0; anIndex < Extrema.Size(); ++anIndex)
    {
      if (!aFound || Extrema[anIndex].SquareDistance < Extrema[*aFound].SquareDistance)
      {
        aFound = anIndex;
      }
    }
    return aFound;
  }

  //! Returns index of farthest extremum, empty if there are no extrema.
  std::optional<size_t> MaxIndex() const
  {
    std::optional<size_t> aFound;
    for (size_t anIndex = 0; anIndex < Extrema.Size(); ++anIndex)
    {
      if (!aFound || Extrema[anIndex].SquareDistance > Extrema[*aFound].SquareDistance)
      {
        aFound = anIndex;
      }
    }
    return aFound;
  }

  //! Returns least square distance, empty if there are no extrema.
  std::optional<double> MinSquareDistance() const
  {
    const std::optional<size_t> anIndex = MinIndex();
    return anIndex ? std::optional<double>(Extrema[*anIndex].SquareDistance) : std::nullopt;
  }

  //! Returns largest square distance, empty if there are no extrema.
  std::optional<double> MaxSquareDistance() const
  {
    const std::optional<size_t> anIndex = MaxIndex();
    return anIndex ? std::optional<double>(Extrema[*anIndex].SquareDistance) : std::nullopt;
  }

  //! Removes extrema and keeps memory.
  void Clear()
  {
    Status = Status::NotDone;
    Extrema.Clear();
    ConstantSquareDistance.reset();
  }
};

} // namespace ExtremaSS

#endif // _ExtremaSS_HeaderFile
