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

#include <GccAna_Circ2d2TanRad.hxx>
#include <GccEnt.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <GccEnt_QualifiedLin.hxx>
#include <GeomAbs_CurveType.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Lin2d.hxx>
#include <NCollection_DynamicArray.hxx>

#include "GccTest_Argument.pxx"

#include <gtest/gtest.h>

#include <cmath>

// Solutions of an unqualified argument are union of solutions for all its positions.

namespace
{
using namespace GccTest;

//! Returns true if circle touches argument in this position.
bool isInPosition(const gp_Circ2d&      theSolution,
                  const Argument&       theArgument,
                  const GccEnt_Position thePosition)
{
  const gp_Pnt2d aCenter = theSolution.Location();
  const double   aRadius = theSolution.Radius();
  if (theArgument.Type == GeomAbs_Line)
  {
    // Interior of a line is on its left side.
    const double aSide =
      theArgument.Line.Direction().XY().Crossed(aCenter.XY() - theArgument.Line.Location().XY());
    return std::abs(aSide - (thePosition == GccEnt_enclosed ? aRadius : -aRadius)) <= THE_TOLERANCE;
  }
  if (theArgument.Type == GeomAbs_OtherCurve)
  {
    return std::abs(aCenter.Distance(theArgument.Point) - aRadius) <= THE_TOLERANCE;
  }
  const double aDistance  = aCenter.Distance(theArgument.Circle.Location());
  const double anArgument = theArgument.Circle.Radius();
  const double anExpected = thePosition == GccEnt_outside     ? anArgument + aRadius
                            : thePosition == GccEnt_enclosing ? aRadius - anArgument
                                                              : anArgument - aRadius;
  return std::abs(aDistance - anExpected) <= THE_TOLERANCE;
}

void addSolutions(const GccAna_Circ2d2TanRad& theSolver, NCollection_DynamicArray<Found>& theFound)
{
  for (int i = 1; i <= theSolver.NbSolutions(); ++i)
  {
    Found aSolution{theSolver.ThisSolution(i).Location(), GccEnt_unqualified, GccEnt_unqualified};
    theSolver.WhichQualifier(i, aSolution.Position1, aSolution.Position2);
    AddUnique(theFound, aSolution);
  }
}

//! Solves and checks solutions. Order of arguments has to be circle, line, point.
void solve(const Argument&                  theFirst,
           const GccEnt_Position            theQualifier1,
           const Argument&                  theSecond,
           const GccEnt_Position            theQualifier2,
           const double                     theRadius,
           NCollection_DynamicArray<Found>& theFound)
{
  const auto aCheck = [&](const GccAna_Circ2d2TanRad& theSolver) {
    ASSERT_TRUE(theSolver.IsDone());
    for (int i = 1; i <= theSolver.NbSolutions(); ++i)
    {
      const gp_Circ2d aSolution  = theSolver.ThisSolution(i);
      GccEnt_Position aPosition1 = GccEnt_unqualified, aPosition2 = GccEnt_unqualified;
      theSolver.WhichQualifier(i, aPosition1, aPosition2);
      EXPECT_NEAR(aSolution.Radius(), theRadius, THE_TOLERANCE);
      EXPECT_TRUE(isInPosition(aSolution, theFirst, aPosition1))
        << "first position " << aPosition1 << " centre " << aSolution.Location().X() << " "
        << aSolution.Location().Y();
      EXPECT_TRUE(isInPosition(aSolution, theSecond, aPosition2))
        << "second position " << aPosition2 << " centre " << aSolution.Location().X() << " "
        << aSolution.Location().Y();
    }
    addSolutions(theSolver, theFound);
  };

  if (theFirst.Type == GeomAbs_Circle)
  {
    const GccEnt_QualifiedCirc aFirst(theFirst.Circle, theQualifier1);
    if (theSecond.Type == GeomAbs_Circle)
    {
      const GccEnt_QualifiedCirc aSecond(theSecond.Circle, theQualifier2);
      aCheck(GccAna_Circ2d2TanRad(aFirst, aSecond, theRadius, 1.e-7));
    }
    else if (theSecond.Type == GeomAbs_Line)
    {
      const GccEnt_QualifiedLin aSecond(theSecond.Line, theQualifier2);
      aCheck(GccAna_Circ2d2TanRad(aFirst, aSecond, theRadius, 1.e-7));
    }
    else
    {
      aCheck(GccAna_Circ2d2TanRad(aFirst, theSecond.Point, theRadius, 1.e-7));
    }
    return;
  }
  const GccEnt_QualifiedLin aFirst(theFirst.Line, theQualifier1);
  if (theSecond.Type == GeomAbs_Line)
  {
    const GccEnt_QualifiedLin aSecond(theSecond.Line, theQualifier2);
    aCheck(GccAna_Circ2d2TanRad(aFirst, aSecond, theRadius, 1.e-7));
  }
  else
  {
    aCheck(GccAna_Circ2d2TanRad(aFirst, theSecond.Point, theRadius, 1.e-7));
  }
}

//! Compares every pair of qualifiers with union over positions, for several radii.
void compare(const Argument& theFirst, const Argument& theSecond)
{
  for (const double aRadius : {1.0, 2.0, 3.0, 5.0, 8.0})
  {
    for (const GccEnt_Position aQualifier1 :
         {GccEnt_unqualified, GccEnt_enclosing, GccEnt_enclosed, GccEnt_outside})
    {
      for (const GccEnt_Position aQualifier2 :
           {GccEnt_unqualified, GccEnt_enclosing, GccEnt_enclosed, GccEnt_outside})
      {
        // A line is not enclosed by a solution, a point has one form only.
        if ((theFirst.Type == GeomAbs_Line && aQualifier1 == GccEnt_enclosing)
            || (theSecond.Type == GeomAbs_Line && aQualifier2 == GccEnt_enclosing)
            || (theSecond.Type == GeomAbs_OtherCurve && aQualifier2 != GccEnt_unqualified))
        {
          continue;
        }
        // Without an unqualified argument both compared sets come from same call.
        if (aQualifier1 != GccEnt_unqualified
            && (aQualifier2 != GccEnt_unqualified || theSecond.Type == GeomAbs_OtherCurve))
        {
          continue;
        }
        SCOPED_TRACE(testing::Message() << "radius " << aRadius << " qualifiers "
                                        << GccEnt::PositionToString(aQualifier1) << " "
                                        << GccEnt::PositionToString(aQualifier2));
        NCollection_DynamicArray<Found> aDirect, aUnion;
        solve(theFirst, aQualifier1, theSecond, aQualifier2, aRadius, aDirect);
        for (const GccEnt_Position aPosition1 : Expand(theFirst, aQualifier1))
        {
          for (const GccEnt_Position aPosition2 : Expand(theSecond, aQualifier2))
          {
            solve(theFirst, aPosition1, theSecond, aPosition2, aRadius, aUnion);
          }
        }
        ASSERT_EQ(aDirect.Size(), aUnion.Size());
        for (const Found& aFound : aDirect)
        {
          bool isFound = false;
          for (const Found& anOther : aUnion)
          {
            isFound = isFound || aFound.Center.Distance(anOther.Center) <= GccTest::THE_TOLERANCE;
          }
          EXPECT_TRUE(isFound) << "centre " << aFound.Center.X() << " " << aFound.Center.Y();
        }
      }
    }
  }
}
} // namespace

//==================================================================================================

TEST(GccAna_Circ2d2TanRadTest, CircleCircle_UnqualifiedIsUnionOfPositions)
{
  compare(Circle(0.0, 0.0, 4.0), Circle(1.0, -3.0, 2.0));
  compare(Circle(1.0, -4.0, 3.0), Circle(4.0, -3.0, 4.0));
  compare(Circle(-3.0, 0.0, 4.0), Circle(7.0, 1.0, 1.0));
}

//==================================================================================================

TEST(GccAna_Circ2d2TanRadTest, CircleLine_UnqualifiedIsUnionOfPositions)
{
  compare(Circle(-4.0, 0.0, 2.0), Line(0.0, -4.0, 1.0, 0.0));
  compare(Circle(0.0, 0.0, 5.0), Line(0.0, 1.3, -1.0, 0.0));
}

//==================================================================================================

TEST(GccAna_Circ2d2TanRadTest, LineLine_UnqualifiedIsUnionOfPositions)
{
  compare(Line(0.0, -0.7, 1.0, 0.0), Line(1.0, 0.0, 0.6, 0.8));
}

//==================================================================================================

// Points inside and outside of circle.
TEST(GccAna_Circ2d2TanRadTest, CirclePoint_UnqualifiedIsUnionOfPositions)
{
  compare(Circle(1.0, 0.0, 3.0), Point(1.0, 1.0));
  compare(Circle(-3.0, -4.0, 4.0), Point(-1.0, -4.0));
  compare(Circle(0.0, 0.0, 5.0), Point(6.0, 2.5));
}

//==================================================================================================

TEST(GccAna_Circ2d2TanRadTest, LinePoint_UnqualifiedIsUnionOfPositions)
{
  compare(Line(-2.0, 0.0, -1.0, 0.0), Point(-2.0, 0.0));
  compare(Line(0.0, 1.3, 1.0, 0.0), Point(6.0, 2.5));
}

// Two loci cross by less than tolerance; both intersections are exact circles.
TEST(GccAna_Circ2d2TanRadTest, CircleLine_LociCrossWithinTolerance_TwoExactCircles)
{
  const double               aDepth = 9.e-8;
  const gp_Circ2d            aCircle(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0);
  const gp_Lin2d             aLine(gp_Pnt2d(0.0, 8.0 - aDepth), gp_Dir2d(1.0, 0.0));
  const GccAna_Circ2d2TanRad aSolver(GccEnt::Outside(aCircle), GccEnt::Outside(aLine), 3.0, 1.e-7);

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 2);
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    const gp_Pnt2d aCenter = aSolver.ThisSolution(anIndex).Location();
    EXPECT_NEAR(aCenter.Distance(aCircle.Location()), 5.0, 1.e-13);
    EXPECT_NEAR(aLine.Distance(aCenter), 3.0, 1.e-13);
  }
  // Chord which line of centres cuts from circle of centres.
  EXPECT_NEAR(aSolver.ThisSolution(1).Location().Distance(aSolver.ThisSolution(2).Location()),
              2.0 * std::sqrt(aDepth * (10.0 - aDepth)),
              1.e-9);
}

// Loci of centres for two circles cross by less than tolerance, outside and inside.
TEST(GccAna_Circ2d2TanRadTest, CircleCircle_LociCrossWithinTolerance_TwoExactCircles)
{
  const double    aDepth = 9.e-8;
  const gp_Circ2d aFirst(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0);

  // Radius 1: loci of radii 3 and 2 apart; radius 5: loci of radii 7 and 4, nested.
  const struct
  {
    double Distance;
    double Radius;
    double SecondRadius;
    double SecondDistance;
    bool   IsEnclosing;
  } aCases[] = {{5.0 - aDepth, 1.0, 1.0, 2.0, false}, {3.0 + aDepth, 5.0, 1.0, 4.0, true}};

  for (const auto& aCase : aCases)
  {
    SCOPED_TRACE(aCase.Radius);
    const gp_Circ2d            aSecond(gp_Ax2d(gp_Pnt2d(aCase.Distance, 0.0), gp_Dir2d(1.0, 0.0)),
                            aCase.SecondRadius);
    const GccAna_Circ2d2TanRad aSolver(GccEnt::Outside(aFirst),
                                       aCase.IsEnclosing ? GccEnt::Enclosing(aSecond)
                                                         : GccEnt::Outside(aSecond),
                                       aCase.Radius,
                                       1.e-7);
    ASSERT_TRUE(aSolver.IsDone());
    ASSERT_EQ(aSolver.NbSolutions(), 2);
    for (int anIndex = 1; anIndex <= 2; ++anIndex)
    {
      const gp_Pnt2d aCenter = aSolver.ThisSolution(anIndex).Location();
      EXPECT_NEAR(aCenter.Distance(aFirst.Location()), 2.0 + aCase.Radius, 1.e-13);
      EXPECT_NEAR(aCenter.Distance(aSecond.Location()), aCase.SecondDistance, 1.e-13);
    }
  }
}

// Loci which touch, or miss each other by less than tolerance, give one circle.
TEST(GccAna_Circ2d2TanRadTest, CircleLine_LociTouchOrMissWithinTolerance_OneCircle)
{
  const gp_Circ2d aCircle(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0);
  for (const double aGap : {0.0, 9.e-8})
  {
    SCOPED_TRACE(aGap);
    const gp_Lin2d             aLine(gp_Pnt2d(0.0, 8.0 + aGap), gp_Dir2d(1.0, 0.0));
    const GccAna_Circ2d2TanRad aSolver(GccEnt::Outside(aCircle),
                                       GccEnt::Outside(aLine),
                                       3.0,
                                       1.e-7);
    ASSERT_TRUE(aSolver.IsDone());
    ASSERT_EQ(aSolver.NbSolutions(), 1);
    EXPECT_NEAR(aSolver.ThisSolution(1).Location().Distance(aCircle.Location()), 5.0, 1.e-7);
  }
}
