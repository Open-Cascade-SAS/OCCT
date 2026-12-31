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

#include <gp_Pnt2d.hxx>
#include <gp_Ax2d.hxx>
#include <GccAna_Circ2dTanOnRad.hxx>
#include <GccAna_Lin2dTanObl.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Lin2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
constexpr double THE_TOLERANCE = 1.e-6;

//! Checks centre, radius and tangency point of every solution.
template <class TheDistance>
void checkSolutions(const GccAna_Circ2dTanOnRad& theSolver,
                    const gp_Circ2d&             theCentres,
                    const double                 theRadius,
                    const TheDistance&           theDistance)
{
  ASSERT_TRUE(theSolver.IsDone());
  for (int i = 1; i <= theSolver.NbSolutions(); ++i)
  {
    const gp_Circ2d aSolution = theSolver.ThisSolution(i);
    EXPECT_NEAR(theCentres.Distance(aSolution.Location()), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aSolution.Radius(), theRadius, THE_TOLERANCE);
    double   aParSol = 0.0, aParArg = 0.0;
    gp_Pnt2d aPoint;
    theSolver.Tangency1(i, aParSol, aParArg, aPoint);
    EXPECT_NEAR(aPoint.Distance(aSolution.Location()), theRadius, THE_TOLERANCE);
    EXPECT_NEAR(theDistance(aPoint), 0.0, THE_TOLERANCE);
  }
}
} // namespace

//==================================================================================================

TEST(GccAna_Circ2dTanOnRadTest, PointCircle_TwoSolutions_HaveTheirOwnData)
{
  const gp_Pnt2d              aPoint(1.0, 1.0);
  const gp_Circ2d             aCentres = GccTest::MakeCircle(4.0, 1.0, 3.0);
  const GccAna_Circ2dTanOnRad aSolver(aPoint, aCentres, 2.0, 1.e-7);
  ASSERT_EQ(aSolver.NbSolutions(), 2);
  checkSolutions(aSolver, aCentres, 2.0, [&](const gp_Pnt2d& theTangency) {
    return theTangency.Distance(aPoint);
  });
}

//==================================================================================================

// Radius is distance to nearest or farthest point of circle of centres.
TEST(GccAna_Circ2dTanOnRadTest, PointCircle_SingleSolution_IsCentredOnTheCircle)
{
  const gp_Pnt2d  aPoint(3.0, 0.0);
  const gp_Circ2d aCentres = GccTest::MakeCircle(3.0, 2.0, 3.0);
  for (const double aRadius : {1.0, 5.0})
  {
    const GccAna_Circ2dTanOnRad aSolver(aPoint, aCentres, aRadius, 1.e-7);
    ASSERT_EQ(aSolver.NbSolutions(), 1);
    checkSolutions(aSolver, aCentres, aRadius, [&](const gp_Pnt2d& theTangency) {
      return theTangency.Distance(aPoint);
    });
  }
}

//==================================================================================================

// Circle of centres touches locus of centres at one point.
TEST(GccAna_Circ2dTanOnRadTest, CircleCircle_TouchingLoci_ReportsThePoint)
{
  struct Case
  {
    gp_Circ2d       Argument; // circle to touch
    gp_Circ2d       Centres;  // circle on which centres of solutions lie
    double          Radius;   // radius of solutions
    GccEnt_Position Position; // qualifier of Argument
  };

  const Case aCases[] = {
    {GccTest::MakeCircle(-1.0, 0.0, 4.0),
     GccTest::MakeCircle(-1.0, -1.0, 1.0),
     2.0,
     GccEnt_enclosed},
    {GccTest::MakeCircle(1.0, 3.0, 4.0), GccTest::MakeCircle(2.0, 3.0, 2.0), 1.0, GccEnt_enclosed},
    {GccTest::MakeCircle(0.0, 0.0, 1.0), GccTest::MakeCircle(6.0, 0.0, 3.0), 2.0, GccEnt_outside},
  };
  for (const Case& aCase : aCases)
  {
    for (const GccEnt_Position aQualifier : {aCase.Position, GccEnt_unqualified})
    {
      const GccAna_Circ2dTanOnRad aSolver(GccEnt_QualifiedCirc(aCase.Argument, aQualifier),
                                          aCase.Centres,
                                          aCase.Radius,
                                          1.e-7);
      ASSERT_GE(aSolver.NbSolutions(), 1);
      checkSolutions(aSolver, aCase.Centres, aCase.Radius, [&](const gp_Pnt2d& theTangency) {
        return theTangency.Distance(aCase.Argument.Location()) - aCase.Argument.Radius();
      });
    }
  }
}

//==================================================================================================

TEST(GccAna_Lin2dTanOblTest, UnqualifiedCircle_EachLineHasItsOwnIntersection)
{
  const gp_Lin2d           aLine(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
  const GccAna_Lin2dTanObl aSolver(
    GccEnt_QualifiedCirc(GccTest::MakeCircle(2.0, 5.0, 2.0), GccEnt_unqualified),
    aLine,
    M_PI / 3.0);
  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 2);
  for (int i = 1; i <= 2; ++i)
  {
    double   aParSol = 0.0, aParArg = 0.0;
    gp_Pnt2d aPoint;
    aSolver.Intersection2(i, aParSol, aParArg, aPoint);
    EXPECT_NEAR(aLine.Distance(aPoint), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aSolver.ThisSolution(i).Distance(aPoint), 0.0, THE_TOLERANCE);
  }
}

//==================================================================================================

TEST(GccAna_Circ2dTanOnRadTest, PointAtCentreOfOnCirc_GivesFiniteCircle)
{
  const gp_Pnt2d  aPoint(5.0, 3.0);
  const gp_Circ2d anOn(gp_Ax2d(aPoint, gp_Dir2d(1.0, 0.0)), 2.0);

  const GccAna_Circ2dTanOnRad aCircles(aPoint, anOn, 2.0, 1.0e-7);
  ASSERT_TRUE(aCircles.IsDone());
  ASSERT_EQ(aCircles.NbSolutions(), 1);
  const gp_Circ2d aCircle = aCircles.ThisSolution(1);
  EXPECT_NEAR(aCircle.Location().Distance(aPoint), 2.0, 1.0e-12);
  EXPECT_NEAR(aCircle.Radius(), 2.0, 1.0e-12);
}
