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

#ifndef _ExtremaPS_DefaultImpl_HeaderFile
#define _ExtremaPS_DefaultImpl_HeaderFile

#include <ExtremaPS_Impl.hxx>
#include <Extrema_ExtPS.hxx>

#include <optional>

//! Default implementation of ExtremaPS_Impl by Extrema algorithms.
//! A query on axis of cylinder, cone, sphere or torus gives constant solutions.
//! PerformWithEndpoints() is not supported.
class ExtremaPS_DefaultImpl : public ExtremaPS_Impl
{
public:
  void Initialize(const Adaptor3d_Surface& theSurface) override;

  void Initialize(const Adaptor3d_Surface&   theSurface,
                  const ExtremaPS::Domain2D& theDomain) override;

  void Clear() override;

  bool IsInitialized() const override;

  void SetDomain(const ExtremaPS::Domain2D& theDomain) override;

  ExtremaPS::Domain2D Domain() const override;

  void SetConfig(const ExtremaPS::Config& theConfig) override;

  const ExtremaPS::Config& GetConfig() const override;

  const ExtremaPS::Result& Perform(const gp_Pnt&               thePoint,
                                   const double                theTol,
                                   const ExtremaPS::SearchMode theMode) const override;

  const ExtremaPS::Result& PerformWithEndpoints(const gp_Pnt&               thePoint,
                                                const double                theTol,
                                                const ExtremaPS::SearchMode theMode) const override;

  std::optional<ExtremaPS::ExtremumResult> PerformLocal(const gp_Pnt& thePoint,
                                                        const double  theU,
                                                        const double  theV,
                                                        const double  theTol) const override;

private:
  //! Removes a prepared search.
  void reset();

  //! Returns status of a query which is not possible, or empty.
  std::optional<ExtremaPS::Status> check(const gp_Pnt& thePoint, const double theTol) const;

  //! Adds solutions of a query on axis of a cylinder, cone, sphere or torus.
  //! @return false if query is not such one, result is not changed then
  bool addConstant(const gp_Pnt& thePoint) const;

private:
  occ::handle<Adaptor3d_Surface>       mySurface; //!< Surface
  ExtremaPS::Domain2D                  myDomain;  //!< Parameter ranges
  ExtremaPS::Config                    myConfig;  //!< Settings
  mutable std::optional<Extrema_ExtPS> myExtrema; //!< Search, prepared by first query
  mutable ExtremaPS::Result            myResult;  //!< Result of last query
};

#endif // _ExtremaPS_DefaultImpl_HeaderFile
