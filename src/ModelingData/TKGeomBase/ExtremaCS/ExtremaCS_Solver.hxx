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

#ifndef _ExtremaCS_Solver_HeaderFile
#define _ExtremaCS_Solver_HeaderFile

#include <ExtremaCS.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Surface.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>
#include <Standard_Macro.hxx>

#include <array>
#include <optional>

class Adaptor3d_Curve;
class Adaptor3d_Surface;
class ExtremaCS_Impl;

//! Extrema between a curve and a surface.
//!
//! Algorithm is taken from ExtremaCS_Factory at creation. Set geometry once, run many queries.
//!
//! Keeps shallow copies of adaptors. Results are valid until next call. Use one object per thread.
//!
//! @code
//! ExtremaCS_Solver anExtrema(aCurve, aSurface);
//! const ExtremaCS::Result& aResult =
//!   anExtrema.Perform(Precision::Confusion(), ExtremaCS::SearchMode::Nearest);
//! if (aResult.NbExt() > 0)
//! {
//!   const double aSquareDistance = aResult[0].SquareDistance;
//! }
//! @endcode
class ExtremaCS_Solver
{
public:
  DEFINE_STANDARD_ALLOC

  //! Creates an object without geometry, with algorithm of current factory.
  Standard_EXPORT ExtremaCS_Solver();

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  //! @param[in] theSurface surface
  Standard_EXPORT ExtremaCS_Solver(const Adaptor3d_Curve&   theCurve,
                                   const Adaptor3d_Surface& theSurface);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  //! @param[in] theSurface surface
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT ExtremaCS_Solver(const Adaptor3d_Curve&     theCurve,
                                   const Adaptor3d_Surface&   theSurface,
                                   const ExtremaCS::Domain3D& theDomain);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve curve
  //! @param[in] theSurface surface
  Standard_EXPORT ExtremaCS_Solver(const occ::handle<Geom_Curve>&   theCurve,
                                   const occ::handle<Geom_Surface>& theSurface);

  ExtremaCS_Solver(const ExtremaCS_Solver&)            = delete;
  ExtremaCS_Solver& operator=(const ExtremaCS_Solver&) = delete;

  //! Takes algorithm and data of another object, which can only be assigned or destroyed then.
  //! @param[in] theOther object to move from
  Standard_EXPORT                   ExtremaCS_Solver(ExtremaCS_Solver&& theOther) noexcept;
  Standard_EXPORT ExtremaCS_Solver& operator=(ExtremaCS_Solver&& theOther) noexcept;

  Standard_EXPORT ~ExtremaCS_Solver();

  //! Sets geometry with ranges of adaptors.
  //! @param[in] theCurve curve
  //! @param[in] theSurface surface
  Standard_EXPORT void Initialize(const Adaptor3d_Curve&   theCurve,
                                  const Adaptor3d_Surface& theSurface);

  //! Sets geometry and ranges.
  //! @param[in] theCurve curve
  //! @param[in] theSurface surface
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void Initialize(const Adaptor3d_Curve&     theCurve,
                                  const Adaptor3d_Surface&   theSurface,
                                  const ExtremaCS::Domain3D& theDomain);

  //! Returns true if curve and surface are set.
  Standard_EXPORT bool IsInitialized() const;

  //! Changes curve and keeps surface.
  //! @param[in] theCurve curve
  Standard_EXPORT void SetCurve(const Adaptor3d_Curve& theCurve);

  //! Changes surface and keeps curve.
  //! @param[in] theSurface surface
  Standard_EXPORT void SetSurface(const Adaptor3d_Surface& theSurface);

  //! Changes parameter ranges.
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void SetDomain(const ExtremaCS::Domain3D& theDomain);

  //! Returns parameter ranges.
  Standard_EXPORT ExtremaCS::Domain3D Domain() const;

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  Standard_EXPORT void SetConfig(const ExtremaCS::Config& theConfig);

  //! Returns limits and tolerances of search.
  //! @return settings
  Standard_EXPORT const ExtremaCS::Config& GetConfig() const;

  //! Finds extrema inside of domain.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaCS::Result& Perform(
    const double                theTol  = ExtremaCS::THE_DEFAULT_TOLERANCE,
    const ExtremaCS::SearchMode theMode = ExtremaCS::SearchMode::MinMax);

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaCS::Result& PerformWithEndpoints(
    const double                theTol  = ExtremaCS::THE_DEFAULT_TOLERANCE,
    const ExtremaCS::SearchMode theMode = ExtremaCS::SearchMode::MinMax);

  //! Finds one extremum near start parameters.
  //! @param[in] theT start parameter on curve
  //! @param[in] theU start parameter U
  //! @param[in] theV start parameter V
  //! @param[in] theTol 3D tolerance
  //! @return extremum, empty if it is not found
  [[nodiscard]] Standard_EXPORT std::optional<ExtremaCS::ExtremumResult> PerformLocal(
    const double theT,
    const double theU,
    const double theV,
    const double theTol = ExtremaCS::THE_DEFAULT_TOLERANCE);

  //! Sets geometry with natural ranges. A null handle removes geometry.
  //! @param[in] theCurve curve
  //! @param[in] theSurface surface
  Standard_EXPORT void Initialize(const occ::handle<Geom_Curve>&   theCurve,
                                  const occ::handle<Geom_Surface>& theSurface);

  //! Returns algorithm of this object. It can have own settings.
  const occ::handle<ExtremaCS_Impl>& Implementation() const { return myImpl; }

private:
  occ::handle<ExtremaCS_Impl> myImpl; //!< Algorithm with geometry and result
};

#endif // _ExtremaCS_Solver_HeaderFile
