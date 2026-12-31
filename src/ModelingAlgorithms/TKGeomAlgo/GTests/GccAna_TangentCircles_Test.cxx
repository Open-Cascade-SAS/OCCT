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

#include <ElCLib.hxx>
#include <GccAna_Circ2d2TanOn.hxx>
#include <GccAna_Circ2d3Tan.hxx>
#include <GccAna_Circ2dTanOnRad.hxx>
#include <GccEnt.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <GccEnt_QualifiedLin.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dGcc_Circ2d2TanOnGeo.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Lin2d.hxx>
#include <NCollection_DynamicArray.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

// Arguments are built around a chosen circle, which must be returned exactly once.

namespace
{
constexpr double THE_TOLERANCE = 1.e-7;
constexpr int    THE_NB_CASES  = 100;

constexpr std::array<double, 3> THE_SCALES = {1.e-4, 1.0, 1.e4};

//! An argument of construction: C for a circle, L for a line, P for a point.
struct Argument
{
  char            Type = 'P';
  gp_Circ2d       Circle; //!< Set if Type is C.
  gp_Lin2d        Line;   //!< Set if Type is L.
  gp_Pnt2d        Point;  //!< Tangency point of chosen circle, for every Type.
  GccEnt_Position Position = GccEnt_noqualifier; //!< Position of chosen circle.
};

//! Repeatable sequence of numbers.
class Sequence
{
public:
  explicit Sequence(const uint32_t theSeed);

  double Next(const double theLower, const double theUpper);

private:
  uint64_t myState; //!< State of a linear congruential generator.
};

//==================================================================================================

Sequence::Sequence(const uint32_t theSeed)
    : myState(theSeed)
{
}

//==================================================================================================

double Sequence::Next(const double theLower, const double theUpper)
{
  myState = (myState * 48271u) % 2147483647u;
  return theLower + (theUpper - theLower) * static_cast<double>(myState) / 2147483647.0;
}

//==================================================================================================

//! Returns an argument of this type which touches circle at point of this angle.
Argument makeArgument(const char       theType,
                      const gp_Circ2d& theChosen,
                      const double     theScale,
                      const double     theAngle,
                      Sequence&        theSequence)
{
  const double aSelector = theSequence.Next(0.0, 3.0);
  const double aSize     = theSequence.Next(0.2, 3.0);
  const gp_XY  anOutward(std::cos(theAngle), std::sin(theAngle));
  const gp_XY  aCenter = theChosen.Location().XY();
  const double aRadius = theChosen.Radius();

  Argument anArgument;
  anArgument.Type  = theType;
  anArgument.Point = gp_Pnt2d(aCenter + aRadius * anOutward);
  if (theType == 'L')
  {
    // Circle is on left of line if line turns around it counterclockwise.
    const double aTurn = aSelector < 1.5 ? 1.0 : -1.0;
    const gp_XY  aTangent(-aTurn * anOutward.Y(), aTurn * anOutward.X());
    anArgument.Line =
      gp_Lin2d(gp_Pnt2d(anArgument.Point.XY() + aSize * theScale * aTangent), gp_Dir2d(aTangent));
    anArgument.Position = aTurn > 0.0 ? GccEnt_enclosed : GccEnt_outside;
  }
  else if (theType == 'C')
  {
    double anArgumentRadius = aSize * theScale;
    double aDistance        = aRadius + anArgumentRadius;
    anArgument.Position     = GccEnt_outside;
    if (aSelector < 1.0)
    {
      anArgumentRadius    = aRadius * (0.1 + 0.25 * aSize);
      aDistance           = aRadius - anArgumentRadius;
      anArgument.Position = GccEnt_enclosing;
    }
    else if (aSelector < 2.0)
    {
      anArgumentRadius    = aRadius * (1.1 + aSize);
      aDistance           = aRadius - anArgumentRadius;
      anArgument.Position = GccEnt_enclosed;
    }
    anArgument.Circle =
      GccTest::MakeCircle(gp_Pnt2d(aCenter + aDistance * anOutward), anArgumentRadius);
  }
  return anArgument;
}

//==================================================================================================

//! Difference of radius of circle from radius of a tangent circle with this centre.
double tangencyError(const Argument&       theArgument,
                     const GccEnt_Position thePosition,
                     const gp_Circ2d&      theCircle)
{
  const gp_Pnt2d aCenter = theCircle.Location();
  if (theArgument.Type == 'P')
  {
    return std::abs(aCenter.Distance(theArgument.Point) - theCircle.Radius());
  }
  if (theArgument.Type == 'L')
  {
    const double aSide =
      theArgument.Line.Direction().XY().Crossed(aCenter.XY() - theArgument.Line.Location().XY());
    return std::abs((thePosition == GccEnt_enclosed ? aSide : -aSide) - theCircle.Radius());
  }
  const double aDistance = aCenter.Distance(theArgument.Circle.Location());
  const double aRadius   = theArgument.Circle.Radius();
  const double aTangent  = thePosition == GccEnt_enclosed    ? aRadius - aDistance
                           : thePosition == GccEnt_enclosing ? aRadius + aDistance
                                                             : aDistance - aRadius;
  return std::abs(aTangent - theCircle.Radius());
}

//==================================================================================================

//! Calls theFunction with argument in form expected by solvers.
template <class Function>
void withQualified(const Argument& theArgument, const bool isQualified, const Function& theFunction)
{
  const GccEnt_Position aQualifier = isQualified ? theArgument.Position : GccEnt_unqualified;
  switch (theArgument.Type)
  {
    case 'C':
      theFunction(GccEnt_QualifiedCirc(theArgument.Circle, aQualifier));
      break;
    case 'L':
      theFunction(GccEnt_QualifiedLin(theArgument.Line, aQualifier));
      break;
    default:
      theFunction(theArgument.Point);
      break;
  }
}

//==================================================================================================

//! Data of one solution in order of arguments.
template <int theNbArguments>
struct SolutionData
{
  std::array<GccEnt_Position, theNbArguments> Positions; //!< Position relative to each argument.
  std::array<gp_Pnt2d, theNbArguments>        Points;    //!< Tangency point on each argument.
};

//==================================================================================================

SolutionData<3> dataOf(const GccAna_Circ2d3Tan& theSolver, const int theIndex)
{
  SolutionData<3> aData;
  double          aParSolution = 0.0;
  double          aParArgument = 0.0;
  theSolver.WhichQualifier(theIndex, aData.Positions[0], aData.Positions[1], aData.Positions[2]);
  theSolver.Tangency1(theIndex, aParSolution, aParArgument, aData.Points[0]);
  theSolver.Tangency2(theIndex, aParSolution, aParArgument, aData.Points[1]);
  theSolver.Tangency3(theIndex, aParSolution, aParArgument, aData.Points[2]);
  return aData;
}

//==================================================================================================

template <class Solver>
SolutionData<2> dataOf(const Solver& theSolver, const int theIndex)
{
  SolutionData<2> aData;
  double          aParSolution = 0.0;
  double          aParArgument = 0.0;
  theSolver.WhichQualifier(theIndex, aData.Positions[0], aData.Positions[1]);
  theSolver.Tangency1(theIndex, aParSolution, aParArgument, aData.Points[0]);
  theSolver.Tangency2(theIndex, aParSolution, aParArgument, aData.Points[1]);
  return aData;
}

//==================================================================================================

//! Checks all solutions and that chosen circle is one of them.
template <int theNbArguments, class Solver>
void checkSolutions(const Solver&                               theSolver,
                    const std::array<Argument, theNbArguments>& theArguments,
                    const bool                                  isQualified,
                    const gp_Circ2d&                            theChosen,
                    const double                                theScale)
{
  ASSERT_TRUE(theSolver.IsDone());
  int aNbChosen = 0;
  for (int i = 1; i <= theSolver.NbSolutions(); ++i)
  {
    const gp_Circ2d                    aCircle = theSolver.ThisSolution(i);
    const SolutionData<theNbArguments> aData   = dataOf(theSolver, i);
    // Rounding of coordinates of a large circle.
    const double aLimit = 2.0 * THE_TOLERANCE + 1.e-10 * (theScale + aCircle.Radius());
    for (int j = 0; j < theNbArguments; ++j)
    {
      EXPECT_LE(tangencyError(theArguments[j], aData.Positions[j], aCircle), aLimit)
        << "solution " << i << " argument " << j + 1;
      EXPECT_NEAR(aData.Points[j].Distance(aCircle.Location()), aCircle.Radius(), aLimit)
        << "solution " << i << " argument " << j + 1;
      if (isQualified)
      {
        EXPECT_EQ(aData.Positions[j], theArguments[j].Position);
      }
    }
    const double aDeviation = aCircle.Location().Distance(theChosen.Location())
                              + std::abs(aCircle.Radius() - theChosen.Radius());
    aNbChosen += aDeviation <= 0.01 * theChosen.Radius() ? 1 : 0;
  }
  EXPECT_EQ(aNbChosen, 1);
}

//==================================================================================================

//! Checks circles tangent to three arguments of these types.
void checkThreeTangent(const std::string_view theTypes)
{
  size_t aNbSolved = 0;
  for (const bool isQualified : {false, true})
  {
    for (int aCase = 0; aCase < THE_NB_CASES; ++aCase)
    {
      for (const double aScale : THE_SCALES)
      {
        SCOPED_TRACE(std::string(theTypes) + (isQualified ? " qualified" : " unqualified")
                     + " case " + std::to_string(aCase) + " scale " + std::to_string(aScale));
        Sequence        aSequence(1000 + aCase);
        const double    aX = aScale * aSequence.Next(-5.0, 5.0);
        const double    aY = aScale * aSequence.Next(-5.0, 5.0);
        const gp_Circ2d aChosen =
          GccTest::MakeCircle(gp_Pnt2d(aX, aY), aScale * aSequence.Next(0.5, 3.0));
        // Gaps of at least 0.6 between angles of points of tangency.
        const std::array<double, 3> aParts  = {aSequence.Next(0.1, 1.0),
                                               aSequence.Next(0.1, 1.0),
                                               aSequence.Next(0.1, 1.0)};
        double                      anAngle = aSequence.Next(0.0, 2.0 * M_PI);
        std::array<Argument, 3>     anArguments;
        for (size_t i = 0; i < anArguments.size(); ++i)
        {
          anArguments[i] = makeArgument(theTypes[i], aChosen, aScale, anAngle, aSequence);
          anAngle += 0.6 + (2.0 * M_PI - 1.8) * aParts[i] / (aParts[0] + aParts[1] + aParts[2]);
        }
        withQualified(anArguments[0], isQualified, [&](const auto& theFirst) {
          withQualified(anArguments[1], isQualified, [&](const auto& theSecond) {
            withQualified(anArguments[2], isQualified, [&](const auto& theThird) {
              if constexpr (std::is_constructible_v<GccAna_Circ2d3Tan,
                                                    decltype(theFirst),
                                                    decltype(theSecond),
                                                    decltype(theThird),
                                                    double>)
              {
                const GccAna_Circ2d3Tan aSolver(theFirst, theSecond, theThird, THE_TOLERANCE);
                checkSolutions<3>(aSolver, anArguments, isQualified, aChosen, aScale);
                ++aNbSolved;
              }
            });
          });
        });
      }
    }
  }
  EXPECT_EQ(aNbSolved, 2 * THE_NB_CASES * THE_SCALES.size());
}

//==================================================================================================

//! Checks circles tangent to two arguments with centre on a line or a circle.
void checkTwoTangentOn(const std::string_view theTypes)
{
  size_t aNbSolved = 0;
  for (int aCase = 0; aCase < THE_NB_CASES; ++aCase)
  {
    for (const double aScale : THE_SCALES)
    {
      SCOPED_TRACE(std::string(theTypes) + " case " + std::to_string(aCase) + " scale "
                   + std::to_string(aScale));
      Sequence        aSequence(2000 + aCase);
      const double    aX = aScale * aSequence.Next(-5.0, 5.0);
      const double    aY = aScale * aSequence.Next(-5.0, 5.0);
      const gp_Pnt2d  aCenter(aX, aY);
      const gp_Circ2d aChosen = GccTest::MakeCircle(aCenter, aScale * aSequence.Next(0.5, 3.0));
      // One argument is touched ahead on curve of centres and other one behind.
      const double                  aTangent    = aSequence.Next(0.0, 2.0 * M_PI);
      const std::array<double, 2>   anAngles    = {aTangent + aSequence.Next(-1.2, 1.2),
                                                   aTangent + aSequence.Next(1.9, 4.4)};
      const std::array<Argument, 2> anArguments = {
        makeArgument(theTypes[0], aChosen, aScale, anAngles[0], aSequence),
        makeArgument(theTypes[1], aChosen, aScale, anAngles[1], aSequence)};
      const double   anOnSize = aScale * aSequence.Next(1.0, 4.0);
      const gp_Dir2d aDirection(std::cos(aTangent), std::sin(aTangent));

      withQualified(anArguments[0], false, [&](const auto& theFirst) {
        withQualified(anArguments[1], false, [&](const auto& theSecond) {
          if constexpr (std::is_constructible_v<GccAna_Circ2d2TanOn,
                                                decltype(theFirst),
                                                decltype(theSecond),
                                                gp_Lin2d,
                                                double>)
          {
            ++aNbSolved;
            if (theTypes[2] == 'L')
            {
              const GccAna_Circ2d2TanOn aSolver(theFirst,
                                                theSecond,
                                                gp_Lin2d(aCenter, aDirection),
                                                THE_TOLERANCE);
              checkSolutions<2>(aSolver, anArguments, false, aChosen, aScale);
            }
            else
            {
              const gp_Pnt2d            anOnCenter(aCenter.XY()
                                        + anOnSize * gp_XY(-aDirection.Y(), aDirection.X()));
              const GccAna_Circ2d2TanOn aSolver(theFirst,
                                                theSecond,
                                                GccTest::MakeCircle(anOnCenter, anOnSize),
                                                THE_TOLERANCE);
              checkSolutions<2>(aSolver, anArguments, false, aChosen, aScale);

              // An ellipse with end of its minor axis at centre of chosen circle.
              const occ::handle<Geom2d_Curve> anEllipse =
                new Geom2d_Ellipse(gp_Ax2d(anOnCenter, aDirection), 1.5 * anOnSize, anOnSize);
              const Geom2dGcc_Circ2d2TanOnGeo aGeneral(theFirst,
                                                       theSecond,
                                                       Geom2dAdaptor_Curve(anEllipse),
                                                       THE_TOLERANCE);
              checkSolutions<2>(aGeneral, anArguments, false, aChosen, aScale);
            }
          }
        });
      });
    }
  }
  EXPECT_EQ(aNbSolved, THE_NB_CASES * THE_SCALES.size());
}
} // namespace

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, CircleCircleCircle_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("CCC");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, CircleCircleLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("CCL");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, CircleLineLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("CLL");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, LineLineLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("LLL");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, CircleCirclePoint_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("CCP");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, CircleLinePoint_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("CLP");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, LineLinePoint_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("LLP");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, CirclePointPoint_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("CPP");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, LinePointPoint_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("LPP");
}

//==================================================================================================

TEST(GccAna_Circ2d3TanTest, PointPointPoint_ChosenCircleFoundOnceAtEveryScale)
{
  checkThreeTangent("PPP");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, CircleCircleOnLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("CCL");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, CircleCircleOnCircle_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("CCC");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, CircleLineOnLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("CLL");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, CircleLineOnCircle_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("CLC");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, LineLineOnLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("LLL");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, LineLineOnCircle_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("LLC");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, CirclePointOnLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("CPL");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, CirclePointOnCircle_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("CPC");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, LinePointOnLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("LPL");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, LinePointOnCircle_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("LPC");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, PointPointOnLine_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("PPL");
}

//==================================================================================================

TEST(GccAna_Circ2d2TanOnTest, PointPointOnCircle_ChosenCircleFoundOnceAtEveryScale)
{
  checkTwoTangentOn("PPC");
}

//==================================================================================================

// There are two solutions on each side of line, and each solution has its own data.
TEST(GccAna_Circ2dTanOnRadTest, LineCircle_EverySideHasItsOwnSolutions)
{
  const gp_Lin2d              aLine(gp_Pnt2d(7.0, 1.0), gp_Dir2d(1.0, 0.0));
  const gp_Circ2d             aCenters = GccTest::MakeCircle(gp_Pnt2d(0.0, 1.0), 3.0);
  const GccAna_Circ2dTanOnRad aSolver(GccEnt::Unqualified(aLine), aCenters, 2.0, THE_TOLERANCE);
  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 4);
  int aNbEnclosed = 0;
  for (int i = 1; i <= aSolver.NbSolutions(); ++i)
  {
    const gp_Pnt2d  aCenter      = aSolver.ThisSolution(i).Location();
    GccEnt_Position aPosition    = GccEnt_unqualified;
    double          aParSolution = 0.0;
    double          aParArgument = 0.0;
    gp_Pnt2d        aPoint;
    aSolver.WhichQualifier(i, aPosition);
    aSolver.Tangency1(i, aParSolution, aParArgument, aPoint);
    EXPECT_NEAR(aLine.Distance(aCenter), 2.0, THE_TOLERANCE);
    EXPECT_NEAR(aCenters.Distance(aCenter), 0.0, THE_TOLERANCE);
    EXPECT_EQ(aPosition, aCenter.Y() > 1.0 ? GccEnt_enclosed : GccEnt_outside);
    EXPECT_NEAR(aPoint.Distance(gp_Pnt2d(aCenter.X(), 1.0)), 0.0, THE_TOLERANCE);
    aNbEnclosed += aPosition == GccEnt_enclosed ? 1 : 0;
  }
  EXPECT_EQ(aNbEnclosed, 2);
}

//==================================================================================================

TEST(GccAna_Circ2dTanOnRadTest, LineLine_EveryCenterIsItsOwn)
{
  const gp_Lin2d              aLine(gp_Pnt2d(0.0, 1.0), gp_Dir2d(1.0, 0.0));
  const gp_Lin2d              aCenters(gp_Pnt2d(2.0, 0.0), gp_Dir2d(0.0, 1.0));
  const GccAna_Circ2dTanOnRad aSolver(GccEnt::Unqualified(aLine), aCenters, 2.0, THE_TOLERANCE);
  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 2);
  for (int i = 1; i <= aSolver.NbSolutions(); ++i)
  {
    double   aParameter = 0.0;
    gp_Pnt2d aCenter;
    aSolver.CenterOn3(i, aParameter, aCenter);
    EXPECT_NEAR(aCenter.Distance(aSolver.ThisSolution(i).Location()), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(ElCLib::Value(aParameter, aCenters).Distance(aCenter), 0.0, THE_TOLERANCE);
  }
}
