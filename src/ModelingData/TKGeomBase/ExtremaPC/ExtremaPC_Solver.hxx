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

#ifndef _ExtremaPC_Solver_HeaderFile
#define _ExtremaPC_Solver_HeaderFile

#include <ExtremaPC.hxx>
#include <Precision.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>
#include <Standard_Macro.hxx>

#include <array>
#include <optional>

class Adaptor3d_Curve;
class Geom_Curve;
class ExtremaPC_Impl;

//! Extrema between a point and a 3D curve.
//!
//! Algorithm is taken from ExtremaPC_Factory at creation. Set geometry once, run many queries.
//!
//! Keeps shallow copies of adaptors. Results are valid until next call. Use one object per thread.
//!
//! @code
//! ExtremaPC_Solver anExtrema(aCurve);
//! const ExtremaPC::Result& aResult =
//!   anExtrema.Perform(aPoint, Precision::Confusion(), ExtremaPC::SearchMode::Nearest);
//! if (aResult.NbExt() > 0)
//! {
//!   const double aSquareDistance = aResult[0].SquareDistance;
//! }
//! @endcode
class ExtremaPC_Solver
{
public:
  DEFINE_STANDARD_ALLOC

  //! Creates an object without geometry, with algorithm of current factory.
  Standard_EXPORT ExtremaPC_Solver();

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  Standard_EXPORT explicit ExtremaPC_Solver(const Adaptor3d_Curve& theCurve);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  //! @param[in] theUMin first U parameter
  //! @param[in] theUMax last U parameter
  Standard_EXPORT ExtremaPC_Solver(const Adaptor3d_Curve& theCurve,
                                   const double           theUMin,
                                   const double           theUMax);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  Standard_EXPORT explicit ExtremaPC_Solver(const occ::handle<Geom_Curve>& theCurve);

  ExtremaPC_Solver(const ExtremaPC_Solver&)            = delete;
  ExtremaPC_Solver& operator=(const ExtremaPC_Solver&) = delete;

  //! Takes algorithm and data of another object, which can only be assigned or destroyed then.
  //! @param[in] theOther object to move from
  Standard_EXPORT                   ExtremaPC_Solver(ExtremaPC_Solver&& theOther) noexcept;
  Standard_EXPORT ExtremaPC_Solver& operator=(ExtremaPC_Solver&& theOther) noexcept;

  Standard_EXPORT ~ExtremaPC_Solver();

  //! Sets a curve with range of adaptor.
  //! @param[in] theCurve curve
  Standard_EXPORT void Initialize(const Adaptor3d_Curve& theCurve);

  //! Sets a curve and its range.
  //! @param[in] theCurve curve
  //! @param[in] theUMin lower parameter
  //! @param[in] theUMax upper parameter
  Standard_EXPORT void Initialize(const Adaptor3d_Curve& theCurve,
                                  const double           theUMin,
                                  const double           theUMax);

  //! Returns true if a curve is set.
  Standard_EXPORT bool IsInitialized() const;

  //! Returns range, valid if IsInitialized() is true.
  Standard_EXPORT ExtremaPC::Domain1D Domain() const;

  //! Changes range.
  //! @param[in] theUMin lower parameter
  //! @param[in] theUMax upper parameter
  Standard_EXPORT void SetDomain(const double theUMin, const double theUMax);

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  Standard_EXPORT void SetConfig(const ExtremaPC::Config& theConfig);

  //! Returns limits and tolerances of search.
  //! @return settings
  Standard_EXPORT const ExtremaPC::Config& GetConfig() const;

  //! Finds extrema inside of domain.
  //! @param[in] thePoint query point
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaPC::Result& Perform(
    const gp_Pnt&               thePoint,
    const double                theTol  = Precision::Confusion(),
    const ExtremaPC::SearchMode theMode = ExtremaPC::SearchMode::MinMax) const;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] thePoint query point
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaPC::Result& PerformWithEndpoints(
    const gp_Pnt&               thePoint,
    const double                theTol  = Precision::Confusion(),
    const ExtremaPC::SearchMode theMode = ExtremaPC::SearchMode::MinMax) const;

  //! Finds an interior extremum near a start parameter.
  //! @param[in] thePoint query point
  //! @param[in] theU start parameter
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return extremum, empty if there is none
  [[nodiscard]] Standard_EXPORT std::optional<ExtremaPC::ExtremumResult> PerformLocal(
    const gp_Pnt&               thePoint,
    const double                theU,
    const double                theTol,
    const ExtremaPC::SearchMode theMode = ExtremaPC::SearchMode::MinMax) const;

  //! Returns distances to ends of range, without classification.
  //! @param[in] thePoint query point
  //! @return start and end, empty for an infinite one
  Standard_EXPORT std::array<std::optional<ExtremaPC::ExtremumResult>, 2> EndPoints(
    const gp_Pnt& thePoint) const;

  //! Sets geometry with natural ranges. A null handle removes geometry.
  //! @param[in] theCurve geometry
  Standard_EXPORT void Initialize(const occ::handle<Geom_Curve>& theCurve);

  //! Returns algorithm of this object. It can have own settings.
  const occ::handle<ExtremaPC_Impl>& Implementation() const { return myImpl; }

private:
  occ::handle<ExtremaPC_Impl> myImpl; //!< Algorithm with geometry and result
};

#endif // _ExtremaPC_Solver_HeaderFile
