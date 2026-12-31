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

#ifndef _ExtremaPC2d_Impl_HeaderFile
#define _ExtremaPC2d_Impl_HeaderFile

#include <Adaptor2d_Curve2d.hxx>
#include <ExtremaPC2d.hxx>
#include <Standard_Transient.hxx>
#include <Standard_Type.hxx>

//! Algorithm of extrema between a point and a 2D curve, used by ExtremaPC2d_Solver.
//!
//! One object belongs to one solver. Failures are reported by result status:
//! InvalidInput for wrong arguments, NotDone for missing geometry or unsupported query.
//!
//! Keeps shallow copies of adaptors. Adaptor without ShallowCopy() throws Standard_NotImplemented.
class ExtremaPC2d_Impl : public Standard_Transient
{
  DEFINE_STANDARD_RTTI_INLINE(ExtremaPC2d_Impl, Standard_Transient)

public:
  //! Sets a curve with range of adaptor.
  //! @param[in] theCurve curve
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor2d_Curve2d& theCurve) = 0;

  //! Sets a curve and its range.
  //! @param[in] theCurve curve
  //! @param[in] theUMin lower parameter
  //! @param[in] theUMax upper parameter
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor2d_Curve2d& theCurve,
                          const double             theUMin,
                          const double             theUMax) = 0;

  //! Removes geometry and result, keeps settings.
  virtual void Clear() = 0;

  //! Returns true if a curve is set.
  //! @return true if geometry is set
  virtual bool IsInitialized() const = 0;

  //! Returns range, valid if IsInitialized() is true.
  //! @return current ranges
  virtual ExtremaPC2d::Domain1D Domain() const = 0;

  //! Changes range.
  //! @param[in] theUMin lower parameter
  //! @param[in] theUMax upper parameter
  virtual void SetDomain(const double theUMin, const double theUMax) = 0;

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  virtual void SetConfig(const ExtremaPC2d::Config& theConfig) = 0;

  //! Returns limits and tolerances of search.
  //! @return settings
  virtual const ExtremaPC2d::Config& GetConfig() const = 0;

  //! Finds extrema inside of domain.
  //! @param[in] thePoint query point
  //! @param[in] theTol tolerance of distance
  //! @param[in] theMode needed extrema
  //! @return result owned by this object, valid until its next call
  virtual const ExtremaPC2d::Result& Perform(const gp_Pnt2d&               thePoint,
                                             const double                  theTol,
                                             const ExtremaPC2d::SearchMode theMode) const = 0;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] thePoint query point
  //! @param[in] theTol tolerance of distance
  //! @param[in] theMode needed extrema
  //! @return result owned by this object, valid until its next call
  virtual const ExtremaPC2d::Result& PerformWithEndpoints(
    const gp_Pnt2d&               thePoint,
    const double                  theTol,
    const ExtremaPC2d::SearchMode theMode) const = 0;

  //! Finds an interior extremum near a start parameter.
  //! @param[in] thePoint query point
  //! @param[in] theU start parameter
  //! @param[in] theTol tolerance of distance
  //! @param[in] theMode needed extrema
  //! @return extremum, empty if not found or not supported
  virtual std::optional<ExtremaPC2d::ExtremumResult> PerformLocal(
    const gp_Pnt2d&               thePoint,
    const double                  theU,
    const double                  theTol,
    const ExtremaPC2d::SearchMode theMode) const = 0;

  //! Returns distances to ends of range, without classification.
  //! @param[in] thePoint query point
  //! @return start and end, empty for an infinite one
  virtual std::array<std::optional<ExtremaPC2d::ExtremumResult>, 2> EndPoints(
    const gp_Pnt2d& thePoint) const = 0;
};

#endif // _ExtremaPC2d_Impl_HeaderFile
