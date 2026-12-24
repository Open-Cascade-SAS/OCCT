// Created on: 1991-05-13
// Created by: Laurent PAINNOT
// Copyright (c) 1991-1999 Matra Datavision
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

#ifndef _Geom2dGcc_FunctionTanCuCuOnCu_HeaderFile
#define _Geom2dGcc_FunctionTanCuCuOnCu_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>

#include <Geom2dAdaptor_Curve.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Pnt2d.hxx>
#include <Geom2dGcc_Type2.hxx>
#include <MathUtils_Vector.hxx>
class gp_Vec2d;
class MathUtils_Matrix;

//! Equations of a circle tangent to two objects with its centre on a line, circle or curve.
//! Variables are parameter of each tangent curve, parameter of centre and radius. A point has no
//! parameter. Do not bound radius at 0: equations depend on its square, so derivative is zero there
//! and a solver cannot leave this bound.
class Geom2dGcc_FunctionTanCuCuOnCu
{
public:
  DEFINE_STANDARD_ALLOC

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const Geom2dAdaptor_Curve& C1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const gp_Circ2d&           OnCi,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const gp_Circ2d&           C1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const gp_Circ2d&           OnCi,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const gp_Lin2d&            L1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const gp_Circ2d&           OnCi,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const Geom2dAdaptor_Curve& C1,
                                                const gp_Pnt2d&            P2,
                                                const gp_Circ2d&           OnCi,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const Geom2dAdaptor_Curve& C1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const gp_Lin2d&            OnLi,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const gp_Circ2d&           C1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const gp_Lin2d&            OnLi,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const gp_Lin2d&            L1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const gp_Lin2d&            OnLi,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const Geom2dAdaptor_Curve& C1,
                                                const gp_Pnt2d&            P2,
                                                const gp_Lin2d&            OnLi,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const Geom2dAdaptor_Curve& C1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const Geom2dAdaptor_Curve& OnCu,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const gp_Circ2d&           C1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const Geom2dAdaptor_Curve& OnCu,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const gp_Lin2d&            L1,
                                                const Geom2dAdaptor_Curve& C2,
                                                const Geom2dAdaptor_Curve& OnCu,
                                                const double               Rad);

  Standard_EXPORT Geom2dGcc_FunctionTanCuCuOnCu(const Geom2dAdaptor_Curve& C1,
                                                const gp_Pnt2d&            P1,
                                                const Geom2dAdaptor_Curve& OnCu,
                                                const double               Rad);

  Standard_EXPORT void InitDerivative(const MathUtils_Vector& X,
                                      gp_Pnt2d&               Point1,
                                      gp_Pnt2d&               Point2,
                                      gp_Pnt2d&               Point3,
                                      gp_Vec2d&               Tan1,
                                      gp_Vec2d&               Tan2,
                                      gp_Vec2d&               Tan3,
                                      gp_Vec2d&               D21,
                                      gp_Vec2d&               D22,
                                      gp_Vec2d&               D23);

  //! Returns the number of variables of the function.
  Standard_EXPORT int NbVariables() const;

  //! Returns the number of equations of the function.
  Standard_EXPORT int NbEquations() const;

  //! Computes the values of the Functions for the variable <X>.
  Standard_EXPORT bool Value(const MathUtils_Vector& X, MathUtils_Vector& F);

  //! Returns the values of the functions and the derivatives
  //! for the variable <X>.
  Standard_EXPORT bool Values(const MathUtils_Vector& X, MathUtils_Vector& F, MathUtils_Matrix& D);

private:
  //! True for a curve and a point, which has three unknowns and equations.
  bool isPointForm() const;

  //! Residuals of form with a point.
  void pointFormValues(const double      theRadius,
                       const gp_Vec2d&   theP2P3,
                       const gp_Vec2d&   theP3P1,
                       const gp_Vec2d&   theTan1,
                       MathUtils_Vector& theF) const;

  //! Jacobian of form with a point.
  void pointFormDerivatives(const double      theRadius,
                            const gp_Vec2d&   theP2P3,
                            const gp_Vec2d&   theP3P1,
                            const gp_Vec2d&   theTan1,
                            const gp_Vec2d&   theTan3,
                            const gp_Vec2d&   theD21,
                            MathUtils_Matrix& theD) const;

  Geom2dAdaptor_Curve Curv1;
  Geom2dAdaptor_Curve Curv2;
  gp_Circ2d           Circ1;
  gp_Lin2d            Lin1;
  gp_Pnt2d            Pnt2;
  gp_Circ2d           Circon;
  gp_Lin2d            Linon;
  Geom2dAdaptor_Curve Curvon;
  double              FirstRad;
  Geom2dGcc_Type2     TheType;
};

#endif // _Geom2dGcc_FunctionTanCuCuOnCu_HeaderFile
