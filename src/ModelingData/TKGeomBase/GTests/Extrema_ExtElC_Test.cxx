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
#include <gp_Hypr.hxx>
#include <Extrema_POnCurv.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <Precision.hxx>

#include <gtest/gtest.h>
#include <utility>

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

//==================================================================================================

TEST(Extrema_ExtElCTest, LineParallelToHyperbolaAsymptote_HasNoExtremum)
{
  const gp_Ax2  anAxes(gp_Pnt(1.0, 2.0, 3.0), gp_Dir(1.0, 1.0, 2.0), gp_Dir(1.0, -1.0, 0.0));
  const gp_Hypr aHypr(anAxes, 3.0, 4.0);
  const gp_Vec  aX(anAxes.XDirection()), aY(anAxes.YDirection()), aZ(anAxes.Direction());
  for (const double aSide : {1.0, -1.0})
  {
    const gp_Dir aDirection(aX * 3.0 + aY * (4.0 * aSide));
    // Line on the asymptote, over it, and beside it. Beside, it may cross the branch once.
    for (const auto& [anOffset, aNbExpected] : {std::pair{gp_Vec(), 0},
                                                std::pair{aZ * 5.0, 0},
                                                std::pair{aY * 5.0, aSide < 0.0 ? 1 : 0},
                                                std::pair{aY * -5.0, aSide > 0.0 ? 1 : 0}})
    {
      const gp_Lin         aLine(anAxes.Location().Translated(anOffset), aDirection);
      const Extrema_ExtElC anExtrema(aLine, aHypr);
      ASSERT_TRUE(anExtrema.IsDone());
      ASSERT_EQ(anExtrema.NbExt(), aNbExpected) << aSide << " " << anOffset.X();
      if (aNbExpected == 1)
      {
        EXPECT_NEAR(anExtrema.SquareDistance(1), 0.0, Precision::SquareConfusion());
      }
    }
  }
}

//==================================================================================================

TEST(Extrema_ExtElCTest, LineNearHyperbolaAsymptote_FindsExtremum)
{
  const double  aMajor = 3.0, aMinor = 4.0;
  const gp_Hypr aHypr(gp_Ax2(gp_Pnt(), gp_Dir(0.0, 0.0, 1.0), gp_Dir(1.0, 0.0, 0.0)),
                      aMajor,
                      aMinor);
  const double  anAngle = std::atan2(aMinor, aMajor) + 1.0e-8;
  const gp_Lin  aLine(gp_Pnt(0.0, 5.0, 0.0), gp_Dir(std::cos(anAngle), std::sin(anAngle), 0.0));

  // Signed distance to line is P * exp(U) + Q * exp(-U) + const; it is stationary at one U.
  const double aDx = aLine.Direction().X(), aDy = aLine.Direction().Y();
  const double aP = aDx * aMinor - aDy * aMajor;
  const double aQ = -aDx * aMinor - aDy * aMajor;

  const Extrema_ExtElC anExtrema(aLine, aHypr);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 1);
  Extrema_POnCurv aPointOnLine, aPointOnHypr;
  anExtrema.Points(1, aPointOnLine, aPointOnHypr);
  EXPECT_NEAR(aPointOnHypr.Parameter(), 0.5 * std::log(aQ / aP), 1.0e-6);
}
