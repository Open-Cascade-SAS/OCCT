// Created on: 1996-06-04
// Created by: Stagiaire Xuan Trang PHAMPHU
// Copyright (c) 1996-1999 Matra Datavision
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

#ifndef _BlendFunc_Corde_HeaderFile
#define _BlendFunc_Corde_HeaderFile

#include <Adaptor3d_Surface.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>
#include <MathUtils_Vector.hxx>

class MathUtils_Matrix;

//! This function calculates point (pts) on the curve of
//! intersection between the normal to a curve (guide)
//! in a chosen parameter and a surface (surf), so
//! that pts was at a given distance from the guide.
//! X(1),X(2) are the parameters U,V of pts on surf.
class BlendFunc_Corde
{
public:
  DEFINE_STANDARD_ALLOC

  Standard_EXPORT BlendFunc_Corde(const occ::handle<Adaptor3d_Surface>& S,
                                  const occ::handle<Adaptor3d_Curve>&   CGuide);

  Standard_EXPORT void SetParam(const double Param);

  Standard_EXPORT void SetDist(const double Dist);

  //! computes the values <F> of the Function for the
  //! variable <X>.
  //! Returns True if the computation was done successfully,
  //! False otherwise.
  Standard_EXPORT bool Value(const MathUtils_Vector& X, MathUtils_Vector& F);

  //! returns the values <F> of the functions and the derivatives
  //! <D> for the variable <X>.
  //! Returns True if the computation was done successfully,
  //! False otherwise.
  Standard_EXPORT bool Values(const MathUtils_Vector& X, MathUtils_Vector& F, MathUtils_Matrix& D);

  Standard_EXPORT const gp_Pnt& PointOnS() const;

  //! returns the point of parameter <Param> on CGuide
  Standard_EXPORT const gp_Pnt& PointOnGuide() const;

  //! returns the normal to CGuide at Ptgui.
  Standard_EXPORT const gp_Vec& NPlan() const;

  //! Returns True when it is not possible to compute
  //! the tangent vectors at PointOnS.
  Standard_EXPORT bool IsTangencyPoint() const;

  //! Returns the tangent vector at PointOnS, in 3d space.
  Standard_EXPORT const gp_Vec& TangentOnS() const;

  //! Returns the tangent vector at PointOnS, in the
  //! parametric space of the first surface.
  Standard_EXPORT const gp_Vec2d& Tangent2dOnS() const;

  //! Derivative of functions by parameter of guideline,
  //! at point of last call of Value() or Values().
  Standard_EXPORT void DerFguide(gp_Vec2d& DerF) const;

  //! Returns False if Sol is not solution else returns
  //! True and updates the fields tgs and tg2d
  Standard_EXPORT bool IsSolution(const MathUtils_Vector& Sol, const double Tol);

private:
  //! Fills values from current point on surface.
  void fillValues(MathUtils_Vector& F) const;

  //! Fills derivatives from current point on surface and its tangents.
  void fillDerivatives(const gp_Vec& D1U, const gp_Vec& D1V, MathUtils_Matrix& D) const;

  occ::handle<Adaptor3d_Surface> surf;
  occ::handle<Adaptor3d_Curve>   guide;
  gp_Pnt                         pts;
  gp_Pnt2d                       pt2d;
  double                         dis;
  double                         normtg;
  double                         theD;
  gp_Pnt                         ptgui;
  gp_Vec                         nplan;
  gp_Vec                         d1gui;
  gp_Vec                         d2gui;
  gp_Vec                         tgs;
  gp_Vec2d                       tg2d;
  bool                           istangent;
};

#endif // _BlendFunc_Corde_HeaderFile
