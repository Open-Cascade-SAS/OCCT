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

#ifndef _ExtremaPS_Solver_HeaderFile
#define _ExtremaPS_Solver_HeaderFile

#include <ExtremaPS.hxx>
#include <Precision.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>
#include <Standard_Macro.hxx>

#include <array>
#include <optional>

class Adaptor3d_Surface;
class Geom_Surface;
class ExtremaPS_Impl;

//! Extrema between a point and a surface.
//!
//! Algorithm is taken from ExtremaPS_Factory at creation. Set geometry once, run many queries.
//!
//! Keeps shallow copies of adaptors. Results are valid until next call. Use one object per thread.
//!
//! @code
//! ExtremaPS_Solver anExtrema(aSurface);
//! const ExtremaPS::Result& aResult =
//!   anExtrema.Perform(aPoint, Precision::Confusion(), ExtremaPS::SearchMode::Nearest);
//! if (aResult.NbExt() > 0)
//! {
//!   const double aSquareDistance = aResult[0].SquareDistance;
//! }
//! @endcode
class ExtremaPS_Solver
{
public:
  DEFINE_STANDARD_ALLOC

  //! Creates an object without geometry, with algorithm of current factory.
  Standard_EXPORT ExtremaPS_Solver();

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theSurface surface
  Standard_EXPORT explicit ExtremaPS_Solver(const Adaptor3d_Surface& theSurface);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theSurface surface
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT ExtremaPS_Solver(const Adaptor3d_Surface&   theSurface,
                                   const ExtremaPS::Domain2D& theDomain);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theSurface surface
  Standard_EXPORT explicit ExtremaPS_Solver(const occ::handle<Geom_Surface>& theSurface);

  ExtremaPS_Solver(const ExtremaPS_Solver&)            = delete;
  ExtremaPS_Solver& operator=(const ExtremaPS_Solver&) = delete;

  //! Takes algorithm and data of another object, which can only be assigned or destroyed then.
  //! @param[in] theOther object to move from
  Standard_EXPORT                   ExtremaPS_Solver(ExtremaPS_Solver&& theOther) noexcept;
  Standard_EXPORT ExtremaPS_Solver& operator=(ExtremaPS_Solver&& theOther) noexcept;

  Standard_EXPORT ~ExtremaPS_Solver();

  //! Sets a surface with ranges of adaptor.
  //! @param[in] theSurface surface
  Standard_EXPORT void Initialize(const Adaptor3d_Surface& theSurface);

  //! Sets a surface and its ranges.
  //! @param[in] theSurface surface
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void Initialize(const Adaptor3d_Surface&   theSurface,
                                  const ExtremaPS::Domain2D& theDomain);

  //! Returns true if a surface is set.
  Standard_EXPORT bool IsInitialized() const;

  //! Changes parameter ranges.
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void SetDomain(const ExtremaPS::Domain2D& theDomain);

  //! Returns parameter ranges.
  Standard_EXPORT ExtremaPS::Domain2D Domain() const;

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  Standard_EXPORT void SetConfig(const ExtremaPS::Config& theConfig);

  //! Returns limits and tolerances of search.
  //! @return settings
  Standard_EXPORT const ExtremaPS::Config& GetConfig() const;

  //! Finds extrema inside of domain.
  //! @param[in] thePoint query point
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaPS::Result& Perform(
    const gp_Pnt&               thePoint,
    const double                theTol  = Precision::Confusion(),
    const ExtremaPS::SearchMode theMode = ExtremaPS::SearchMode::MinMax) const;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] thePoint query point
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaPS::Result& PerformWithEndpoints(
    const gp_Pnt&               thePoint,
    const double                theTol  = Precision::Confusion(),
    const ExtremaPS::SearchMode theMode = ExtremaPS::SearchMode::MinMax) const;

  //! Finds an extremum near start parameters.
  //! @param[in] thePoint query point
  //! @param[in] theU start parameter U
  //! @param[in] theV start parameter V
  //! @param[in] theTol 3D tolerance
  //! @return extremum, empty if it is not found
  [[nodiscard]] Standard_EXPORT std::optional<ExtremaPS::ExtremumResult> PerformLocal(
    const gp_Pnt& thePoint,
    const double  theU,
    const double  theV,
    const double  theTol) const;

  //! Sets geometry with natural ranges. A null handle removes geometry.
  //! @param[in] theSurface geometry
  Standard_EXPORT void Initialize(const occ::handle<Geom_Surface>& theSurface);

  //! Returns algorithm of this object. It can have own settings.
  const occ::handle<ExtremaPS_Impl>& Implementation() const { return myImpl; }

private:
  occ::handle<ExtremaPS_Impl> myImpl; //!< Algorithm with geometry and result
};

#endif // _ExtremaPS_Solver_HeaderFile
