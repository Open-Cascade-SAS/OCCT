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

#ifndef _MathLin_Crout_HeaderFile
#define _MathLin_Crout_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Types.hxx>
#include <MathLin_Utils.hxx>
#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace MathLin
{
using MathUtils::InverseResult;
using MathUtils::LinearResult;
using MathUtils::Status;

//! Result for Crout LDL^T decomposition.
//! Specialized for symmetric matrices.
//! Assignment requires results of equal dimensions.
struct CroutResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Matrix> L;                 //!< Lower triangular matrix (unit diagonal)
  std::optional<MathUtils_Vector> D;                 //!< Diagonal elements
  std::optional<double>           Determinant;       //!< Matrix determinant
  std::optional<double>           ConditionEstimate; //!< Pivot-based conditioning diagnostic

  bool IsDone() const { return Status == MathUtils::Status::OK; }

  explicit operator bool() const { return IsDone(); }
};

//! Crout decomposition for symmetric matrices: A = L * D * L^T.
//!
//! This algorithm decomposes a symmetric matrix A into:
//! - L: lower triangular matrix with unit diagonal
//! - D: diagonal matrix
//!
//! Properties:
//! - Only the lower triangle of A is used
//! - Supports negative pivots when the unpivoted LDL^T factorization exists
//!
//! @param theA input symmetric matrix (only lower triangle used)
//! @param theTolerance relative pivot limit, not negative; matrix is singular if |D(i)| is not
//!   greater than max(theTolerance, n*eps) * max|A(i,j)| of row i
//! @return Crout decomposition result
inline CroutResult Crout(const MathUtils_Matrix& theA,
                         double                  theTolerance = Utils::THE_PIVOT_TOLERANCE)
{
  CroutResult aResult;

  const size_t aN = theA.RowSize();

  const std::optional<double> aRelTol = Utils::RelativeTolerance(theTolerance, aN);
  if (aN != theA.ColSize() || aN == 0 || !aRelTol)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  MathUtils_Matrix aL(aN, aN, 0.0);
  MathUtils_Vector aDiag(aN);

  double           aDet                 = 1.0;
  bool             hasFiniteDeterminant = true;
  MathUtils_Vector aRowScale(aN, 0.0);
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = 0; j <= i; ++j)
    {
      const double aValue = theA.At(i, j);
      if (!std::isfinite(aValue))
      {
        aResult.Status = Status::InvalidInput;
        return aResult;
      }
      // By symmetry A(i, j) belongs to row i and to row j.
      aRowScale[i] = std::max(aRowScale[i], std::abs(aValue));
      aRowScale[j] = std::max(aRowScale[j], std::abs(aValue));
    }
  }

  // A = L * D * L^T
  Utils::PivotRange aPivots;
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = 0; j < i; ++j)
    {
      double aScale = 0.0;
      for (size_t k = 0; k < j; ++k)
      {
        aScale += aL.At(i, k) * aL.At(j, k) * aDiag[k];
      }
      aL.ChangeAt(i, j) = (theA.At(i, j) - aScale) / aDiag[j];
      if (!std::isfinite(aScale) || !std::isfinite(aL.At(i, j)))
      {
        aResult.Status = Status::NumericalError;
        return aResult;
      }
    }

    double aScale = 0.0;
    for (size_t k = 0; k < i; ++k)
    {
      aScale += aL.At(i, k) * aL.At(i, k) * aDiag[k];
    }
    aDiag[i] = theA.At(i, i) - aScale;

    if (!std::isfinite(aScale) || !std::isfinite(aDiag[i]))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
    if (aRowScale[i] == 0.0 || std::abs(aDiag[i]) / aRowScale[i] <= *aRelTol)
    {
      aResult.Status = Status::Singular;
      return aResult;
    }

    if (hasFiniteDeterminant)
    {
      aDet *= aDiag[i];
      hasFiniteDeterminant = std::isfinite(aDet) && aDet != 0.0;
    }

    aPivots.Add(std::abs(aDiag[i]));

    aL.ChangeAt(i, i) = 1.0;
  }

  aResult.L = std::move(aL);
  aResult.D = std::move(aDiag);

  if (hasFiniteDeterminant)
  {
    aResult.Determinant = aDet;
  }
  aResult.ConditionEstimate = aPivots.ConditionEstimate();
  aResult.Status            = Status::OK;
  return aResult;
}

//! Solves Ax = b with a Crout decomposition.
//! @param theCrout successful result of Crout()
//! @param theB right-hand side vector
//! @return solution and determinant; InvalidInput if theB has a wrong size or non-finite entries;
//!   status of a failed decomposition
inline LinearResult SolveCrout(const CroutResult& theCrout, const MathUtils_Vector& theB)
{
  LinearResult aResult;
  if (!theCrout.IsDone())
  {
    aResult.Status = theCrout.Status;
    return aResult;
  }

  const MathUtils_Matrix& aL    = *theCrout.L;
  const MathUtils_Vector& aDiag = *theCrout.D;
  const size_t            aN    = aDiag.Size();
  if (theB.Size() != aN || !MathUtils::IsFinite(theB))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  MathUtils_Vector& aX = aResult.Solution.emplace(aN);

  // L * y = b
  for (size_t i = 0; i < aN; ++i)
  {
    double aSum = theB.At(i);
    for (size_t j = 0; j < i; ++j)
    {
      aSum -= aL.At(i, j) * aX[j];
    }
    aX[i] = aSum;
  }

  // D * z = y and L^T * x = z. Column i of L^T is row i of L.
  for (size_t i = 0; i < aN; ++i)
  {
    aX[i] /= aDiag[i];
  }
  for (size_t i = aN; i-- > 0;)
  {
    for (size_t j = 0; j < i; ++j)
    {
      aX[j] -= aL.At(i, j) * aX[i];
    }
  }

  aResult.Determinant = theCrout.Determinant;
  aResult.Status = MathUtils::IsFinite(*aResult.Solution) ? Status::OK : Status::NumericalError;
  return aResult;
}

//! Solve symmetric linear system Ax = b using Crout decomposition.
//!
//! @param theA coefficient matrix (symmetric)
//! @param theB right-hand side vector
//! @param theTolerance relative pivot limit, see Crout()
//! @return result containing solution vector
inline LinearResult SolveCrout(const MathUtils_Matrix& theA,
                               const MathUtils_Vector& theB,
                               double                  theTolerance = Utils::THE_PIVOT_TOLERANCE)
{
  return SolveCrout(Crout(theA, theTolerance), theB);
}

//! Inverse of a symmetric matrix from a Crout decomposition.
//! @param theCrout result of Crout(); move it into call to avoid a copy of L
//! @return full symmetric inverse and determinant; NumericalError without a matrix if inverse is
//!   not finite; status of a failed decomposition
inline InverseResult InvertCrout(CroutResult theCrout)
{
  InverseResult aResult;
  if (!theCrout.IsDone())
  {
    aResult.Status = theCrout.Status;
    return aResult;
  }

  MathUtils_Matrix        aInv  = std::move(*theCrout.L);
  const MathUtils_Vector& aDiag = *theCrout.D;
  const size_t            aN    = aDiag.Size();

  // Inverse of L in place. Both have a unit diagonal.
  for (size_t i = 1; i < aN; ++i)
  {
    for (size_t k = 0; k < i; ++k)
    {
      double aSum = 0.0;
      for (size_t j = k; j < i; ++j)
      {
        aSum += aInv.At(i, j) * aInv.At(j, k);
      }
      aInv.ChangeAt(i, k) = -aSum;
    }
  }

  // Lower triangle of A^-1 = L^-T * D^-1 * L^-1 in place: element (i, j) needs only rows >= i.
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = 0; j <= i; ++j)
    {
      double aSum = aInv.At(i, j) / aDiag[i];
      for (size_t k = i + 1; k < aN; ++k)
      {
        aSum += aInv.At(k, j) * aInv.At(k, i) / aDiag[k];
      }
      aInv.ChangeAt(i, j) = aSum;
    }
  }
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = i + 1; j < aN; ++j)
    {
      aInv.ChangeAt(i, j) = aInv.At(j, i);
    }
  }

  if (!MathUtils::IsFinite(aInv))
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }
  aResult.Status      = Status::OK;
  aResult.Inverse     = std::move(aInv);
  aResult.Determinant = theCrout.Determinant;
  return aResult;
}

//! Inverse of a symmetric matrix by Crout decomposition.
//! @param theA input symmetric matrix
//! @param theTolerance relative pivot limit, see Crout()
inline InverseResult InvertCrout(const MathUtils_Matrix& theA,
                                 double                  theTolerance = Utils::THE_PIVOT_TOLERANCE)
{
  return InvertCrout(Crout(theA, theTolerance));
}

} // namespace MathLin

#endif // _MathLin_Crout_HeaderFile
