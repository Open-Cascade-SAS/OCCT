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

#ifndef _ExtremaPC2d_Solver_HeaderFile
#define _ExtremaPC2d_Solver_HeaderFile

#include <ExtremaPC2d.hxx>
#include <Precision.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>
#include <Standard_Macro.hxx>

#include <array>
#include <optional>

class Adaptor2d_Curve2d;
class Geom2d_Curve;
class ExtremaPC2d_Impl;

//! Extrema between a point and a 2D curve.
//!
//! Algorithm is taken from ExtremaPC2d_Factory at creation. Set geometry once, run many queries.
//!
//! Keeps shallow copies of adaptors. Results are valid until next call. Use one object per thread.
//!
//! @code
//! ExtremaPC2d_Solver anExtrema(aCurve);
//! const ExtremaPC2d::Result& aResult =
//!   anExtrema.Perform(aPoint, Precision::Confusion(), ExtremaPC2d::SearchMode::Nearest);
//! if (aResult.NbExt() > 0)
//! {
//!   const double aSquareDistance = aResult[0].SquareDistance;
//! }
//! @endcode
class ExtremaPC2d_Solver
{
public:
  DEFINE_STANDARD_ALLOC

  //! Creates an object without geometry, with algorithm of current factory.
  Standard_EXPORT ExtremaPC2d_Solver();

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  Standard_EXPORT explicit ExtremaPC2d_Solver(const Adaptor2d_Curve2d& theCurve);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  //! @param[in] theUMin first U parameter
  //! @param[in] theUMax last U parameter
  Standard_EXPORT ExtremaPC2d_Solver(const Adaptor2d_Curve2d& theCurve,
                                     const double             theUMin,
                                     const double             theUMax);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  Standard_EXPORT explicit ExtremaPC2d_Solver(const occ::handle<Geom2d_Curve>& theCurve);

  ExtremaPC2d_Solver(const ExtremaPC2d_Solver&)            = delete;
  ExtremaPC2d_Solver& operator=(const ExtremaPC2d_Solver&) = delete;

  //! Takes algorithm and data of another object, which can only be assigned or destroyed then.
  //! @param[in] theOther object to move from
  Standard_EXPORT                     ExtremaPC2d_Solver(ExtremaPC2d_Solver&& theOther) noexcept;
  Standard_EXPORT ExtremaPC2d_Solver& operator=(ExtremaPC2d_Solver&& theOther) noexcept;

  Standard_EXPORT ~ExtremaPC2d_Solver();

  //! Sets a curve with range of adaptor.
  //! @param[in] theCurve curve
  Standard_EXPORT void Initialize(const Adaptor2d_Curve2d& theCurve);

  //! Sets a curve and its range.
  //! @param[in] theCurve curve
  //! @param[in] theUMin lower parameter
  //! @param[in] theUMax upper parameter
  Standard_EXPORT void Initialize(const Adaptor2d_Curve2d& theCurve,
                                  const double             theUMin,
                                  const double             theUMax);

  //! Returns true if a curve is set.
  Standard_EXPORT bool IsInitialized() const;

  //! Returns range, valid if IsInitialized() is true.
  Standard_EXPORT ExtremaPC2d::Domain1D Domain() const;

  //! Changes range.
  //! @param[in] theUMin lower parameter
  //! @param[in] theUMax upper parameter
  Standard_EXPORT void SetDomain(const double theUMin, const double theUMax);

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  Standard_EXPORT void SetConfig(const ExtremaPC2d::Config& theConfig);

  //! Returns limits and tolerances of search.
  //! @return settings
  Standard_EXPORT const ExtremaPC2d::Config& GetConfig() const;

  //! Finds extrema inside of domain.
  //! @param[in] thePoint query point
  //! @param[in] theTol tolerance of distance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaPC2d::Result& Perform(
    const gp_Pnt2d&               thePoint,
    const double                  theTol  = Precision::Confusion(),
    const ExtremaPC2d::SearchMode theMode = ExtremaPC2d::SearchMode::MinMax) const;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] thePoint query point
  //! @param[in] theTol tolerance of distance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaPC2d::Result& PerformWithEndpoints(
    const gp_Pnt2d&               thePoint,
    const double                  theTol  = Precision::Confusion(),
    const ExtremaPC2d::SearchMode theMode = ExtremaPC2d::SearchMode::MinMax) const;

  //! Finds an interior extremum near a start parameter.
  //! @param[in] thePoint query point
  //! @param[in] theU start parameter
  //! @param[in] theTol tolerance of distance
  //! @param[in] theMode needed extrema
  //! @return extremum, empty if there is none
  [[nodiscard]] Standard_EXPORT std::optional<ExtremaPC2d::ExtremumResult> PerformLocal(
    const gp_Pnt2d&               thePoint,
    const double                  theU,
    const double                  theTol,
    const ExtremaPC2d::SearchMode theMode = ExtremaPC2d::SearchMode::MinMax) const;

  //! Returns distances to ends of range, without classification.
  //! @param[in] thePoint query point
  //! @return start and end, empty for an infinite one
  Standard_EXPORT std::array<std::optional<ExtremaPC2d::ExtremumResult>, 2> EndPoints(
    const gp_Pnt2d& thePoint) const;

  //! Sets geometry with natural ranges. A null handle removes geometry.
  //! @param[in] theCurve geometry
  Standard_EXPORT void Initialize(const occ::handle<Geom2d_Curve>& theCurve);

  //! Returns algorithm of this object. It can have own settings.
  const occ::handle<ExtremaPC2d_Impl>& Implementation() const { return myImpl; }

private:
  occ::handle<ExtremaPC2d_Impl> myImpl; //!< Algorithm with geometry and result
};

#endif // _ExtremaPC2d_Solver_HeaderFile
