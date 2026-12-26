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

#include <gtest/gtest.h>

#include <gp_Ax3.hxx>
#include <gp_Lin.hxx>
#include <gp_Torus.hxx>
#include <IntAna_IntLinTorus.hxx>

#include <cmath>

//==================================================================================================

TEST(IntAna_IntLinTorusTest, LineNearlyTangentToTorus_PointsOnLineAndTorus)
{
  const gp_Torus aTorus(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)),
                        3.7505501989611361,
                        3.7130446969715245);
  const gp_Lin   aLine(gp_Pnt(0.56909470853033617, -0.11546941319973972, 1.9335700728541678),
                     gp_Dir(-0.39093915936961565, 0.48082161410649904, -0.78484211729455455));

  const IntAna_IntLinTorus anIntersection(aLine, aTorus);

  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbPoints(), 4);
  for (int i = 1; i <= anIntersection.NbPoints(); ++i)
  {
    const gp_Pnt aPoint = anIntersection.Value(i);
    EXPECT_NEAR(aLine.Distance(aPoint), 0.0, 1.e-7) << i;
    const double aFromAxis = std::hypot(aPoint.X(), aPoint.Y()) - aTorus.MajorRadius();
    EXPECT_NEAR(std::hypot(aFromAxis, aPoint.Z()), aTorus.MinorRadius(), 1.e-7) << i;
  }
}

//==================================================================================================

// Line touches the inner side of the tube and crosses the torus at two other points.
TEST(IntAna_IntLinTorusTest, LineTangentToTorus_KeepsCrossings)
{
  // Major radius, minor radius, angle of the contact point on the meridian in degrees.
  const double THE_CASES[][3] = {{30.0, 8.0, 120.0}, {30.0, 8.0, 150.0}, {12.0, 10.0, 240.0}};
  for (const auto& aCase : THE_CASES)
  {
    SCOPED_TRACE(testing::Message() << aCase[0] << " " << aCase[1] << " " << aCase[2]);
    const gp_Torus aTorus(gp_Ax3(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), aCase[0], aCase[1]);
    const double   anAngle   = aCase[2] * M_PI / 180.0;
    const double   aTangentX = aCase[0] + aCase[1] * std::cos(anAngle);
    const double   aTangentZ = aCase[1] * std::sin(anAngle);
    const gp_Lin   aLine(gp_Pnt(aTangentX, 0.0, aTangentZ), gp_Dir(0.0, 1.0, 0.0));

    const IntAna_IntLinTorus anIntersection(aLine, aTorus);

    ASSERT_TRUE(anIntersection.IsDone());
    // The line leaves the tube on the circle of radius 2 * R - x in the plane of the contact.
    const double anOuter    = 2.0 * aCase[0] - aTangentX;
    const double aCrossing  = std::sqrt(anOuter * anOuter - aTangentX * aTangentX);
    bool         hasBefore  = false;
    bool         hasAfter   = false;
    bool         hasTangent = false;
    for (int i = 1; i <= anIntersection.NbPoints(); ++i)
    {
      const double aParam = anIntersection.ParamOnLine(i);
      hasBefore           = hasBefore || std::abs(aParam + aCrossing) < 1.e-7;
      hasAfter            = hasAfter || std::abs(aParam - aCrossing) < 1.e-7;
      hasTangent          = hasTangent || std::abs(aParam) < 1.e-4;
    }
    EXPECT_TRUE(hasBefore);
    EXPECT_TRUE(hasAfter);
    EXPECT_TRUE(hasTangent);
  }
}
