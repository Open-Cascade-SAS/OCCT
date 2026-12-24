// Created on: 1997-10-29
// Created by: Roman BORISOV
// Copyright (c) 1997-1999 Matra Datavision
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

#ifndef _FEmTool_SparseMatrix_HeaderFile
#define _FEmTool_SparseMatrix_HeaderFile

#include <Standard.hxx>

#include <Standard_Transient.hxx>
#include <Standard_Real.hxx>
#include <Standard_Integer.hxx>
#include <NCollection_Array1.hxx>

//! Sparse Matrix definition
class FEmTool_SparseMatrix : public Standard_Transient
{

public:
  Standard_EXPORT virtual void Init(const double Value) = 0;

  Standard_EXPORT virtual double& ChangeValue(const int I, const int J) = 0;

  //! To make a Factorization of <me>
  Standard_EXPORT virtual bool Decompose() = 0;

  //! Direct Solve of AX = B
  //! @param[in] B right part: RowNumber() elements with any bounds
  //! @param[out] X solution: ColNumber() elements with any bounds
  Standard_EXPORT virtual void Solve(const NCollection_Array1<double>& B,
                                     NCollection_Array1<double>&       X) const = 0;

  //! Make Preparation to iterative solve
  Standard_EXPORT virtual bool Prepare() = 0;

  //! Iterative solve of AX = B
  Standard_EXPORT virtual void Solve(const NCollection_Array1<double>& B,
                                     const NCollection_Array1<double>& Init,
                                     NCollection_Array1<double>&       X,
                                     NCollection_Array1<double>&       Residual,
                                     const double                      Tolerance    = 1.0e-8,
                                     const int                         NbIterations = 50) const = 0;

  //! returns the product of a SparseMatrix by a vector.
  //! @param[in] X vector: ColNumber() elements with any bounds
  //! @param[out] MX product: RowNumber() elements with any bounds. It must not be array X.
  Standard_EXPORT virtual void Multiplied(const NCollection_Array1<double>& X,
                                          NCollection_Array1<double>&       MX) const = 0;

  //! returns the row range of a matrix.
  Standard_EXPORT virtual int RowNumber() const = 0;

  //! returns the column range of the matrix.
  Standard_EXPORT virtual int ColNumber() const = 0;

  DEFINE_STANDARD_RTTIEXT(FEmTool_SparseMatrix, Standard_Transient)
};

#endif // _FEmTool_SparseMatrix_HeaderFile
