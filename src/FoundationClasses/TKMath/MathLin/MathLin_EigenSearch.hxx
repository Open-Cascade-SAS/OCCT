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

#ifndef _MathLin_EigenSearch_HeaderFile
#define _MathLin_EigenSearch_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Types.hxx>
#include <MathUtils_Core.hxx>
#include <MathLin_Utils.hxx>
#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace MathLin
{
using MathUtils::Status;

namespace EigenSearchDetail
{

//! Relative threshold used to deflate a negligible tridiagonal coupling.
inline constexpr double THE_TRIDIAGONAL_DEFLATION_TOLERANCE = MathUtils::THE_EPSILON;

//! Multiplier for the scale-normalized eigenpair residual acceptance threshold.
inline constexpr double THE_TRIDIAGONAL_RESIDUAL_TOLERANCE_FACTOR = 256.0;

//! Default limit of QL iterations per eigenvalue.
inline constexpr uint32_t THE_TRIDIAGONAL_MAX_ITERATIONS = 30;

//! Finds the end of unreduced submatrix using deflation test.
inline size_t FindSubmatrixEnd(const MathUtils_Vector& theDiag,
                               const MathUtils_Vector& theSubdiag,
                               size_t                  theStart,
                               size_t                  theN)
{
  size_t aEnd;
  for (aEnd = theStart; aEnd + 1 < theN; ++aEnd)
  {
    const double aDiagScale = std::max(std::abs(theDiag[aEnd]), std::abs(theDiag[aEnd + 1]));
    const double aThreshold = THE_TRIDIAGONAL_DEFLATION_TOLERANCE * aDiagScale;
    if (std::abs(theSubdiag[aEnd]) <= aThreshold)
    {
      break;
    }
  }
  return aEnd;
}

//! Computes Wilkinson's shift for accelerated convergence.
inline double ComputeWilkinsonShift(const MathUtils_Vector& theDiag,
                                    const MathUtils_Vector& theSubdiag,
                                    size_t                  theStart,
                                    size_t                  theEnd)
{
  double       aShift  = (theDiag[theStart + 1] - theDiag[theStart]) / (2.0 * theSubdiag[theStart]);
  const double aRadius = std::hypot(1.0, aShift);

  if (aShift < 0.0)
  {
    aShift = theDiag[theEnd] - theDiag[theStart] + theSubdiag[theStart] / (aShift - aRadius);
  }
  else
  {
    aShift = theDiag[theEnd] - theDiag[theStart] + theSubdiag[theStart] / (aShift + aRadius);
  }
  return aShift;
}

//! Performs a single QL step with implicit shift.
inline void PerformQLStep(MathUtils_Vector& theDiag,
                          MathUtils_Vector& theSubdiag,
                          MathUtils_Matrix& theEigenVec,
                          size_t            theStart,
                          size_t            theEnd,
                          double            theShift)
{
  const size_t aNbRows   = theEigenVec.RowSize();
  double       aSine     = 1.0;
  double       aCosine   = 1.0;
  double       aPrevDiag = 0.0;
  double       aShift    = theShift;
  double       aRadius   = 0.0;

  for (size_t aRowIdx = theEnd; aRowIdx-- > theStart;)
  {
    const double aTempVal     = aSine * theSubdiag[aRowIdx];
    const double aSubdiagTemp = aCosine * theSubdiag[aRowIdx];
    aRadius                   = std::hypot(aTempVal, aShift);
    theSubdiag[aRowIdx + 1]   = aRadius;

    if (aRadius == 0.0)
    {
      theDiag[aRowIdx + 1] -= aPrevDiag;
      theSubdiag[theEnd] = 0.0;
      return;
    }

    aSine   = aTempVal / aRadius;
    aCosine = aShift / aRadius;
    aShift  = theDiag[aRowIdx + 1] - aPrevDiag;

    const double aRadiusTemp = (theDiag[aRowIdx] - aShift) * aSine + 2.0 * aCosine * aSubdiagTemp;
    aPrevDiag                = aSine * aRadiusTemp;
    theDiag[aRowIdx + 1]     = aShift + aPrevDiag;
    aShift                   = aCosine * aRadiusTemp - aSubdiagTemp;

    for (size_t aVecIdx = 0; aVecIdx < aNbRows; ++aVecIdx)
    {
      const double aTempVec = theEigenVec.At(aVecIdx, aRowIdx + 1);
      theEigenVec.ChangeAt(aVecIdx, aRowIdx + 1) =
        aSine * theEigenVec.At(aVecIdx, aRowIdx) + aCosine * aTempVec;
      theEigenVec.ChangeAt(aVecIdx, aRowIdx) =
        aCosine * theEigenVec.At(aVecIdx, aRowIdx) - aSine * aTempVec;
    }
  }

  theDiag[theStart] -= aPrevDiag;
  theSubdiag[theStart] = aShift;
  theSubdiag[theEnd]   = 0.0;
}

//! Checks T*v = lambda*v without using overflow-prone unscaled matrix products.
inline bool ValidateEigenpairs(const MathUtils_Vector& theOriginalDiag,
                               const MathUtils_Vector& theOriginalSubdiag,
                               const MathUtils_Vector& theEigenValues,
                               const MathUtils_Matrix& theEigenVectors)
{
  const size_t aN           = theOriginalDiag.Size();
  double       aMatrixScale = 0.0;
  for (size_t i = 0; i < aN; ++i)
  {
    aMatrixScale = std::max(aMatrixScale, std::abs(theOriginalDiag[i]));
    if (i + 1 < aN)
    {
      aMatrixScale = std::max(aMatrixScale, std::abs(theOriginalSubdiag[i]));
    }
  }
  if (aMatrixScale == 0.0)
  {
    return true;
  }

  const double aDimensionFactor = static_cast<double>(std::max<size_t>(1, aN));
  for (size_t j = 0; j < aN; ++j)
  {
    const double aScaledEigenValue = theEigenValues[j] / aMatrixScale;
    const double aTolerance = THE_TRIDIAGONAL_RESIDUAL_TOLERANCE_FACTOR * MathUtils::THE_EPSILON
                              * aDimensionFactor * std::max(1.0, std::abs(aScaledEigenValue));
    for (size_t i = 0; i < aN; ++i)
    {
      double aResidual = theOriginalDiag[i] / aMatrixScale * theEigenVectors.At(i, j)
                         - aScaledEigenValue * theEigenVectors.At(i, j);
      if (i > 0)
      {
        aResidual += theOriginalSubdiag[i - 1] / aMatrixScale * theEigenVectors.At(i - 1, j);
      }
      if (i + 1 < aN)
      {
        aResidual += theOriginalSubdiag[i] / aMatrixScale * theEigenVectors.At(i + 1, j);
      }
      if (!std::isfinite(aResidual) || std::abs(aResidual) > aTolerance)
      {
        return false;
      }
    }
  }
  return true;
}

} // namespace EigenSearchDetail

//! Eigenvalue decomposition of symmetric tridiagonal matrix using QL algorithm.
//!
//! The QL algorithm with implicit Wilkinson shifts finds all eigenvalues and
//! eigenvectors of a symmetric tridiagonal matrix T = Q * D * Q^T.
//!
//! Properties:
//! - All eigenvalues are real (matrix is symmetric)
//! - Eigenvectors are orthonormal
//! - Numerically stable with implicit shifts
//!
//! Eigenvalues are not sorted; column i of eigenvector matrix belongs to eigenvalue i.
//!
//! @param theDiagonal diagonal elements of the tridiagonal matrix
//! @param theSubdiagonal N-1 subdiagonal elements
//! @param theMaxIterations maximum iterations per eigenvalue (default 30)
//! @return eigenvalues and eigenvector matrix; NbIterations is not set
inline MathUtils::EigenResult EigenTridiagonal(
  const MathUtils_Vector& theDiagonal,
  const MathUtils_Vector& theSubdiagonal,
  uint32_t                theMaxIterations = EigenSearchDetail::THE_TRIDIAGONAL_MAX_ITERATIONS)
{
  MathUtils::EigenResult aResult;

  const size_t aN = theDiagonal.Size();
  if (aN == 0 || theSubdiagonal.Size() != aN - 1 || theMaxIterations == 0
      || !MathUtils::IsFinite(theDiagonal) || !MathUtils::IsFinite(theSubdiagonal))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  MathUtils_Vector aDiag(aN);
  MathUtils_Vector aSubdiag(aN);

  for (size_t i = 0; i < aN; ++i)
  {
    aDiag[i] = theDiagonal.At(i);
  }

  for (size_t i = 0; i + 1 < aN; ++i)
  {
    aSubdiag[i] = theSubdiagonal.At(i);
  }
  aSubdiag[aN - 1] = 0.0;

  MathUtils_Matrix aEigenVec(aN, aN, 0.0);
  for (size_t i = 0; i < aN; ++i)
  {
    aEigenVec.ChangeAt(i, i) = 1.0;
  }

  // QL Algorithm with implicit shifts
  for (size_t aStart = 0; aStart < aN; ++aStart)
  {
    uint32_t aIterCount = 0;
    size_t   aEnd;

    do
    {
      aEnd = EigenSearchDetail::FindSubmatrixEnd(aDiag, aSubdiag, aStart, aN);

      if (aEnd != aStart)
      {
        if (aIterCount++ >= theMaxIterations)
        {
          aResult.Status = Status::MaxIterations;
          return aResult;
        }

        const double aShift =
          EigenSearchDetail::ComputeWilkinsonShift(aDiag, aSubdiag, aStart, aEnd);

        if (!std::isfinite(aShift))
        {
          aResult.Status = Status::NumericalError;
          return aResult;
        }
        EigenSearchDetail::PerformQLStep(aDiag, aSubdiag, aEigenVec, aStart, aEnd, aShift);
        if (!MathUtils::IsFinite(aDiag) || !MathUtils::IsFinite(aSubdiag))
        {
          aResult.Status = Status::NumericalError;
          return aResult;
        }
      }
    } while (aEnd != aStart);
  }

  aResult.EigenValues  = std::move(aDiag);
  aResult.EigenVectors = std::move(aEigenVec);
  // This check also rejects non-finite eigenvectors, because their residual is not finite.
  aResult.Status = EigenSearchDetail::ValidateEigenpairs(theDiagonal,
                                                         theSubdiagonal,
                                                         *aResult.EigenValues,
                                                         *aResult.EigenVectors)
                     ? Status::OK
                     : Status::NumericalError;
  return aResult;
}

//! Returns a copy of one eigenvector.
//! @param[in] theResult result of an eigenvalue solver
//! @param[in] theIndex zero-based index of eigenvector
//! @return no value if theResult has no eigenvectors or theIndex is out of range
inline std::optional<MathUtils_Vector> GetEigenVector(const MathUtils::EigenResult& theResult,
                                                      const size_t                  theIndex)
{
  if (!theResult.EigenVectors.has_value() || theIndex >= theResult.EigenVectors->ColSize())
  {
    return std::nullopt;
  }

  const MathUtils_Matrix&         aVecs = *theResult.EigenVectors;
  std::optional<MathUtils_Vector> aVec(std::in_place, aVecs.RowSize());
  for (size_t i = 0; i < aVecs.RowSize(); ++i)
  {
    aVec->ChangeAt(i) = aVecs.At(i, theIndex);
  }
  return aVec;
}

} // namespace MathLin

#endif // _MathLin_EigenSearch_HeaderFile
