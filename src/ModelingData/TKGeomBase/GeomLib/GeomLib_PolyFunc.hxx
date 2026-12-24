// Created on: 1998-09-22
// Created by: Philippe MANGINGeomLib_PolyFunc.c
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

#ifndef _GeomLib_PolyFunc_HeaderFile
#define _GeomLib_PolyFunc_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>

#include <MathUtils_Vector.hxx>
#include <NCollection_Array1.hxx>

//! Derivative of a polynomial, with its own derivative, as a function of one variable.
class GeomLib_PolyFunc
{
public:
  DEFINE_STANDARD_ALLOC

  //! Sets function to derivative of a polynomial.
  //! @param[in] Coeffs coefficients of polynomial, constant one first: at least two values with
  //!   lower bound 1
  Standard_EXPORT GeomLib_PolyFunc(const NCollection_Array1<double>& Coeffs);

  //! computes the value <F>of the function for the variable <X>.
  //! Returns True if the calculation were successfully done,
  //! False otherwise.
  Standard_EXPORT bool Value(const double X, double& F);

  //! computes the derivative <D> of the function
  //! for the variable <X>.
  //! Returns True if the calculation were successfully done,
  //! False otherwise.
  Standard_EXPORT bool Derivative(const double X, double& D);

  //! computes the value <F> and the derivative <D> of the
  //! function for the variable <X>.
  //! Returns True if the calculation were successfully done,
  //! False otherwise.
  Standard_EXPORT bool Values(const double X, double& F, double& D);

private:
  MathUtils_Vector myCoeffs; //!< coefficients of derivative, constant one first
};

#endif // _GeomLib_PolyFunc_HeaderFile
