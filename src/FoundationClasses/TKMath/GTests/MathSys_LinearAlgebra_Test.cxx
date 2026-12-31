// Copyright (c) 2026 OPEN CASCADE SAS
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

#include <MathSys_LinearAlgebra.hxx>

#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>

#include <gtest/gtest.h>

#include <cmath>

TEST(MathSys_LinearAlgebraTest, FailedUnscalingHasNoDirection)
{
  const MathUtils_Matrix           aMatrix(size_t(1), size_t(1), 1.0e-308);
  const MathUtils_Vector           aRight(size_t(1), 10.0);
  const MathSys::Utils::LinearStep aResult = MathSys::Utils::SolveLinearized(aMatrix, aRight);
  EXPECT_EQ(aResult.Status, MathUtils::Status::NumericalError);
  EXPECT_FALSE(aResult.Solution.has_value());
}

//==================================================================================================

TEST(MathSys_LinearAlgebraTest, FiniteUnscalingKeepsDirection)
{
  const MathUtils_Matrix           aMatrix(size_t(1), size_t(1), 1.0e-200);
  const MathUtils_Vector           aRight(size_t(1), 2.0);
  const MathSys::Utils::LinearStep aResult = MathSys::Utils::SolveLinearized(aMatrix, aRight);
  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0) / 2.0e200, 1.0, 1.0e-14);
}

//==================================================================================================

TEST(MathSys_LinearAlgebraTest, SolveLinearized_SmallColumnOfFullRankMatrix_IsKept)
{
  // Second column is small but independent, so rank is full.
  MathUtils_Matrix aMatrix(size_t(3), size_t(2), 0.0);
  aMatrix.ChangeAt(0, 0) = 1.0;
  aMatrix.ChangeAt(1, 1) = 1.0e-20;
  aMatrix.ChangeAt(2, 1) = 1.0e-20;
  MathUtils_Vector aRight(size_t(3), 2.0e-20);
  aRight.ChangeAt(0) = 3.0;

  const MathSys::Utils::LinearStep aResult = MathSys::Utils::SolveLinearized(aMatrix, aRight);
  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  EXPECT_EQ(aResult.Rank, 2u);
  EXPECT_NEAR(aResult.Solution->At(0), 3.0, 1.0e-14);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-14);
}

//==================================================================================================

TEST(MathSys_LinearAlgebraTest, ReduceToTriangle_SubnormalColumn_StaysFinite)
{
  // Squared norm of third column underflows to zero.
  const double     aTiny = 1.0e-310;
  MathUtils_Matrix aMatrix(3, 4);
  const double     aValues[3][4] = {{0.35, 0.0, 1.5e-308, 0.65},
                                    {0.0, 0.35, 0.0, 0.25},
                                    {0.004, -0.27, aTiny, 0.5}};
  for (size_t aRow = 0; aRow < 3; ++aRow)
  {
    for (size_t aCol = 0; aCol < 4; ++aCol)
    {
      aMatrix.ChangeAt(aRow, aCol) = aValues[aRow][aCol];
    }
  }
  MathUtils_Vector aRhs(3);
  aRhs.ChangeAt(0)      = 0.2;
  aRhs.ChangeAt(1)      = -0.3;
  aRhs.ChangeAt(2)      = 0.01;
  const double aRhsNorm = std::sqrt(0.2 * 0.2 + 0.3 * 0.3 + 0.01 * 0.01);

  MathSys::Utils::ReduceToTriangle(aMatrix, aRhs);

  double aReducedNormSq = 0.0;
  for (size_t aRow = 0; aRow < 3; ++aRow)
  {
    EXPECT_TRUE(std::isfinite(aRhs.At(aRow)));
    aReducedNormSq += aRhs.At(aRow) * aRhs.At(aRow);
    for (size_t aCol = aRow; aCol < 4; ++aCol)
    {
      EXPECT_TRUE(std::isfinite(aMatrix.At(aRow, aCol)));
    }
  }
  // Reflections keep norm of right hand side.
  EXPECT_NEAR(std::sqrt(aReducedNormSq), aRhsNorm, 1.0e-15);
}
