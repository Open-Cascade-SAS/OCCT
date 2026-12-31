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

#include <GccAna_Lin2d2Tan.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Lin2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

// A qualified line runs from first circle to second; enclosed means on its left side.

namespace
{
constexpr double THE_TOLERANCE = 1.e-6;

//! Signed distance from point to line, positive on left side.
double leftDistance(const gp_Lin2d& theLine, const gp_Pnt2d& thePoint)
{
  return theLine.Direction().XY().Crossed(thePoint.XY() - theLine.Location().XY());
}

//! Number of common tangents of circles which qualifiers admit. Circles do not touch.
int expectedNumber(const gp_Circ2d&      theFirst,
                   const gp_Circ2d&      theSecond,
                   const GccEnt_Position theQualifier1,
                   const GccEnt_Position theQualifier2)
{
  const double aDistance = theFirst.Location().Distance(theSecond.Location());
  int          aNumber   = 0;
  for (const int aSide1 : {1, -1})
  {
    for (const int aSide2 : {1, -1})
    {
      if ((theQualifier1 != GccEnt_unqualified
           && aSide1 != (theQualifier1 == GccEnt_enclosing ? 1 : -1))
          || (theQualifier2 != GccEnt_unqualified
              && aSide2 != (theQualifier2 == GccEnt_enclosing ? 1 : -1)))
      {
        continue;
      }
      if (std::abs(aSide2 * theSecond.Radius() - aSide1 * theFirst.Radius()) < aDistance)
      {
        ++aNumber;
      }
    }
  }
  return aNumber;
}

void checkAllQualifiers(const gp_Circ2d& theFirst, const gp_Circ2d& theSecond)
{
  for (const GccEnt_Position aQualifier1 : {GccEnt_unqualified, GccEnt_enclosing, GccEnt_outside})
  {
    for (const GccEnt_Position aQualifier2 : {GccEnt_unqualified, GccEnt_enclosing, GccEnt_outside})
    {
      SCOPED_TRACE(testing::Message()
                   << "qualifiers " << aQualifier1 << " " << aQualifier2 << " first centre "
                   << theFirst.Location().X() << " " << theFirst.Location().Y());
      const GccAna_Lin2d2Tan aSolver(GccEnt_QualifiedCirc(theFirst, aQualifier1),
                                     GccEnt_QualifiedCirc(theSecond, aQualifier2),
                                     1.e-7);
      ASSERT_TRUE(aSolver.IsDone());
      EXPECT_EQ(aSolver.NbSolutions(),
                expectedNumber(theFirst, theSecond, aQualifier1, aQualifier2));
      for (int i = 1; i <= aSolver.NbSolutions(); ++i)
      {
        const gp_Lin2d  aLine      = aSolver.ThisSolution(i);
        GccEnt_Position aReported1 = GccEnt_noqualifier;
        GccEnt_Position aReported2 = GccEnt_noqualifier;
        aSolver.WhichQualifier(i, aReported1, aReported2);
        EXPECT_EQ(aReported1, aQualifier1);
        EXPECT_EQ(aReported2, aQualifier2);

        const double aSide1 = leftDistance(aLine, theFirst.Location());
        const double aSide2 = leftDistance(aLine, theSecond.Location());
        EXPECT_NEAR(std::abs(aSide1), theFirst.Radius(), THE_TOLERANCE);
        EXPECT_NEAR(std::abs(aSide2), theSecond.Radius(), THE_TOLERANCE);
        if (aQualifier1 != GccEnt_unqualified)
        {
          EXPECT_EQ(aSide1 > 0.0, aQualifier1 == GccEnt_enclosing);
        }
        if (aQualifier2 != GccEnt_unqualified)
        {
          EXPECT_EQ(aSide2 > 0.0, aQualifier2 == GccEnt_enclosing);
        }

        double   aParSol = 0.0, aParArg = 0.0;
        gp_Pnt2d aPoint;
        aSolver.Tangency1(i, aParSol, aParArg, aPoint);
        EXPECT_NEAR(aLine.Distance(aPoint), 0.0, THE_TOLERANCE);
        EXPECT_NEAR(aPoint.Distance(theFirst.Location()), theFirst.Radius(), THE_TOLERANCE);
        aSolver.Tangency2(i, aParSol, aParArg, aPoint);
        EXPECT_NEAR(aLine.Distance(aPoint), 0.0, THE_TOLERANCE);
        EXPECT_NEAR(aPoint.Distance(theSecond.Location()), theSecond.Radius(), THE_TOLERANCE);
      }
    }
  }
}

} // namespace

//==================================================================================================

TEST(GccAna_Lin2d2TanTest, TwoCircles_AllQualifierPairs_SeparateAndCrossing)
{
  checkAllQualifiers(GccTest::MakeCircle(4.0, 5.0, 2.0), GccTest::MakeCircle(-5.0, -2.0, 1.0));
  checkAllQualifiers(GccTest::MakeCircle(-5.0, -2.0, 1.0), GccTest::MakeCircle(4.0, 5.0, 2.0));
  checkAllQualifiers(GccTest::MakeCircle(-5.0, -1.0, 5.0), GccTest::MakeCircle(-4.0, -5.0, 1.0));
  checkAllQualifiers(GccTest::MakeCircle(-4.0, -5.0, 1.0), GccTest::MakeCircle(-5.0, -1.0, 5.0));
}

//==================================================================================================

// Line through contact point of two circles has enclosing circle on its left side.
TEST(GccAna_Lin2d2TanTest, TouchingCircles_OutsideThenEnclosing_KeepsTheSides)
{
  const gp_Circ2d aFirst  = GccTest::MakeCircle(0.0, 0.0, 3.0);
  const gp_Circ2d aSecond = GccTest::MakeCircle(0.0, -5.0, 2.0);
  for (const bool isFirstEnclosing : {true, false})
  {
    const GccAna_Lin2d2Tan aSolver(
      GccEnt_QualifiedCirc(aFirst, isFirstEnclosing ? GccEnt_enclosing : GccEnt_outside),
      GccEnt_QualifiedCirc(aSecond, isFirstEnclosing ? GccEnt_outside : GccEnt_enclosing),
      1.e-7);
    ASSERT_TRUE(aSolver.IsDone());
    ASSERT_EQ(aSolver.NbSolutions(), 1);
    EXPECT_EQ(leftDistance(aSolver.ThisSolution(1), aFirst.Location()) > 0.0, isFirstEnclosing);
  }
}
