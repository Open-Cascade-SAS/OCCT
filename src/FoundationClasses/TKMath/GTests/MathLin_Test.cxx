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

#include <MathLin_SVD.hxx>
#include <MathLin_Householder.hxx>
#include <MathLin_Jacobi.hxx>
#include <MathLin_LeastSquares.hxx>
#include <MathLin_Gauss.hxx>
#include <MathLin_Crout.hxx>
#include <MathLin_Skyline.hxx>
#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_IntegerVector.hxx>
#include <Message_ProgressIndicator.hxx>
#include <Message_ProgressScope.hxx>
#include <Precision.hxx>

#include <gtest/gtest.h>

#include <cfenv>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <utility>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-10;

//! Create identity matrix.
MathUtils_Matrix CreateIdentity(int theN)
{
  MathUtils_Matrix aMat(1, theN, 1, theN, 0.0);
  for (int i = 1; i <= theN; ++i)
  {
    aMat(i, i) = 1.0;
  }
  return aMat;
}

//! Create symmetric positive definite matrix.
MathUtils_Matrix CreateSPD(int theN)
{
  MathUtils_Matrix aMat(1, theN, 1, theN, 0.0);
  for (int i = 1; i <= theN; ++i)
  {
    for (int j = 1; j <= theN; ++j)
    {
      aMat(i, j) = 1.0 / (i + j - 1); // Hilbert matrix
    }
    aMat(i, i) += static_cast<double>(theN); // Make well-conditioned
  }
  return aMat;
}

//! Create random matrix.
MathUtils_Matrix CreateRandom(int theM, int theN, int theSeed = 42)
{
  MathUtils_Matrix aMat(1, theM, 1, theN);
  srand(static_cast<unsigned int>(theSeed));
  for (int i = 1; i <= theM; ++i)
  {
    for (int j = 1; j <= theN; ++j)
    {
      aMat(i, j) = static_cast<double>(rand()) / RAND_MAX * 2.0 - 1.0;
    }
  }
  return aMat;
}

//! Create a matrix from values listed row by row.
MathUtils_Matrix CreateMatrix(size_t                        theNbRows,
                              size_t                        theNbCols,
                              std::initializer_list<double> theValues)
{
  MathUtils_Matrix aMat(theNbRows, theNbCols, 0.0);
  size_t           anIndex = 0;
  for (const double aValue : theValues)
  {
    aMat.ChangeAt(anIndex / theNbCols, anIndex % theNbCols) = aValue;
    ++anIndex;
  }
  return aMat;
}

//! Create a vector from listed values.
MathUtils_Vector CreateVector(std::initializer_list<double> theValues)
{
  MathUtils_Vector aVec(theValues.size());
  size_t           anIndex = 0;
  for (const double aValue : theValues)
  {
    aVec.ChangeAt(anIndex++) = aValue;
  }
  return aVec;
}

//! Compute L2 norm of vector.
double VectorNorm(const MathUtils_Vector& theVec)
{
  double aNorm = 0.0;
  for (size_t i = 0; i < theVec.Size(); ++i)
  {
    aNorm += theVec.At(i) * theVec.At(i);
  }
  return std::sqrt(aNorm);
}

//! Matrix multiplication A*B.
MathUtils_Matrix MatMul(const MathUtils_Matrix& theA, const MathUtils_Matrix& theB)
{
  const size_t     aM = theA.RowSize();
  const size_t     aN = theB.ColSize();
  const size_t     aK = theA.ColSize();
  MathUtils_Matrix aResult(1, static_cast<int>(aM), 1, static_cast<int>(aN), 0.0);
  for (size_t i = 0; i < aM; ++i)
  {
    for (size_t j = 0; j < aN; ++j)
    {
      for (size_t k = 0; k < aK; ++k)
      {
        aResult.ChangeAt(i, j) += theA.At(i, k) * theB.At(k, j);
      }
    }
  }
  return aResult;
}

//! Transpose matrix.
MathUtils_Matrix Transpose(const MathUtils_Matrix& theMat)
{
  const size_t     aM = theMat.RowSize();
  const size_t     aN = theMat.ColSize();
  MathUtils_Matrix aResult(1, static_cast<int>(aN), 1, static_cast<int>(aM));
  for (size_t i = 0; i < aM; ++i)
  {
    for (size_t j = 0; j < aN; ++j)
    {
      aResult.ChangeAt(j, i) = theMat.At(i, j);
    }
  }
  return aResult;
}

} // namespace

// ============================================================================
// SVD tests
// ============================================================================

TEST(MathLin_SVD_Test, BasicDecomposition_2x2)
{
  MathUtils_Matrix aMat(1, 2, 1, 2);
  aMat(1, 1) = 3.0;
  aMat(1, 2) = 2.0;
  aMat(2, 1) = 2.0;
  aMat(2, 2) = 3.0;

  auto aResult = MathLin::SVD(aMat);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Rank, 2);

  // Verify U * S * V^T = A
  const MathUtils_Matrix& aU = *aResult.U;
  const MathUtils_Vector& aS = *aResult.SingularValues;
  const MathUtils_Matrix& aV = *aResult.V;

  // Construct diagonal matrix from singular values
  MathUtils_Matrix aSigma(1, 2, 1, 2, 0.0);
  aSigma(1, 1) = aS.At(0);
  aSigma(2, 2) = aS.At(1);

  // Compute U * Sigma * V^T
  MathUtils_Matrix aUSigma        = MatMul(aU, aSigma);
  MathUtils_Matrix aVt            = Transpose(aV);
  MathUtils_Matrix aReconstructed = MatMul(aUSigma, aVt);

  // Check reconstruction
  for (int i = 1; i <= 2; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      EXPECT_NEAR(aReconstructed(i, j), aMat(i, j), THE_TOLERANCE);
    }
  }
}

TEST(MathLin_SVD_Test, SingularValues)
{
  MathUtils_Matrix aMat(1, 3, 1, 3);
  aMat(1, 1) = 1.0;
  aMat(1, 2) = 2.0;
  aMat(1, 3) = 3.0;
  aMat(2, 1) = 4.0;
  aMat(2, 2) = 5.0;
  aMat(2, 3) = 6.0;
  aMat(3, 1) = 7.0;
  aMat(3, 2) = 8.0;
  aMat(3, 3) = 9.0;

  auto aResult = MathLin::SVD(aMat);

  ASSERT_TRUE(aResult.IsDone());

  // Singular values should be non-negative and in descending order
  const MathUtils_Vector& aS = *aResult.SingularValues;
  for (size_t i = 0; i + 1 < aS.Size(); ++i)
  {
    EXPECT_GE(aS.At(i), 0.0);
    EXPECT_GE(aS.At(i), aS.At(i + 1));
  }

  // This matrix is rank-deficient (rank 2)
  EXPECT_LE(aResult.Rank, 2);
}

TEST(MathLin_SVD_Test, SolveSystem)
{
  MathUtils_Matrix aMat(1, 2, 1, 2);
  aMat(1, 1) = 3.0;
  aMat(1, 2) = 1.0;
  aMat(2, 1) = 1.0;
  aMat(2, 2) = 2.0;

  MathUtils_Vector aB(1, 2);
  aB(1) = 9.0;
  aB(2) = 8.0;

  auto aResult = MathLin::SolveSVD(aMat, aB);

  ASSERT_TRUE(aResult.IsDone());

  // Check solution: Ax = b
  const MathUtils_Vector& aX      = *aResult.Solution;
  double                  aCheck1 = aMat(1, 1) * aX.At(0) + aMat(1, 2) * aX.At(1);
  double                  aCheck2 = aMat(2, 1) * aX.At(0) + aMat(2, 2) * aX.At(1);

  EXPECT_NEAR(aCheck1, aB(1), THE_TOLERANCE);
  EXPECT_NEAR(aCheck2, aB(2), THE_TOLERANCE);
}

TEST(MathLin_SVD_Test, PseudoInverse)
{
  MathUtils_Matrix aMat(1, 2, 1, 2);
  aMat(1, 1) = 1.0;
  aMat(1, 2) = 2.0;
  aMat(2, 1) = 3.0;
  aMat(2, 2) = 4.0;

  auto aPinv = MathLin::PseudoInverse(aMat);

  ASSERT_TRUE(aPinv.IsDone());

  // A * A+ * A = A
  MathUtils_Matrix aTemp  = MatMul(aMat, *aPinv.Inverse);
  MathUtils_Matrix aCheck = MatMul(aTemp, aMat);

  for (int i = 1; i <= 2; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      EXPECT_NEAR(aCheck(i, j), aMat(i, j), THE_TOLERANCE);
    }
  }
}

TEST(MathLin_SVD_Test, PseudoInverseUsesEffectiveSVDCutoff)
{
  MathUtils_Matrix aA(2, 2, 0.0);
  aA.ChangeAt(0, 0) = 1.0;
  aA.ChangeAt(1, 1) = std::numeric_limits<double>::epsilon();

  const MathLin::SVDResult aSVD = MathLin::SVD(aA, 0.0);
  ASSERT_TRUE(aSVD.IsDone());
  ASSERT_EQ(aSVD.Rank, 1);

  MathUtils_Vector               aB(size_t{2}, 1.0);
  const MathUtils::LinearResult  aSolve   = MathLin::SolveSVD(aA, aB, 0.0);
  const MathUtils::InverseResult aInverse = MathLin::PseudoInverse(aA, 0.0);
  ASSERT_TRUE(aSolve.IsDone());
  ASSERT_TRUE(aInverse.IsDone());
  EXPECT_DOUBLE_EQ(aSolve.Solution->At(1), 0.0);
  EXPECT_DOUBLE_EQ(aInverse.Inverse->At(1, 1), 0.0);
}

TEST(MathLin_SVD_Test, PseudoInverseRejectsNonFiniteOutput)
{
  MathUtils_Matrix aA(2, 2, 0.0);
  aA.ChangeAt(0, 0) = 1.0e-307;
  aA.ChangeAt(1, 1) = 1.0e-309;

  EXPECT_EQ(MathLin::PseudoInverse(aA, 0.0).Status, MathUtils::Status::NumericalError);
}

TEST(MathLin_SVD_Test, ConditionNumber)
{
  // Well-conditioned identity matrix
  const MathUtils_Matrix      aI     = CreateIdentity(3);
  const std::optional<double> aCondI = MathLin::ConditionNumber(aI);
  ASSERT_TRUE(aCondI.has_value());
  EXPECT_NEAR(*aCondI, 1.0, THE_TOLERANCE);

  // Ill-conditioned matrix
  MathUtils_Matrix aHilbert(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aHilbert(i, j) = 1.0 / (i + j - 1);
    }
  }
  const std::optional<double> aCondH = MathLin::ConditionNumber(aHilbert);
  ASSERT_TRUE(aCondH.has_value());
  EXPECT_GT(*aCondH, 100.0); // Hilbert matrices are ill-conditioned
}

TEST(MathLin_SVD_Test, RankDeficiencyBoundsAndSortedReconstruction)
{
  MathUtils_Matrix aA(-2, 0, 7, 8);
  aA(-2, 7) = 1.0;
  aA(-2, 8) = 2.0;
  aA(-1, 7) = 2.0;
  aA(-1, 8) = 4.0;
  aA(0, 7)  = -1.0;
  aA(0, 8)  = -2.0;

  const MathLin::SVDResult aSVD = MathLin::SVD(aA);
  ASSERT_TRUE(aSVD.IsDone());
  EXPECT_EQ(aSVD.Rank, 1);
  EXPECT_FALSE(aSVD.ConditionNumber.has_value());
  EXPECT_GE(aSVD.SingularValues->At(0), aSVD.SingularValues->At(1));
  for (size_t i = 0; i < aSVD.U->RowSize(); ++i)
  {
    for (size_t j = 0; j < aSVD.V->RowSize(); ++j)
    {
      double aValue = 0.0;
      for (size_t k = 0; k < aSVD.SingularValues->Size(); ++k)
      {
        aValue += aSVD.U->At(i, k) * aSVD.SingularValues->At(k) * aSVD.V->At(j, k);
      }
      EXPECT_NEAR(aValue, aA(-2 + static_cast<int>(i), 7 + static_cast<int>(j)), 1.0e-12);
    }
  }
}

TEST(MathLin_SVD_Test, ZeroFirstColumnReconstructionAndSolve)
{
  // First column is zero. b = A * (0, 1, 2, 3) is consistent.
  constexpr double THE_ROWS[6][4] = {{0.0, -2.0, -3.0, 1.0},
                                     {0.0, -3.0, -3.0, 2.0},
                                     {0.0, -3.0, -3.0, 2.0},
                                     {0.0, 1.0, 4.0, -1.0},
                                     {0.0, 2.0, 0.0, 3.0},
                                     {0.0, -1.0, 2.0, 5.0}};
  for (const auto& [aNbRows, aNbCols] : {std::pair<size_t, size_t>{3, 3}, {6, 4}})
  {
    MathUtils_Matrix aA(aNbRows, aNbCols, 0.0);
    MathUtils_Vector aB(aNbRows, 0.0);
    for (size_t i = 0; i < aNbRows; ++i)
    {
      for (size_t j = 0; j < aNbCols; ++j)
      {
        aA.ChangeAt(i, j) = THE_ROWS[i][j];
        aB.ChangeAt(i) += THE_ROWS[i][j] * static_cast<double>(j);
      }
    }

    const MathLin::SVDResult aSVD = MathLin::SVD(aA);
    ASSERT_TRUE(aSVD.IsDone());
    for (size_t i = 0; i < aNbRows; ++i)
    {
      for (size_t j = 0; j < aNbCols; ++j)
      {
        double aValue = 0.0;
        for (size_t k = 0; k < aSVD.SingularValues->Size(); ++k)
        {
          aValue += aSVD.U->At(i, k) * aSVD.SingularValues->At(k) * aSVD.V->At(j, k);
        }
        EXPECT_NEAR(aValue, aA.At(i, j), 1.0e-12);
      }
    }

    const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
    ASSERT_TRUE(aSolve.IsDone());
    for (size_t i = 0; i < aNbRows; ++i)
    {
      double aValue = 0.0;
      for (size_t j = 0; j < aNbCols; ++j)
      {
        aValue += aA.At(i, j) * aSolve.Solution->At(j);
      }
      EXPECT_NEAR(aValue, aB.At(i), 1.0e-12);
    }
  }
}

TEST(MathLin_SVD_Test, WideMatrixReconstructionAndMinimumNorm)
{
  MathUtils_Matrix aA(2, 3, 0.0);
  aA.ChangeAt(0, 0) = 1.0;
  aA.ChangeAt(0, 2) = 1.0;
  aA.ChangeAt(1, 1) = 1.0;
  aA.ChangeAt(1, 2) = 1.0;

  const MathLin::SVDResult aSVD = MathLin::SVD(aA);
  ASSERT_TRUE(aSVD.IsDone());
  ASSERT_EQ(aSVD.U->RowSize(), 2u);
  ASSERT_EQ(aSVD.U->ColSize(), 3u);
  EXPECT_EQ(aSVD.Rank, 2u);
  for (size_t i = 0; i < aSVD.Rank; ++i)
  {
    double aNormSq = 0.0;
    for (size_t k = 0; k < aSVD.U->RowSize(); ++k)
    {
      aNormSq += aSVD.U->At(k, i) * aSVD.U->At(k, i);
    }
    EXPECT_NEAR(aNormSq, 1.0, 1.0e-12);
    for (size_t j = i + 1; j < aSVD.Rank; ++j)
    {
      double aDot = 0.0;
      for (size_t k = 0; k < aSVD.U->RowSize(); ++k)
      {
        aDot += aSVD.U->At(k, i) * aSVD.U->At(k, j);
      }
      EXPECT_NEAR(aDot, 0.0, 1.0e-12);
    }
  }
  for (size_t i = 0; i < aA.RowSize(); ++i)
  {
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      double aValue = 0.0;
      for (size_t k = 0; k < aSVD.SingularValues->Size(); ++k)
      {
        aValue += aSVD.U->At(i, k) * aSVD.SingularValues->At(k) * aSVD.V->At(j, k);
      }
      EXPECT_NEAR(aValue, aA.At(i, j), 1.0e-12);
    }
  }

  MathUtils_Vector              aB(size_t{2}, 1.0);
  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 1.0 / 3.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(1), 1.0 / 3.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(2), 2.0 / 3.0, 1.0e-12);

  const MathUtils::InverseResult aInverse = MathLin::PseudoInverse(aA);
  ASSERT_TRUE(aInverse.IsDone());
  const MathUtils_Matrix aReconstructed = MatMul(MatMul(aA, *aInverse.Inverse), aA);
  for (size_t i = 0; i < aA.RowSize(); ++i)
  {
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      EXPECT_NEAR(aReconstructed.At(i, j), aA.At(i, j), 1.0e-12);
    }
  }
}

// ============================================================================
// Multi-RHS linear solve tests
// ============================================================================

TEST(MathLin_Gauss_Test, SolveMultiple_ReturnsFullMatrix)
{
  MathUtils_Matrix aA(1, 3, 1, 3);
  aA(1, 1) = 4.0;
  aA(1, 2) = 1.0;
  aA(1, 3) = 2.0;
  aA(2, 1) = 0.0;
  aA(2, 2) = 3.0;
  aA(2, 3) = 1.0;
  aA(3, 1) = 2.0;
  aA(3, 2) = 1.0;
  aA(3, 3) = 5.0;

  MathUtils_Matrix aXExpected(1, 3, 1, 2);
  aXExpected(1, 1) = 1.0;
  aXExpected(2, 1) = 2.0;
  aXExpected(3, 1) = -1.0;
  aXExpected(1, 2) = -2.0;
  aXExpected(2, 2) = 0.5;
  aXExpected(3, 2) = 3.0;

  const MathUtils_Matrix aB = MatMul(aA, aXExpected);

  auto aResult = MathLin::SolveMultiple(aA, aB);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solutions.has_value());

  const MathUtils_Matrix& aX = *aResult.Solutions;
  for (size_t i = 0; i < aX.RowSize(); ++i)
  {
    for (size_t j = 0; j < aX.ColSize(); ++j)
    {
      EXPECT_NEAR(aX.At(i, j), aXExpected.At(i, j), THE_TOLERANCE);
    }
  }

  const MathUtils_Matrix aCheckB = MatMul(aA, aX);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      EXPECT_NEAR(aCheckB(i, j), aB(i, j), THE_TOLERANCE);
    }
  }
}

TEST(MathLin_Gauss_Test, SolveMultiple_DimensionMismatch)
{
  MathUtils_Matrix aA(1, 3, 1, 3, 0.0);
  for (int i = 1; i <= 3; ++i)
  {
    aA(i, i) = 1.0;
  }

  MathUtils_Matrix aBWrong(1, 2, 1, 1, 0.0);
  auto             aResult = MathLin::SolveMultiple(aA, aBWrong);
  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
}

TEST(MathLin_Gauss_Test, ThreeByThreePivotedSystem)
{
  MathUtils_Matrix aMatrix(3, 3);
  aMatrix.ChangeAt(0, 0) = 4.0;
  aMatrix.ChangeAt(0, 1) = 2.0;
  aMatrix.ChangeAt(0, 2) = -1.0;
  aMatrix.ChangeAt(1, 0) = 1.0;
  aMatrix.ChangeAt(1, 1) = 5.0;
  aMatrix.ChangeAt(1, 2) = 2.0;
  aMatrix.ChangeAt(2, 0) = 2.0;
  aMatrix.ChangeAt(2, 1) = -1.0;
  aMatrix.ChangeAt(2, 2) = 3.0;

  MathUtils_Vector aRightHandSide(3);
  aRightHandSide.ChangeAt(0)            = 7.0;
  aRightHandSide.ChangeAt(1)            = -4.0;
  aRightHandSide.ChangeAt(2)            = 5.0;
  const MathUtils::LinearResult aResult = MathLin::Solve(aMatrix, aRightHandSide);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  constexpr double THE_EXPECTED_SOLUTION[] = {2.2716049382716048,
                                              -1.1604938271604937,
                                              -0.23456790123456786};
  for (size_t anIndex = 0; anIndex < 3; ++anIndex)
  {
    EXPECT_NEAR(aResult.Solution->At(anIndex), THE_EXPECTED_SOLUTION[anIndex], 1.0e-13);
  }
}

TEST(MathLin_Gauss_Test, TwoByTwoNonsymmetricSystem)
{
  MathUtils_Matrix aA(size_t{2}, size_t{2});
  aA.ChangeAt(0, 0) = 0.2;
  aA.ChangeAt(0, 1) = 3.1;
  aA.ChangeAt(1, 0) = -2.4;
  aA.ChangeAt(1, 1) = 1.7;

  MathUtils_Vector aB(size_t{2});
  aB.ChangeAt(0) = 7.3;
  aB.ChangeAt(1) = -1.2;

  const MathUtils::LinearResult aResult = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Determinant.has_value());

  constexpr double THE_EXPECTED_SOLUTION[2] = {2.0732647814910026, 2.2210796915167097};
  for (size_t i = 0; i < 2; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(i), THE_EXPECTED_SOLUTION[i], 1.0e-13);
    double aResidual = -aB.At(i);
    for (size_t j = 0; j < 2; ++j)
    {
      aResidual += aA.At(i, j) * aResult.Solution->At(j);
    }
    EXPECT_NEAR(aResidual, 0.0, 1.0e-13);
  }
  EXPECT_NEAR(*aResult.Determinant, 7.78, 1.0e-13);
}

TEST(MathLin_Gauss_Test, FourByFourNonsymmetricSystem)
{
  constexpr double THE_A[4][4] = {{3.0, -2.0, 0.5, 1.0},
                                  {1.0, 4.0, -1.0, 2.0},
                                  {-2.0, 0.75, 5.0, -1.0},
                                  {0.5, -3.0, 2.0, 6.0}};
  constexpr double THE_B[4]    = {4.5, -2.0, 7.25, 1.0};
  MathUtils_Matrix aA(size_t{4}, size_t{4});
  MathUtils_Vector aB(size_t{4});
  for (size_t i = 0; i < 4; ++i)
  {
    aB.ChangeAt(i) = THE_B[i];
    for (size_t j = 0; j < 4; ++j)
    {
      aA.ChangeAt(i, j) = THE_A[i][j];
    }
  }

  const MathUtils::LinearResult aResult = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Determinant.has_value());

  constexpr double THE_EXPECTED_SOLUTION[4] = {1.3449494949494951,
                                               -0.065151515151515113,
                                               1.877020202020202,
                                               -0.60366161616161618};
  for (size_t i = 0; i < 4; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(i), THE_EXPECTED_SOLUTION[i], 1.0e-13);
    double aResidual = -aB.At(i);
    for (size_t j = 0; j < 4; ++j)
    {
      aResidual += aA.At(i, j) * aResult.Solution->At(j);
    }
    EXPECT_NEAR(aResidual, 0.0, 1.0e-12);
  }
  EXPECT_NEAR(*aResult.Determinant, 495.0, 1.0e-11);
}

TEST(MathLin_Gauss_Test, FiveByFiveColumnScaledSystem)
{
  constexpr double THE_A[5][5] = {{2.5, 0.0012, -3.0, 1.5, 0.2},
                                  {-1.0, 0.0021, 2.0, 0.5, -0.7},
                                  {3.0, -0.0008, 1.0, -2.0, 0.4},
                                  {0.5, 0.0032, -1.0, 4.0, 1.1},
                                  {-2.0, 0.0017, 0.5, 1.0, 3.0}};
  constexpr double THE_B[5]    = {1.2, -3.4, 5.6, 0.75, -2.1};
  MathUtils_Matrix aA(size_t{5}, size_t{5});
  MathUtils_Vector aB(size_t{5});
  for (size_t i = 0; i < 5; ++i)
  {
    aB.ChangeAt(i) = THE_B[i];
    for (size_t j = 0; j < 5; ++j)
    {
      aA.ChangeAt(i, j) = THE_A[i][j];
    }
  }

  const MathUtils::LinearResult aResult = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Determinant.has_value());

  constexpr double THE_EXPECTED_SOLUTION[5] = {1.8626125409601375,
                                               -1955.7312378710285,
                                               1.2160500111347952,
                                               1.5690929914421161,
                                               0.92428339643050317};
  for (size_t i = 0; i < 5; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(i), THE_EXPECTED_SOLUTION[i], 1.0e-9);
    double aResidual = -aB.At(i);
    for (size_t j = 0; j < 5; ++j)
    {
      aResidual += aA.At(i, j) * aResult.Solution->At(j);
    }
    EXPECT_NEAR(aResidual, 0.0, 1.0e-11);
  }
  EXPECT_NEAR(*aResult.Determinant, 0.23574749999999986, 1.0e-13);
}

TEST(MathLin_Gauss_Test, ArbitraryMismatchedBoundsAndScaledSystem)
{
  MathUtils_Matrix aA(-3, -1, 5, 7);
  const double     aScale = 1.0e-200;
  aA(-3, 5)               = 4.0 * aScale;
  aA(-3, 6)               = 1.0 * aScale;
  aA(-3, 7)               = 2.0 * aScale;
  aA(-2, 5)               = 1.0 * aScale;
  aA(-2, 6)               = 5.0 * aScale;
  aA(-2, 7)               = 1.0 * aScale;
  aA(-1, 5)               = 2.0 * aScale;
  aA(-1, 6)               = 1.0 * aScale;
  aA(-1, 7)               = 6.0 * aScale;
  MathUtils_Vector aB(20, 22);
  aB(20) = 12.0 * aScale;
  aB(21) = 14.0 * aScale;
  aB(22) = 22.0 * aScale;

  const MathUtils::LinearResult aSolve = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  ASSERT_EQ(aSolve.Solution->Lower(), 0);
  EXPECT_NEAR(aSolve.Solution->At(0), 1.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(1), 2.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(2), 3.0, 1.0e-12);

  const MathLin::LUResult aFactor = MathLin::LU(aA);
  ASSERT_TRUE(aFactor.IsDone());
  MathUtils_Matrix aPermuted(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPermuted(i, j) = aA(-4 + i, 4 + j);
    }
  }
  for (size_t k = 0; k < aFactor.Pivot->Size(); ++k)
  {
    const size_t aPivot = aFactor.Pivot->At(k);
    for (size_t j = 0; j < aFactor.LU->ColSize(); ++j)
    {
      std::swap(aPermuted.ChangeAt(k, j), aPermuted.ChangeAt(aPivot, j));
    }
  }
  MathUtils_Matrix aL(1, 3, 1, 3, 0.0);
  MathUtils_Matrix aU(1, 3, 1, 3, 0.0);
  for (int i = 1; i <= 3; ++i)
  {
    aL(i, i) = 1.0;
    for (int j = 1; j <= 3; ++j)
    {
      if (i > j)
      {
        aL(i, j) = aFactor.LU->At(static_cast<size_t>(i - 1), static_cast<size_t>(j - 1));
      }
      else
      {
        aU(i, j) = aFactor.LU->At(static_cast<size_t>(i - 1), static_cast<size_t>(j - 1));
      }
    }
  }
  const MathUtils_Matrix aReconstructed = aL * aU;
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      EXPECT_NEAR(aReconstructed(i, j) / aScale, aPermuted(i, j) / aScale, 1.0e-12);
    }
  }
}

TEST(MathLin_Gauss_Test, DeterminantOverflowDoesNotInvalidateSolve)
{
  MathUtils_Matrix aA(2, 2, 0.0);
  aA.ChangeAt(0, 0) = 1.0e200;
  aA.ChangeAt(1, 1) = 1.0e200;

  const MathLin::LUResult aLU = MathLin::LU(aA);
  ASSERT_TRUE(aLU.IsDone());
  EXPECT_FALSE(aLU.Determinant.has_value());

  MathUtils_Vector aB(size_t{2});
  aB.ChangeAt(0)                       = 1.0e200;
  aB.ChangeAt(1)                       = 1.0e200;
  const MathUtils::LinearResult aSolve = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  ASSERT_TRUE(aSolve.Solution.has_value());
  EXPECT_DOUBLE_EQ(aSolve.Solution->At(0), 1.0);
  EXPECT_DOUBLE_EQ(aSolve.Solution->At(1), 1.0);
  EXPECT_FALSE(aSolve.Determinant.has_value());

  const MathUtils::LinearResult aDeterminant = MathLin::Determinant(aA);
  EXPECT_EQ(aDeterminant.Status, MathUtils::Status::NumericalError);
  EXPECT_FALSE(aDeterminant.Determinant.has_value());
}

TEST(MathLin_Gauss_Test, IndependentlyScaledRowsRemainSolvable)
{
  MathUtils_Matrix aA(size_t{2}, size_t{2}, 0.0);
  aA.ChangeAt(0, 0) = 1.0e20;
  aA.ChangeAt(1, 1) = 1.0;
  MathUtils_Vector aB(size_t{2});
  aB.ChangeAt(0) = 1.0e20;
  aB.ChangeAt(1) = 1.0;

  const MathUtils::LinearResult aResult = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_DOUBLE_EQ(aResult.Solution->At(0), 1.0);
  EXPECT_DOUBLE_EQ(aResult.Solution->At(1), 1.0);
}

TEST(MathLin_Gauss_Test, ThreeByThreeDeterminantAndInverse)
{
  constexpr double THE_A[3][3] = {{4.0, -1.0, 2.0}, {0.5, 3.0, -0.75}, {-2.0, 1.0, 5.0}};
  constexpr double THE_EXPECTED_INVERSE[3][3] = {
    {0.20454545454545453, 0.090909090909090912, -0.068181818181818177},
    {-0.012987012987012986, 0.31168831168831168, 0.051948051948051945},
    {0.084415584415584416, -0.025974025974025972, 0.16233766233766234}};
  MathUtils_Matrix aA(size_t{3}, size_t{3});
  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t j = 0; j < 3; ++j)
    {
      aA.ChangeAt(i, j) = THE_A[i][j];
    }
  }

  const MathUtils::InverseResult aResult = MathLin::Invert(aA);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Inverse.has_value());
  ASSERT_TRUE(aResult.Determinant.has_value());
  EXPECT_NEAR(*aResult.Determinant, 77.0, 1.0e-13);

  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t j = 0; j < 3; ++j)
    {
      EXPECT_NEAR(aResult.Inverse->At(i, j), THE_EXPECTED_INVERSE[i][j], 1.0e-13);
      double aResidual = i == j ? -1.0 : 0.0;
      for (size_t k = 0; k < 3; ++k)
      {
        aResidual += aA.At(i, k) * aResult.Inverse->At(k, j);
      }
      EXPECT_NEAR(aResidual, 0.0, 1.0e-13);
    }
  }
}

TEST(MathLin_Crout_Test, MismatchedBoundsFactorAndSolve)
{
  MathUtils_Matrix aA(-1, 1, 4, 6);
  const double     aValues[3][3] = {{4.0, 1.0, 1.0}, {1.0, 3.0, 0.5}, {1.0, 0.5, 2.0}};
  for (int i = 0; i < 3; ++i)
  {
    for (int j = 0; j < 3; ++j)
    {
      aA(-1 + i, 4 + j) = aValues[i][j];
    }
  }
  MathUtils_Vector aB(10, 12);
  for (int i = 0; i < 3; ++i)
  {
    aB(10 + i) = aValues[i][0] + 2.0 * aValues[i][1] - aValues[i][2];
  }
  const MathLin::CroutResult aFactor = MathLin::Crout(aA);
  ASSERT_TRUE(aFactor.IsDone());
  for (int i = 0; i < 3; ++i)
  {
    for (int j = 0; j < 3; ++j)
    {
      double aValue = 0.0;
      for (int k = 0; k < 3; ++k)
      {
        const double aLik = i >= k ? aFactor.L->At(i, k) : 0.0;
        const double aLjk = j >= k ? aFactor.L->At(j, k) : 0.0;
        aValue += aLik * aFactor.D->At(k) * aLjk;
      }
      EXPECT_NEAR(aValue, aValues[i][j], 1.0e-12);
    }
  }
  const MathUtils::LinearResult aSolve = MathLin::SolveCrout(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_EQ(aSolve.Solution->Lower(), 0);
  EXPECT_NEAR(aSolve.Solution->At(0), 1.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(1), 2.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(2), -1.0, 1.0e-12);
}

TEST(MathLin_Crout_Test, SymmetricIndefiniteUsesLowerTriangle)
{
  MathUtils_Matrix aMatrix(size_t{2}, size_t{2}, 0.0);
  aMatrix.ChangeAt(0, 0) = 1.0;
  aMatrix.ChangeAt(1, 0) = 2.0;
  aMatrix.ChangeAt(1, 1) = 1.0;
  aMatrix.ChangeAt(0, 1) = std::numeric_limits<double>::quiet_NaN();

  const MathUtils::InverseResult aResult = MathLin::InvertCrout(aMatrix);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Inverse.has_value());
  EXPECT_NEAR(aResult.Inverse->At(0, 0), -1.0 / 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Inverse->At(0, 1), 2.0 / 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Inverse->At(1, 0), 2.0 / 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Inverse->At(1, 1), -1.0 / 3.0, THE_TOLERANCE);
}

TEST(MathLin_Crout_Test, ScalingAndDeterminantOverflowDoNotInvalidateResults)
{
  MathUtils_Matrix aScaled(size_t{2}, size_t{2}, 0.0);
  aScaled.ChangeAt(0, 0) = 1.0e20;
  aScaled.ChangeAt(1, 1) = 1.0;
  MathUtils_Vector aB(size_t{2});
  aB.ChangeAt(0)                             = 1.0e20;
  aB.ChangeAt(1)                             = 1.0;
  const MathUtils::LinearResult aScaledSolve = MathLin::SolveCrout(aScaled, aB);
  ASSERT_TRUE(aScaledSolve.IsDone());
  EXPECT_DOUBLE_EQ(aScaledSolve.Solution->At(0), 1.0);
  EXPECT_DOUBLE_EQ(aScaledSolve.Solution->At(1), 1.0);

  MathUtils_Matrix anOverflow(size_t{2}, size_t{2}, 0.0);
  anOverflow.ChangeAt(0, 0)                = 1.0e200;
  anOverflow.ChangeAt(1, 1)                = 1.0e200;
  const MathUtils::InverseResult anInverse = MathLin::InvertCrout(anOverflow);
  ASSERT_TRUE(anInverse.IsDone());
  ASSERT_TRUE(anInverse.Inverse.has_value());
  EXPECT_DOUBLE_EQ(anInverse.Inverse->At(0, 0), 1.0e-200);
  EXPECT_DOUBLE_EQ(anInverse.Inverse->At(1, 1), 1.0e-200);
  EXPECT_FALSE(anInverse.Determinant.has_value());
}

TEST(MathLin_Crout_Test, SymmetricPositiveDefinite_3x3)
{
  const MathUtils_Matrix     aA = CreateMatrix(3, 3, {4.0, 2.0, 1.0, 2.0, 3.0, 0.5, 1.0, 0.5, 2.0});
  const MathLin::CroutResult aCrout = MathLin::Crout(aA);
  ASSERT_TRUE(aCrout.IsDone());

  const MathUtils::LinearResult aSolve = MathLin::SolveCrout(aCrout, CreateVector({7.0, 5.5, 3.5}));
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < 3; ++i)
  {
    EXPECT_NEAR(aSolve.Solution->At(i), 1.0, 1.0e-10);
  }
}

TEST(MathLin_Crout_Test, IdentitySolveAndInverse)
{
  const MathLin::CroutResult aCrout = MathLin::Crout(CreateIdentity(3));
  ASSERT_TRUE(aCrout.IsDone());

  const MathUtils::LinearResult aSolve = MathLin::SolveCrout(aCrout, CreateVector({5.0, 7.0, 9.0}));
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 5.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(1), 7.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(2), 9.0, 1.0e-12);

  const MathUtils::InverseResult anInverse = MathLin::InvertCrout(aCrout);
  ASSERT_TRUE(anInverse.IsDone());
  for (size_t i = 0; i < 3; ++i)
  {
    EXPECT_NEAR(anInverse.Inverse->At(i, i), 1.0, 1.0e-12);
  }

  const MathUtils::LinearResult aSecond =
    MathLin::SolveCrout(aCrout, CreateVector({1.0, 2.0, 3.0}));
  ASSERT_TRUE(aSecond.IsDone());
  EXPECT_EQ(aSecond.Solution->Length(), 3);
}

TEST(MathLin_Crout_Test, DiagonalSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {2.0, 0.0, 0.0, 0.0, 3.0, 0.0, 0.0, 0.0, 4.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveCrout(aA, CreateVector({4.0, 9.0, 12.0}));
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 2.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(1), 3.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(2), 3.0, 1.0e-12);
}

TEST(MathLin_Crout_Test, RankOneMatrixIsSingular)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {1.0, 2.0, 3.0, 2.0, 4.0, 6.0, 3.0, 6.0, 9.0});

  const MathLin::CroutResult aCrout = MathLin::Crout(aA);
  EXPECT_EQ(aCrout.Status, MathUtils::Status::Singular);
  EXPECT_EQ(MathLin::InvertCrout(aCrout).Status, MathUtils::Status::Singular);
}

TEST(MathLin_Crout_Test, NonSquareMatrixIsInvalidInput)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 3, {1.0, 2.0, 3.0, 4.0, 5.0, 6.0});

  EXPECT_EQ(MathLin::Crout(aA).Status, MathUtils::Status::InvalidInput);
}

TEST(MathLin_Crout_Test, SymmetricFourByFourResidual)
{
  const MathUtils_Matrix aA = CreateMatrix(
    4,
    4,
    {10.0, 1.0, 2.0, 3.0, 1.0, 10.0, 1.0, 4.0, 2.0, 1.0, 10.0, 1.0, 3.0, 4.0, 1.0, 10.0});
  const MathUtils_Vector aB = CreateVector({16.0, 16.0, 14.0, 18.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveCrout(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());

  double aResidualSq = 0.0;
  for (size_t i = 0; i < 4; ++i)
  {
    double aResidual = -aB.At(i);
    for (size_t j = 0; j < 4; ++j)
    {
      aResidual += aA.At(i, j) * aSolve.Solution->At(j);
    }
    aResidualSq += aResidual * aResidual;
  }
  EXPECT_LT(aResidualSq, 1.0e-20);
}

TEST(MathLin_Crout_Test, NonDefaultBoundsGivePositiveSolution)
{
  MathUtils_Matrix aA(2, 4, 3, 5);
  aA(2, 3) = 4.0;
  aA(2, 4) = 2.0;
  aA(2, 5) = 1.0;
  aA(3, 3) = 2.0;
  aA(3, 4) = 3.0;
  aA(3, 5) = 0.5;
  aA(4, 3) = 1.0;
  aA(4, 4) = 0.5;
  aA(4, 5) = 2.0;

  MathUtils_Vector aB(2, 4);
  aB(2) = 7.0;
  aB(3) = 5.5;
  aB(4) = 3.5;

  const MathUtils::LinearResult aSolve = MathLin::SolveCrout(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < 3; ++i)
  {
    EXPECT_NEAR(aSolve.Solution->At(i), 1.0, 1.0e-10);
  }
}

TEST(MathLin_Householder_Test, SolveQRMultiple_ReturnsFullMatrix)
{
  MathUtils_Matrix aA(1, 3, 1, 2);
  aA(1, 1) = 1.0;
  aA(1, 2) = 2.0;
  aA(2, 1) = 3.0;
  aA(2, 2) = 1.0;
  aA(3, 1) = -1.0;
  aA(3, 2) = 1.0;

  MathUtils_Matrix aXExpected(1, 2, 1, 2);
  aXExpected(1, 1) = 2.0;
  aXExpected(2, 1) = -1.0;
  aXExpected(1, 2) = -0.5;
  aXExpected(2, 2) = 3.0;

  const MathUtils_Matrix aB = MatMul(aA, aXExpected);

  auto aResult = MathLin::SolveQRMultiple(aA, aB);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solutions.has_value());

  const MathUtils_Matrix& aX = *aResult.Solutions;
  for (size_t i = 0; i < aX.RowSize(); ++i)
  {
    for (size_t j = 0; j < aX.ColSize(); ++j)
    {
      EXPECT_NEAR(aX.At(i, j), aXExpected.At(i, j), THE_TOLERANCE);
    }
  }

  const MathUtils_Matrix aCheckB = MatMul(aA, aX);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      EXPECT_NEAR(aCheckB(i, j), aB(i, j), THE_TOLERANCE);
    }
  }
}

TEST(MathLin_Householder_Test, SolveQRMultiple_DimensionMismatch)
{
  MathUtils_Matrix aA(1, 3, 1, 2, 0.0);
  aA(1, 1) = 1.0;
  aA(2, 2) = 1.0;

  MathUtils_Matrix aBWrong(1, 2, 1, 2, 0.0);
  auto             aResult = MathLin::SolveQRMultiple(aA, aBWrong);
  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
}

// ============================================================================
// Householder QR tests
// ============================================================================

TEST(MathLin_Householder_Test, BasicQR_2x2)
{
  MathUtils_Matrix aMat(1, 2, 1, 2);
  aMat(1, 1) = 1.0;
  aMat(1, 2) = 2.0;
  aMat(2, 1) = 3.0;
  aMat(2, 2) = 4.0;

  auto aResult = MathLin::QR(aMat);

  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Matrix& aQ = *aResult.Q;
  const MathUtils_Matrix& aR = *aResult.R;

  // Check Q is orthogonal: Q * Q^T = I
  MathUtils_Matrix aQQt = MatMul(aQ, Transpose(aQ));
  for (int i = 1; i <= 2; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      double aExpected = (i == j) ? 1.0 : 0.0;
      EXPECT_NEAR(aQQt(i, j), aExpected, THE_TOLERANCE);
    }
  }

  // Check R is upper triangular
  EXPECT_NEAR(aR.At(1, 0), 0.0, THE_TOLERANCE);

  // Check Q * R = A
  MathUtils_Matrix aQR = MatMul(aQ, aR);
  for (int i = 1; i <= 2; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      EXPECT_NEAR(aQR(i, j), aMat(i, j), THE_TOLERANCE);
    }
  }
}

TEST(MathLin_Householder_Test, SolveSystem)
{
  MathUtils_Matrix aMat(1, 2, 1, 2);
  aMat(1, 1) = 3.0;
  aMat(1, 2) = 1.0;
  aMat(2, 1) = 1.0;
  aMat(2, 2) = 2.0;

  MathUtils_Vector aB(1, 2);
  aB(1) = 9.0;
  aB(2) = 8.0;

  auto aResult = MathLin::SolveQR(aMat, aB);

  ASSERT_TRUE(aResult.IsDone());

  // Check solution: Ax = b
  const MathUtils_Vector& aX      = *aResult.Solution;
  double                  aCheck1 = aMat(1, 1) * aX.At(0) + aMat(1, 2) * aX.At(1);
  double                  aCheck2 = aMat(2, 1) * aX.At(0) + aMat(2, 2) * aX.At(1);

  EXPECT_NEAR(aCheck1, aB(1), THE_TOLERANCE);
  EXPECT_NEAR(aCheck2, aB(2), THE_TOLERANCE);
}

TEST(MathLin_Householder_Test, Overdetermined)
{
  // 3x2 system (overdetermined)
  MathUtils_Matrix aMat(1, 3, 1, 2);
  aMat(1, 1) = 1.0;
  aMat(1, 2) = 1.0;
  aMat(2, 1) = 1.0;
  aMat(2, 2) = 2.0;
  aMat(3, 1) = 1.0;
  aMat(3, 2) = 3.0;

  MathUtils_Vector aB(1, 3);
  aB(1) = 1.0;
  aB(2) = 2.0;
  aB(3) = 3.0;

  auto aResult = MathLin::SolveQR(aMat, aB);

  ASSERT_TRUE(aResult.IsDone());

  // This is a least squares solution
  EXPECT_EQ(aResult.Solution->Size(), 2u);
}

TEST(MathLin_Householder_Test, BoundsScalingRankAndReconstruction)
{
  MathUtils_Matrix aA(-4, -2, 3, 4);
  const double     aScale     = 1.0e150;
  aA(-4, 3)                   = 1.0 * aScale;
  aA(-4, 4)                   = 2.0 * aScale;
  aA(-3, 3)                   = 2.0 * aScale;
  aA(-3, 4)                   = -1.0 * aScale;
  aA(-2, 3)                   = 3.0 * aScale;
  aA(-2, 4)                   = 1.0 * aScale;
  const MathLin::QRResult aQR = MathLin::QR(aA);
  ASSERT_TRUE(aQR.IsDone());
  EXPECT_EQ(aQR.Rank, 2);
  EXPECT_TRUE(aQR.ConditionEstimate.has_value());
  for (size_t i = 0; i < aQR.Q->RowSize(); ++i)
  {
    for (size_t j = 0; j < aQR.R->ColSize(); ++j)
    {
      double aValue = 0.0;
      for (size_t k = 0; k < aQR.Q->ColSize(); ++k)
      {
        aValue += aQR.Q->At(i, k) * aQR.R->At(k, j);
      }
      EXPECT_NEAR(aValue / aScale,
                  aA(-4 + static_cast<int>(i), 3 + static_cast<int>(j)) / aScale,
                  1.0e-12);
    }
  }

  aA(-4, 4)                                = 2.0 * aA(-4, 3);
  aA(-3, 4)                                = 2.0 * aA(-3, 3);
  aA(-2, 4)                                = 2.0 * aA(-2, 3);
  const MathLin::QRResult aRankDeficientQR = MathLin::QR(aA);
  EXPECT_EQ(aRankDeficientQR.Rank, 1);
  EXPECT_FALSE(aRankDeficientQR.ConditionEstimate.has_value());
  MathUtils_Vector aB(10, 12, 1.0);
  EXPECT_EQ(MathLin::SolveQR(aA, aB).Status, MathUtils::Status::Singular);
}

TEST(MathLin_Householder_Test, SquareSystemResidual)
{
  // det(A) = -3 and exact solution is (3, -2, 5).
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 10.0});
  const MathUtils_Vector aB = CreateVector({14.0, 32.0, 55.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveQR(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < 3; ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < 3; ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-10);
  }
}

TEST(MathLin_Householder_Test, ConsistentFourByTwoSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(4, 2, {1.0, 1.0, 1.0, 2.0, 2.0, 1.0, 1.0, 3.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveQR(aA, CreateVector({2.0, 3.0, 3.0, 4.0}));
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aSolve.Solution->At(1), 1.0, 1.0e-6);
}

TEST(MathLin_Householder_Test, SolveQRMultiple_ConsistentOverdetermined)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 2, {1.0, 0.0, 0.0, 1.0, 1.0, 1.0});
  const MathUtils_Matrix aB = CreateMatrix(3, 2, {1.0, 2.0, 3.0, 4.0, 4.0, 6.0});

  const MathLin::LinearMultipleResult aSolve = MathLin::SolveQRMultiple(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solutions->At(0, 0), 1.0, 1.0e-6);
  EXPECT_NEAR(aSolve.Solutions->At(1, 0), 3.0, 1.0e-6);
  EXPECT_NEAR(aSolve.Solutions->At(0, 1), 2.0, 1.0e-6);
  EXPECT_NEAR(aSolve.Solutions->At(1, 1), 4.0, 1.0e-6);
}

TEST(MathLin_Householder_Test, NearlyDependentColumnsAreSingular)
{
  const MathUtils_Matrix aA =
    CreateMatrix(3, 3, {1.0, 2.0, 3.0, 2.0, 4.0, 6.0 + 1.0e-15, 3.0, 6.0, 9.0 + 2.0e-15});

  EXPECT_EQ(MathLin::SolveQR(aA, CreateVector({1.0, 2.0, 3.0})).Status,
            MathUtils::Status::Singular);
}

TEST(MathLin_Householder_Test, DependentColumnsWithSmallEntriesAreSingular)
{
  // det(A) = 0; second diagonal element of R is only a rounding residual.
  const MathUtils_Matrix aA = CreateMatrix(2, 2, {1.0e-3, 1.0, 2.0e-3, 2.0});
  const MathUtils_Vector aB = CreateVector({1.0, 2.0});

  EXPECT_EQ(MathLin::QR(aA).Rank, 1u);
  EXPECT_EQ(MathLin::SolveQR(aA, aB).Status, MathUtils::Status::Singular);
  EXPECT_EQ(MathLin::SolveQR(aA, aB, 0.0).Status, MathUtils::Status::Singular);
}

TEST(MathLin_Householder_Test, ScaledColumnsKeepFullRank)
{
  for (const double aScale : {1.0e-150, 1.0e-8, 1.0, 1.0e8, 1.0e150})
  {
    SCOPED_TRACE(aScale);
    const MathUtils_Matrix aA = CreateMatrix(2, 2, {1.0, aScale, 1.0, 2.0 * aScale});

    EXPECT_EQ(MathLin::QR(aA).Rank, 2u);
    // Exact solution is (1, 1 / aScale).
    const MathUtils::LinearResult aSolve = MathLin::SolveQR(aA, CreateVector({2.0, 3.0}));
    ASSERT_TRUE(aSolve.IsDone());
    EXPECT_NEAR(aSolve.Solution->At(0), 1.0, 1.0e-12);
    EXPECT_NEAR(aSolve.Solution->At(1) * aScale, 1.0, 1.0e-12);
  }
}

TEST(MathLin_Householder_Test, DependentColumnsAreSingularAtAnyScale)
{
  for (const double aFirstScale : {1.0e-150, 1.0e-8, 1.0, 1.0e8, 1.0e150})
  {
    for (const double aSecondScale : {1.0e-150, 1.0e-8, 1.0, 1.0e8, 1.0e150})
    {
      SCOPED_TRACE(aFirstScale);
      SCOPED_TRACE(aSecondScale);
      const MathUtils_Matrix aA = CreateMatrix(3,
                                               2,
                                               {1.0 * aFirstScale,
                                                3.0 * aSecondScale,
                                                2.0 * aFirstScale,
                                                6.0 * aSecondScale,
                                                7.0 * aFirstScale,
                                                21.0 * aSecondScale});

      EXPECT_EQ(MathLin::QR(aA).Rank, 1u);
      EXPECT_EQ(MathLin::SolveQR(aA, CreateVector({1.0, 2.0, 3.0})).Status,
                MathUtils::Status::Singular);
    }
  }
}

TEST(MathLin_Householder_Test, LeastSquaresRankFollowsColumnDirections)
{
  // Columns are (1, 1, 1) and aScale * (1, 2, 3): fit of (2, 3, 4) is (1, 1 / aScale).
  for (const double aScale : {1.0e-8, 1.0e8})
  {
    SCOPED_TRACE(aScale);
    const MathUtils_Matrix aFull =
      CreateMatrix(3, 2, {1.0, aScale, 1.0, 2.0 * aScale, 1.0, 3.0 * aScale});
    const MathLin::LeastSquaresResult aFit =
      MathLin::LeastSquares(aFull, CreateVector({2.0, 3.0, 4.0}));
    ASSERT_TRUE(aFit.IsDone());
    EXPECT_EQ(aFit.Rank, 2u);
    EXPECT_NEAR(aFit.Solution->At(0), 1.0, 1.0e-12);
    EXPECT_NEAR(aFit.Solution->At(1) * aScale, 1.0, 1.0e-12);

    const MathUtils_Matrix aDeficient = CreateMatrix(3, 2, {1.0, aScale, 1.0, aScale, 1.0, aScale});
    EXPECT_EQ(MathLin::LeastSquares(aDeficient, CreateVector({2.0, 3.0, 4.0})).Status,
              MathUtils::Status::Singular);
  }
}

TEST(MathLin_Householder_Test, IdentitySystem)
{
  const MathUtils::LinearResult aSolve =
    MathLin::SolveQR(CreateIdentity(3), CreateVector({5.0, 7.0, 9.0}));
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 5.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(1), 7.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(2), 9.0, Precision::Confusion());
}

TEST(MathLin_Householder_Test, VectorAndMatrixRightHandSidesAreAccepted)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 2, {1.0, 2.0, 3.0, 4.0, 5.0, 6.0});

  const auto aSingle = MathLin::SolveQR(aA, CreateVector({1.0, 2.0, 3.0}));
  ASSERT_TRUE(aSingle.IsDone());
  EXPECT_NEAR(aSingle.Solution->At(0), 0.0, 1.0e-12);
  EXPECT_NEAR(aSingle.Solution->At(1), 0.5, 1.0e-12);

  const auto aMultiple =
    MathLin::SolveQRMultiple(aA, CreateMatrix(3, 2, {1.0, 4.0, 2.0, 5.0, 3.0, 6.0}));
  ASSERT_TRUE(aMultiple.IsDone());
  EXPECT_NEAR(aMultiple.Solutions->At(0, 0), 0.0, 1.0e-12);
  EXPECT_NEAR(aMultiple.Solutions->At(1, 0), 0.5, 1.0e-12);
  EXPECT_NEAR(aMultiple.Solutions->At(0, 1), -3.0, 1.0e-12);
  EXPECT_NEAR(aMultiple.Solutions->At(1, 1), 3.5, 1.0e-12);
}

TEST(MathLin_Householder_Test, AbsolutePivotLimit_RejectsTinyMatrix)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 2, {1.0e-25, 0.0, 0.0, 1.0e-25});

  EXPECT_EQ(MathLin::SolveQR(aA, CreateVector({1.0, 2.0}), 1.0e-15, 1.0e-10).Status,
            MathUtils::Status::Singular);
}

TEST(MathLin_Householder_Test, ConsistentThreeByTwoSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 2, {2.0, 1.0, 1.0, 1.0, 1.0, 2.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveQR(aA, CreateVector({5.0, 3.0, 4.0}));
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 2.0, 1.0e-10);
  EXPECT_NEAR(aSolve.Solution->At(1), 1.0, 1.0e-10);
}

TEST(MathLin_Householder_Test, ConsistentLineFit)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 2, {1.0, 1.0, 1.0, 2.0, 1.0, 3.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveQR(aA, CreateVector({2.0, 3.0, 4.0}));
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aSolve.Solution->At(1), 1.0, THE_TOLERANCE);
}

// ============================================================================
// Jacobi eigenvalue tests
// ============================================================================

TEST(MathLin_Jacobi_Test, Eigenvalues_Diagonal)
{
  MathUtils_Matrix aMat(1, 3, 1, 3, 0.0);
  aMat(1, 1) = 3.0;
  aMat(2, 2) = 1.0;
  aMat(3, 3) = 2.0;

  auto aResult = MathLin::Jacobi(aMat, true);

  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Vector& aEigenVals = *aResult.EigenValues;

  // Eigenvalues of diagonal matrix are the diagonal elements
  // Sorted in descending order
  EXPECT_NEAR(aEigenVals.At(0), 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aEigenVals.At(1), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aEigenVals.At(2), 1.0, THE_TOLERANCE);
}

TEST(MathLin_Jacobi_Test, Eigenvalues_Symmetric)
{
  MathUtils_Matrix aMat(1, 2, 1, 2);
  aMat(1, 1) = 3.0;
  aMat(1, 2) = 1.0;
  aMat(2, 1) = 1.0;
  aMat(2, 2) = 3.0;

  auto aResult = MathLin::Jacobi(aMat, true);

  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Vector& aEigenVals = *aResult.EigenValues;

  // Eigenvalues are 4 and 2
  EXPECT_NEAR(aEigenVals.At(0), 4.0, THE_TOLERANCE);
  EXPECT_NEAR(aEigenVals.At(1), 2.0, THE_TOLERANCE);
}

TEST(MathLin_Jacobi_Test, DenseFourByFourSymmetricSystem)
{
  constexpr double THE_A[4][4] = {{6.0, 2.0, -1.0, 0.5},
                                  {2.0, 3.0, 0.75, -1.0},
                                  {-1.0, 0.75, 4.0, 1.5},
                                  {0.5, -1.0, 1.5, 2.0}};
  MathUtils_Matrix aA(size_t{4}, size_t{4});
  for (size_t i = 0; i < 4; ++i)
  {
    for (size_t j = 0; j < 4; ++j)
    {
      aA.ChangeAt(i, j) = THE_A[i][j];
    }
  }

  const MathUtils::EigenResult aResult = MathLin::Jacobi(aA, true);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.EigenValues.has_value());
  ASSERT_TRUE(aResult.EigenVectors.has_value());

  constexpr double THE_EXPECTED_EIGENVALUES[4] = {7.1223130768175151,
                                                  4.7817499346384418,
                                                  3.0874669645313992,
                                                  0.0084700240126456498};
  for (size_t j = 0; j < 4; ++j)
  {
    const double anEigenvalue = aResult.EigenValues->At(j);
    EXPECT_NEAR(anEigenvalue, THE_EXPECTED_EIGENVALUES[j], 1.0e-11);
    double aResidualSq = 0.0;
    double aNormSq     = 0.0;
    for (size_t i = 0; i < 4; ++i)
    {
      double aResidual = -anEigenvalue * aResult.EigenVectors->At(i, j);
      for (size_t k = 0; k < 4; ++k)
      {
        aResidual += aA.At(i, k) * aResult.EigenVectors->At(k, j);
      }
      aResidualSq += aResidual * aResidual;
      aNormSq += aResult.EigenVectors->At(i, j) * aResult.EigenVectors->At(i, j);
    }
    EXPECT_NEAR(std::sqrt(aResidualSq), 0.0, 1.0e-11);
    EXPECT_NEAR(aNormSq, 1.0, 1.0e-12);
  }
}

TEST(MathLin_Jacobi_Test, EigenvectorsOrthogonal)
{
  MathUtils_Matrix aMat = CreateSPD(3);

  auto aResult = MathLin::Jacobi(aMat, false);

  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Matrix& aV = *aResult.EigenVectors;

  // Eigenvectors should be orthogonal: V^T * V = I
  MathUtils_Matrix aVtV = MatMul(Transpose(aV), aV);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      double aExpected = (i == j) ? 1.0 : 0.0;
      EXPECT_NEAR(aVtV(i, j), aExpected, 1.0e-8);
    }
  }
}

TEST(MathLin_Jacobi_Test, Decomposition_ReconstructsTheMatrix)
{
  MathUtils_Matrix aMat = CreateSPD(3);

  auto aResult = MathLin::Jacobi(aMat);

  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Vector& aD = *aResult.EigenValues;
  const MathUtils_Matrix& aV = *aResult.EigenVectors;

  // Reconstruct: A = V * D * V^T
  MathUtils_Matrix aDiag(1, 3, 1, 3, 0.0);
  for (size_t i = 0; i < aD.Size(); ++i)
  {
    aDiag.ChangeAt(i, i) = aD.At(i);
  }

  MathUtils_Matrix aVD            = MatMul(aV, aDiag);
  MathUtils_Matrix aReconstructed = MatMul(aVD, Transpose(aV));

  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      EXPECT_NEAR(aReconstructed(i, j), aMat(i, j), 1.0e-8);
    }
  }
}

TEST(MathLin_Jacobi_Test, MatrixPower_SquareRoot)
{
  MathUtils_Matrix aMat = CreateSPD(2);

  auto aSqrt = MathLin::MatrixPower(aMat, 0.5);

  ASSERT_TRUE(aSqrt.has_value());

  // sqrt(A) * sqrt(A) = A
  MathUtils_Matrix aCheck = MatMul(*aSqrt, *aSqrt);

  for (int i = 1; i <= 2; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      EXPECT_NEAR(aCheck(i, j), aMat(i, j), 1.0e-8);
    }
  }
}

TEST(MathLin_Jacobi_Test, MismatchedBounds)
{
  MathUtils_Matrix aA(-1, 0, 5, 6);
  aA(-1, 5)                           = 3.0e200;
  aA(-1, 6)                           = 1.0e200;
  aA(0, 5)                            = 1.0e200;
  aA(0, 6)                            = 3.0e200;
  const MathUtils::EigenResult aEigen = MathLin::Jacobi(aA);
  ASSERT_TRUE(aEigen.IsDone());
  EXPECT_NEAR(aEigen.EigenValues->At(0) / 1.0e200, 4.0, 1.0e-12);
  EXPECT_NEAR(aEigen.EigenValues->At(1) / 1.0e200, 2.0, 1.0e-12);
  const std::optional<MathUtils_Matrix> aSqrt = MathLin::MatrixPower(aA, 0.5);
  ASSERT_TRUE(aSqrt.has_value());
  EXPECT_EQ(aSqrt->LowerRow(), 0);
  EXPECT_EQ(aSqrt->LowerCol(), 0);
}

TEST(MathLin_Jacobi_Test, SubnormalScalingAndInvalidMatrixPowers)
{
  constexpr double aSubnormal = std::numeric_limits<double>::denorm_min();
  MathUtils_Matrix aMatrix(size_t{1}, size_t{1}, aSubnormal);

  const MathUtils::EigenResult aEigen = MathLin::Jacobi(aMatrix);
  ASSERT_TRUE(aEigen.IsDone()) << "status=" << static_cast<int>(aEigen.Status)
                               << ", rows=" << aMatrix.RowSize() << ", cols=" << aMatrix.ColSize();
  EXPECT_EQ(aEigen.EigenValues->At(0), aSubnormal);

  const MathLin::SVDResult aSVD = MathLin::SVD(aMatrix);
  ASSERT_TRUE(aSVD.IsDone());
  EXPECT_EQ(aSVD.SingularValues->At(0), aSubnormal);

  aMatrix.ChangeAt(0, 0) = std::numeric_limits<double>::max();
  EXPECT_FALSE(MathLin::MatrixPower(aMatrix, 2.0).has_value());
  aMatrix.ChangeAt(0, 0) = 0.0;
  EXPECT_FALSE(MathLin::MatrixPower(aMatrix, -0.5).has_value());
}

TEST(MathLin_Jacobi_Test, Eigenvalues_Identity)
{
  const MathUtils::EigenResult aResult = MathLin::Jacobi(CreateIdentity(3));
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.EigenValues->Size(), 3u);
  for (size_t i = 0; i < 3; ++i)
  {
    EXPECT_NEAR(aResult.EigenValues->At(i), 1.0, 1.0e-10);
  }
}

TEST(MathLin_Jacobi_Test, Eigenvalues_DiagonalAreSorted)
{
  const MathUtils::EigenResult aResult =
    MathLin::Jacobi(CreateMatrix(3, 3, {5.0, 0.0, 0.0, 0.0, 3.0, 0.0, 0.0, 0.0, 7.0}));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.EigenValues->At(0), 7.0, 1.0e-10);
  EXPECT_NEAR(aResult.EigenValues->At(1), 5.0, 1.0e-10);
  EXPECT_NEAR(aResult.EigenValues->At(2), 3.0, 1.0e-10);
}

TEST(MathLin_Jacobi_Test, EigenpairsSatisfyDefinition_2x2)
{
  const MathUtils_Matrix       aA      = CreateMatrix(2, 2, {4.0, 2.0, 2.0, 1.0});
  const MathUtils::EigenResult aResult = MathLin::Jacobi(aA);
  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Matrix& aV = *aResult.EigenVectors;
  for (size_t j = 0; j < 2; ++j)
  {
    const double aLambda = aResult.EigenValues->At(j);
    for (size_t i = 0; i < 2; ++i)
    {
      const double aAv = aA.At(i, 0) * aV.At(0, j) + aA.At(i, 1) * aV.At(1, j);
      EXPECT_NEAR(aAv, aLambda * aV.At(i, j), 1.0e-10);
    }
  }
}

TEST(MathLin_Jacobi_Test, PositiveDefiniteTracePreserved_4x4)
{
  const MathUtils_Matrix aA =
    CreateMatrix(4,
                 4,
                 {4.0, 1.0, 0.5, 0.2, 1.0, 5.0, 1.5, 0.3, 0.5, 1.5, 6.0, 2.0, 0.2, 0.3, 2.0, 3.0});

  const MathUtils::EigenResult aResult = MathLin::Jacobi(aA);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.EigenValues->Size(), 4u);

  double aSum = 0.0;
  for (size_t i = 0; i < 4; ++i)
  {
    EXPECT_GT(aResult.EigenValues->At(i), 0.0) << i;
    aSum += aResult.EigenValues->At(i);
  }
  EXPECT_NEAR(aSum, 4.0 + 5.0 + 6.0 + 3.0, 1.0e-10);
}

TEST(MathLin_Jacobi_Test, SingleElementMatrix)
{
  const MathUtils::EigenResult aResult = MathLin::Jacobi(CreateMatrix(1, 1, {42.0}));
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_EQ(aResult.EigenValues->Size(), 1u);
  EXPECT_NEAR(aResult.EigenValues->At(0), 42.0, 1.0e-12);
  EXPECT_NEAR(aResult.EigenVectors->At(0, 0), 1.0, 1.0e-12);
}

TEST(MathLin_Jacobi_Test, NonSquareMatrixHasNoResult)
{
  const MathUtils::EigenResult aInvalid =
    MathLin::Jacobi(CreateMatrix(2, 3, {1.0, 2.0, 3.0, 4.0, 5.0, 6.0}));
  EXPECT_EQ(aInvalid.Status, MathUtils::Status::InvalidInput);
  EXPECT_FALSE(aInvalid.EigenValues.has_value());
  EXPECT_FALSE(aInvalid.EigenVectors.has_value());

  EXPECT_TRUE(MathLin::Jacobi(CreateMatrix(2, 2, {1.0, 0.5, 0.5, 2.0})).IsDone());
}

TEST(MathLin_Jacobi_Test, EigenvectorsOfDistinctValuesAreOrthogonal)
{
  const MathUtils::EigenResult aResult =
    MathLin::Jacobi(CreateMatrix(3, 3, {6.0, 2.0, 1.0, 2.0, 3.0, 1.0, 1.0, 1.0, 1.0}));
  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Vector& aValues = *aResult.EigenValues;
  const MathUtils_Matrix& aV      = *aResult.EigenVectors;
  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t j = i + 1; j < 3; ++j)
    {
      if (std::abs(aValues.At(i) - aValues.At(j)) > 1.0e-10)
      {
        const double aDot =
          aV.At(0, i) * aV.At(0, j) + aV.At(1, i) * aV.At(1, j) + aV.At(2, i) * aV.At(2, j);
        EXPECT_NEAR(aDot, 0.0, 1.0e-10) << i << " " << j;
      }
    }
  }
}

TEST(MathLin_Jacobi_Test, EigenvectorsAreNormalized)
{
  const MathUtils::EigenResult aResult =
    MathLin::Jacobi(CreateMatrix(3, 3, {2.0, 1.0, 0.0, 1.0, 2.0, 1.0, 0.0, 1.0, 2.0}));
  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Matrix& aV = *aResult.EigenVectors;
  for (size_t j = 0; j < 3; ++j)
  {
    const double aNorm =
      std::sqrt(aV.At(0, j) * aV.At(0, j) + aV.At(1, j) * aV.At(1, j) + aV.At(2, j) * aV.At(2, j));
    EXPECT_NEAR(aNorm, 1.0, 1.0e-10) << j;
  }
}

TEST(MathLin_Jacobi_Test, Eigenvalues_Tridiagonal_3x3)
{
  const MathUtils::EigenResult aResult =
    MathLin::Jacobi(CreateMatrix(3, 3, {3.0, 1.0, 0.0, 1.0, 3.0, 1.0, 0.0, 1.0, 3.0}), true);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.EigenValues->At(0), 3.0 + std::sqrt(2.0), THE_TOLERANCE);
  EXPECT_NEAR(aResult.EigenValues->At(1), 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.EigenValues->At(2), 3.0 - std::sqrt(2.0), THE_TOLERANCE);
}

// ============================================================================
// Least squares tests
// ============================================================================

TEST(MathLin_LeastSquares_Test, SquareSystem)
{
  MathUtils_Matrix aMat(1, 2, 1, 2);
  aMat(1, 1) = 3.0;
  aMat(1, 2) = 1.0;
  aMat(2, 1) = 1.0;
  aMat(2, 2) = 2.0;

  MathUtils_Vector aB(1, 2);
  aB(1) = 9.0;
  aB(2) = 8.0;

  auto aResult = MathLin::LeastSquares(aMat, aB, MathLin::LeastSquaresMethod::QR);

  ASSERT_TRUE(aResult.IsDone());

  // For square systems, residual should be near zero
  EXPECT_LT(*aResult.Residual, THE_TOLERANCE);
}

TEST(MathLin_LeastSquares_Test, Overdetermined)
{
  // 4x2 overdetermined system
  MathUtils_Matrix aMat(1, 4, 1, 2);
  aMat(1, 1) = 1.0;
  aMat(1, 2) = 1.0;
  aMat(2, 1) = 1.0;
  aMat(2, 2) = 2.0;
  aMat(3, 1) = 1.0;
  aMat(3, 2) = 3.0;
  aMat(4, 1) = 1.0;
  aMat(4, 2) = 4.0;

  // Perfect line: y = 1 + x
  MathUtils_Vector aB(1, 4);
  aB(1) = 2.0;
  aB(2) = 3.0;
  aB(3) = 4.0;
  aB(4) = 5.0;

  auto aResult = MathLin::LeastSquares(aMat, aB, MathLin::LeastSquaresMethod::QR);

  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Vector& aX = *aResult.Solution;

  // Solution should be approximately [1, 1] (intercept=1, slope=1)
  EXPECT_NEAR(aX.At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aX.At(1), 1.0, THE_TOLERANCE);

  // Residual should be near zero for consistent system
  EXPECT_LT(*aResult.Residual, THE_TOLERANCE);
}

TEST(MathLin_LeastSquares_Test, NoisyQuadraticFit)
{
  constexpr double THE_A[7][3] = {{1.0, -2.0, 4.0},
                                  {1.0, -1.0, 1.0},
                                  {1.0, -0.25, 0.0625},
                                  {1.0, 0.5, 0.25},
                                  {1.0, 1.0, 1.0},
                                  {1.0, 1.75, 3.0625},
                                  {1.0, 2.5, 6.25}};
  constexpr double THE_B[7]    = {7.1, 2.4, 0.85, 1.2, 2.05, 4.8, 9.7};
  MathUtils_Matrix aA(size_t{7}, size_t{3});
  MathUtils_Vector aB(size_t{7});
  for (size_t i = 0; i < 7; ++i)
  {
    aB.ChangeAt(i) = THE_B[i];
    for (size_t j = 0; j < 3; ++j)
    {
      aA.ChangeAt(i, j) = THE_A[i][j];
    }
  }

  const MathLin::LeastSquaresResult aResult =
    MathLin::LeastSquares(aA, aB, MathLin::LeastSquaresMethod::QR);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Residual.has_value());
  EXPECT_EQ(aResult.Rank, 3u);

  constexpr double THE_EXPECTED_SOLUTION[3] = {0.74941012717216748,
                                               -0.18756729578259318,
                                               1.4926750303520839};
  for (size_t i = 0; i < 3; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(i), THE_EXPECTED_SOLUTION[i], 1.0e-12);
  }
  EXPECT_NEAR(*aResult.Residual, 0.2774950969170783, 1.0e-12);

  for (size_t j = 0; j < 3; ++j)
  {
    double aNormalResidual = 0.0;
    for (size_t i = 0; i < 7; ++i)
    {
      double aRowResidual = -aB.At(i);
      for (size_t k = 0; k < 3; ++k)
      {
        aRowResidual += aA.At(i, k) * aResult.Solution->At(k);
      }
      aNormalResidual += aA.At(i, j) * aRowResidual;
    }
    EXPECT_NEAR(aNormalResidual, 0.0, 1.0e-11);
  }
}

TEST(MathLin_LeastSquares_Test, MethodComparison)
{
  MathUtils_Matrix aMat = CreateRandom(5, 3);
  MathUtils_Vector aB(1, 5);
  for (int i = 1; i <= 5; ++i)
  {
    aB(i) = static_cast<double>(i);
  }

  auto aResultNE  = MathLin::LeastSquares(aMat, aB, MathLin::LeastSquaresMethod::NormalEquations);
  auto aResultQR  = MathLin::LeastSquares(aMat, aB, MathLin::LeastSquaresMethod::QR);
  auto aResultSVD = MathLin::LeastSquares(aMat, aB, MathLin::LeastSquaresMethod::SVD);

  ASSERT_TRUE(aResultNE.IsDone());
  ASSERT_TRUE(aResultQR.IsDone());
  ASSERT_TRUE(aResultSVD.IsDone());

  // All methods should give similar results
  for (size_t i = 0; i < aResultNE.Solution->Size(); ++i)
  {
    EXPECT_NEAR(aResultNE.Solution->At(i), aResultQR.Solution->At(i), 1.0e-6);
    EXPECT_NEAR(aResultQR.Solution->At(i), aResultSVD.Solution->At(i), 1.0e-6);
  }
}

TEST(MathLin_LeastSquares_Test, WeightedLeastSquares)
{
  MathUtils_Matrix aMat(1, 3, 1, 2);
  aMat(1, 1) = 1.0;
  aMat(1, 2) = 1.0;
  aMat(2, 1) = 1.0;
  aMat(2, 2) = 2.0;
  aMat(3, 1) = 1.0;
  aMat(3, 2) = 3.0;

  MathUtils_Vector aB(1, 3);
  aB(1) = 2.0;
  aB(2) = 3.0;
  aB(3) = 4.5; // Slightly off from the line

  // Equal weights
  MathUtils_Vector aW1(1, 3, 1.0);
  auto             aResult1 = MathLin::WeightedLeastSquares(aMat, aB, aW1);

  // Higher weight on first two points
  MathUtils_Vector aW2(1, 3);
  aW2(1)        = 10.0;
  aW2(2)        = 10.0;
  aW2(3)        = 0.1;
  auto aResult2 = MathLin::WeightedLeastSquares(aMat, aB, aW2);

  ASSERT_TRUE(aResult1.IsDone());
  ASSERT_TRUE(aResult2.IsDone());

  // Weighted solution should fit first two points better
  // (Different weights should give different solutions)
  EXPECT_NE(aResult1.Solution->At(0), aResult2.Solution->At(0));
}

TEST(MathLin_LeastSquares_Test, RegularizedLeastSquares)
{
  // Ill-conditioned system
  MathUtils_Matrix aMat(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aMat(i, j) = 1.0 / (i + j - 1); // Hilbert matrix
    }
  }

  MathUtils_Vector aB(1, 3);
  aB(1) = 1.0;
  aB(2) = 0.5;
  aB(3) = 0.333;

  auto aResultNoReg = MathLin::LeastSquares(aMat, aB);
  auto aResultReg   = MathLin::RegularizedLeastSquares(aMat, aB, 0.01);

  ASSERT_TRUE(aResultNoReg.IsDone());
  ASSERT_TRUE(aResultReg.IsDone());

  // Regularized solution should have smaller norm
  double aNormNoReg = VectorNorm(*aResultNoReg.Solution);
  double aNormReg   = VectorNorm(*aResultReg.Solution);
  EXPECT_LT(aNormReg, aNormNoReg);
}

TEST(MathLin_LeastSquares_Test, ZeroRegularizationUsesSVDCutoff)
{
  MathUtils_Matrix aA(2, 2, 0.0);
  aA.ChangeAt(0, 0) = 1.0;
  aA.ChangeAt(1, 1) = std::numeric_limits<double>::epsilon();
  MathUtils_Vector aB(size_t{2}, 1.0);

  const MathLin::LeastSquaresResult aResult = MathLin::RegularizedLeastSquares(aA, aB, 0.0, 0.0);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Rank, 1u);
  EXPECT_DOUBLE_EQ(aResult.Solution->At(0), 1.0);
  EXPECT_DOUBLE_EQ(aResult.Solution->At(1), 0.0);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, PositiveRegularizationRetainsSmallSingularValues)
{
  MathUtils_Matrix aA(-1, 1, 4, 6, 0.0);
  aA.ChangeAt(0, 0) = 1.0;
  aA.ChangeAt(1, 1) = 1.0e-4;
  const MathUtils_Vector aB(8, 10, 1.0);
  constexpr double       aLambda = 1.0e-8;

  for (const double aRankTolerance : {1.0e-3, 1.0e-6})
  {
    SCOPED_TRACE(aRankTolerance);
    const MathLin::LeastSquaresResult aResult =
      MathLin::RegularizedLeastSquares(aA, aB, aLambda, aRankTolerance);
    ASSERT_TRUE(aResult.IsDone());
    ASSERT_TRUE(aResult.Solution.has_value());
    EXPECT_EQ(aResult.Rank, aRankTolerance > 1.0e-4 ? 1u : 2u);
    EXPECT_NEAR(aResult.Solution->At(0), 1.0 / (1.0 + aLambda), 1.0e-14);
    EXPECT_NEAR(aResult.Solution->At(1), 5000.0, 1.0e-10);
    EXPECT_DOUBLE_EQ(aResult.Solution->At(2), 0.0);

    // The minimizer satisfies (A^T A + lambda I) x = A^T b.
    for (size_t i = 0; i < aB.Size(); ++i)
    {
      const double aSigma = aA.At(i, i);
      EXPECT_NEAR((aSigma * aSigma + aLambda) * aResult.Solution->At(i),
                  aSigma * aB.At(i),
                  1.0e-14);
    }
  }
}

TEST(MathLin_LeastSquares_Test, NonRepresentableResidualIsNumericalError)
{
  MathUtils_Matrix aA(2, 1, 0.0);
  MathUtils_Vector aB(size_t{2}, std::numeric_limits<double>::max());

  EXPECT_EQ(MathLin::LeastSquares(aA, aB, MathLin::LeastSquaresMethod::SVD).Status,
            MathUtils::Status::NumericalError);
  EXPECT_EQ(MathLin::RegularizedLeastSquares(aA, aB, 1.0).Status,
            MathUtils::Status::NumericalError);
}

TEST(MathLin_LeastSquares_Test, ArbitraryBoundsRankAndDiagnostics)
{
  MathUtils_Matrix aA(-2, 1, 5, 6);
  for (int i = 0; i < 4; ++i)
  {
    aA(-2 + i, 5) = 1.0;
    aA(-2 + i, 6) = static_cast<double>(i);
  }
  MathUtils_Vector aB(10, 13);
  for (int i = 0; i < 4; ++i)
  {
    aB(10 + i) = 2.0 + 3.0 * i;
  }
  const MathLin::LeastSquaresResult aResult =
    MathLin::LeastSquares(aA, aB, MathLin::LeastSquaresMethod::SVD);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Solution->Lower(), 0);
  EXPECT_EQ(aResult.Rank, 2);
  ASSERT_TRUE(aResult.ConditionNumber.has_value());
  EXPECT_TRUE(std::isfinite(*aResult.ConditionNumber));
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 1.0e-12);
  EXPECT_NEAR(*aResult.Residual, 0.0, 1.0e-12);
}

TEST(MathLin_LeastSquares_Test, GCVSelectionAndInvalidInput)
{
  MathUtils_Matrix aA(1, 8, 1, 3);
  MathUtils_Vector aB(-4, 3);
  for (int i = 1; i <= 8; ++i)
  {
    const double aX = static_cast<double>(i - 1) / 7.0;
    aA(i, 1)        = 1.0;
    aA(i, 2)        = aX;
    aA(i, 3)        = aX * aX;
    aB(-5 + i)      = 1.0 + 2.0 * aX + ((i % 2 == 0) ? 0.3 : -0.3);
  }
  const std::optional<double> aLambda = MathLin::OptimalRegularization(aA, aB, 1.0e-8, 1.0e1, 30);
  ASSERT_TRUE(aLambda.has_value());
  EXPECT_TRUE(std::isfinite(*aLambda));
  EXPECT_GE(*aLambda, 1.0e-8);
  EXPECT_LE(*aLambda, 1.0e1);
  EXPECT_FALSE(MathLin::OptimalRegularization(aA, aB, -1.0, 1.0, 10).has_value());

  aB.Init(std::numeric_limits<double>::max());
  EXPECT_TRUE(MathLin::OptimalRegularization(aA, aB, 1.0e-8, 1.0e1, 30).has_value());
}

TEST(MathLin_LeastSquares_Test, OptimalRegularization_ScaledMatrix_ScalesWithTheSquare)
{
  const size_t     aM = 20;
  MathUtils_Matrix aA(aM, size_t{4});
  MathUtils_Vector aB(aM);
  for (size_t i = 0; i < aM; ++i)
  {
    const double aX = static_cast<double>(i) / (aM - 1);
    for (size_t j = 0; j < 4; ++j)
    {
      aA.ChangeAt(i, j) = std::pow(aX, static_cast<double>(j));
    }
    aB.ChangeAt(i) = std::sin(3.0 * aX) + (i % 2 == 0 ? 0.03 : -0.03);
  }
  const std::optional<double> aReference = MathLin::OptimalRegularization(aA, aB);
  ASSERT_TRUE(aReference.has_value());
  EXPECT_GT(*aReference, 0.0);
  // Powers of two, so that scaling has no rounding error.
  for (const double aScale : {std::ldexp(1.0, -20), std::ldexp(1.0, 10)})
  {
    MathUtils_Matrix aScaled(aA);
    aScaled *= aScale;
    const std::optional<double> aLambda = MathLin::OptimalRegularization(aScaled, aB);
    ASSERT_TRUE(aLambda.has_value());
    EXPECT_NEAR(*aLambda / (aScale * aScale) / *aReference, 1.0, 1.0e-12);
  }
}

TEST(MathLin_SVD_Test, NumericalRank_InvalidMatrix_HasNoValue)
{
  MathUtils_Matrix aMat(size_t{2}, size_t{2}, 0.0);
  EXPECT_EQ(MathLin::NumericalRank(aMat), std::optional<size_t>(0));
  aMat.ChangeAt(0, 0) = std::numeric_limits<double>::quiet_NaN();
  EXPECT_FALSE(MathLin::NumericalRank(aMat).has_value());
}

TEST(MathLin_Test, AbsoluteCriterionWithoutLimit_SmallPivots_AreAccepted)
{
  const MathUtils_Matrix aMat = CreateMatrix(2, 2, {1.0e-16, 0.0, 0.0, 1.0e-16});
  EXPECT_TRUE(MathLin::LU(aMat, MathLin::PivotCriterion::Absolute).IsDone());
  EXPECT_TRUE(MathLin::Invert(aMat, std::nullopt, MathLin::PivotCriterion::Absolute).IsDone());
  EXPECT_FALSE(MathLin::Invert(aMat, 1.0e-15, MathLin::PivotCriterion::Absolute).IsDone());
  const MathLin::LinearResult aFit = MathLin::Solve(aMat,
                                                    CreateVector({1.0e-16, 2.0e-16}),
                                                    std::nullopt,
                                                    MathLin::PivotCriterion::Absolute);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_DOUBLE_EQ(aFit.Solution->At(1), 2.0);
}

// ============================================================================
// Reference systems with analytic solutions
// ============================================================================

TEST(MathLin_Test, SVDSolve_NonsingularSystem)
{
  const MathUtils_Matrix aMat = CreateMatrix(3, 3, {1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 10.0});

  auto aResult = MathLin::SolveSVD(aMat, CreateVector({1.0, 2.0, 3.0}));
  ASSERT_TRUE(aResult.IsDone());

  EXPECT_NEAR(aResult.Solution->At(0), -1.0 / 3.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0 / 3.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(2), 0.0, 1.0e-8);
}

TEST(MathLin_Test, LeastSquares_ExactLineFit)
{
  const MathUtils_Matrix aMat = CreateMatrix(4, 2, {1.0, 1.0, 1.0, 2.0, 1.0, 3.0, 1.0, 4.0});

  auto aResult = MathLin::LeastSquares(aMat, CreateVector({2.0, 3.0, 4.0, 5.0}));
  ASSERT_TRUE(aResult.IsDone());

  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-8);
}

TEST(MathLin_Householder_Test, ReflectorNearFloatingPointLimit)
{
  MathUtils_Matrix aA(1, 2, 1, 2, 0.0);
  aA(1, 1) = 1.e308;
  aA(2, 2) = 1.e308;
  MathUtils_Vector aB(1, 2);
  aB(1)                       = 5.e307;
  aB(2)                       = -5.e307;
  const MathLin::QRResult aQR = MathLin::QR(aA);
  ASSERT_TRUE(aQR.IsDone());
  const MathLin::LinearResult aFit = MathLin::SolveQR(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR((*aFit.Solution)[0], 0.5, 1.e-12);
  EXPECT_NEAR((*aFit.Solution)[1], -0.5, 1.e-12);
}

TEST(MathLin_Householder_Test, ScaledMultipleRightHandSidesAndOrthogonality)
{
  for (const double aScale : {1.e-200, 1.0, 1.e200})
  {
    MathUtils_Matrix aA(-2, 1, 3, 4);
    MathUtils_Matrix aB(8, 11, -3, -2);
    for (size_t i = 0; i < 4; ++i)
    {
      aA.ChangeAt(i, 0) = aScale;
      aA.ChangeAt(i, 1) = static_cast<double>(i) * aScale;
      aB.ChangeAt(i, 0) = (2.0 + 3.0 * i) * aScale;
      aB.ChangeAt(i, 1) = (-1.0 + 0.5 * i) * aScale;
    }
    const MathLin::LinearMultipleResult aFit = MathLin::SolveQRMultiple(aA, aB);
    ASSERT_TRUE(aFit.IsDone());
    EXPECT_NEAR(aFit.Solutions->At(0, 0), 2.0, 1.e-12);
    EXPECT_NEAR(aFit.Solutions->At(1, 0), 3.0, 1.e-12);
    EXPECT_NEAR(aFit.Solutions->At(0, 1), -1.0, 1.e-12);
    EXPECT_NEAR(aFit.Solutions->At(1, 1), 0.5, 1.e-12);
    const MathLin::QRResult aQR = MathLin::QR(aA);
    ASSERT_TRUE(aQR.IsDone());
    for (size_t i = 0; i < 4; ++i)
    {
      for (size_t j = 0; j < 4; ++j)
      {
        double aDot = 0.0;
        for (size_t k = 0; k < 4; ++k)
        {
          aDot += aQR.Q->At(k, i) * aQR.Q->At(k, j);
        }
        EXPECT_NEAR(aDot, i == j ? 1.0 : 0.0, 1.e-12);
      }
    }
  }
}

TEST(MathLin_Householder_Test, TallSystemUsesDirectRightHandSideTransforms)
{
  // A full Q would need more than 3 GB for this small two-unknown problem.
  MathUtils_Matrix aA(size_t(20000), size_t(2));
  MathUtils_Vector aB(size_t(20000));
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    const double aU   = static_cast<double>(i) / aB.Size();
    aA.ChangeAt(i, 0) = 1.0;
    aA.ChangeAt(i, 1) = aU;
    aB[i]             = 2.0 - 3.0 * aU;
  }
  const MathLin::LinearResult aFit = MathLin::SolveQR(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR((*aFit.Solution)[0], 2.0, 1.e-10);
  EXPECT_NEAR((*aFit.Solution)[1], -3.0, 1.e-10);
  const MathLin::LeastSquaresResult aLeastSquares = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aLeastSquares.IsDone());
  EXPECT_EQ(aLeastSquares.Rank, 2u);
  EXPECT_NEAR((*aLeastSquares.Solution)[0], 2.0, 1.e-10);
  EXPECT_NEAR((*aLeastSquares.Solution)[1], -3.0, 1.e-10);
}

TEST(MathLin_Householder_Test, UnderflowSafeDiagonal)
{
  MathUtils_Matrix aA(1, 2, 1, 2, 0.0);
  aA(1, 1) = 1.e-200;
  aA(2, 2) = 2.e-200;
  MathUtils_Vector aB(1, 2);
  aB(1)                            = 3.e-200;
  aB(2)                            = -4.e-200;
  const MathLin::LinearResult aFit = MathLin::SolveQR(aA, aB, 0.0);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 3.0, 1.e-12);
  EXPECT_NEAR(aFit.Solution->At(1), -2.0, 1.e-12);
}

TEST(MathLin_Householder_Test, InvalidDimensionsAndNonFiniteRightHandSides)
{
  MathUtils_Matrix aA(1, 3, 1, 2, 1.0);
  MathUtils_Vector aShort(1, 2, 1.0);
  EXPECT_EQ(MathLin::SolveQR(aA, aShort).Status, MathUtils::Status::InvalidInput);
  MathUtils_Matrix aWide(1, 1, 1, 2, 1.0);
  MathUtils_Vector aOne(1, 1, 1.0);
  EXPECT_EQ(MathLin::SolveQR(aWide, aOne).Status, MathUtils::Status::InvalidInput);
  MathUtils_Vector aRhs(1, 3, 1.0);
  aRhs(2)                          = std::numeric_limits<double>::quiet_NaN();
  const MathLin::LinearResult aFit = MathLin::SolveQR(aA, aRhs);
  EXPECT_EQ(aFit.Status, MathUtils::Status::InvalidInput);
  EXPECT_FALSE(aFit.Solution.has_value());
}

TEST(MathLin_Householder_Test, VectorViewsPreserveInputAndOwnResults)
{
  MathUtils_Matrix aA(-2, 0, 4, 5, 0.0);
  aA(-2, 4) = aA(-1, 5) = 1.0;
  aA(0, 4) = aA(0, 5) = 1.0;
  MathUtils_Vector aB(7, 9);
  aB(7)                           = 2.0;
  aB(8)                           = 3.0;
  aB(9)                           = 5.0;
  MathLin::LinearResult       aQR = MathLin::SolveQR(aA, aB);
  MathLin::LeastSquaresResult aLS = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aQR.IsDone());
  ASSERT_TRUE(aLS.IsDone());
  EXPECT_DOUBLE_EQ(aB(7), 2.0);
  EXPECT_DOUBLE_EQ(aB(8), 3.0);
  EXPECT_DOUBLE_EQ(aB(9), 5.0);
  aB.Init(99.0);
  EXPECT_NEAR(aQR.Solution->At(0), 2.0, 1.e-12);
  EXPECT_NEAR(aQR.Solution->At(1), 3.0, 1.e-12);
  EXPECT_NEAR(aLS.Solution->At(0), 2.0, 1.e-12);
  EXPECT_NEAR(aLS.Solution->At(1), 3.0, 1.e-12);
  aQR.Solution->ChangeAt(0) = -1.0;
  EXPECT_NEAR(aLS.Solution->At(0), 2.0, 1.e-12);
}

TEST(MathLin_Householder_Test, ReflectorsPreserveMixedMagnitudeComponents)
{
  MathUtils_Matrix aA(1, 2, 1, 2, 0.0);
  aA(1, 1) = aA(2, 2) = 1.0;
  MathUtils_Matrix aB(-2, -1, 4, 5);
  aB(-2, 4) = aB(-1, 5) = 1.e200;
  aB(-1, 4) = aB(-2, 5)                    = 1.e-200;
  const MathLin::LinearMultipleResult aFit = MathLin::SolveQRMultiple(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  for (size_t i = 0; i < 2; ++i)
  {
    for (size_t j = 0; j < 2; ++j)
    {
      // Relative comparison detects loss of the small component in either order.
      EXPECT_NEAR(aFit.Solutions->At(i, j) / aB.At(i, j), 1.0, 1.e-14);
    }
  }
}

//==================================================================================================

TEST(MathLin_Test, SingularLUHasSpecificStatus)
{
  MathUtils_Matrix aMatrix(size_t(2), size_t(2), 0.0);
  EXPECT_EQ(MathLin::LU(aMatrix).Status, MathUtils::Status::Singular);
  aMatrix.ChangeAt(0, 0) = 1.0;
  aMatrix.ChangeAt(0, 1) = 2.0;
  aMatrix.ChangeAt(1, 0) = 2.0;
  aMatrix.ChangeAt(1, 1) = 4.0;
  EXPECT_EQ(MathLin::LU(aMatrix).Status, MathUtils::Status::Singular);
  aMatrix.ChangeAt(1, 1) = 5.0;
  EXPECT_EQ(MathLin::LU(aMatrix).Status, MathUtils::Status::OK);
}

namespace
{

//! Progress indicator that always requests a user break.
class BreakingProgress : public Message_ProgressIndicator
{
public:
  bool UserBreak() override;

protected:
  void Show(const Message_ProgressScope&, const bool) override;
};

//=================================================================================================

bool BreakingProgress::UserBreak()
{
  return true;
}

//=================================================================================================

void BreakingProgress::Show(const Message_ProgressScope&, const bool) {}

//! Symmetric matrix in skyline storage together with its dense form.
struct SkylineSample
{
  MathUtils_Vector        Values;
  MathUtils_IntegerVector RowEnds;
  MathUtils_Matrix        Dense;
};

//! Creates a diagonally dominant skyline matrix with varying row lengths and lower bound 1.
SkylineSample createSkylineSample(const int theSize)
{
  MathUtils_IntegerVector aRowEnds(1, theSize);
  int                     anEnd = 0;
  for (int i = 1; i <= theSize; ++i)
  {
    anEnd += 1 + (i * 7 + 3) % std::min(i, 5);
    aRowEnds(i) = anEnd;
  }
  MathUtils_Vector aValues(1, anEnd);
  MathUtils_Matrix aDense(1, theSize, 1, theSize, 0.0);
  int              aPosition = 1;
  for (int i = 1; i <= theSize; ++i)
  {
    const int aLength = aRowEnds(i) - (i == 1 ? 0 : aRowEnds(i - 1));
    for (int j = i - aLength + 1; j <= i; ++j, ++aPosition)
    {
      const double aValue = i == j ? 20.0 + i : std::sin(static_cast<double>(3 * i + j));
      aValues(aPosition)  = aValue;
      aDense(i, j)        = aValue;
      aDense(j, i)        = aValue;
    }
  }
  return {aValues, aRowEnds, aDense};
}

} // namespace

TEST(MathLin_Test, LUReuseSolvesSeveralRightHandSides)
{
  const MathUtils_Matrix  aMatrix = CreateRandom(7, 7);
  const MathLin::LUResult aLU     = MathLin::LU(aMatrix);
  ASSERT_TRUE(aLU.IsDone());
  for (int aCase = 1; aCase <= 3; ++aCase)
  {
    MathUtils_Vector aB(1, 7);
    for (int i = 1; i <= 7; ++i)
    {
      aB(i) = static_cast<double>((i * aCase) % 5) - 2.0;
    }
    const MathUtils::LinearResult aDirect = MathLin::Solve(aMatrix, aB);
    const MathUtils::LinearResult aReused = MathLin::Solve(aLU, aB);
    ASSERT_TRUE(aDirect.IsDone());
    ASSERT_TRUE(aReused.IsDone());
    MathUtils_Vector anInPlace(aB);
    ASSERT_EQ(MathLin::SolveInPlace(aLU, anInPlace), MathUtils::Status::OK);
    for (size_t i = 0; i < 7; ++i)
    {
      EXPECT_EQ(aReused.Solution->At(i), aDirect.Solution->At(i));
      EXPECT_EQ(anInPlace.At(i), aDirect.Solution->At(i));
    }
    const std::optional<double> aResidual =
      MathLin::Utils::ResidualNorm(aMatrix, *aReused.Solution, aB);
    ASSERT_TRUE(aResidual.has_value());
    EXPECT_NEAR(*aResidual, 0.0, THE_TOLERANCE);
  }
}

TEST(MathLin_Test, LUReuseReportsInvalidAndFailedInput)
{
  const MathLin::LUResult aLU = MathLin::LU(CreateIdentity(3));
  MathUtils_Vector        aShort(1, 2, 5.0);
  EXPECT_EQ(MathLin::SolveInPlace(aLU, aShort), MathUtils::Status::InvalidInput);
  EXPECT_EQ(aShort(1), 5.0);
  EXPECT_EQ(MathLin::Solve(aLU, aShort).Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(MathLin::SolveMultiple(aLU, CreateIdentity(2)).Status, MathUtils::Status::InvalidInput);

  const MathLin::LUResult aSingular = MathLin::LU(MathUtils_Matrix(1, 3, 1, 3, 1.0));
  MathUtils_Vector        aVector(1, 3, 5.0);
  EXPECT_EQ(MathLin::SolveInPlace(aSingular, aVector), MathUtils::Status::Singular);
  EXPECT_EQ(aVector(3), 5.0);
  EXPECT_EQ(MathLin::Solve(aSingular, aVector).Status, MathUtils::Status::Singular);
  EXPECT_EQ(MathLin::SolveMultiple(aSingular, CreateIdentity(3)).Status,
            MathUtils::Status::Singular);
  EXPECT_EQ(MathLin::Invert(aSingular).Status, MathUtils::Status::Singular);
}

TEST(MathLin_Test, InvertFromLUMatchesDirectInversion)
{
  const MathUtils_Matrix         aMatrix = CreateRandom(5, 5, 7);
  const MathUtils::InverseResult aDirect = MathLin::Invert(aMatrix);
  const MathUtils::InverseResult aReused = MathLin::Invert(MathLin::LU(aMatrix));
  ASSERT_TRUE(aDirect.IsDone());
  ASSERT_TRUE(aReused.IsDone());
  EXPECT_EQ(aReused.Determinant, aDirect.Determinant);
  for (size_t i = 0; i < 5; ++i)
  {
    for (size_t j = 0; j < 5; ++j)
    {
      EXPECT_EQ(aReused.Inverse->At(i, j), aDirect.Inverse->At(i, j));
    }
  }
}

TEST(MathLin_Test, LUUserBreakHasSpecificStatus)
{
  occ::handle<BreakingProgress> aProgress = new BreakingProgress();
  const MathLin::LUResult       aLU       = MathLin::LU(CreateSPD(4),
                                            1.0e-15,
                                            MathLin::PivotCriterion::Relative,
                                            Message_ProgressIndicator::Start(aProgress));
  EXPECT_EQ(aLU.Status, MathUtils::Status::UserAborted);
  EXPECT_FALSE(aLU.IsDone());
}

TEST(MathLin_Test, CroutReuseSolvesSeveralRightHandSides)
{
  const MathUtils_Matrix     aMatrix = CreateSPD(5);
  const MathLin::CroutResult aCrout  = MathLin::Crout(aMatrix);
  ASSERT_TRUE(aCrout.IsDone());
  for (int aCase = 1; aCase <= 2; ++aCase)
  {
    const MathUtils_Vector        aB(1, 5, static_cast<double>(aCase));
    const MathUtils::LinearResult aDirect = MathLin::SolveCrout(aMatrix, aB);
    const MathUtils::LinearResult aReused = MathLin::SolveCrout(aCrout, aB);
    ASSERT_TRUE(aDirect.IsDone());
    ASSERT_TRUE(aReused.IsDone());
    for (size_t i = 0; i < 5; ++i)
    {
      EXPECT_EQ(aReused.Solution->At(i), aDirect.Solution->At(i));
    }
  }
  EXPECT_EQ(MathLin::SolveCrout(aCrout, MathUtils_Vector(1, 4, 1.0)).Status,
            MathUtils::Status::InvalidInput);
}

TEST(MathLin_Test, CroutRowScaleCoversFullSymmetricRow)
{
  // First diagonal element is tiny, but its full symmetric row also has an element 1.
  MathUtils_Matrix aMatrix(1, 2, 1, 2, 1.0);
  aMatrix(1, 1) = 1.0e-15;
  EXPECT_EQ(MathLin::Crout(aMatrix, 1.0e-10).Status, MathUtils::Status::Singular);
  EXPECT_TRUE(MathLin::Crout(aMatrix, 1.0e-20).IsDone());
}

TEST(MathLin_Test, SVDScalingAddsNoRoundingError)
{
  // Largest element is in [1, 2), so scale is one and singular values must be exactly equal.
  MathUtils_Matrix aMatrix(size_t{3}, size_t{3});
  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t j = 0; j < 3; ++j)
    {
      aMatrix.ChangeAt(i, j) = 1.7 / static_cast<double>(i + 2 * j + 1);
    }
  }

  MathUtils_Matrix aU(aMatrix);
  MathUtils_Vector aW(size_t{3});
  MathUtils_Matrix aV(size_t{3}, size_t{3});
  ASSERT_TRUE(MathLin::SVDDetail::DecomposeInPlace(aU, aW, aV));

  const MathLin::SVDResult aResult = MathLin::SVD(aMatrix);
  ASSERT_TRUE(aResult.IsDone());

  // SVD() sorts values, so each value is searched.
  for (size_t i = 0; i < 3; ++i)
  {
    bool isFound = false;
    for (size_t j = 0; j < 3; ++j)
    {
      isFound = isFound || aResult.SingularValues->At(j) == aW.At(i);
    }
    EXPECT_TRUE(isFound) << i;
  }
}

TEST(MathLin_Test, LUAbsolutePivotLimitDependsOnScale)
{
  MathUtils_Matrix aSmall(size_t{2}, size_t{2}, 0.0);
  aSmall.ChangeAt(0, 0) = 1.0e-20;
  aSmall.ChangeAt(1, 1) = 1.0e-20;
  EXPECT_TRUE(MathLin::LU(aSmall, 1.0e-10).IsDone());
  EXPECT_EQ(MathLin::LU(aSmall, 1.0e-10, MathLin::PivotCriterion::Absolute).Status,
            MathUtils::Status::Singular);
  EXPECT_TRUE(MathLin::LU(aSmall, 1.0e-30, MathLin::PivotCriterion::Absolute).IsDone());
  // A value equal to limit is singular.
  EXPECT_EQ(MathLin::LU(aSmall, 1.0e-20, MathLin::PivotCriterion::Absolute).Status,
            MathUtils::Status::Singular);
}

TEST(MathLin_Test, LUAbsolutePivotLimitHasNoPrecisionFloor)
{
  MathUtils_Matrix aMatrix(size_t{2}, size_t{2}, 1.0);
  aMatrix.ChangeAt(1, 1) = 1.0 + std::numeric_limits<double>::epsilon();
  EXPECT_EQ(MathLin::LU(aMatrix, 0.0).Status, MathUtils::Status::Singular);
  EXPECT_TRUE(MathLin::LU(aMatrix, 0.0, MathLin::PivotCriterion::Absolute).IsDone());
}

TEST(MathLin_Test, SVDSolveKeepsSingularValueEqualToThreshold)
{
  MathUtils_Matrix aMatrix(size_t{2}, size_t{2}, 0.0);
  aMatrix.ChangeAt(0, 0) = 1.0;
  aMatrix.ChangeAt(1, 1) = 0.25;
  MathUtils_Vector aRhs(size_t{2});
  aRhs.ChangeAt(0) = 1.0;
  aRhs.ChangeAt(1) = 1.0;

  const MathLin::SVDResult aSVD = MathLin::SVD(aMatrix);
  ASSERT_TRUE(aSVD.IsDone());
  const MathUtils::LinearResult aKept = MathLin::SolveSVD(aSVD, aRhs, 0.25);
  ASSERT_TRUE(aKept.IsDone());
  EXPECT_DOUBLE_EQ(aKept.Solution->At(1), 4.0);

  const MathUtils::InverseResult anInverse = MathLin::PseudoInverse(aSVD, 0.25);
  ASSERT_TRUE(anInverse.IsDone());
  EXPECT_DOUBLE_EQ(anInverse.Inverse->At(1, 1), 4.0);
}

TEST(MathLin_Test, SVDReuseAppliesSolveToleranceIndependently)
{
  MathUtils_Matrix aMatrix(1, 2, 1, 2, 0.0);
  aMatrix(1, 1)                 = 1.0;
  aMatrix(2, 2)                 = 1.0e-8;
  const MathLin::SVDResult aSVD = MathLin::SVD(aMatrix);
  ASSERT_TRUE(aSVD.IsDone());
  const MathUtils_Vector aB(1, 2, 1.0);

  const MathUtils::LinearResult aFull = MathLin::SolveSVD(aSVD, aB, 1.0e-10);
  ASSERT_TRUE(aFull.IsDone());
  EXPECT_NEAR(aFull.Solution->At(1), 1.0e8, 1.0e-6);

  const MathUtils::LinearResult aTruncated = MathLin::SolveSVD(aSVD, aB, 1.0e-6);
  ASSERT_TRUE(aTruncated.IsDone());
  EXPECT_NEAR(aTruncated.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_EQ(aTruncated.Solution->At(1), 0.0);
  EXPECT_EQ(aSVD.Rank, size_t(2));

  const MathUtils::InverseResult anInverse = MathLin::PseudoInverse(aSVD, 1.0e-6);
  ASSERT_TRUE(anInverse.IsDone());
  EXPECT_NEAR(anInverse.Inverse->At(0, 0), 1.0, THE_TOLERANCE);
  EXPECT_EQ(anInverse.Inverse->At(1, 1), 0.0);

  EXPECT_EQ(MathLin::SolveSVD(aSVD, aB, -1.0).Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(MathLin::PseudoInverse(aSVD, -1.0).Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(MathLin::SolveSVD(aSVD, MathUtils_Vector(1, 3, 1.0)).Status,
            MathUtils::Status::InvalidInput);
}

TEST(MathLin_Test, SVDKernelReconstructsRankDeficientMatrix)
{
  MathUtils_Matrix aMatrix = CreateRandom(5, 3, 11);
  for (int i = 1; i <= 5; ++i)
  {
    aMatrix(i, 3) = aMatrix(i, 1) + aMatrix(i, 2);
  }
  MathUtils_Matrix aU(aMatrix);
  MathUtils_Vector aW(1, 3, 0.0);
  MathUtils_Matrix aV(1, 3, 1, 3, 0.0);
  ASSERT_TRUE(MathLin::SVDDetail::DecomposeInPlace(aU, aW, aV));
  for (size_t i = 0; i < 5; ++i)
  {
    for (size_t j = 0; j < 3; ++j)
    {
      double aSum = 0.0;
      for (size_t k = 0; k < 3; ++k)
      {
        EXPECT_GE(aW.At(k), 0.0);
        aSum += aU.At(i, k) * aW.At(k) * aV.At(j, k);
      }
      EXPECT_NEAR(aSum, aMatrix.At(i, j), THE_TOLERANCE);
    }
  }
}

TEST(MathLin_Test, JacobiKernelReadsOnlyUpperTriangle)
{
  MathUtils_Matrix aMatrix(1, 2, 1, 2, 0.0);
  aMatrix(1, 1) = 2.0;
  aMatrix(1, 2) = 1.0;
  aMatrix(2, 1) = 100.0;
  aMatrix(2, 2) = 2.0;
  MathUtils_Vector aValues(1, 2);
  MathUtils_Matrix aVectors(1, 2, 1, 2);
  uint32_t         aNbRotations = 0;
  ASSERT_TRUE(MathLin::JacobiDetail::Diagonalize(aMatrix, aValues, aVectors, aNbRotations));
  EXPECT_NEAR(aValues(1), 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aValues(2), 1.0, THE_TOLERANCE);
  EXPECT_EQ(aNbRotations, 1u);
  EXPECT_EQ(aMatrix(2, 1), 100.0);
}

TEST(MathLin_Test, SkylineDocumentedExample)
{
  MathUtils_Vector aValues(1, 5);
  aValues(1) = 4.0;
  aValues(2) = 2.0;
  aValues(3) = 5.0;
  aValues(4) = 1.0;
  aValues(5) = 6.0;
  MathUtils_IntegerVector aRowEnds(1, 3);
  aRowEnds(1)                          = 1;
  aRowEnds(2)                          = 3;
  aRowEnds(3)                          = 5;
  const MathLin::SkylineResult aResult = MathLin::DecomposeSkyline(aValues, aRowEnds);
  ASSERT_TRUE(aResult.IsDone());
  MathUtils_Vector aB(1, 3);
  aB(1)                                   = 8.0;  // 4*1 + 2*2
  aB(2)                                   = 15.0; // 2*1 + 5*2 + 1*3
  aB(3)                                   = 20.0; // 1*2 + 6*3
  const MathUtils::LinearResult aSolution = MathLin::SolveSkyline(aResult, aB);
  ASSERT_TRUE(aSolution.IsDone());
  EXPECT_NEAR(aSolution.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aSolution.Solution->At(1), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aSolution.Solution->At(2), 3.0, THE_TOLERANCE);
}

TEST(MathLin_Test, SkylineMatchesDenseSolve)
{
  for (const int aSize : {1, 2, 6, 25})
  {
    const SkylineSample          aSample = createSkylineSample(aSize);
    const MathLin::SkylineResult aResult =
      MathLin::DecomposeSkyline(aSample.Values, aSample.RowEnds);
    ASSERT_TRUE(aResult.IsDone()) << aSize;
    MathUtils_Vector aB(1, aSize);
    for (int i = 1; i <= aSize; ++i)
    {
      aB(i) = std::cos(static_cast<double>(i));
    }
    const MathUtils::LinearResult aDense = MathLin::Solve(aSample.Dense, aB);
    MathUtils_Vector              anInPlace(aB);
    ASSERT_TRUE(aDense.IsDone());
    ASSERT_EQ(MathLin::SolveSkylineInPlace(aResult, anInPlace), MathUtils::Status::OK);
    for (size_t i = 0; i < static_cast<size_t>(aSize); ++i)
    {
      EXPECT_NEAR(anInPlace.At(i), aDense.Solution->At(i), THE_TOLERANCE) << aSize;
    }
  }
}

TEST(MathLin_Test, SkylineRejectsInvalidAndSingularInput)
{
  MathUtils_Vector        aValues(1, 3, 1.0);
  MathUtils_IntegerVector aRowEnds(1, 2);
  aRowEnds(1) = 1;
  aRowEnds(2) = 3;
  // | 1 1 ; 1 1 | has a zero second diagonal element of D.
  const MathLin::SkylineResult aSingular = MathLin::DecomposeSkyline(aValues, aRowEnds);
  EXPECT_EQ(aSingular.Status, MathUtils::Status::Singular);
  MathUtils_Vector aVector(1, 2, 3.0);
  EXPECT_EQ(MathLin::SolveSkylineInPlace(aSingular, aVector), MathUtils::Status::Singular);
  EXPECT_EQ(MathLin::SolveSkyline(aSingular, aVector).Status, MathUtils::Status::Singular);
  EXPECT_EQ(aVector(1), 3.0);

  EXPECT_EQ(MathLin::DecomposeSkyline(aValues, aRowEnds, -1.0).Status,
            MathUtils::Status::InvalidInput);
  EXPECT_EQ(MathLin::DecomposeSkyline(MathUtils_Vector(1, 2, 1.0), aRowEnds).Status,
            MathUtils::Status::InvalidInput);
  aRowEnds(1) = 2; // Row 0 cannot have two elements.
  EXPECT_EQ(MathLin::DecomposeSkyline(aValues, aRowEnds).Status, MathUtils::Status::InvalidInput);
}

TEST(MathLin_Test, CroutIllScaledPivotKeepsInverseAccuracy)
{
  MathUtils_Matrix aMatrix(size_t{2}, size_t{2}, 0.0);
  aMatrix.ChangeAt(0, 0) = 1.0e-15;
  aMatrix.ChangeAt(0, 1) = 1.0;
  aMatrix.ChangeAt(1, 0) = 1.0;
  aMatrix.ChangeAt(1, 1) = 1.0;

  const MathUtils::InverseResult aResult = MathLin::InvertCrout(aMatrix, 1.0e-20);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Inverse.has_value());
  EXPECT_NEAR(aResult.Inverse->At(0, 0), -1.0, 1.0e-14);
  EXPECT_NEAR(aResult.Inverse->At(1, 0), 1.0, 1.0e-14);
}

TEST(MathLin_Householder_Test, AbsolutePivotLimit_RejectsSmallDiagonal)
{
  MathUtils_Matrix aMatrix(size_t{3}, size_t{2}, 0.0);
  aMatrix.ChangeAt(0, 0) = 1.0;
  aMatrix.ChangeAt(1, 1) = 1.0e-10;
  MathUtils_Vector aRhs(size_t{3}, 0.0);
  aRhs.ChangeAt(0) = 2.0;
  aRhs.ChangeAt(1) = 3.0e-10;

  const MathUtils::LinearResult aSolved = MathLin::SolveQR(aMatrix, aRhs, 0.0, 1.0e-20);
  ASSERT_TRUE(aSolved.IsDone());
  EXPECT_NEAR(aSolved.Solution->At(0), 2.0, 1.0e-14);
  EXPECT_NEAR(aSolved.Solution->At(1), 3.0, 1.0e-14);

  // A pivot equal to limit is rejected.
  EXPECT_EQ(MathLin::SolveQR(aMatrix, aRhs, 0.0, 1.0e-10).Status, MathUtils::Status::Singular);
  EXPECT_EQ(MathLin::QR(aMatrix, 0.0, 1.0e-9).Rank, 1u);

  MathUtils_Matrix aMultiple(size_t{3}, size_t{1}, 0.0);
  EXPECT_EQ(MathLin::SolveQRMultiple(aMatrix, aMultiple, 0.0, 1.0e-9).Status,
            MathUtils::Status::Singular);
  EXPECT_EQ(MathLin::SolveQR(aMatrix, aRhs, 0.0, -1.0).Status, MathUtils::Status::InvalidInput);
}

TEST(MathLin_Householder_Test, AbsolutePivotLimit_DoesNotReplaceRelativeLimit)
{
  // Second diagonal element of R exceeds absolute limit but is negligible in its column.
  MathUtils_Matrix aMatrix(size_t{2}, size_t{2}, 0.0);
  aMatrix.ChangeAt(0, 0) = 1.0;
  aMatrix.ChangeAt(0, 1) = 1.0;
  aMatrix.ChangeAt(1, 1) = 1.0e-18;

  EXPECT_EQ(MathLin::QR(aMatrix, 0.0, 1.0e-20).Rank, 1u);
}

//==================================================================================================

TEST(MathLin_Gauss_Test, WellConditionedSystemResidual)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {2.0, 1.0, 1.0, 1.0, 3.0, 2.0, 1.0, 2.0, 3.0});
  const MathUtils_Vector aB = CreateVector({1.0, 2.0, 3.0});

  const MathUtils::LinearResult aSolve = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-10);
  }
}

//==================================================================================================

TEST(MathLin_Gauss_Test, IdentitySystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0});
  const MathUtils_Vector aB = CreateVector({5.0, 7.0, 9.0});

  const MathUtils::LinearResult aSolve = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 5.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(1), 7.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(2), 9.0, Precision::Confusion());
}

//==================================================================================================

TEST(MathLin_Gauss_Test, DiagonalSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {2.0, 0.0, 0.0, 0.0, 3.0, 0.0, 0.0, 0.0, 4.0});
  const MathUtils_Vector aB = CreateVector({8.0, 15.0, 20.0});

  const MathUtils::LinearResult aSolve = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 4.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(1), 5.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(2), 5.0, Precision::Confusion());
}

//==================================================================================================

TEST(MathLin_Gauss_Test, SolveInPlaceFromDecomposition)
{
  const MathUtils_Matrix  aA  = CreateMatrix(3, 3, {1.0, 2.0, 3.0, 2.0, 5.0, 8.0, 3.0, 8.0, 14.0});
  const MathLin::LUResult aLU = MathLin::LU(aA);
  ASSERT_TRUE(aLU.IsDone());

  MathUtils_Vector aB = CreateVector({14.0, 31.0, 53.0});
  ASSERT_EQ(MathLin::SolveInPlace(aLU, aB), MathUtils::Status::OK);
  EXPECT_NEAR(aB.At(0), 13.0, 1.0e-10);
  EXPECT_NEAR(aB.At(1), -7.0, 1.0e-10);
  EXPECT_NEAR(aB.At(2), 5.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_Gauss_Test, UnitDeterminant)
{
  const MathUtils::LinearResult aResult =
    MathLin::Determinant(CreateMatrix(3, 3, {1.0, 2.0, 3.0, 0.0, 1.0, 4.0, 5.0, 6.0, 0.0}));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(*aResult.Determinant, 1.0, 1.0e-12);
}

//==================================================================================================

TEST(MathLin_Gauss_Test, TwoByTwoInverse)
{
  const MathUtils_Matrix         aA      = CreateMatrix(2, 2, {4.0, 7.0, 2.0, 6.0});
  const MathUtils::InverseResult aResult = MathLin::Invert(aA);
  ASSERT_TRUE(aResult.IsDone());

  const MathUtils_Matrix& anInverse = *aResult.Inverse;
  EXPECT_NEAR(anInverse.At(0, 0), 0.6, 1.0e-12);
  EXPECT_NEAR(anInverse.At(0, 1), -0.7, 1.0e-12);
  EXPECT_NEAR(anInverse.At(1, 0), -0.2, 1.0e-12);
  EXPECT_NEAR(anInverse.At(1, 1), 0.4, 1.0e-12);

  const MathUtils_Matrix aProduct = MatMul(aA, anInverse);
  EXPECT_NEAR(aProduct.At(0, 0), 1.0, 1.0e-12);
  EXPECT_NEAR(aProduct.At(0, 1), 0.0, 1.0e-12);
  EXPECT_NEAR(aProduct.At(1, 0), 0.0, 1.0e-12);
  EXPECT_NEAR(aProduct.At(1, 1), 1.0, 1.0e-12);
}

//==================================================================================================

TEST(MathLin_Gauss_Test, ProportionalRowsAreSingular)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {1.0, 2.0, 3.0, 2.0, 4.0, 6.0, 3.0, 6.0, 9.0});
  EXPECT_EQ(MathLin::LU(aA).Status, MathUtils::Status::Singular);
}

//==================================================================================================

TEST(MathLin_Gauss_Test, SmallLeadingElementIsNotSingular)
{
  const MathUtils_Matrix        aA     = CreateMatrix(2, 2, {1.0e-15, 1.0, 1.0, 1.0});
  const MathUtils::LinearResult aSolve = MathLin::Solve(aA, CreateVector({1.0, 2.0}));
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 1.0, 1.0e-12);
  EXPECT_NEAR(aSolve.Solution->At(1), 1.0, 1.0e-12);
}

//==================================================================================================

TEST(MathLin_Gauss_Test, FourByFourSystemResidual)
{
  const MathUtils_Matrix aA =
    CreateMatrix(4,
                 4,
                 {1.0, 2.0, 1.0, 1.0, 2.0, 1.0, 3.0, 1.0, 1.0, 3.0, 1.0, 2.0, 1.0, 1.0, 2.0, 3.0});
  const MathUtils_Vector aB = CreateVector({1.0, 2.0, 3.0, 4.0});

  const MathUtils::LinearResult aSolve = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-10);
  }
}

//==================================================================================================

TEST(MathLin_Gauss_Test, SolutionAndInverseSizes)
{
  const MathUtils_Matrix  aA  = CreateIdentity(3);
  const MathLin::LUResult aLU = MathLin::LU(aA);
  ASSERT_TRUE(aLU.IsDone());

  const MathUtils::LinearResult aSolve = MathLin::Solve(aLU, CreateVector({1.0, 2.0, 3.0}));
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_EQ(aSolve.Solution->Size(), 3u);

  const MathUtils::InverseResult anInverse = MathLin::Invert(aLU);
  ASSERT_TRUE(anInverse.IsDone());
  EXPECT_EQ(anInverse.Inverse->RowSize(), 3u);
  EXPECT_EQ(anInverse.Inverse->ColSize(), 3u);
}

//==================================================================================================

TEST(MathLin_Gauss_Test, NonDefaultMatrixAndVectorBounds)
{
  MathUtils_Matrix aA(2, 4, 3, 5);
  aA(2, 3) = 2.0;
  aA(2, 4) = 1.0;
  aA(2, 5) = 1.0;
  aA(3, 3) = 1.0;
  aA(3, 4) = 3.0;
  aA(3, 5) = 2.0;
  aA(4, 3) = 1.0;
  aA(4, 4) = 2.0;
  aA(4, 5) = 3.0;
  MathUtils_Vector aB(2, 4);
  aB(2) = 6.0;
  aB(3) = 11.0;
  aB(4) = 13.0;

  const MathUtils::LinearResult aSolve = MathLin::Solve(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 0.75, 1.0e-10);
  EXPECT_NEAR(aSolve.Solution->At(1), 1.25, 1.0e-10);
  EXPECT_NEAR(aSolve.Solution->At(2), 3.25, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_SVD_Test, TridiagonalSystemResidual)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {2.0, 1.0, 0.0, 1.0, 2.0, 1.0, 0.0, 1.0, 2.0});
  const MathUtils_Vector aB = CreateVector({6.0, 9.0, 8.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_EQ(aSolve.Solution->Size(), 3u);
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-10);
  }
}

//==================================================================================================

TEST(MathLin_SVD_Test, IdentitySystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0});
  const MathUtils_Vector aB = CreateVector({5.0, 7.0, 9.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 5.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(1), 7.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(2), 9.0, Precision::Confusion());
}

//==================================================================================================

TEST(MathLin_SVD_Test, DiagonalSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {3.0, 0.0, 0.0, 0.0, 5.0, 0.0, 0.0, 0.0, 2.0});
  const MathUtils_Vector aB = CreateVector({12.0, 20.0, 8.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 4.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(1), 4.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(2), 4.0, Precision::Confusion());
}

//==================================================================================================

TEST(MathLin_SVD_Test, ConsistentOverdeterminedSystem)
{
  const MathUtils_Matrix aA =
    CreateMatrix(4, 3, {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0});
  const MathUtils_Vector aB = CreateVector({2.0, 3.0, 4.0, 9.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-8);
  }
}

//==================================================================================================

TEST(MathLin_SVD_Test, UnderdeterminedSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 3, {1.0, 2.0, 3.0, 4.0, 5.0, 6.0});
  const MathUtils_Vector aB = CreateVector({14.0, 32.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-8);
  }
}

//==================================================================================================

TEST(MathLin_SVD_Test, RankDeficientConsistentSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {1.0, 2.0, 3.0, 2.0, 4.0, 6.0, 1.0, 1.0, 1.0});
  const MathUtils_Vector aB = CreateVector({6.0, 12.0, 3.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-6);
  }
}

//==================================================================================================

TEST(MathLin_SVD_Test, SingleRowSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(1, 3, {2.0, 3.0, 4.0});
  const MathUtils_Vector aB = CreateVector({20.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-10);
  }
}

//==================================================================================================

TEST(MathLin_SVD_Test, SingleRowWithZeroRotation)
{
  for (const double aScale : {0.0, 1.0, 1.0e-12, 1.0e12})
  {
    SCOPED_TRACE(aScale);
    MathUtils_Matrix aA(1, 1, 1, 2);
    aA(1, 1) = -0.96366013252215466 * aScale;
    aA(1, 2) = 0.99806295961297586 * aScale;
    std::feclearexcept(FE_ALL_EXCEPT);
    const MathLin::SVDResult aSVD = MathLin::SVD(aA);
    EXPECT_EQ(std::fetestexcept(FE_INVALID | FE_DIVBYZERO), 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    ASSERT_TRUE(aSVD.IsDone());

    const MathUtils_Vector        aB(1, 1, aScale);
    const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aSVD, aB);
    EXPECT_EQ(std::fetestexcept(FE_INVALID | FE_DIVBYZERO), 0);
    std::feclearexcept(FE_ALL_EXCEPT);
    ASSERT_TRUE(aSolve.IsDone());

    const double aNormSquared = aA(1, 1) * aA(1, 1) + aA(1, 2) * aA(1, 2);
    double       aValue       = 0.0;
    for (int anIndex = 1; anIndex <= 2; ++anIndex)
    {
      const double aSolution = aSolve.Solution->At(static_cast<size_t>(anIndex - 1));
      EXPECT_TRUE(std::isfinite(aSolution));
      EXPECT_NEAR(aSolution, aScale == 0.0 ? 0.0 : aA(1, anIndex) * aB(1) / aNormSquared, 1.0e-12);
      aValue += aA(1, anIndex) * aSolution;
    }
    EXPECT_NEAR(aValue, aB(1), std::abs(aScale) * 1.0e-12);
  }
}

//==================================================================================================

TEST(MathLin_SVD_Test, SingleColumnLeastSquares)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 1, {2.0, 3.0, 4.0});
  const MathUtils_Vector aB = CreateVector({4.0, 6.0, 8.0});

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 2.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_SVD_Test, PseudoInverseIsLeftInverse)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {2.0, 1.0, 0.0, 1.0, 2.0, 1.0, 0.0, 1.0, 2.0});

  const MathUtils::InverseResult aPinv = MathLin::PseudoInverse(aA);
  ASSERT_TRUE(aPinv.IsDone());

  const MathUtils_Matrix aProduct = MatMul(*aPinv.Inverse, aA);
  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t j = 0; j < 3; ++j)
    {
      EXPECT_NEAR(aProduct.At(i, j), i == j ? 1.0 : 0.0, 1.0e-10);
    }
  }
}

//==================================================================================================

TEST(MathLin_SVD_Test, DiagonalSystemsFromOneDecomposition)
{
  const MathLin::SVDResult aSVD = MathLin::SVD(CreateMatrix(2, 2, {3.0, 0.0, 0.0, 4.0}));
  ASSERT_TRUE(aSVD.IsDone());

  const MathUtils::LinearResult aFirst = MathLin::SolveSVD(aSVD, CreateVector({6.0, 0.0}));
  ASSERT_TRUE(aFirst.IsDone());
  EXPECT_NEAR(aFirst.Solution->At(0), 2.0, 1.0e-10);
  EXPECT_NEAR(aFirst.Solution->At(1), 0.0, 1.0e-10);

  const MathUtils::LinearResult aSecond = MathLin::SolveSVD(aSVD, CreateVector({0.0, 12.0}));
  ASSERT_TRUE(aSecond.IsDone());
  EXPECT_NEAR(aSecond.Solution->At(0), 0.0, 1.0e-10);
  EXPECT_NEAR(aSecond.Solution->At(1), 3.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_SVD_Test, NonDefaultMatrixAndVectorBounds)
{
  MathUtils_Matrix aA(2, 4, 3, 5, 0.0);
  aA(2, 3) = 1.0;
  aA(3, 4) = 1.0;
  aA(4, 5) = 1.0;
  MathUtils_Vector aB(2, 4);
  aB(2) = 5.0;
  aB(3) = 7.0;
  aB(4) = 9.0;

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  EXPECT_NEAR(aSolve.Solution->At(0), 5.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(1), 7.0, Precision::Confusion());
  EXPECT_NEAR(aSolve.Solution->At(2), 9.0, Precision::Confusion());
}

//==================================================================================================

TEST(MathLin_SVD_Test, DiagonallyDominantSystemResidual)
{
  MathUtils_Matrix aA(5, 5);
  MathUtils_Vector aB(5);
  for (size_t i = 0; i < 5; ++i)
  {
    aB.ChangeAt(i) = static_cast<double>(i + 1) * 2.0;
    for (size_t j = 0; j < 5; ++j)
    {
      const size_t aDistance = i > j ? i - j : j - i;
      aA.ChangeAt(i, j)      = i == j ? 10.0 : 1.0 / (static_cast<double>(aDistance) + 1.0);
    }
  }

  const MathUtils::LinearResult aSolve = MathLin::SolveSVD(aA, aB);
  ASSERT_TRUE(aSolve.IsDone());
  for (size_t i = 0; i < aB.Size(); ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < aA.ColSize(); ++j)
    {
      aValue += aA.At(i, j) * aSolve.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aB.At(i), 1.0e-8);
  }
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, TwoByTwoSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 2, {2.0, 1.0, 1.0, 2.0});
  const MathUtils_Vector aB = CreateVector({5.0, 4.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 2.0, 1.0e-6);
  EXPECT_NEAR(aFit.Solution->At(1), 1.0, 1.0e-6);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, InconsistentThreeByTwoSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 2, {1.0, 1.0, 2.0, -1.0, 1.0, 2.0});
  const MathUtils_Vector aB = CreateVector({3.0, 1.0, 5.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 48.0 / 35.0, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(1), 62.0 / 35.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, SingleUnknown)
{
  const MathUtils_Matrix aA = CreateMatrix(1, 1, {2.0});
  const MathUtils_Vector aB = CreateVector({4.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, ThreeByThreeSystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {2.0, 1.0, 1.0, 1.0, 2.0, 1.0, 1.0, 1.0, 2.0});
  const MathUtils_Vector aB = CreateVector({8.0, 7.0, 6.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 2.75, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(1), 1.75, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(2), 0.75, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, IdentitySystem)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 3, {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0});
  const MathUtils_Vector aB = CreateVector({5.0, 3.0, 7.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 5.0, 1.0e-6);
  EXPECT_NEAR(aFit.Solution->At(1), 3.0, 1.0e-6);
  EXPECT_NEAR(aFit.Solution->At(2), 7.0, 1.0e-6);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, IdentityWithCustomTolerance)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 2, {1.0, 0.0, 0.0, 1.0});
  const MathUtils_Vector aB = CreateVector({2.0, 3.0});

  const MathLin::LeastSquaresResult aFit =
    MathLin::LeastSquares(aA, aB, MathLin::LeastSquaresMethod::QR, 1.0e-15);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 2.0, 1.0e-6);
  EXPECT_NEAR(aFit.Solution->At(1), 3.0, 1.0e-6);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, LargeDiagonalValues)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 2, {100.0, 1.0, 1.0, 100.0});
  const MathUtils_Vector aB = CreateVector({101.0, 102.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 9998.0 / 9999.0, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(1), 10099.0 / 9999.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, SmallCoefficients)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 2, {0.001, 0.002, 0.003, 0.004});
  const MathUtils_Vector aB = CreateVector({0.005, 0.007});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), -3.0, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(1), 4.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, PositiveSolutionFourByTwo)
{
  const MathUtils_Matrix aA = CreateMatrix(4, 2, {1.0, 1.0, 1.0, 2.0, 2.0, 1.0, 2.0, 2.0});
  const MathUtils_Vector aB = CreateVector({3.0, 4.0, 4.0, 5.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 25.0 / 19.0, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(1), 25.0 / 19.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, QuadraticPolynomialFit)
{
  const MathUtils_Matrix aA =
    CreateMatrix(4, 3, {1.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0, 2.0, 4.0, 1.0, 3.0, 9.0});
  const MathUtils_Vector aB = CreateVector({1.0, 4.0, 9.0, 16.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 1.0, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(1), 2.0, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(2), 1.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, LineThroughOrigin)
{
  const MathUtils_Matrix aA = CreateMatrix(3, 2, {1.0, 1.0, 1.0, 2.0, 1.0, 3.0});
  const MathUtils_Vector aB = CreateVector({2.0, 4.0, 6.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 0.0, 1.0e-6);
  EXPECT_NEAR(aFit.Solution->At(1), 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, NoisyLineFit)
{
  const MathUtils_Matrix aA =
    CreateMatrix(5, 2, {1.0, 1.0, 1.0, 2.0, 1.0, 3.0, 1.0, 4.0, 1.0, 5.0});
  const MathUtils_Vector aB = CreateVector({2.1, 2.9, 4.1, 4.9, 6.1});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 1.02, 1.0e-10);
  EXPECT_NEAR(aFit.Solution->At(1), 1.0, 1.0e-10);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, ZeroRightHandSide)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 2, {1.0, 0.0, 0.0, 1.0});
  const MathUtils_Vector aB = CreateVector({0.0, 0.0});

  const MathLin::LeastSquaresResult aFit = MathLin::LeastSquares(aA, aB);
  ASSERT_TRUE(aFit.IsDone());
  EXPECT_NEAR(aFit.Solution->At(0), 0.0, 1.0e-6);
  EXPECT_NEAR(aFit.Solution->At(1), 0.0, 1.0e-6);
}

//==================================================================================================

TEST(MathLin_LeastSquares_Test, SeveralRightHandSidesForOneMatrix)
{
  const MathUtils_Matrix aA = CreateMatrix(2, 2, {2.0, 1.0, 1.0, 2.0});

  const MathLin::LeastSquaresResult aFirst = MathLin::LeastSquares(aA, CreateVector({3.0, 3.0}));
  ASSERT_TRUE(aFirst.IsDone());
  EXPECT_NEAR(aFirst.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aFirst.Solution->At(1), 1.0, 1.0e-6);

  const MathLin::LeastSquaresResult aSecond = MathLin::LeastSquares(aA, CreateVector({5.0, 4.0}));
  ASSERT_TRUE(aSecond.IsDone());
  EXPECT_NEAR(aSecond.Solution->At(0), 2.0, 1.0e-6);
  EXPECT_NEAR(aSecond.Solution->At(1), 1.0, 1.0e-6);
}

//==================================================================================================

TEST(MathLin_Jacobi_Test, UnsortedEigenvaluesKeepTheirDiagonalPosition)
{
  const MathUtils_Matrix aMatrix = CreateMatrix(2, 2, {1.0, 0.0, 0.0, 5.0});

  const MathUtils::EigenResult anUnsorted = MathLin::Jacobi(aMatrix, false);
  ASSERT_TRUE(anUnsorted.IsDone());
  EXPECT_EQ(anUnsorted.EigenValues->At(0), 1.0);
  EXPECT_EQ(anUnsorted.EigenValues->At(1), 5.0);
  EXPECT_EQ(anUnsorted.EigenVectors->At(0, 0), 1.0);
  EXPECT_EQ(anUnsorted.EigenVectors->At(1, 1), 1.0);

  const MathUtils::EigenResult aSorted = MathLin::Jacobi(aMatrix);
  ASSERT_TRUE(aSorted.IsDone());
  EXPECT_EQ(aSorted.EigenValues->At(0), 5.0);
  EXPECT_EQ(aSorted.EigenValues->At(1), 1.0);
}

TEST(MathLin_Jacobi_Test, SymmetryIsMeasuredAgainstTheMatrixSize)
{
  // Off-diagonal elements differ, but both are negligible compared with diagonal.
  const MathUtils::EigenResult aResult =
    MathLin::Jacobi(CreateMatrix(2, 2, {1.0, 1.0e-17, 2.0e-17, 1.0}));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.EigenValues->At(0), 1.0, 1.0e-15);
  EXPECT_NEAR(aResult.EigenValues->At(1), 1.0, 1.0e-15);

  EXPECT_EQ(MathLin::Jacobi(CreateMatrix(2, 2, {1.0, 1.0e-10, 0.0, 1.0})).Status,
            MathUtils::Status::InvalidInput);
  // Difference is tiny in absolute value, but as large as matrix elements.
  EXPECT_EQ(MathLin::Jacobi(CreateMatrix(2, 2, {1.0e-20, 1.0e-20, 0.0, 1.0e-20})).Status,
            MathUtils::Status::InvalidInput);
}

//==================================================================================================

TEST(MathLin_Test, AbsoluteCriterionWithoutALimit)
{
  // Default limit accepts a pivot 1e-18 and rejects 1e-21.
  MathUtils_Matrix aMatrix(1, 2, 1, 2, 0.0);
  aMatrix(1, 1) = 1.0;
  aMatrix(2, 2) = 1.0e-18;
  EXPECT_TRUE(MathLin::LU(aMatrix, MathLin::PivotCriterion::Absolute).IsDone());
  aMatrix(2, 2) = 1.0e-21;
  EXPECT_FALSE(MathLin::LU(aMatrix, MathLin::PivotCriterion::Absolute).IsDone());
}

//==================================================================================================

TEST(MathLin_Gauss_Test, IntegerInverse)
{
  // Create a 3x3 matrix
  MathUtils_Matrix aA(1, 3, 1, 3);
  aA(1, 1) = 1.0;
  aA(1, 2) = 2.0;
  aA(1, 3) = 3.0;
  aA(2, 1) = 0.0;
  aA(2, 2) = 1.0;
  aA(2, 3) = 4.0;
  aA(3, 1) = 5.0;
  aA(3, 2) = 6.0;
  aA(3, 3) = 0.0;

  auto aResult = MathLin::Invert(aA);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Inverse.has_value());

  // Determinant is one, so inverse is integer.
  constexpr double THE_EXPECTED_INVERSE[3][3] = {{-24.0, 18.0, 5.0},
                                                 {20.0, -15.0, -4.0},
                                                 {-5.0, 4.0, 1.0}};
  ASSERT_EQ(aResult.Inverse->RowSize(), 3u);
  ASSERT_EQ(aResult.Inverse->ColSize(), 3u);
  for (size_t i = 0; i < aResult.Inverse->RowSize(); ++i)
  {
    for (size_t j = 0; j < aResult.Inverse->ColSize(); ++j)
    {
      EXPECT_NEAR(aResult.Inverse->At(i, j), THE_EXPECTED_INVERSE[i][j], THE_TOLERANCE)
        << "Inverse differs at (" << i << ", " << j << ")";
    }
  }
}

//==================================================================================================

TEST(MathLin_Gauss_Test, RepeatedRowIsSingular)
{
  // Create a singular matrix (row 3 = row 1)
  MathUtils_Matrix aA(1, 3, 1, 3);
  aA(1, 1) = 1.0;
  aA(1, 2) = 2.0;
  aA(1, 3) = 3.0;
  aA(2, 1) = 4.0;
  aA(2, 2) = 5.0;
  aA(2, 3) = 6.0;
  aA(3, 1) = 1.0;
  aA(3, 2) = 2.0;
  aA(3, 3) = 3.0;

  auto aResult = MathLin::LU(aA);
  EXPECT_FALSE(aResult.IsDone());
}

//==================================================================================================

TEST(MathLin_Gauss_Test, IllConditionedHilbertMatrix)
{
  // Create 4x4 Hilbert matrix (ill-conditioned)
  const int        aN = 4;
  MathUtils_Matrix aH(1, aN, 1, aN);
  for (int i = 1; i <= aN; ++i)
  {
    for (int j = 1; j <= aN; ++j)
    {
      aH(i, j) = 1.0 / static_cast<double>(i + j - 1);
    }
  }

  // Right-hand side
  MathUtils_Vector aB(1, aN);
  for (int i = 1; i <= aN; ++i)
  {
    aB(i) = 1.0;
  }

  auto aResult = MathLin::Solve(aH, aB);
  ASSERT_TRUE(aResult.IsDone());

  // For ill-conditioned matrices, use looser tolerance
  constexpr double aTolerance               = 1.0e-6;
  constexpr double THE_EXPECTED_SOLUTION[4] = {-4.0, 60.0, -180.0, 140.0};
  ASSERT_EQ(aResult.Solution->Size(), 4u);
  for (size_t i = 0; i < aResult.Solution->Size(); ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(i), THE_EXPECTED_SOLUTION[i], aTolerance)
      << "Solution differs at index " << i;
  }
}

//==================================================================================================

TEST(MathLin_Gauss_Test, DeterminantOfSmallMatrices)
{
  // Test several 2x2 matrices
  struct TestCase
  {
    double a11, a12, a21, a22;
    double expectedDet;
  };

  TestCase aCases[] = {
    {1.0, 0.0, 0.0, 1.0, 1.0},  // Identity
    {2.0, 0.0, 0.0, 3.0, 6.0},  // Diagonal
    {1.0, 2.0, 3.0, 4.0, -2.0}, // General
    {0.0, 1.0, 1.0, 0.0, -1.0}, // Permutation
  };

  for (const auto& aCase : aCases)
  {
    MathUtils_Matrix aA(1, 2, 1, 2);
    aA(1, 1) = aCase.a11;
    aA(1, 2) = aCase.a12;
    aA(2, 1) = aCase.a21;
    aA(2, 2) = aCase.a22;

    auto aResult = MathLin::Determinant(aA);
    ASSERT_TRUE(aResult.IsDone());

    EXPECT_NEAR(*aResult.Determinant, aCase.expectedDet, THE_TOLERANCE);
  }
}

TEST(MathLin_Crout_Test, IllConditionedSolve_KeepsResidualAtRoundingLevel)
{
  // Hilbert matrix with condition number of about 1.5e10.
  constexpr size_t THE_SIZE = 8;
  MathUtils_Matrix aMatrix(THE_SIZE, THE_SIZE);
  for (size_t i = 0; i < THE_SIZE; ++i)
  {
    for (size_t j = 0; j < THE_SIZE; ++j)
    {
      aMatrix.ChangeAt(i, j) = 1.0 / static_cast<double>(i + j + 1);
    }
  }
  const MathUtils_Vector aB(THE_SIZE, 1.0);

  const MathUtils::LinearResult aSolve = MathLin::SolveCrout(aMatrix, aB);

  ASSERT_TRUE(aSolve.IsDone());
  double aNormX    = 0.0;
  double aResidual = 0.0;
  for (size_t i = 0; i < THE_SIZE; ++i)
  {
    double aSum = -aB.At(i);
    for (size_t j = 0; j < THE_SIZE; ++j)
    {
      aSum = std::fma(aMatrix.At(i, j), aSolve.Solution->At(j), aSum);
    }
    aResidual = std::max(aResidual, std::abs(aSum));
    aNormX    = std::max(aNormX, std::abs(aSolve.Solution->At(i)));
  }
  EXPECT_LT(aResidual, 10.0 * std::numeric_limits<double>::epsilon() * aNormX);
}

TEST(MathLin_Crout_Test, IndefiniteMatrixAboveBufferSize_SolveAndInverse)
{
  constexpr size_t THE_SIZE = 40;
  MathUtils_Matrix aMatrix(THE_SIZE, THE_SIZE);
  for (size_t i = 0; i < THE_SIZE; ++i)
  {
    for (size_t j = 0; j < THE_SIZE; ++j)
    {
      aMatrix.ChangeAt(i, j) = 1.0 / static_cast<double>(i + j + 1);
    }
    aMatrix.ChangeAt(i, i) += i % 2 == 0 ? 10.0 : -10.0;
  }
  MathUtils_Vector aB(THE_SIZE);
  for (size_t i = 0; i < THE_SIZE; ++i)
  {
    aB.ChangeAt(i) = static_cast<double>(i) - 7.0;
  }

  const MathLin::CroutResult     aCrout   = MathLin::Crout(aMatrix);
  const MathUtils::LinearResult  aSolve   = MathLin::SolveCrout(aCrout, aB);
  const MathUtils::LinearResult  aLUSolve = MathLin::Solve(aMatrix, aB);
  const MathUtils::InverseResult aDirect  = MathLin::InvertCrout(aMatrix);

  ASSERT_TRUE(aSolve.IsDone());
  ASSERT_TRUE(aLUSolve.IsDone());
  ASSERT_TRUE(aDirect.IsDone());
  for (size_t i = 0; i < THE_SIZE; ++i)
  {
    EXPECT_NEAR(aSolve.Solution->At(i), aLUSolve.Solution->At(i), 1.0e-13);
    for (size_t j = 0; j < THE_SIZE; ++j)
    {
      double aProduct = 0.0;
      for (size_t k = 0; k < THE_SIZE; ++k)
      {
        aProduct += aMatrix.At(i, k) * aDirect.Inverse->At(k, j);
      }
      EXPECT_NEAR(aProduct, i == j ? 1.0 : 0.0, 1.0e-13);
      EXPECT_EQ(aDirect.Inverse->At(i, j), aDirect.Inverse->At(j, i));
    }
  }
}

TEST(MathLin_Jacobi_Test, MatrixPower_SemiDefiniteMatrixHasSquareRoot)
{
  // Rank 1: rounding makes one of two zero eigenvalues negative.
  const MathUtils_Matrix aMatrix =
    CreateMatrix(3, 3, {1.0, 2.0, 3.0, 2.0, 4.0, 6.0, 3.0, 6.0, 9.0});

  const std::optional<MathUtils_Matrix> aRoot = MathLin::MatrixPower(aMatrix, 0.5);

  ASSERT_TRUE(aRoot.has_value());
  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t j = 0; j < 3; ++j)
    {
      double aProduct = 0.0;
      for (size_t k = 0; k < 3; ++k)
      {
        aProduct += aRoot->At(i, k) * aRoot->At(k, j);
      }
      EXPECT_NEAR(aProduct, aMatrix.At(i, j), 1.0e-13);
    }
  }
}

TEST(MathLin_Jacobi_Test, MatrixPower_FractionalPowerOfIndefiniteMatrixFails)
{
  const MathUtils_Matrix aMatrix = CreateMatrix(2, 2, {1.0, 0.0, 0.0, -1.0e-10});
  EXPECT_FALSE(MathLin::MatrixPower(aMatrix, 0.5).has_value());
  EXPECT_TRUE(MathLin::MatrixPower(aMatrix, 2.0).has_value());
}
