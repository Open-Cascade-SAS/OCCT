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

#include <math_Vector.hxx>
#include <math_Matrix.hxx>
#include <Standard_Real.hxx>
#include <Standard_Integer.hxx>
#include <Standard_DimensionError.hxx>
#include <Standard_RangeError.hxx>
#include <Standard_DivideByZero.hxx>
#include <Standard_NullValue.hxx>
#include <Precision.hxx>
#include <gp_XY.hxx>
#include <gp_XYZ.hxx>

#include <gtest/gtest.h>
#include <array>

namespace
{
// Helper function for comparing vectors with tolerance
void checkVectorsEqual(const math_Vector& theV1,
                       const math_Vector& theV2,
                       const double       theTolerance = Precision::Confusion())
{
  ASSERT_EQ(theV1.Length(), theV2.Length());
  ASSERT_EQ(theV1.Lower(), theV2.Lower());
  ASSERT_EQ(theV1.Upper(), theV2.Upper());

  for (int anI = theV1.Lower(); anI <= theV1.Upper(); anI++)
  {
    EXPECT_NEAR(theV1(anI), theV2(anI), theTolerance);
  }
}
} // namespace

// Tests for constructors
TEST(MathVectorTest, Constructors)
{
  // Test standard constructor
  math_Vector aVec1(1, 5);
  EXPECT_EQ(aVec1.Length(), 5);
  EXPECT_EQ(aVec1.Lower(), 1);
  EXPECT_EQ(aVec1.Upper(), 5);

  // Test constructor with initial value
  math_Vector aVec2(-2, 3, 2.5);
  EXPECT_EQ(aVec2.Length(), 6);
  EXPECT_EQ(aVec2.Lower(), -2);
  EXPECT_EQ(aVec2.Upper(), 3);

  for (int anI = -2; anI <= 3; anI++)
  {
    EXPECT_EQ(aVec2(anI), 2.5);
  }

  // Test constructor with external array
  double      anArray[5] = {1.0, 2.0, 3.0, 4.0, 5.0};
  math_Vector aVec3(anArray, 0, 4);
  EXPECT_EQ(aVec3.Length(), 5);
  EXPECT_EQ(aVec3.Lower(), 0);
  EXPECT_EQ(aVec3.Upper(), 4);

  for (int anI = 0; anI <= 4; anI++)
  {
    EXPECT_EQ(aVec3(anI), anArray[anI]);
  }

  // Test copy constructor
  math_Vector aVec4(aVec2);
  checkVectorsEqual(aVec2, aVec4);
}

// Tests for gp_XY and gp_XYZ constructors
TEST(MathVectorTest, GeometryConstructors)
{
  // Test gp_XY constructor
  gp_XY       anXY(3.5, 4.5);
  math_Vector aVecXY(anXY);
  EXPECT_EQ(aVecXY.Length(), 2);
  EXPECT_EQ(aVecXY.Lower(), 1);
  EXPECT_EQ(aVecXY.Upper(), 2);
  EXPECT_DOUBLE_EQ(aVecXY(1), 3.5);
  EXPECT_DOUBLE_EQ(aVecXY(2), 4.5);

  // Test gp_XYZ constructor
  gp_XYZ      anXYZ(1.1, 2.2, 3.3);
  math_Vector aVecXYZ(anXYZ);
  EXPECT_EQ(aVecXYZ.Length(), 3);
  EXPECT_EQ(aVecXYZ.Lower(), 1);
  EXPECT_EQ(aVecXYZ.Upper(), 3);
  EXPECT_DOUBLE_EQ(aVecXYZ(1), 1.1);
  EXPECT_DOUBLE_EQ(aVecXYZ(2), 2.2);
  EXPECT_DOUBLE_EQ(aVecXYZ(3), 3.3);
}

// Tests for initialization and access
TEST(MathVectorTest, InitAndAccess)
{
  math_Vector aVec(1, 4);

  // Test Init
  aVec.Init(7.0);
  for (int anI = 1; anI <= 4; anI++)
  {
    EXPECT_EQ(aVec(anI), 7.0);
  }

  // Test direct value access and modification
  aVec(2) = 15.0;
  EXPECT_EQ(aVec(2), 15.0);

  // Test Value method
  aVec.Value(3) = 25.0;
  EXPECT_EQ(aVec(3), 25.0);
  EXPECT_EQ(aVec.Value(3), 25.0);
}

// Tests for vector properties
TEST(MathVectorTest, VectorProperties)
{
  math_Vector aVec(1, 4);
  aVec(1) = 3.0;
  aVec(2) = 4.0;
  aVec(3) = 0.0;
  aVec(4) = -2.0;

  // Test Norm (should be sqrt(3^2 + 4^2 + 0^2 + (-2)^2) = sqrt(29))
  double anExpectedNorm = std::sqrt(29.0);
  EXPECT_NEAR(aVec.Norm(), anExpectedNorm, Precision::Confusion());

  // Test Norm2 (should be 29)
  EXPECT_NEAR(aVec.Norm2(), 29.0, Precision::Confusion());

  // Test Max (should return index 2, value 4.0)
  EXPECT_EQ(aVec.Max(), 2);

  // Test Min (should return index 4, value -2.0)
  EXPECT_EQ(aVec.Min(), 4);
}

// Tests for normalization
TEST(MathVectorTest, Normalization)
{
  math_Vector aVec(1, 3);
  aVec(1) = 3.0;
  aVec(2) = 4.0;
  aVec(3) = 0.0;

  double anOriginalNorm = aVec.Norm();
  EXPECT_NEAR(anOriginalNorm, 5.0, Precision::Confusion());

  // Test Normalized (creates new vector)
  math_Vector aNormalizedVec = aVec.Normalized();
  EXPECT_NEAR(aNormalizedVec.Norm(), 1.0, Precision::Confusion());
  EXPECT_NEAR(aNormalizedVec(1), 3.0 / 5.0, Precision::Confusion());
  EXPECT_NEAR(aNormalizedVec(2), 4.0 / 5.0, Precision::Confusion());
  EXPECT_NEAR(aNormalizedVec(3), 0.0, Precision::Confusion());

  // Original vector should remain unchanged
  EXPECT_NEAR(aVec.Norm(), 5.0, Precision::Confusion());

  // Test Normalize (modifies in-place)
  aVec.Normalize();
  EXPECT_NEAR(aVec.Norm(), 1.0, Precision::Confusion());
  checkVectorsEqual(aVec, aNormalizedVec);
}

// Tests for normalization exception
TEST(MathVectorTest, ZeroVectorHandling)
{
  math_Vector aZeroVec(1, 3, 0.0);

  // Test behavior with zero vector - verify it's actually zero
  EXPECT_DOUBLE_EQ(aZeroVec.Norm(), 0.0) << "Zero vector should have zero norm";

  // Test with non-zero vector for comparison
  math_Vector aNonZeroVec(1, 3);
  aNonZeroVec(1) = 1.0;
  aNonZeroVec(2) = 0.0;
  aNonZeroVec(3) = 0.0;

  EXPECT_DOUBLE_EQ(aNonZeroVec.Norm(), 1.0) << "Unit vector should have norm 1";
  aNonZeroVec.Normalize();
  EXPECT_DOUBLE_EQ(aNonZeroVec.Norm(), 1.0) << "Normalized vector should have norm 1";
}

// Tests for inversion
TEST(MathVectorTest, Inversion)
{
  math_Vector aVec(1, 5);
  aVec(1) = 1.0;
  aVec(2) = 2.0;
  aVec(3) = 3.0;
  aVec(4) = 4.0;
  aVec(5) = 5.0;

  // Test Inverse (creates new vector)
  math_Vector anInverseVec = aVec.Inverse();
  EXPECT_EQ(anInverseVec(1), 5.0);
  EXPECT_EQ(anInverseVec(2), 4.0);
  EXPECT_EQ(anInverseVec(3), 3.0);
  EXPECT_EQ(anInverseVec(4), 2.0);
  EXPECT_EQ(anInverseVec(5), 1.0);

  // Original vector should remain unchanged
  EXPECT_EQ(aVec(1), 1.0);
  EXPECT_EQ(aVec(5), 5.0);

  // Test Invert (modifies in-place)
  aVec.Invert();
  checkVectorsEqual(aVec, anInverseVec);
}

// Tests for scalar operations
TEST(MathVectorTest, ScalarOperations)
{
  math_Vector aVec(1, 3);
  aVec(1) = 2.0;
  aVec(2) = 4.0;
  aVec(3) = 6.0;

  // Test multiplication by scalar
  math_Vector aMulResult = aVec.Multiplied(2.5);
  EXPECT_EQ(aMulResult(1), 5.0);
  EXPECT_EQ(aMulResult(2), 10.0);
  EXPECT_EQ(aMulResult(3), 15.0);

  // Test TMultiplied (should be same as Multiplied for scalar)
  math_Vector aTMulResult = aVec.TMultiplied(2.5);
  checkVectorsEqual(aMulResult, aTMulResult);

  // Test in-place multiplication
  aVec.Multiply(0.5);
  EXPECT_EQ(aVec(1), 1.0);
  EXPECT_EQ(aVec(2), 2.0);
  EXPECT_EQ(aVec(3), 3.0);

  // Test operator*= for scalar
  aVec *= 3.0;
  EXPECT_EQ(aVec(1), 3.0);
  EXPECT_EQ(aVec(2), 6.0);
  EXPECT_EQ(aVec(3), 9.0);

  // Test division by scalar
  math_Vector aDivResult = aVec.Divided(3.0);
  EXPECT_EQ(aDivResult(1), 1.0);
  EXPECT_EQ(aDivResult(2), 2.0);
  EXPECT_EQ(aDivResult(3), 3.0);

  // Test in-place division
  aVec.Divide(3.0);
  checkVectorsEqual(aVec, aDivResult);

  // Test operator/= for scalar
  aVec *= 6.0; // Set to [6, 12, 18]
  aVec /= 2.0;
  EXPECT_EQ(aVec(1), 3.0);
  EXPECT_EQ(aVec(2), 6.0);
  EXPECT_EQ(aVec(3), 9.0);
}

// Tests for division by zero
TEST(MathVectorTest, DivisionOperations)
{
  math_Vector aVec(1, 3, 2.0);

  // Test normal division operations
  aVec.Divide(2.0);
  EXPECT_DOUBLE_EQ(aVec(1), 1.0) << "Division should work correctly";

  math_Vector aVec2(1, 3, 4.0);
  math_Vector aResult = aVec2.Divided(2.0);
  EXPECT_DOUBLE_EQ(aResult(1), 2.0) << "Divided method should work correctly";
}

// Tests for vector addition and subtraction
TEST(MathVectorTest, VectorAdditionSubtraction)
{
  math_Vector aVec1(1, 3);
  aVec1(1) = 1.0;
  aVec1(2) = 2.0;
  aVec1(3) = 3.0;

  math_Vector aVec2(1, 3);
  aVec2(1) = 4.0;
  aVec2(2) = 5.0;
  aVec2(3) = 6.0;

  // Test Added
  math_Vector anAddResult = aVec1.Added(aVec2);
  EXPECT_EQ(anAddResult(1), 5.0);
  EXPECT_EQ(anAddResult(2), 7.0);
  EXPECT_EQ(anAddResult(3), 9.0);

  // Test operator+
  math_Vector anAddResult2 = aVec1 + aVec2;
  checkVectorsEqual(anAddResult, anAddResult2);

  // Test Subtracted
  math_Vector aSubResult = aVec1.Subtracted(aVec2);
  EXPECT_EQ(aSubResult(1), -3.0);
  EXPECT_EQ(aSubResult(2), -3.0);
  EXPECT_EQ(aSubResult(3), -3.0);

  // Test operator-
  math_Vector aSubResult2 = aVec1 - aVec2;
  checkVectorsEqual(aSubResult, aSubResult2);

  // Test in-place Add
  math_Vector aVecCopy1(aVec1);
  aVecCopy1.Add(aVec2);
  checkVectorsEqual(aVecCopy1, anAddResult);

  // Test operator+=
  math_Vector aVecCopy2(aVec1);
  aVecCopy2 += aVec2;
  checkVectorsEqual(aVecCopy2, anAddResult);

  // Test in-place Subtract
  math_Vector aVecCopy3(aVec1);
  aVecCopy3.Subtract(aVec2);
  checkVectorsEqual(aVecCopy3, aSubResult);

  // Test operator-=
  math_Vector aVecCopy4(aVec1);
  aVecCopy4 -= aVec2;
  checkVectorsEqual(aVecCopy4, aSubResult);
}

// Tests for vector operations with different bounds
TEST(MathVectorTest, VectorOperationsDifferentBounds)
{
  math_Vector aVec1(0, 2);
  aVec1(0) = 1.0;
  aVec1(1) = 2.0;
  aVec1(2) = 3.0;

  math_Vector aVec2(-1, 1);
  aVec2(-1) = 4.0;
  aVec2(0)  = 5.0;
  aVec2(1)  = 6.0;

  // Should work fine - same length, different bounds
  math_Vector anAddResult = aVec1.Added(aVec2);
  EXPECT_EQ(anAddResult(0), 5.0); // 1.0 + 4.0
  EXPECT_EQ(anAddResult(1), 7.0); // 2.0 + 5.0
  EXPECT_EQ(anAddResult(2), 9.0); // 3.0 + 6.0
}

// Tests for dimension errors

// Tests for dot product
TEST(MathVectorTest, DotProduct)
{
  math_Vector aVec1(1, 3);
  aVec1(1) = 1.0;
  aVec1(2) = 2.0;
  aVec1(3) = 3.0;

  math_Vector aVec2(1, 3);
  aVec2(1) = 4.0;
  aVec2(2) = 5.0;
  aVec2(3) = 6.0;

  // Test dot product (1*4 + 2*5 + 3*6 = 4 + 10 + 18 = 32)
  double aDotProduct = aVec1.Multiplied(aVec2);
  EXPECT_EQ(aDotProduct, 32.0);

  // Test operator*
  double aDotProduct2 = aVec1 * aVec2;
  EXPECT_EQ(aDotProduct, aDotProduct2);
}

// Tests for Set operation
TEST(MathVectorTest, SetOperation)
{
  math_Vector aVec(1, 6);
  aVec.Init(0.0);

  math_Vector aSubVec(1, 3);
  aSubVec(1) = 10.0;
  aSubVec(2) = 20.0;
  aSubVec(3) = 30.0;

  // Set elements from index 2 to 4
  aVec.Set(2, 4, aSubVec);

  EXPECT_EQ(aVec(1), 0.0);
  EXPECT_EQ(aVec(2), 10.0);
  EXPECT_EQ(aVec(3), 20.0);
  EXPECT_EQ(aVec(4), 30.0);
  EXPECT_EQ(aVec(5), 0.0);
  EXPECT_EQ(aVec(6), 0.0);
}

// Tests for Slice operation
TEST(MathVectorTest, SliceOperation)
{
  math_Vector aVec(1, 6);
  aVec(1) = 10.0;
  aVec(2) = 20.0;
  aVec(3) = 30.0;
  aVec(4) = 40.0;
  aVec(5) = 50.0;
  aVec(6) = 60.0;

  // Test normal slice (ascending)
  math_Vector aSlice1 = aVec.Slice(2, 4);
  EXPECT_EQ(aSlice1.Length(), 3);
  EXPECT_EQ(aSlice1.Lower(), 2);
  EXPECT_EQ(aSlice1.Upper(), 4);
  EXPECT_EQ(aSlice1(2), 20.0);
  EXPECT_EQ(aSlice1(3), 30.0);
  EXPECT_EQ(aSlice1(4), 40.0);

  // Test reverse slice (descending indices)
  math_Vector aSlice2 = aVec.Slice(4, 2);
  EXPECT_EQ(aSlice2.Length(), 3);
  EXPECT_EQ(aSlice2.Lower(), 2);
  EXPECT_EQ(aSlice2.Upper(), 4);
  EXPECT_EQ(aSlice2(2), 20.0); // Copy from original aVec(2)
  EXPECT_EQ(aSlice2(3), 30.0); // Copy from original aVec(3)
  EXPECT_EQ(aSlice2(4), 40.0); // Copy from original aVec(4)
}

// Tests for vector-matrix operations
TEST(MathVectorTest, VectorMatrixOperations)
{
  // Create test matrix [2x3]
  math_Matrix aMat(1, 2, 1, 3);
  aMat(1, 1) = 1.0;
  aMat(1, 2) = 2.0;
  aMat(1, 3) = 3.0;
  aMat(2, 1) = 4.0;
  aMat(2, 2) = 5.0;
  aMat(2, 3) = 6.0;

  // Create test vectors
  math_Vector aVec1(1, 2); // For left multiplication
  aVec1(1) = 2.0;
  aVec1(2) = 3.0;

  math_Vector aVec2(1, 3); // For right multiplication
  aVec2(1) = 1.0;
  aVec2(2) = 2.0;
  aVec2(3) = 3.0;

  // Test vector * matrix (should produce vector of size 3)
  math_Vector aResult1 = aVec1.Multiplied(aMat);
  EXPECT_EQ(aResult1.Length(), 3);
  // aResult1 = [2, 3] * [[1,2,3],[4,5,6]] = [2*1+3*4, 2*2+3*5, 2*3+3*6] = [14, 19, 24]
  EXPECT_EQ(aResult1(1), 14.0);
  EXPECT_EQ(aResult1(2), 19.0);
  EXPECT_EQ(aResult1(3), 24.0);

  // Test vector multiplication with matrix using Multiply method
  math_Vector aResult2(1, 3);
  aResult2.Multiply(aVec1, aMat);
  checkVectorsEqual(aResult1, aResult2);

  // Test matrix * vector using Multiply method
  math_Vector aResult3(1, 2);
  aResult3.Multiply(aMat, aVec2);
  // aResult3 = [[1,2,3],[4,5,6]] * [1,2,3] = [1*1+2*2+3*3, 4*1+5*2+6*3] = [14, 32]
  EXPECT_EQ(aResult3(1), 14.0);
  EXPECT_EQ(aResult3(2), 32.0);
}

// Tests for transpose matrix operations
TEST(MathVectorTest, TransposeMatrixOperations)
{
  // Create test matrix [2x3]
  math_Matrix aMat(1, 2, 1, 3);
  aMat(1, 1) = 1.0;
  aMat(1, 2) = 2.0;
  aMat(1, 3) = 3.0;
  aMat(2, 1) = 4.0;
  aMat(2, 2) = 5.0;
  aMat(2, 3) = 6.0;

  math_Vector aVec1(1, 2);
  aVec1(1) = 2.0;
  aVec1(2) = 3.0;

  math_Vector aVec2(1, 3);
  aVec2(1) = 1.0;
  aVec2(2) = 2.0;
  aVec2(3) = 3.0;

  // Test TMultiply (matrix^T * vector)
  math_Vector aResult1(1, 3);
  aResult1.TMultiply(aMat, aVec1);
  // aMat^T * aVec1 = [[1,4],[2,5],[3,6]] * [2,3] = [1*2+4*3, 2*2+5*3, 3*2+6*3] = [14, 19, 24]
  EXPECT_EQ(aResult1(1), 14.0);
  EXPECT_EQ(aResult1(2), 19.0);
  EXPECT_EQ(aResult1(3), 24.0);

  // Test TMultiply (vector * matrix^T)
  math_Vector aResult2(1, 2);
  aResult2.TMultiply(aVec2, aMat);
  // aVec2 * aMat^T = [1,2,3] * [[1,4],[2,5],[3,6]] = [1*1+2*2+3*3, 1*4+2*5+3*6] = [14, 32]
  EXPECT_EQ(aResult2(1), 14.0);
  EXPECT_EQ(aResult2(2), 32.0);
}

// Tests for matrix dimension errors

// Tests for three-operand operations
TEST(MathVectorTest, ThreeOperandOperations)
{
  math_Vector aVec1(1, 3);
  aVec1(1) = 1.0;
  aVec1(2) = 2.0;
  aVec1(3) = 3.0;

  math_Vector aVec2(1, 3);
  aVec2(1) = 4.0;
  aVec2(2) = 5.0;
  aVec2(3) = 6.0;

  math_Vector aResult(1, 3);

  // Test Add(left, right)
  aResult.Add(aVec1, aVec2);
  EXPECT_EQ(aResult(1), 5.0);
  EXPECT_EQ(aResult(2), 7.0);
  EXPECT_EQ(aResult(3), 9.0);

  // Test Subtract(left, right)
  aResult.Subtract(aVec1, aVec2);
  EXPECT_EQ(aResult(1), -3.0);
  EXPECT_EQ(aResult(2), -3.0);
  EXPECT_EQ(aResult(3), -3.0);

  // Test Multiply(scalar, vector)
  aResult.Multiply(2.5, aVec1);
  EXPECT_EQ(aResult(1), 2.5);
  EXPECT_EQ(aResult(2), 5.0);
  EXPECT_EQ(aResult(3), 7.5);
}

// Tests for Opposite operation
TEST(MathVectorTest, OppositeOperation)
{
  math_Vector aVec(1, 3);
  aVec(1) = 1.0;
  aVec(2) = -2.0;
  aVec(3) = 3.0;

  math_Vector anOpposite = aVec.Opposite();
  EXPECT_EQ(anOpposite(1), -1.0);
  EXPECT_EQ(anOpposite(2), 2.0);
  EXPECT_EQ(anOpposite(3), -3.0);

  // Test unary minus operator
  math_Vector anOpposite2 = -aVec;
  checkVectorsEqual(anOpposite, anOpposite2);
}

// Tests for assignment operations
TEST(MathVectorTest, AssignmentOperations)
{
  math_Vector aVec1(1, 3);
  aVec1(1) = 1.0;
  aVec1(2) = 2.0;
  aVec1(3) = 3.0;

  math_Vector aVec2(1, 3);
  aVec2.Init(0.0);

  // Test Initialized
  aVec2.Initialized(aVec1);
  checkVectorsEqual(aVec1, aVec2);

  // Test operator=
  math_Vector aVec3(1, 3);
  aVec3 = aVec1;
  checkVectorsEqual(aVec1, aVec3);
}

// Tests for friend operators
TEST(MathVectorTest, FriendOperators)
{
  math_Vector aVec(1, 3);
  aVec(1) = 2.0;
  aVec(2) = 4.0;
  aVec(3) = 6.0;

  // Test scalar * vector
  math_Vector aResult1 = 3.0 * aVec;
  EXPECT_EQ(aResult1(1), 6.0);
  EXPECT_EQ(aResult1(2), 12.0);
  EXPECT_EQ(aResult1(3), 18.0);

  // Test vector * scalar
  math_Vector aResult2 = aVec * 2.5;
  EXPECT_EQ(aResult2(1), 5.0);
  EXPECT_EQ(aResult2(2), 10.0);
  EXPECT_EQ(aResult2(3), 15.0);

  // Test vector / scalar
  math_Vector aResult3 = aVec / 2.0;
  EXPECT_EQ(aResult3(1), 1.0);
  EXPECT_EQ(aResult3(2), 2.0);
  EXPECT_EQ(aResult3(3), 3.0);
}

// Tests for edge cases and boundary conditions
TEST(MathVectorTest, EdgeCases)
{
  // Test single element vector
  math_Vector aSingleVec(5, 5, 42.0);
  EXPECT_EQ(aSingleVec.Length(), 1);
  EXPECT_EQ(aSingleVec(5), 42.0);
  EXPECT_EQ(aSingleVec.Max(), 5);
  EXPECT_EQ(aSingleVec.Min(), 5);

  // Test negative indices
  math_Vector aNegVec(-2, 1);
  aNegVec(-2) = 10.0;
  aNegVec(-1) = 20.0;
  aNegVec(0)  = 30.0;
  aNegVec(1)  = 40.0;

  EXPECT_EQ(aNegVec.Length(), 4);
  EXPECT_EQ(aNegVec.Lower(), -2);
  EXPECT_EQ(aNegVec.Upper(), 1);
  EXPECT_EQ(aNegVec.Max(), 1);
  EXPECT_EQ(aNegVec.Min(), -2);
}

// Tests for Move Semantics
TEST(MathVectorTest, MoveSemantics)
{
  // --- Move Constructor ---

  // Large vector (heap allocated)
  int         aLen = 100;
  math_Vector aVec1(1, aLen);
  for (int i = 1; i <= aLen; ++i)
  {
    aVec1(i) = static_cast<double>(i);
  }

  // Move aVec1 to aVec2
  math_Vector aVec2(std::move(aVec1));

  EXPECT_EQ(aVec2.Length(), aLen);
  EXPECT_EQ(aVec2(1), 1.0);
  EXPECT_EQ(aVec2(aLen), static_cast<double>(aLen));

  // Verify source state (length should be 0 after move for NCollection_Array1)
  // Note: calling Length() is safe as it just returns size.
  EXPECT_EQ(aVec1.Length(), 0);

  // Small vector (buffer allocated)
  int         aSmallLen = 10;
  math_Vector aSmallVec1(1, aSmallLen);
  for (int i = 1; i <= aSmallLen; ++i)
  {
    aSmallVec1(i) = static_cast<double>(i);
  }

  // Move aSmallVec1 to aSmallVec2 (should copy because of buffer)
  math_Vector aSmallVec2(std::move(aSmallVec1));

  EXPECT_EQ(aSmallVec2.Length(), aSmallLen);
  EXPECT_EQ(aSmallVec2(1), 1.0);

  // Source remains valid for buffer-based vector
  EXPECT_EQ(aSmallVec1.Length(), aSmallLen);
  EXPECT_EQ(aSmallVec1(1), 1.0);

  // --- Move Assignment ---

  // Large vector move assignment
  math_Vector aVecAssign1(1, aLen);
  for (int i = 1; i <= aLen; ++i)
  {
    aVecAssign1(i) = static_cast<double>(i);
  }

  math_Vector aVecAssign2(1, aLen);
  aVecAssign2.Init(0.0);

  aVecAssign2 = std::move(aVecAssign1);

  EXPECT_EQ(aVecAssign2.Length(), aLen);
  EXPECT_EQ(aVecAssign2(1), 1.0);

  EXPECT_EQ(aVecAssign1.Length(), 0);
}

// Tests for Resize operation
TEST(MathVectorTest, Resize_StackToStack_SameSize)
{
  // Small vector that fits in stack buffer (THE_BUFFER_SIZE = 32)
  math_Vector aVec(1, 10);
  for (int i = 1; i <= 10; ++i)
  {
    aVec(i) = static_cast<double>(i);
  }

  // Resize to same size - data should be preserved
  aVec.Resize(10);

  EXPECT_EQ(aVec.Length(), 10);
  EXPECT_EQ(aVec.Lower(), 1);
  EXPECT_EQ(aVec.Upper(), 10);
  for (int i = 1; i <= 10; ++i)
  {
    EXPECT_DOUBLE_EQ(aVec(i), static_cast<double>(i));
  }
}

TEST(MathVectorTest, Resize_StackToStack_Grow)
{
  // Small vector
  math_Vector aVec(1, 5);
  for (int i = 1; i <= 5; ++i)
  {
    aVec(i) = static_cast<double>(i * 10);
  }

  // Grow but still within stack buffer
  aVec.Resize(20);

  EXPECT_EQ(aVec.Length(), 20);
  EXPECT_EQ(aVec.Lower(), 1);
  EXPECT_EQ(aVec.Upper(), 20);

  // Original data should be preserved
  for (int i = 1; i <= 5; ++i)
  {
    EXPECT_DOUBLE_EQ(aVec(i), static_cast<double>(i * 10));
  }
}

TEST(MathVectorTest, Resize_StackToStack_Shrink)
{
  // Small vector
  math_Vector aVec(1, 20);
  for (int i = 1; i <= 20; ++i)
  {
    aVec(i) = static_cast<double>(i);
  }

  // Shrink but still within stack buffer
  aVec.Resize(10);

  EXPECT_EQ(aVec.Length(), 10);
  EXPECT_EQ(aVec.Lower(), 1);
  EXPECT_EQ(aVec.Upper(), 10);

  // Data within new range should be preserved
  for (int i = 1; i <= 10; ++i)
  {
    EXPECT_DOUBLE_EQ(aVec(i), static_cast<double>(i));
  }
}

TEST(MathVectorTest, Resize_StackToHeap)
{
  // Small vector that fits in stack
  math_Vector aVec(1, 20);
  for (int i = 1; i <= 20; ++i)
  {
    aVec(i) = static_cast<double>(i);
  }

  // Resize to larger than stack buffer (>32)
  aVec.Resize(50);

  EXPECT_EQ(aVec.Length(), 50);
  EXPECT_EQ(aVec.Lower(), 1);
  EXPECT_EQ(aVec.Upper(), 50);

  // Original data should be preserved
  for (int i = 1; i <= 20; ++i)
  {
    EXPECT_DOUBLE_EQ(aVec(i), static_cast<double>(i));
  }
}

TEST(MathVectorTest, Resize_HeapToStack)
{
  // Large vector on heap
  math_Vector aVec(1, 50);
  for (int i = 1; i <= 50; ++i)
  {
    aVec(i) = static_cast<double>(i);
  }

  // Resize to fit in stack buffer
  aVec.Resize(20);

  EXPECT_EQ(aVec.Length(), 20);
  EXPECT_EQ(aVec.Lower(), 1);
  EXPECT_EQ(aVec.Upper(), 20);

  // Data within new range should be preserved
  for (int i = 1; i <= 20; ++i)
  {
    EXPECT_DOUBLE_EQ(aVec(i), static_cast<double>(i));
  }
}

TEST(MathVectorTest, Resize_HeapToHeap)
{
  // Large vector on heap
  math_Vector aVec(1, 50);
  for (int i = 1; i <= 50; ++i)
  {
    aVec(i) = static_cast<double>(i);
  }

  // Resize to different heap size
  aVec.Resize(100);

  EXPECT_EQ(aVec.Length(), 100);
  EXPECT_EQ(aVec.Lower(), 1);
  EXPECT_EQ(aVec.Upper(), 100);

  // Original data should be preserved
  for (int i = 1; i <= 50; ++i)
  {
    EXPECT_DOUBLE_EQ(aVec(i), static_cast<double>(i));
  }
}

TEST(MathVectorTest, Resize_NegativeLowerBound)
{
  // Vector with negative lower bound
  math_Vector aVec(-5, 5);
  for (int i = -5; i <= 5; ++i)
  {
    aVec(i) = static_cast<double>(i);
  }

  // Resize - lower bound preserved
  aVec.Resize(8);

  EXPECT_EQ(aVec.Length(), 8);
  EXPECT_EQ(aVec.Lower(), -5);
  EXPECT_EQ(aVec.Upper(), 2);

  // Original data should be preserved
  for (int i = -5; i <= 2; ++i)
  {
    EXPECT_DOUBLE_EQ(aVec(i), static_cast<double>(i));
  }
}

//==================================================================================================

TEST(MathVectorTest, ResizeBoundsRebindsByStoragePosition)
{
  math_Vector aVector(-2, 2);
  for (size_t anIndex = 0; anIndex < aVector.Size(); ++anIndex)
  {
    aVector.ChangeAt(anIndex) = double(anIndex) + 0.25;
  }
  const double* aStorage = aVector.Array1().Data();
  aVector.Resize(7, 11);
  EXPECT_EQ(aVector.Lower(), 7);
  EXPECT_EQ(aVector.Upper(), 11);
  EXPECT_EQ(aVector.Array1().Data(), aStorage);
  for (size_t anIndex = 0; anIndex < aVector.Size(); ++anIndex)
  {
    EXPECT_DOUBLE_EQ(aVector.At(anIndex), double(anIndex) + 0.25);
  }
  aVector.Resize(-9, -5, false);
  EXPECT_EQ(aVector.Lower(), -9);
  EXPECT_EQ(aVector.Upper(), -5);
  EXPECT_EQ(aVector.Array1().Data(), aStorage);
  EXPECT_DOUBLE_EQ(aVector(-9), 0.25);
  aVector.Resize(3);
  EXPECT_EQ(aVector.Lower(), -9);
  EXPECT_EQ(aVector.Upper(), -7);
  EXPECT_DOUBLE_EQ(aVector(-7), 2.25);

  const int   aLast = IntegerLast();
  math_Vector aHigh(aLast - 1, aLast, 4.0);
  aHigh.Resize(2);
  EXPECT_EQ(aHigh.Lower(), aLast - 1);
  EXPECT_EQ(aHigh.Upper(), aLast);
  EXPECT_DOUBLE_EQ(aHigh.At(1), 4.0);
}

//==================================================================================================

TEST(MathVectorTest, ResizeBoundsPreservesPrefixAcrossInlineThreshold)
{
  math_Vector aVector(-5, 25);
  aVector.Init(0.5);
  for (const int aNewSize : std::array<int, 6>{32, 33, 65, 31, 0, 2})
  {
    SCOPED_TRACE(aNewSize);
    const size_t anOldSize = aVector.Size();
    aVector.Resize(4, 4 + aNewSize - 1);
    EXPECT_EQ(aVector.Lower(), 4);
    EXPECT_EQ(aVector.Upper(), 4 + aNewSize - 1);
    EXPECT_EQ(aVector.Length(), aNewSize);
    EXPECT_EQ(aVector.Array1().IsDeletable(), aNewSize > 32);
    for (size_t anIndex = 0; anIndex < std::min(anOldSize, aVector.Size()); ++anIndex)
    {
      EXPECT_DOUBLE_EQ(aVector.At(anIndex), 0.5);
    }
    aVector.Init(0.5);
  }
}

//==================================================================================================

TEST(MathVectorTest, ResizeBoundsWithoutCopyAllowsInitialization)
{
  math_Vector aVector(1, 32, 9.0);
  for (const int aNewSize : std::array<int, 3>{33, 64, 16})
  {
    aVector.Resize(-7, aNewSize - 8, false);
    aVector.Init(2.5);
    EXPECT_EQ(aVector.Lower(), -7);
    EXPECT_EQ(aVector.Length(), aNewSize);
    EXPECT_EQ(aVector.Array1().IsDeletable(), aNewSize > 32);
    for (size_t anIndex = 0; anIndex < aVector.Size(); ++anIndex)
    {
      EXPECT_DOUBLE_EQ(aVector.At(anIndex), 2.5);
    }
  }
}

//==================================================================================================

TEST(MathVectorTest, ResizeBoundsSupportsIntegerAndFloatItems)
{
  math_VectorBase<int> anIntegers(-1, 1, 7);
  anIntegers.Resize(5, 37);
  EXPECT_EQ(anIntegers.Lower(), 5);
  EXPECT_EQ(anIntegers.Upper(), 37);
  EXPECT_TRUE(anIntegers.Array1().IsDeletable());
  for (size_t anIndex = 0; anIndex < 3; ++anIndex)
  {
    EXPECT_EQ(anIntegers.At(anIndex), 7);
  }
  anIntegers.Resize(-2, 0, false);
  anIntegers.Init(3);
  EXPECT_FALSE(anIntegers.Array1().IsDeletable());
  EXPECT_EQ(anIntegers(-2), 3);
  EXPECT_EQ(anIntegers(0), 3);
  math_VectorBase<float> aFloats(0, 3, 0.5f);
  aFloats.Resize(-2, 1);
  EXPECT_EQ(aFloats.Lower(), -2);
  EXPECT_EQ(aFloats.Upper(), 1);
  EXPECT_FLOAT_EQ(aFloats(-2), 0.5f);
  EXPECT_FLOAT_EQ(aFloats(1), 0.5f);
}

//==================================================================================================

TEST(MathVectorTest, ResizeBoundsDetachesBorrowedStorageOnlyOnSizeChange)
{
  std::array<double, 64> aStorage;
  for (size_t anIndex = 0; anIndex < aStorage.size(); ++anIndex)
  {
    aStorage[anIndex] = double(anIndex) + 1.0;
  }
  {
    math_Vector aVector(aStorage.data(), -3, 5);
    aVector.Resize(4, 12, false);
    EXPECT_EQ(aVector.Array1().Data(), aStorage.data());
    EXPECT_FALSE(aVector.Array1().IsDeletable());
    aVector.Resize(4, 19);
    EXPECT_NE(aVector.Array1().Data(), aStorage.data());
    EXPECT_FALSE(aVector.Array1().IsDeletable());
    for (size_t anIndex = 0; anIndex < 9; ++anIndex)
    {
      EXPECT_DOUBLE_EQ(aVector.At(anIndex), aStorage[anIndex]);
    }
    aVector.Init(-1.0);
  }
  for (const int aNewSize : {32, 65})
  {
    math_Vector aVector(aStorage.data(), 1, 64);
    aVector.Resize(5, 4 + aNewSize);
    EXPECT_NE(aVector.Array1().Data(), aStorage.data());
    EXPECT_EQ(aVector.Array1().IsDeletable(), aNewSize > 32);
    for (size_t anIndex = 0; anIndex < std::min(size_t{64}, aVector.Size()); ++anIndex)
    {
      EXPECT_DOUBLE_EQ(aVector.At(anIndex), aStorage[anIndex]);
    }
    aVector.Init(-1.0);
  }
  {
    math_Vector aVector(aStorage.data(), 1, 9);
    aVector.Resize(12);
    for (size_t anIndex = 0; anIndex < 9; ++anIndex)
    {
      EXPECT_DOUBLE_EQ(aVector.At(anIndex), aStorage[anIndex]);
    }
    aVector.Init(-1.0);
  }
  {
    math_Vector aVector(aStorage.data(), 1, 64);
    aVector.Resize(-5, 4, false);
    aVector.Init(-1.0);
  }
  for (size_t anIndex = 0; anIndex < aStorage.size(); ++anIndex)
  {
    EXPECT_DOUBLE_EQ(aStorage[anIndex], double(anIndex) + 1.0);
  }
}

// OCC524: math_Vector::Multiply(vector, matrix) and TMultiply(vector, matrix).
// Reference values from the original Draw Harness test:
//   Vector(1..6) filled with 5.0, Matrix(1..6, 1..6) filled with 4.0
//   Vector1 = Vector * Matrix  -> each component = 6 * 5 * 4 = 120
//   After Matrix(2,1) += 1 (-> 5):
//   Vector2 = Vector * Matrix^T -> component 2 = 5*5 + 5*4*5 = 25+100 = 125, rest = 120

TEST(MathVectorTest, Multiply_RowVectorByMatrix_AllComponentsEqual)
{
  const int   aLow = 1, aHigh = 6;
  math_Vector aVec(aLow, aHigh, 5.0);
  math_Matrix aMat(aLow, aHigh, aLow, aHigh, 4.0);
  math_Vector aResult(aLow, aHigh);

  aResult.Multiply(aVec, aMat);

  for (int i = aLow; i <= aHigh; ++i)
  {
    EXPECT_DOUBLE_EQ(aResult(i), 120.0);
  }
}

TEST(MathVectorTest, TMultiply_RowVectorByTransposedMatrix_ModifiedComponent)
{
  const int   aLow = 1, aHigh = 6;
  math_Vector aVec(aLow, aHigh, 5.0);
  math_Matrix aMat(aLow, aHigh, aLow, aHigh, 4.0);
  math_Vector aResult(aLow, aHigh);

  // Modify one element to create an asymmetry in the transposed multiply
  aMat(aLow + 1, aLow) += 1.0;

  aResult.TMultiply(aVec, aMat);

  EXPECT_DOUBLE_EQ(aResult(1), 120.0);
  EXPECT_DOUBLE_EQ(aResult(2), 125.0);
  for (int i = 3; i <= aHigh; ++i)
  {
    EXPECT_DOUBLE_EQ(aResult(i), 120.0);
  }
}
