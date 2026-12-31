// Copyright (c) 2025 OPEN CASCADE SAS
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

#ifndef _MathLin_Jacobi_HeaderFile
#define _MathLin_Jacobi_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Types.hxx>
#include <MathUtils_Core.hxx>
#include <MathLin_Utils.hxx>

#include <cmath>
#include <algorithm>
#include <optional>
#include <utility>

namespace MathLin
{
using MathUtils::Status;

namespace JacobiDetail
{

//! Cyclic Jacobi iteration for a symmetric matrix, without scaling; used by Jacobi().
//! @param[in,out] theA symmetric n x n matrix; only diagonal and upper triangle are read, and
//!                elements above diagonal are destroyed
//! @param[out] theValues n eigenvalues
//! @param[out] theVectors n x n matrix with eigenvectors as columns
//! @param[out] theNbRotations number of plane rotations
//! @param[in] theSortDescending true to sort eigenvalues in descending order, false to keep order
//!   of diagonal elements which converged to them
//! @return false if sweep limit was reached
Standard_EXPORT bool Diagonalize(MathUtils_Matrix& theA,
                                 MathUtils_Vector& theValues,
                                 MathUtils_Matrix& theVectors,
                                 uint32_t&         theNbRotations,
                                 bool              theSortDescending = true);

} // namespace JacobiDetail

//! Eigenvalues and orthonormal eigenvectors of a symmetric matrix by cyclic Jacobi rotations.
//! Symmetry is required within n * eps * max|A|; upper triangle is used.
//! @param theA input symmetric matrix (n x n)
//! @param theSortDescending true to sort eigenvalues in descending order, false to keep order of
//!   diagonal elements which converged to them
//! @return eigenvalue result
inline MathUtils::EigenResult Jacobi(const MathUtils_Matrix& theA, bool theSortDescending = true)
{
  MathUtils::EigenResult aResult;

  const size_t aN = theA.RowSize();

  if (theA.ColSize() != aN || aN == 0 || !MathUtils::IsFinite(theA))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  if (aN == 1)
  {
    aResult.EigenValues  = MathUtils_Vector(size_t{1}, theA.At(0, 0));
    aResult.EigenVectors = MathUtils_Matrix(size_t{1}, size_t{1}, 1.0);
    aResult.Status       = Status::OK;
    return aResult;
  }

  double aScale = 0.0;
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = 0; j < aN; ++j)
    {
      aScale = std::max(aScale, std::abs(theA.At(i, j)));
    }
  }
  // Rounding error of a computed symmetric matrix is proportional to its elements and dimension.
  const double anAsymmetryLimit = MathUtils::THE_EPSILON * static_cast<double>(aN) * aScale;
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = i + 1; j < aN; ++j)
    {
      if (std::abs(theA.At(i, j) - theA.At(j, i)) > anAsymmetryLimit)
      {
        aResult.Status = Status::InvalidInput;
        return aResult;
      }
    }
  }
  MathUtils_Matrix aWorkAStorage(aN, aN);
  MathUtils_Vector aEigenValsStorage(aN);
  MathUtils_Matrix aEigenVecsStorage(aN, aN);

  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = 0; j < aN; ++j)
    {
      aWorkAStorage.ChangeAt(i, j) = aScale == 0.0 ? 0.0 : theA.At(i, j) / aScale;
    }
  }

  uint32_t aNbRotations = 0;
  if (!JacobiDetail::Diagonalize(aWorkAStorage,
                                 aEigenValsStorage,
                                 aEigenVecsStorage,
                                 aNbRotations,
                                 theSortDescending))
  {
    aResult.Status = Status::NotConverged;
    return aResult;
  }

  for (size_t i = 0; i < aN; ++i)
  {
    aEigenValsStorage[i] *= aScale;
  }

  aResult.NbIterations = aNbRotations;

  aResult.EigenValues  = std::move(aEigenValsStorage);
  aResult.EigenVectors = std::move(aEigenVecsStorage);

  aResult.Status =
    MathUtils::IsFinite(*aResult.EigenValues) && MathUtils::IsFinite(*aResult.EigenVectors)
      ? Status::OK
      : Status::NumericalError;
  return aResult;
}

//! Compute matrix power A^p for symmetric positive semi-definite matrix.
//!
//! Uses spectral decomposition: A^p = V * D^p * V^T
//! where D^p is the diagonal matrix with eigenvalues raised to power p.
//!
//! @param theA symmetric matrix; it must be positive semi-definite if power is not an integer
//! @param thePower exponent (can be fractional, e.g., 0.5 for sqrt)
//! @return A^p, or no value if eigenvalues are not found, result is not finite, or a fractional
//!   power is applied to an eigenvalue which is negative beyond rounding error
inline std::optional<MathUtils_Matrix> MatrixPower(const MathUtils_Matrix& theA, double thePower)
{
  if (!std::isfinite(thePower))
  {
    return std::nullopt;
  }

  MathUtils::EigenResult aEigen = Jacobi(theA);
  if (!aEigen.IsDone())
  {
    return std::nullopt;
  }

  const MathUtils_Vector& aD = *aEigen.EigenValues;
  const MathUtils_Matrix& aV = *aEigen.EigenVectors;

  const size_t aN = aD.Size();

  // Rounding can make a zero eigenvalue of a semi-definite matrix negative by about n * eps * |A|.
  const bool   isFractional = thePower != std::floor(thePower);
  const double aZeroLimit   = MathUtils::THE_EPSILON * static_cast<double>(aN)
                            * std::max(std::abs(aD[0]), std::abs(aD[aN - 1]));

  // D^p
  MathUtils_Vector aDp(aN);
  for (size_t i = 0; i < aN; ++i)
  {
    double aValue = aD[i];
    if (isFractional && aValue < 0.0)
    {
      if (aValue < -aZeroLimit)
      {
        return std::nullopt;
      }
      aValue = 0.0;
    }
    aDp[i] = std::pow(aValue, thePower);
    if (!std::isfinite(aDp[i]))
    {
      return std::nullopt;
    }
  }

  // V * D^p * V^T
  MathUtils_Matrix aResult(aN, aN, 0.0);
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = 0; j < aN; ++j)
    {
      double aSum = 0.0;
      for (size_t k = 0; k < aN; ++k)
      {
        aSum += aV.At(i, k) * aDp[k] * aV.At(j, k);
      }
      if (!std::isfinite(aSum))
      {
        return std::nullopt;
      }
      aResult.ChangeAt(i, j) = aSum;
    }
  }

  return aResult;
}

} // namespace MathLin

#endif // _MathLin_Jacobi_HeaderFile
