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

#include "GccTest_Argument.pxx"

#include <gp_Dir2d.hxx>
#include <ElCLib.hxx>
#include <GccAna_Circ2d2TanOn.hxx>
#include <GccEnt.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <GccEnt_QualifiedLin.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Lin2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
constexpr double THE_TOLERANCE = 1.e-7;

//! Offset of data of every case from origin.
constexpr double THE_SHIFT = 10.0;

//! Returns a point of case data moved by THE_SHIFT.
gp_Pnt2d point(const double theX, const double theY)
{
  return gp_Pnt2d(theX + THE_SHIFT, theY + THE_SHIFT);
}

//! Returns a circle of case data with its centre moved by THE_SHIFT.
gp_Circ2d circle(const double theX, const double theY, const double theRadius)
{
  return GccTest::MakeCircle(point(theX, theY), theRadius);
}

//! Checks that no solution is returned twice.
void expectDistinct(const GccAna_Circ2d2TanOn& theSolver)
{
  for (int i = 1; i <= theSolver.NbSolutions(); ++i)
  {
    for (int j = 1; j < i; ++j)
    {
      const gp_Circ2d aFirst  = theSolver.ThisSolution(i);
      const gp_Circ2d aSecond = theSolver.ThisSolution(j);
      EXPECT_GT(aFirst.Location().Distance(aSecond.Location())
                  + std::abs(aFirst.Radius() - aSecond.Radius()),
                THE_TOLERANCE)
        << "solutions " << j << " and " << i;
    }
  }
}
} // namespace

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, TwoCirclesOnLine_DoubleIntersections_GiveEachSolutionOnce)
{
  const gp_Circ2d aFirst  = circle(0.0, 0.0, 2.0);
  const gp_Circ2d aSecond = circle(4.0, 0.0, 1.0);
  const gp_Lin2d  aLine(point(4.0, -4.0), gp_Dir2d(0.0, 1.0));

  const GccAna_Circ2d2TanOn aSolver(GccEnt::Unqualified(aFirst),
                                    GccEnt::Unqualified(aSecond),
                                    aLine,
                                    THE_TOLERANCE);

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 4);
  for (int i = 1; i <= aSolver.NbSolutions(); ++i)
  {
    const gp_Circ2d aSolution = aSolver.ThisSolution(i);
    EXPECT_NEAR(aLine.Distance(aSolution.Location()), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(GccTest::TangencyGap(aSolution, aFirst), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(GccTest::TangencyGap(aSolution, aSecond), 0.0, THE_TOLERANCE);
  }
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, TwoCirclesOnCircle_EightSolutions_AreReturnedOnce)
{
  const gp_Circ2d aFirst  = circle(0.0, 0.0, 1.0);
  const gp_Circ2d aSecond = circle(3.0, 0.0, 1.0);
  const gp_Circ2d anOn    = circle(-3.0, 0.0, 6.0);

  const GccAna_Circ2d2TanOn aSolver(GccEnt::Unqualified(aFirst),
                                    GccEnt::Unqualified(aSecond),
                                    anOn,
                                    THE_TOLERANCE);

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 8);
  for (int i = 1; i <= aSolver.NbSolutions(); ++i)
  {
    const gp_Circ2d aSolution = aSolver.ThisSolution(i);
    EXPECT_NEAR(std::abs(aSolution.Location().Distance(anOn.Location()) - anOn.Radius()),
                0.0,
                THE_TOLERANCE);
    EXPECT_NEAR(GccTest::TangencyGap(aSolution, aFirst), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(GccTest::TangencyGap(aSolution, aSecond), 0.0, THE_TOLERANCE);
  }
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, CircleAndLineOnCircle_MoreThanFourSolutions_AreAllStored)
{
  const gp_Circ2d aCircle = circle(0.0, 0.0, 1.0);
  const gp_Lin2d  aLine(point(0.0, -2.0), gp_Dir2d(1.0, 0.0));
  const gp_Circ2d anOn = circle(-2.0, 4.0, 5.0);

  const GccAna_Circ2d2TanOn aSolver(GccEnt::Unqualified(aCircle),
                                    GccEnt::Unqualified(aLine),
                                    anOn,
                                    THE_TOLERANCE);

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 6);
  expectDistinct(aSolver);
  for (int i = 1; i <= aSolver.NbSolutions(); ++i)
  {
    const gp_Circ2d aSolution = aSolver.ThisSolution(i);
    EXPECT_NEAR(std::abs(aSolution.Location().Distance(anOn.Location()) - anOn.Radius()),
                0.0,
                THE_TOLERANCE);
    EXPECT_NEAR(aLine.Distance(aSolution.Location()), aSolution.Radius(), THE_TOLERANCE);
    EXPECT_NEAR(GccTest::TangencyGap(aSolution, aCircle), 0.0, THE_TOLERANCE);
  }
}

//==================================================================================================

// Solutions are distinct, tangent to both circles and have correct parameters on first one.
TEST(GccAna_Circ2d2TanOnTest, FirstCircleAtOrigin_SolutionsAreTangentWithParameters)
{
  const gp_Circ2d aFirst(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 1.0);
  const gp_Circ2d aSecond(gp_Ax2d(gp_Pnt2d(2.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0);
  const gp_Lin2d  aLine(gp_Pnt2d(1.0, -4.0), gp_Dir2d(0.0, 1.0));

  const GccAna_Circ2d2TanOn aSolver(GccEnt::Unqualified(aFirst),
                                    GccEnt::Unqualified(aSecond),
                                    aLine,
                                    THE_TOLERANCE);

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 2);
  expectDistinct(aSolver);
  for (int i = 1; i <= aSolver.NbSolutions(); ++i)
  {
    const gp_Circ2d aSolution = aSolver.ThisSolution(i);
    EXPECT_NEAR(GccTest::TangencyGap(aSolution, aFirst), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(GccTest::TangencyGap(aSolution, aSecond), 0.0, THE_TOLERANCE);
    if (aSolver.IsTheSame1(i))
    {
      continue;
    }
    double   aParSol = 0.0, aParArg = 0.0;
    gp_Pnt2d aPoint;
    aSolver.Tangency1(i, aParSol, aParArg, aPoint);
    EXPECT_NEAR(ElCLib::Value(aParArg, aFirst).Distance(aPoint), 0.0, THE_TOLERANCE);
  }
}

//==================================================================================================

// Line of centres crosses a bisector twice near vertex, which gives two circles.
TEST(GccAna_Circ2d2TanOnTest, CircleLineOnLine_CrossingNearVertex_TwoCircles)
{
  const gp_Circ2d aCircle(
    gp_Ax2d(gp_Pnt2d(-4.8393286475596113, 4.2475237823315855), gp_Dir2d(1.0, 0.0)),
    2.8579420596647531);
  const gp_Lin2d aLine(gp_Pnt2d(-1.9545073196630085, 3.4926958433107043),
                       gp_Dir2d(0.033468779458885524, -0.99943976346828056));
  const gp_Lin2d anOnLine(gp_Pnt2d(1.7934530316617465, 1.3469698583429945),
                          gp_Dir2d(-0.59200521173539067, -0.80593413457809016));

  const GccAna_Circ2d2TanOn aSolver(GccEnt_QualifiedCirc(aCircle, GccEnt_unqualified),
                                    GccEnt_QualifiedLin(aLine, GccEnt_unqualified),
                                    anOnLine,
                                    1.0e-7);

  ASSERT_TRUE(aSolver.IsDone());
  EXPECT_EQ(aSolver.NbSolutions(), 2);
}

// Both crossings near vertex are returned, although point between them is within tolerance.
TEST(GccAna_Circ2d2TanOnTest, CircleLineOnCircle_CrossingNearVertex_TwoExactCircles)
{
  const gp_Circ2d aCircle(
    gp_Ax2d(gp_Pnt2d(3.9737851068010386, 2.9445908655411932), gp_Dir2d(1.0, 0.0)),
    0.57251577895574579);
  const gp_Lin2d  aLine(gp_Pnt2d(-1.3052232777330057, 7.015506871017525),
                       gp_Dir2d(0.84140740186333196, -0.54040131762385379));
  const gp_Circ2d anOnCircle(
    gp_Ax2d(gp_Pnt2d(4.0164407570036342, 2.18959853630626), gp_Dir2d(1.0, 0.0)),
    0.83534199497047834);

  const GccAna_Circ2d2TanOn aSolver(GccEnt_QualifiedCirc(aCircle, GccEnt_unqualified),
                                    GccEnt_QualifiedLin(aLine, GccEnt_unqualified),
                                    anOnCircle,
                                    1.0e-7);

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 3);
  // For third circle, circle of centres misses bisector by 6.3e-9.
  const double anErrors[] = {1.0e-13, 1.0e-13, 3.3e-9};
  for (int anIndex = 1; anIndex <= aSolver.NbSolutions(); ++anIndex)
  {
    SCOPED_TRACE(anIndex);
    const double    anError   = anErrors[anIndex - 1];
    const gp_Circ2d aSolution = aSolver.ThisSolution(anIndex);
    const gp_Pnt2d  aCenter   = aSolution.Location();
    const double    aDistance = aCenter.Distance(aCircle.Location());
    EXPECT_NEAR(aCenter.Distance(anOnCircle.Location()), anOnCircle.Radius(), 1.0e-13);
    EXPECT_NEAR(aLine.Distance(aCenter), aSolution.Radius(), anError);
    // First two circles are inside aCircle, third one encloses it.
    EXPECT_NEAR(anIndex < 3 ? aSolution.Radius() + aDistance : aSolution.Radius() - aDistance,
                aCircle.Radius(),
                anError);
  }
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, ArgumentLineAsOnLine_SameResultForBothDirections)
{
  const gp_Lin2d aLine(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
  const gp_Pnt2d aPoint(1.0, 2.0);
  for (const gp_Lin2d& anOn : {aLine, aLine.Reversed()})
  {
    const GccAna_Circ2d2TanOn aCircles(GccEnt_QualifiedLin(aLine, GccEnt_unqualified),
                                       aPoint,
                                       anOn,
                                       1.0e-7);
    EXPECT_FALSE(aCircles.IsDone());
  }
}
