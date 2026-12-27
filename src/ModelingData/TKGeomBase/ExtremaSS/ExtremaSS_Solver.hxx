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

#ifndef _ExtremaSS_Solver_HeaderFile
#define _ExtremaSS_Solver_HeaderFile

#include <ExtremaSS.hxx>
#include <Precision.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>
#include <Standard_Macro.hxx>

#include <array>
#include <optional>

class Adaptor3d_Surface;
class Geom_Surface;
class ExtremaSS_Impl;

//! Extrema between two surfaces.
//!
//! Algorithm is taken from ExtremaSS_Factory at creation. Set geometry once, run many queries.
//!
//! Keeps shallow copies of adaptors. Results are valid until next call. Use one object per thread.
//!
//! @code
//! ExtremaSS_Solver anExtrema(aSurface1, aSurface2);
//! const ExtremaSS::Result& aResult =
//!   anExtrema.Perform(Precision::Confusion(), ExtremaSS::SearchMode::Nearest);
//! if (aResult.NbExt() > 0)
//! {
//!   const double aSquareDistance = aResult[0].SquareDistance;
//! }
//! @endcode
class ExtremaSS_Solver
{
public:
  DEFINE_STANDARD_ALLOC

  //! Creates an object without geometry, with algorithm of current factory.
  Standard_EXPORT ExtremaSS_Solver();

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theSurface1 first surface
  //! @param[in] theSurface2 second surface
  Standard_EXPORT ExtremaSS_Solver(const Adaptor3d_Surface& theSurface1,
                                   const Adaptor3d_Surface& theSurface2);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theSurface1 first surface
  //! @param[in] theSurface2 second surface
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT ExtremaSS_Solver(const Adaptor3d_Surface&   theSurface1,
                                   const Adaptor3d_Surface&   theSurface2,
                                   const ExtremaSS::Domain4D& theDomain);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theSurface1 first surface
  //! @param[in] theSurface2 second surface
  Standard_EXPORT ExtremaSS_Solver(const occ::handle<Geom_Surface>& theSurface1,
                                   const occ::handle<Geom_Surface>& theSurface2);

  ExtremaSS_Solver(const ExtremaSS_Solver&)            = delete;
  ExtremaSS_Solver& operator=(const ExtremaSS_Solver&) = delete;

  //! Takes algorithm and data of another object, which can only be assigned or destroyed then.
  //! @param[in] theOther object to move from
  Standard_EXPORT                   ExtremaSS_Solver(ExtremaSS_Solver&& theOther) noexcept;
  Standard_EXPORT ExtremaSS_Solver& operator=(ExtremaSS_Solver&& theOther) noexcept;

  Standard_EXPORT ~ExtremaSS_Solver();

  //! Sets surfaces with ranges of adaptors.
  //! @param[in] theSurface1 first surface
  //! @param[in] theSurface2 second surface
  Standard_EXPORT void Initialize(const Adaptor3d_Surface& theSurface1,
                                  const Adaptor3d_Surface& theSurface2);

  //! Sets surfaces and their ranges.
  //! @param[in] theSurface1 first surface
  //! @param[in] theSurface2 second surface
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void Initialize(const Adaptor3d_Surface&   theSurface1,
                                  const Adaptor3d_Surface&   theSurface2,
                                  const ExtremaSS::Domain4D& theDomain);

  //! Changes first surface.
  //! @param[in] theSurface surface
  Standard_EXPORT void SetSurface1(const Adaptor3d_Surface& theSurface);

  //! Changes second surface.
  //! @param[in] theSurface surface
  Standard_EXPORT void SetSurface2(const Adaptor3d_Surface& theSurface);

  //! Returns true if both surfaces are set.
  Standard_EXPORT bool IsInitialized() const;

  //! Changes parameter ranges.
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void SetDomain(const ExtremaSS::Domain4D& theDomain);

  //! Returns parameter ranges.
  Standard_EXPORT ExtremaSS::Domain4D Domain() const;

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  Standard_EXPORT void SetConfig(const ExtremaSS::Config& theConfig);

  //! Returns limits and tolerances of search.
  //! @return settings
  Standard_EXPORT const ExtremaSS::Config& GetConfig() const;

  //! Finds extrema inside of domain.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaSS::Result& Perform(
    const double                theTol  = Precision::Confusion(),
    const ExtremaSS::SearchMode theMode = ExtremaSS::SearchMode::MinMax) const;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaSS::Result& PerformWithEndpoints(
    const double                theTol  = Precision::Confusion(),
    const ExtremaSS::SearchMode theMode = ExtremaSS::SearchMode::MinMax) const;

  //! Finds a local minimum near start parameters.
  //! @param[in] theU1 start U on first surface
  //! @param[in] theV1 start V on first surface
  //! @param[in] theU2 start U on second surface
  //! @param[in] theV2 start V on second surface
  //! @param[in] theTol 3D tolerance
  //! @return minimum, empty if it is not found
  [[nodiscard]] Standard_EXPORT std::optional<ExtremaSS::ExtremumResult> PerformLocal(
    const double theU1,
    const double theV1,
    const double theU2,
    const double theV2,
    const double theTol) const;

  //! Sets geometry with natural ranges. A null handle removes geometry.
  //! @param[in] theSurface1 geometry
  //! @param[in] theSurface2 geometry
  Standard_EXPORT void Initialize(const occ::handle<Geom_Surface>& theSurface1,
                                  const occ::handle<Geom_Surface>& theSurface2);

  //! Returns algorithm of this object. It can have own settings.
  const occ::handle<ExtremaSS_Impl>& Implementation() const { return myImpl; }

private:
  occ::handle<ExtremaSS_Impl> myImpl; //!< Algorithm with geometry and result
};

#endif // _ExtremaSS_Solver_HeaderFile
