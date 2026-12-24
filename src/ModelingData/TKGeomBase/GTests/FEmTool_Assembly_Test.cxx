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

#include <FEmTool_Assembly.hxx>
#include <FEmTool_ProfileMatrix.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_HArray1.hxx>
#include <NCollection_HArray2.hxx>

#include <gtest/gtest.h>

namespace
{

// Returns a system of two elements with two variables each. They have variable 2 in common.
FEmTool_Assembly makeAssembly()
{
  NCollection_Array2<int> aDependence(1, 1, 1, 1);
  aDependence.Init(1);
  occ::handle<NCollection_HArray2<occ::handle<NCollection_HArray1<int>>>> aTable =
    new NCollection_HArray2<occ::handle<NCollection_HArray1<int>>>(1, 1, 1, 2);
  for (int anElement = 1; anElement <= 2; ++anElement)
  {
    occ::handle<NCollection_HArray1<int>> anIndices = new NCollection_HArray1<int>(0, 1);
    anIndices->SetValue(0, anElement);
    anIndices->SetValue(1, anElement + 1);
    aTable->SetValue(1, anElement, anIndices);
  }
  FEmTool_Assembly anAssembly(aDependence, aTable);
  anAssembly.NullifyMatrix();
  anAssembly.NullifyVector();

  // System is (2 1 0; 1 4 1; 0 1 2) x = (4 12 8), so x = (1 2 3).
  NCollection_Array2<double> aMatrix(5, 6, -1, 0);
  aMatrix(5, -1) = aMatrix(6, 0) = 2.0;
  aMatrix(5, 0) = aMatrix(6, -1) = 1.0;
  NCollection_Array1<double> aFirstVector(-3, -2), aSecondVector(8, 9);
  aFirstVector(-3) = 4.0;
  aFirstVector(-2) = 5.0;
  aSecondVector(8) = 7.0;
  aSecondVector(9) = 8.0;
  anAssembly.AddMatrix(1, 1, 1, aMatrix);
  anAssembly.AddMatrix(2, 1, 1, aMatrix);
  anAssembly.AddVector(1, 1, aFirstVector);
  anAssembly.AddVector(2, 1, aSecondVector);
  return anAssembly;
}

} // namespace

TEST(FEmTool_AssemblyTest, Solution_ArraysWithAnyBounds_SolvesSystem)
{
  FEmTool_Assembly anAssembly = makeAssembly();
  ASSERT_TRUE(anAssembly.Solve());
  for (const int aLower : {-5, 0, 1, 4})
  {
    NCollection_Array1<double> aSolution(aLower, aLower + 2);
    anAssembly.Solution(aSolution);
    EXPECT_NEAR(aSolution(aLower), 1.0, 1.0e-14);
    EXPECT_NEAR(aSolution(aLower + 1), 2.0, 1.0e-14);
    EXPECT_NEAR(aSolution(aLower + 2), 3.0, 1.0e-14);
  }
}

//=================================================================================================

TEST(FEmTool_AssemblyTest, AddConstraint_FormWithAnyBounds_IsMetBySolution)
{
  // x1 - x2 = 5
  FEmTool_Assembly           anAssembly = makeAssembly();
  NCollection_Array1<double> aForm(6, 7);
  aForm(6) = 1.0;
  aForm(7) = -1.0;
  anAssembly.AddConstraint(1, 1, 1, aForm, 5.0);
  ASSERT_TRUE(anAssembly.Solve());

  NCollection_Array1<double> aSolution(0, 2);
  anAssembly.Solution(aSolution);
  EXPECT_NEAR(aSolution(0) - aSolution(1), 5.0, 1.0e-13);
  // Residual of system is a multiple of form.
  EXPECT_NEAR(aSolution(1) + 2.0 * aSolution(2), 8.0, 1.0e-13);
  EXPECT_NEAR(2.0 * aSolution(0) + aSolution(1) - 4.0,
              -(aSolution(0) + 4.0 * aSolution(1) + aSolution(2) - 12.0),
              1.0e-13);
}

//=================================================================================================

TEST(FEmTool_ProfileMatrixTest, SolveAndMultiplied_ArraysWithAnyBounds_AreInverse)
{
  NCollection_Array1<int> aFirstIndices(1, 3);
  aFirstIndices(1) = 1;
  aFirstIndices(2) = 1;
  aFirstIndices(3) = 2;
  FEmTool_ProfileMatrix aMatrix(aFirstIndices);
  aMatrix.Init(1.0);
  aMatrix.ChangeValue(1, 1) = 2.0;
  aMatrix.ChangeValue(2, 2) = 4.0;
  aMatrix.ChangeValue(3, 3) = 2.0;
  ASSERT_TRUE(aMatrix.Decompose());

  NCollection_Array1<double> aVector(-1, 1), aProduct(4, 6), aResult(0, 2);
  aVector(-1) = 1.0;
  aVector(0)  = 2.0;
  aVector(1)  = 3.0;
  aMatrix.Multiplied(aVector, aProduct);
  EXPECT_EQ(aProduct(4), 4.0);
  EXPECT_EQ(aProduct(5), 12.0);
  EXPECT_EQ(aProduct(6), 8.0);
  aMatrix.Solve(aProduct, aResult);
  EXPECT_NEAR(aResult(0), 1.0, 1.0e-14);
  EXPECT_NEAR(aResult(1), 2.0, 1.0e-14);
  EXPECT_NEAR(aResult(2), 3.0, 1.0e-14);
}
