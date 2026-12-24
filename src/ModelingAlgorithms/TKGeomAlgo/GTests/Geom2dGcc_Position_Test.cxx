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
#include <GccEnt_QualifiedCirc.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dConvert.hxx>
#include <Geom2dGcc_Circ2d2TanOnIter.hxx>
#include <Geom2dGcc_Circ2d3TanIter.hxx>
#include <Geom2dGcc_Circ2dTanCenGeo.hxx>
#include <Geom2dGcc_Position.pxx>
#include <Geom2dGcc_QCurve.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Lin2d.hxx>

#include <gtest/gtest.h>

#include <array>

namespace
{
constexpr double THE_TOLERANCE = 1.0e-7;

constexpr std::array<GccEnt_Position, 4> THE_QUALIFIERS = {GccEnt_unqualified,
                                                           GccEnt_enclosing,
                                                           GccEnt_enclosed,
                                                           GccEnt_outside};

//! Argument on X axis, its contact with solution and position of solution.
struct Contact
{
  gp_Circ2d       Argument;
  gp_Circ2d       Solution;
  gp_Pnt2d        Point;    //!< tangency point of both circles
  GccEnt_Position Position; //!< position of Solution relative to Argument
};

//==================================================================================================

gp_Circ2d circleOnAxis(const double theX, const double theRadius)
{
  return gp_Circ2d(gp_Ax2d(gp_Pnt2d(theX, 0.0), gp_Dir2d(1.0, 0.0)), theRadius);
}

//==================================================================================================

// Every position, with solution small and large with respect to argument.
std::array<Contact, 5> contacts()
{
  return {{{circleOnAxis(0.0, 2.0), circleOnAxis(3.0, 1.0), gp_Pnt2d(2.0, 0.0), GccEnt_outside},
           {circleOnAxis(0.0, 2.0), circleOnAxis(7.0, 5.0), gp_Pnt2d(2.0, 0.0), GccEnt_outside},
           {circleOnAxis(0.0, 2.0), circleOnAxis(-3.0, 5.0), gp_Pnt2d(2.0, 0.0), GccEnt_enclosing},
           {circleOnAxis(0.0, 8.0), circleOnAxis(7.0, 1.0), gp_Pnt2d(8.0, 0.0), GccEnt_enclosed},
           {circleOnAxis(0.0, 8.0), circleOnAxis(3.0, 5.0), gp_Pnt2d(8.0, 0.0), GccEnt_enclosed}}};
}

//==================================================================================================

// Circle as a spline which starts opposite to contact.
Geom2dAdaptor_Curve splineOf(const gp_Circ2d& theCircle, const bool theIsDirect)
{
  const gp_Ax22d aPosition(theCircle.Location(), gp_Dir2d(-1.0, 0.0), theIsDirect);
  return Geom2dAdaptor_Curve(
    Geom2dConvert::CurveToBSplineCurve(new Geom2d_Circle(aPosition, theCircle.Radius()),
                                       Convert_QuasiAngular));
}

//==================================================================================================

// Interior of a clockwise curve is outside of it.
GccEnt_Position positionTo(const GccEnt_Position thePosition, const bool theIsDirect)
{
  return theIsDirect || thePosition == GccEnt_enclosing ? thePosition
         : thePosition == GccEnt_enclosed               ? GccEnt_outside
                                                        : GccEnt_enclosed;
}
} // namespace

//==================================================================================================

TEST(Geom2dGcc_PositionTest, Find_EllipseVertex_ComparesCurvatures)
{
  // Radius of curvature at vertex is 1.
  const Geom2dAdaptor_Curve anEllipse(new Geom2d_Ellipse(gp_Ax22d(), 4.0, 2.0));
  const auto aFind = [&](const GccEnt_Position theRequested, const double theRadius) {
    return Geom2dGcc_Position::Find(theRequested,
                                    anEllipse,
                                    0.0,
                                    circleOnAxis(4.0 - theRadius, theRadius),
                                    THE_TOLERANCE);
  };
  EXPECT_EQ(aFind(GccEnt_unqualified, 0.9), GccEnt_enclosed);
  EXPECT_EQ(aFind(GccEnt_unqualified, 1.1), GccEnt_enclosing);
  EXPECT_FALSE(aFind(GccEnt_enclosing, 0.9));
  EXPECT_FALSE(aFind(GccEnt_enclosed, 1.1));
  EXPECT_FALSE(aFind(GccEnt_outside, 0.9));
  // Equal curvatures.
  EXPECT_EQ(aFind(GccEnt_unqualified, 1.0), GccEnt_enclosed);
  EXPECT_TRUE(aFind(GccEnt_enclosing, 1.0));
  EXPECT_TRUE(aFind(GccEnt_enclosed, 1.0));
  EXPECT_FALSE(aFind(GccEnt_outside, 1.0));
}

//==================================================================================================

TEST(Geom2dGcc_PositionTest, Circ2d3TanIter_CircleAsSpline_QualifierSelectsPosition)
{
  for (const Contact& aContact : contacts())
  {
    for (const bool isDirect : {true, false})
    {
      const Geom2dAdaptor_Curve aCurve = splineOf(aContact.Argument, isDirect);
      for (const GccEnt_Position aQualifier : THE_QUALIFIERS)
      {
        SCOPED_TRACE(testing::Message() << "position " << aContact.Position << " direct "
                                        << isDirect << " qualifier " << aQualifier);
        const Geom2dGcc_Circ2d3TanIter aSolver(Geom2dGcc_QCurve(aCurve, aQualifier),
                                               ElCLib::Value(2.0, aContact.Solution),
                                               ElCLib::Value(-2.0, aContact.Solution),
                                               M_PI + 0.02,
                                               THE_TOLERANCE);
        const bool                     isExpected =
          aQualifier == GccEnt_unqualified || aQualifier == positionTo(aContact.Position, isDirect);
        ASSERT_EQ(aSolver.IsDone(), isExpected);
        if (isExpected)
        {
          EXPECT_NEAR(aSolver.ThisSolution().Radius(), aContact.Solution.Radius(), 1.0e-6);
        }
      }
    }
  }
}

//==================================================================================================

TEST(Geom2dGcc_PositionTest, Circ2d2TanOnIter_CircleAsSpline_QualifierSelectsPosition)
{
  for (const Contact& aContact : contacts())
  {
    const gp_Lin2d aLine(aContact.Solution.Location(), gp_Dir2d(1.0, 0.0));
    for (const bool isDirect : {true, false})
    {
      const Geom2dAdaptor_Curve aCurve = splineOf(aContact.Argument, isDirect);
      for (const GccEnt_Position aQualifier : THE_QUALIFIERS)
      {
        SCOPED_TRACE(testing::Message() << "position " << aContact.Position << " direct "
                                        << isDirect << " qualifier " << aQualifier);
        const Geom2dGcc_Circ2d2TanOnIter aSolver(Geom2dGcc_QCurve(aCurve, aQualifier),
                                                 ElCLib::Value(2.0, aContact.Solution),
                                                 aLine,
                                                 M_PI + 0.02,
                                                 0.02,
                                                 THE_TOLERANCE);
        const bool                       isExpected =
          aQualifier == GccEnt_unqualified || aQualifier == positionTo(aContact.Position, isDirect);
        ASSERT_EQ(aSolver.IsDone(), isExpected);
        if (isExpected)
        {
          EXPECT_NEAR(aSolver.ThisSolution().Radius(), aContact.Solution.Radius(), 1.0e-6);
        }
      }
    }
  }
}

//==================================================================================================

// Second argument is a circle outside of solution, given as a spline.
TEST(Geom2dGcc_PositionTest, Circ2d2TanOnIter_CircleArgument_QualifierSelectsPosition)
{
  for (const Contact& aContact : contacts())
  {
    const gp_Pnt2d            aCenter = aContact.Solution.Location();
    const gp_Lin2d            aLine(aCenter.Translated(gp_Vec2d(-1.0, 0.0)), gp_Dir2d(1.0, 0.0));
    const double              aDistance = aContact.Solution.Radius() + 1.5;
    const Geom2dAdaptor_Curve aSecond(Geom2dConvert::CurveToBSplineCurve(
      new Geom2d_Circle(gp_Ax2d(aCenter.Translated(gp_Vec2d(0.0, aDistance)), gp_Dir2d(0.0, 1.0)),
                        1.5),
      Convert_QuasiAngular));
    for (const GccEnt_Position aQualifier : THE_QUALIFIERS)
    {
      SCOPED_TRACE(testing::Message()
                   << "position " << aContact.Position << " qualifier " << aQualifier);
      const Geom2dGcc_Circ2d2TanOnIter aSolver(GccEnt_QualifiedCirc(aContact.Argument, aQualifier),
                                               Geom2dGcc_QCurve(aSecond, GccEnt_unqualified),
                                               aLine,
                                               0.02,
                                               M_PI + 0.02,
                                               1.02,
                                               THE_TOLERANCE);
      const bool isExpected = aQualifier == GccEnt_unqualified || aQualifier == aContact.Position;
      ASSERT_EQ(aSolver.IsDone(), isExpected);
      if (isExpected)
      {
        EXPECT_NEAR(aSolver.ThisSolution().Radius(), aContact.Solution.Radius(), 1.0e-6);
      }
    }
  }
}

//==================================================================================================

// Nearest and farthest contact of a circle of radius 2, centre inside and outside of it.
TEST(Geom2dGcc_PositionTest, Circ2dTanCenGeo_CircleAsSpline_QualifierSelectsPosition)
{
  for (const bool isDirect : {true, false})
  {
    const Geom2dAdaptor_Curve aCurve = splineOf(circleOnAxis(0.0, 2.0), isDirect);
    for (const double aDistance : {0.5, 3.0})
    {
      const GccEnt_Position aNearest =
        positionTo(aDistance < 2.0 ? GccEnt_enclosed : GccEnt_outside, isDirect);
      for (const GccEnt_Position aQualifier : THE_QUALIFIERS)
      {
        SCOPED_TRACE(testing::Message() << "distance " << aDistance << " direct " << isDirect
                                        << " qualifier " << aQualifier);
        const Geom2dGcc_Circ2dTanCenGeo aSolver(Geom2dGcc_QCurve(aCurve, aQualifier),
                                                gp_Pnt2d(0.0, aDistance),
                                                THE_TOLERANCE);
        const bool isNearest  = aQualifier == GccEnt_unqualified || aQualifier == aNearest;
        const bool isFarthest = aQualifier == GccEnt_unqualified || aQualifier == GccEnt_enclosing;
        ASSERT_EQ(aSolver.NbSolutions(), int(isNearest) + int(isFarthest));
        if (isNearest)
        {
          EXPECT_NEAR(aSolver.ThisSolution(1).Radius(), std::abs(2.0 - aDistance), 1.0e-9);
        }
        if (isFarthest)
        {
          EXPECT_NEAR(aSolver.ThisSolution(aSolver.NbSolutions()).Radius(),
                      2.0 + aDistance,
                      1.0e-9);
        }
      }
    }
  }
}
