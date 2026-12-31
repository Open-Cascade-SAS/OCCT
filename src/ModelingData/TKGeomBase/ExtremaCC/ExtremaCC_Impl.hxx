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

#ifndef _ExtremaCC_Impl_HeaderFile
#define _ExtremaCC_Impl_HeaderFile

#include <Adaptor2d_Curve2d.hxx>
#include <Adaptor3d_Curve.hxx>
#include <ExtremaCC.hxx>
#include <Standard_Transient.hxx>
#include <Standard_Type.hxx>

//! Algorithm of extrema between two curves, both 3D or both 2D, used by ExtremaCC_Solver.
//!
//! One object belongs to one solver. Failures are reported by result status:
//! InvalidInput for wrong arguments, NotDone for missing geometry or unsupported query.
//!
//! Keeps shallow copies of adaptors. Adaptor without ShallowCopy() throws Standard_NotImplemented.
class ExtremaCC_Impl : public Standard_Transient
{
  DEFINE_STANDARD_RTTI_INLINE(ExtremaCC_Impl, Standard_Transient)

public:
  //! Sets two 3D curves with ranges of adaptors.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor3d_Curve& theCurve1, const Adaptor3d_Curve& theCurve2) = 0;

  //! Sets two 3D curves and their ranges.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  //! @param[in] theDomain parameter ranges
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor3d_Curve&     theCurve1,
                          const Adaptor3d_Curve&     theCurve2,
                          const ExtremaCC::Domain2D& theDomain) = 0;

  //! Changes first curve to a 3D one.
  //! @param[in] theCurve curve
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void SetCurve1(const Adaptor3d_Curve& theCurve) = 0;

  //! Changes second curve to a 3D one.
  //! @param[in] theCurve curve
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void SetCurve2(const Adaptor3d_Curve& theCurve) = 0;

  //! Sets two 2D curves with ranges of adaptors.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor2d_Curve2d& theCurve1,
                          const Adaptor2d_Curve2d& theCurve2) = 0;

  //! Sets two 2D curves and their ranges.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  //! @param[in] theDomain parameter ranges
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void Initialize(const Adaptor2d_Curve2d&   theCurve1,
                          const Adaptor2d_Curve2d&   theCurve2,
                          const ExtremaCC::Domain2D& theDomain) = 0;

  //! Changes first curve to a 2D one.
  //! @param[in] theCurve curve
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void SetCurve1(const Adaptor2d_Curve2d& theCurve) = 0;

  //! Changes second curve to a 2D one.
  //! @param[in] theCurve curve
  //! @throws Standard_NotImplemented if adaptor has no ShallowCopy()
  virtual void SetCurve2(const Adaptor2d_Curve2d& theCurve) = 0;

  //! Removes geometry and result, keeps settings.
  virtual void Clear() = 0;

  //! Returns true if both curves are set.
  //! @return true if geometry is set
  virtual bool IsInitialized() const = 0;

  //! Changes ranges of both curves.
  //! @param[in] theDomain parameter ranges
  virtual void SetDomain(const ExtremaCC::Domain2D& theDomain) = 0;

  //! Returns ranges of both curves.
  //! @return current ranges
  virtual ExtremaCC::Domain2D Domain() const = 0;

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  virtual void SetConfig(const ExtremaCC::Config& theConfig) = 0;

  //! Returns limits and tolerances of search.
  //! @return settings
  virtual const ExtremaCC::Config& GetConfig() const = 0;

  //! Finds extrema inside of domain.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result owned by this object, valid until its next call
  virtual const ExtremaCC::Result& Perform(const double                theTol,
                                           const ExtremaCC::SearchMode theMode) const = 0;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result owned by this object, valid until its next call
  virtual const ExtremaCC::Result& PerformWithEndpoints(
    const double                theTol,
    const ExtremaCC::SearchMode theMode) const = 0;

  //! Finds one stationary solution near start parameters.
  //! @param[in] theU1 start parameter on first curve
  //! @param[in] theU2 start parameter on second curve
  //! @param[in] theTol 3D tolerance
  //! @return extremum, empty if not found or not supported
  virtual std::optional<ExtremaCC::ExtremumResult> PerformLocal(const double theU1,
                                                                const double theU2,
                                                                const double theTol) const = 0;

  //! Returns distances between ends of ranges, without classification.
  //! @return pairs first-first, first-last, last-first, last-last, empty for infinite end
  virtual std::array<std::optional<ExtremaCC::ExtremumResult>, 4> EndDistances() const = 0;
};

#endif // _ExtremaCC_Impl_HeaderFile
