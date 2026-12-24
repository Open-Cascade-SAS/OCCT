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

// Circle is tangent to ellipse x^2/16 + y^2/4 = 1, passes through (10, 0) and has its centre on a
// curve through (7, 0). Solution has centre (7, 0) and radius 3 and touches ellipse at (4, 0).

#include "GccTest_Argument.pxx"

#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_CartesianPoint.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dGcc_Circ2d2TanOn.hxx>
#include <Geom2dGcc_Circ2d2TanOnIter.hxx>
#include <Geom2dGcc_FunctionTanCuCuOnCu.hxx>
#include <Geom2dGcc_QCurve.hxx>
#include <Geom2dGcc.hxx>
#include <Geom2dGcc_QualifiedCurve.hxx>
#include <ElCLib.hxx>
#include <GccEnt.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <GccEnt_QualifiedLin.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Lin2d.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

#include <array>
#include <cmath>

namespace
{
constexpr double THE_TAN_TOLERANCE = 1.e-7;
const gp_Pnt2d   THE_TAN_POINT(10.0, 0.0);

//==================================================================================================

Geom2dAdaptor_Curve tanOnEllipse()
{
  return Geom2dAdaptor_Curve(new Geom2d_Ellipse(gp_Ax22d(), 4.0, 2.0));
}

//==================================================================================================

gp_Lin2d tanOnLine()
{
  return gp_Lin2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
}

//==================================================================================================

// Circle of radius 5 through (7, 0); (7, 0) has parameter pi/2.
gp_Circ2d tanOnCircle()
{
  return gp_Circ2d(gp_Ax22d(gp_Pnt2d(7.0, -5.0), gp_Dir2d(1.0, 0.0)), 5.0);
}

//==================================================================================================

// Straight segment from (5, 0) to (9, 0), seen by algorithm as a general curve.
Geom2dAdaptor_Curve tanOnBezier()
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles(1) = gp_Pnt2d(5.0, 0.0);
  aPoles(2) = gp_Pnt2d(9.0, 0.0);
  return Geom2dAdaptor_Curve(new Geom2d_BezierCurve(aPoles));
}

//==================================================================================================

void checkExpectedCircle(const gp_Circ2d& theCircle)
{
  EXPECT_LE(theCircle.Location().Distance(gp_Pnt2d(7.0, 0.0)), 1.e-5);
  EXPECT_NEAR(theCircle.Radius(), 3.0, 1.e-5);
}
} // namespace

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnIterTest, CurvePoint_CenterOnLine)
{
  const Geom2dGcc_QCurve           aCurve(tanOnEllipse(), GccEnt_unqualified);
  const Geom2dGcc_Circ2d2TanOnIter aBuilder(aCurve,
                                            THE_TAN_POINT,
                                            tanOnLine(),
                                            0.1,
                                            7.2,
                                            THE_TAN_TOLERANCE);
  ASSERT_TRUE(aBuilder.IsDone());
  checkExpectedCircle(aBuilder.ThisSolution());
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnIterTest, CurvePoint_CenterOnCircle)
{
  const Geom2dGcc_QCurve           aCurve(tanOnEllipse(), GccEnt_unqualified);
  const Geom2dGcc_Circ2d2TanOnIter aBuilder(aCurve,
                                            THE_TAN_POINT,
                                            tanOnCircle(),
                                            0.1,
                                            M_PI / 2 + 0.02,
                                            THE_TAN_TOLERANCE);
  ASSERT_TRUE(aBuilder.IsDone());
  checkExpectedCircle(aBuilder.ThisSolution());
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnIterTest, CurvePoint_CenterOnCurve)
{
  const Geom2dGcc_QCurve           aCurve(tanOnEllipse(), GccEnt_unqualified);
  const Geom2dGcc_Circ2d2TanOnIter aBuilder(aCurve,
                                            THE_TAN_POINT,
                                            tanOnBezier(),
                                            0.1,
                                            0.55,
                                            THE_TAN_TOLERANCE);
  ASSERT_TRUE(aBuilder.IsDone());
  checkExpectedCircle(aBuilder.ThisSolution());
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnIterTest, PublicTanOn_CurvePoint_CenterOnLine)
{
  const Geom2dGcc_QualifiedCurve aCurve(tanOnEllipse(), GccEnt_unqualified);
  const Geom2dAdaptor_Curve      anOn(new Geom2d_Line(tanOnLine()));
  const Geom2dGcc_Circ2d2TanOn   aBuilder(aCurve,
                                        new Geom2d_CartesianPoint(THE_TAN_POINT),
                                        anOn,
                                        THE_TAN_TOLERANCE,
                                        0.1,
                                        7.2);
  ASSERT_TRUE(aBuilder.IsDone());
  ASSERT_EQ(aBuilder.NbSolutions(), 1);
  checkExpectedCircle(aBuilder.ThisSolution(1));
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnIterTest, PublicTanOn_CurvePoint_CenterOnCircle)
{
  const Geom2dGcc_QualifiedCurve aCurve(tanOnEllipse(), GccEnt_unqualified);
  const Geom2dAdaptor_Curve      anOn(new Geom2d_Circle(tanOnCircle()));
  const Geom2dGcc_Circ2d2TanOn   aBuilder(aCurve,
                                        new Geom2d_CartesianPoint(THE_TAN_POINT),
                                        anOn,
                                        THE_TAN_TOLERANCE,
                                        0.1,
                                        M_PI / 2 + 0.02);
  ASSERT_TRUE(aBuilder.IsDone());
  ASSERT_EQ(aBuilder.NbSolutions(), 1);
  checkExpectedCircle(aBuilder.ThisSolution(1));
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnIterTest, PublicTanOn_CurvePoint_CenterOnCurve)
{
  const Geom2dGcc_QualifiedCurve aCurve(tanOnEllipse(), GccEnt_unqualified);
  const Geom2dGcc_Circ2d2TanOn   aBuilder(aCurve,
                                        new Geom2d_CartesianPoint(THE_TAN_POINT),
                                        tanOnBezier(),
                                        THE_TAN_TOLERANCE,
                                        0.1,
                                        0.55);
  ASSERT_TRUE(aBuilder.IsDone());
  ASSERT_EQ(aBuilder.NbSolutions(), 1);
  checkExpectedCircle(aBuilder.ThisSolution(1));
}

//==================================================================================================

// Centre is on a circle, whose seam is between start parameter and solution.
TEST(Geom2dGcc_Circ2d2TanOnIterTest, PublicTanOn_CurveCurve_CircleSolutionIsNotOverwritten)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles(1) = gp_Pnt2d(10.0, -5.0);
  aPoles(2) = gp_Pnt2d(10.0, 5.0);
  const Geom2dGcc_QualifiedCurve aCurve1(tanOnEllipse(), GccEnt_unqualified);
  const Geom2dGcc_QualifiedCurve aCurve2(Geom2dAdaptor_Curve(new Geom2d_BezierCurve(aPoles)),
                                         GccEnt_unqualified);
  const gp_Pnt2d                 aLocusCentre(7.0 - 5.0 * std::cos(0.05), -5.0 * std::sin(0.05));
  const Geom2dAdaptor_Curve      anOn(
    new Geom2d_Circle(gp_Ax22d(aLocusCentre, gp_Dir2d(1.0, 0.0)), 5.0));
  const Geom2dGcc_Circ2d2TanOn
    aBuilder(aCurve1, aCurve2, anOn, THE_TAN_TOLERANCE, 0.1, 0.55, 2.0 * M_PI - 0.03);
  ASSERT_TRUE(aBuilder.IsDone());
  ASSERT_EQ(aBuilder.NbSolutions(), 1);
  checkExpectedCircle(aBuilder.ThisSolution(1));
}

//==================================================================================================

// Circle x^2 + y^2 = 16 and segment x = 10, centre on a circle through (7, 0).
TEST(Geom2dGcc_Circ2d2TanOnIterTest, CircleCurve_CenterOnCircle)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles(1) = gp_Pnt2d(10.0, -5.0);
  aPoles(2) = gp_Pnt2d(10.0, 5.0);
  const gp_Circ2d            aCircle(gp_Ax22d(), 4.0);
  const GccEnt_QualifiedCirc aQualified = GccEnt::Unqualified(aCircle);
  const Geom2dGcc_QCurve     aCurve(Geom2dAdaptor_Curve(new Geom2d_BezierCurve(aPoles)),
                                GccEnt_unqualified);
  const Geom2dGcc_Circ2d2TanOnIter
    aBuilder(aQualified, aCurve, tanOnCircle(), 0.1, 0.55, M_PI / 2 + 0.02, THE_TAN_TOLERANCE);
  ASSERT_TRUE(aBuilder.IsDone());
  checkExpectedCircle(aBuilder.ThisSolution());
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnIterTest, FunctionJacobianMatchesFiniteDifferences)
{
  const Geom2dAdaptor_Curve     aCurve1 = tanOnEllipse();
  const Geom2dAdaptor_Curve     aCurve2(new Geom2d_Ellipse(gp_Ax22d(), 7.0, 3.0));
  Geom2dGcc_FunctionTanCuCuOnCu aTwoCurves(aCurve1, aCurve2, tanOnCircle(), 3.0);
  Geom2dGcc_FunctionTanCuCuOnCu aCurvePoint(aCurve1, THE_TAN_POINT, tanOnCircle(), 3.0);
  EXPECT_EQ(aTwoCurves.NbVariables(), 4);
  EXPECT_EQ(aCurvePoint.NbVariables(), 3);
  EXPECT_EQ(aCurvePoint.NbEquations(), 3);
  for (Geom2dGcc_FunctionTanCuCuOnCu* aFunction : {&aTwoCurves, &aCurvePoint})
  {
    const int        aSize = aFunction->NbVariables();
    MathUtils_Vector aX(1, aSize), aF(1, aSize), aPlus(1, aSize), aMinus(1, aSize);
    MathUtils_Matrix aD(1, aSize, 1, aSize);
    for (int i = 1; i <= aSize; ++i)
    {
      aX(i) = 0.4 * i;
    }
    ASSERT_TRUE(aFunction->Values(aX, aF, aD));
    for (int j = 1; j <= aSize; ++j)
    {
      const double     aStep = 1.0e-6;
      MathUtils_Vector aShifted(aX);
      aShifted(j) = aX(j) + aStep;
      ASSERT_TRUE(aFunction->Value(aShifted, aPlus));
      aShifted(j) = aX(j) - aStep;
      ASSERT_TRUE(aFunction->Value(aShifted, aMinus));
      for (int i = 1; i <= aSize; ++i)
      {
        EXPECT_NEAR(aD(i, j), (aPlus(i) - aMinus(i)) / (2.0 * aStep), 1.0e-6)
          << "equation " << i << " variable " << j << " size " << aSize;
      }
    }
  }
}

//==================================================================================================

// Reported parameters give reported points on solution, arguments and curve of centres.
TEST(Geom2dGcc_Circ2d2TanOnIterTest, ReportedParametersMatchReportedPoints)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles(1)                                = gp_Pnt2d(10.0, -5.0);
  aPoles(2)                                = gp_Pnt2d(10.0, 5.0);
  const Geom2dAdaptor_Curve      anEllipse = tanOnEllipse();
  const Geom2dAdaptor_Curve      aSegment(new Geom2d_BezierCurve(aPoles));
  const Geom2dGcc_QualifiedCurve aCurve1(anEllipse, GccEnt_unqualified);
  const Geom2dGcc_QualifiedCurve aCurve2(aSegment, GccEnt_unqualified);
  // Curves of centres through (7, 0).
  const Geom2dAdaptor_Curve aLoci[]   = {Geom2dAdaptor_Curve(new Geom2d_Circle(tanOnCircle())),
                                         Geom2dAdaptor_Curve(new Geom2d_Line(tanOnLine())),
                                         tanOnBezier()};
  const double              aStarts[] = {M_PI / 2 + 0.02, 7.2, 0.55};
  for (int aCase = 0; aCase < 3; ++aCase)
  {
    SCOPED_TRACE(aCase);
    const Geom2dGcc_Circ2d2TanOn
      aBuilder(aCurve1, aCurve2, aLoci[aCase], THE_TAN_TOLERANCE, 0.1, 0.55, aStarts[aCase]);
    ASSERT_TRUE(aBuilder.IsDone());
    const gp_Circ2d aCircle = aBuilder.ThisSolution(1);
    checkExpectedCircle(aCircle);

    double   aParSol = 0.0, aParArg = 0.0;
    gp_Pnt2d aPoint;
    aBuilder.Tangency1(1, aParSol, aParArg, aPoint);
    EXPECT_LE(ElCLib::Value(aParSol, aCircle).Distance(aPoint), 1.e-5);
    EXPECT_LE(anEllipse.EvalD0(aParArg).Distance(aPoint), 1.e-5);
    aBuilder.Tangency2(1, aParSol, aParArg, aPoint);
    EXPECT_LE(ElCLib::Value(aParSol, aCircle).Distance(aPoint), 1.e-5);
    EXPECT_LE(aSegment.EvalD0(aParArg).Distance(aPoint), 1.e-5);
    aBuilder.CenterOn3(1, aParArg, aPoint);
    EXPECT_LE(aLoci[aCase].EvalD0(aParArg).Distance(aCircle.Location()), 1.e-5);
  }
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnIterTest, ReportedParametersWithPointMatchReportedPoints)
{
  const Geom2dAdaptor_Curve      anEllipse = tanOnEllipse();
  const Geom2dGcc_QualifiedCurve aCurve(anEllipse, GccEnt_unqualified);
  const Geom2dAdaptor_Curve      aLoci[]   = {Geom2dAdaptor_Curve(new Geom2d_Circle(tanOnCircle())),
                                              Geom2dAdaptor_Curve(new Geom2d_Line(tanOnLine())),
                                              tanOnBezier()};
  const double                   aStarts[] = {M_PI / 2 + 0.02, 7.2, 0.55};
  for (int aCase = 0; aCase < 3; ++aCase)
  {
    SCOPED_TRACE(aCase);
    const Geom2dGcc_Circ2d2TanOn aBuilder(aCurve,
                                          new Geom2d_CartesianPoint(THE_TAN_POINT),
                                          aLoci[aCase],
                                          THE_TAN_TOLERANCE,
                                          0.1,
                                          aStarts[aCase]);
    ASSERT_TRUE(aBuilder.IsDone());
    const gp_Circ2d aCircle = aBuilder.ThisSolution(1);

    double   aParSol = 0.0, aParArg = 0.0;
    gp_Pnt2d aPoint;
    aBuilder.Tangency1(1, aParSol, aParArg, aPoint);
    EXPECT_LE(ElCLib::Value(aParSol, aCircle).Distance(aPoint), 1.e-5);
    EXPECT_LE(anEllipse.EvalD0(aParArg).Distance(aPoint), 1.e-5);
    aBuilder.Tangency2(1, aParSol, aParArg, aPoint);
    EXPECT_LE(ElCLib::Value(aParSol, aCircle).Distance(THE_TAN_POINT), 1.e-5);
    EXPECT_EQ(aParArg, 0.0);
    aBuilder.CenterOn3(1, aParArg, aPoint);
    EXPECT_LE(aLoci[aCase].EvalD0(aParArg).Distance(aCircle.Location()), 1.e-5);
  }
}

//==================================================================================================

// Curve of centres is first argument itself, where a circle of zero radius fits equations.
TEST(Geom2dGcc_Circ2d2TanOnTest, CentreOnTheTangentCircle_HasNoNullRadiusSolution)
{
  const gp_Circ2d           aCircle(gp_Ax22d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0);
  const Geom2dAdaptor_Curve aCircleCurve(new Geom2d_Circle(aCircle));

  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(-3.0, 1.0);
  aPoles(2) = gp_Pnt2d(0.0, 1.5);
  aPoles(3) = gp_Pnt2d(3.0, 1.0);
  const Geom2dAdaptor_Curve aBezier(new Geom2d_BezierCurve(aPoles));

  for (const double aStart : {0.3, 0.5, 0.7, 2.4, 2.6})
  {
    SCOPED_TRACE(aStart);
    const Geom2dGcc_Circ2d2TanOn aSolver(Geom2dGcc::Unqualified(aCircleCurve),
                                         Geom2dGcc::Unqualified(aBezier),
                                         aCircleCurve,
                                         1.e-6,
                                         aStart,
                                         aStart < 1.5 ? 0.8 : 0.2,
                                         aStart);
    // Bezier curve is too close to circle for a tangent circle of radius 4.
    EXPECT_FALSE(aSolver.IsDone());
  }

  // With line x = 5, circles of radius 4 centred at (1, +-sqrt(3)) are solutions.
  const Geom2dAdaptor_Curve    aLine(new Geom2d_Line(gp_Pnt2d(5.0, 0.0), gp_Dir2d(0.0, 1.0)));
  const Geom2dGcc_Circ2d2TanOn aSolver(Geom2dGcc::Unqualified(aCircleCurve),
                                       Geom2dGcc::Unqualified(aLine),
                                       aCircleCurve,
                                       1.e-6,
                                       M_PI / 3.0 + M_PI + 0.1,
                                       1.6,
                                       M_PI / 3.0 + 0.1);
  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 2);
  for (int i = 1; i <= 2; ++i)
  {
    const gp_Pnt2d aCentre = aSolver.ThisSolution(i).Location();
    EXPECT_NEAR(aCentre.X(), 1.0, 1.e-6);
    EXPECT_NEAR(std::abs(aCentre.Y()), std::sqrt(3.0), 1.e-6);
    EXPECT_NEAR(aSolver.ThisSolution(i).Radius(), 4.0, 1.e-6);
  }
  EXPECT_GT(aSolver.ThisSolution(1).Location().Distance(aSolver.ThisSolution(2).Location()), 1.0);
}

//==================================================================================================

// Two circles and a circle of centres give eight solutions here; each is returned once.
TEST(Geom2dGcc_Circ2d2TanOnTest, AnalyticCircles_EightSolutions_AreReturnedOnce)
{
  const gp_Ax22d            anAxes(gp_Pnt2d(10.0, 10.0), gp_Dir2d(1.0, 0.0));
  const Geom2dAdaptor_Curve aFirst(new Geom2d_Circle(anAxes, 1.0));
  const Geom2dAdaptor_Curve aSecond(
    new Geom2d_Circle(gp_Ax22d(gp_Pnt2d(13.0, 10.0), gp_Dir2d(1.0, 0.0)), 1.0));
  const gp_Pnt2d            anOnCentre(7.0, 10.0);
  const Geom2dAdaptor_Curve anOn(new Geom2d_Circle(gp_Ax22d(anOnCentre, gp_Dir2d(1.0, 0.0)), 6.0));

  const Geom2dGcc_Circ2d2TanOn aSolver(Geom2dGcc::Unqualified(aFirst),
                                       Geom2dGcc::Unqualified(aSecond),
                                       anOn,
                                       1.e-7,
                                       0.0,
                                       0.0,
                                       0.0);

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 8);
  for (int i = 1; i <= aSolver.NbSolutions(); ++i)
  {
    const gp_Circ2d aSolution = aSolver.ThisSolution(i);
    EXPECT_NEAR(aSolution.Location().Distance(anOnCentre), 6.0, 1.e-7);
    for (const gp_Pnt2d& aCentre : {gp_Pnt2d(10.0, 10.0), gp_Pnt2d(13.0, 10.0)})
    {
      EXPECT_NEAR(GccTest::TangencyGap(aSolution, GccTest::MakeCircle(aCentre, 1.0)), 0.0, 1.e-7);
    }
    for (int j = 1; j < i; ++j)
    {
      const gp_Circ2d aPrevious = aSolver.ThisSolution(j);
      EXPECT_GT(aSolution.Location().Distance(aPrevious.Location())
                  + std::abs(aSolution.Radius() - aPrevious.Radius()),
                1.e-5)
        << "solutions " << j << " and " << i;
    }
  }
}

//==================================================================================================

// Circle of centres does not start on X axis; it runs counterclockwise or clockwise.
TEST(Geom2dGcc_Circ2d2TanOnIterTest, CurveCurve_TurnedCircleOfCentres)
{
  const Geom2dGcc_QCurve aFirst(Geom2dAdaptor_Curve(new Geom2d_Circle(
                                  gp_Circ2d(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0))),
                                GccEnt_unqualified);
  const Geom2dGcc_QCurve aSecond(
    Geom2dAdaptor_Curve(
      new Geom2d_Circle(gp_Circ2d(gp_Ax2d(gp_Pnt2d(8.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0))),
    GccEnt_unqualified);
  const gp_Pnt2d aCentre(4.0, 3.0);
  for (const bool isDirect : {true, false})
  {
    SCOPED_TRACE(isDirect ? "counterclockwise" : "clockwise");
    const gp_Circ2d aCentres(gp_Ax22d(gp_Pnt2d(4.0, 0.0), gp_Dir2d(0.6, 0.8), isDirect), 3.0);
    const Geom2dGcc_Circ2d2TanOnIter aSolver(aFirst,
                                             aSecond,
                                             aCentres,
                                             std::atan2(3.0, 4.0) + 0.1,
                                             std::atan2(3.0, -4.0) - 0.1,
                                             ElCLib::Parameter(aCentres, aCentre) + 0.1,
                                             1.0e-7);
    ASSERT_TRUE(aSolver.IsDone());
    EXPECT_NEAR(aSolver.ThisSolution().Location().Distance(aCentre), 0.0, 1.0e-6);
    EXPECT_NEAR(aSolver.ThisSolution().Radius(), 3.0, 1.0e-6);
  }
}

//==================================================================================================

// Solution has centre (0, 3.5) and radius 1.5, and its centre is on right side of line y = 5.
TEST(Geom2dGcc_Circ2d2TanOnIterTest, LineAwayFromOrigin_SideIsMeasuredFromTheLine)
{
  const gp_Lin2d               aLine(gp_Pnt2d(-1.0, 5.0), gp_Dir2d(1.0, 0.0));
  const Geom2dGcc_QCurve       aCurve(tanOnEllipse(), GccEnt_unqualified);
  const gp_Lin2d               anOnLine(gp_Pnt2d(0.0, 0.0), gp_Dir2d(0.0, 1.0));
  const gp_Circ2d              anOnCircle(gp_Ax22d(gp_Pnt2d(-5.0, 3.5), gp_Dir2d(1.0, 0.0)), 5.0);
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles(1) = gp_Pnt2d(0.0, 2.5);
  aPoles(2) = gp_Pnt2d(0.0, 4.5);
  const Geom2dAdaptor_Curve anOnCurve(new Geom2d_BezierCurve(aPoles));

  for (const bool isReversed : {false, true})
  {
    const gp_Lin2d aDirected = isReversed ? aLine.Reversed() : aLine;
    const double   aParLine  = ElCLib::Parameter(aDirected, gp_Pnt2d(0.1, 5.0));
    for (const GccEnt_Position aPosition : {GccEnt_outside, GccEnt_enclosed})
    {
      SCOPED_TRACE(aPosition == GccEnt_outside ? "outside" : "enclosed");
      SCOPED_TRACE(isReversed ? "reversed line" : "forward line");
      const GccEnt_QualifiedLin aQualified(aDirected, aPosition);
      const bool                isExpected = isReversed == (aPosition == GccEnt_enclosed);
      const auto                aCheck     = [&](const auto& theOn, const double theParameter) {
        const Geom2dGcc_Circ2d2TanOnIter aBuilder(aQualified,
                                                  aCurve,
                                                  theOn,
                                                  aParLine,
                                                  M_PI / 2 + 0.05,
                                                  theParameter,
                                                  THE_TAN_TOLERANCE);
        EXPECT_EQ(aBuilder.IsDone(), isExpected);
        if (aBuilder.IsDone())
        {
          EXPECT_LE(aBuilder.ThisSolution().Location().Distance(gp_Pnt2d(0.0, 3.5)), 1.e-5);
          EXPECT_NEAR(aBuilder.ThisSolution().Radius(), 1.5, 1.e-5);
        }
      };
      aCheck(anOnLine, 3.4);
      aCheck(anOnCircle, 0.02);
      aCheck(anOnCurve, 0.48);
    }
  }
}

//==================================================================================================

// From these start parameters an iteration reaches zero radius.
TEST(Geom2dGcc_Circ2d2TanOnIterTest, TwoCurves_StepReachesZeroRadius_FindsTangentCircle)
{
  const Geom2dAdaptor_Curve aFirst(
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(-3.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0, 1.0));
  const Geom2dAdaptor_Curve aSecond(
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(4.0, 1.3), gp_Dir2d(std::cos(0.4), std::sin(0.4))),
                       1.7,
                       1.1));
  const gp_Lin2d aLine(gp_Pnt2d(0.0, 0.0), gp_Dir2d(0.0, 1.0));

  for (const auto& [aParam1, aParam2, aParamOn] : {std::array<double, 3>{1.0, 1.5, 2.0},
                                                   std::array<double, 3>{1.5, 2.0, 0.0},
                                                   std::array<double, 3>{2.0, 2.0, 0.0},
                                                   std::array<double, 3>{1.5, 3.5, 5.0}})
  {
    SCOPED_TRACE(testing::Message() << aParam1 << " " << aParam2 << " " << aParamOn);
    const Geom2dGcc_Circ2d2TanOnIter aSolver(Geom2dGcc_QCurve(aFirst, GccEnt_unqualified),
                                             Geom2dGcc_QCurve(aSecond, GccEnt_unqualified),
                                             aLine,
                                             aParam1,
                                             aParam2,
                                             aParamOn,
                                             THE_TAN_TOLERANCE);
    EXPECT_TRUE(aSolver.IsDone());
    if (!aSolver.IsDone())
    {
      continue;
    }
    const gp_Circ2d aCircle = aSolver.ThisSolution();
    EXPECT_NEAR(aCircle.Location().X(), 0.0, 1.e-9);
    double   aParSol = 0.0, aParArg = 0.0;
    gp_Pnt2d aContact;
    aSolver.Tangency1(aParSol, aParArg, aContact);
    const auto [aPoint1, aTangent1] = aFirst.EvalD1(aParArg);
    EXPECT_NEAR(aPoint1.Distance(aCircle.Location()), aCircle.Radius(), 1.e-6);
    EXPECT_NEAR(aTangent1.Dot(gp_Vec2d(aPoint1, aCircle.Location())), 0.0, 1.e-6);
    aSolver.Tangency2(aParSol, aParArg, aContact);
    const auto [aPoint2, aTangent2] = aSecond.EvalD1(aParArg);
    EXPECT_NEAR(aPoint2.Distance(aCircle.Location()), aCircle.Radius(), 1.e-6);
    EXPECT_NEAR(aTangent2.Dot(gp_Vec2d(aPoint2, aCircle.Location())), 0.0, 1.e-6);
  }
}
