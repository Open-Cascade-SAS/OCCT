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

#ifndef _ExtremaSS_DefaultImpl_HeaderFile
#define _ExtremaSS_DefaultImpl_HeaderFile

#include <ExtremaSS_Impl.hxx>

//! Default implementation of ExtremaSS_Impl by Extrema algorithms.
//! PerformWithEndpoints() and PerformLocal() are not supported.
class ExtremaSS_DefaultImpl : public ExtremaSS_Impl
{
public:
  void Initialize(const Adaptor3d_Surface& theSurface1,
                  const Adaptor3d_Surface& theSurface2) override;

  void Initialize(const Adaptor3d_Surface&   theSurface1,
                  const Adaptor3d_Surface&   theSurface2,
                  const ExtremaSS::Domain4D& theDomain) override;

  void SetSurface1(const Adaptor3d_Surface& theSurface) override;

  void SetSurface2(const Adaptor3d_Surface& theSurface) override;

  void Clear() override;

  bool IsInitialized() const override;

  void SetDomain(const ExtremaSS::Domain4D& theDomain) override;

  ExtremaSS::Domain4D Domain() const override;

  void SetConfig(const ExtremaSS::Config& theConfig) override;

  const ExtremaSS::Config& GetConfig() const override;

  const ExtremaSS::Result& Perform(const double                theTol,
                                   const ExtremaSS::SearchMode theMode) const override;

  const ExtremaSS::Result& PerformWithEndpoints(const double                theTol,
                                                const ExtremaSS::SearchMode theMode) const override;

  std::optional<ExtremaSS::ExtremumResult> PerformLocal(const double theU1,
                                                        const double theV1,
                                                        const double theU2,
                                                        const double theV2,
                                                        const double theTol) const override;

private:
  //! Adds one pair of parallel surfaces which has their constant distance.
  void addConstant(const double theSquareDistance) const;

private:
  occ::handle<Adaptor3d_Surface> mySurface1; //!< First surface
  occ::handle<Adaptor3d_Surface> mySurface2; //!< Second surface
  ExtremaSS::Domain4D            myDomain;   //!< Parameter ranges
  ExtremaSS::Config              myConfig;   //!< Settings
  mutable ExtremaSS::Result      myResult;   //!< Result of last query
};

#endif // _ExtremaSS_DefaultImpl_HeaderFile
