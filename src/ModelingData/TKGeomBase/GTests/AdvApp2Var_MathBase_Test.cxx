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

#include <AdvApp2Var_ApproxF2var.hxx>
#include <AdvApp2Var_SysBase.hxx>

#include <gtest/gtest.h>

#include <array>

TEST(AdvApp2Var_MathBaseTest, JacobiMaxima_UsesCanonicalTables)
{
  std::array<double, 64> aMaxima{};

  int aDegree = 58;
  int anOrder = 0;
  AdvApp2Var_ApproxF2var::mma2jmx_(&aDegree, &anOrder, aMaxima.data());
  EXPECT_DOUBLE_EQ(aMaxima[0], .9682458365518542212948163499456);
  EXPECT_DOUBLE_EQ(aMaxima[56], 3.72184531357268220291630708234186);

  aDegree = 58;
  anOrder = 1;
  AdvApp2Var_ApproxF2var::mma2jmx_(&aDegree, &anOrder, aMaxima.data());
  EXPECT_DOUBLE_EQ(aMaxima[0], 1.1092649593311780079813740546678);
  EXPECT_DOUBLE_EQ(aMaxima[54], 3.05886060707437081434964933864149);

  aDegree = 58;
  anOrder = 2;
  AdvApp2Var_ApproxF2var::mma2jmx_(&aDegree, &anOrder, aMaxima.data());
  EXPECT_DOUBLE_EQ(aMaxima[0], 1.21091229812484768570102219548814);
  EXPECT_DOUBLE_EQ(aMaxima[52], 2.71238965987606292679677228666411);
}

TEST(AdvApp2Var_SysBaseTest, MemoryFillHandlesOverlapAndNonPositiveSizes)
{
  std::array<int, 4> aValues = {1, 2, 3, 4};
  int                aSize   = 3 * static_cast<int>(sizeof(int));
  AdvApp2Var_SysBase::mcrfill_(&aSize, aValues.data(), aValues.data() + 1);
  EXPECT_EQ(aValues, (std::array<int, 4>{1, 1, 2, 3}));

  const std::array<int, 4> anExpected = aValues;
  aSize                               = -1;
  AdvApp2Var_SysBase::mcrfill_(&aSize, aValues.data(), aValues.data() + 1);
  EXPECT_EQ(aValues, anExpected);

  aSize = 0;
  EXPECT_EQ(AdvApp2Var_SysBase::mcrfill_(&aSize, nullptr, nullptr), 0);
}
