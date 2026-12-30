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

#ifndef _ExtremaSS_Impl_HeaderFile
#define _ExtremaSS_Impl_HeaderFile

#include <Adaptor3d_Surface.hxx>
#include <ExtremaSS.hxx>
#include <Standard_Transient.hxx>
#include <Standard_Type.hxx>

//! Algorithm of extrema between two surfaces, used by ExtremaSS_Solver.
//!
//! One object belongs to one solver. Failures are reported by result status:
//! InvalidInput for wrong arguments, NotDone for missing geometry or unsupported query.
//!
//! Keeps shallow copies of adaptors. Adaptor without ShallowCopy() throws Standard_NotImplemented.
class ExtremaSS_Impl : public Standard_Transient
{
  DEFINE_STANDARD_RTTI_INLINE(ExtremaSS_Impl, Standard_Transient)

public:
  //! Sets surfaces with ranges of adaptors.
  //! @param[in] theSurface1 first surface
  //! @param[in] theSurface2 second surface
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor3d_Surface& theSurface1,
                          const Adaptor3d_Surface& theSurface2) = 0;

  //! Sets surfaces and their ranges.
  //! @param[in] theSurface1 first surface
  //! @param[in] theSurface2 second surface
  //! @param[in] theDomain parameter ranges
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor3d_Surface&   theSurface1,
                          const Adaptor3d_Surface&   theSurface2,
                          const ExtremaSS::Domain4D& theDomain) = 0;

  //! Changes first surface.
  //! @param[in] theSurface surface
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void SetSurface1(const Adaptor3d_Surface& theSurface) = 0;

  //! Changes second surface.
  //! @param[in] theSurface surface
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void SetSurface2(const Adaptor3d_Surface& theSurface) = 0;

  //! Removes geometry and result, keeps settings.
  virtual void Clear() = 0;

  //! Returns true if both surfaces are set.
  //! @return true if geometry is set
  virtual bool IsInitialized() const = 0;

  //! Changes parameter ranges.
  //! @param[in] theDomain parameter ranges
  virtual void SetDomain(const ExtremaSS::Domain4D& theDomain) = 0;

  //! Returns parameter ranges.
  //! @return current ranges
  virtual ExtremaSS::Domain4D Domain() const = 0;

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  virtual void SetConfig(const ExtremaSS::Config& theConfig) = 0;

  //! Returns limits and tolerances of search.
  //! @return settings
  virtual const ExtremaSS::Config& GetConfig() const = 0;

  //! Finds extrema inside of domain.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result owned by this object, valid until its next call
  virtual const ExtremaSS::Result& Perform(const double                theTol,
                                           const ExtremaSS::SearchMode theMode) const = 0;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result owned by this object, valid until its next call
  virtual const ExtremaSS::Result& PerformWithEndpoints(
    const double                theTol,
    const ExtremaSS::SearchMode theMode) const = 0;

  //! Finds a local minimum near start parameters.
  //! @param[in] theU1 start U on first surface
  //! @param[in] theV1 start V on first surface
  //! @param[in] theU2 start U on second surface
  //! @param[in] theV2 start V on second surface
  //! @param[in] theTol 3D tolerance
  //! @return extremum, empty if not found or not supported
  virtual std::optional<ExtremaSS::ExtremumResult> PerformLocal(const double theU1,
                                                                const double theV1,
                                                                const double theU2,
                                                                const double theV2,
                                                                const double theTol) const = 0;
};

#endif // _ExtremaSS_Impl_HeaderFile
