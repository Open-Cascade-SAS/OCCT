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

#include <gp_Elips2d.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Vec2d.hxx>
#include <Geom2dConvert.hxx>
#include <gtest/gtest.h>

#include <cmath>

#include <GccEnt.hxx>
#include <NCollection_DynamicArray.hxx>
#include <gp_Lin2d.hxx>
#include <Geom2dGcc_QCurve.hxx>
#include <Geom2dGcc_Circ2d2TanRadGeo.hxx>
#include <GccEnt_QualifiedLin.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <GccAna_Circ2d2TanRad.hxx>
#include <ElCLib.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dGcc_Circ2d2TanRad.hxx>
#include <Geom2dGcc_Circ2dTanCen.hxx>
#include <Geom2dGcc.hxx>
#include <Geom2dGcc_QualifiedCurve.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2d_CartesianPoint.hxx>
#include <Geom2d_Hyperbola.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_Parabola.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Pnt2d.hxx>
#include <Precision.hxx>

#include <GCPnts_AbscissaPoint.hxx>

namespace
{
double circleLength(const gp_Circ2d& theCircle)
{
  const occ::handle<Geom2d_Circle> aCurve = new Geom2d_Circle(theCircle);
  Geom2dAdaptor_Curve              anAdaptor(aCurve);
  return GCPnts_AbscissaPoint::Length(anAdaptor);
}
} // namespace

// Solver for general curves is compared with analytic solver on lines and circles, for both
// orientations and all pairs of qualifiers.

namespace
{
using namespace GccTest;

double distanceTo(const Argument& theArgument, const gp_Pnt2d& thePoint)
{
  if (theArgument.Type == GeomAbs_Circle)
  {
    return std::abs(thePoint.Distance(theArgument.Circle.Location()) - theArgument.Circle.Radius());
  }
  return theArgument.Type == GeomAbs_Line ? theArgument.Line.Distance(thePoint)
                                          : thePoint.Distance(theArgument.Point);
}

//! Returns qualifier of analytic solver for a position. Analytic solver uses disk of a circle as
//! its interior, but interior of a clockwise curve is outside of disk.
GccEnt_Position analyticPosition(const Argument& theArgument, const GccEnt_Position thePosition)
{
  if (!theArgument.IsGeneral || theArgument.Type != GeomAbs_Circle || theArgument.Circle.IsDirect()
      || thePosition == GccEnt_enclosing)
  {
    return thePosition;
  }
  return thePosition == GccEnt_enclosed ? GccEnt_outside : GccEnt_enclosed;
}

void addAnalytic(const GccAna_Circ2d2TanRad&      theSolver,
                 const Found&                     thePositions,
                 NCollection_DynamicArray<Found>& theFound)
{
  for (int i = 1; theSolver.IsDone() && i <= theSolver.NbSolutions(); ++i)
  {
    AddUnique(
      theFound,
      {theSolver.ThisSolution(i).Location(), thePositions.Position1, thePositions.Position2});
  }
}

NCollection_DynamicArray<Found> reference(const Argument&       theFirst,
                                          const GccEnt_Position theQualifier1,
                                          const Argument&       theSecond,
                                          const GccEnt_Position theQualifier2,
                                          const double          theRadius)
{
  NCollection_DynamicArray<Found> aFound;
  for (const GccEnt_Position aPosition1 : Expand(theFirst, theQualifier1))
  {
    for (const GccEnt_Position aPosition2 : Expand(theSecond, theQualifier2))
    {
      const Found           aPositions{gp_Pnt2d(), aPosition1, aPosition2};
      const GccEnt_Position aFirst  = analyticPosition(theFirst, aPosition1);
      const GccEnt_Position aSecond = analyticPosition(theSecond, aPosition2);
      // Analytic solver takes a circle before a line.
      if (theSecond.Type == GeomAbs_OtherCurve)
      {
        if (theFirst.Type == GeomAbs_Circle)
        {
          addAnalytic(GccAna_Circ2d2TanRad(GccEnt_QualifiedCirc(theFirst.Circle, aFirst),
                                           theSecond.Point,
                                           theRadius,
                                           1.e-7),
                      aPositions,
                      aFound);
        }
        else
        {
          addAnalytic(GccAna_Circ2d2TanRad(GccEnt_QualifiedLin(theFirst.Line, aFirst),
                                           theSecond.Point,
                                           theRadius,
                                           1.e-7),
                      aPositions,
                      aFound);
        }
      }
      else if (theFirst.Type == GeomAbs_Circle && theSecond.Type == GeomAbs_Circle)
      {
        addAnalytic(GccAna_Circ2d2TanRad(GccEnt_QualifiedCirc(theFirst.Circle, aFirst),
                                         GccEnt_QualifiedCirc(theSecond.Circle, aSecond),
                                         theRadius,
                                         1.e-7),
                    aPositions,
                    aFound);
      }
      else if (theFirst.Type == GeomAbs_Circle)
      {
        addAnalytic(GccAna_Circ2d2TanRad(GccEnt_QualifiedCirc(theFirst.Circle, aFirst),
                                         GccEnt_QualifiedLin(theSecond.Line, aSecond),
                                         theRadius,
                                         1.e-7),
                    aPositions,
                    aFound);
      }
      else if (theSecond.Type == GeomAbs_Circle)
      {
        addAnalytic(GccAna_Circ2d2TanRad(GccEnt_QualifiedCirc(theSecond.Circle, aSecond),
                                         GccEnt_QualifiedLin(theFirst.Line, aFirst),
                                         theRadius,
                                         1.e-7),
                    aPositions,
                    aFound);
      }
      else
      {
        addAnalytic(GccAna_Circ2d2TanRad(GccEnt_QualifiedLin(theFirst.Line, aFirst),
                                         GccEnt_QualifiedLin(theSecond.Line, aSecond),
                                         theRadius,
                                         1.e-7),
                    aPositions,
                    aFound);
      }
    }
  }
  return aFound;
}

//! Checks tangency of all solutions and collects them.
NCollection_DynamicArray<Found> collect(const Geom2dGcc_Circ2d2TanRadGeo& theSolver,
                                        const Argument&                   theFirst,
                                        const Argument&                   theSecond,
                                        const double                      theRadius)
{
  NCollection_DynamicArray<Found> aFound;
  for (int i = 1; theSolver.IsDone() && i <= theSolver.NbSolutions(); ++i)
  {
    const gp_Circ2d aSolution = theSolver.ThisSolution(i);
    EXPECT_NEAR(aSolution.Radius(), theRadius, THE_TOLERANCE);
    double   aParSolution = 0.0, aParArgument = 0.0;
    gp_Pnt2d aPoint1, aPoint2;
    theSolver.Tangency1(i, aParSolution, aParArgument, aPoint1);
    EXPECT_NEAR(distanceTo(theFirst, aPoint1), 0.0, THE_TOLERANCE);
    if (theFirst.Type == GeomAbs_Circle)
    {
      EXPECT_NEAR(ElCLib::Value(aParArgument, theFirst.Circle).Distance(aPoint1),
                  0.0,
                  THE_TOLERANCE);
    }
    theSolver.Tangency2(i, aParSolution, aParArgument, aPoint2);
    EXPECT_NEAR(distanceTo(theSecond, aPoint2), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aPoint1.Distance(aSolution.Location()), theRadius, THE_TOLERANCE);
    EXPECT_NEAR(aPoint2.Distance(aSolution.Location()), theRadius, THE_TOLERANCE);

    Found aSolutionFound{aSolution.Location(), GccEnt_unqualified, GccEnt_unqualified};
    theSolver.WhichQualifier(i, aSolutionFound.Position1, aSolutionFound.Position2);
    AddUnique(aFound, aSolutionFound);
  }
  return aFound;
}

//! Calls constructor of general solver which takes these arguments.
NCollection_DynamicArray<Found> solve(const Argument&       theFirst,
                                      const GccEnt_Position theQualifier1,
                                      const Argument&       theSecond,
                                      const GccEnt_Position theQualifier2,
                                      const double          theRadius)
{
  const auto aQCurve = [](const Argument& theArgument, const GccEnt_Position theQualifier) {
    occ::handle<Geom2d_Curve> aCurve;
    if (theArgument.Type == GeomAbs_Circle)
    {
      aCurve = new Geom2d_Circle(theArgument.Circle);
    }
    else
    {
      aCurve = new Geom2d_Line(theArgument.Line);
    }
    return Geom2dGcc_QCurve(Geom2dAdaptor_Curve(aCurve), theQualifier);
  };
  const auto aCollect = [&](const Geom2dGcc_Circ2d2TanRadGeo& theSolver) {
    return collect(theSolver, theFirst, theSecond, theRadius);
  };
  if (theSecond.Type == GeomAbs_OtherCurve)
  {
    return aCollect(Geom2dGcc_Circ2d2TanRadGeo(aQCurve(theFirst, theQualifier1),
                                               theSecond.Point,
                                               theRadius,
                                               1.e-7));
  }
  if (theFirst.IsGeneral)
  {
    return aCollect(Geom2dGcc_Circ2d2TanRadGeo(aQCurve(theFirst, theQualifier1),
                                               aQCurve(theSecond, theQualifier2),
                                               theRadius,
                                               1.e-7));
  }
  if (theFirst.Type == GeomAbs_Circle)
  {
    return aCollect(Geom2dGcc_Circ2d2TanRadGeo(GccEnt_QualifiedCirc(theFirst.Circle, theQualifier1),
                                               aQCurve(theSecond, theQualifier2),
                                               theRadius,
                                               1.e-7));
  }
  return aCollect(Geom2dGcc_Circ2d2TanRadGeo(GccEnt_QualifiedLin(theFirst.Line, theQualifier1),
                                             aQCurve(theSecond, theQualifier2),
                                             theRadius,
                                             1.e-7));
}

//! Qualifiers accepted by solver for an argument.
NCollection_DynamicArray<GccEnt_Position> qualifiersOf(const Argument& theArgument)
{
  NCollection_DynamicArray<GccEnt_Position> aQualifiers;
  if (theArgument.Type == GeomAbs_OtherCurve)
  {
    aQualifiers.Append(GccEnt_noqualifier);
    return aQualifiers;
  }
  aQualifiers.Append(GccEnt_unqualified);
  aQualifiers.Append(GccEnt_enclosed);
  aQualifiers.Append(GccEnt_outside);
  if (theArgument.IsGeneral || theArgument.Type == GeomAbs_Circle)
  {
    aQualifiers.Append(GccEnt_enclosing);
  }
  return aQualifiers;
}

//! Compares general and analytic solvers for all qualifiers and several radii.
void compare(const Argument& theFirst, const Argument& theSecond)
{
  for (const double aRadius : {2.0, 3.0, 4.0, 5.0, 8.0})
  {
    for (const GccEnt_Position aQualifier1 : qualifiersOf(theFirst))
    {
      for (const GccEnt_Position aQualifier2 : qualifiersOf(theSecond))
      {
        SCOPED_TRACE(testing::Message() << "radius " << aRadius << " qualifiers "
                                        << GccEnt::PositionToString(aQualifier1) << " "
                                        << GccEnt::PositionToString(aQualifier2));
        const NCollection_DynamicArray<Found> anExpected =
          reference(theFirst, aQualifier1, theSecond, aQualifier2, aRadius);
        const NCollection_DynamicArray<Found> aFound =
          solve(theFirst, aQualifier1, theSecond, aQualifier2, aRadius);
        EXPECT_EQ(aFound.Size(), anExpected.Size());
        for (const Found& aSolution : anExpected)
        {
          bool isFound = false;
          for (const Found& aCandidate : aFound)
          {
            if (aCandidate.Center.Distance(aSolution.Center) <= THE_TOLERANCE)
            {
              isFound = true;
              EXPECT_EQ(aCandidate.Position1, aSolution.Position1);
              EXPECT_EQ(aCandidate.Position2, aSolution.Position2);
            }
          }
          EXPECT_TRUE(isFound) << "missing centre " << aSolution.Center.X() << " "
                               << aSolution.Center.Y();
        }
      }
    }
  }
}

//! Returns a circle argument with given orientation.
Argument circleArgument(const gp_Pnt2d& theCenter,
                        const double    theRadius,
                        const bool      theIsDirect,
                        const bool      theIsGeneral)
{
  Argument anArgument;
  anArgument.Type      = GeomAbs_Circle;
  anArgument.Circle    = gp_Circ2d(gp_Ax2d(theCenter, gp_Dir2d(1.0, 0.0)), theRadius, theIsDirect);
  anArgument.IsGeneral = theIsGeneral;
  return anArgument;
}

Argument lineArgument(const gp_Pnt2d& theOrigin,
                      const gp_Dir2d& theDirection,
                      const bool      theIsGeneral)
{
  Argument anArgument;
  anArgument.Type      = GeomAbs_Line;
  anArgument.Line      = gp_Lin2d(theOrigin, theDirection);
  anArgument.IsGeneral = theIsGeneral;
  return anArgument;
}
} // namespace

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadGeoTest, CircleCurve_QualifiersSelectDocumentedSolutions)
{
  for (const bool isFirstDirect : {true, false})
  {
    const Argument aCircle = circleArgument(gp_Pnt2d(0.0, 0.0), 5.0, isFirstDirect, false);
    for (const bool isSecondDirect : {true, false})
    {
      const double aDirection = isSecondDirect ? 1.0 : -1.0;
      compare(aCircle, lineArgument(gp_Pnt2d(0.0, 1.3), gp_Dir2d(aDirection, 0.0), true));
      compare(aCircle, circleArgument(gp_Pnt2d(7.0, 1.0), 3.0, isSecondDirect, true));
    }
  }
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadGeoTest, LineCurve_QualifiersSelectDocumentedSolutions)
{
  for (const double aFirstDirection : {1.0, -1.0})
  {
    const Argument aLine = lineArgument(gp_Pnt2d(0.0, -0.7), gp_Dir2d(aFirstDirection, 0.0), false);
    for (const bool isDirect : {true, false})
    {
      compare(aLine, circleArgument(gp_Pnt2d(7.0, 1.0), 3.0, isDirect, true));
      compare(aLine, lineArgument(gp_Pnt2d(1.0, 0.0), gp_Dir2d(0.6, isDirect ? 0.8 : -0.8), true));
    }
  }
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadGeoTest, CurvePoint_QualifiersSelectDocumentedSolutions)
{
  Argument aPoint;
  aPoint.Point = gp_Pnt2d(6.0, 2.5);
  for (const bool isDirect : {true, false})
  {
    compare(circleArgument(gp_Pnt2d(0.0, 0.0), 5.0, isDirect, true), aPoint);
    compare(lineArgument(gp_Pnt2d(0.0, 1.3), gp_Dir2d(isDirect ? 1.0 : -1.0, 0.0), true), aPoint);
  }
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadGeoTest, CurveCurve_QualifiersSelectDocumentedSolutions)
{
  for (const bool isFirstDirect : {true, false})
  {
    const Argument aCircle = circleArgument(gp_Pnt2d(0.0, 0.0), 5.0, isFirstDirect, true);
    for (const bool isSecondDirect : {true, false})
    {
      const double aDirection = isSecondDirect ? 1.0 : -1.0;
      compare(aCircle, lineArgument(gp_Pnt2d(0.0, 1.3), gp_Dir2d(aDirection, 0.0), true));
      compare(aCircle, circleArgument(gp_Pnt2d(7.0, 1.0), 3.0, isSecondDirect, true));
    }
  }
}

//==================================================================================================

// Line touches argument circle and radii are equal, so only solution is argument itself.
TEST(Geom2dGcc_Circ2d2TanRadGeoTest, EqualRadius_SolutionIsTheArgumentCircle)
{
  const gp_Circ2d           aCircle(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 5.0);
  const Geom2dAdaptor_Curve aLine(new Geom2d_Line(gp_Pnt2d(0.0, 5.0), gp_Dir2d(1.0, 0.0)));

  for (const GccEnt_Position aQualifier : {GccEnt_enclosed, GccEnt_enclosing})
  {
    SCOPED_TRACE(GccEnt::PositionToString(aQualifier));
    const Geom2dGcc_Circ2d2TanRadGeo aSolver(GccEnt_QualifiedCirc(aCircle, aQualifier),
                                             Geom2dGcc_QCurve(aLine, GccEnt_unqualified),
                                             5.0,
                                             1.e-7);
    ASSERT_TRUE(aSolver.IsDone());
    ASSERT_EQ(aSolver.NbSolutions(), 1);
    EXPECT_NEAR(aSolver.ThisSolution(1).Location().Distance(aCircle.Location()), 0.0, 1.e-7);
    double   aParSolution = 0.0, aParArgument = 0.0;
    gp_Pnt2d aPoint;
    aSolver.Tangency1(1, aParSolution, aParArgument, aPoint);
    EXPECT_NEAR(aPoint.Distance(gp_Pnt2d(0.0, 5.0)), 0.0, 1.e-7);
  }
}

// Test BUC60897: Geom2dGcc_Circ2d2TanRad finds circles tangent to a line and
// a Bezier curve. Verifies that each tangency point lies at the circle radius
// from the circle center (within 1% relative tolerance).
TEST(Geom2dGcc_Circ2d2TanRadTest, BUC60897_TangentToLineAndBezier)
{
  // Create a Geom2d_Line from point (100, 0) going in the -X direction
  occ::handle<Geom2d_Line> aLine = new Geom2d_Line(gp_Pnt2d(100, 0), gp_Dir2d(gp_Dir2d::D::NX));

  // Create a Geom2d_BezierCurve from three control points
  NCollection_Array1<gp_Pnt2d> aPoints(1, 3);
  aPoints.SetValue(1, gp_Pnt2d(0, 0));
  aPoints.SetValue(2, gp_Pnt2d(50, 50));
  aPoints.SetValue(3, gp_Pnt2d(0, 100));
  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoints);

  // Build qualified curves (outside tangency)
  Geom2dAdaptor_Curve      aCLine(aLine);
  Geom2dAdaptor_Curve      aCCurve(aCurve);
  Geom2dGcc_QualifiedCurve aQualifCurve1(aCLine, GccEnt_outside);
  Geom2dGcc_QualifiedCurve aQualifCurve2(aCCurve, GccEnt_outside);

  // Find circles with radius 10 tangent to both curves
  const double            aRadius    = 10.0;
  const double            aTolerance = 1e-7;
  Geom2dGcc_Circ2d2TanRad aGccCirc2d(aQualifCurve1, aQualifCurve2, aRadius, aTolerance);

  ASSERT_TRUE(aGccCirc2d.IsDone()) << "Geom2dGcc_Circ2d2TanRad failed to compute";
  ASSERT_GT(aGccCirc2d.NbSolutions(), 0) << "No tangent circles found";

  // For each solution, verify tangency points are at the circle radius from its center
  const double aMaxDeltaPercent = 1.0; // 1% tolerance as used in the original Draw test
  for (int i = 1; i <= aGccCirc2d.NbSolutions(); i++)
  {
    const gp_Circ2d aCirc2d = aGccCirc2d.ThisSolution(i);
    const gp_Pnt2d  aCenter = aCirc2d.Location();
    const double    aR      = aCirc2d.Radius();

    double   aParSol1, aParArg1, aParSol2, aParArg2;
    gp_Pnt2d aPntSol1, aPntSol2;
    aGccCirc2d.Tangency1(i, aParSol1, aParArg1, aPntSol1);
    aGccCirc2d.Tangency2(i, aParSol2, aParArg2, aPntSol2);

    // Distance from tangency point 1 to circle center must equal radius within 1%
    const double aD1     = aPntSol1.Distance(aCenter);
    const double aDelta1 = std::abs(aD1 - aR) / aR * 100.0;
    EXPECT_LE(aDelta1, aMaxDeltaPercent)
      << "Solution " << i << ": tangency1 distance error " << aDelta1 << "% exceeds 1%";

    // Distance from tangency point 2 to circle center must equal radius within 1%
    const double aD2     = aPntSol2.Distance(aCenter);
    const double aDelta2 = std::abs(aD2 - aR) / aR * 100.0;
    EXPECT_LE(aDelta2, aMaxDeltaPercent)
      << "Solution " << i << ": tangency2 distance error " << aDelta2 << "% exceeds 1%";
  }
}

// Migrated from tests/lowalgos/2dgcc/buc60607_1.  Keep the two solution
// lengths produced by a point/line fixed-radius construction.
TEST(Geom2dGcc_Circ2d2TanRadTest, BUC60607_1_PointLineFixedRadius)
{
  const occ::handle<Geom2d_Line> aLine =
    new Geom2d_Line(gp_Pnt2d(0.0, 500.0), gp_Dir2d(2000.0, 500.0));
  Geom2dAdaptor_Curve      anAdaptor(aLine);
  Geom2dGcc_QualifiedCurve aQualifiedLine = Geom2dGcc::Unqualified(anAdaptor);

  Geom2dGcc_Circ2d2TanRad aSolver(aQualifiedLine,
                                  new Geom2d_CartesianPoint(gp_Pnt2d(1600.0, 300.0)),
                                  400.0,
                                  Precision::Confusion());
  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 2);

  for (int anIndex = 1; anIndex <= aSolver.NbSolutions(); ++anIndex)
  {
    EXPECT_NEAR(circleLength(aSolver.ThisSolution(anIndex)),
                2513.2741228718346,
                2513.2741228718346 * 1.e-8);
  }
}

// Migrated from tests/lowalgos/2dgcc/buc60607_2.  The DRAW case did not
// print a result, but the construction is a valid no-solution configuration.
TEST(Geom2dGcc_Circ2d2TanRadTest, BUC60607_2_PointLineFixedRadiusNoSolution)
{
  const occ::handle<Geom2d_Line> aLine =
    new Geom2d_Line(gp_Pnt2d(0.0, 500.0), gp_Dir2d(2000.0, 500.0));
  Geom2dAdaptor_Curve      anAdaptor(aLine);
  Geom2dGcc_QualifiedCurve aQualifiedLine = Geom2dGcc::Unqualified(anAdaptor);

  Geom2dGcc_Circ2d2TanRad aSolver(aQualifiedLine,
                                  new Geom2d_CartesianPoint(gp_Pnt2d(1600.0, 300.0)),
                                  200.0,
                                  Precision::Confusion());
  ASSERT_TRUE(aSolver.IsDone());
  EXPECT_EQ(aSolver.NbSolutions(), 0);
}

// Migrated from tests/lowalgos/2dgcc/buc60607_3.  Preserve the exact DRAW
// line definition (the last two values are its direction, not an endpoint).
TEST(Geom2dGcc_Circ2d2TanRadTest, BUC60607_3_PointLineFixedRadiusNoSolution)
{
  const occ::handle<Geom2d_Line> aLine =
    new Geom2d_Line(gp_Pnt2d(3000.0, 1700.0), gp_Dir2d(1000.0, 1550.0));
  Geom2dAdaptor_Curve      anAdaptor(aLine);
  Geom2dGcc_QualifiedCurve aQualifiedLine = Geom2dGcc::Unqualified(anAdaptor);

  Geom2dGcc_Circ2d2TanRad aSolver(aQualifiedLine,
                                  new Geom2d_CartesianPoint(gp_Pnt2d(1400.0, 1400.0)),
                                  300.0,
                                  Precision::Confusion());
  ASSERT_TRUE(aSolver.IsDone());
  EXPECT_EQ(aSolver.NbSolutions(), 0);
}

// Migrated from tests/lowalgos/2dgcc/buc60607_4.  This is the same geometry
// as BUC60607_3 with the smaller requested radius.
TEST(Geom2dGcc_Circ2d2TanRadTest, BUC60607_4_PointLineFixedRadiusNoSolution)
{
  const occ::handle<Geom2d_Line> aLine =
    new Geom2d_Line(gp_Pnt2d(3000.0, 1700.0), gp_Dir2d(1000.0, 1550.0));
  Geom2dAdaptor_Curve      anAdaptor(aLine);
  Geom2dGcc_QualifiedCurve aQualifiedLine = Geom2dGcc::Unqualified(anAdaptor);

  Geom2dGcc_Circ2d2TanRad aSolver(aQualifiedLine,
                                  new Geom2d_CartesianPoint(gp_Pnt2d(1400.0, 1400.0)),
                                  150.0,
                                  Precision::Confusion());
  ASSERT_TRUE(aSolver.IsDone());
  EXPECT_EQ(aSolver.NbSolutions(), 0);
}

// Migrated from tests/lowalgos/2dgcc/buc60941.  The DRAW regression is about
// the two-curve constructor not raising while processing a BSpline curve.
TEST(Geom2dGcc_Circ2d2TanRadTest, BUC60941_TwoCurveFixedRadiusDoesNotThrow)
{
  const occ::handle<Geom2d_Circle> aCircle = new Geom2d_Circle(
    gp_Circ2d(gp_Ax2d(gp_Pnt2d(1.79356127430613, -11.9148900515605), gp_Dir2d(1.0, 0.0)),
              12.0491272292007));

  NCollection_Array1<gp_Pnt2d> aPoles(1, 6);
  aPoles(1) = gp_Pnt2d(0.0, 0.0);
  aPoles(2) = gp_Pnt2d(-2.14533906935467, 4.92056269221697);
  aPoles(3) = gp_Pnt2d(-0.537398638327716, 10.0937503357781);
  aPoles(4) = gp_Pnt2d(10.3564232507092, 8.73929826869582);
  aPoles(5) = gp_Pnt2d(16.6366922939454, 3.11858911810943);
  aPoles(6) = gp_Pnt2d(16.39, -0.262);

  NCollection_Array1<double> aKnots(1, 4);
  aKnots(1) = 0.0;
  aKnots(2) = 8.6971225126475;
  aKnots(3) = 16.903955884905;
  aKnots(4) = 28.0087167558108;

  NCollection_Array1<int> aMultiplicities(1, 4);
  aMultiplicities(1) = 4;
  aMultiplicities(2) = 1;
  aMultiplicities(3) = 1;
  aMultiplicities(4) = 4;

  NCollection_Array1<double> aWeights(1, 6);
  for (int anIndex = aWeights.Lower(); anIndex <= aWeights.Upper(); ++anIndex)
  {
    aWeights(anIndex) = 1.0;
  }
  const occ::handle<Geom2d_BSplineCurve> aBSpline =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMultiplicities, 3);

  Geom2dAdaptor_Curve      anAdaptor1(aCircle);
  Geom2dAdaptor_Curve      anAdaptor2(aBSpline);
  Geom2dGcc_QualifiedCurve aQualifiedCircle  = Geom2dGcc::Unqualified(anAdaptor1);
  Geom2dGcc_QualifiedCurve aQualifiedBSpline = Geom2dGcc::Unqualified(anAdaptor2);

  bool anIsDone     = false;
  int  aNbSolutions = -1;
  EXPECT_NO_THROW({
    Geom2dGcc_Circ2d2TanRad aSolver(aQualifiedCircle,
                                    aQualifiedBSpline,
                                    2.0,
                                    Precision::Confusion());
    anIsDone = aSolver.IsDone();
    if (anIsDone)
    {
      aNbSolutions = aSolver.NbSolutions();
    }
  });
  EXPECT_TRUE(anIsDone);
  EXPECT_GE(aNbSolutions, 0);
}

// Migrated from tests/lowalgos/2dgcc/bug29694.  This keeps the center and
// radius checks from the DRAW script while using the algorithm API directly.
TEST(Geom2dGcc_Circ2d2TanRadTest, Bug29694_CurvePointCenter)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles(1) = gp_Pnt2d(-10.0, -5.0);
  aPoles(2) = gp_Pnt2d(10.0, -5.0);

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMultiplicities(1, 2);
  aMultiplicities(1) = 2;
  aMultiplicities(2) = 2;
  const occ::handle<Geom2d_BSplineCurve> aSegment =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMultiplicities, 1);

  Geom2dAdaptor_Curve      anAdaptor(aSegment);
  Geom2dGcc_QualifiedCurve aQualifiedSegment = Geom2dGcc::Unqualified(anAdaptor);
  Geom2dGcc_Circ2dTanCen   aSolver(aQualifiedSegment,
                                 new Geom2d_CartesianPoint(gp_Pnt2d(1.0, 1.0)),
                                 Precision::Confusion());

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 1);
  const gp_Circ2d aSolution = aSolver.ThisSolution(1);
  EXPECT_NEAR(aSolution.Location().X(), 1.0, 1.e-7);
  EXPECT_NEAR(aSolution.Location().Y(), 1.0, 1.e-7);
  EXPECT_NEAR(aSolution.Radius(), 6.0, 1.e-7);
}

//==================================================================================================

// A solution which coincides with a circle argument has no tangency point with it.
TEST(Geom2dGcc_Circ2d2TanRadTest, SolutionEqualToArgument_IsMarkedAsSame)
{
  const occ::handle<Geom2d_Circle> aLarge =
    new Geom2d_Circle(gp_Circ2d(gp_Ax2d(gp_Pnt2d(-3.0, 0.0), gp_Dir2d(1.0, 0.0)), 4.0));
  const occ::handle<Geom2d_Circle> aSmall =
    new Geom2d_Circle(gp_Circ2d(gp_Ax2d(gp_Pnt2d(-3.0, -3.0), gp_Dir2d(1.0, 0.0)), 1.0));
  const Geom2dAdaptor_Curve     aFirst(aLarge);
  const Geom2dAdaptor_Curve     aSecond(aSmall);
  const Geom2dGcc_Circ2d2TanRad aSolver(Geom2dGcc::Unqualified(aFirst),
                                        Geom2dGcc::Enclosing(aSecond),
                                        1.0,
                                        1.e-7);
  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 1);
  EXPECT_TRUE(aSolver.IsTheSame2(1));
  EXPECT_FALSE(aSolver.IsTheSame1(1));
  EXPECT_NEAR(aSolver.ThisSolution(1).Location().Distance(aSmall->Circ2d().Location()), 0.0, 1.e-7);
}

//==================================================================================================

// Number of solutions does not depend on size of geometry.
TEST(Geom2dGcc_Circ2d2TanRadTest, UnboundedConic_LargeSize_HasAllSolutions)
{
  const gp_Ax2d anAxis(gp::Origin2d(), gp::DX2d());
  for (const double aSize : {1.0, 1.0e5, 1.0e6, 1.0e7})
  {
    SCOPED_TRACE(aSize);
    const double                   aRadius = 0.3 * aSize;
    const occ::handle<Geom2d_Line> aLine =
      new Geom2d_Line(gp_Pnt2d(3.0 * aSize, 0.0), gp_Dir2d(0.2, 1.0));
    const occ::handle<Geom2d_Circle> aCircle =
      new Geom2d_Circle(gp_Ax2d(gp_Pnt2d(3.0 * aSize, 1.5 * aSize), gp::DX2d()), 1.5 * aSize);
    const occ::handle<Geom2d_CartesianPoint> aPoint =
      new Geom2d_CartesianPoint(2.5 * aSize, 2.1 * aSize);
    for (const occ::handle<Geom2d_Curve>& aConic :
         {occ::handle<Geom2d_Curve>(new Geom2d_Parabola(anAxis, 0.5 * aSize)),
          occ::handle<Geom2d_Curve>(new Geom2d_Hyperbola(anAxis, aSize, 0.7 * aSize))})
    {
      SCOPED_TRACE(aConic->DynamicType()->Name());
      const Geom2dGcc_QualifiedCurve aConicArgument =
        Geom2dGcc::Unqualified(Geom2dAdaptor_Curve(aConic));
      const auto checkTangency = [&](const Geom2dGcc_Circ2d2TanRad& theSolver) {
        for (int i = 1; i <= theSolver.NbSolutions(); ++i)
        {
          double   aParameter = 0.0, aConicParameter = 0.0;
          gp_Pnt2d aTangency;
          theSolver.Tangency1(i, aParameter, aConicParameter, aTangency);
          EXPECT_NEAR(aTangency.Distance(theSolver.ThisSolution(i).Location()) / aSize,
                      theSolver.ThisSolution(i).Radius() / aSize,
                      1.0e-7);
          EXPECT_NEAR(aTangency.Distance(aConic->EvalD0(aConicParameter)) / aSize, 0.0, 1.0e-7);
        }
      };

      const Geom2dGcc_Circ2d2TanRad aLineSolver(aConicArgument,
                                                Geom2dGcc::Unqualified(Geom2dAdaptor_Curve(aLine)),
                                                aRadius,
                                                Precision::Confusion());
      ASSERT_TRUE(aLineSolver.IsDone());
      EXPECT_EQ(aLineSolver.NbSolutions(), 8);
      checkTangency(aLineSolver);

      const Geom2dGcc_Circ2d2TanRad aCircleSolver(
        aConicArgument,
        Geom2dGcc::Unqualified(Geom2dAdaptor_Curve(aCircle)),
        aRadius,
        Precision::Confusion());
      ASSERT_TRUE(aCircleSolver.IsDone());
      EXPECT_EQ(aCircleSolver.NbSolutions(), 8);
      checkTangency(aCircleSolver);

      const Geom2dGcc_Circ2d2TanRad aPointSolver(aConicArgument,
                                                 aPoint,
                                                 0.6 * aSize,
                                                 Precision::Confusion());
      ASSERT_TRUE(aPointSolver.IsDone());
      EXPECT_EQ(aPointSolver.NbSolutions(), 2);
      checkTangency(aPointSolver);
    }
  }
}

//==================================================================================================

// Radius is half of gap between curves, so their offsets touch each other.
TEST(Geom2dGcc_Circ2d2TanRadTest, OffsetsInContact_TangencyParametersAreExact)
{
  for (const double aSize : {1.0, 100.0})
  {
    for (int anIndex = 0; anIndex < 60; ++anIndex)
    {
      SCOPED_TRACE(testing::Message() << "size " << aSize << " case " << anIndex);
      const double                    anAngle  = 0.37 * anIndex;
      const double                    aRadius1 = aSize * (1.0 + 0.01 * anIndex);
      const double                    aRadius2 = aSize * (1.7 - 0.02 * anIndex);
      const double                    aRadius  = 0.4 * aSize;
      const gp_Dir2d                  aToSecond(std::cos(anAngle), std::sin(anAngle));
      const gp_Pnt2d                  aCenter1(0.3 * aSize, -0.2 * aSize);
      const gp_Pnt2d                  aCenter2(aCenter1.XY()
                              + aToSecond.XY() * (aRadius1 + aRadius2 + 2.0 * aRadius));
      const occ::handle<Geom2d_Curve> aCurves[2] = {
        Geom2dConvert::CurveToBSplineCurve(new Geom2d_Circle(
          gp_Ax2d(aCenter1, gp_Dir2d(std::cos(1.1 * anIndex), std::sin(1.1 * anIndex))),
          aRadius1)),
        Geom2dConvert::CurveToBSplineCurve(new Geom2d_Circle(
          gp_Ax2d(aCenter2, gp_Dir2d(std::cos(0.7 * anIndex), std::sin(0.7 * anIndex))),
          aRadius2))};

      Geom2dGcc_Circ2d2TanRad aSolver(
        Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aCurves[0]), GccEnt_outside),
        Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aCurves[1]), GccEnt_outside),
        aRadius,
        Precision::Confusion());
      ASSERT_TRUE(aSolver.IsDone());
      // Circle on line of centres, between two arguments.
      const gp_Pnt2d anExpected(aCenter1.XY() + aToSecond.XY() * (aRadius1 + aRadius));
      double         aNearest = Precision::Infinite();
      for (int aSolution = 1; aSolution <= aSolver.NbSolutions(); ++aSolution)
      {
        const gp_Pnt2d aCenter = aSolver.ThisSolution(aSolution).Location();
        aNearest               = std::min(aNearest, aCenter.Distance(anExpected));
        for (int aCurve = 0; aCurve < 2; ++aCurve)
        {
          double   aParSol = 0.0, aParArg = 0.0;
          gp_Pnt2d aTangency;
          if (aCurve == 0)
          {
            aSolver.Tangency1(aSolution, aParSol, aParArg, aTangency);
          }
          else
          {
            aSolver.Tangency2(aSolution, aParSol, aParArg, aTangency);
          }
          // Segment from centre to contact point is normal to curve.
          const auto [aPoint, aTangent] = aCurves[aCurve]->EvalD1(aParArg);
          EXPECT_NEAR(gp_Vec2d(aCenter, aPoint).Normalized() * aTangent.Normalized(), 0.0, 1.0e-6);
        }
      }
      // Offsets are tangent, so error of centre is near square root of tolerance.
      EXPECT_LE(aNearest, std::sqrt(Precision::Confusion() * aSize));
    }
  }
}

//==================================================================================================

// Only a short part of long conic is near other argument.
TEST(Geom2dGcc_Circ2d2TanRadTest, LongConicArgument_FindsCircleNextToOtherArgument)
{
  const double                       aRadius = 2.0;
  const occ::handle<Geom2d_Parabola> aParabola =
    new Geom2d_Parabola(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 0.5);
  const occ::handle<Geom2d_Hyperbola> aHyperbola =
    new Geom2d_Hyperbola(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 3.0, 2.0);
  for (const Geom2dAdaptor_Curve& aConic : {Geom2dAdaptor_Curve(aParabola, -1000.0, 1000.0),
                                            Geom2dAdaptor_Curve(aHyperbola, -12.0, 12.0)})
  {
    const bool isParabola = aConic.GetType() == GeomAbs_Parabola;
    for (const double aContact : {-7.0, -4.0, 3.0, 6.0, 11.0})
    {
      for (const double aSide : {-1.0, 1.0})
      {
        const double aParam           = isParabola ? aContact : 0.2 * aContact;
        const auto [aPoint, aTangent] = aConic.EvalD1(aParam);
        const gp_Dir2d aNormal(-aSide * aTangent.Y(), aSide * aTangent.X());
        const gp_Pnt2d aCenter  = aPoint.Translated(gp_Vec2d(aNormal) * aRadius);
        const gp_Dir2d aToOther = aNormal.Rotated(M_PI - 2.2);
        SCOPED_TRACE(testing::Message()
                     << (isParabola ? "parabola " : "hyperbola ") << aParam << " side " << aSide);

        const auto aPointAt = [&](const double theDistance) {
          return aCenter.Translated(gp_Vec2d(aToOther) * theDistance);
        };
        const auto anIsFound = [&](const Geom2dGcc_Circ2d2TanRad& theSolver) {
          for (int i = 1; theSolver.IsDone() && i <= theSolver.NbSolutions(); ++i)
          {
            if (theSolver.ThisSolution(i).Location().Distance(aCenter) < 1.0e-6)
            {
              return true;
            }
          }
          return false;
        };
        const Geom2dGcc_QualifiedCurve aFirst    = Geom2dGcc::Unqualified(aConic);
        const Geom2dGcc_QualifiedCurve anEllipse = Geom2dGcc::Unqualified(Geom2dAdaptor_Curve(
          new Geom2d_Ellipse(gp_Ax2d(aPointAt(aRadius + 1.5), aToOther), 1.5, 0.8)));
        const Geom2dGcc_QualifiedCurve aCircle   = Geom2dGcc::Unqualified(
          Geom2dAdaptor_Curve(new Geom2d_Circle(gp_Ax2d(aPointAt(aRadius + 1.0), aToOther), 1.0)));
        EXPECT_TRUE(anIsFound(Geom2dGcc_Circ2d2TanRad(aFirst, anEllipse, aRadius, 1.0e-7)))
          << "ellipse";
        EXPECT_TRUE(anIsFound(Geom2dGcc_Circ2d2TanRad(anEllipse, aFirst, aRadius, 1.0e-7)))
          << "ellipse first";
        EXPECT_TRUE(anIsFound(Geom2dGcc_Circ2d2TanRad(aFirst, aCircle, aRadius, 1.0e-7)))
          << "circle";
        EXPECT_TRUE(anIsFound(Geom2dGcc_Circ2d2TanRad(aFirst,
                                                      new Geom2d_CartesianPoint(aPointAt(aRadius)),
                                                      aRadius,
                                                      1.0e-7)))
          << "point";
      }
    }
  }
}

//==================================================================================================

// Conic opens away from other argument.
TEST(Geom2dGcc_Circ2d2TanRadTest, ConicOutOfReach_HasNoSolution)
{
  const gp_Ax2d             anAxis(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
  const Geom2dAdaptor_Curve anEllipse(
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(-20.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0, 1.0));
  for (const Geom2dAdaptor_Curve& aConic :
       {Geom2dAdaptor_Curve(new Geom2d_Parabola(anAxis, 0.5), -1000.0, 1000.0),
        Geom2dAdaptor_Curve(new Geom2d_Hyperbola(anAxis, 3.0, 2.0), -12.0, 12.0)})
  {
    const Geom2dGcc_Circ2d2TanRad aSolver(Geom2dGcc::Unqualified(aConic),
                                          Geom2dGcc::Unqualified(anEllipse),
                                          2.0,
                                          1.0e-7);
    ASSERT_TRUE(aSolver.IsDone());
    EXPECT_EQ(aSolver.NbSolutions(), 0);
  }
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadTest, TouchingOffsetsOfLargeEllipses_GiveOneSolution)
{
  const double                      aR = 10.0;
  const occ::handle<Geom2d_Ellipse> aFirst =
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0 * aR, aR);
  const occ::handle<Geom2d_Ellipse> aSecond =
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(4.2 * aR, 0.0), gp_Dir2d(1.0, 0.0)), 2.0 * aR, aR);
  const Geom2dGcc_Circ2d2TanRad aCircles(
    Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aFirst), GccEnt_outside),
    Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aSecond), GccEnt_outside),
    0.1 * aR,
    1.0e-7);
  ASSERT_TRUE(aCircles.IsDone());
  ASSERT_EQ(aCircles.NbSolutions(), 1);
  EXPECT_LE(aCircles.ThisSolution(1).Location().Distance(gp_Pnt2d(2.1 * aR, 0.0)), 1.0e-5);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadTest, TouchingOffsetsAtTheSeam_GiveOneSolutionAtTheContact)
{
  const occ::handle<Geom2d_Ellipse> aFirst =
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0, 1.0);
  const occ::handle<Geom2d_Ellipse> aSecond =
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(4.2, 0.0), gp_Dir2d(1.0, 0.0)), 2.0, 1.0);
  const Geom2dGcc_Circ2d2TanRad aCircles(
    Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aFirst), GccEnt_outside),
    Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aSecond), GccEnt_outside),
    0.1,
    1.0e-7);
  ASSERT_TRUE(aCircles.IsDone());
  ASSERT_EQ(aCircles.NbSolutions(), 1);
  EXPECT_LE(aCircles.ThisSolution(1).Location().Distance(gp_Pnt2d(2.1, 0.0)), 1.0e-6);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadTest, NearlyTouchingOffsets_GiveEachCircleOnce)
{
  const occ::handle<Geom2d_Ellipse> aFirst =
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 2.0, 1.0);
  const occ::handle<Geom2d_Ellipse> aSecond =
    new Geom2d_Ellipse(gp_Ax2d(gp_Pnt2d(4.2 - 1.0e-9, 0.0), gp_Dir2d(1.0, 0.0)), 2.0, 1.0);
  const Geom2dGcc_Circ2d2TanRad aCircles(
    Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aFirst), GccEnt_outside),
    Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aSecond), GccEnt_outside),
    0.1,
    1.0e-7);
  ASSERT_TRUE(aCircles.IsDone());
  // Offsets overlap by 1e-9 and cross at two points above and below axis.
  ASSERT_EQ(aCircles.NbSolutions(), 2);
  EXPECT_LT(aCircles.ThisSolution(1).Location().Y() * aCircles.ThisSolution(2).Location().Y(), 0.0);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadTest, InclinedParabolas_KnownCircleIsFound)
{
  const gp_Pnt2d aCenter(0.0, 0.0);
  const double   aRadius = 1.0;
  // Each parabola is moved until its left side touches circle at given parameter.
  const auto makeParabola =
    [&](const double theAngle, const double theFocal, const double theParameter) {
      const occ::handle<Geom2d_Parabola> aCurve = new Geom2d_Parabola(
        gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(std::cos(theAngle), std::sin(theAngle))),
        theFocal);
      const auto [aPoint, aD1] = aCurve->EvalD1(theParameter);
      const gp_Vec2d aNormal   = gp_Vec2d(-aD1.Y(), aD1.X()).Normalized();
      aCurve->Translate(aPoint, aCenter.Translated(aNormal * -aRadius));
      return Geom2dAdaptor_Curve(aCurve, -1000.0, 1000.0);
    };
  const Geom2dAdaptor_Curve     aFirst  = makeParabola(2.1, 3.8, -14.0);
  const Geom2dAdaptor_Curve     aSecond = makeParabola(-1.7, 1.2, -9.0);
  const Geom2dGcc_Circ2d2TanRad aSolver(Geom2dGcc::Unqualified(aFirst),
                                        Geom2dGcc::Unqualified(aSecond),
                                        aRadius,
                                        1.0e-7);
  ASSERT_TRUE(aSolver.IsDone());
  bool isFound = false;
  for (int i = 1; i <= aSolver.NbSolutions(); i++)
  {
    isFound = isFound || aSolver.ThisSolution(i).Location().Distance(aCenter) < 1.0e-6;
  }
  EXPECT_TRUE(isFound);
}


//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanRadTest, CurvedSupportsRetainIndependentQualifiers)
{
  NCollection_Array1<gp_Pnt2d> aPoles(3);
  aPoles.ChangeAt(0) = gp_Pnt2d(-10, 1);
  aPoles.ChangeAt(1) = gp_Pnt2d(0, -1);
  aPoles.ChangeAt(2) = gp_Pnt2d(10, 1);
  const Geom2dAdaptor_Curve aFirst(new Geom2d_BezierCurve(aPoles));
  aPoles.ChangeAt(0) = gp_Pnt2d(1, -10);
  aPoles.ChangeAt(1) = gp_Pnt2d(-1, 0);
  aPoles.ChangeAt(2) = gp_Pnt2d(1, 10);
  const Geom2dAdaptor_Curve aSecond(new Geom2d_BezierCurve(aPoles));
  for (const GccEnt_Position aFirstQualifier : {GccEnt_enclosed, GccEnt_outside})
  {
    for (const GccEnt_Position aSecondQualifier : {GccEnt_enclosed, GccEnt_outside})
    {
      SCOPED_TRACE(aFirstQualifier);
      SCOPED_TRACE(aSecondQualifier);
      const Geom2dGcc_Circ2d2TanRad aSolver(Geom2dGcc_QualifiedCurve(aFirst, aFirstQualifier),
                                            Geom2dGcc_QualifiedCurve(aSecond, aSecondQualifier),
                                            1,
                                            1.e-7);
      ASSERT_TRUE(aSolver.IsDone());
      ASSERT_GT(aSolver.NbSolutions(), 0);
      for (int i = 1; i <= aSolver.NbSolutions(); ++i)
      {
        GccEnt_Position aQ1, aQ2;
        aSolver.WhichQualifier(i, aQ1, aQ2);
        EXPECT_EQ(aQ1, aFirstQualifier);
        EXPECT_EQ(aQ2, aSecondQualifier);
        const gp_Circ2d aCircle = aSolver.ThisSolution(i);
        double          aCircleU, aU, aCircleV, aV;
        gp_Pnt2d        aP1, aP2;
        aSolver.Tangency1(i, aCircleU, aU, aP1);
        aSolver.Tangency2(i, aCircleV, aV, aP2);
        EXPECT_LT(aP1.Distance(aFirst.EvalD0(aU)), 1.e-7);
        EXPECT_LT(aP2.Distance(aSecond.EvalD0(aV)), 1.e-7);
        EXPECT_NEAR(aP1.Distance(aCircle.Location()), 1, 1.e-7);
        EXPECT_NEAR(aP2.Distance(aCircle.Location()), 1, 1.e-7);
      }
    }
  }
}
