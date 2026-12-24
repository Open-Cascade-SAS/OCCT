// Created on: 1991-04-11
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

#ifndef _AppParCurves_HeaderFile
#define _AppParCurves_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>

#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>

//! Parallel Approximation in n curves.
//! This package gives all the algorithms used to approximate a MultiLine
//! described by the tool MLineTool.
//! The result of the approximation will be a MultiCurve.
class AppParCurves
{
public:
  DEFINE_STANDARD_ALLOC

  //! Computes Bernstein polynomials of degree NbPoles - 1.
  //! @param[in] NbPoles number of polynomials, at least 2
  //! @param[in] U parameters, with any bounds
  //! @param[out] A values: rows have bounds of U, columns have bounds 1..NbPoles
  Standard_EXPORT static void BernsteinMatrix(const int                         NbPoles,
                                              const NCollection_Array1<double>& U,
                                              NCollection_Array2<double>&       A);

  //! Computes Bernstein polynomials of degree NbPoles - 1 and their derivatives.
  //! @param[in] NbPoles number of polynomials, at least 2
  //! @param[in] U parameters, with any bounds
  //! @param[out] A values: rows have bounds of U, columns have bounds 1..NbPoles
  //! @param[out] DA first derivatives, with bounds of A
  Standard_EXPORT static void Bernstein(const int                         NbPoles,
                                        const NCollection_Array1<double>& U,
                                        NCollection_Array2<double>&       A,
                                        NCollection_Array2<double>&       DA);

  //! Computes second derivatives of Bernstein polynomials at one parameter.
  //! @param[in] U parameter
  //! @param[out] DDA second derivatives, bounds 1..n for n polynomials, n is at least 2
  Standard_EXPORT static void SecondDerivativeBernstein(const double                U,
                                                        NCollection_Array1<double>& DDA);

  //! Computes B-spline basis functions and their derivatives.
  //! @param[in] NbPoles number of functions
  //! @param[in] Degree degree of functions
  //! @param[in] Parameters parameters in ascending order, with any bounds
  //! @param[in] FlatKnots flat knots, with bounds 1..NbPoles + Degree + 1
  //! @param[out] A values: rows have bounds of Parameters, columns have bounds 1..NbPoles
  //! @param[out] DA first derivatives, with bounds of A
  //! @param[out] Index number of zero functions before first non-zero one, for each parameter; it
  //!   has bounds of Parameters
  Standard_EXPORT static void SplineFunction(const int                         NbPoles,
                                             const int                         Degree,
                                             const NCollection_Array1<double>& Parameters,
                                             const NCollection_Array1<double>& FlatKnots,
                                             NCollection_Array2<double>&       A,
                                             NCollection_Array2<double>&       DA,
                                             NCollection_Array1<int>&          Index);
};

#endif // _AppParCurves_HeaderFile
