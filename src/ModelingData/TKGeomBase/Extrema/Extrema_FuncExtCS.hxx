// Created on: 1996-01-22
// Created by: Laurent PAINNOT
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

#ifndef _Extrema_FuncExtCS_HeaderFile
#define _Extrema_FuncExtCS_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>

#include <gp_Pnt.hxx>
#include <Extrema_POnCurv.hxx>
#include <Extrema_POnSurf.hxx>
#include <MathUtils_Vector.hxx>
class Adaptor3d_Curve;
class Adaptor3d_Surface;
class MathUtils_Matrix;

//! Function to find extrema of the
//! distance between a curve and a surface.
class Extrema_FuncExtCS
{
public:
  DEFINE_STANDARD_ALLOC

  Standard_EXPORT Extrema_FuncExtCS();

  Standard_EXPORT Extrema_FuncExtCS(const Adaptor3d_Curve& C, const Adaptor3d_Surface& S);

  //! sets the field mysurf of the function.
  Standard_EXPORT void Initialize(const Adaptor3d_Curve& C, const Adaptor3d_Surface& S);

  Standard_EXPORT int NbVariables() const;

  Standard_EXPORT int NbEquations() const;

  //! Calculation of Fi(U,V).
  Standard_EXPORT bool Value(const MathUtils_Vector& UV, MathUtils_Vector& F);

  //! Calculation of Fi(U,V) and Fi'(U,V).
  Standard_EXPORT bool Values(const MathUtils_Vector& UV,
                              MathUtils_Vector&       F,
                              MathUtils_Matrix&       DF);

  //! Returns point on curve of last evaluation.
  Extrema_POnCurv PointOnCurve() const { return Extrema_POnCurv(myt, myP1); }

  //! Returns point on surface of last evaluation.
  Extrema_POnSurf PointOnSurface() const { return Extrema_POnSurf(myU, myV, myP2); }

  //! Returns square distance of last evaluation.
  double SquareDistance() const { return myP1.SquareDistance(myP2); }

private:
  const Adaptor3d_Curve*   myC;
  const Adaptor3d_Surface* myS;
  gp_Pnt                   myP1;
  gp_Pnt                   myP2;
  double                   myt;
  double                   myU;
  double                   myV;
  bool                     myCinit;
  bool                     mySinit;
};

#endif // _Extrema_FuncExtCS_HeaderFile
