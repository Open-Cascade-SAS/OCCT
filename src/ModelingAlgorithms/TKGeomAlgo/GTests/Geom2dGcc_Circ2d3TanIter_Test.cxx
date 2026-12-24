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

#include <gp_Elips2d.hxx>
#include <Geom2d_CartesianPoint.hxx>
#include <ElCLib.hxx>
#include <GccAna_Circ2d3Tan.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <GccEnt_QualifiedLin.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dGcc_Circ2d3Tan.hxx>
#include <Geom2dGcc_Circ2d3TanIter.hxx>
#include <Geom2dGcc_FunctionTanCuCuCu.hxx>
#include <Geom2dGcc_QCurve.hxx>
#include <Geom2dGcc_QualifiedCurve.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Pnt2d.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>
#include <Precision.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{

constexpr double THE_TOLERANCE    = 1.0e-7;
constexpr double THE_RESULT_ERROR = 1.0e-6;
//! Offset of starting parameters from parameters of solution.
constexpr double THE_OFFSET = 0.15;

//! Circle which every argument built below touches.
const gp_Circ2d THE_TARGET(gp_Ax2d(gp_Pnt2d(2.0, 3.0), gp_Dir2d(1.0, 0.0)), 2.0);

//! Argument touching target circle, with parameter of contact point on it.
struct CircleArgument
{
  gp_Circ2d Circle;
  double    Parameter; //!< parameter of contact point on Circle
};

struct LineArgument
{
  gp_Lin2d Line;
  double   Parameter; //!< parameter of contact point on Line
};

gp_Pnt2d targetPoint(const double theAngle)
{
  return ElCLib::Value(theAngle, THE_TARGET);
}

//! Circle of given radius touching target from outside at theAngle.
CircleArgument outerCircle(const double theAngle, const double theRadius)
{
  const gp_Dir2d  aDir(std::cos(theAngle), std::sin(theAngle));
  const gp_Pnt2d  aCentre(THE_TARGET.Location().XY()
                         + aDir.XY() * (THE_TARGET.Radius() + theRadius));
  const gp_Circ2d aCircle(gp_Ax2d(aCentre, gp_Dir2d(1.0, 0.0)), theRadius);
  return {aCircle, ElCLib::Parameter(aCircle, targetPoint(theAngle))};
}

//! Line touching target at theAngle, with its origin away from contact point.
LineArgument tangentLine(const double theAngle)
{
  const gp_Dir2d aDir(-std::sin(theAngle), std::cos(theAngle));
  const double   aParameter = 1.5;
  const gp_Pnt2d anOrigin(targetPoint(theAngle).XY() - aDir.XY() * aParameter);
  return {gp_Lin2d(anOrigin, aDir), aParameter};
}

//! Same circle parametrised clockwise from a rotated axis.
CircleArgument turned(const CircleArgument& theArgument)
{
  const gp_Ax22d  anAxes(theArgument.Circle.Location(), gp_Dir2d(0.6, 0.8), false);
  const gp_Circ2d aCircle(anAxes, theArgument.Circle.Radius());
  return {aCircle,
          ElCLib::Parameter(aCircle, ElCLib::Value(theArgument.Parameter, theArgument.Circle))};
}

Geom2dAdaptor_Curve curve(const gp_Circ2d& theCircle)
{
  return Geom2dAdaptor_Curve(new Geom2d_Circle(theCircle));
}

Geom2dGcc_QCurve unqualified(const gp_Circ2d& theCircle)
{
  return Geom2dGcc_QCurve(curve(theCircle), GccEnt_unqualified);
}

GccEnt_QualifiedCirc qualified(const CircleArgument& theArgument)
{
  return GccEnt_QualifiedCirc(theArgument.Circle, GccEnt_unqualified);
}

GccEnt_QualifiedLin qualified(const LineArgument& theArgument)
{
  return GccEnt_QualifiedLin(theArgument.Line, GccEnt_unqualified);
}

//! Checks that solution is one of solutions of analytic solver.
void expectAnalytic(const gp_Circ2d& theSolution, const GccAna_Circ2d3Tan& theReference)
{
  double aBest = Precision::Infinite();
  for (int i = 1; i <= theReference.NbSolutions(); ++i)
  {
    const gp_Circ2d anExpected = theReference.ThisSolution(i);
    aBest                      = std::min(aBest,
                     anExpected.Location().Distance(theSolution.Location())
                       + std::abs(anExpected.Radius() - theSolution.Radius()));
  }
  EXPECT_NEAR(aBest, 0.0, THE_RESULT_ERROR);
}

void expectTarget(const Geom2dGcc_Circ2d3TanIter& theSolver)
{
  ASSERT_TRUE(theSolver.IsDone());
  const gp_Circ2d aSolution = theSolver.ThisSolution();
  EXPECT_NEAR(aSolution.Location().Distance(THE_TARGET.Location()), 0.0, THE_RESULT_ERROR);
  EXPECT_NEAR(aSolution.Radius(), THE_TARGET.Radius(), THE_RESULT_ERROR);
  double   aParSol = 0.0;
  double   aParArg = 0.0;
  gp_Pnt2d aPoint;
  theSolver.Tangency1(aParSol, aParArg, aPoint);
  EXPECT_NEAR(ElCLib::Value(aParSol, aSolution).Distance(aPoint), 0.0, THE_RESULT_ERROR);
  theSolver.Tangency2(aParSol, aParArg, aPoint);
  EXPECT_NEAR(ElCLib::Value(aParSol, aSolution).Distance(aPoint), 0.0, THE_RESULT_ERROR);
  theSolver.Tangency3(aParSol, aParArg, aPoint);
  EXPECT_NEAR(ElCLib::Value(aParSol, aSolution).Distance(aPoint), 0.0, THE_RESULT_ERROR);
}

//! Compares analytic derivatives with central differences of values.
void expectDerivatives(Geom2dGcc_FunctionTanCuCuCu& theFunction,
                       const double                 theU1,
                       const double                 theU2,
                       const double                 theU3)
{
  constexpr double aStep = 1.0e-6;
  MathUtils_Vector aX(size_t(3), 0.0);
  aX.ChangeAt(0) = theU1;
  aX.ChangeAt(1) = theU2;
  aX.ChangeAt(2) = theU3;

  MathUtils_Vector aValues(size_t(3), 0.0);
  MathUtils_Matrix aJacobian(size_t(3), size_t(3), 0.0);
  ASSERT_TRUE(theFunction.Values(aX, aValues, aJacobian));
  MathUtils_Vector aPlain(size_t(3), 0.0);
  ASSERT_TRUE(theFunction.Value(aX, aPlain));

  for (size_t aCol = 0; aCol < 3; ++aCol)
  {
    MathUtils_Vector aForward  = aX;
    MathUtils_Vector aBackward = aX;
    aForward.ChangeAt(aCol) += aStep;
    aBackward.ChangeAt(aCol) -= aStep;
    MathUtils_Vector aPlus(size_t(3), 0.0);
    MathUtils_Vector aMinus(size_t(3), 0.0);
    ASSERT_TRUE(theFunction.Value(aForward, aPlus));
    ASSERT_TRUE(theFunction.Value(aBackward, aMinus));
    for (size_t aRow = 0; aRow < 3; ++aRow)
    {
      EXPECT_NEAR(aJacobian.At(aRow, aCol),
                  (aPlus.At(aRow) - aMinus.At(aRow)) / (2.0 * aStep),
                  1.0e-7)
        << "row " << aRow << " column " << aCol;
    }
  }
  for (size_t aRow = 0; aRow < 3; ++aRow)
  {
    EXPECT_EQ(aValues.At(aRow), aPlain.At(aRow));
  }
}

} // namespace

TEST(Geom2dGcc_FunctionTanCuCuCuTest, Derivatives_AllArgumentKinds_MatchFiniteDifferences)
{
  const gp_Circ2d           aCircle1 = outerCircle(0.3, 1.0).Circle;
  const gp_Circ2d           aCircle2 = outerCircle(2.4, 1.5).Circle.Reversed();
  const gp_Circ2d           aPoint(gp_Ax2d(targetPoint(4.4), gp_Dir2d(1.0, 0.0)), 0.0);
  const gp_Lin2d            aLine1 = tangentLine(0.3).Line;
  const gp_Lin2d            aLine2 = tangentLine(2.4).Line;
  const Geom2dAdaptor_Curve anEllipse1(
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(7.0, 1.0), gp_Dir2d(1.0, 1.0)), 2.0, 1.0));
  const Geom2dAdaptor_Curve anEllipse2(
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(-4.0, 2.0), gp_Dir2d(1.0, -1.0)), 3.0, 1.0));
  const Geom2dAdaptor_Curve anEllipse3(
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(1.0, 9.0), gp_Dir2d(0.0, 1.0)), 2.0, 0.5));

  Geom2dGcc_FunctionTanCuCuCu aCurves(anEllipse1, anEllipse2, anEllipse3);
  expectDerivatives(aCurves, 2.8, 0.4, 3.0);
  Geom2dGcc_FunctionTanCuCuCu aCircCurveCurve(aCircle1, anEllipse2, anEllipse3);
  expectDerivatives(aCircCurveCurve, 3.3, 0.4, 3.0);
  Geom2dGcc_FunctionTanCuCuCu aCircCircCurve(aCircle1, aCircle2, anEllipse3);
  expectDerivatives(aCircCircCurve, 3.3, 5.0, 3.0);
  Geom2dGcc_FunctionTanCuCuCu aPointCircCurve(aPoint, aCircle1, anEllipse3);
  expectDerivatives(aPointCircCurve, 1.0, 3.3, 3.0);
  Geom2dGcc_FunctionTanCuCuCu aCircLineCurve(aCircle1, aLine2, anEllipse3);
  expectDerivatives(aCircLineCurve, 3.3, 1.0, 3.0);
  Geom2dGcc_FunctionTanCuCuCu aLineCurveCurve(aLine1, anEllipse2, anEllipse3);
  expectDerivatives(aLineCurveCurve, 1.0, 0.4, 3.0);
  Geom2dGcc_FunctionTanCuCuCu aLineLineCurve(aLine1, aLine2, anEllipse3);
  expectDerivatives(aLineLineCurve, 1.0, 2.0, 3.0);
  const gp_Lin2d              aParallel(gp_Pnt2d(0.0, 8.0), aLine1.Direction().Reversed());
  Geom2dGcc_FunctionTanCuCuCu aParallelLines(aLine1, aParallel, anEllipse3);
  expectDerivatives(aParallelLines, 1.0, 2.0, 3.0);
}

TEST(Geom2dGcc_Circ2d3TanIterTest, ThreeCurves_StartAwayFromRoot_FindsTangentCircle)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  expectTarget(Geom2dGcc_Circ2d3TanIter(unqualified(aC1.Circle),
                                        unqualified(aC2.Circle),
                                        unqualified(aC3.Circle),
                                        aC1.Parameter + THE_OFFSET,
                                        aC2.Parameter - THE_OFFSET,
                                        aC3.Parameter + THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, CircleTwoCurves_StartAwayFromRoot_FindsTangentCircle)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aC1),
                                        unqualified(aC2.Circle),
                                        unqualified(aC3.Circle),
                                        aC1.Parameter + THE_OFFSET,
                                        aC2.Parameter - THE_OFFSET,
                                        aC3.Parameter + THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, TwoCirclesCurve_StartAwayFromRoot_FindsTangentCircle)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aC1),
                                        qualified(aC2),
                                        unqualified(aC3.Circle),
                                        aC1.Parameter + THE_OFFSET,
                                        aC2.Parameter - THE_OFFSET,
                                        aC3.Parameter + THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, LineTwoCurves_StartAwayFromRoot_FindsTangentCircle)
{
  const LineArgument   aL1 = tangentLine(0.3);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aL1),
                                        unqualified(aC2.Circle),
                                        unqualified(aC3.Circle),
                                        aL1.Parameter + THE_OFFSET,
                                        aC2.Parameter - THE_OFFSET,
                                        aC3.Parameter + THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, TwoLinesCurve_StartAwayFromRoot_FindsTangentCircle)
{
  const LineArgument   aL1 = tangentLine(0.3);
  const LineArgument   aL2 = tangentLine(2.4);
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aL1),
                                        qualified(aL2),
                                        unqualified(aC3.Circle),
                                        aL1.Parameter + THE_OFFSET,
                                        aL2.Parameter - THE_OFFSET,
                                        aC3.Parameter + THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, TwoCurvesPoint_StartAwayFromRoot_FindsTangentCircle)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  expectTarget(Geom2dGcc_Circ2d3TanIter(unqualified(aC1.Circle),
                                        unqualified(aC2.Circle),
                                        targetPoint(4.4),
                                        aC1.Parameter + THE_OFFSET,
                                        aC2.Parameter - THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, CurveTwoPoints_StartAwayFromRoot_FindsTangentCircle)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  expectTarget(Geom2dGcc_Circ2d3TanIter(unqualified(aC1.Circle),
                                        targetPoint(2.4),
                                        targetPoint(4.4),
                                        aC1.Parameter + THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, LineCurvePoint_StartAwayFromRoot_FindsTangentCircle)
{
  const LineArgument   aL1 = tangentLine(0.3);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aL1),
                                        unqualified(aC2.Circle),
                                        targetPoint(4.4),
                                        aL1.Parameter + THE_OFFSET,
                                        aC2.Parameter - THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, CircleLineCurve_StartAwayFromRoot_FindsTangentCircle)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  const LineArgument   aL2 = tangentLine(2.4);
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aC1),
                                        qualified(aL2),
                                        unqualified(aC3.Circle),
                                        aC1.Parameter + THE_OFFSET,
                                        aL2.Parameter - THE_OFFSET,
                                        aC3.Parameter + THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, CircleCurvePoint_StartAwayFromRoot_FindsTangentCircle)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aC1),
                                        unqualified(aC2.Circle),
                                        targetPoint(4.4),
                                        aC1.Parameter + THE_OFFSET,
                                        aC2.Parameter - THE_OFFSET,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, StartOutsidePeriod_FindsSameCircle)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  expectTarget(Geom2dGcc_Circ2d3TanIter(unqualified(aC1.Circle),
                                        unqualified(aC2.Circle),
                                        unqualified(aC3.Circle),
                                        aC1.Parameter + 2.0 * M_PI + THE_OFFSET,
                                        aC2.Parameter - 4.0 * M_PI,
                                        aC3.Parameter + 2.0 * M_PI,
                                        THE_TOLERANCE));
}

TEST(Geom2dGcc_Circ2d3TanIterTest, QualifierNotSatisfied_IsNotDone)
{
  const CircleArgument aC1 = outerCircle(0.3, 1.0);
  const CircleArgument aC2 = outerCircle(2.4, 1.5);
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  // Solution is outside of first argument, not enclosing it.
  const Geom2dGcc_Circ2d3TanIter aSolver(Geom2dGcc_QCurve(curve(aC1.Circle), GccEnt_enclosing),
                                         unqualified(aC2.Circle),
                                         unqualified(aC3.Circle),
                                         aC1.Parameter + THE_OFFSET,
                                         aC2.Parameter - THE_OFFSET,
                                         aC3.Parameter + THE_OFFSET,
                                         THE_TOLERANCE);
  EXPECT_FALSE(aSolver.IsDone());
}

TEST(Geom2dGcc_Circ2d3TanIterTest, ConcentricArguments_NoSolution_IsNotDone)
{
  const gp_Ax2d   anAxis(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
  const gp_Circ2d aC1(anAxis, 1.0);
  const gp_Circ2d aC2(anAxis, 2.0);
  const gp_Circ2d aC3(anAxis, 3.0);
  for (const double aStart : {0.0, 1.0, 2.5, 4.0})
  {
    const Geom2dGcc_Circ2d3TanIter aSolver(unqualified(aC1),
                                           unqualified(aC2),
                                           unqualified(aC3),
                                           aStart,
                                           aStart + 1.0,
                                           aStart + 2.0,
                                           THE_TOLERANCE);
    EXPECT_FALSE(aSolver.IsDone()) << "start " << aStart;
  }
}

TEST(Geom2dGcc_Circ2d3TanIterTest, ParallelLines_FindsCircleBetweenThem)
{
  const gp_Lin2d                 aL1(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
  const gp_Lin2d                 aL2(gp_Pnt2d(0.0, 4.0), gp_Dir2d(-1.0, 0.0));
  const gp_Circ2d                aCircle(gp_Ax2d(gp_Pnt2d(5.0, 2.0), gp_Dir2d(1.0, 0.0)), 1.0);
  const Geom2dGcc_Circ2d3TanIter aSolver(GccEnt_QualifiedLin(aL1, GccEnt_unqualified),
                                         GccEnt_QualifiedLin(aL2, GccEnt_unqualified),
                                         unqualified(aCircle),
                                         2.3,
                                         -1.8,
                                         M_PI - 0.2,
                                         THE_TOLERANCE);
  ASSERT_TRUE(aSolver.IsDone());
  EXPECT_NEAR(aSolver.ThisSolution().Location().Distance(gp_Pnt2d(2.0, 2.0)),
              0.0,
              THE_RESULT_ERROR);
  EXPECT_NEAR(aSolver.ThisSolution().Radius(), 2.0, THE_RESULT_ERROR);
}

// Circles tangent to two equal arguments and to third one are not isolated.
TEST(Geom2dGcc_Circ2d3TanIterTest, CoincidentArguments_IsNotDone)
{
  const CircleArgument           aC1 = outerCircle(0.3, 1.0);
  const CircleArgument           aC3 = outerCircle(4.4, 0.8);
  const Geom2dGcc_Circ2d3TanIter aSolver(unqualified(aC1.Circle),
                                         unqualified(aC1.Circle),
                                         unqualified(aC3.Circle),
                                         aC1.Parameter + THE_OFFSET,
                                         aC1.Parameter - THE_OFFSET,
                                         aC3.Parameter,
                                         THE_TOLERANCE);
  EXPECT_FALSE(aSolver.IsDone());
}

TEST(Geom2dGcc_Circ2d3TanIterTest, AnyStart_ReportedSolutionIsAnAnalyticSolution)
{
  const gp_Circ2d         aC1 = outerCircle(0.3, 1.0).Circle;
  const gp_Circ2d         aC2 = outerCircle(2.4, 1.5).Circle;
  const gp_Circ2d         aC3 = outerCircle(4.4, 0.8).Circle;
  const GccAna_Circ2d3Tan aReference(GccEnt_QualifiedCirc(aC1, GccEnt_unqualified),
                                     GccEnt_QualifiedCirc(aC2, GccEnt_unqualified),
                                     GccEnt_QualifiedCirc(aC3, GccEnt_unqualified),
                                     THE_TOLERANCE);
  ASSERT_TRUE(aReference.IsDone());

  int aNbDone = 0;
  for (int i = 0; i < 64; ++i)
  {
    const Geom2dGcc_Circ2d3TanIter aSolver(unqualified(aC1),
                                           unqualified(aC2),
                                           unqualified(aC3),
                                           (i % 4) * M_PI_2,
                                           (i / 4 % 4) * M_PI_2,
                                           (i / 16) * M_PI_2,
                                           THE_TOLERANCE);
    if (!aSolver.IsDone())
    {
      continue;
    }
    ++aNbDone;
    SCOPED_TRACE(testing::Message() << "start " << i);
    expectAnalytic(aSolver.ThisSolution(), aReference);
  }
  // Not every start converges.
  EXPECT_GE(aNbDone, 12);
}

TEST(Geom2dGcc_Circ2d3TanIterTest, Circ2d3Tan_ThreeEllipses_SolutionIsTangent)
{
  // Ellipses whose end of major axis touches target circle.
  Geom2dAdaptor_Curve aCurves[3];
  double              aStarts[3];
  const double        anAngles[3] = {0.3, 2.4, 4.4};
  for (int i = 0; i < 3; ++i)
  {
    const gp_Dir2d aDir(std::cos(anAngles[i]), std::sin(anAngles[i]));
    const gp_Pnt2d aCentre(THE_TARGET.Location().XY() + aDir.XY() * (THE_TARGET.Radius() + 2.0));
    aCurves[i] =
      Geom2dAdaptor_Curve(new Geom2d_Ellipse(gp_Ax2d(aCentre, aDir.Reversed()), 2.0, 1.0));
    aStarts[i] = THE_OFFSET;
  }
  const Geom2dGcc_Circ2d3Tan aSolver(Geom2dGcc_QualifiedCurve(aCurves[0], GccEnt_outside),
                                     Geom2dGcc_QualifiedCurve(aCurves[1], GccEnt_outside),
                                     Geom2dGcc_QualifiedCurve(aCurves[2], GccEnt_outside),
                                     THE_TOLERANCE,
                                     aStarts[0],
                                     aStarts[1],
                                     aStarts[2]);
  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 1);
  EXPECT_NEAR(aSolver.ThisSolution(1).Location().Distance(THE_TARGET.Location()),
              0.0,
              THE_RESULT_ERROR);
  EXPECT_NEAR(aSolver.ThisSolution(1).Radius(), THE_TARGET.Radius(), THE_RESULT_ERROR);
}

TEST(Geom2dGcc_Circ2d3TanIterTest, LinesAsCurves_ReportedSolutionIsAnAnalyticSolution)
{
  const gp_Lin2d          aL1 = tangentLine(0.3).Line;
  const gp_Lin2d          aL2 = tangentLine(2.4).Line;
  const gp_Circ2d         aC3 = outerCircle(4.4, 0.8).Circle;
  const GccAna_Circ2d3Tan aReference(GccEnt_QualifiedCirc(aC3, GccEnt_unqualified),
                                     GccEnt_QualifiedLin(aL1, GccEnt_unqualified),
                                     GccEnt_QualifiedLin(aL2, GccEnt_unqualified),
                                     THE_TOLERANCE);
  ASSERT_TRUE(aReference.IsDone());

  const Geom2dAdaptor_Curve aCurve1(new Geom2d_Line(aL1));
  const Geom2dAdaptor_Curve aCurve2(new Geom2d_Line(aL2));
  int                       aNbDone = 0;
  for (int i = 0; i < 64; ++i)
  {
    const Geom2dGcc_Circ2d3TanIter aSolver(Geom2dGcc_QCurve(aCurve1, GccEnt_unqualified),
                                           Geom2dGcc_QCurve(aCurve2, GccEnt_unqualified),
                                           unqualified(aC3),
                                           -3.0 + 2.0 * (i % 4),
                                           -3.0 + 2.0 * (i / 4 % 4),
                                           (i / 16) * M_PI_2,
                                           THE_TOLERANCE);
    if (!aSolver.IsDone())
    {
      continue;
    }
    ++aNbDone;
    SCOPED_TRACE(testing::Message() << "start " << i);
    expectAnalytic(aSolver.ThisSolution(), aReference);
  }
  // Not every start converges.
  EXPECT_GE(aNbDone, 36);
}

//==================================================================================================

// Circle arguments do not start on X axis and run clockwise.
TEST(Geom2dGcc_Circ2d3TanIterTest, TurnedCircleArguments_FindsTangentCircle)
{
  const CircleArgument aC1 = turned(outerCircle(0.3, 1.0));
  const CircleArgument aC2 = turned(outerCircle(2.4, 1.5));
  const CircleArgument aC3 = outerCircle(4.4, 0.8);
  const LineArgument   aL2 = tangentLine(2.4);
  {
    SCOPED_TRACE("circle, two curves");
    expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aC1),
                                          unqualified(aC2.Circle),
                                          unqualified(aC3.Circle),
                                          aC1.Parameter + THE_OFFSET,
                                          aC2.Parameter - THE_OFFSET,
                                          aC3.Parameter + THE_OFFSET,
                                          THE_TOLERANCE));
  }
  {
    SCOPED_TRACE("two circles, curve");
    expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aC1),
                                          qualified(aC2),
                                          unqualified(aC3.Circle),
                                          aC1.Parameter + THE_OFFSET,
                                          aC2.Parameter - THE_OFFSET,
                                          aC3.Parameter + THE_OFFSET,
                                          THE_TOLERANCE));
  }
  {
    SCOPED_TRACE("circle, line, curve");
    expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aC1),
                                          qualified(aL2),
                                          unqualified(aC3.Circle),
                                          aC1.Parameter + THE_OFFSET,
                                          aL2.Parameter - THE_OFFSET,
                                          aC3.Parameter + THE_OFFSET,
                                          THE_TOLERANCE));
  }
  {
    SCOPED_TRACE("circle, curve, point");
    expectTarget(Geom2dGcc_Circ2d3TanIter(qualified(aC1),
                                          unqualified(aC3.Circle),
                                          targetPoint(2.4),
                                          aC1.Parameter + THE_OFFSET,
                                          aC3.Parameter - THE_OFFSET,
                                          THE_TOLERANCE));
  }
}

//==================================================================================================

// A solution is accepted only if both qualifiers admit positions of their arguments.
TEST(Geom2dGcc_Circ2d3TanIterTest, TwoCirclesCurve_EachQualifierSelectsItsOwnArgument)
{
  // Returns circle touching target at theAngle; target is in thePosition relative to it.
  const auto anArgument = [](const double theAngle, const GccEnt_Position thePosition) {
    const double aRadius = thePosition == GccEnt_outside     ? 1.0
                           : thePosition == GccEnt_enclosing ? 0.8
                                                             : 3.5;
    // Signed distance from centre of target towards contact point.
    const double aDistance =
      thePosition == GccEnt_outside ? THE_TARGET.Radius() + aRadius : THE_TARGET.Radius() - aRadius;
    const gp_Dir2d  aDir(std::cos(theAngle), std::sin(theAngle));
    const gp_Pnt2d  aCentre(THE_TARGET.Location().XY() + aDir.XY() * aDistance);
    const gp_Circ2d aCircle(gp_Ax2d(aCentre, gp_Dir2d(1.0, 0.0)), aRadius);
    return CircleArgument{aCircle, ElCLib::Parameter(aCircle, targetPoint(theAngle))};
  };

  const CircleArgument aCurve = outerCircle(4.4, 0.8);
  for (const GccEnt_Position aPosition1 : {GccEnt_outside, GccEnt_enclosing, GccEnt_enclosed})
  {
    for (const GccEnt_Position aPosition2 : {GccEnt_outside, GccEnt_enclosing, GccEnt_enclosed})
    {
      const CircleArgument aC1 = anArgument(0.3, aPosition1);
      const CircleArgument aC2 = anArgument(2.4, aPosition2);
      for (const GccEnt_Position aQualifier1 :
           {GccEnt_unqualified, GccEnt_outside, GccEnt_enclosing, GccEnt_enclosed})
      {
        for (const GccEnt_Position aQualifier2 :
             {GccEnt_unqualified, GccEnt_outside, GccEnt_enclosing, GccEnt_enclosed})
        {
          SCOPED_TRACE(testing::Message() << "positions " << aPosition1 << " " << aPosition2
                                          << " qualifiers " << aQualifier1 << " " << aQualifier2);
          const Geom2dGcc_Circ2d3TanIter aSolver(GccEnt_QualifiedCirc(aC1.Circle, aQualifier1),
                                                 GccEnt_QualifiedCirc(aC2.Circle, aQualifier2),
                                                 unqualified(aCurve.Circle),
                                                 aC1.Parameter + THE_OFFSET,
                                                 aC2.Parameter - THE_OFFSET,
                                                 aCurve.Parameter + THE_OFFSET,
                                                 THE_TOLERANCE);
          const bool                     isAdmitted =
            (aQualifier1 == GccEnt_unqualified || aQualifier1 == aPosition1)
            && (aQualifier2 == GccEnt_unqualified || aQualifier2 == aPosition2);
          EXPECT_EQ(aSolver.IsDone(), isAdmitted);
          if (aSolver.IsDone())
          {
            EXPECT_NEAR(aSolver.ThisSolution().Location().Distance(THE_TARGET.Location()),
                        0.0,
                        THE_RESULT_ERROR);
          }
        }
      }
    }
  }
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d3TanIterTest, ArcOfEllipseAndTwoPoints_ContactsAreOnTheArc)
{
  const occ::handle<Geom2d_Ellipse> anEllipse =
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 10.0, 6.0);
  const Geom2dAdaptor_Curve anArc(anEllipse, 0.2, 1.2);
  // Circles through second pair of points touch ellipse only outside of arc.
  const std::pair<gp_Pnt2d, gp_Pnt2d> aPointPairs[2] = {
    {gp_Pnt2d(20.0, 0.0), gp_Pnt2d(17.551651, 8.629660)},
    {gp_Pnt2d(10.0, 17.320508), gp_Pnt2d(0.471932, 17.994988)}};
  int aNbFound = 0;
  for (const auto& [aPoint1, aPoint2] : aPointPairs)
  {
    for (int aStart = 2; aStart <= 12; ++aStart)
    {
      const Geom2dGcc_Circ2d3Tan aCircles(Geom2dGcc_QualifiedCurve(anArc, GccEnt_unqualified),
                                          new Geom2d_CartesianPoint(aPoint1),
                                          new Geom2d_CartesianPoint(aPoint2),
                                          1.0e-7,
                                          0.1 * aStart);
      for (int i = 1; aCircles.IsDone() && i <= aCircles.NbSolutions(); ++i)
      {
        double   aParSol = 0.0, aParArg = 0.0;
        gp_Pnt2d aPoint;
        aCircles.Tangency1(i, aParSol, aParArg, aPoint);
        ++aNbFound;
        EXPECT_GE(aParArg, 0.2 - 1.0e-7) << "start " << 0.1 * aStart;
        EXPECT_LE(aParArg, 1.2 + 1.0e-7) << "start " << 0.1 * aStart;
      }
    }
  }
  EXPECT_GT(aNbFound, 0);
}
