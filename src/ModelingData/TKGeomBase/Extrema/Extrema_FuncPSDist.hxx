// Created on: 2016-05-10
// Created by: Alexander MALYSHEV
// Copyright (c) 1991-1999 Matra Datavision
// Copyright (c) 1999-2016 OPEN CASCADE SAS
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

#ifndef _Extrema_FuncPSDsit_HeaderFile
#define _Extrema_FuncPSDsit_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>

#include <Adaptor3d_Surface.hxx>
#include <MathUtils_Vector.hxx>

#include <Standard_Boolean.hxx>

//! Functional for search of extremum of the square Euclidean distance between point P and
//! surface S, starting from approximate solution (u0, v0).
//!
//! Class is intended for use with MathOpt::BFGS and MathOpt::FRPR minimizers.
//!
//! The criteria is:
//! F = SquareDist(P, S(u, v)) - > min
//!
//! The first derivative are:
//! F1(u,v) = 2 * (S(u,v) - P) * Su
//! F2(u,v) = 2 * (S(u,v) - P) * Sv
//!
//! Su and Sv are first derivatives of the surface, * symbol means dot product.
class Extrema_FuncPSDist
{
public:
  DEFINE_STANDARD_ALLOC

  //! Constructor.
  Standard_EXPORT Extrema_FuncPSDist(const Adaptor3d_Surface& theS, const gp_Pnt& theP);

  //! Value.
  Standard_EXPORT bool Value(const MathUtils_Vector& X, double& F);

  //! Gradient.
  Standard_EXPORT bool Gradient(const MathUtils_Vector& X, MathUtils_Vector& G);

  //! Value and gradient.
  Standard_EXPORT bool Values(const MathUtils_Vector& X, double& F, MathUtils_Vector& G);

  //! Gauss-Newton estimate of diagonal inverse Hessian at last Gradient() or Values().
  Standard_EXPORT bool InitialInverseHessian(const MathUtils_Vector& X,
                                             MathUtils_Vector&       theDiagonal);

private:
  //! Check point is inside of the surface parameter space.
  //! Returns true if inside and false otherwise.
  bool IsInside(const MathUtils_Vector& X);

  const Extrema_FuncPSDist& operator=(const Extrema_FuncPSDist&) = delete;
  Extrema_FuncPSDist(const Extrema_FuncPSDist&)                  = delete;

  const Adaptor3d_Surface& mySurf;
  const gp_Pnt&            myP;
  double                   mySqD1U = 0.0; //!< Square of U derivative at last gradient.
  double                   mySqD1V = 0.0; //!< Square of V derivative at last gradient.
};
#endif // _Extrema_FuncPSDsit_HeaderFile
