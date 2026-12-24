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
