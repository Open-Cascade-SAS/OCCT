// Created on: 2014-06-23
// Created by: Alexander Malyshev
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

#ifndef _Extrema_GlobOptFuncCS_HeaderFile
#define _Extrema_GlobOptFuncCS_HeaderFile

#include <Standard_DefineAlloc.hxx>
#include <Adaptor3d_Surface.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>

#include <array>

//! This class implements function which calculate square Eucluidean distance
//! between point on curve and point on surface in case of continuity is C2.
class Extrema_GlobOptFuncCS
{
public:
  DEFINE_STANDARD_ALLOC

  //! Curve and surface should exist during all the lifetime of Extrema_GlobOptFuncCS.
  Standard_EXPORT Extrema_GlobOptFuncCS(const Adaptor3d_Curve* C, const Adaptor3d_Surface* S);

  Standard_EXPORT bool Value(const MathUtils_Vector& theX, double& theF);

  Standard_EXPORT bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG);

  Standard_EXPORT bool Values(const MathUtils_Vector& theX, double& theF, MathUtils_Vector& theG);

  Standard_EXPORT bool Values(const MathUtils_Vector& theX,
                              double&                 theF,
                              MathUtils_Vector&       theG,
                              MathUtils_Matrix&       theH);

  //! Gauss-Newton estimate of diagonal inverse Hessian at last gradient point.
  Standard_EXPORT bool InitialInverseHessian(const MathUtils_Vector& theX,
                                             MathUtils_Vector&       theDiagonal) const;

private:
  bool checkInputData(const MathUtils_Vector& X, double& cu, double& su, double& sv);

  void valueAndGradient(double cu, double su, double sv, double& F, MathUtils_Vector& G);

  void hessian(double cu, double su, double sv, MathUtils_Matrix& H);

  Extrema_GlobOptFuncCS& operator=(const Extrema_GlobOptFuncCS& theOther) = delete;

  const Adaptor3d_Curve*   myC;
  const Adaptor3d_Surface* myS;
  std::array<double, 3>    mySquares{}; //!< Squared t, U, V derivatives at last gradient.
};

#endif
