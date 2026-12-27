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

#ifndef _ExtremaPC2d_DefaultImpl_HeaderFile
#define _ExtremaPC2d_DefaultImpl_HeaderFile

#include <ExtremaPC2d_Impl.hxx>
#include <Extrema_ExtPC2d.hxx>
#include <Extrema_LocateExtPC2d.hxx>

#include <array>
#include <optional>

//! Default implementation of ExtremaPC2d_Impl by Extrema algorithms.
//! PerformWithEndpoints() adds ends of range which are local minima or maxima.
class ExtremaPC2d_DefaultImpl : public ExtremaPC2d_Impl
{
public:
  Standard_EXPORT void Initialize(const Adaptor2d_Curve2d& theCurve) override;

  Standard_EXPORT void Initialize(const Adaptor2d_Curve2d& theCurve,
                                  const double             theUMin,
                                  const double             theUMax) override;

  Standard_EXPORT void Clear() override;

  Standard_EXPORT bool IsInitialized() const override;

  Standard_EXPORT ExtremaPC2d::Domain1D Domain() const override;

  Standard_EXPORT void SetDomain(const double theUMin, const double theUMax) override;

  Standard_EXPORT void SetConfig(const ExtremaPC2d::Config& theConfig) override;

  Standard_EXPORT const ExtremaPC2d::Config& GetConfig() const override;

  Standard_EXPORT const ExtremaPC2d::Result& Perform(
    const gp_Pnt2d&               thePoint,
    const double                  theTol,
    const ExtremaPC2d::SearchMode theMode) const override;

  Standard_EXPORT const ExtremaPC2d::Result& PerformWithEndpoints(
    const gp_Pnt2d&               thePoint,
    const double                  theTol,
    const ExtremaPC2d::SearchMode theMode) const override;

  Standard_EXPORT std::optional<ExtremaPC2d::ExtremumResult> PerformLocal(
    const gp_Pnt2d&               thePoint,
    const double                  theU,
    const double                  theTol,
    const ExtremaPC2d::SearchMode theMode) const override;

  Standard_EXPORT std::array<std::optional<ExtremaPC2d::ExtremumResult>, 2> EndPoints(
    const gp_Pnt2d& thePoint) const override;

private:
  //! Drops data of searches after a change of curve, range or settings.
  void reset();

  //! Passes curve, range and tolerance to global search.
  void prepare() const;

  //! Returns tolerance of parameters.
  double tolerance() const;

  //! Returns status of a query which is not possible, or empty.
  std::optional<ExtremaPC2d::Status> check(const gp_Pnt2d& thePoint, const double theTol) const;

  //! Runs a query.
  const ExtremaPC2d::Result& perform(const gp_Pnt2d&               thePoint,
                                     const double                  theTol,
                                     const ExtremaPC2d::SearchMode theMode,
                                     const bool                    theWithEnds) const;

  //! Adds ends of range which are local minima or maxima.
  void addEnds(const gp_Pnt2d& thePoint) const;

private:
  occ::handle<Adaptor2d_Curve2d>               myCurve;              //!< Curve
  ExtremaPC2d::Domain1D                        myDomain;             //!< Parameter range
  ExtremaPC2d::Config                          myConfig;             //!< Settings
  mutable Extrema_ExtPC2d                      myExtrema;            //!< Search with data of curve
  mutable std::optional<Extrema_LocateExtPC2d> myLocator;            //!< Local search, on demand
  mutable ExtremaPC2d::Result                  myResult;             //!< Result of last query
  mutable bool                                 myIsPrepared = false; //!< True if search is ready
};

#endif // _ExtremaPC2d_DefaultImpl_HeaderFile
