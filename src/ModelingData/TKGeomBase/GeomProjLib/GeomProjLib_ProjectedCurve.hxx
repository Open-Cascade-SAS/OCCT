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

#ifndef _GeomProjLib_ProjectedCurve_HeaderFile
#define _GeomProjLib_ProjectedCurve_HeaderFile

#include <Adaptor2d_Curve2d.hxx>
#include <Adaptor3d_Curve.hxx>
#include <gp_Ax3.hxx>

//! Exact parallel projection of a 3D curve adaptor into plane coordinates.
//!
//! Maps P to Q = P - D * ((P - O).N) / (D.N) in plane coordinate frame.
//! Parameters and continuity intervals are inherited. No geometry is fitted or stored.
//!
//! Source adaptor is retained and must not be modified while in use.
class GeomProjLib_ProjectedCurve : public Adaptor2d_Curve2d
{
public:
  //! Retain a source adaptor and project orthogonally into plane frame.
  //! @param[in] theCurve source curve, not null
  //! @param[in] thePlane plane frame
  Standard_EXPORT GeomProjLib_ProjectedCurve(const occ::handle<Adaptor3d_Curve>& theCurve,
                                             const gp_Ax3&                       thePlane);

  //! Retain a source adaptor and project along specified direction.
  //! @param[in] theCurve source curve, not null
  //! @param[in] thePlane plane frame
  //! @param[in] theDirection projection direction, not parallel to plane
  Standard_EXPORT GeomProjLib_ProjectedCurve(const occ::handle<Adaptor3d_Curve>& theCurve,
                                             const gp_Ax3&                       thePlane,
                                             const gp_Dir&                       theDirection);

  //! Copy source adaptor's evaluation state, sharing its immutable geometry.
  Standard_EXPORT occ::handle<Adaptor2d_Curve2d> ShallowCopy() const override;

  //! Return source first parameter.
  double FirstParameter() const override { return myCurve->FirstParameter(); }

  //! Return source last parameter.
  double LastParameter() const override { return myCurve->LastParameter(); }

  //! Return guaranteed source continuity. Projection may increase it.
  GeomAbs_Shape Continuity() const override { return myCurve->Continuity(); }

  //! Return source continuity interval count.
  int NbIntervals(const GeomAbs_Shape theShape) const override
  {
    return myCurve->NbIntervals(theShape);
  }

  //! Copy source interval boundaries without changing their parameterization.
  void Intervals(NCollection_Array1<double>& theValues, const GeomAbs_Shape theShape) const override
  {
    myCurve->Intervals(theValues, theShape);
  }

  //! Trim source adaptor and retain projection frame.
  Standard_EXPORT occ::handle<Adaptor2d_Curve2d> Trim(const double theFirst,
                                                      const double theLast,
                                                      const double theTolerance) const override;
  //! Test finite projected endpoints with Precision::Confusion(), as curve adaptors do.
  Standard_EXPORT bool IsClosed() const override;

  //! Return source periodicity. Any source period is also a projection period.
  bool IsPeriodic() const override { return myCurve->IsPeriodic(); }

  //! Return source period. Requires a periodic source.
  double Period() const override { return myCurve->Period(); }

  //! Account for projection operator norm 1/abs(N.D) in source resolution.
  double Resolution(const double theTolerance) const override
  {
    return myCurve->Resolution(theTolerance * myNormalComponent);
  }

  //! Return OtherCurve. No equivalent elementary representation is asserted.
  GeomAbs_CurveType GetType() const override { return GeomAbs_OtherCurve; }

  //! Project source point at its native parameter.
  Standard_EXPORT gp_Pnt2d EvalD0(const double theParameter) const override;
  //! Project source point and first derivative in one evaluation.
  Standard_EXPORT Geom2d_Curve::ResD1 EvalD1(const double theParameter) const override;
  //! Project source point and first two derivatives in one evaluation.
  Standard_EXPORT Geom2d_Curve::ResD2 EvalD2(const double theParameter) const override;
  //! Project source point and first three derivatives in one evaluation.
  Standard_EXPORT Geom2d_Curve::ResD3 EvalD3(const double theParameter) const override;
  //! Project derivative of order theOrder. Requires theOrder >= 1.
  Standard_EXPORT gp_Vec2d EvalDN(const double theParameter, const int theOrder) const override;

  DEFINE_STANDARD_RTTIEXT(GeomProjLib_ProjectedCurve, Adaptor2d_Curve2d)

private:
  //! Map a point, including plane-origin translation.
  gp_Pnt2d projectPoint(const gp_Pnt& thePoint) const;
  //! Map a derivative vector without translation.
  gp_Vec2d projectVector(const gp_Vec& theVector) const;

  occ::handle<Adaptor3d_Curve> myCurve;
  gp_Ax3                       myPlane;
  gp_Dir                       myDirection;
  gp_XYZ                       myX;
  gp_XYZ                       myY;
  double                       myNormalComponent;
};

#endif // _GeomProjLib_ProjectedCurve_HeaderFile
