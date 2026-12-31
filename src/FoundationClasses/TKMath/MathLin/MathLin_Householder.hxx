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

#ifndef _MathLin_Householder_HeaderFile
#define _MathLin_Householder_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Types.hxx>
#include <MathLin_Utils.hxx>

#include <cmath>
#include <algorithm>
#include <utility>
#include <optional>

namespace MathLin
{
using MathUtils::LinearMultipleResult;
using MathUtils::LinearResult;
using MathUtils::Status;

//! Result for QR decomposition using Householder reflections.
//! Assignment requires results of equal dimensions.
struct QRResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Matrix> Q; //!< Orthogonal matrix Q (m x m)
  std::optional<MathUtils_Matrix> R; //!< Upper triangular matrix R (m x n)
  //! Number of columns of R above rank limits; without pivoting it is only an estimate.
  size_t Rank = 0;
  //! Max/min magnitude of diag(R), set for full rank: a lower bound of condition number.
  std::optional<double> ConditionEstimate;

  //! Returns true when the computation completed successfully.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Returns the computation success status.
  explicit operator bool() const { return IsDone(); }
};

namespace HouseholderDetail
{
//! Apply a reflector to a column without squaring or doubling large input values.
inline bool ApplyHouseholder(const MathUtils_Vector& theV,
                             const size_t            theFirst,
                             const double            theTau,
                             MathUtils_Matrix&       theMatrix,
                             const size_t            theColumn)
{
  double aScale = 0.0;
  for (size_t i = theFirst; i < theMatrix.RowSize(); ++i)
  {
    if (theV[i] != 0.0)
    {
      aScale = std::max(aScale, std::abs(theMatrix.At(i, theColumn)));
    }
  }
  if (aScale == 0.0)
  {
    return true;
  }
  double aProjection = 0.0;
  for (size_t i = theFirst; i < theMatrix.RowSize(); ++i)
  {
    if (theV[i] != 0.0)
    {
      aProjection += theV[i] * (theMatrix.At(i, theColumn) / aScale);
    }
  }
  aProjection *= theTau;
  for (size_t i = theFirst; i < theMatrix.RowSize(); ++i)
  {
    // Keep the original entry: scaling it down and back can erase a small
    // component. FMA also avoids overflow in a correction that cancels the entry.
    const double aValue = std::fma(-aProjection * theV[i], aScale, theMatrix.At(i, theColumn));
    if (!std::isfinite(aValue))
    {
      return false;
    }
    theMatrix.ChangeAt(i, theColumn) = aValue;
  }
  return true;
}

//! Applies Householder reflectors of A to theTransformed; identity gives Q^T. There is no pivoting,
//! so nearly parallel columns can hide a rank deficiency.
inline QRResult TransformQR(const MathUtils_Matrix& theA,
                            MathUtils_Matrix&       theTransformed,
                            const double            theTolerance,
                            const double            theMinPivot = 0.0)
{
  QRResult                    aResult;
  const size_t                aM      = theA.RowSize();
  const size_t                aN      = theA.ColSize();
  const std::optional<double> aRelTol = Utils::RelativeTolerance(theTolerance, aM * aN);
  if (aM < aN || aN == 0 || !aRelTol || !(theMinPivot >= 0.0) || theTransformed.RowSize() != aM
      || !MathUtils::IsFinite(theA) || !MathUtils::IsFinite(theTransformed))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  MathUtils_Matrix aR(aM, aN);
  aR = theA;
  MathUtils_Vector aV(aM);
  for (size_t j = 0; j < aN; ++j)
  {
    double aScale = 0.0;
    double aSumSq = 1.0;
    for (size_t i = j; i < aM; ++i)
    {
      if (!Utils::AccumulateNorm(aR.At(i, j), aScale, aSumSq))
      {
        aResult.Status = Status::NumericalError;
        return aResult;
      }
    }
    const std::optional<double> aNorm = Utils::Norm(aScale, aSumSq);
    if (!aNorm.has_value())
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
    if (*aNorm == 0.0)
    {
      continue;
    }
    const double aBeta = -std::copysign(*aNorm, aR.At(j, j));
    // Normalize before subtracting beta: x_j - beta can overflow even when
    // the matrix, its norm and the resulting factorization are all finite.
    aV[j]           = aR.At(j, j) / *aNorm - std::copysign(1.0, aBeta);
    double aVNormSq = aV[j] * aV[j];
    for (size_t i = j + 1; i < aM; ++i)
    {
      aV[i] = aR.At(i, j) / *aNorm;
      aVNormSq += aV[i] * aV[i];
    }
    const double aTau = 2.0 / aVNormSq;
    aR.ChangeAt(j, j) = aBeta;
    for (size_t i = j + 1; i < aM; ++i)
    {
      aR.ChangeAt(i, j) = 0.0;
    }
    for (size_t k = j + 1; k < aN; ++k)
    {
      if (!ApplyHouseholder(aV, j, aTau, aR, k))
      {
        aResult.Status = Status::NumericalError;
        return aResult;
      }
    }
    for (size_t k = 0; k < theTransformed.ColSize(); ++k)
    {
      if (!ApplyHouseholder(aV, j, aTau, theTransformed, k))
      {
        aResult.Status = Status::NumericalError;
        return aResult;
      }
    }
  }

  Utils::PivotRange aDiagonal;
  for (size_t j = 0; j < aN; ++j)
  {
    // Norm of column is aScale * sqrt(aSumSq); dividing by aScale avoids overflow.
    double aScale = 0.0;
    double aSumSq = 1.0;
    for (size_t i = 0; i < aM; ++i)
    {
      Utils::AccumulateNorm(theA.At(i, j), aScale, aSumSq);
    }
    const double aDiag = std::abs(aR.At(j, j));
    aDiagonal.Add(aDiag);
    if (aDiag > theMinPivot && aScale > 0.0 && aDiag / aScale > *aRelTol * std::sqrt(aSumSq))
    {
      ++aResult.Rank;
    }
  }
  if (aResult.Rank == aN)
  {
    aResult.ConditionEstimate = aDiagonal.ConditionEstimate();
  }
  aResult.R      = std::move(aR);
  aResult.Status = Status::OK;
  return aResult;
}

//! Back substitution after a successful TransformQR, using its transformed RHS.
inline LinearMultipleResult SolveTransformedQR(const QRResult&         theQR,
                                               const MathUtils_Matrix& theTransformed)
{
  LinearMultipleResult    aResult;
  const MathUtils_Matrix& aR = *theQR.R;
  const size_t            aN = aR.ColSize();
  if (theQR.Rank != aN)
  {
    aResult.Status = Status::Singular;
    return aResult;
  }

  MathUtils_Matrix aX(aN, theTransformed.ColSize());
  for (size_t j = 0; j < theTransformed.ColSize(); ++j)
  {
    for (size_t i = aN; i-- > 0;)
    {
      const double aDiag  = aR.At(i, i);
      double       aValue = theTransformed.At(i, j);
      for (size_t k = i + 1; k < aN; ++k)
      {
        aValue -= aR.At(i, k) * aX.At(k, j);
      }
      aX.ChangeAt(i, j) = aValue / aDiag;
    }
  }
  if (!MathUtils::IsFinite(aX))
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }
  aResult.Solutions = std::move(aX);
  aResult.Status    = Status::OK;
  return aResult;
}

//! Solves one right-hand side by QR.
//! @param[in] theA coefficient matrix (m x n, m >= n)
//! @param[in] theB right-hand side of m > 0 entries
//! @param[in] theTolerance relative rank limit, see QR()
//! @param[in] theMinPivot absolute pivot limit, see QR()
//! @param[in,out] theFit status and solution; on a failed factorization only its status is set
//! @return factorization of theA
inline QRResult SolveColumnQR(const MathUtils_Matrix& theA,
                              const MathUtils_Vector& theB,
                              const double            theTolerance,
                              const double            theMinPivot,
                              LinearResult&           theFit)
{
  // aTransformed is a view of aRhs, so factorization changes only this copy of theB.
  MathUtils_Vector aRhs(theB);
  MathUtils_Matrix aTransformed(
    NCollection_Array2<double>(aRhs.ChangeArray1().Data(), aRhs.Size(), size_t{1}));
  QRResult aQR = TransformQR(theA, aTransformed, theTolerance, theMinPivot);
  if (!aQR.IsDone())
  {
    theFit.Status = aQR.Status;
    return aQR;
  }
  const LinearMultipleResult aFit = SolveTransformedQR(aQR, aTransformed);
  theFit.Status                   = aFit.Status;
  if (aFit.IsDone())
  {
    MathUtils_Vector& aSolution = theFit.Solution.emplace(theA.ColSize());
    for (size_t i = 0; i < aSolution.Size(); ++i)
    {
      aSolution[i] = aFit.Solutions->At(i, 0);
    }
  }
  return aQR;
}

} // namespace HouseholderDetail

//! QR decomposition A = Q * R for an m x n matrix, m >= n.
//! Returns the full m x m orthogonal Q and m x n upper-triangular R.
//! Column j counts for rank if |R(j,j)| is greater than theMinPivot and greater than
//! max(theTolerance, m*n*eps) * ||A(:,j)||, see HouseholderDetail::TransformQR().
//! SolveQR and SolveQRMultiple avoid forming the full Q when only a solution is needed.
//! @param theA coefficient matrix with m rows and n columns, m >= n
//! @param theTolerance relative rank limit
//! @param theMinPivot absolute rank limit
//! @return orthogonal Q, triangular R, rank estimate and computation status
inline QRResult QR(const MathUtils_Matrix& theA,
                   double                  theTolerance = Utils::THE_PIVOT_TOLERANCE,
                   double                  theMinPivot  = 0.0)
{
  // Other arguments are checked by factorization.
  if (theA.RowSize() < theA.ColSize() || theA.ColSize() == 0)
  {
    QRResult aResult;
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  const size_t     aM = theA.RowSize();
  MathUtils_Matrix aQT(aM, aM, 0.0);
  for (size_t i = 0; i < aM; ++i)
  {
    aQT.ChangeAt(i, i) = 1.0;
  }
  QRResult aResult = HouseholderDetail::TransformQR(theA, aQT, theTolerance, theMinPivot);
  if (aResult.IsDone())
  {
    aQT.Transpose();
    aResult.Q = std::move(aQT);
  }
  return aResult;
}

//! Solve AX = B by Householder QR, reusing each reflector for all RHS columns.
//! A has m rows and n columns; B has m rows and p right-hand sides. For m > n,
//! each solution minimizes the Euclidean norm of its residual independently.
//! Invalid dimensions, non-finite inputs or an invalid tolerance return InvalidInput;
//! deficient diagonal rank returns Singular; non-finite arithmetic returns NumericalError.
//! Solutions are available only when IsDone() is true.
//! Requires m >= n and full column rank. Uses O(m*(n+p)) storage, without a dense Q.
//! Input matrix bounds may differ; output rows and columns use MathUtils_Matrix default bounds.
//! @param theA coefficient matrix with m rows and n columns
//! @param theB right-hand side matrix with m rows and p columns
//! @param theTolerance rank limit relative to norm of each column, see QR()
//! @param theMinPivot absolute pivot limit of diagonal of R, see QR()
//! @return solution matrix and computation status
inline LinearMultipleResult SolveQRMultiple(const MathUtils_Matrix& theA,
                                            const MathUtils_Matrix& theB,
                                            double theTolerance = Utils::THE_PIVOT_TOLERANCE,
                                            double theMinPivot  = 0.0)
{
  LinearMultipleResult aResult;
  MathUtils_Matrix     aTransformed(theB);
  const QRResult       aQR =
    HouseholderDetail::TransformQR(theA, aTransformed, theTolerance, theMinPivot);
  if (!aQR.IsDone())
  {
    aResult.Status = aQR.Status;
    return aResult;
  }
  return HouseholderDetail::SolveTransformedQR(aQR, aTransformed);
}

//! Solve Ax = b by QR (least squares when m > n), without constructing Q.
//! @param theA coefficient matrix (m rows, n columns, m >= n)
//! @param theB right-hand side vector with m entries
//! @param theTolerance rank limit relative to norm of each column, see QR()
//! @param theMinPivot absolute pivot limit of diagonal of R, see QR()
//! @return solution and status; the solution is available only on success
inline LinearResult SolveQR(const MathUtils_Matrix& theA,
                            const MathUtils_Vector& theB,
                            double                  theTolerance = Utils::THE_PIVOT_TOLERANCE,
                            double                  theMinPivot  = 0.0)
{
  LinearResult aResult;
  if (theB.Size() == 0 || theA.RowSize() != theB.Size())
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  HouseholderDetail::SolveColumnQR(theA, theB, theTolerance, theMinPivot, aResult);
  return aResult;
}

} // namespace MathLin

#endif // _MathLin_Householder_HeaderFile
