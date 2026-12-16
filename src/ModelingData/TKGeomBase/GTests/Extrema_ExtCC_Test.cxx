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

#include <Extrema_ExtCC.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <Geom_Circle.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
GeomAdaptor_Curve coaxialArc(const gp_Ax2& theAxes,
                             const double  theHeight,
                             const double  theRadius,
                             const double  theU0,
                             const double  theU1)
{
  gp_Ax2 anAxes = theAxes;
  anAxes.Translate(gp_Vec(theAxes.Direction()) * theHeight);
  return GeomAdaptor_Curve(new Geom_Circle(gp_Circ(anAxes, theRadius)), theU0, theU1);
}

double minDistance(const Extrema_ExtCC& theExt)
{
  double aMin = RealLast();
  for (int i = 1; i <= theExt.NbExt(); ++i)
  {
    aMin = std::min(aMin, std::sqrt(theExt.SquareDistance(i)));
  }
  return aMin;
}
} // namespace

TEST(Extrema_ExtCC_Test, CoaxialCirclesInTwoPlanes_Parallel)
{
  const gp_Ax2            anAxes(gp_Pnt(3, -2, 7), gp_Dir(1, 2, 2), gp_Dir(2, 1, -2));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 2.0 * M_PI);
  const GeomAdaptor_Curve aC2 = coaxialArc(anAxes, 1.0, 10.0, 0.0, 2.0 * M_PI);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_TRUE(anExt.IsParallel());
  ASSERT_EQ(anExt.NbExt(), 1);
  EXPECT_NEAR(minDistance(anExt), 1.0, 1.0e-12);
}

TEST(Extrema_ExtCC_Test, CoaxialCirclesOfTwoRadiiInTwoPlanes_Parallel)
{
  const gp_Ax2            anAxes(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 2.0 * M_PI);
  const GeomAdaptor_Curve aC2 = coaxialArc(anAxes, 5.0, 12.0, 0.0, 2.0 * M_PI);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_TRUE(anExt.IsParallel());
  EXPECT_NEAR(minDistance(anExt), std::sqrt(29.0), 1.0e-12);
}

TEST(Extrema_ExtCC_Test, CoaxialArcsWithCommonRangeInTwoPlanes_Parallel)
{
  const gp_Ax2            anAxes(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 2.0);
  const GeomAdaptor_Curve aC2 = coaxialArc(anAxes, 1.0, 10.0, 1.0, 3.0);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_TRUE(anExt.IsParallel());
  EXPECT_NEAR(minDistance(anExt), 1.0, 1.0e-12);
}

TEST(Extrema_ExtCC_Test, CoaxialArcsOfOppositeAxesInTwoPlanes_Parallel)
{
  const gp_Ax2            anAxes(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const gp_Ax2            aReversed(gp_Pnt(0, 0, 0), gp_Dir(0, 0, -1), gp_Dir(1, 0, 0));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 2.0);
  const GeomAdaptor_Curve aC2 =
    coaxialArc(aReversed, -1.0, 10.0, -3.0 + 2.0 * M_PI, -1.0 + 2.0 * M_PI);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_TRUE(anExt.IsParallel());
  EXPECT_NEAR(minDistance(anExt), 1.0, 1.0e-12);
}

TEST(Extrema_ExtCC_Test, CoaxialArcsWithoutCommonRangeInTwoPlanes_FacingEnds)
{
  const gp_Ax2            anAxes(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 1.0);
  const GeomAdaptor_Curve aC2 = coaxialArc(anAxes, 1.0, 10.0, 2.0, 3.0);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_FALSE(anExt.IsParallel());
  ASSERT_GE(anExt.NbExt(), 1);
  // The facing ends at angles 1 and 2 are the nearest pair.
  EXPECT_NEAR(minDistance(anExt), std::sqrt(1.0 + 200.0 * (1.0 - std::cos(1.0))), 1.0e-7);
}
