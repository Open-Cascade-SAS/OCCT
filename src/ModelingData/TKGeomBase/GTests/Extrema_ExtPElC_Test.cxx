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
#include <Extrema_ExtPElC.hxx>
#include <Extrema_POnCurv.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Elips.hxx>
#include <gp_Hypr.hxx>
#include <gp_Parab.hxx>
#include <gp_Pnt.hxx>
#include <Precision.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{

const gp_Ax2 THE_AXIS(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0), gp_Dir(1.0, 0.0, 0.0));

// Compares IsMin() of each solution with distances of two near points of conic.
template <class TheConic>
void checkIsMin(const gp_Pnt&   thePoint,
                const TheConic& theConic,
                const double    theLower,
                const double    theUpper,
                const int       theNbMinima,
                const int       theNbMaxima)
{
  const Extrema_ExtPElC anExtrema(thePoint, theConic, 1.0e-10, theLower, theUpper);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), theNbMinima + theNbMaxima);

  constexpr double aStep     = 1.0e-3;
  int              aNbMinima = 0;
  for (int anIndex = 1; anIndex <= anExtrema.NbExt(); ++anIndex)
  {
    const double aU        = anExtrema.Point(anIndex).Parameter();
    const double aDistance = anExtrema.SquareDistance(anIndex);
    const bool   isNearest =
      aDistance < thePoint.SquareDistance(ElCLib::Value(aU - aStep, theConic))
      && aDistance < thePoint.SquareDistance(ElCLib::Value(aU + aStep, theConic));
    EXPECT_EQ(anExtrema.IsMin(anIndex), isNearest) << "parameter " << aU;
    aNbMinima += anExtrema.IsMin(anIndex) ? 1 : 0;
  }
  EXPECT_EQ(aNbMinima, theNbMinima);
}

} // namespace

TEST(Extrema_ExtPElCTest, Circle_IsMinOnlyForNearSolution)
{
  const gp_Circ aCircle(THE_AXIS, 2.0);
  checkIsMin(gp_Pnt(5.0, 1.0, 0.7), aCircle, 0.0, 2.0 * M_PI, 1, 1);
  checkIsMin(gp_Pnt(0.5, -0.3, 0.7), aCircle, 0.0, 2.0 * M_PI, 1, 1);
}

TEST(Extrema_ExtPElCTest, Ellipse_IsMinFollowsDistance)
{
  const gp_Elips anEllipse(THE_AXIS, 3.0, 2.0);
  checkIsMin(gp_Pnt(5.0, 0.5, 0.7), anEllipse, 0.0, 2.0 * M_PI, 1, 1);
  checkIsMin(gp_Pnt(0.3, 0.2, 0.7), anEllipse, 0.0, 2.0 * M_PI, 2, 2);
}

TEST(Extrema_ExtPElCTest, Hyperbola_IsMinFollowsDistance)
{
  const gp_Hypr aHyperbola(THE_AXIS, 1.0, 1.0);
  checkIsMin(gp_Pnt(-2.0, 1.0, 0.7), aHyperbola, -10.0, 10.0, 1, 0);
  checkIsMin(gp_Pnt(6.0, 0.1, 0.7), aHyperbola, -10.0, 10.0, 2, 1);
}

TEST(Extrema_ExtPElCTest, Parabola_IsMinFollowsDistance)
{
  const gp_Parab aParabola(THE_AXIS, 1.0);
  checkIsMin(gp_Pnt(-1.0, 1.0, 0.7), aParabola, -100.0, 100.0, 1, 0);
  checkIsMin(gp_Pnt(6.0, 0.1, 0.7), aParabola, -100.0, 100.0, 2, 1);
}

TEST(Extrema_ExtPElCTest, PointOnEvolute_CoincidentSolutionIsNoMinimum)
{
  // A minimum and a maximum coincide at parameter ln(2); other solution is minimum.
  const gp_Hypr         aHyperbola(THE_AXIS, 1.0, 1.0);
  const Extrema_ExtPElC anExtrema(gp_Pnt(3.90625, -0.84375, 0.7), aHyperbola, 0.0, -10.0, 10.0);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 2);
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    EXPECT_EQ(anExtrema.IsMin(anIndex), anExtrema.Point(anIndex).Parameter() < 0.0);
  }
}

TEST(Extrema_ExtPElCTest, CenterOfCurvatureAtVertex_NearestVertexIsMinimum)
{
  // Two minima and a maximum coincide at vertex of parabola.
  const gp_Parab        aParabola(THE_AXIS, 1.0);
  const Extrema_ExtPElC anExtrema(gp_Pnt(2.0, 0.0, 0.7), aParabola, 1.0e-10, -100.0, 100.0);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 1);
  EXPECT_NEAR(anExtrema.Point(1).Parameter(), 0.0, 1.0e-10);
  EXPECT_TRUE(anExtrema.IsMin(1));
}

TEST(Extrema_ExtPElCTest, CenterOfCurvatureOfTransformedParabola_NearestVertexIsMinimum)
{
  // Coordinates are rounded, so coincident solutions are only almost at vertex.
  for (int anIndex = 0; anIndex < 100; ++anIndex)
  {
    const double   anAngle = 0.06 * anIndex;
    const gp_Dir   aDirection(std::cos(anAngle), std::sin(anAngle), 0.2);
    const gp_Pnt   anOrigin(7.3 - 0.11 * anIndex, 0.17 * anIndex - 5.1, 0.3 * anIndex);
    const gp_Ax2   anAxis(anOrigin,
                        gp_Dir(gp_Vec(aDirection).Crossed(gp_Vec(0.0, 0.0, 1.0))),
                        aDirection);
    const gp_Parab aParabola(anAxis, 1.0);
    const gp_Pnt   aPoint = anOrigin.Translated(gp_Vec(aDirection) * 2.0);

    const Extrema_ExtPElC anExtrema(aPoint, aParabola, 1.0e-10, -100.0, 100.0);
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_GE(anExtrema.NbExt(), 1);
    int aNearest = 1;
    for (int aSolution = 2; aSolution <= anExtrema.NbExt(); ++aSolution)
    {
      if (anExtrema.SquareDistance(aSolution) < anExtrema.SquareDistance(aNearest))
      {
        aNearest = aSolution;
      }
    }
    EXPECT_TRUE(anExtrema.IsMin(aNearest)) << "angle " << anAngle;
  }
}

TEST(Extrema_ExtPElCTest, SmallParabola_MaximumBetweenMinimaIsNoMinimum)
{
  // Step to compared point must not be larger than conic.
  const gp_Parab        aParabola(THE_AXIS, 0.01);
  const Extrema_ExtPElC anExtrema(gp_Pnt(0.1, 0.0, 0.0), aParabola, 1.0e-10, -100.0, 100.0);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 3);
  for (int anIndex = 1; anIndex <= 3; ++anIndex)
  {
    const bool isVertex = std::abs(anExtrema.Point(anIndex).Parameter()) < 1.0e-10;
    EXPECT_EQ(anExtrema.IsMin(anIndex), !isVertex);
  }
}

TEST(Extrema_ExtPElCTest, PointFarFromPlane_IsMinDoesNotDependOnHeight)
{
  const gp_Elips        anEllipse(THE_AXIS, 3.0, 2.0);
  const Extrema_ExtPElC anExtrema(gp_Pnt(0.3, 0.2, 1.0e6), anEllipse, 1.0e-10, 0.0, 2.0 * M_PI);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 4);
  int aNbMinima = 0;
  for (int anIndex = 1; anIndex <= 4; ++anIndex)
  {
    // Major vertices are far, minor ones near.
    const double aU = anExtrema.Point(anIndex).Parameter();
    EXPECT_EQ(anExtrema.IsMin(anIndex), std::abs(std::sin(aU)) > 0.7) << "parameter " << aU;
    aNbMinima += anExtrema.IsMin(anIndex) ? 1 : 0;
  }
  EXPECT_EQ(aNbMinima, 2);
}

//==================================================================================================

TEST(Extrema_ExtPElCTest, PointFarFromHyperbola_FindsMinimum)
{
  const gp_Hypr aHypr(gp_Ax2(), 1.0, 1.0);
  for (const double aDistance : {1.0e4, 1.0e6})
  {
    const gp_Pnt          aPoint(-aDistance, aDistance, 0.0);
    const Extrema_ExtPElC anExtrema(aPoint, aHypr, Precision::Confusion(), -100.0, 100.0);
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_EQ(anExtrema.NbExt(), 1);
    EXPECT_TRUE(anExtrema.IsMin(1));

    // Segment to the nearest point is normal to the curve.
    gp_Pnt aValue;
    gp_Vec aTangent;
    ElCLib::D1(anExtrema.Point(1).Parameter(), aHypr, aValue, aTangent);
    EXPECT_NEAR(gp_Vec(aValue, aPoint).Normalized().Dot(aTangent.Normalized()), 0.0, 1.0e-9);
  }
}
