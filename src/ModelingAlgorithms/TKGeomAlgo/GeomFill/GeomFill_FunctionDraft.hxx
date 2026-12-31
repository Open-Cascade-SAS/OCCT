// Created on: 1998-04-27
// Created by: Stephanie HUMEAU
// Copyright (c) 1998-1999 Matra Datavision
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

#ifndef _GeomFill_FunctionDraft_HeaderFile
#define _GeomFill_FunctionDraft_HeaderFile

#include <Adaptor3d_Surface.hxx>
#include <MathUtils_Vector.hxx>
#include <Standard_DefineAlloc.hxx>

class MathUtils_Matrix;
class gp_Vec;
class GeomFill_Tensor;

class GeomFill_FunctionDraft
{
public:
  DEFINE_STANDARD_ALLOC

  Standard_EXPORT GeomFill_FunctionDraft(const occ::handle<Adaptor3d_Surface>& S,
                                         const occ::handle<Adaptor3d_Curve>&   C);

  //! returns the number of variables of the function.
  Standard_EXPORT int NbVariables() const;

  //! returns the number of equations of the function.
  Standard_EXPORT int NbEquations() const;

  //! computes the values <F> of the Functions for the
  //! variable <X>.
  //! Returns True if the computation was done successfully,
  //! False otherwise.
  Standard_EXPORT bool Value(const MathUtils_Vector& X, MathUtils_Vector& F);

  //! returns the values <F> of the functions and the derivatives
  //! <D> for the variable <X>.
  //! Returns True if the computation was done successfully,
  //! False otherwise.
  Standard_EXPORT bool Values(const MathUtils_Vector& X, MathUtils_Vector& F, MathUtils_Matrix& D);

  //! Computes derivatives of functions by parameter of section curve.
  //! @param[in]  C     section curve
  //! @param[in]  Param parameter of section curve
  //! @param[in]  W     parameter on generatrix
  //! @param[in]  dD    derivative of direction of generatrix
  //! @param[out] F     derivatives of functions
  //! @return true
  Standard_EXPORT bool DerivT(const occ::handle<Adaptor3d_Curve>& C,
                              const double                        Param,
                              const double                        W,
                              const gp_Vec&                       dD,
                              MathUtils_Vector&                   F);

  //! Computes second derivatives of functions by parameter of section curve.
  //! @param[in]  C     section curve
  //! @param[in]  Param parameter of section curve
  //! @param[in]  W     parameter on generatrix
  //! @param[in]  d2D   second derivative of direction of generatrix
  //! @param[out] F     second derivatives of functions
  //! @return true
  Standard_EXPORT bool Deriv2T(const occ::handle<Adaptor3d_Curve>& C,
                               const double                        Param,
                               const double                        W,
                               const gp_Vec&                       d2D,
                               MathUtils_Vector&                   F);

  //! Computes mixed derivatives by parameter of section curve and variables.
  //! @param[in]  dD derivative of direction of generatrix
  //! @param[out] D  mixed derivatives
  //! @return true
  Standard_EXPORT bool DerivTX(const gp_Vec& dD, MathUtils_Matrix& D);

  //! returns the values <T> of the X2 derivatives for
  //! the parameter Param.
  Standard_EXPORT bool Deriv2X(const MathUtils_Vector& X, GeomFill_Tensor& T);

private:
  occ::handle<Adaptor3d_Curve>   TheCurve;
  occ::handle<Adaptor3d_Surface> TheSurface;
};

#endif // _GeomFill_FunctionDraft_HeaderFile
