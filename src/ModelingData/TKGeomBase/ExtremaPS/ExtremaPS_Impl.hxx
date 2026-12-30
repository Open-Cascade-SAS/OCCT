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

#ifndef _ExtremaPS_Impl_HeaderFile
#define _ExtremaPS_Impl_HeaderFile

#include <Adaptor3d_Surface.hxx>
#include <ExtremaPS.hxx>
#include <Standard_Transient.hxx>
#include <Standard_Type.hxx>

//! Algorithm of extrema between a point and a surface, used by ExtremaPS_Solver.
//!
//! One object belongs to one solver. Failures are reported by result status:
//! InvalidInput for wrong arguments, NotDone for missing geometry or unsupported query.
//!
//! Keeps shallow copies of adaptors. Adaptor without ShallowCopy() throws Standard_NotImplemented.
class ExtremaPS_Impl : public Standard_Transient
{
  DEFINE_STANDARD_RTTI_INLINE(ExtremaPS_Impl, Standard_Transient)

public:
  //! Sets a surface with ranges of adaptor.
  //! @param[in] theSurface surface
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor3d_Surface& theSurface) = 0;

  //! Sets a surface and its ranges.
  //! @param[in] theSurface surface
  //! @param[in] theDomain parameter ranges
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor3d_Surface&   theSurface,
                          const ExtremaPS::Domain2D& theDomain) = 0;

  //! Removes geometry and result, keeps settings.
  virtual void Clear() = 0;

  //! Returns true if a surface is set.
  //! @return true if geometry is set
  virtual bool IsInitialized() const = 0;

  //! Changes parameter ranges.
  //! @param[in] theDomain parameter ranges
  virtual void SetDomain(const ExtremaPS::Domain2D& theDomain) = 0;

  //! Returns parameter ranges.
  //! @return current ranges
  virtual ExtremaPS::Domain2D Domain() const = 0;

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  virtual void SetConfig(const ExtremaPS::Config& theConfig) = 0;

  //! Returns limits and tolerances of search.
  //! @return settings
  virtual const ExtremaPS::Config& GetConfig() const = 0;

  //! Finds extrema inside of domain.
  //! @param[in] thePoint query point
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result owned by this object, valid until its next call
  virtual const ExtremaPS::Result& Perform(const gp_Pnt&               thePoint,
                                           const double                theTol,
                                           const ExtremaPS::SearchMode theMode) const = 0;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] thePoint query point
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result owned by this object, valid until its next call
  virtual const ExtremaPS::Result& PerformWithEndpoints(
    const gp_Pnt&               thePoint,
    const double                theTol,
    const ExtremaPS::SearchMode theMode) const = 0;

  //! Finds an extremum near start parameters.
  //! @param[in] thePoint query point
  //! @param[in] theU start parameter U
  //! @param[in] theV start parameter V
  //! @param[in] theTol 3D tolerance
  //! @return extremum, empty if not found or not supported
  virtual std::optional<ExtremaPS::ExtremumResult> PerformLocal(const gp_Pnt& thePoint,
                                                                const double  theU,
                                                                const double  theV,
                                                                const double  theTol) const = 0;
};

#endif // _ExtremaPS_Impl_HeaderFile
