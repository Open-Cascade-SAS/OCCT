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

#ifndef _ExtremaPC_DefaultImpl_HeaderFile
#define _ExtremaPC_DefaultImpl_HeaderFile

#include <ExtremaPC_Impl.hxx>
#include <Extrema_ExtPC.hxx>
#include <Extrema_LocateExtPC.hxx>

#include <array>
#include <optional>

//! Default implementation of ExtremaPC_Impl by Extrema algorithms.
//! PerformWithEndpoints() adds ends of range which are local minima or maxima.
class ExtremaPC_DefaultImpl : public ExtremaPC_Impl
{
public:
  Standard_EXPORT void Initialize(const Adaptor3d_Curve& theCurve) override;

  Standard_EXPORT void Initialize(const Adaptor3d_Curve& theCurve,
                                  const double           theUMin,
                                  const double           theUMax) override;

  Standard_EXPORT void Clear() override;

  Standard_EXPORT bool IsInitialized() const override;

  Standard_EXPORT ExtremaPC::Domain1D Domain() const override;

  Standard_EXPORT void SetDomain(const double theUMin, const double theUMax) override;

  Standard_EXPORT void SetConfig(const ExtremaPC::Config& theConfig) override;

  Standard_EXPORT const ExtremaPC::Config& GetConfig() const override;

  Standard_EXPORT const ExtremaPC::Result& Perform(
    const gp_Pnt&               thePoint,
    const double                theTol,
    const ExtremaPC::SearchMode theMode) const override;

  Standard_EXPORT const ExtremaPC::Result& PerformWithEndpoints(
    const gp_Pnt&               thePoint,
    const double                theTol,
    const ExtremaPC::SearchMode theMode) const override;

  Standard_EXPORT std::optional<ExtremaPC::ExtremumResult> PerformLocal(
    const gp_Pnt&               thePoint,
    const double                theU,
    const double                theTol,
    const ExtremaPC::SearchMode theMode) const override;

  Standard_EXPORT std::array<std::optional<ExtremaPC::ExtremumResult>, 2> EndPoints(
    const gp_Pnt& thePoint) const override;

private:
  //! Drops data of searches after a change of curve, range or settings.
  void reset();

  //! Passes curve, range and tolerance to global search.
  void prepare() const;

  //! Returns tolerance of parameters.
  double tolerance() const;

  //! Returns status of a query which is not possible, or empty.
  std::optional<ExtremaPC::Status> check(const gp_Pnt& thePoint, const double theTol) const;

  //! Runs a query.
  const ExtremaPC::Result& perform(const gp_Pnt&               thePoint,
                                   const double                theTol,
                                   const ExtremaPC::SearchMode theMode,
                                   const bool                  theWithEnds) const;

  //! Adds ends of range which are local minima or maxima.
  void addEnds(const gp_Pnt& thePoint) const;

private:
  occ::handle<Adaptor3d_Curve>               myCurve;              //!< Curve
  ExtremaPC::Domain1D                        myDomain;             //!< Parameter range
  ExtremaPC::Config                          myConfig;             //!< Settings
  mutable Extrema_ExtPC                      myExtrema;            //!< Search with data of curve
  mutable std::optional<Extrema_LocateExtPC> myLocator;            //!< Local search, on demand
  mutable ExtremaPC::Result                  myResult;             //!< Result of last query
  mutable bool                               myIsPrepared = false; //!< True if search is ready
};

#endif // _ExtremaPC_DefaultImpl_HeaderFile
