// Created on: 1993-04-02
// Created by: Bruno DUMORTIER
// Copyright (c) 1993-1999 Matra Datavision
// Copyright (c) 1999-2014 OPEN CASCADE SAS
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

#ifndef _Adaptor2d_Curve2d_HeaderFile
#define _Adaptor2d_Curve2d_HeaderFile

#include <Bnd_Box2d.hxx>
#include <Geom2d_Curve.hxx>
#include <GeomAbs_CurveType.hxx>
#include <GeomAbs_Shape.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Elips2d.hxx>
#include <gp_Hypr2d.hxx>
#include <gp_Parab2d.hxx>
#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>
#include <NCollection_Array1.hxx>

class Geom2d_BezierCurve;
class Geom2d_BSplineCurve;

//! Root class for 2D curves on which geometric
//! algorithms work.
//! An adapted curve is an interface between the
//! services provided by a curve, and those required of
//! the curve by algorithms, which use it.
//! A derived concrete class is provided:
//! Geom2dAdaptor_Curve for a curve from the Geom2d package.
//!
//! Polynomial coefficients of BSpline curves used for their evaluation are
//! cached for better performance. Therefore these evaluations are not
//! thread-safe and parallel evaluations need to be prevented.
class Adaptor2d_Curve2d : public Standard_Transient
{
  DEFINE_STANDARD_RTTIEXT(Adaptor2d_Curve2d, Standard_Transient)
public:
  //! Shallow copy of adaptor
  Standard_EXPORT virtual occ::handle<Adaptor2d_Curve2d> ShallowCopy() const;

  Standard_EXPORT virtual double FirstParameter() const;

  Standard_EXPORT virtual double LastParameter() const;

  Standard_EXPORT virtual GeomAbs_Shape Continuity() const;

  //! If necessary, breaks the curve in intervals of
  //! continuity <S>. And returns the number of
  //! intervals.
  Standard_EXPORT virtual int NbIntervals(const GeomAbs_Shape S) const;

  //! Stores in <T> the parameters bounding the intervals
  //! of continuity <S>.
  //!
  //! The array must provide enough room to accommodate
  //! for the parameters. i.e. T.Length() > NbIntervals()
  Standard_EXPORT virtual void Intervals(NCollection_Array1<double>& T,
                                         const GeomAbs_Shape         S) const;

  //! Returns a curve equivalent of <me> between
  //! parameters <First> and <Last>. <Tol> is used to
  //! test for 3d points confusion.
  //! If <First> >= <Last>
  Standard_EXPORT virtual occ::handle<Adaptor2d_Curve2d> Trim(const double First,
                                                              const double Last,
                                                              const double Tol) const;

  Standard_EXPORT virtual bool IsClosed() const;

  Standard_EXPORT virtual bool IsPeriodic() const;

  Standard_EXPORT virtual double Period() const;

  //! Computes the point of parameter U on the curve.
  gp_Pnt2d Value(const double theU) const { return EvalD0(theU); }

  //! Computes the point of parameter U on the curve.
  void D0(const double theU, gp_Pnt2d& theP) const { theP = EvalD0(theU); }

  //! Computes the point of parameter U on the curve with its
  //! first derivative.
  //! Raised if the continuity of the current interval
  //! is not C1.
  void D1(const double theU, gp_Pnt2d& theP, gp_Vec2d& theV) const
  {
    const Geom2d_Curve::ResD1 aRes = EvalD1(theU);
    theP                           = aRes.Point;
    theV                           = aRes.D1;
  }

  //! Returns the point P of parameter U, the first and second
  //! derivatives V1 and V2.
  //! Raised if the continuity of the current interval
  //! is not C2.
  void D2(const double theU, gp_Pnt2d& theP, gp_Vec2d& theV1, gp_Vec2d& theV2) const
  {
    const Geom2d_Curve::ResD2 aRes = EvalD2(theU);
    theP                           = aRes.Point;
    theV1                          = aRes.D1;
    theV2                          = aRes.D2;
  }

  //! Returns the point P of parameter U, the first, the second
  //! and the third derivative.
  //! Raised if the continuity of the current interval
  //! is not C3.
  void D3(const double theU,
          gp_Pnt2d&    theP,
          gp_Vec2d&    theV1,
          gp_Vec2d&    theV2,
          gp_Vec2d&    theV3) const
  {
    const Geom2d_Curve::ResD3 aRes = EvalD3(theU);
    theP                           = aRes.Point;
    theV1                          = aRes.D1;
    theV2                          = aRes.D2;
    theV3                          = aRes.D3;
  }

  //! The returned vector gives the value of the derivative for the
  //! order of derivation N.
  //! Raised if the continuity of the current interval
  //! is not CN.
  //! Raised if N < 1.
  gp_Vec2d DN(const double theU, const int theN) const { return EvalDN(theU, theN); }

  //! Returns the parametric resolution corresponding
  //! to the real space resolution <R3d>.
  Standard_EXPORT virtual double Resolution(const double R3d) const;

  //! Returns the type of the curve in the current
  //! interval: Line, Circle, Ellipse, Hyperbola,
  //! Parabola, BezierCurve, BSplineCurve, OtherCurve.
  Standard_EXPORT virtual GeomAbs_CurveType GetType() const;

  Standard_EXPORT virtual gp_Lin2d Line() const;

  Standard_EXPORT virtual gp_Circ2d Circle() const;

  Standard_EXPORT virtual gp_Elips2d Ellipse() const;

  Standard_EXPORT virtual gp_Hypr2d Hyperbola() const;

  Standard_EXPORT virtual gp_Parab2d Parabola() const;

  Standard_EXPORT virtual int Degree() const;

  Standard_EXPORT virtual bool IsRational() const;

  Standard_EXPORT virtual int NbPoles() const;

  Standard_EXPORT virtual int NbKnots() const;

  Standard_EXPORT virtual int NbSamples() const;

  Standard_EXPORT virtual occ::handle<Geom2d_BezierCurve> Bezier() const;

  Standard_EXPORT virtual occ::handle<Geom2d_BSplineCurve> BSpline() const;

  //! Returns box containing curve image on parameter range.
  //! @param[in] theFirst first parameter of range
  //! @param[in] theLast last parameter of range
  //! @return box of curve on range, or whole box when bounds are not known
  [[nodiscard]] Standard_EXPORT virtual Bnd_Box2d Bounds(const double theFirst,
                                                         const double theLast) const;

  //! Computes the point of parameter U on the curve.
  //! Raises an exception on failure.
  [[nodiscard]] Standard_EXPORT virtual gp_Pnt2d EvalD0(const double theU) const;

  //! Computes the point and first derivative at parameter U.
  //! Raises an exception on failure.
  [[nodiscard]] Standard_EXPORT virtual Geom2d_Curve::ResD1 EvalD1(const double theU) const;

  //! Computes the point and first two derivatives at parameter U.
  //! Raises an exception on failure.
  [[nodiscard]] Standard_EXPORT virtual Geom2d_Curve::ResD2 EvalD2(const double theU) const;

  //! Computes the point and first three derivatives at parameter U.
  //! Raises an exception on failure.
  [[nodiscard]] Standard_EXPORT virtual Geom2d_Curve::ResD3 EvalD3(const double theU) const;

  //! Computes the Nth derivative at parameter U.
  //! Raises an exception on failure.
  [[nodiscard]] Standard_EXPORT virtual gp_Vec2d EvalDN(const double theU, const int theN) const;

  Standard_EXPORT ~Adaptor2d_Curve2d() override;
};

#endif // _Adaptor2d_Curve2d_HeaderFile
