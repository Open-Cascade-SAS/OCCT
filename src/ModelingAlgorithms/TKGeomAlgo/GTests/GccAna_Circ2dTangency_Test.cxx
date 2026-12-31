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

#include <ElCLib.hxx>
#include <GccAna_Circ2d2TanOn.hxx>
#include <Geom2dGcc_QCurve.hxx>
#include <Geom2dGcc_Circ2d2TanRadGeo.hxx>
#include <Geom2dGcc_Circ2d2TanOnGeo.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_Circle.hxx>
#include <GccAna_Circ2d3Tan.hxx>
#include <GccEnt.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <GccEnt_QualifiedLin.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Lin2d.hxx>
#include <NCollection_DynamicArray.hxx>

#include "GccTest_Argument.pxx"

#include <gtest/gtest.h>

#include <cmath>

// Every solution is checked for tangency and compared with an independent numerical search.

namespace
{
using namespace GccTest;

int nbBranches(const Argument& theElement)
{
  return theElement.Type == GeomAbs_Circle ? 3 : theElement.Type == GeomAbs_Line ? 2 : 1;
}

//! Radius of circle at thePoint which touches element in given way; negative if there is none.
double radiusOf(const Argument& theElement, const int theBranch, const gp_Pnt2d& thePoint)
{
  if (theElement.Type == GeomAbs_OtherCurve)
  {
    return thePoint.Distance(theElement.Point);
  }
  if (theElement.Type == GeomAbs_Line)
  {
    const gp_XY  aDelta = thePoint.XY() - theElement.Line.Location().XY();
    const double aSide  = theElement.Line.Direction().XY().Crossed(aDelta);
    return theBranch == 0 ? aSide : -aSide;
  }
  const double aDistance = thePoint.Distance(theElement.Circle.Location());
  const double aRadius   = theElement.Circle.Radius();
  return theBranch == 0   ? aRadius - aDistance
         : theBranch == 1 ? aDistance - aRadius
                          : aDistance + aRadius;
}

bool isTangent(const gp_Circ2d& theSolution, const Argument& theElement)
{
  for (int aBranch = 0; aBranch < nbBranches(theElement); ++aBranch)
  {
    if (std::abs(radiusOf(theElement, aBranch, theSolution.Location()) - theSolution.Radius())
        <= THE_TOLERANCE)
    {
      return true;
    }
  }
  return false;
}

void addUnique(NCollection_DynamicArray<gp_Circ2d>& theCircles, const gp_Circ2d& theCircle)
{
  for (const gp_Circ2d& aCircle : theCircles)
  {
    if (aCircle.Location().Distance(theCircle.Location()) <= 1.e-4
        && std::abs(aCircle.Radius() - theCircle.Radius()) <= 1.e-4)
    {
      return;
    }
  }
  theCircles.Append(theCircle);
}

//! Circles tangent to two elements with centre on curve, by bisection of sign changes.
template <class Curve>
NCollection_DynamicArray<gp_Circ2d> search(const Argument& theFirst,
                                           const Argument& theSecond,
                                           const Curve&    theOn,
                                           const double    theStart,
                                           const double    theEnd)
{
  constexpr int                       THE_NB_STEPS = 4000;
  NCollection_DynamicArray<gp_Circ2d> aCircles;
  const double                        aStep = (theEnd - theStart) / THE_NB_STEPS;
  for (int i = 0; i < nbBranches(theFirst); ++i)
  {
    for (int j = 0; j < nbBranches(theSecond); ++j)
    {
      const auto aDifference = [&](const double theParameter) {
        const gp_Pnt2d aPoint = ElCLib::Value(theParameter, theOn);
        return radiusOf(theFirst, i, aPoint) - radiusOf(theSecond, j, aPoint);
      };
      for (int aSample = 0; aSample < THE_NB_STEPS; ++aSample)
      {
        double aLow  = theStart + (aSample + 0.5) * aStep;
        double aHigh = aLow + aStep;
        if (aDifference(aLow) * aDifference(aHigh) > 0.0)
        {
          continue;
        }
        for (int anIteration = 0; anIteration < 60; ++anIteration)
        {
          const double aMiddle                                             = 0.5 * (aLow + aHigh);
          (aDifference(aLow) * aDifference(aMiddle) <= 0.0 ? aHigh : aLow) = aMiddle;
        }
        const gp_Pnt2d aCentre = ElCLib::Value(aLow, theOn);
        const double   aRadius = radiusOf(theFirst, i, aCentre);
        if (aRadius > THE_TOLERANCE
            && std::abs(aRadius - radiusOf(theSecond, j, aCentre)) <= THE_TOLERANCE)
        {
          addUnique(aCircles, gp_Circ2d(gp_Ax2d(aCentre, gp_Dir2d(1.0, 0.0)), aRadius));
        }
      }
    }
  }
  return aCircles;
}

template <class Solver>
void checkTangency(const Solver&    theSolver,
                   const int        theIndex,
                   const int        theArgument,
                   const Argument&  theElement,
                   const gp_Circ2d& theSolution)
{
  double   aParSolution = 0.0, aParArgument = 0.0;
  gp_Pnt2d aPoint;
  if (theArgument == 1)
  {
    theSolver.Tangency1(theIndex, aParSolution, aParArgument, aPoint);
  }
  else
  {
    theSolver.Tangency2(theIndex, aParSolution, aParArgument, aPoint);
  }
  EXPECT_NEAR(ElCLib::Value(aParSolution, theSolution).Distance(aPoint), 0.0, THE_TOLERANCE);
  switch (theElement.Type)
  {
    case GeomAbs_Circle:
      EXPECT_NEAR(ElCLib::Value(aParArgument, theElement.Circle).Distance(aPoint),
                  0.0,
                  THE_TOLERANCE);
      break;
    case GeomAbs_Line:
      EXPECT_NEAR(ElCLib::Value(aParArgument, theElement.Line).Distance(aPoint),
                  0.0,
                  THE_TOLERANCE);
      break;
    default:
      EXPECT_NEAR(theElement.Point.Distance(aPoint), 0.0, THE_TOLERANCE);
      break;
  }
}

//! Checks all solutions against arguments and circles found by independent search.
template <class Solver>
void checkSolutions(const Solver&                              theSolver,
                    const Argument&                            theFirst,
                    const Argument&                            theSecond,
                    const NCollection_DynamicArray<gp_Circ2d>& theExpected)
{
  ASSERT_TRUE(theSolver.IsDone());
  NCollection_DynamicArray<gp_Circ2d> aFound;
  for (int i = 1; i <= theSolver.NbSolutions(); ++i)
  {
    SCOPED_TRACE(i);
    const gp_Circ2d aSolution = theSolver.ThisSolution(i);
    EXPECT_TRUE(isTangent(aSolution, theFirst));
    EXPECT_TRUE(isTangent(aSolution, theSecond));
    checkTangency(theSolver, i, 1, theFirst, aSolution);
    checkTangency(theSolver, i, 2, theSecond, aSolution);
    const size_t aNbFound = aFound.Size();
    addUnique(aFound, aSolution);
    EXPECT_GT(aFound.Size(), aNbFound) << "duplicated solution";
  }
  EXPECT_EQ(aFound.Size(), theExpected.Size());
  for (const gp_Circ2d& aCircle : theExpected)
  {
    NCollection_DynamicArray<gp_Circ2d> aCopy = aFound;
    addUnique(aCopy, aCircle);
    EXPECT_EQ(aCopy.Size(), aFound.Size())
      << "missing centre " << aCircle.Location().X() << " " << aCircle.Location().Y() << " radius "
      << aCircle.Radius();
  }
}

template <class Solver>
void checkCenters(const Solver& theSolver, const Argument& theOnElement)
{
  for (int i = 1; theSolver.IsDone() && i <= theSolver.NbSolutions(); ++i)
  {
    double   aParameter = 0.0;
    gp_Pnt2d aCentre;
    theSolver.CenterOn3(i, aParameter, aCentre);
    EXPECT_NEAR(aCentre.Distance(theSolver.ThisSolution(i).Location()), 0.0, THE_TOLERANCE);
    const gp_Pnt2d aPoint = theOnElement.Type == GeomAbs_Line
                              ? ElCLib::Value(aParameter, theOnElement.Line)
                              : ElCLib::Value(aParameter, theOnElement.Circle);
    EXPECT_NEAR(aPoint.Distance(aCentre), 0.0, THE_TOLERANCE);
  }
}

//! Analytic solver, or solver for a general curve of centres.
enum class SolverKind
{
  Analytic,
  General
};

//! Builds solver for two unqualified elements and a curve of centres and checks it.
template <class First, class Second, class Curve>
void check(const SolverKind           theKind,
           const First&               theFirstArgument,
           const Second&              theSecondArgument,
           const Argument&            theFirst,
           const Argument&            theSecond,
           const Argument&            theOnElement,
           const Curve&               theOn,
           const Geom2dAdaptor_Curve& theAdaptor,
           const double               theStart,
           const double               theEnd)
{
  const NCollection_DynamicArray<gp_Circ2d> anExpected =
    search(theFirst, theSecond, theOn, theStart, theEnd);
  if (theKind == SolverKind::Analytic)
  {
    const GccAna_Circ2d2TanOn aSolver(theFirstArgument, theSecondArgument, theOn, 1.e-7);
    checkSolutions(aSolver, theFirst, theSecond, anExpected);
    checkCenters(aSolver, theOnElement);
  }
  else
  {
    const Geom2dGcc_Circ2d2TanOnGeo aSolver(theFirstArgument, theSecondArgument, theAdaptor, 1.e-7);
    checkSolutions(aSolver, theFirst, theSecond, anExpected);
    checkCenters(aSolver, theOnElement);
  }
}

template <class Curve>
void checkOn(const SolverKind           theKind,
             const Argument&            theFirst,
             const Argument&            theSecond,
             const Argument&            theOnElement,
             const Curve&               theOn,
             const Geom2dAdaptor_Curve& theAdaptor,
             const double               theStart,
             const double               theEnd)
{
  const auto aCheck = [&](const auto& theFirstArgument, const auto& theSecondArgument) {
    check(theKind,
          theFirstArgument,
          theSecondArgument,
          theFirst,
          theSecond,
          theOnElement,
          theOn,
          theAdaptor,
          theStart,
          theEnd);
  };
  if (theFirst.Type == GeomAbs_Circle && theSecond.Type == GeomAbs_Circle)
  {
    aCheck(GccEnt::Unqualified(theFirst.Circle), GccEnt::Unqualified(theSecond.Circle));
  }
  else if (theFirst.Type == GeomAbs_Circle && theSecond.Type == GeomAbs_Line)
  {
    aCheck(GccEnt::Unqualified(theFirst.Circle), GccEnt::Unqualified(theSecond.Line));
  }
  else if (theFirst.Type == GeomAbs_Line && theSecond.Type == GeomAbs_Line)
  {
    aCheck(GccEnt::Unqualified(theFirst.Line), GccEnt::Unqualified(theSecond.Line));
  }
  else if (theFirst.Type == GeomAbs_Circle)
  {
    aCheck(GccEnt::Unqualified(theFirst.Circle), theSecond.Point);
  }
  else if (theFirst.Type == GeomAbs_Line)
  {
    aCheck(GccEnt::Unqualified(theFirst.Line), theSecond.Point);
  }
  else
  {
    aCheck(theFirst.Point, theSecond.Point);
  }
}

void onLine(const Argument&  theFirst,
            const Argument&  theSecond,
            const Argument&  theOn,
            const SolverKind theKind = SolverKind::Analytic)
{
  const Geom2dAdaptor_Curve anAdaptor(new Geom2d_Line(theOn.Line));
  checkOn(theKind, theFirst, theSecond, theOn, theOn.Line, anAdaptor, -60.0, 60.0);
}

void onCircle(const Argument&  theFirst,
              const Argument&  theSecond,
              const Argument&  theOn,
              const SolverKind theKind = SolverKind::Analytic)
{
  const Geom2dAdaptor_Curve anAdaptor(new Geom2d_Circle(theOn.Circle));
  checkOn(theKind, theFirst, theSecond, theOn, theOn.Circle, anAdaptor, 0.0, 2.0 * M_PI);
}
} // namespace

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, CircleCircleOnLine_EverySolutionOnce)
{
  onLine(Circle(-1, 0, 2), Circle(-2, 1, 3), Line(-3, 2, 0, -1));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, EnclosedCircleLineOnLine_EverySolutionOnce)
{
  onLine(Circle(-4, 0, 2), Line(3, 4, 0, 1), Line(-3, 0, 0, -1));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, CircleLineOnLine_EverySolutionOnce)
{
  onLine(Circle(4, 0, 2), Line(0, 4, 1, 0), Line(2, -3, 1, 0));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, LineLineOnLine_EverySolutionOnce)
{
  onLine(Line(0, 4, 0, -1), Line(-1, 2, 1, 0), Line(-3, 1, 1, 2));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, CirclePointOnLine_EverySolutionOnce)
{
  onLine(Circle(3, -3, 1), Point(1, -1), Line(-4, -3, -1, 0));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, LinePointOnLine_EverySolutionOnce)
{
  onLine(Line(-4, -4, -1, 0), Point(4, 2), Line(1, 0, 0, 1));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, PointPointOnLine_EverySolutionOnce)
{
  onLine(Point(-4, 3), Point(1, 2), Line(1, -1, 1, 1));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, CircleCircleOnCircle_EverySolutionOnce)
{
  onCircle(Circle(1, -1, 1), Circle(-1, 0, 3), Circle(-1, 0, 3));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, CircleLineOnCircle_EverySolutionOnce)
{
  onCircle(Circle(1, -2, 3), Line(-1, -4, 0, -1), Circle(0, -1, 2));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, LineLineOnCircle_EverySolutionOnce)
{
  onCircle(Line(-4, 3, 1, 0), Line(0, 4, 0, -1), Circle(-4, -1, 6));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, CirclePointOnCircle_EverySolutionOnce)
{
  onCircle(Circle(-1, -1, 1), Point(4, 4), Circle(-3, 4, 3));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, LinePointOnCircle_EverySolutionOnce)
{
  onCircle(Line(-4, -4, -1, 0), Point(4, 2), Circle(4, -3, 3));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, PointPointOnCircle_EverySolutionOnce)
{
  onCircle(Point(-4, 3), Point(1, 2), Circle(1, -1, 5));
}

//==================================================================================================

TEST(GccAna_Circ2dTangencyTest, CircleCircleLine_EverySolutionIsTangent)
{
  const Argument aLists[2][3] = {{Circle(4, -3, 2), Circle(4, 2, 3), Line(-1, 0, 0, 1)},
                                 {Circle(0, 0, 3), Circle(0, 0, 4), Line(4, -1, -1, 0)}};
  // Numbers of distinct solutions of two lists.
  const int aNbExpected[2] = {6, 4};
  for (int aList = 0; aList < 2; ++aList)
  {
    const auto&             anElements = aLists[aList];
    const GccAna_Circ2d3Tan aSolver(GccEnt::Unqualified(anElements[0].Circle),
                                    GccEnt::Unqualified(anElements[1].Circle),
                                    GccEnt::Unqualified(anElements[2].Line),
                                    1.e-7);
    ASSERT_TRUE(aSolver.IsDone());
    EXPECT_EQ(aSolver.NbSolutions(), aNbExpected[aList]);
    NCollection_DynamicArray<gp_Circ2d> aFound;
    for (int i = 1; i <= aSolver.NbSolutions(); ++i)
    {
      SCOPED_TRACE(i);
      const gp_Circ2d aSolution = aSolver.ThisSolution(i);
      for (const Argument& anElement : anElements)
      {
        EXPECT_TRUE(isTangent(aSolution, anElement));
      }
      checkTangency(aSolver, i, 1, anElements[0], aSolution);
      checkTangency(aSolver, i, 2, anElements[1], aSolution);
      double   aParSolution = 0.0, aParArgument = 0.0;
      gp_Pnt2d aPoint;
      aSolver.Tangency3(i, aParSolution, aParArgument, aPoint);
      EXPECT_NEAR(ElCLib::Value(aParSolution, aSolution).Distance(aPoint), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(ElCLib::Value(aParArgument, anElements[2].Line).Distance(aPoint),
                  0.0,
                  THE_TOLERANCE);
      const size_t aNbFound = aFound.Size();
      addUnique(aFound, aSolution);
      EXPECT_GT(aFound.Size(), aNbFound) << "duplicated solution";
    }
  }
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, CircleCircleOnLine_EverySolutionOnce)
{
  onLine(Circle(-1, 0, 2), Circle(-2, 1, 3), Line(-3, 2, 0, -1), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, EnclosedCircleLineOnLine_EverySolutionOnce)
{
  onLine(Circle(-4, 0, 2), Line(3, 4, 0, 1), Line(-3, 0, 0, -1), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, CircleLineOnLine_EverySolutionOnce)
{
  onLine(Circle(4, 0, 2), Line(0, 4, 1, 0), Line(2, -3, 1, 0), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, LineLineOnLine_EverySolutionOnce)
{
  onLine(Line(0, 4, 0, -1), Line(-1, 2, 1, 0), Line(-3, 1, 1, 2), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, CirclePointOnLine_EverySolutionOnce)
{
  onLine(Circle(3, -3, 1), Point(1, -1), Line(-4, -3, -1, 0), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, LinePointOnLine_EverySolutionOnce)
{
  onLine(Line(-4, -4, -1, 0), Point(4, 2), Line(1, 0, 0, 1), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, PointPointOnLine_EverySolutionOnce)
{
  onLine(Point(-4, 3), Point(1, 2), Line(1, -1, 1, 1), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, CircleCircleOnCircle_EverySolutionOnce)
{
  onCircle(Circle(1, -1, 1), Circle(-1, 0, 3), Circle(-1, 0, 3), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, CircleLineOnCircle_EverySolutionOnce)
{
  onCircle(Circle(1, -2, 3), Line(-1, -4, 0, -1), Circle(0, -1, 2), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, LineLineOnCircle_EverySolutionOnce)
{
  onCircle(Line(-4, 3, 1, 0), Line(0, 4, 0, -1), Circle(-4, -1, 6), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, CirclePointOnCircle_EverySolutionOnce)
{
  onCircle(Circle(-1, -1, 1), Point(4, 4), Circle(-3, 4, 3), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, LinePointOnCircle_EverySolutionOnce)
{
  onCircle(Line(-4, -4, -1, 0), Point(4, 2), Circle(4, -3, 3), SolverKind::General);
}

//==================================================================================================

TEST(Geom2dGcc_Circ2d2TanOnGeoTest, PointPointOnCircle_EverySolutionOnce)
{
  onCircle(Point(-4, 3), Point(1, 2), Circle(1, -1, 5), SolverKind::General);
}

//==================================================================================================

// Radius of solutions is larger than radius of argument, so there are enclosing solutions.
TEST(Geom2dGcc_Circ2d2TanRadGeoTest, RadiusAboveArgumentRadius_EverySolutionIsTangent)
{
  const Argument            aCircle = Circle(0, 0, 1);
  const Argument            aLine   = Line(0, 1.5, 1, 0);
  const Geom2dAdaptor_Curve anAdaptor(new Geom2d_Line(aLine.Line));
  const double              aRadius = 3.0;

  const Geom2dGcc_Circ2d2TanRadGeo aSolver(GccEnt::Unqualified(aCircle.Circle),
                                           Geom2dGcc_QCurve(anAdaptor, GccEnt_unqualified),
                                           aRadius,
                                           1.e-7);
  ASSERT_TRUE(aSolver.IsDone());
  // Two centres on each of circles of radius 4 and 2 around argument.
  NCollection_DynamicArray<gp_Circ2d> aFound;
  for (int i = 1; i <= aSolver.NbSolutions(); ++i)
  {
    SCOPED_TRACE(i);
    const gp_Circ2d aSolution = aSolver.ThisSolution(i);
    EXPECT_NEAR(aSolution.Radius(), aRadius, THE_TOLERANCE);
    EXPECT_TRUE(isTangent(aSolution, aCircle));
    EXPECT_NEAR(aLine.Line.Distance(aSolution.Location()), aRadius, THE_TOLERANCE);
    checkTangency(aSolver, i, 1, aCircle, aSolution);
    checkTangency(aSolver, i, 2, aLine, aSolution);
    addUnique(aFound, aSolution);
  }
  EXPECT_EQ(aFound.Size(), 4);
}
