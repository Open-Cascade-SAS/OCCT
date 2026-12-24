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

#include <MathUtils_Matrix.hxx>

#include <gtest/gtest.h>

#include <StdFail_NotDone.hxx>
#include <Standard_DimensionMismatch.hxx>
#include <Standard_Real.hxx>
#include <Standard_Integer.hxx>
#include <MathUtils_Vector.hxx>
#include <Precision.hxx>

#include <utility>

namespace
{
// Helper function for comparing matrices with tolerance
void checkMatricesEqual(const MathUtils_Matrix& theM1,
                        const MathUtils_Matrix& theM2,
                        const double            theTolerance = Precision::Confusion())
{
  ASSERT_EQ(theM1.RowNumber(), theM2.RowNumber());
  ASSERT_EQ(theM1.ColNumber(), theM2.ColNumber());
  ASSERT_EQ(theM1.LowerRow(), theM2.LowerRow());
  ASSERT_EQ(theM1.LowerCol(), theM2.LowerCol());

  for (int anI = theM1.LowerRow(); anI <= theM1.UpperRow(); anI++)
  {
    for (int aJ = theM1.LowerCol(); aJ <= theM1.UpperCol(); aJ++)
    {
      EXPECT_NEAR(theM1(anI, aJ), theM2(anI, aJ), theTolerance);
    }
  }
}
} // namespace

// Tests for constructors
TEST(MathUtilsMatrixTest, Constructors)
{
  // Test standard constructor
  MathUtils_Matrix aMatrix1(1, 3, 1, 4);
  EXPECT_EQ(aMatrix1.RowNumber(), 3);
  EXPECT_EQ(aMatrix1.ColNumber(), 4);
  EXPECT_EQ(aMatrix1.LowerRow(), 1);
  EXPECT_EQ(aMatrix1.UpperRow(), 3);
  EXPECT_EQ(aMatrix1.LowerCol(), 1);
  EXPECT_EQ(aMatrix1.UpperCol(), 4);

  // Test constructor with initial value
  MathUtils_Matrix aMatrix2(2, 4, 3, 5, 2.5);
  EXPECT_EQ(aMatrix2.RowNumber(), 3);
  EXPECT_EQ(aMatrix2.ColNumber(), 3);

  for (int anI = 2; anI <= 4; anI++)
  {
    for (int aJ = 3; aJ <= 5; aJ++)
    {
      EXPECT_EQ(aMatrix2(anI, aJ), 2.5);
    }
  }

  // Test copy constructor
  MathUtils_Matrix aMatrix3(aMatrix2);
  checkMatricesEqual(aMatrix2, aMatrix3);
}

// Tests for initialization and access
TEST(MathUtilsMatrixTest, InitAndAccess)
{
  MathUtils_Matrix aMatrix(1, 3, 1, 3);

  // Test Init
  aMatrix.Init(5.0);

  for (int anI = 1; anI <= 3; anI++)
  {
    for (int aJ = 1; aJ <= 3; aJ++)
    {
      EXPECT_EQ(aMatrix(anI, aJ), 5.0);
    }
  }

  // Test direct value access and modification
  aMatrix(2, 2) = 10.0;
  EXPECT_EQ(aMatrix(2, 2), 10.0);

  // Test Value method
  aMatrix.Value(3, 3) = 15.0;
  EXPECT_EQ(aMatrix(3, 3), 15.0);
}

// Tests for matrix operations
TEST(MathUtilsMatrixTest, MatrixOperations)
{
  MathUtils_Matrix aMatrix1(1, 3, 1, 3);
  MathUtils_Matrix aMatrix2(1, 3, 1, 3);

  // Initialize matrices
  aMatrix1.Init(2.0);
  aMatrix2.Init(3.0);

  // Test addition
  MathUtils_Matrix anAddResult = aMatrix1 + aMatrix2;
  for (int anI = 1; anI <= 3; anI++)
  {
    for (int aJ = 1; aJ <= 3; aJ++)
    {
      EXPECT_EQ(anAddResult(anI, aJ), 5.0);
    }
  }

  // Test subtraction
  MathUtils_Matrix aSubResult = aMatrix1 - aMatrix2;
  for (int anI = 1; anI <= 3; anI++)
  {
    for (int aJ = 1; aJ <= 3; aJ++)
    {
      EXPECT_EQ(aSubResult(anI, aJ), -1.0);
    }
  }

  // Test multiplication by scalar
  MathUtils_Matrix aMulResult = aMatrix1 * 2.5;
  for (int anI = 1; anI <= 3; anI++)
  {
    for (int aJ = 1; aJ <= 3; aJ++)
    {
      EXPECT_EQ(aMulResult(anI, aJ), 5.0);
    }
  }
  // Test division by scalar
  MathUtils_Matrix aDivResult = aMatrix1 / 0.5;
  for (int anI = 1; anI <= 3; anI++)
  {
    for (int aJ = 1; aJ <= 3; aJ++)
    {
      EXPECT_EQ(aDivResult(anI, aJ), 4.0);
    }
  }

  // Test in-place multiplication by scalar using operator*=
  MathUtils_Matrix aInPlaceOp(1, 3, 1, 3);
  aInPlaceOp.Init(2.0);
  aInPlaceOp *= 3.0;

  for (int anI = 1; anI <= 3; anI++)
  {
    for (int aJ = 1; aJ <= 3; aJ++)
    {
      EXPECT_EQ(aInPlaceOp(anI, aJ), 6.0);
    }
  }
}

// Tests for matrix multiplication
TEST(MathUtilsMatrixTest, MatrixMultiplication)
{
  // Create identity matrix
  MathUtils_Matrix anIdentity(1, 3, 1, 3);
  anIdentity.Init(0.0);
  anIdentity(1, 1) = 1.0;
  anIdentity(2, 2) = 1.0;
  anIdentity(3, 3) = 1.0;

  // Create test matrix
  MathUtils_Matrix aMatrix(1, 3, 1, 3);
  for (int anI = 1; anI <= 3; anI++)
  {
    for (int aJ = 1; aJ <= 3; aJ++)
    {
      aMatrix(anI, aJ) = anI + aJ;
    }
  }

  // Test matrix multiplication with identity
  MathUtils_Matrix aResult = aMatrix * anIdentity;
  checkMatricesEqual(aResult, aMatrix);

  // Test matrix multiplication
  MathUtils_Matrix aMatA(1, 2, 1, 3);
  MathUtils_Matrix aMatB(1, 3, 1, 2);

  aMatA(1, 1) = 1.0;
  aMatA(1, 2) = 2.0;
  aMatA(1, 3) = 3.0;
  aMatA(2, 1) = 4.0;
  aMatA(2, 2) = 5.0;
  aMatA(2, 3) = 6.0;

  aMatB(1, 1) = 7.0;
  aMatB(1, 2) = 8.0;
  aMatB(2, 1) = 9.0;
  aMatB(2, 2) = 10.0;
  aMatB(3, 1) = 11.0;
  aMatB(3, 2) = 12.0;

  MathUtils_Matrix aMatC = aMatA * aMatB;

  EXPECT_EQ(aMatC(1, 1), 1 * 7 + 2 * 9 + 3 * 11);
  EXPECT_EQ(aMatC(1, 2), 1 * 8 + 2 * 10 + 3 * 12);
  EXPECT_EQ(aMatC(2, 1), 4 * 7 + 5 * 9 + 6 * 11);
  EXPECT_EQ(aMatC(2, 2), 4 * 8 + 5 * 10 + 6 * 12);

  // Test in-place matrix multiplication
  MathUtils_Matrix aInPlaceMulMat1(1, 2, 1, 2);
  MathUtils_Matrix aInPlaceMulMat2(1, 2, 1, 2);

  // Set matrix values
  aInPlaceMulMat1(1, 1) = 1.0;
  aInPlaceMulMat1(1, 2) = 2.0;
  aInPlaceMulMat1(2, 1) = 3.0;
  aInPlaceMulMat1(2, 2) = 4.0;

  aInPlaceMulMat2(1, 1) = 2.0;
  aInPlaceMulMat2(1, 2) = 0.0;
  aInPlaceMulMat2(2, 1) = 1.0;
  aInPlaceMulMat2(2, 2) = 3.0;

  aInPlaceMulMat1 *= aInPlaceMulMat2;

  // Expected result: [1 2; 3 4] * [2 0; 1 3] = [4 6; 10 12]
  EXPECT_EQ(aInPlaceMulMat1(1, 1), 1 * 2 + 2 * 1); // 4
  EXPECT_EQ(aInPlaceMulMat1(1, 2), 1 * 0 + 2 * 3); // 6
  EXPECT_EQ(aInPlaceMulMat1(2, 1), 3 * 2 + 4 * 1); // 10
  EXPECT_EQ(aInPlaceMulMat1(2, 2), 3 * 0 + 4 * 3); // 12
}

// Tests for transpose and inverse operations
TEST(MathUtilsMatrixTest, TransposeAndInverse)
{
  // Test transpose
  MathUtils_Matrix aMatrix(1, 2, 1, 3);
  aMatrix(1, 1) = 1.0;
  aMatrix(1, 2) = 2.0;
  aMatrix(1, 3) = 3.0;
  aMatrix(2, 1) = 4.0;
  aMatrix(2, 2) = 5.0;
  aMatrix(2, 3) = 6.0;

  MathUtils_Matrix aTransposed = aMatrix.Transposed();

  EXPECT_EQ(aTransposed.RowNumber(), aMatrix.ColNumber());
  EXPECT_EQ(aTransposed.ColNumber(), aMatrix.RowNumber());
  EXPECT_EQ(aTransposed(1, 1), aMatrix(1, 1));
  EXPECT_EQ(aTransposed(2, 1), aMatrix(1, 2));
  EXPECT_EQ(aTransposed(3, 1), aMatrix(1, 3));
  EXPECT_EQ(aTransposed(1, 2), aMatrix(2, 1));
  EXPECT_EQ(aTransposed(2, 2), aMatrix(2, 2));
  EXPECT_EQ(aTransposed(3, 2), aMatrix(2, 3));

  // Test inverse of a matrix
  MathUtils_Matrix anInvertible(1, 3, 1, 3);
  anInvertible(1, 1) = 1.0;
  anInvertible(1, 2) = 0.0;
  anInvertible(1, 3) = 0.0;
  anInvertible(2, 1) = 0.0;
  anInvertible(2, 2) = 2.0;
  anInvertible(2, 3) = 0.0;
  anInvertible(3, 1) = 0.0;
  anInvertible(3, 2) = 0.0;
  anInvertible(3, 3) = 4.0;

  MathUtils_Matrix anInverse = anInvertible.Inverse();

  EXPECT_EQ(anInverse(1, 1), 1.0);
  EXPECT_EQ(anInverse(2, 2), 0.5);
  EXPECT_EQ(anInverse(3, 3), 0.25);

  // Test identity after multiplication
  MathUtils_Matrix anIdentity = anInvertible * anInverse;

  EXPECT_NEAR(anIdentity(1, 1), 1.0, Precision::Confusion());
  EXPECT_NEAR(anIdentity(2, 2), 1.0, Precision::Confusion());
  EXPECT_NEAR(anIdentity(3, 3), 1.0, Precision::Confusion());
  EXPECT_NEAR(anIdentity(1, 2), 0.0, Precision::Confusion());
  EXPECT_NEAR(anIdentity(1, 3), 0.0, Precision::Confusion());
  EXPECT_NEAR(anIdentity(2, 1), 0.0, Precision::Confusion());
  EXPECT_NEAR(anIdentity(2, 3), 0.0, Precision::Confusion());
  EXPECT_NEAR(anIdentity(3, 1), 0.0, Precision::Confusion());
  EXPECT_NEAR(anIdentity(3, 2), 0.0, Precision::Confusion());
}

// Tests for determinant calculation
TEST(MathUtilsMatrixTest, Determinant)
{
  // Test determinant of identity matrix
  MathUtils_Matrix anIdentity(1, 3, 1, 3);
  anIdentity.Init(0.0);
  anIdentity(1, 1) = 1.0;
  anIdentity(2, 2) = 1.0;
  anIdentity(3, 3) = 1.0;

  EXPECT_NEAR(anIdentity.Determinant(), 1.0, Precision::Confusion());

  // Test determinant of diagonal matrix
  MathUtils_Matrix aDiagonal(1, 3, 1, 3);
  aDiagonal.Init(0.0);
  aDiagonal(1, 1) = 2.0;
  aDiagonal(2, 2) = 3.0;
  aDiagonal(3, 3) = 4.0;

  EXPECT_NEAR(aDiagonal.Determinant(), 24.0, Precision::Confusion());

  // Test determinant of a non-singular matrix
  MathUtils_Matrix aMatrix(1, 3, 1, 3);
  aMatrix(1, 1) = 3.0;
  aMatrix(1, 2) = 8.0;
  aMatrix(1, 3) = 5.0;
  aMatrix(2, 1) = 6.0;
  aMatrix(2, 2) = 2.0;
  aMatrix(2, 3) = 7.0;
  aMatrix(3, 1) = 4.0;
  aMatrix(3, 2) = 1.0;
  aMatrix(3, 3) = 9.0;

  // det = 3*(2*9-7*1) - 8*(6*9-7*4) + 5*(6*1-2*4) = 3*11 - 8*26 + 5*-2 = 33 - 208 - 10 = -185
  EXPECT_NEAR(aMatrix.Determinant(), -185.0, Precision::Confusion());
}

// Tests for Row and Column operations
TEST(MathUtilsMatrixTest, RowAndColumnOperations)
{
  MathUtils_Matrix aMatrix(1, 3, 1, 3);
  aMatrix.Init(0.0);

  // Setup matrix rows
  aMatrix(1, 1) = 1.0;
  aMatrix(1, 2) = 2.0;
  aMatrix(1, 3) = 3.0;
  aMatrix(2, 1) = 4.0;
  aMatrix(2, 2) = 5.0;
  aMatrix(2, 3) = 6.0;
  aMatrix(3, 1) = 7.0;
  aMatrix(3, 2) = 8.0;
  aMatrix(3, 3) = 9.0;

  // Test Row method
  MathUtils_Vector aRow = aMatrix.Row(2);
  EXPECT_EQ(aRow.Length(), 3);
  EXPECT_EQ(aRow(1), 4.0);
  EXPECT_EQ(aRow(2), 5.0);
  EXPECT_EQ(aRow(3), 6.0);

  // Test Col method
  MathUtils_Vector aCol = aMatrix.Col(3);
  EXPECT_EQ(aCol.Length(), 3);
  EXPECT_EQ(aCol(1), 3.0);
  EXPECT_EQ(aCol(2), 6.0);
  EXPECT_EQ(aCol(3), 9.0);

  // Test SetRow
  MathUtils_Vector aNewRow(1, 3);
  aNewRow(1) = 10.0;
  aNewRow(2) = 11.0;
  aNewRow(3) = 12.0;
  aMatrix.SetRow(2, aNewRow);

  EXPECT_EQ(aMatrix(2, 1), 10.0);
  EXPECT_EQ(aMatrix(2, 2), 11.0);
  EXPECT_EQ(aMatrix(2, 3), 12.0);

  // Test SetCol
  MathUtils_Vector aNewCol(1, 3);
  aNewCol(1) = 13.0;
  aNewCol(2) = 14.0;
  aNewCol(3) = 15.0;
  aMatrix.SetCol(1, aNewCol);

  EXPECT_EQ(aMatrix(1, 1), 13.0);
  EXPECT_EQ(aMatrix(2, 1), 14.0);
  EXPECT_EQ(aMatrix(3, 1), 15.0);

  // Test SwapRow
  aMatrix.SwapRow(1, 3);
  EXPECT_EQ(aMatrix(1, 1), 15.0);
  EXPECT_EQ(aMatrix(1, 2), 8.0);
  EXPECT_EQ(aMatrix(1, 3), 9.0);
  EXPECT_EQ(aMatrix(3, 1), 13.0);
  EXPECT_EQ(aMatrix(3, 2), 2.0);
  EXPECT_EQ(aMatrix(3, 3), 3.0);

  // Test SwapCol
  aMatrix.SwapCol(2, 3);
  EXPECT_EQ(aMatrix(1, 2), 9.0);
  EXPECT_EQ(aMatrix(1, 3), 8.0);
  EXPECT_EQ(aMatrix(2, 2), 12.0);
  EXPECT_EQ(aMatrix(2, 3), 11.0);
  EXPECT_EQ(aMatrix(3, 2), 3.0);
  EXPECT_EQ(aMatrix(3, 3), 2.0);
}

// Tests for SetDiag method
TEST(MathUtilsMatrixTest, SetDiag)
{
  MathUtils_Matrix aMatrix(1, 3, 1, 3);
  aMatrix.Init(0.0);

  // Set diagonal elements to 5.0
  aMatrix.SetDiag(5.0);

  EXPECT_EQ(aMatrix(1, 1), 5.0);
  EXPECT_EQ(aMatrix(2, 2), 5.0);
  EXPECT_EQ(aMatrix(3, 3), 5.0);

  // Check non-diagonal elements remain 0
  EXPECT_EQ(aMatrix(1, 2), 0.0);
  EXPECT_EQ(aMatrix(1, 3), 0.0);
  EXPECT_EQ(aMatrix(2, 1), 0.0);
  EXPECT_EQ(aMatrix(2, 3), 0.0);
  EXPECT_EQ(aMatrix(3, 1), 0.0);
  EXPECT_EQ(aMatrix(3, 2), 0.0);
}

// Tests for vector-matrix operations
TEST(MathUtilsMatrixTest, VectorMatrixOperations)
{
  // Create test matrix
  MathUtils_Matrix aMatrix(1, 3, 1, 3);
  aMatrix(1, 1) = 1;
  aMatrix(1, 2) = 2;
  aMatrix(1, 3) = 3;
  aMatrix(2, 1) = 4;
  aMatrix(2, 2) = 5;
  aMatrix(2, 3) = 6;
  aMatrix(3, 1) = 7;
  aMatrix(3, 2) = 8;
  aMatrix(3, 3) = 9;

  // Create test vector
  MathUtils_Vector aVector(1, 3);
  aVector(1) = 2;
  aVector(2) = 3;
  aVector(3) = 4;

  // Test matrix * vector
  MathUtils_Vector aResult = aMatrix * aVector;

  EXPECT_EQ(aResult.Length(), 3);
  // For row 1: 1*2 + 2*3 + 3*4 = 2 + 6 + 12 = 20
  EXPECT_EQ(aResult(1), 20);
  // For row 2: 4*2 + 5*3 + 6*4 = 8 + 15 + 24 = 47
  EXPECT_EQ(aResult(2), 47);
  // For row 3: 7*2 + 8*3 + 9*4 = 14 + 24 + 36 = 74
  EXPECT_EQ(aResult(3), 74);

  // Test Multiply method with two vectors
  MathUtils_Vector aVec1(1, 2), aVec2(1, 3);
  aVec1(1) = 1;
  aVec1(2) = 2;
  aVec2(1) = 3;
  aVec2(2) = 4;
  aVec2(3) = 5;

  MathUtils_Matrix aMat(1, 2, 1, 3);
  aMat.Multiply(aVec1, aVec2);

  // The result should be the outer product of v1 and v2
  EXPECT_EQ(aMat(1, 1), 1 * 3); // aVec1(1) * aVec2(1)
  EXPECT_EQ(aMat(1, 2), 1 * 4); // aVec1(1) * aVec2(2)
  EXPECT_EQ(aMat(1, 3), 1 * 5); // aVec1(1) * aVec2(3)
  EXPECT_EQ(aMat(2, 1), 2 * 3); // aVec1(2) * aVec2(1)
  EXPECT_EQ(aMat(2, 2), 2 * 4); // aVec1(2) * aVec2(2)
  EXPECT_EQ(aMat(2, 3), 2 * 5); // aVec1(2) * aVec2(3)
}

// Product in place must read elements before it overwrites them.
TEST(MathUtilsMatrixTest, InPlaceMatrixMultiplication)
{
  MathUtils_Matrix aMatrix(1, 2, 1, 2);
  aMatrix(1, 1) = 1.0;
  aMatrix(1, 2) = 2.0;
  aMatrix(2, 1) = 3.0;
  aMatrix(2, 2) = 4.0;

  // Create a copy of the matrix for comparison
  MathUtils_Matrix aMatrixCopy(aMatrix);

  // Expected result of matrix * matrix (calculated by hand)
  // [1 2] * [1 2] = [7 10]
  // [3 4]   [3 4]   [15 22]
  MathUtils_Matrix aExpectedResult(1, 2, 1, 2);
  aExpectedResult(1, 1) = 7.0;
  aExpectedResult(1, 2) = 10.0;
  aExpectedResult(2, 1) = 15.0;
  aExpectedResult(2, 2) = 22.0;

  // Non-in-place multiplication result (known to be correct)
  MathUtils_Matrix aCorrectResult = aMatrixCopy * aMatrixCopy;

  // Verify that the non-in-place multiplication gives the correct result
  EXPECT_EQ(aCorrectResult(1, 1), 7.0);
  EXPECT_EQ(aCorrectResult(1, 2), 10.0);
  EXPECT_EQ(aCorrectResult(2, 1), 15.0);
  EXPECT_EQ(aCorrectResult(2, 2), 22.0);

  aMatrixCopy *= aMatrixCopy;

  EXPECT_NEAR(aMatrixCopy(1, 1), aCorrectResult(1, 1), Precision::Confusion());
  EXPECT_NEAR(aMatrixCopy(1, 2), aCorrectResult(1, 2), Precision::Confusion());
  EXPECT_NEAR(aMatrixCopy(2, 1), aCorrectResult(2, 1), Precision::Confusion());
  EXPECT_NEAR(aMatrixCopy(2, 2), aCorrectResult(2, 2), Precision::Confusion());

  // Create two different matrices
  MathUtils_Matrix aMatrixA(1, 2, 1, 2);
  aMatrixA(1, 1) = 1.0;
  aMatrixA(1, 2) = 2.0;
  aMatrixA(2, 1) = 3.0;
  aMatrixA(2, 2) = 4.0;

  MathUtils_Matrix aMatrixB(1, 2, 1, 2);
  aMatrixB(1, 1) = 5.0;
  aMatrixB(1, 2) = 6.0;
  aMatrixB(2, 1) = 7.0;
  aMatrixB(2, 2) = 8.0;

  // Create copies for non-in-place calculation
  MathUtils_Matrix aMatrixACopy(aMatrixA);
  MathUtils_Matrix aMatrixBCopy(aMatrixB);

  // Calculate expected result using non-in-place multiplication
  MathUtils_Matrix aExpectedAB = aMatrixACopy * aMatrixBCopy;

  // Expected result: [1 2] * [5 6] = [19 22]
  //                  [3 4]   [7 8]   [43 50]
  EXPECT_EQ(aExpectedAB(1, 1), 19.0);
  EXPECT_EQ(aExpectedAB(1, 2), 22.0);
  EXPECT_EQ(aExpectedAB(2, 1), 43.0);
  EXPECT_EQ(aExpectedAB(2, 2), 50.0);

  // Test operator*= with different matrices
  aMatrixACopy *= aMatrixBCopy;

  // Check results match expected values
  EXPECT_NEAR(aMatrixACopy(1, 1), aExpectedAB(1, 1), Precision::Confusion());
  EXPECT_NEAR(aMatrixACopy(1, 2), aExpectedAB(1, 2), Precision::Confusion());
  EXPECT_NEAR(aMatrixACopy(2, 1), aExpectedAB(2, 1), Precision::Confusion());
  EXPECT_NEAR(aMatrixACopy(2, 2), aExpectedAB(2, 2), Precision::Confusion());
}

// Tests for Move Semantics
TEST(MathUtilsMatrixTest, MoveSemantics)
{
  // --- Move Constructor ---

  // Large matrix (heap allocated)
  int              aRows = 10;
  int              aCols = 10;
  MathUtils_Matrix aMat1(1, aRows, 1, aCols);
  aMat1.Init(1.0);
  aMat1(1, 1) = 2.0;

  // Move aMat1 to aMat2
  MathUtils_Matrix aMat2(std::move(aMat1));

  EXPECT_EQ(aMat2.RowNumber(), aRows);
  EXPECT_EQ(aMat2.ColNumber(), aCols);
  EXPECT_EQ(aMat2(1, 1), 2.0);

  // Verify source state (should be empty after move)
  EXPECT_EQ(aMat1.RowNumber(), 0);

  // Small matrix (buffer allocated)
  int              aSmallRows = 4;
  int              aSmallCols = 4;
  MathUtils_Matrix aSmallMat1(1, aSmallRows, 1, aSmallCols);
  aSmallMat1.Init(1.0);

  // Move aSmallMat1 to aSmallMat2 (should copy because of buffer)
  MathUtils_Matrix aSmallMat2(std::move(aSmallMat1));

  EXPECT_EQ(aSmallMat2.RowNumber(), aSmallRows);
  EXPECT_EQ(aSmallMat2(1, 1), 1.0);

  // Source remains valid for buffer-based matrix
  EXPECT_EQ(aSmallMat1.RowNumber(), aSmallRows);
  EXPECT_EQ(aSmallMat1(1, 1), 1.0);

  // --- Move Assignment ---

  // Large matrix move assignment
  MathUtils_Matrix aMatAssign1(1, aRows, 1, aCols);
  aMatAssign1.Init(5.0);

  MathUtils_Matrix aMatAssign2(1, aRows, 1, aCols);
  aMatAssign2.Init(0.0);

  aMatAssign2 = std::move(aMatAssign1);

  EXPECT_EQ(aMatAssign2(1, 1), 5.0);
  EXPECT_EQ(aMatAssign1.RowNumber(), 0);
}

TEST(MathUtilsMatrixTest, TransposeWithDifferentLowerBounds)
{
  MathUtils_Matrix aMatrix(1, 2, 0, 1);
  aMatrix(1, 0) = 1.0;
  aMatrix(1, 1) = 2.0;
  aMatrix(2, 0) = 3.0;
  aMatrix(2, 1) = 4.0;

  aMatrix.Transpose();

  EXPECT_EQ(aMatrix.LowerRow(), 0);
  EXPECT_EQ(aMatrix.LowerCol(), 1);
  EXPECT_EQ(aMatrix(0, 1), 1.0);
  EXPECT_EQ(aMatrix(0, 2), 3.0);
  EXPECT_EQ(aMatrix(1, 1), 2.0);
  EXPECT_EQ(aMatrix(1, 2), 4.0);
}

TEST(MathUtilsMatrixTest, MultiplyInPlaceWithDifferentLowerBounds)
{
  MathUtils_Matrix aLeft(1, 2, 1, 2);
  MathUtils_Matrix aRight(0, 1, 0, 1);
  for (int i = 0; i < 2; ++i)
  {
    for (int j = 0; j < 2; ++j)
    {
      aLeft(1 + i, 1 + j) = 2 * i + j + 1.0;
      aRight(i, j)        = 2 * i + j + 5.0;
    }
  }

  aLeft *= aRight;

  EXPECT_EQ(aLeft(1, 1), 19.0);
  EXPECT_EQ(aLeft(1, 2), 22.0);
  EXPECT_EQ(aLeft(2, 1), 43.0);
  EXPECT_EQ(aLeft(2, 2), 50.0);
}

TEST(MathUtilsMatrixTest, MultiplyWithTheResultAsAnOperand)
{
  MathUtils_Matrix aMatrix(1, 2, 1, 2);
  aMatrix(1, 1) = 1.0;
  aMatrix(1, 2) = 2.0;
  aMatrix(2, 1) = 3.0;
  aMatrix(2, 2) = 4.0;
  MathUtils_Matrix anIdentity(1, 2, 1, 2, 0.0);
  anIdentity(1, 1) = 1.0;
  anIdentity(2, 2) = 1.0;

  aMatrix.Multiply(aMatrix, anIdentity);
  EXPECT_EQ(aMatrix(1, 2), 2.0);
  EXPECT_EQ(aMatrix(2, 1), 3.0);

  aMatrix.Multiply(anIdentity, aMatrix);
  EXPECT_EQ(aMatrix(1, 1), 1.0);
  EXPECT_EQ(aMatrix(2, 2), 4.0);
}

TEST(MathUtilsMatrixTest, CopyOfSmallMatrixDoesNotAllocate)
{
  MathUtils_Matrix aMatrix(2, 4, 0, 2, 5.0);

  const MathUtils_Matrix aCopy(aMatrix);
  const uintptr_t        aBegin = reinterpret_cast<uintptr_t>(&aCopy);
  const uintptr_t        anItem = reinterpret_cast<uintptr_t>(&aCopy(2, 0));
  EXPECT_TRUE(anItem >= aBegin && anItem < aBegin + sizeof(MathUtils_Matrix));
  EXPECT_EQ(aCopy.LowerRow(), 2);
  EXPECT_EQ(aCopy.UpperCol(), 2);
  EXPECT_EQ(aCopy(4, 2), 5.0);
  EXPECT_NE(&aCopy(2, 0), &aMatrix(2, 0));

  MathUtils_Matrix       aLarge(1, 10, 1, 10, 3.0);
  const MathUtils_Matrix aLargeCopy(aLarge);
  EXPECT_EQ(aLargeCopy(10, 10), 3.0);
  EXPECT_NE(&aLargeCopy(1, 1), &aLarge(1, 1));
}

//==================================================================================================

TEST(MathUtilsMatrixTest, TMultiply_OperandIsAlsoTheResult)
{
  MathUtils_Matrix aLeft(1, 2, 1, 2);
  aLeft(1, 1) = 1.0;
  aLeft(1, 2) = 2.0;
  aLeft(2, 1) = 3.0;
  aLeft(2, 2) = 4.0;
  MathUtils_Matrix aRight(1, 2, 1, 2);
  aRight(1, 1) = 5.0;
  aRight(1, 2) = 6.0;
  aRight(2, 1) = 7.0;
  aRight(2, 2) = 8.0;
  MathUtils_Matrix anExpected(1, 2, 1, 2);
  anExpected.TMultiply(aLeft, aRight);

  MathUtils_Matrix aFirst = aLeft;
  aFirst.TMultiply(aFirst, aRight);
  MathUtils_Matrix aSecond = aRight;
  aSecond.TMultiply(aLeft, aSecond);
  for (int aRow = 1; aRow <= 2; ++aRow)
  {
    for (int aColumn = 1; aColumn <= 2; ++aColumn)
    {
      EXPECT_EQ(aFirst(aRow, aColumn), anExpected(aRow, aColumn));
      EXPECT_EQ(aSecond(aRow, aColumn), anExpected(aRow, aColumn));
    }
  }
}

//==================================================================================================

TEST(MathUtilsMatrixTest, OuterAndScalarProducts_IgnoreTheBoundsOfTheOperands)
{
  MathUtils_Vector aLeft(3, 4);
  aLeft(3) = 1.0;
  aLeft(4) = 2.0;
  MathUtils_Vector aRight(5, 6);
  aRight(5) = 3.0;
  aRight(6) = 4.0;

  MathUtils_Matrix aMatrix(0, 1, 0, 1);
  aMatrix.Multiply(aLeft, aRight);
  EXPECT_EQ(aMatrix(0, 0), 3.0);
  EXPECT_EQ(aMatrix(0, 1), 4.0);
  EXPECT_EQ(aMatrix(1, 0), 6.0);
  EXPECT_EQ(aMatrix(1, 1), 8.0);

  MathUtils_Vector aScaled(0, 1);
  aScaled.Multiply(2.0, aRight);
  EXPECT_EQ(aScaled(0), 6.0);
  EXPECT_EQ(aScaled(1), 8.0);
}

//==================================================================================================

TEST(MathUtilsMatrixTest, ProductWithScalarMayThrow)
{
  // Result of a large matrix is allocated, so product may throw.
  const MathUtils_Matrix aMatrix(1, 1, 1.0);
  EXPECT_FALSE(noexcept(aMatrix * 2.0));
}

namespace
{
//! Matrix with values theFirst, theFirst + 1, ... row by row.
MathUtils_Matrix makeMatrix(const int    theLowerRow,
                            const int    theNbRows,
                            const int    theLowerCol,
                            const int    theNbCols,
                            const double theFirst)
{
  MathUtils_Matrix aMatrix(theLowerRow,
                           theLowerRow + theNbRows - 1,
                           theLowerCol,
                           theLowerCol + theNbCols - 1);
  for (int i = 0; i < theNbRows; ++i)
  {
    for (int j = 0; j < theNbCols; ++j)
    {
      aMatrix(theLowerRow + i, theLowerCol + j) = theFirst + i * theNbCols + j;
    }
  }
  return aMatrix;
}

void expectMatrix(const MathUtils_Matrix& theMatrix,
                  const int               theLowerRow,
                  const int               theNbRows,
                  const int               theLowerCol,
                  const int               theNbCols,
                  const double            theFirst)
{
  ASSERT_EQ(theMatrix.RowNumber(), theNbRows);
  ASSERT_EQ(theMatrix.ColNumber(), theNbCols);
  ASSERT_EQ(theMatrix.LowerRow(), theLowerRow);
  ASSERT_EQ(theMatrix.LowerCol(), theLowerCol);
  for (int i = 0; i < theNbRows; ++i)
  {
    for (int j = 0; j < theNbCols; ++j)
    {
      EXPECT_EQ(theMatrix(theLowerRow + i, theLowerCol + j), theFirst + i * theNbCols + j);
    }
  }
}
} // namespace

TEST(MathUtilsMatrixTest, Swap_ExchangesValuesAndKeepsBounds)
{
  // 64 values are stored inside object, 65 are not.
  for (const auto& [aNbRows, aNbCols] : {std::pair(2, 3), std::pair(8, 8), std::pair(5, 13)})
  {
    for (const int aLower : {1, 0, -7})
    {
      MathUtils_Matrix aFirst  = makeMatrix(1, aNbRows, 1, aNbCols, 1.0);
      MathUtils_Matrix aSecond = makeMatrix(aLower, aNbRows, 4, aNbCols, 1000.0);
      std::swap(aFirst, aSecond);
      expectMatrix(aFirst, 1, aNbRows, 1, aNbCols, 1000.0);
      expectMatrix(aSecond, aLower, aNbRows, 4, aNbCols, 1.0);
    }
  }
}

TEST(MathUtilsMatrixTest, Storage_UpTo64ValuesInsideObject)
{
  const auto isInside = [](const MathUtils_Matrix& theMatrix) {
    const uintptr_t aBegin = reinterpret_cast<uintptr_t>(&theMatrix);
    const uintptr_t anItem = reinterpret_cast<uintptr_t>(&theMatrix.At(0, 0));
    return anItem >= aBegin && anItem < aBegin + sizeof(MathUtils_Matrix);
  };
  EXPECT_TRUE(isInside(MathUtils_Matrix(size_t(8), size_t(8))));
  EXPECT_TRUE(isInside(MathUtils_Matrix(1, 64, 5, 5)));
  EXPECT_FALSE(isInside(MathUtils_Matrix(size_t(5), size_t(13))));
  EXPECT_FALSE(isInside(MathUtils_Matrix(0, 0, -64, 0)));

  // A moved-from matrix accepts a new value, and a small one is stored inside object.
  MathUtils_Matrix       aMatrix = makeMatrix(1, 9, 1, 9, 1.0);
  const MathUtils_Matrix aTaken(std::move(aMatrix));
  aMatrix = makeMatrix(0, 2, 0, 2, 3.0);
  EXPECT_TRUE(isInside(aMatrix));
  expectMatrix(aMatrix, 1, 2, 1, 2, 3.0);
}

TEST(MathUtilsMatrixTest, NegativeBounds_GiveAccessToAllElements)
{
  const MathUtils_Matrix aMatrix = makeMatrix(-5, 5, -3, 3, 0.0);
  EXPECT_EQ(aMatrix.UpperRow(), -1);
  EXPECT_EQ(aMatrix.UpperCol(), -1);
  EXPECT_EQ(aMatrix.Value(-5, -3), 0.0);
  EXPECT_EQ(aMatrix.Value(-3, -2), 7.0);
  EXPECT_EQ(aMatrix(-1, -1), 14.0);

  MathUtils_Matrix aSingle(5, 5, 10, 10);
  aSingle.Value(5, 10) = 7.0;
  EXPECT_EQ(aSingle.At(0, 0), 7.0);
}

TEST(MathUtilsMatrixTest, MoveAssignment_TakesOwnedArray)
{
  MathUtils_Matrix aSource  = makeMatrix(1, 5, 1, 13, 1.0);
  const double*    aStorage = &aSource(1, 1);
  MathUtils_Matrix aTarget(0, 4, 2, 14, 0.0);
  aTarget = std::move(aSource);
  EXPECT_EQ(&aTarget(0, 2), aStorage);
  expectMatrix(aTarget, 0, 5, 2, 13, 1.0);
  EXPECT_EQ(aSource.RowNumber(), 0);
}

TEST(MathUtilsMatrixTest, MoveAssignment_ToMovedFromMatrix)
{
  MathUtils_Matrix       aMatrix = makeMatrix(3, 9, 0, 9, 1.0);
  const MathUtils_Matrix aTaken(std::move(aMatrix));
  ASSERT_EQ(aMatrix.RowNumber(), 0);
  aMatrix = makeMatrix(1, 2, 1, 3, 10.0);
  expectMatrix(aMatrix, 3, 2, 0, 3, 10.0);
  expectMatrix(aTaken, 3, 9, 0, 9, 1.0);
}

TEST(MathUtilsMatrixTest, MoveAssignment_ToItself)
{
  for (const int aNbCols : {8, 9})
  {
    MathUtils_Matrix  aMatrix = makeMatrix(2, 8, 1, aNbCols, 1.0);
    MathUtils_Matrix& aSame   = aMatrix;
    aMatrix                   = std::move(aSame);
    expectMatrix(aMatrix, 2, 8, 1, aNbCols, 1.0);
    aMatrix = aSame;
    expectMatrix(aMatrix, 2, 8, 1, aNbCols, 1.0);
  }
}

TEST(MathUtilsMatrixTest, MoveAssignment_BorrowedArrayIsCopied)
{
  double           aValues[65] = {};
  MathUtils_Matrix aView(NCollection_Array2<double>(aValues[0], 1, 5, 1, 13));
  MathUtils_Matrix aSource = makeMatrix(0, 5, 0, 13, 1.0);
  aView                    = std::move(aSource);
  EXPECT_EQ(&aView(1, 1), aValues);
  EXPECT_EQ(aValues[64], 65.0);
  expectMatrix(aSource, 0, 5, 0, 13, 1.0);

  MathUtils_Matrix aTarget(1, 5, 1, 13);
  aTarget    = std::move(aView);
  aValues[0] = 7.0;
  expectMatrix(aTarget, 1, 5, 1, 13, 1.0);
}

#if !defined(No_Exception) && !defined(No_Standard_DimensionMismatch)
TEST(MathUtilsMatrixTest, Assignment_DifferentDimensionsAreRejected)
{
  for (const int aNbRows : {2, 13})
  {
    MathUtils_Matrix aTarget = makeMatrix(1, aNbRows, 1, 5, 1.0);
    MathUtils_Matrix aSource = makeMatrix(1, 5, 1, 13, 5.0);
    EXPECT_THROW(aTarget = aSource, Standard_DimensionMismatch);
    EXPECT_THROW(aTarget = std::move(aSource), Standard_DimensionMismatch);
    expectMatrix(aTarget, 1, aNbRows, 1, 5, 1.0);
    expectMatrix(aSource, 1, 5, 1, 13, 5.0);
  }
}
#endif

TEST(MathUtilsMatrixTest, Division_EqualsDivisionInPlace)
{
  MathUtils_Matrix aMatrix(1, 2, 1, 3);
  for (size_t i = 0; i < 6; ++i)
  {
    aMatrix.ChangeAt(i / 3, i % 3) = 1.0 + 0.7 * static_cast<double>(i);
  }
  const MathUtils_Matrix aDivided = aMatrix / 3.0;
  aMatrix /= 3.0;
  for (size_t i = 0; i < 6; ++i)
  {
    EXPECT_EQ(aDivided.At(i / 3, i % 3), aMatrix.At(i / 3, i % 3));
  }
}

TEST(MathUtilsMatrixTest, Array2_View_SharesValuesAndBounds)
{
  double           aValues[2][3] = {{1.0, 2.0, 3.0}, {4.0, 5.0, 6.0}};
  MathUtils_Matrix aView(NCollection_Array2<double>(aValues[0][0], 1, 2, 0, 2));
  EXPECT_EQ(aView.Array2().Value(2, 0), 4.0);
  EXPECT_EQ(aView.Array2().UpperCol(), 2);
  aView.ChangeArray2().ChangeValue(1, 2) = 7.0;
  EXPECT_EQ(aValues[0][2], 7.0);
}

TEST(MathUtilsMatrixTest, Inverse_SetsBoundsAndRejectsSingular)
{
  MathUtils_Matrix aMatrix(1, 2, 3, 4, 0.0);
  aMatrix(1, 3)                  = 2.0;
  aMatrix(2, 4)                  = 4.0;
  const MathUtils_Matrix aResult = aMatrix.Inverse();
  EXPECT_EQ(aResult.LowerRow(), 1);
  EXPECT_EQ(aResult.LowerCol(), 3);
  EXPECT_EQ(aResult(2, 4), 0.25);
  aMatrix(2, 4) = 0.0;
  EXPECT_THROW(aMatrix.Invert(), StdFail_NotDone);
}
