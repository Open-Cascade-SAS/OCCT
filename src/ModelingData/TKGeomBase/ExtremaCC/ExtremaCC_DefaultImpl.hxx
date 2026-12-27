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

#ifndef _ExtremaCC_DefaultImpl_HeaderFile
#define _ExtremaCC_DefaultImpl_HeaderFile

#include <ExtremaCC_Impl.hxx>

#include <array>
#include <optional>

//! Default implementation of ExtremaCC_Impl by Extrema algorithms.
//! PerformWithEndpoints() is not supported. PerformLocal() works for 3D curves only.
class ExtremaCC_DefaultImpl : public ExtremaCC_Impl
{
public:
  Standard_EXPORT void Initialize(const Adaptor3d_Curve& theCurve1,
                                  const Adaptor3d_Curve& theCurve2) override;

  Standard_EXPORT void Initialize(const Adaptor3d_Curve&     theCurve1,
                                  const Adaptor3d_Curve&     theCurve2,
                                  const ExtremaCC::Domain2D& theDomain) override;

  Standard_EXPORT void SetCurve1(const Adaptor3d_Curve& theCurve) override;

  Standard_EXPORT void SetCurve2(const Adaptor3d_Curve& theCurve) override;

  Standard_EXPORT void Initialize(const Adaptor2d_Curve2d& theCurve1,
                                  const Adaptor2d_Curve2d& theCurve2) override;

  Standard_EXPORT void Initialize(const Adaptor2d_Curve2d&   theCurve1,
                                  const Adaptor2d_Curve2d&   theCurve2,
                                  const ExtremaCC::Domain2D& theDomain) override;

  Standard_EXPORT void SetCurve1(const Adaptor2d_Curve2d& theCurve) override;

  Standard_EXPORT void SetCurve2(const Adaptor2d_Curve2d& theCurve) override;

  Standard_EXPORT void Clear() override;

  Standard_EXPORT bool IsInitialized() const override;

  Standard_EXPORT void SetDomain(const ExtremaCC::Domain2D& theDomain) override;

  Standard_EXPORT ExtremaCC::Domain2D Domain() const override;

  Standard_EXPORT void SetConfig(const ExtremaCC::Config& theConfig) override;

  Standard_EXPORT const ExtremaCC::Config& GetConfig() const override;

  Standard_EXPORT const ExtremaCC::Result& Perform(
    const double                theTol,
    const ExtremaCC::SearchMode theMode) const override;

  Standard_EXPORT const ExtremaCC::Result& PerformWithEndpoints(
    const double                theTol,
    const ExtremaCC::SearchMode theMode) const override;

  Standard_EXPORT std::optional<ExtremaCC::ExtremumResult> PerformLocal(
    const double theU1,
    const double theU2,
    const double theTol) const override;

  Standard_EXPORT std::array<std::optional<ExtremaCC::ExtremumResult>, 4> EndDistances()
    const override;

private:
  //! Converts a pair of points of Extrema.
  template <class PointOnCurve>
  static ExtremaCC::ExtremumResult extremum(const PointOnCurve& thePoint1,
                                            const PointOnCurve& thePoint2,
                                            const double        theSquareDistance);

  //! Returns tolerance of parameters.
  double tolerance() const;

  //! Searches extrema of two curves of one dimension.
  template <class CurveCurve, class PointCurve, class PointOnCurve, class Adaptor>
  void perform(const Adaptor&              theCurve1,
               const Adaptor&              theCurve2,
               const ExtremaCC::SearchMode theMode) const;

  //! Takes solutions of a performed search.
  template <class PointCurve, class PointOnCurve, class CurveCurve, class Adaptor>
  void collect(const CurveCurve&           theExtrema,
               const Adaptor&              theCurve1,
               const Adaptor&              theCurve2,
               const ExtremaCC::SearchMode theMode) const;

  //! Adds one pair of parallel curves which has their constant distance.
  template <class PointCurve, class PointOnCurve, class Adaptor>
  void addConstant(const Adaptor& theCurve1,
                   const Adaptor& theCurve2,
                   const double   theSquareDistance) const;

private:
  occ::handle<Adaptor3d_Curve>   myCurve1_3d; //!< First curve if it is 3D
  occ::handle<Adaptor3d_Curve>   myCurve2_3d; //!< Second curve if it is 3D
  occ::handle<Adaptor2d_Curve2d> myCurve1_2d; //!< First curve if it is 2D
  occ::handle<Adaptor2d_Curve2d> myCurve2_2d; //!< Second curve if it is 2D
  ExtremaCC::Domain2D            myDomain;    //!< Parameter ranges
  ExtremaCC::Config              myConfig;    //!< Settings
  mutable ExtremaCC::Result      myResult;    //!< Result of last query
};

#endif // _ExtremaCC_DefaultImpl_HeaderFile
