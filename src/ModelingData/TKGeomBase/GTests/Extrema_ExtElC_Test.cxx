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

#include <Extrema_ExtElC.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Elips.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <cmath>

// An inclined section of a cylinder has same distance to axis everywhere.
TEST(Extrema_ExtElCTest, CylinderAxisAndSection_AnySize_IsParallel)
{
  for (const double aSize : {1.0, 1.0e2, 1.0e4})
  {
    for (int anIndex = 0; anIndex < 100; ++anIndex)
    {
      SCOPED_TRACE(testing::Message() << "size " << aSize << " case " << anIndex);
      const gp_Ax2 aFrame(
        gp_Pnt(aSize * std::sin(1.0 * anIndex), aSize * std::cos(1.7 * anIndex), 0.3 * aSize),
        gp_Dir(std::sin(0.7 * anIndex), std::cos(1.3 * anIndex), 0.4));
      const double   anIncline = 0.2 + 0.01 * anIndex;
      const gp_Vec   anAxis(aFrame.Direction());
      const gp_Vec   aCross(aFrame.XDirection());
      const gp_Dir   aNormal(anAxis * std::cos(anIncline) - aCross * std::sin(anIncline));
      const gp_Dir   aMajor(aCross * std::cos(anIncline) + anAxis * std::sin(anIncline));
      const gp_Elips anEllipse(gp_Ax2(aFrame.Location(), aNormal, aMajor),
                               aSize / std::cos(anIncline),
                               aSize);

      const Extrema_ExtElC anExtrema(gp_Lin(aFrame.Axis()), anEllipse);
      ASSERT_TRUE(anExtrema.IsDone());
      EXPECT_TRUE(anExtrema.IsParallel());
      if (anExtrema.IsParallel())
      {
        EXPECT_NEAR(std::sqrt(anExtrema.SquareDistance()), aSize, 1.0e-9 * aSize);
      }
    }
  }
}
