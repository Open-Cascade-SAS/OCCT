// Created on: 2014-01-20
// Created by: Alexaner Malyshev
// Copyright (c) 2014-2014 OPEN CASCADE SAS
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
// commercial license or contractual agreement

#ifndef _Extrema_GlobOptFuncCC_HeaderFile
#define _Extrema_GlobOptFuncCC_HeaderFile

#include <Standard_DefineAlloc.hxx>
#include <Adaptor2d_Curve2d.hxx>
#include <Adaptor3d_Curve.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>

//! Squared distance between points on two curves. Value() needs C0 curves, Gradient() C1 curves and
//! Hessian() C2 curves. If continuity is lower, limit order of derivatives used by solver, see
//! MathOpt::LipschitzConfig::MaxDerivativeOrder.
class Extrema_GlobOptFuncCCC2
{
public:
  DEFINE_STANDARD_ALLOC

  Standard_EXPORT Extrema_GlobOptFuncCCC2(const Adaptor3d_Curve& C1, const Adaptor3d_Curve& C2);

  Standard_EXPORT Extrema_GlobOptFuncCCC2(const Adaptor2d_Curve2d& C1, const Adaptor2d_Curve2d& C2);

  Standard_EXPORT bool Value(const MathUtils_Vector& X, double& F);

  Standard_EXPORT bool Gradient(const MathUtils_Vector& X, MathUtils_Vector& G);

  Standard_EXPORT bool Values(const MathUtils_Vector& X, double& F, MathUtils_Vector& G);

  //! Computes matrix of second derivatives, used by MathOpt::LipschitzSolver.
  Standard_EXPORT bool Hessian(const MathUtils_Vector& X, MathUtils_Matrix& H);

  Standard_EXPORT bool Values(const MathUtils_Vector& X,
                              double&                 F,
                              MathUtils_Vector&       G,
                              MathUtils_Matrix&       H);

private:
  Extrema_GlobOptFuncCCC2& operator=(const Extrema_GlobOptFuncCCC2& theOther) = delete;

  const Adaptor3d_Curve *  myC1_3d, *myC2_3d;
  const Adaptor2d_Curve2d *myC1_2d, *myC2_2d;
  int                      myType;
};

#endif
