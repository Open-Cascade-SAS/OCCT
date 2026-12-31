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

#ifndef _MathLin_Gauss_HeaderFile
#define _MathLin_Gauss_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Types.hxx>
#include <MathLin_Utils.hxx>
#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_IntegerVector.hxx>
#include <Message_ProgressScope.hxx>

#include <cmath>
#include <optional>
#include <utility>

namespace MathLin
{
using MathUtils::InverseResult;
using MathUtils::LinearMultipleResult;
using MathUtils::LinearResult;
using MathUtils::Status;

//! Meaning of pivot limit in LU() and in functions which call it.
enum class PivotCriterion
{
  //! Relative to largest element of pivot row, not less than dimension * machine precision.
  Relative,
  //! Absolute, in matrix element units; matrix is singular if a pivot or a whole row is not above
  //! it.
  Absolute
};

//! Result for LU decomposition.
//! Assignment requires results of equal dimensions.
struct LUResult
{
  MathUtils::Status                      Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Matrix>        LU;    //!< Combined L and U matrices
  std::optional<MathUtils_IntegerVector> Pivot; //!< Zero-based row exchanged with row k at step k
  std::optional<double>                  Determinant;
  int                                    Sign = 1; //!< Sign from row interchanges

  bool IsDone() const { return Status == MathUtils::Status::OK; }

  explicit operator bool() const { return IsDone(); }

  //! Product of diagonal of LU with sign of row interchanges; it can overflow. Requires IsDone().
  double DiagonalProduct() const
  {
    double aProduct = static_cast<double>(Sign);
    for (size_t i = 0; i < LU->RowSize(); ++i)
    {
      aProduct *= LU->At(i, i);
    }
    return aProduct;
  }
};

//! Perform LU decomposition of matrix A with partial pivoting.
//! Decomposes A into L*U where L is lower triangular with unit diagonal
//! and U is upper triangular. The result stores L and U in a combined matrix.
//!
//! @param theA input square matrix
//! @param theMinPivot pivot limit, not negative; default is Utils::THE_PIVOT_TOLERANCE for relative
//!   and THE_ABSOLUTE_MIN_PIVOT for absolute criterion
//! @param theCriterion meaning of pivot limit
//! @param theProgress progress range; a user break gives Status::UserAborted
//! @return LU decomposition result
inline LUResult LU(const MathUtils_Matrix&      theA,
                   const std::optional<double>  theMinPivot  = std::nullopt,
                   const PivotCriterion         theCriterion = PivotCriterion::Relative,
                   const Message_ProgressRange& theProgress  = Message_ProgressRange())
{
  LUResult aResult;

  const size_t aRowCount = theA.RowSize();
  const size_t aColCount = theA.ColSize();

  const bool   isAbsolute = theCriterion == PivotCriterion::Absolute;
  const double aDefault   = isAbsolute ? THE_ABSOLUTE_MIN_PIVOT : Utils::THE_PIVOT_TOLERANCE;
  const double aMinPivot  = theMinPivot.has_value() ? *theMinPivot : aDefault;
  const std::optional<double> aRelTol = Utils::RelativeTolerance(aMinPivot, aRowCount);
  if (aRowCount != aColCount || aRowCount == 0 || !aRelTol || !MathUtils::IsFinite(theA))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  // Matrix is singular if largest element of a row is not above this limit.
  const double aRowLimit = isAbsolute ? aMinPivot : 0.0;

  aResult.LU.emplace(aRowCount, aRowCount);
  aResult.Pivot.emplace(aRowCount);

  MathUtils_Matrix&        aLU    = *aResult.LU;
  MathUtils_IntegerVector& aPivot = *aResult.Pivot;

  // Row scales for implicit pivoting and scale-relative singularity detection.
  MathUtils_Vector aRowScale(aRowCount);
  MathUtils_Vector aRowWeight(aRowCount); // reciprocals of scales, used to compare candidates
  for (size_t i = 0; i < aRowCount; ++i)
  {
    double aMax = 0.0;
    for (size_t j = 0; j < aRowCount; ++j)
    {
      aLU.ChangeAt(i, j) = theA.At(i, j);
      const double aAbs  = std::abs(aLU.At(i, j));
      if (aAbs > aMax)
      {
        aMax = aAbs;
      }
    }
    if (aMax <= aRowLimit)
    {
      aResult.Status = Status::Singular;
      return aResult;
    }
    aRowScale[i]  = aMax;
    aRowWeight[i] = 1.0 / aMax;
  }

  // Gaussian elimination with implicitly scaled partial pivoting
  Message_ProgressScope aScope(theProgress, "MathLin LU", static_cast<double>(aRowCount));
  for (size_t k = 0; k < aRowCount; ++k, aScope.Next())
  {
    if (!aScope.More())
    {
      aResult.Status = Status::UserAborted;
      return aResult;
    }

    double aMaxScaled = 0.0;
    size_t aPivotRow  = k;

    for (size_t i = k; i < aRowCount; ++i)
    {
      // ">=" selects last of equal candidates.
      const double aScaled = aRowWeight[i] * std::abs(aLU.At(i, k));
      if (aScaled >= aMaxScaled)
      {
        aMaxScaled = aScaled;
        aPivotRow  = i;
      }
    }

    if (aPivotRow != k)
    {
      for (size_t j = 0; j < aRowCount; ++j)
      {
        std::swap(aLU.ChangeAt(aPivotRow, j), aLU.ChangeAt(k, j));
      }
      aResult.Sign = -aResult.Sign;
      std::swap(aRowScale[aPivotRow], aRowScale[k]);
      std::swap(aRowWeight[aPivotRow], aRowWeight[k]);
    }
    aPivot[k] = static_cast<int>(aPivotRow);

    const double anAbsPivot   = std::abs(aLU.At(k, k));
    const double aScaledPivot = anAbsPivot / aRowScale[k];
    if (!std::isfinite(anAbsPivot) || !std::isfinite(aScaledPivot))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
    if (isAbsolute ? anAbsPivot <= aMinPivot : aScaledPivot <= *aRelTol)
    {
      aResult.Status = Status::Singular;
      return aResult;
    }

    const double aPivotValue   = aLU.At(k, k);
    const double aPivotInverse = 1.0 / aPivotValue;
    const bool   isReciprocal  = isAbsolute && std::isfinite(aPivotInverse);
    for (size_t i = k + 1; i < aRowCount; ++i)
    {
      const double aFactor =
        isReciprocal ? aLU.At(i, k) * aPivotInverse : aLU.At(i, k) / aPivotValue;
      aLU.ChangeAt(i, k) = aFactor;
      for (size_t j = k + 1; j < aRowCount; ++j)
      {
        aLU.ChangeAt(i, j) -= aFactor * aLU.At(k, j);
      }
    }
  }

  // Determinant is not set if it overflows or underflows.
  const double aDeterminant = aResult.DiagonalProduct();
  if (std::isfinite(aDeterminant) && aDeterminant != 0.0)
  {
    aResult.Determinant = aDeterminant;
  }

  aResult.Status = Status::OK;
  return aResult;
}

//! LU() with default pivot limit.
//! @param theA input square matrix
//! @param theCriterion meaning of pivot limit
//! @param theProgress progress range, see LU() above
//! @return LU decomposition result
inline LUResult LU(const MathUtils_Matrix&      theA,
                   const PivotCriterion         theCriterion,
                   const Message_ProgressRange& theProgress = Message_ProgressRange())
{
  return LU(theA, std::nullopt, theCriterion, theProgress);
}

//! Solves Ax = b in place without allocation. Non-finite entries of theVector are not rejected.
//! @param theLU successful result of LU()
//! @param theVector right-hand side on input, solution on output; any lower bound
//! @return OK; NumericalError if solution is not finite; InvalidInput for a wrong vector size or
//!   status of a failed decomposition, theVector is then unchanged
inline MathUtils::Status SolveInPlace(const LUResult& theLU, MathUtils_Vector& theVector)
{
  if (!theLU.IsDone())
  {
    return theLU.Status;
  }

  const size_t aN = theLU.LU->RowSize();
  if (theVector.Size() != aN)
  {
    return Status::InvalidInput;
  }

  const MathUtils_Matrix&        aLU    = *theLU.LU;
  const MathUtils_IntegerVector& aPivot = *theLU.Pivot;

  // Forward substitution with row interchanges.
  for (size_t i = 0; i < aN; ++i)
  {
    const size_t aPivotIdx        = static_cast<size_t>(aPivot[i]);
    double       aSum             = theVector.At(aPivotIdx);
    theVector.ChangeAt(aPivotIdx) = theVector.At(i);
    for (size_t j = 0; j < i; ++j)
    {
      aSum -= aLU.At(i, j) * theVector.At(j);
    }
    theVector.ChangeAt(i) = aSum;
  }

  // Back substitution (solve Ux = y).
  for (size_t i = aN; i-- > 0;)
  {
    double aSum = theVector.At(i);
    for (size_t j = i + 1; j < aN; ++j)
    {
      aSum -= aLU.At(i, j) * theVector.At(j);
    }
    theVector.ChangeAt(i) = aSum / aLU.At(i, i);
  }

  return MathUtils::IsFinite(theVector) ? Status::OK : Status::NumericalError;
}

//! Solves Ax = b from an LU decomposition.
//! @param theLU successful result of LU()
//! @param theB right-hand side vector
//! @return solution and determinant; InvalidInput if theB has a wrong size or non-finite entries
inline LinearResult Solve(const LUResult& theLU, const MathUtils_Vector& theB)
{
  LinearResult aResult;
  if (!theLU.IsDone())
  {
    aResult.Status = theLU.Status;
    return aResult;
  }
  if (theB.Size() != theLU.LU->RowSize() || !MathUtils::IsFinite(theB))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  aResult.Solution.emplace(theB.Size());
  for (size_t i = 0; i < theB.Size(); ++i)
  {
    (*aResult.Solution)[i] = theB.At(i);
  }
  aResult.Status      = SolveInPlace(theLU, *aResult.Solution);
  aResult.Determinant = theLU.Determinant;
  return aResult;
}

//! Solve linear system AX = B using LU decomposition.
//!
//! @param theA coefficient matrix (square)
//! @param theB right-hand side vector
//! @param theMinPivot pivot limit, see LU()
//! @param theCriterion meaning of pivot limit
//! @return result containing solution vector
inline LinearResult Solve(const MathUtils_Matrix&     theA,
                          const MathUtils_Vector&     theB,
                          const std::optional<double> theMinPivot  = std::nullopt,
                          const PivotCriterion        theCriterion = PivotCriterion::Relative)
{
  return Solve(LU(theA, theMinPivot, theCriterion), theB);
}

//! Solves AX = B from an LU decomposition, one right-hand side per column of B.
//! @param theLU successful result of LU()
//! @param theB right-hand side matrix
//! @return solutions and determinant; InvalidInput if theB has a wrong number of rows or non-finite
//!   entries
inline LinearMultipleResult SolveMultiple(const LUResult& theLU, const MathUtils_Matrix& theB)
{
  LinearMultipleResult aResult;
  if (!theLU.IsDone())
  {
    aResult.Status = theLU.Status;
    return aResult;
  }

  const size_t aN = theLU.LU->RowSize();
  if (theB.RowSize() != aN || !MathUtils::IsFinite(theB))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  MathUtils_Matrix aX(aN, theB.ColSize());
  MathUtils_Vector aWork(aN);
  for (size_t aCol = 0; aCol < theB.ColSize(); ++aCol)
  {
    for (size_t i = 0; i < aN; ++i)
    {
      aWork[i] = theB.At(i, aCol);
    }
    // Finiteness of whole solution is checked once below.
    SolveInPlace(theLU, aWork);
    for (size_t i = 0; i < aN; ++i)
    {
      aX.ChangeAt(i, aCol) = aWork[i];
    }
  }

  aResult.Status      = MathUtils::IsFinite(aX) ? Status::OK : Status::NumericalError;
  aResult.Determinant = theLU.Determinant;
  aResult.Solutions   = std::move(aX);
  return aResult;
}

//! Solves AX = B for several right-hand sides, columns of B.
//!
//! @param theA coefficient matrix (square)
//! @param theB right-hand side matrix
//! @param theMinPivot pivot limit, see LU()
//! @param theCriterion meaning of pivot limit
//! @return result containing solution matrix
inline LinearMultipleResult SolveMultiple(
  const MathUtils_Matrix&     theA,
  const MathUtils_Matrix&     theB,
  const std::optional<double> theMinPivot  = std::nullopt,
  const PivotCriterion        theCriterion = PivotCriterion::Relative)
{
  return SolveMultiple(LU(theA, theMinPivot, theCriterion), theB);
}

//! Compute determinant of matrix A.
//!
//! @param theA input square matrix
//! @param theMinPivot pivot limit, see LU()
//! @param theCriterion meaning of pivot limit
//! @return result containing determinant value
inline LinearResult Determinant(const MathUtils_Matrix&     theA,
                                const std::optional<double> theMinPivot  = std::nullopt,
                                const PivotCriterion        theCriterion = PivotCriterion::Relative)
{
  LinearResult aResult;

  const LUResult aLURes = LU(theA, theMinPivot, theCriterion);
  if (!aLURes.IsDone())
  {
    aResult.Status = aLURes.Status;
    return aResult;
  }

  aResult.Determinant = aLURes.Determinant;
  aResult.Status      = aResult.Determinant.has_value() ? Status::OK : Status::NumericalError;
  return aResult;
}

//! Inverse matrix from an LU decomposition.
//! @param theLU successful result of LU()
//! @return inverse and determinant; NumericalError (with computed matrix) if inverse is not finite
inline InverseResult Invert(const LUResult& theLU)
{
  InverseResult aResult;
  if (!theLU.IsDone())
  {
    aResult.Status = theLU.Status;
    return aResult;
  }

  const size_t     aN = theLU.LU->RowSize();
  MathUtils_Matrix aInv(aN, aN);
  MathUtils_Vector aCol(aN);
  for (size_t aColIdx = 0; aColIdx < aN; ++aColIdx)
  {
    aCol.Init(0.0);
    aCol[aColIdx] = 1.0;
    // Finiteness of whole inverse is checked once below.
    SolveInPlace(theLU, aCol);
    for (size_t i = 0; i < aN; ++i)
    {
      aInv.ChangeAt(i, aColIdx) = aCol[i];
    }
  }

  aResult.Status      = MathUtils::IsFinite(aInv) ? Status::OK : Status::NumericalError;
  aResult.Inverse     = std::move(aInv);
  aResult.Determinant = theLU.Determinant;
  return aResult;
}

//! Compute inverse of matrix A.
//!
//! @param theA input square matrix
//! @param theMinPivot pivot limit, see LU()
//! @param theCriterion meaning of pivot limit
//! @return result containing inverse matrix
inline InverseResult Invert(const MathUtils_Matrix&     theA,
                            const std::optional<double> theMinPivot  = std::nullopt,
                            const PivotCriterion        theCriterion = PivotCriterion::Relative)
{
  return Invert(LU(theA, theMinPivot, theCriterion));
}

} // namespace MathLin

#endif // _MathLin_Gauss_HeaderFile
