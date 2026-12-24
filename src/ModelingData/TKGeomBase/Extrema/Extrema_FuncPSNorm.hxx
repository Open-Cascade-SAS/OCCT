// Created on: 1991-07-24
// Created by: Michel CHAUVAT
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

#ifndef _Extrema_FunctPSNorm_HeaderFile
#define _Extrema_FunctPSNorm_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>

#include <gp_Pnt.hxx>
#include <Extrema_POnSurf.hxx>
#include <MathUtils_Vector.hxx>

class Adaptor3d_Surface;
class MathUtils_Matrix;

//! Functional for search of extremum of the distance between point P and
//! surface S, starting from approximate solution (u0, v0).
//!
//! Equations are solved for (u, v) by GeomLib_SystemSolver.
//!
//! Denoting derivatives of the surface S(u,v) by u and v, respectively, as
//! Su and Sv, the two functions to be nullified are:
//!
//! F1(u,v) = (S - P) * Su
//! F2(u,v) = (S - P) * Sv
//!
//! The derivatives of the functional are:
//!
//! Duf1(u,v) = Su^2    + (S-P) * Suu;
//! Dvf1(u,v) = Su * Sv + (S-P) * Suv
//! Duf2(u,v) = Sv * Su + (S-P) * Suv = Dvf1
//! Dvf2(u,v) = Sv^2    + (S-P) * Svv
//!
//! Here * denotes scalar product, and ^2 is square power.
class Extrema_FuncPSNorm
{
public:
  DEFINE_STANDARD_ALLOC

  Standard_EXPORT Extrema_FuncPSNorm();

  Standard_EXPORT Extrema_FuncPSNorm(const gp_Pnt& P, const Adaptor3d_Surface& S);

  //! sets the field mysurf of the function.
  Standard_EXPORT void Initialize(const Adaptor3d_Surface& S);

  //! sets the field mysurf of the function.
  Standard_EXPORT void SetPoint(const gp_Pnt& P);

  Standard_EXPORT int NbVariables() const;

  Standard_EXPORT int NbEquations() const;

  //! Calculate Fi(U,V).
  Standard_EXPORT bool Value(const MathUtils_Vector& UV, MathUtils_Vector& F);

  //! Calculate Fi(U,V) and Fi'(U,V).
  Standard_EXPORT bool Values(const MathUtils_Vector& UV,
                              MathUtils_Vector&       F,
                              MathUtils_Matrix&       DF);

  //! Returns surface point of last evaluation.
  Extrema_POnSurf Point() const { return Extrema_POnSurf(myU, myV, myPs); }

  //! Returns square distance of last evaluation.
  double SquareDistance() const { return myPs.SquareDistance(myP); }

private:
  gp_Pnt                   myP;
  const Adaptor3d_Surface* myS;
  double                   myU;
  double                   myV;
  gp_Pnt                   myPs;
  bool                     myPinit;
  bool                     mySinit;
};

#endif // _Extrema_FunctPSNorm_HeaderFile
