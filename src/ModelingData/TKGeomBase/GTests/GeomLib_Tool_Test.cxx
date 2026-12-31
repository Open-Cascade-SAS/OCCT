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

// Checks GeomLib_Tool::ComputeDeviation overloads. Deviation is largest distance from curve to
// straight line through ends of parameter range.

#include <GeomLib_Tool.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Vec2d.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
//==================================================================================================

// Checks sampled search within theSearchTolerance and Newton refinement.
void checkDeviation(const occ::handle<Geom2d_Curve>& theCurve,
                    const double                     theFirst,
                    const double                     theLast,
                    const int                        theNbSubIntervals,
                    const double                     theExpected,
                    const double                     theSearchTolerance)
{
  const Geom2dAdaptor_Curve anAdaptor(theCurve, theFirst, theLast);
  const gp_Lin2d            aChord(theCurve->EvalD0(theFirst),
                        gp_Dir2d(gp_Vec2d(theCurve->EvalD0(theFirst), theCurve->EvalD0(theLast))));

  double       aParameter = theFirst - 1.0;
  const double aSampled   = GeomLib_Tool::ComputeDeviation(anAdaptor,
                                                         theFirst,
                                                         theLast,
                                                         theNbSubIntervals,
                                                         10,
                                                         &aParameter);
  EXPECT_NEAR(aSampled, theExpected, theSearchTolerance);
  ASSERT_GE(aParameter, theFirst);
  ASSERT_LE(aParameter, theLast);
  EXPECT_NEAR(aChord.Distance(theCurve->EvalD0(aParameter)), aSampled, 1.e-9);

  double       aRefinedParameter = theFirst - 1.0;
  gp_Pnt2d     aPoint;
  gp_Vec2d     aVector;
  gp_Lin2d     aLine;
  const double aRefined = GeomLib_Tool::ComputeDeviation(anAdaptor,
                                                         theFirst,
                                                         theLast,
                                                         aParameter,
                                                         100,
                                                         &aRefinedParameter,
                                                         &aPoint,
                                                         &aVector,
                                                         &aLine);
  EXPECT_NEAR(aRefined, theExpected, 1.e-7);
  EXPECT_LE(aPoint.Distance(theCurve->EvalD0(aRefinedParameter)), 1.e-9);
  EXPECT_NEAR(aChord.Distance(aPoint), aRefined, 1.e-9);
  EXPECT_NEAR(aVector.Magnitude(), aRefined, 1.e-7);
  EXPECT_LE(aLine.Distance(theCurve->EvalD0(theLast)), 1.e-9);
}

//==================================================================================================

// Reference value by dense sampling.
double denseDeviation(const occ::handle<Geom2d_Curve>& theCurve,
                      const double                     theFirst,
                      const double                     theLast)
{
  const Geom2dAdaptor_Curve anAdaptor(theCurve);
  const gp_Pnt2d            aStart = anAdaptor.EvalD0(theFirst);
  const gp_Lin2d            aChord(aStart, gp_Dir2d(gp_Vec2d(aStart, anAdaptor.EvalD0(theLast))));
  double                    aMaximum = 0.0;
  for (int anIndex = 0; anIndex <= 200000; ++anIndex)
  {
    aMaximum = std::max(
      aMaximum,
      aChord.Distance(anAdaptor.EvalD0(theFirst + (theLast - theFirst) * anIndex / 200000.0)));
  }
  return aMaximum;
}
} // namespace

//==================================================================================================

TEST(GeomLib_ToolTest, ComputeDeviation_CircleArc_MatchesSagitta)
{
  const occ::handle<Geom2d_Circle> aCircle = new Geom2d_Circle(gp_Ax22d(), 10.0);
  checkDeviation(aCircle, 0.2, 2.2, 5, 10.0 * (1.0 - std::cos(1.0)), 1.e-4);
}

//==================================================================================================

TEST(GeomLib_ToolTest, ComputeDeviation_EllipseArc_MatchesDenseSampling)
{
  const occ::handle<Geom2d_Ellipse> anEllipse = new Geom2d_Ellipse(gp_Ax22d(), 10.0, 3.0);
  checkDeviation(anEllipse, 0.3, 4.0, 10, denseDeviation(anEllipse, 0.3, 4.0), 1.e-4);
}

//==================================================================================================

// Two arches of different height on opposite sides of chord.
TEST(GeomLib_ToolTest, ComputeDeviation_TwoUnequalArches_FindsTheHigherOne)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles(1)                                    = gp_Pnt2d(0.0, 0.0);
  aPoles(2)                                    = gp_Pnt2d(2.0, 5.0);
  aPoles(3)                                    = gp_Pnt2d(8.0, -9.0);
  aPoles(4)                                    = gp_Pnt2d(10.0, 0.0);
  const occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles);
  checkDeviation(aCurve, 0.0, 1.0, 10, denseDeviation(aCurve, 0.0, 1.0), 1.e-4);
}

//==================================================================================================

TEST(GeomLib_ToolTest, ComputeDeviation_CoincidentEnds_ReturnsNegativeValue)
{
  const occ::handle<Geom2d_Circle> aCircle = new Geom2d_Circle(gp_Ax22d(), 10.0);
  const Geom2dAdaptor_Curve        anAdaptor(aCircle);
  EXPECT_EQ(GeomLib_Tool::ComputeDeviation(anAdaptor, 0.0, 2.0 * M_PI, 5), -1.0);
  EXPECT_EQ(GeomLib_Tool::ComputeDeviation(anAdaptor, 0.0, 2.0 * M_PI, 1.0), -1.0);
}
