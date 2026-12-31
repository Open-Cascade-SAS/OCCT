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

#ifndef _MathLin_LeastSquares_HeaderFile
#define _MathLin_LeastSquares_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Types.hxx>
#include <MathLin_Gauss.hxx>
#include <MathLin_SVD.hxx>
#include <MathLin_Householder.hxx>
#include <MathLin_Utils.hxx>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

namespace MathLin
{
using MathUtils::LinearResult;
using MathUtils::Status;

//! Method for solving least squares problems.
enum class LeastSquaresMethod
{
  NormalEquations, //!< A^T*A*x = A^T*b (fast but less stable)
  QR,              //!< Householder QR (good balance of speed and stability)
  SVD              //!< SVD (most stable, handles rank-deficient matrices)
};

//! Result for least squares problems.
//! Assignment requires results of equal dimensions.
struct LeastSquaresResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Vector> Solution; //!< Least squares solution x
  std::optional<double>           Residual; //!< ||Ax - b||_2 of solved system
  std::optional<size_t>           Rank;     //!< Rank of A, if method computes it
  //! Condition number (SVD) or its lower estimate (QR); not set for normal equations or low rank.
  std::optional<double> ConditionNumber;

  //! Returns true when the computation completed successfully.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Returns the computation success status.
  explicit operator bool() const { return IsDone(); }
};

namespace LeastSquaresDetail
{
//! Default smallest parameter of OptimalRegularization(), relative to largest squared sigma.
inline constexpr double THE_GCV_LAMBDA_MIN = 1.0e-10;
//! Default largest parameter of OptimalRegularization(), relative to largest squared sigma.
inline constexpr double THE_GCV_LAMBDA_MAX = 1.0e2;
//! Default number of regularization parameters tried by OptimalRegularization().
inline constexpr size_t THE_GCV_NB_POINTS = 20;

//! Stores residual norm and OK, or NumericalError if there is no residual.
inline void SetResidual(LeastSquaresResult& theResult, const std::optional<double>& theResidual)
{
  if (!theResidual.has_value())
  {
    theResult.Status = MathUtils::Status::NumericalError;
    return;
  }
  theResult.Residual = theResidual;
  theResult.Status   = MathUtils::Status::OK;
}
} // namespace LeastSquaresDetail

//! Solve overdetermined linear least squares: minimize ||Ax - b||_2.
//!
//! Given m x n matrix A (m >= n) and m-vector b, finds n-vector x
//! that minimizes the 2-norm of the residual r = Ax - b.
//!
//! Methods:
//! - NormalEquations: Solves A^T*A*x = A^T*b (fastest, may lose precision)
//! - QR: Uses Householder QR decomposition (good general choice)
//! - SVD: Most robust, handles rank-deficient systems
//!
//! @param theA coefficient matrix (m x n, m >= n)
//! @param theB right-hand side vector (length m)
//! @param theMethod solution method (default: QR)
//! @param theTolerance relative tolerance of rank detection; NormalEquations applies it to pivots
//!   of A^T*A
//! @return least squares result
inline LeastSquaresResult LeastSquares(const MathUtils_Matrix& theA,
                                       const MathUtils_Vector& theB,
                                       LeastSquaresMethod      theMethod = LeastSquaresMethod::QR,
                                       double theTolerance = Utils::THE_PIVOT_TOLERANCE)
{
  LeastSquaresResult aResult;

  const size_t aM = theA.RowSize();
  const size_t aN = theA.ColSize();

  // Solvers below check that elements of A are finite.
  if (aN == 0 || aM < aN || theB.Size() != aM || !MathUtils::IsFinite(theB))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  LinearResult aLinResult;

  switch (theMethod)
  {
    case LeastSquaresMethod::NormalEquations: {
      // Normal equations A^T * A * x = A^T * b
      MathUtils_Matrix aAtA(aN, aN, 0.0);
      MathUtils_Vector aAtb(aN, 0.0);

      aAtA.TMultiply(theA, theA);
      aAtb.TMultiply(theA, theB);

      aLinResult = Solve(aAtA, aAtb, theTolerance);
      if (aLinResult.IsDone())
      {
        aResult.Rank = aN;
      }
    }
    break;

    case LeastSquaresMethod::QR: {
      const QRResult aQR =
        HouseholderDetail::SolveColumnQR(theA, theB, theTolerance, 0.0, aLinResult);
      if (aQR.IsDone())
      {
        aResult.Rank            = aQR.Rank;
        aResult.ConditionNumber = aQR.ConditionEstimate;
      }
    }
    break;

    case LeastSquaresMethod::SVD: {
      const SVDResult aSVD = SVD(theA, theTolerance);
      if (!aSVD.IsDone())
      {
        aResult.Status = aSVD.Status;
        return aResult;
      }
      aResult.Rank            = aSVD.Rank;
      aResult.ConditionNumber = aSVD.ConditionNumber;
      aLinResult              = SolveSVD(aSVD, theB, theTolerance);
    }
    break;
  }

  if (!aLinResult.IsDone())
  {
    aResult.Status = aLinResult.Status;
    return aResult;
  }

  aResult.Solution = std::move(aLinResult.Solution);

  LeastSquaresDetail::SetResidual(aResult, Utils::ResidualNorm(theA, *aResult.Solution, theB));
  return aResult;
}

//! Solve weighted least squares: minimize ||W^{1/2}(Ax - b)||_2, which is stored in Residual.
//!
//! @param theA coefficient matrix (m x n)
//! @param theB right-hand side vector (length m)
//! @param theW weight vector (length m, positive values)
//! @param theMethod solution method
//! @param theTolerance for rank detection
//! @return weighted least squares result
inline LeastSquaresResult WeightedLeastSquares(
  const MathUtils_Matrix& theA,
  const MathUtils_Vector& theB,
  const MathUtils_Vector& theW,
  LeastSquaresMethod      theMethod    = LeastSquaresMethod::QR,
  double                  theTolerance = Utils::THE_PIVOT_TOLERANCE)
{
  LeastSquaresResult aResult;

  const size_t aM = theA.RowSize();
  const size_t aN = theA.ColSize();

  if (theB.Size() != aM || theW.Size() != aM || !MathUtils::IsFinite(theW))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  for (size_t i = 0; i < theW.Size(); ++i)
  {
    if (theW[i] <= 0.0)
    {
      aResult.Status = Status::InvalidInput;
      return aResult;
    }
  }

  // A' = W^{1/2} * A, b' = W^{1/2} * b
  MathUtils_Matrix aWA(aM, aN);
  MathUtils_Vector aWB(aM);

  for (size_t i = 0; i < aM; ++i)
  {
    const double aSqrtW = std::sqrt(theW.At(i));
    for (size_t j = 0; j < aN; ++j)
    {
      aWA.ChangeAt(i, j) = aSqrtW * theA.At(i, j);
    }
    aWB[i] = aSqrtW * theB.At(i);
  }

  return LeastSquares(aWA, aWB, theMethod, theTolerance);
}

//! Solve regularized least squares (Tikhonov/Ridge regression):
//! minimize ||Ax - b||_2^2 + lambda*||x||_2^2
//!
//! Positive regularization retains every nonzero singular mode. For zero lambda,
//! the SVD rank threshold selects the minimum-norm least squares solution.
//! The solution for positive lambda is: x = (A^T*A + lambda*I)^{-1} * A^T * b
//!
//! @param[in] theA coefficient matrix (m x n)
//! @param[in] theB right-hand side vector (length m)
//! @param[in] theLambda regularization parameter (>= 0)
//! @param[in] theTolerance relative rank threshold; also the cutoff when lambda is zero
//! @return result with an owned solution and the numerical rank of A
//! Invalid inputs and numerical failures are reported in Status.
inline LeastSquaresResult RegularizedLeastSquares(const MathUtils_Matrix& theA,
                                                  const MathUtils_Vector& theB,
                                                  double                  theLambda,
                                                  double theTolerance = Utils::THE_PIVOT_TOLERANCE)
{
  LeastSquaresResult aResult;

  const size_t aM = theA.RowSize();
  const size_t aN = theA.ColSize();

  if (theB.Size() != aM || !MathUtils::IsFinite(theB) || !std::isfinite(theLambda)
      || theLambda < 0.0)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  const SVDResult aSVD = SVD(theA, theTolerance);
  if (!aSVD.IsDone())
  {
    aResult.Status = aSVD.Status;
    return aResult;
  }
  const MathUtils_Matrix& aU = *aSVD.U;
  const MathUtils_Vector& aS = *aSVD.SingularValues;
  const MathUtils_Matrix& aV = *aSVD.V;
  MathUtils_Vector        aFiltered(aN, 0.0);
  for (size_t j = 0; j < aN; ++j)
  {
    double aProjection = 0.0;
    for (size_t i = 0; i < aM; ++i)
    {
      aProjection += aU.At(i, j) * theB.At(i);
    }
    const double aSigma  = aS[j];
    const double aFilter = aSigma == 0.0 || (theLambda == 0.0 && j >= aSVD.Rank)
                             ? 0.0
                             : 1.0 / (aSigma + theLambda / aSigma);
    aFiltered[j]         = aFilter * aProjection;
  }
  aResult.Solution = MathUtils_Vector(aN, 0.0);
  for (size_t i = 0; i < aN; ++i)
  {
    for (size_t j = 0; j < aN; ++j)
    {
      (*aResult.Solution)[i] += aV.At(i, j) * aFiltered[j];
    }
  }
  aResult.Rank            = aSVD.Rank;
  aResult.ConditionNumber = aSVD.ConditionNumber;

  if (!MathUtils::IsFinite(*aResult.Solution))
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }
  LeastSquaresDetail::SetResidual(aResult, Utils::ResidualNorm(theA, *aResult.Solution, theB));
  return aResult;
}

//! Compute a regularization parameter using generalized cross-validation (GCV).
//!
//! Minimizes ||(I-H_lambda)b||_2^2 / (m-tr(H_lambda))^2 on a logarithmic grid,
//! where H_lambda is the ridge-regression influence matrix. GCV is a rotation-invariant
//! approximation to leave-one-out cross-validation and does not minimize training error.
//! Grid is relative to squared largest singular value s^2 of A.
//!
//! @param theA coefficient matrix
//! @param theB right-hand side vector
//! @param theLambdaMin smallest value of lambda / s^2
//! @param theLambdaMax largest value of lambda / s^2
//! @param theNbPoints number of lambda values to try
//! @return lambda for RegularizedLeastSquares(), or no value if no finite score or lambda is found
inline std::optional<double> OptimalRegularization(
  const MathUtils_Matrix& theA,
  const MathUtils_Vector& theB,
  double                  theLambdaMin = LeastSquaresDetail::THE_GCV_LAMBDA_MIN,
  double                  theLambdaMax = LeastSquaresDetail::THE_GCV_LAMBDA_MAX,
  size_t                  theNbPoints  = LeastSquaresDetail::THE_GCV_NB_POINTS)
{
  if (theA.RowSize() < theA.ColSize() || theB.Size() != theA.RowSize()
      || !std::isfinite(theLambdaMin) || !std::isfinite(theLambdaMax) || theLambdaMin <= 0.0
      || theLambdaMax < theLambdaMin || theNbPoints < 2)
  {
    return std::nullopt;
  }

  const SVDResult aSVD = SVD(theA);
  if (!aSVD.IsDone())
  {
    return std::nullopt;
  }

  const MathUtils_Matrix& aU = *aSVD.U;
  const MathUtils_Vector& aS = *aSVD.SingularValues;
  const size_t            aM = theA.RowSize();
  const size_t            aN = theA.ColSize();
  MathUtils_Vector        aProjection(aS.Size(), 0.0);
  double                  aBScale = 0.0;
  double                  aBSumSq = 1.0;
  for (size_t i = 0; i < aM; ++i)
  {
    if (!Utils::AccumulateNorm(theB.At(i), aBScale, aBSumSq))
    {
      return std::nullopt;
    }
  }
  if (aBScale != 0.0)
  {
    for (size_t i = 0; i < aM; ++i)
    {
      const double aNormalizedB = theB.At(i) / aBScale;
      for (size_t j = 0; j < aN; ++j)
      {
        aProjection[j] += aU.At(i, j) * aNormalizedB;
      }
    }
  }
  double aOrthogonalResidualSq = aBScale == 0.0 ? 0.0 : aBSumSq;
  for (size_t j = 0; j < aProjection.Size(); ++j)
  {
    aOrthogonalResidualSq -= aProjection[j] * aProjection[j];
  }
  aOrthogonalResidualSq = std::max(0.0, aOrthogonalResidualSq);

  std::optional<double> aBestLambda; // relative to square of largest singular value
  double                aBestScore = std::numeric_limits<double>::infinity();

  // Logarithmic grid search
  const double aLogMin  = std::log10(theLambdaMin);
  const double aLogMax  = std::log10(theLambdaMax);
  const double aLogStep = (aLogMax - aLogMin) / (theNbPoints - 1);

  for (size_t k = 0; k < theNbPoints; ++k)
  {
    const double aLambda     = std::pow(10.0, aLogMin + k * aLogStep);
    double       aResidualSq = aOrthogonalResidualSq;
    double       aTrace      = 0.0;
    for (size_t j = 0; j < aS.Size(); ++j)
    {
      const double aSigma  = aS[j];
      double       aFilter = 0.0;
      if (aSigma != 0.0)
      {
        const double aRatio = aS[0] / aSigma;
        aFilter             = 1.0 / (1.0 + aLambda * aRatio * aRatio);
      }
      const double aResidualProjection = (1.0 - aFilter) * aProjection[j];
      aResidualSq += aResidualProjection * aResidualProjection;
      aTrace += aFilter;
    }
    const double aDenominator = static_cast<double>(aM) - aTrace;
    const double aScore       = aDenominator > 0.0 ? aResidualSq / (aDenominator * aDenominator)
                                                   : std::numeric_limits<double>::infinity();
    if (std::isfinite(aScore) && aScore < aBestScore)
    {
      aBestScore  = aScore;
      aBestLambda = aLambda;
    }
  }

  if (!aBestLambda.has_value())
  {
    return std::nullopt;
  }
  const double aResult = *aBestLambda * aS[0] * aS[0];
  return std::isfinite(aResult) ? std::optional<double>(aResult) : std::nullopt;
}

} // namespace MathLin

#endif // _MathLin_LeastSquares_HeaderFile
