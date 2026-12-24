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

#include <ApproxInt_KnotTools.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_DynamicArray.hxx>
#include <NCollection_LocalArray.hxx>

#include <gtest/gtest.h>

#include <cmath>

TEST(ApproxInt_KnotToolsTest, BuildCurvature_ArraysFromAnyIndex_GivesCurvatureOfParabola)
{
  // Curvature of y = x^2 is 2 / (1 + 4 x^2)^1.5, and three points give exact derivatives.
  constexpr int                  aFirst = 4, aLast = 10;
  NCollection_Array1<double>     aParameters(aFirst, aLast), aCurvature(aFirst, aLast);
  NCollection_LocalArray<double> aCoordinates(2 * aParameters.Size());
  for (int anIndex = aFirst; anIndex <= aLast; ++anIndex)
  {
    const double aX                          = 0.5 * (anIndex - 7);
    aParameters(anIndex)                     = aX;
    aCoordinates[2 * (anIndex - aFirst)]     = aX;
    aCoordinates[2 * (anIndex - aFirst) + 1] = aX * aX;
  }
  double aMaximum = 0.0;
  ApproxInt_KnotTools::BuildCurvature(aCoordinates, 2, aParameters, aCurvature, aMaximum);
  EXPECT_NEAR(aMaximum, 2.0, 1.0e-13);
  for (int anIndex = aFirst; anIndex <= aLast; ++anIndex)
  {
    const double aX = aParameters(anIndex);
    EXPECT_NEAR(aCurvature(anIndex), 2.0 / std::pow(1.0 + 4.0 * aX * aX, 1.5), 1.0e-13);
  }
}

//=================================================================================================

TEST(ApproxInt_KnotToolsTest, BuildKnots_ShiftedBounds_ShiftsKnots)
{
  constexpr int                 aNbPoints = 60, aShift = 17;
  NCollection_DynamicArray<int> aKnots[2];
  for (int aRun = 0; aRun < 2; ++aRun)
  {
    const int                    aFirst = 1 + aRun * aShift;
    NCollection_Array1<gp_Pnt>   aPoints(aFirst, aFirst + aNbPoints - 1);
    NCollection_Array1<gp_Pnt2d> aNoPoints(1, 1);
    NCollection_Array1<double>   aParameters(aFirst, aFirst + aNbPoints - 1);
    for (int anIndex = 0; anIndex < aNbPoints; ++anIndex)
    {
      const double aT               = anIndex / double(aNbPoints - 1);
      aParameters(aFirst + anIndex) = aT;
      aPoints(aFirst + anIndex)     = gp_Pnt(aT, std::sin(9.0 * aT * aT), aT * aT);
    }
    ApproxInt_KnotTools::BuildKnots(aPoints,
                                    aNoPoints,
                                    aNoPoints,
                                    aParameters,
                                    true,
                                    false,
                                    false,
                                    5,
                                    aKnots[aRun]);
  }
  ASSERT_GT(aKnots[0].Size(), size_t{2});
  ASSERT_EQ(aKnots[1].Size(), aKnots[0].Size());
  for (int anIndex = aKnots[0].Lower(); anIndex <= aKnots[0].Upper(); ++anIndex)
  {
    EXPECT_EQ(aKnots[1].Value(anIndex), aKnots[0].Value(anIndex) + aShift);
  }
}
