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

#ifndef _ExtremaPS_HeaderFile
#define _ExtremaPS_HeaderFile

#include <Adaptor3d_Surface.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <MathUtils_Domain.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>
#include <Standard_Macro.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

//! @file ExtremaPS.hxx
//! @brief Types shared by point-surface extrema solvers.
//!
//! `Perform()` returns stationary points inside domain (seam and pole are inside).
//! `PerformWithEndpoints()` adds local extrema of closed domain on its boundary.
//!
//! A domain of one point is only solution with boundary. Other zero lengths are invalid.
//!
//! Solutions are sorted by U, then V. A constant curve or region is one solution.
//! Results are valid until next call. Use one solver per thread.
namespace ExtremaPS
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

//! Rectangular U/V parameter domain.
struct Domain2D
{
  double UMin = 0.0; //!< Lower U bound
  double UMax = 0.0; //!< Upper U bound
  double VMin = 0.0; //!< Lower V bound
  double VMax = 0.0; //!< Upper V bound

  //! Creates domain [0, 0] x [0, 0].
  constexpr Domain2D() = default;

  //! Creates domain from bounds.
  //! @param[in] theUMin first U parameter
  //! @param[in] theUMax last U parameter
  //! @param[in] theVMin first V parameter
  //! @param[in] theVMax last V parameter
  constexpr Domain2D(const double theUMin,
                     const double theUMax,
                     const double theVMin,
                     const double theVMax)
      : UMin(theUMin),
        UMax(theUMax),
        VMin(theVMin),
        VMax(theVMax)
  {
  }

  //! Creates domain from U and V intervals.
  //! @param[in] theU U interval
  //! @param[in] theV V interval
  constexpr Domain2D(const MathUtils::Domain1D& theU, const MathUtils::Domain1D& theV)
      : Domain2D(theU.Min, theU.Max, theV.Min, theV.Max)
  {
  }

  //! Returns U interval.
  constexpr MathUtils::Domain1D U() const { return {UMin, UMax}; }

  //! Returns V interval.
  constexpr MathUtils::Domain1D V() const { return {VMin, VMax}; }

  //! Returns length of U interval.
  constexpr double ULength() const { return UMax - UMin; }

  //! Returns length of V interval.
  constexpr double VLength() const { return VMax - VMin; }

  //! Returns true if both intervals have zero length.
  bool IsPoint() const { return U().IsFinite() && V().IsFinite() && UMin == UMax && VMin == VMax; }

  //! Returns true if both intervals have positive length. OCCT infinite values are allowed.
  bool IsValid() const
  {
    return U().IsValid() && V().IsValid() && ULength() > 0.0 && VLength() > 0.0;
  }

  //! Returns true if U interval has length of a period or more.
  //! @param[in] thePeriod period
  //! @param[in] theTol parameter tolerance
  //! @return true if period is covered
  bool IsUFullPeriod(const double thePeriod, const double theTol = Precision::PConfusion()) const
  {
    return ULength() >= thePeriod - theTol;
  }

  //! Returns true if V interval has length of a period or more.
  //! @param[in] thePeriod period
  //! @param[in] theTol parameter tolerance
  //! @return true if period is covered
  bool IsVFullPeriod(const double thePeriod, const double theTol = Precision::PConfusion()) const
  {
    return VLength() >= thePeriod - theTol;
  }

  //! Returns true if no bound is infinite.
  bool IsFinite() const { return IsValid() && U().IsFinite() && V().IsFinite(); }
};

//! Status of extrema computation.
enum class Status
{
  OK,                //!< Finite number of solutions is found
  NotDone,           //!< No computation, or solver without surface
  InfiniteSolutions, //!< At least one solution is a set of points with constant distance
  NoSolution,        //!< Domain has no solution of requested kind
  InvalidInput,      //!< Invalid point, tolerance, configuration or parameter domain
  NumericalError     //!< A limit was reached, solutions can be missing
};

//! Selects which solutions are returned.
enum class SearchMode
{
  MinMax, //!< All stationary points: minima, maxima and saddle points
  Min,    //!< All local minima
  Max,    //!< All local maxima
  Nearest //!< Only nearest minimum, fastest mode
};

//! Limits and tolerances of a solver.
struct Config
{
  //! Tolerance of U and V at domain bounds, derived from 3D tolerance if not set.
  std::optional<double> ToleranceU;
  std::optional<double> ToleranceV;

  uint32_t MaxIterations = 50;      //!< Limit of refinement steps for one candidate
  uint32_t MaxDivisions  = 24;      //!< Limit of divisions of one grid cell in two parts
  uint32_t MaxPatches    = 20000;   //!< Limit of divisions of one curve
  uint32_t MaxPoints     = 9000000; //!< Limit of points evaluated in a surface search
  uint32_t NbCells       = 0; //!< Grid cells in one smooth interval, 256 at most, 0 for automatic
  double   CellMargin    = 0.15;  //!< Extension of a cell in a candidate test, in its half sizes
  bool     IsTreeSearch  = false; //!< Samples are searched by a tree

  //! Returns true if all values are in valid ranges.
  Standard_EXPORT bool IsValid() const;

  //! Returns default settings with given parameter tolerances.
  //! @param[in] theToleranceU tolerance of U, not negative
  //! @param[in] theToleranceV tolerance of V, not negative
  //! @return settings
  static Config FromTolerances(const double theToleranceU, const double theToleranceV)
  {
    Config aConfig;
    aConfig.ToleranceU = theToleranceU;
    aConfig.ToleranceV = theToleranceV;
    return aConfig;
  }
};

//! One solution.
struct ExtremumResult
{
  double U = 0.0;                //!< U parameter on surface
  double V = 0.0;                //!< V parameter on surface
  gp_Pnt Point;                  //!< Point on surface at (U, V)
  double SquareDistance = 0.0;   //!< Square distance from query point
  bool   IsMinimum      = false; //!< Local minimum
  bool   IsMaximum      = false; //!< Local maximum, saddle point has neither flag
  bool   IsConstant     = false; //!< One point of a curve or a region with constant distance

  //! Returns UV parameters as gp_Pnt2d.
  gp_Pnt2d UV() const { return gp_Pnt2d(U, V); }
};

//! Result of extrema computation.
//! It is not copyable: Perform() returns a reference to storage reused by next query.
struct Result
{
  ExtremaPS::Status Status = ExtremaPS::Status::NotDone; //!< Computation status

  NCollection_LinearVector<ExtremumResult> Extrema; //!< Solutions by increasing U, then V

  Result() = default;

  Result(const Result&)            = delete;
  Result& operator=(const Result&) = delete;
  Result(Result&&)                 = default;
  Result& operator=(Result&&)      = default;

  //! Returns true if a finite search completed, including a search with no solutions.
  bool IsDone() const
  {
    return Status == ExtremaPS::Status::OK || Status == ExtremaPS::Status::NoSolution;
  }

  //! Returns true if some solution is a set of points with constant distance.
  bool IsInfinite() const { return Status == ExtremaPS::Status::InfiniteSolutions; }

  //! Returns number of solutions. Set of points with constant distance is one solution.
  size_t NbExt() const { return Extrema.Size(); }

  //! Returns solution by 0-based index.
  //! @param[in] theIndex index from 0
  //! @return extremum
  const ExtremumResult& operator[](const size_t theIndex) const { return Extrema.Value(theIndex); }

  //! Returns index of closest solution, or empty if there are none.
  Standard_EXPORT std::optional<size_t> MinIndex() const;

  //! Returns index of farthest solution, or empty if there are none.
  Standard_EXPORT std::optional<size_t> MaxIndex() const;

  //! Returns smallest square distance, or empty if there are no solutions.
  Standard_EXPORT std::optional<double> MinSquareDistance() const;

  //! Returns largest square distance, or empty if there are no solutions.
  Standard_EXPORT std::optional<double> MaxSquareDistance() const;

  //! Returns solution with parameters nearest to given ones.
  //! @param[in] theU U parameter
  //! @param[in] theV V parameter
  //! @param[in] thePeriodU period of U or 0
  //! @param[in] thePeriodV period of V or 0
  //! @return solution, or empty
  Standard_EXPORT std::optional<ExtremumResult> NearestTo(const double theU,
                                                          const double theV,
                                                          const double thePeriodU,
                                                          const double thePeriodV) const;

  //! Removes data and keeps allocated memory.
  Standard_EXPORT void Clear();

  //! Keeps solutions of mode, sorts them by parameters and sets status.
  //! @param[in] theMode requested kind of solutions
  //! @param[in] theIsComplete false if a limit was reached
  Standard_EXPORT void Finish(const SearchMode theMode, const bool theIsComplete = true);

  //! Sets result for a domain of one point.
  //! @param[in] theQuery query point
  //! @param[in] theDomain domain of one point
  //! @param[in] thePoint point of surface
  //! @param[in] theWithBoundary true to return point, which is a minimum and a maximum
  //!            otherwise there is no solution
  Standard_EXPORT void SetPoint(const gp_Pnt&   theQuery,
                                const Domain2D& theDomain,
                                const gp_Pnt&   thePoint,
                                const bool      theWithBoundary);
};

//! Nearest point which was examined by a search in a closed finite domain.
//! Such a domain always has a nearest point, even if all candidates are rejected.
class NearestPoint
{
public:
  //! Removes point.
  void Clear() { myPoint.reset(); }

  //! Keeps a point if it is nearer than known one.
  //! @param[in] theQuery query point
  //! @param[in] theU U parameter
  //! @param[in] theV V parameter
  //! @param[in] thePoint point
  void Add(const gp_XYZ& theQuery, const double theU, const double theV, const gp_XYZ& thePoint)
  {
    const double aSquare = (thePoint - theQuery).SquareModulus();
    if (!myPoint || aSquare < myPoint->SquareDistance)
    {
      myPoint = ExtremumResult{theU, theV, gp_Pnt(thePoint), aSquare, true, false, false};
    }
  }

  //! Adds point to solutions if all minima are farther. Called before Result::Finish().
  //! @param[in] theQuery query point
  //! @param[in] theTol 3D tolerance, solution within it is moved to point
  //! @param[in,out] theResult found solutions
  Standard_EXPORT void Complete(const gp_XYZ& theQuery,
                                const double  theTol,
                                Result&       theResult) const;

private:
  std::optional<ExtremumResult> myPoint; //!< Nearest point, empty if nothing was examined
};

//! Checks input of a query.
inline bool IsValidQuery(const gp_Pnt& thePoint, const double theTolerance)
{
  return Precision::IsFinite(thePoint.X()) && Precision::IsFinite(thePoint.Y())
         && Precision::IsFinite(thePoint.Z()) && IsValidTolerance(theTolerance);
}

//! Limits a tolerance to 1% of geometry size.
//! @param[in] theTolerance requested tolerance
//! @param[in] theSize size in same units, zero or infinite for no limit
inline double LimitTolerance(const double theTolerance, const double theSize)
{
  return theSize > 0.0 ? std::min(theTolerance, 0.01 * theSize) : theTolerance;
}

//! Moves a periodic parameter into domain.
//! A parameter outside by no more than tolerance is clamped.
//! @param[in,out] theParam parameter, changed only on success
//! @param[in] theDomain admissible interval
//! @param[in] thePeriod period, or 0 for a parameter without period
//! @param[in] theTolerance tolerance at bounds
//! @return false if domain has no equivalent parameter
Standard_EXPORT bool AdjustToDomain(double&                    theParam,
                                    const MathUtils::Domain1D& theDomain,
                                    const double               thePeriod,
                                    const double               theTolerance);

//! Returns mode for a caller which needs nearest point only.
inline SearchMode MinimumSearchMode(const Adaptor3d_Surface& theSurface)
{
  return theSurface.GetType() <= GeomAbs_Torus ? SearchMode::MinMax : SearchMode::Min;
}

} // namespace ExtremaPS

#endif // _ExtremaPS_HeaderFile
