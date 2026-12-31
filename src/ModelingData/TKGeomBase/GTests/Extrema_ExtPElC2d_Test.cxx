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
#include <Extrema_ExtPElC2d.hxx>
#include <Extrema_POnCurv2d.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Elips2d.hxx>
#include <gp_Hypr2d.hxx>
#include <gp_Parab2d.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{

const gp_Ax2d THE_AXIS(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));

// Compares IsMin() of each solution with distances of two near points of conic.
template <class TheConic>
void checkIsMin(const gp_Pnt2d& thePoint,
                const TheConic& theConic,
                const double    theLower,
                const double    theUpper,
                const int       theNbMinima,
                const int       theNbMaxima)
{
  const Extrema_ExtPElC2d anExtrema(thePoint, theConic, 1.0e-10, theLower, theUpper);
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

TEST(Extrema_ExtPElC2dTest, Hyperbola_DoubleRootWithZeroTolerance_ReportedOnce)
{
  // Point lies on evolute of x^2 - y^2 = 1, so two extrema coincide at parameter ln(2).
  const gp_Hypr2d         aHyperbola(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 1.0, 1.0);
  const gp_Pnt2d          aPoint(3.90625, -0.84375);
  const Extrema_ExtPElC2d anExtrema(aPoint, aHyperbola, 0.0, -10.0, 10.0);

  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 2);
  const double aFirst  = anExtrema.Point(1).Parameter();
  const double aSecond = anExtrema.Point(2).Parameter();
  EXPECT_NEAR(std::max(aFirst, aSecond), std::log(2.0), 1.0e-12);
  EXPECT_LT(std::min(aFirst, aSecond), 0.0);
}

TEST(Extrema_ExtPElC2dTest, AlmostCircularEllipse_CenterHasNoListedExtremum)
{
  // All points have same distance from center: search is done and lists no point.
  const gp_Elips2d anEllipse(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 1.0 + 1.0e-14, 1.0);
  const Extrema_ExtPElC2d anExtrema(gp_Pnt2d(0.0, 0.0), anEllipse, 0.0, 0.0, 2.0 * M_PI);

  ASSERT_TRUE(anExtrema.IsDone());
  EXPECT_EQ(anExtrema.NbExt(), 0);
}

TEST(Extrema_ExtPElC2dTest, Circle_IsMinOnlyForNearSolution)
{
  const gp_Circ2d aCircle(THE_AXIS, 2.0);
  checkIsMin(gp_Pnt2d(5.0, 1.0), aCircle, 0.0, 2.0 * M_PI, 1, 1);
  checkIsMin(gp_Pnt2d(0.5, -0.3), aCircle, 0.0, 2.0 * M_PI, 1, 1);
}

TEST(Extrema_ExtPElC2dTest, Ellipse_IsMinFollowsDistance)
{
  const gp_Elips2d anEllipse(THE_AXIS, 3.0, 2.0);
  checkIsMin(gp_Pnt2d(5.0, 0.5), anEllipse, 0.0, 2.0 * M_PI, 1, 1);
  checkIsMin(gp_Pnt2d(0.3, 0.2), anEllipse, 0.0, 2.0 * M_PI, 2, 2);
}

TEST(Extrema_ExtPElC2dTest, Hyperbola_IsMinFollowsDistance)
{
  const gp_Hypr2d aHyperbola(THE_AXIS, 1.0, 1.0);
  checkIsMin(gp_Pnt2d(-2.0, 1.0), aHyperbola, -10.0, 10.0, 1, 0);
  checkIsMin(gp_Pnt2d(6.0, 0.1), aHyperbola, -10.0, 10.0, 2, 1);
}

TEST(Extrema_ExtPElC2dTest, Parabola_IsMinFollowsDistance)
{
  const gp_Parab2d aParabola(THE_AXIS, 1.0);
  checkIsMin(gp_Pnt2d(-1.0, 1.0), aParabola, -100.0, 100.0, 1, 0);
  checkIsMin(gp_Pnt2d(6.0, 0.1), aParabola, -100.0, 100.0, 2, 1);
}

TEST(Extrema_ExtPElC2dTest, PointOnEvolute_CoincidentSolutionIsNoMinimum)
{
  // A minimum and a maximum coincide at parameter ln(2); other solution is minimum.
  const gp_Hypr2d         aHyperbola(THE_AXIS, 1.0, 1.0);
  const Extrema_ExtPElC2d anExtrema(gp_Pnt2d(3.90625, -0.84375), aHyperbola, 0.0, -10.0, 10.0);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 2);
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    EXPECT_EQ(anExtrema.IsMin(anIndex), anExtrema.Point(anIndex).Parameter() < 0.0);
  }
}

TEST(Extrema_ExtPElC2dTest, CenterOfCurvatureAtVertex_NearestVertexIsMinimum)
{
  // Two minima and a maximum coincide at vertex of parabola.
  const gp_Parab2d        aParabola(THE_AXIS, 1.0);
  const Extrema_ExtPElC2d anExtrema(gp_Pnt2d(2.0, 0.0), aParabola, 1.0e-10, -100.0, 100.0);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 1);
  EXPECT_NEAR(anExtrema.Point(1).Parameter(), 0.0, 1.0e-10);
  EXPECT_TRUE(anExtrema.IsMin(1));
}

TEST(Extrema_ExtPElC2dTest, CenterOfCurvatureOfTransformedParabola_NearestVertexIsMinimum)
{
  // Coordinates are rounded, so coincident solutions are only almost at vertex.
  for (int anIndex = 0; anIndex < 100; ++anIndex)
  {
    const double     anAngle = 0.06 * anIndex;
    const gp_Dir2d   aDirection(std::cos(anAngle), std::sin(anAngle));
    const gp_Pnt2d   anOrigin(7.3 - 0.11 * anIndex, 0.17 * anIndex - 5.1);
    const gp_Parab2d aParabola(gp_Ax2d(anOrigin, aDirection), 1.0);
    const gp_Pnt2d   aPoint = anOrigin.Translated(gp_Vec2d(aDirection) * 2.0);

    const Extrema_ExtPElC2d anExtrema(aPoint, aParabola, 1.0e-10, -100.0, 100.0);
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
