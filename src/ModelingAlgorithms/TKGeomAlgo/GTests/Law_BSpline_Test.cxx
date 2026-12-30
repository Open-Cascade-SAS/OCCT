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

#include <Law_BSpline.hxx>

#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

//==================================================================================================

TEST(Law_BSplineTest, KnotSequence_ClampedLine_RepeatsEndKnots)
{
  NCollection_Array1<double> aPoles(1, 2), aKnots(1, 2);
  NCollection_Array1<int>    aMults(1, 2);
  aPoles(1) = 1.0;
  aPoles(2) = 3.0;
  aKnots(1) = 0.0;
  aKnots(2) = 2.0;
  aMults.Init(2);
  const occ::handle<Law_BSpline> aLaw = new Law_BSpline(aPoles, aKnots, aMults, 1);

  const NCollection_Array1<double>& aFlat = aLaw->KnotSequence();
  ASSERT_EQ(aFlat.Size(), 4u);
  EXPECT_EQ(aFlat.At(0), 0.0);
  EXPECT_EQ(aFlat.At(1), 0.0);
  EXPECT_EQ(aFlat.At(2), 2.0);
  EXPECT_EQ(aFlat.At(3), 2.0);
}
