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

#include <MathOpt_Uzawa.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>
#include <gtest/gtest.h>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-6;
} // namespace

//=================================================================================================

TEST(MathOpt_UzawaTest, SimpleEqualityConstraints_ReturnsExactSolution)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 2.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = 2.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 5.0;
  aSecont.ChangeAt(1) = 4.0;
  aStart.ChangeAt(0)  = 0.0;
  aStart.ChangeAt(1)  = 0.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, SquareConsistentSystem_ReturnsExactSolution)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 3.0;
  aSecont.ChangeAt(1) = 1.0;
  aStart.ChangeAt(0)  = 0.0;
  aStart.ChangeAt(1)  = 0.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, SingleInequality_SatisfiesConstraint)
{
  MathUtils_Matrix aCont(1, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  MathUtils_Vector aSecont(1), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aStart.ChangeAt(0)  = 1.0;
  aStart.ChangeAt(1)  = 1.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 0);

  ASSERT_TRUE(aResult.IsDone());
  // Start satisfies inequality, so it is kept.
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);

  aStart.ChangeAt(0)                   = 3.0;
  aStart.ChangeAt(1)                   = 3.0;
  const MathOpt::UzawaResult aViolated = MathOpt::Uzawa(aCont, aSecont, aStart, 0);
  ASSERT_TRUE(aViolated.IsDone());
  EXPECT_NEAR(aViolated.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aViolated.Solution->At(1), 1.0, THE_TOLERANCE);

  aStart.ChangeAt(0)                    = 0.0;
  aStart.ChangeAt(1)                    = 0.0;
  const MathOpt::UzawaResult aSatisfied = MathOpt::Uzawa(aCont, aSecont, aStart, 0);
  ASSERT_TRUE(aSatisfied.IsDone());
  EXPECT_NEAR(aSatisfied.Solution->At(0), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aSatisfied.Solution->At(1), 0.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, CustomTolerances_ReturnsExactSolution)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aSecont.ChangeAt(1) = 0.0;
  aStart.ChangeAt(0)  = 0.0;
  aStart.ChangeAt(1)  = 0.0;
  MathOpt::UzawaConfig aConfig;
  aConfig.SolutionTolerance = 1.0e-8;
  aConfig.DualTolerance     = 1.0e-8;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, CustomIterations_StaysWithinLimit)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aSecont.ChangeAt(1) = 0.0;
  aStart.ChangeAt(0)  = 10.0;
  aStart.ChangeAt(1)  = 10.0;
  MathOpt::UzawaConfig aConfig;
  aConfig.MaxIterations = 50;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LE(aResult.NbIterations, 50u);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, InitialError_IsConstraintViolationAtStart)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aSecont.ChangeAt(1) = 0.0;
  aStart.ChangeAt(0)  = 5.0;
  aStart.ChangeAt(1)  = 3.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.InitialError->At(0), 6.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.InitialError->At(1), 2.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, ErrorVector_IsSolutionMinusStart)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aSecont.ChangeAt(1) = 0.0;
  aStart.ChangeAt(0)  = 0.5;
  aStart.ChangeAt(1)  = -0.5;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 0; i < 2; ++i)
  {
    EXPECT_NEAR(aResult.Error->At(i), aResult.Solution->At(i) - aStart.At(i), THE_TOLERANCE);
  }
}

//=================================================================================================

TEST(MathOpt_UzawaTest, DualVariables_ReproduceCorrection)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aSecont.ChangeAt(1) = 0.0;
  aStart.ChangeAt(0)  = 0.0;
  aStart.ChangeAt(1)  = 0.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  // X = X0 - C^T * dual.
  for (size_t i = 0; i < 2; ++i)
  {
    const double aCorrection =
      aCont.At(0, i) * aResult.Dual->At(0) + aCont.At(1, i) * aResult.Dual->At(1);
    EXPECT_NEAR(aResult.Solution->At(i), aStart.At(i) - aCorrection, THE_TOLERANCE);
  }
}

//=================================================================================================

TEST(MathOpt_UzawaTest, InverseMatrix_IsInverseOfNormalMatrix)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aSecont.ChangeAt(1) = 0.0;
  aStart.ChangeAt(0)  = 0.0;
  aStart.ChangeAt(1)  = 0.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  // C * C^T is twice identity.
  EXPECT_NEAR(aResult.InverseCCT->At(0, 0), 0.5, THE_TOLERANCE);
  EXPECT_NEAR(aResult.InverseCCT->At(1, 1), 0.5, THE_TOLERANCE);
  EXPECT_NEAR(aResult.InverseCCT->At(0, 1), 0.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, LargerSystem_SatisfiesConstraints)
{
  MathUtils_Matrix aCont(4, 4);
  aCont.ChangeAt(0, 0) = 2.0;
  aCont.ChangeAt(0, 1) = 0.5;
  aCont.ChangeAt(0, 2) = 0.5;
  aCont.ChangeAt(0, 3) = 0.5;
  aCont.ChangeAt(1, 0) = 0.5;
  aCont.ChangeAt(1, 1) = 2.0;
  aCont.ChangeAt(1, 2) = 0.5;
  aCont.ChangeAt(1, 3) = 0.5;
  aCont.ChangeAt(2, 0) = 0.5;
  aCont.ChangeAt(2, 1) = 0.5;
  aCont.ChangeAt(2, 2) = 2.0;
  aCont.ChangeAt(2, 3) = 0.5;
  aCont.ChangeAt(3, 0) = 0.5;
  aCont.ChangeAt(3, 1) = 0.5;
  aCont.ChangeAt(3, 2) = 0.5;
  aCont.ChangeAt(3, 3) = 2.0;
  MathUtils_Vector aSecont(4), aStart(4);
  aSecont.ChangeAt(0) = 1.0;
  aSecont.ChangeAt(1) = 2.0;
  aSecont.ChangeAt(2) = 3.0;
  aSecont.ChangeAt(3) = 4.0;
  aStart.ChangeAt(0)  = 0.0;
  aStart.ChangeAt(1)  = 0.0;
  aStart.ChangeAt(2)  = 0.0;
  aStart.ChangeAt(3)  = 0.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 4);

  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 0; i < 4; ++i)
  {
    double aValue = 0.0;
    for (size_t j = 0; j < 4; ++j)
    {
      aValue += aCont.At(i, j) * aResult.Solution->At(j);
    }
    EXPECT_NEAR(aValue, aSecont.At(i), THE_TOLERANCE);
  }
}

//=================================================================================================

TEST(MathOpt_UzawaTest, StartNearSolution_ConvergesQuickly)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aSecont.ChangeAt(1) = 0.0;
  aStart.ChangeAt(0)  = 1.001;
  aStart.ChangeAt(1)  = 0.999;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LE(aResult.NbIterations, 10u);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, ConsistentSystem_SatisfiesBothEquations)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 2.0;
  aCont.ChangeAt(1, 0) = 2.0;
  aCont.ChangeAt(1, 1) = 1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 5.0;
  aSecont.ChangeAt(1) = 7.0;
  aStart.ChangeAt(0)  = 0.0;
  aStart.ChangeAt(1)  = 0.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 3.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, SingleVariable_ReturnsExactSolution)
{
  MathUtils_Matrix aCont(1, 1);
  aCont.ChangeAt(0, 0) = 2.0;
  MathUtils_Vector aSecont(1), aStart(1);
  aSecont.ChangeAt(0) = 4.0;
  aStart.ChangeAt(0)  = 0.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 1);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, THE_TOLERANCE);
}

//=================================================================================================

TEST(MathOpt_UzawaTest, IterationCount_IsWithinDefaultLimit)
{
  MathUtils_Matrix aCont(2, 2);
  aCont.ChangeAt(0, 0) = 1.0;
  aCont.ChangeAt(0, 1) = 1.0;
  aCont.ChangeAt(1, 0) = 1.0;
  aCont.ChangeAt(1, 1) = -1.0;
  MathUtils_Vector aSecont(2), aStart(2);
  aSecont.ChangeAt(0) = 2.0;
  aSecont.ChangeAt(1) = 0.0;
  aStart.ChangeAt(0)  = 0.0;
  aStart.ChangeAt(1)  = 0.0;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aCont, aSecont, aStart, 2);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GT(aResult.NbIterations, 0u);
  EXPECT_LE(aResult.NbIterations, 500u);
}

TEST(MathOpt_UzawaTest, OverflowAtTheIterationLimit_IsNumericalError)
{
  // x <= -1.e308 from x0 = 1.e308: constraint violation overflows.
  MathUtils_Matrix       aConstraints(1, 1, 1.0);
  const MathUtils_Vector aRightSide(size_t{1}, -1.0e308), aStart(size_t{1}, 1.0e308);
  MathOpt::UzawaConfig   aConfig;
  aConfig.MaxIterations = 1;

  const MathOpt::UzawaResult aResult = MathOpt::Uzawa(aConstraints, aRightSide, aStart, 0, aConfig);
  EXPECT_EQ(aResult.Status, MathUtils::Status::NumericalError);
}
