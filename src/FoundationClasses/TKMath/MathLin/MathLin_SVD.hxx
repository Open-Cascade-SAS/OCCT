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

#ifndef _MathLin_SVD_HeaderFile
#define _MathLin_SVD_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Types.hxx>
#include <MathLin_Utils.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace MathLin
{
using MathUtils::InverseResult;
using MathUtils::LinearResult;
using MathUtils::Status;

//! Result for SVD decomposition.
//! Assignment requires results of equal dimensions.
struct SVDResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Matrix> U;               //!< Left singular vectors (m x n)
  std::optional<MathUtils_Vector> SingularValues;  //!< Singular values (n elements)
  std::optional<MathUtils_Matrix> V;               //!< Right singular vectors (n x n)
  size_t                          Rank = 0;        //!< Numerical rank
  std::optional<double>           ConditionNumber; //!< Full-rank singular-value condition number

  bool IsDone() const { return Status == MathUtils::Status::OK; }

  explicit operator bool() const { return IsDone(); }
};

namespace SVDDetail
{

//! Golub-Reinsch decomposition A = U * diag(W) * V^T; used by SVD().
//! @param[in,out] theU m x n matrix with m >= n; A on input, U on output
//! @param[out] theW n singular values, not negative, unordered
//! @param[out] theV n x n matrix V
//! @return false if QR iteration did not converge
Standard_EXPORT bool DecomposeInPlace(MathUtils_Matrix& theU,
                                      MathUtils_Vector& theW,
                                      MathUtils_Matrix& theV);

//! Number of leading singular values which are positive and not below absolute threshold.
//! @param theValues singular values in descending order
//! @param theThreshold absolute threshold
inline size_t NbRetained(const MathUtils_Vector& theValues, const double theThreshold)
{
  size_t aCount = 0;
  while (aCount < theValues.Size() && theValues[aCount] > 0.0 && theValues[aCount] >= theThreshold)
  {
    ++aCount;
  }
  return aCount;
}

} // namespace SVDDetail

//! Singular Value Decomposition: A = U * diag(S) * V^T.
//!
//! Decomposes an m x n matrix A into:
//! - U: m x n matrix of left singular vectors; columns for nonzero singular values are orthonormal
//! - S: n singular values in descending order
//! - V: n x n matrix of right singular vectors (orthonormal)
//!
//! Properties:
//! - Works for any m x n matrix (m can be less, equal, or greater than n)
//! - For m < n, the n-m columns associated with zero singular values are padding and are not
//!   guaranteed to be orthonormal after U is truncated to m rows
//! - Singular values are always non-negative
//! - Provides the best low-rank approximation of a matrix
//! - Useful for solving ill-conditioned linear systems
//!
//! @param theA input matrix A (m x n)
//! @param theTolerance for rank determination (relative to largest singular value)
//! @return SVD decomposition result
inline SVDResult SVD(const MathUtils_Matrix& theA, double theTolerance = Utils::THE_PIVOT_TOLERANCE)
{
  SVDResult aResult;

  const size_t aM = theA.RowSize();
  const size_t aN = theA.ColSize();

  const std::optional<double> aRelTol = Utils::RelativeTolerance(theTolerance, std::max(aM, aN));
  if (aM == 0 || aN == 0 || !aRelTol || !MathUtils::IsFinite(theA))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  // Algorithm needs at least as many rows as columns.
  const size_t aURows = std::max(aM, aN);

  MathUtils_Matrix aUStorage(aURows, aN, 0.0);
  MathUtils_Vector aWStorage(aN);
  MathUtils_Matrix aVStorage(aN, aN);

  // Scale factor is a power of two, so it adds no rounding error.
  double aScale = 0.0;
  for (size_t i = 0; i < aM; ++i)
  {
    for (size_t j = 0; j < aN; ++j)
    {
      aScale = std::max(aScale, std::abs(theA.At(i, j)));
    }
  }
  if (aScale > 0.0)
  {
    aScale = std::ldexp(1.0, std::ilogb(aScale));
  }
  for (size_t i = 0; i < aM; ++i)
  {
    for (size_t j = 0; j < aN; ++j)
    {
      aUStorage.ChangeAt(i, j) = aScale == 0.0 ? 0.0 : theA.At(i, j) / aScale;
    }
  }

  if (!SVDDetail::DecomposeInPlace(aUStorage, aWStorage, aVStorage))
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }

  for (size_t i = 0; i < aN; ++i)
  {
    aWStorage[i] *= aScale;
  }

  // Sort singular values together with columns of U and V.
  for (size_t i = 0; i + 1 < aN; ++i)
  {
    size_t aMaxIndex = i;
    for (size_t j = i + 1; j < aN; ++j)
    {
      if (aWStorage[j] > aWStorage[aMaxIndex])
      {
        aMaxIndex = j;
      }
    }
    if (aMaxIndex != i)
    {
      std::swap(aWStorage[i], aWStorage[aMaxIndex]);
      for (size_t j = 0; j < aURows; ++j)
      {
        std::swap(aUStorage.ChangeAt(j, i), aUStorage.ChangeAt(j, aMaxIndex));
      }
      for (size_t j = 0; j < aN; ++j)
      {
        std::swap(aVStorage.ChangeAt(j, i), aVStorage.ChangeAt(j, aMaxIndex));
      }
    }
  }

  aResult.Rank = SVDDetail::NbRetained(aWStorage, *aRelTol * aWStorage[0]);

  const size_t aFullRank = std::min(aM, aN);
  if (aResult.Rank == aFullRank)
  {
    const double aConditionNumber = aWStorage[0] / aWStorage[aFullRank - 1];
    if (std::isfinite(aConditionNumber))
    {
      aResult.ConditionNumber = aConditionNumber;
    }
  }

  if (aM == aURows)
  {
    aResult.U = std::move(aUStorage);
  }
  else
  {
    MathUtils_Matrix& aU = aResult.U.emplace(aM, aN);
    for (size_t i = 0; i < aM; ++i)
    {
      for (size_t j = 0; j < aN; ++j)
      {
        aU.ChangeAt(i, j) = aUStorage.At(i, j);
      }
    }
  }
  aResult.SingularValues = std::move(aWStorage);
  aResult.V              = std::move(aVStorage);

  aResult.Status = MathUtils::IsFinite(*aResult.U) && MathUtils::IsFinite(*aResult.SingularValues)
                       && MathUtils::IsFinite(*aResult.V)
                     ? Status::OK
                     : Status::NumericalError;
  return aResult;
}

//! Solves Ax = b by SVD: least squares for m > n, minimum norm for m < n.
//! @param theSVD successful result of SVD()
//! @param theB right-hand side vector (length m)
//! @param theTolerance relative singular value threshold
//! @return solution of length n; InvalidInput for a wrong size, non-finite entries or an invalid
//!   tolerance; NumericalError if solution is not finite; status of a failed decomposition
inline LinearResult SolveSVD(const SVDResult&        theSVD,
                             const MathUtils_Vector& theB,
                             double                  theTolerance = Utils::THE_SVD_SOLVE_CUTOFF)
{
  LinearResult aResult;
  if (!theSVD.IsDone())
  {
    aResult.Status = theSVD.Status;
    return aResult;
  }

  const MathUtils_Matrix&     aU      = *theSVD.U;
  const MathUtils_Vector&     aW      = *theSVD.SingularValues;
  const MathUtils_Matrix&     aV      = *theSVD.V;
  const size_t                aM      = aU.RowSize();
  const size_t                aN      = aW.Size();
  const std::optional<double> aRelTol = Utils::RelativeTolerance(theTolerance, std::max(aM, aN));
  if (!aRelTol || theB.Size() != aM || !MathUtils::IsFinite(theB))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  const size_t aRank = SVDDetail::NbRetained(aW, *aRelTol * aW[0]);

  // diag(1 / S) * U^T * b
  MathUtils_Vector aTmp(aN, 0.0);
  for (size_t j = 0; j < aRank; ++j)
  {
    double aProjection = 0.0;
    for (size_t i = 0; i < aM; ++i)
    {
      aProjection = std::fma(aU.At(i, j), theB.At(i), aProjection);
    }
    aTmp[j] = aProjection / aW[j];
  }

  // x = V * tmp
  aResult.Solution = MathUtils_Vector(aN, 0.0);
  for (size_t i = 0; i < aN; ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aRank; ++j)
    {
      aValue = std::fma(aV.At(i, j), aTmp[j], aValue);
    }
    (*aResult.Solution)[i] = aValue;
  }

  aResult.Status = MathUtils::IsFinite(*aResult.Solution) ? Status::OK : Status::NumericalError;
  return aResult;
}

//! Solve linear system Ax = b using SVD decomposition.
//! This is particularly useful for ill-conditioned or singular systems.
//!
//! For overdetermined systems (m > n), finds the least squares solution.
//! For underdetermined systems (m < n), finds the minimum norm solution.
//!
//! @param theA coefficient matrix (m x n)
//! @param theB right-hand side vector (length m)
//! @param theTolerance for singular value threshold
//! @return result containing solution vector
inline LinearResult SolveSVD(const MathUtils_Matrix& theA,
                             const MathUtils_Vector& theB,
                             double                  theTolerance = Utils::THE_SVD_SOLVE_CUTOFF)
{
  return SolveSVD(SVD(theA, theTolerance), theB, theTolerance);
}

//! Pseudo-inverse (n x m) from SVD of an m x n matrix.
//! @param theSVD successful result of SVD()
//! @param theTolerance relative singular value threshold
//! @return pseudo-inverse; InvalidInput for an invalid tolerance; status of a failed decomposition
inline InverseResult PseudoInverse(const SVDResult& theSVD,
                                   double           theTolerance = Utils::THE_SVD_SOLVE_CUTOFF)
{
  InverseResult aResult;
  if (!theSVD.IsDone())
  {
    aResult.Status = theSVD.Status;
    return aResult;
  }

  const MathUtils_Matrix&     aU      = *theSVD.U;
  const MathUtils_Vector&     aW      = *theSVD.SingularValues;
  const MathUtils_Matrix&     aV      = *theSVD.V;
  const size_t                aM      = aU.RowSize();
  const size_t                aN      = aW.Size();
  const std::optional<double> aRelTol = Utils::RelativeTolerance(theTolerance, std::max(aM, aN));
  if (!aRelTol)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  const size_t aRank = SVDDetail::NbRetained(aW, *aRelTol * aW[0]);

  // A^+ = V * diag(1/w) * U^T, an n x m matrix.
  aResult.Inverse = MathUtils_Matrix(aN, aM, 0.0);
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = 0; j < aM; ++j)
    {
      double aSum = 0.0;
      for (size_t k = 0; k < aRank; ++k)
      {
        aSum += aV.At(i, k) * aU.At(j, k) / aW[k];
      }
      aResult.Inverse->ChangeAt(i, j) = aSum;
    }
  }

  aResult.Status = MathUtils::IsFinite(*aResult.Inverse) ? Status::OK : Status::NumericalError;
  return aResult;
}

//! Compute pseudo-inverse (Moore-Penrose inverse) of matrix A.
//!
//! @param theA input matrix (m x n)
//! @param theTolerance for singular value threshold
//! @return result containing pseudo-inverse matrix (n x m)
inline InverseResult PseudoInverse(const MathUtils_Matrix& theA,
                                   double theTolerance = Utils::THE_SVD_SOLVE_CUTOFF)
{
  return PseudoInverse(SVD(theA, theTolerance), theTolerance);
}

//! Compute condition number of matrix using SVD.
//! Condition number = sigma_max / sigma_min (ratio of largest to smallest singular value).
//!
//! High condition number (> 1e10) indicates ill-conditioned matrix.
//!
//! @param theA input matrix
//! @return condition number, or no value if decomposition fails or the matrix is rank deficient
inline std::optional<double> ConditionNumber(const MathUtils_Matrix& theA)
{
  SVDResult aSVD = SVD(theA);
  if (!aSVD.IsDone())
  {
    return std::nullopt;
  }

  return aSVD.ConditionNumber;
}

//! Numerical rank by SVD: number of positive singular values not below threshold.
//!
//! @param theA input matrix
//! @param theTolerance relative tolerance for singular values
//! @return numerical rank, or no value if decomposition fails
inline std::optional<size_t> NumericalRank(const MathUtils_Matrix& theA,
                                           double theTolerance = Utils::THE_PIVOT_TOLERANCE)
{
  const SVDResult aSVD = SVD(theA, theTolerance);
  return aSVD.IsDone() ? std::optional<size_t>(aSVD.Rank) : std::nullopt;
}

} // namespace MathLin

#endif // _MathLin_SVD_HeaderFile
