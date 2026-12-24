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

#include <BlendFunc_LinearSystem.pxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>

#include <gtest/gtest.h>

#include <limits>
#include <optional>

namespace
{
//! Matrix ((1, 1), (1, theLast)), singular if theLast is 1.
MathUtils_Matrix matrix(const double theLast)
{
  MathUtils_Matrix aMatrix(1, 2, 1, 2, 1.0);
  aMatrix(2, 2) = theLast;
  return aMatrix;
}
} // namespace

TEST(BlendFunc_LinearSystemTest, Solve_RegularMatrix_ReturnsSolution)
{
  const BlendFunc_LinearSystem aSystem(matrix(3.0), BlendFunc_LinearSystem::THE_MIN_PIVOT);
  MathUtils_Vector             aX(1, 2);
  aX(1) = 3.0;
  aX(2) = 7.0;
  ASSERT_TRUE(aSystem.Solve(aX));
  EXPECT_NEAR(aX(1), 1.0, 1.0e-14);
  EXPECT_NEAR(aX(2), 2.0, 1.0e-14);
}

TEST(BlendFunc_LinearSystemTest, Solve_SingularMatrix_ReturnsShortestSolution)
{
  for (const std::optional<double>& aMinPivot :
       {std::optional<double>(BlendFunc_LinearSystem::THE_MIN_PIVOT), std::optional<double>()})
  {
    const BlendFunc_LinearSystem aSystem(matrix(1.0), aMinPivot);
    MathUtils_Vector             aX(1, 2, 2.0);
    ASSERT_TRUE(aSystem.Solve(aX));
    EXPECT_NEAR(aX(1), 1.0, 1.0e-14);
    EXPECT_NEAR(aX(2), 1.0, 1.0e-14);
  }
}

TEST(BlendFunc_LinearSystemTest, Solve_RightSideNotFinite_ReturnsFalse)
{
  for (const double aLast : {1.0, 3.0})
  {
    const BlendFunc_LinearSystem aSystem(matrix(aLast), BlendFunc_LinearSystem::THE_MIN_PIVOT);
    MathUtils_Vector             aX(1, 2, 1.0);
    aX(1) = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(aSystem.Solve(aX));
  }
}

TEST(BlendFunc_LinearSystemTest, Solve_MatrixNotFinite_ReturnsFalse)
{
  const BlendFunc_LinearSystem aSystem(matrix(std::numeric_limits<double>::infinity()),
                                       BlendFunc_LinearSystem::THE_MIN_PIVOT);
  MathUtils_Vector             aX(1, 2, 1.0);
  EXPECT_FALSE(aSystem.Solve(aX));
}
