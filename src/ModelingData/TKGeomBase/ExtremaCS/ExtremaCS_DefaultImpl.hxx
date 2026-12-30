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

#ifndef _ExtremaCS_DefaultImpl_HeaderFile
#define _ExtremaCS_DefaultImpl_HeaderFile

#include <ExtremaCS_Impl.hxx>
#include <Extrema_ExtCS.hxx>
#include <Extrema_GenExtCS.hxx>

//! Default implementation of ExtremaCS_Impl by Extrema algorithms.
//! PerformWithEndpoints() and PerformLocal() are not supported.
class ExtremaCS_DefaultImpl : public ExtremaCS_Impl
{
public:
  Standard_EXPORT void Initialize(const Adaptor3d_Curve&   theCurve,
                                  const Adaptor3d_Surface& theSurface) override;

  Standard_EXPORT void Initialize(const Adaptor3d_Curve&     theCurve,
                                  const Adaptor3d_Surface&   theSurface,
                                  const ExtremaCS::Domain3D& theDomain) override;

  Standard_EXPORT void Clear() override;

  Standard_EXPORT bool IsInitialized() const override;

  Standard_EXPORT void SetCurve(const Adaptor3d_Curve& theCurve) override;

  Standard_EXPORT void SetSurface(const Adaptor3d_Surface& theSurface) override;

  Standard_EXPORT void SetDomain(const ExtremaCS::Domain3D& theDomain) override;

  Standard_EXPORT ExtremaCS::Domain3D Domain() const override;

  Standard_EXPORT void SetConfig(const ExtremaCS::Config& theConfig) override;

  Standard_EXPORT const ExtremaCS::Config& GetConfig() const override;

  Standard_EXPORT const ExtremaCS::Result& Perform(const double                theTol,
                                                   const ExtremaCS::SearchMode theMode) override;

  Standard_EXPORT const ExtremaCS::Result& PerformWithEndpoints(
    const double                theTol,
    const ExtremaCS::SearchMode theMode) override;

  Standard_EXPORT std::optional<ExtremaCS::ExtremumResult> PerformLocal(
    const double theT,
    const double theU,
    const double theV,
    const double theTol) override;

private:
  //! Drops result and data of search after a change of surface, ranges or settings.
  void reset();

  //! Search from samples, see ExtremaCS::Config::IsSampledSearch.
  void performSampled(const ExtremaCS::SearchMode theMode);

  //! Classifies a solution of Extrema and adds it to result.
  void addSolution(const Extrema_POnCurv& theCurvePoint,
                   const Extrema_POnSurf& theSurfacePoint,
                   const double           theSquareDistance);

  //! Adds one pair of parallel geometry which has its constant distance.
  void addConstant(const double theSquareDistance);

private:
  occ::handle<Adaptor3d_Curve>   myCurve;                  //!< Curve
  occ::handle<Adaptor3d_Surface> mySurface;                //!< Surface
  ExtremaCS::Domain3D            myDomain;                 //!< Parameter ranges
  ExtremaCS::Config              myConfig;                 //!< Settings
  Extrema_ExtCS                  myExtrema;                //!< Search with data of surface
  bool                           myIsPrepared = false;     //!< Search has current surface data
  Extrema_GenExtCS               mySampled;                //!< Search from samples
  std::array<double, 4>          mySampledRanges{};        //!< Surface ranges of samples
  double                         mySampledTolerance = 0.0; //!< Surface tolerance of samples
  bool                           myHasSamples = false; //!< Samples are built for current surface
  ExtremaCS::Result              myResult;             //!< Result of last query
};

#endif // _ExtremaCS_DefaultImpl_HeaderFile
