// Created on: 1993-04-07
// Created by: Laurent BUCHARD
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

#ifndef _IntCurveSurface_TheCSFunctionOfHInter_HeaderFile
#define _IntCurveSurface_TheCSFunctionOfHInter_HeaderFile

#include <Adaptor3d_Curve.hxx>
#include <Adaptor3d_Surface.hxx>
#include <gp_Pnt.hxx>
#include <MathUtils_Vector.hxx>
#include <Standard_DefineAlloc.hxx>

class Adaptor3d_HSurfaceTool;
class IntCurveSurface_TheHCurveTool;
class MathUtils_Matrix;

class IntCurveSurface_TheCSFunctionOfHInter
{
public:
  DEFINE_STANDARD_ALLOC

  Standard_EXPORT IntCurveSurface_TheCSFunctionOfHInter(const occ::handle<Adaptor3d_Surface>& S,
                                                        const occ::handle<Adaptor3d_Curve>&   C);

  Standard_EXPORT int NbVariables() const;

  Standard_EXPORT int NbEquations() const;

  Standard_EXPORT bool Value(const MathUtils_Vector& X, MathUtils_Vector& F);

  Standard_EXPORT bool Values(const MathUtils_Vector& X, MathUtils_Vector& F, MathUtils_Matrix& D);

  Standard_EXPORT const gp_Pnt& Point() const;

  Standard_EXPORT double Root() const;

  Standard_EXPORT const occ::handle<Adaptor3d_Surface>& AuxillarSurface() const;

  Standard_EXPORT const occ::handle<Adaptor3d_Curve>& AuxillarCurve() const;

private:
  occ::handle<Adaptor3d_Surface> surface;
  occ::handle<Adaptor3d_Curve>   curve;
  gp_Pnt                         p;
  double                         f;
};

#endif // _IntCurveSurface_TheCSFunctionOfHInter_HeaderFile
