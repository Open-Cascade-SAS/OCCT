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

#include <gp_Dir2d.hxx>
#include <gp_Vec2d.hxx>
#include <gp_Elips2d.hxx>
#include <gp.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Hypr2d.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Parab2d.hxx>
#include <gp_Pnt2d.hxx>
#include <IntAna2d_AnaIntersection.hxx>
#include <IntAna2d_Conic.hxx>
#include <IntAna2d_IntPoint.hxx>

#include <gtest/gtest.h>

#include <cmath>

// A parallel asymptote removes one root; no far or off-curve point may be reported.
TEST(IntAna2d_AnaIntersectionTest, HyperbolaHyperbola_ParallelAsymptotes_OnlyCommonPoints)
{
  struct Pair
  {
    double First[2];     // major and minor radius of curve at origin
    double Center[2];    // center of second curve
    double Direction[2]; // major axis of second curve
    double Second[2];    // major and minor radius of second curve
    int    NbPoints;     // expected number of common points
  };

  const Pair aPairs[] = {{{0.8, 2.0}, {-0.2, 0.0}, {-1.0, 2.0}, {1.6, 1.8}, 1},
                         {{0.8, 1.6}, {-0.2, -0.2}, {3.0, 3.0}, {1.2, 0.4}, 1},
                         {{1.4, 1.8}, {0.8, 0.6}, {2.0, -3.0}, {0.6, 1.8}, 2},
                         {{1.8, 0.2}, {1.0, 0.4}, {-2.0, 2.0}, {1.6, 2.0}, 2},
                         {{0.4, 0.2}, {0.2, 0.2}, {-2.0, -3.0}, {1.4, 0.8}, 0},
                         {{0.1, 1.5}, {0.0, 1.2}, {1.0, -1.0}, {1.4, 1.6}, 1}};
  for (const Pair& aPair : aPairs)
  {
    SCOPED_TRACE(testing::Message() << "center " << aPair.Center[0] << " " << aPair.Center[1]);
    const gp_Hypr2d aHyperbola(gp_Ax2d(gp::Origin2d(), gp::DX2d()), aPair.First[0], aPair.First[1]);
    const IntAna2d_Conic aFirst(aHyperbola);
    const IntAna2d_Conic aSecond(
      gp_Hypr2d(gp_Ax2d(gp_Pnt2d(aPair.Center[0], aPair.Center[1]),
                        gp_Dir2d(aPair.Direction[0], aPair.Direction[1])),
                aPair.Second[0],
                aPair.Second[1]));
    const IntAna2d_AnaIntersection anInter(aHyperbola, aSecond);
    ASSERT_TRUE(anInter.IsDone());
    EXPECT_EQ(anInter.NbPoints(), aPair.NbPoints);
    for (int i = 1; i <= anInter.NbPoints(); ++i)
    {
      const gp_Pnt2d aPoint = anInter.Point(i).Value();
      for (const IntAna2d_Conic& aConic : {aFirst, aSecond})
      {
        // Distance to curve is about value / |gradient|.
        EXPECT_NEAR(aConic.Value(aPoint.X(), aPoint.Y())
                      / aConic.Grad(aPoint.X(), aPoint.Y()).Modulus(),
                    0.0,
                    1.0e-7);
      }
    }
  }
}

// An asymptote of hyperbola is parallel to axis of parabola.
TEST(IntAna2d_AnaIntersectionTest, ParabolaHyperbola_ParallelAsymptote_NoFarPoint)
{
  const double aMajor = 1.8;
  const double aMinor = 0.2;
  for (int i = 1; i <= 30; ++i)
  {
    SCOPED_TRACE(i);
    const double         anAngle     = 0.2 * i;
    const double         anAsymptote = anAngle + std::atan(aMinor / aMajor);
    const IntAna2d_Conic aHyperbola(
      gp_Hypr2d(gp_Ax2d(gp::Origin2d(), gp_Dir2d(std::cos(anAngle), std::sin(anAngle))),
                aMajor,
                aMinor));
    const IntAna2d_AnaIntersection anInter(
      gp_Parab2d(
        gp_Ax2d(gp_Pnt2d(0.2, 0.4), gp_Dir2d(std::cos(anAsymptote), std::sin(anAsymptote))),
        0.5),
      aHyperbola);
    ASSERT_TRUE(anInter.IsDone());
    EXPECT_GT(anInter.NbPoints(), 0);
    for (int aPointIndex = 1; aPointIndex <= anInter.NbPoints(); ++aPointIndex)
    {
      const gp_Pnt2d aPoint = anInter.Point(aPointIndex).Value();
      EXPECT_LT(aPoint.Distance(gp::Origin2d()), 1.0e4);
      EXPECT_NEAR(aHyperbola.Value(aPoint.X(), aPoint.Y())
                    / aHyperbola.Grad(aPoint.X(), aPoint.Y()).Modulus(),
                  0.0,
                  1.0e-7);
    }
  }
}

// Curves without a common point: search is done and result is empty.
TEST(IntAna2d_AnaIntersectionTest, SeparatedConics_AreDoneAndEmpty)
{
  const gp_Ax2d        anAxis(gp::Origin2d(), gp::DX2d());
  const IntAna2d_Conic aCircle(gp_Circ2d(gp_Ax2d(gp_Pnt2d(-10.0, 1.0), gp::DX2d()), 2.0));

  for (const IntAna2d_AnaIntersection& anInter :
       {IntAna2d_AnaIntersection(gp_Hypr2d(anAxis, 3.0, 2.0), aCircle),
        IntAna2d_AnaIntersection(gp_Parab2d(anAxis, 1.5), aCircle),
        IntAna2d_AnaIntersection(
          gp_Lin2d(anAxis),
          IntAna2d_Conic(gp_Circ2d(gp_Ax2d(gp_Pnt2d(-10.0, 5.0), gp::DX2d()), 2.0)))})
  {
    ASSERT_TRUE(anInter.IsDone());
    EXPECT_TRUE(anInter.IsEmpty());
    EXPECT_FALSE(anInter.IdenticalElements());
  }
}

//==================================================================================================

TEST(IntAna2d_AnaIntersectionTest, SameCircle_AnySize_IsIdentical)
{
  for (const double aSize : {1.0e-2, 1.0, 1.0e2, 1.0e4})
  {
    for (int anIndex = 0; anIndex < 100; ++anIndex)
    {
      SCOPED_TRACE(testing::Message() << "size " << aSize << " case " << anIndex);
      const gp_Pnt2d  aCenter(aSize * std::sin(1.0 * anIndex), aSize * std::cos(1.7 * anIndex));
      const gp_Ax2d   anAxis(aCenter, gp_Dir2d(std::cos(0.3 * anIndex), std::sin(0.3 * anIndex)));
      const double    aRadius = aSize * (1.0 + 0.013 * anIndex);
      const gp_Circ2d aCircle(anAxis, aRadius);

      const IntAna2d_AnaIntersection aSame(aCircle, IntAna2d_Conic(aCircle));
      EXPECT_TRUE(aSame.IsDone());
      EXPECT_TRUE(aSame.IdenticalElements());
      const IntAna2d_AnaIntersection aRound(gp_Elips2d(anAxis, aRadius, aRadius),
                                            IntAna2d_Conic(aCircle));
      EXPECT_TRUE(aRound.IsDone());
      EXPECT_TRUE(aRound.IdenticalElements());

      const gp_Circ2d aMoved(gp_Ax2d(aCenter.Translated(gp_Vec2d(0.01 * aSize, 0.0)), gp::DX2d()),
                             aRadius);
      const IntAna2d_AnaIntersection aCrossing(aCircle, IntAna2d_Conic(aMoved));
      ASSERT_TRUE(aCrossing.IsDone());
      EXPECT_EQ(aCrossing.NbPoints(), 2);
    }
  }
}
