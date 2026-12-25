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

#include <IntCurve_IntConicConic.hxx>
#include <ElCLib.hxx>
#include <IntRes2d_Domain.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Elips2d.hxx>
#include <gp_Lin2d.hxx>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace
{
// Indirect arc of a planar slot pocket loop and the line that starts at its last point.
// CDomain.Bsup rounds to the arc end + 1 ulp, which is exactly the computed contact.
constexpr double THE_SLOT_RADIUS     = 1.6500000000000128;
constexpr double THE_SLOT_ARC_FIRST  = 0.14999999999999653;
constexpr double THE_SLOT_ARC_LAST   = 0.89366905420891019;
constexpr double THE_SLOT_LINE_FIRST = 0.37911940693498947;
constexpr double THE_SLOT_LINE_LAST  = 2.5238771890448977;
constexpr double THE_SLOT_TOLERANCE  = 1.5e-7;

//==================================================================================================

void performSlotLineArc(IntCurve_IntConicConic& theIntersection,
                        const double            theArcLast,
                        const double            theLineFirst)
{
  const gp_Circ2d aCircle(gp_Ax22d(gp_Pnt2d(-2.2655437084278844, 1.0804449579940538),
                                   gp_Dir2d(0.98877107793604291, 0.14943813247359578),
                                   false),
                          THE_SLOT_RADIUS);
  const gp_Lin2d  aLine(gp_Pnt2d(-1.4302802839937812, -0.036593241386803754), gp_Dir2d(1., 0.));
  IntRes2d_Domain anArcDomain(ElCLib::Value(THE_SLOT_ARC_FIRST, aCircle),
                              THE_SLOT_ARC_FIRST,
                              0.,
                              ElCLib::Value(theArcLast, aCircle),
                              theArcLast,
                              0.);
  anArcDomain.SetEquivalentParameters(THE_SLOT_ARC_FIRST, THE_SLOT_ARC_FIRST + 2. * M_PI);
  const IntRes2d_Domain aLineDomain(ElCLib::Value(theLineFirst, aLine),
                                    theLineFirst,
                                    0.,
                                    ElCLib::Value(THE_SLOT_LINE_LAST, aLine),
                                    THE_SLOT_LINE_LAST,
                                    0.);
  theIntersection
    .Perform(aLine, aLineDomain, aCircle, anArcDomain, THE_SLOT_TOLERANCE, THE_SLOT_TOLERANCE);
}

//==================================================================================================

double ulpStep(double theValue, const int theCount)
{
  for (int i = 0; i < std::abs(theCount); ++i)
  {
    theValue = std::nextafter(theValue, theValue + theCount);
  }
  return theValue;
}

//==================================================================================================

// Line along X through the origin, from -3 to 3.
void makeLineThroughOrigin(gp_Lin2d& theLine, IntRes2d_Domain& theDomain)
{
  theLine   = gp_Lin2d(gp_Pnt2d(-3., 0.), gp_Dir2d(1., 0.));
  theDomain = IntRes2d_Domain(gp_Pnt2d(-3., 0.), 0., 1.e-9, gp_Pnt2d(3., 0.), 6., 1.e-9);
}

//==================================================================================================

// Intersects the line with a circle about the origin whose domain is [theFirst, theLast].
void performLineCircle(IntCurve_IntConicConic& theIntersection,
                       const double            theRadius,
                       const double            theFirst,
                       const double            theLast)
{
  gp_Lin2d        aLine;
  IntRes2d_Domain aLineDomain;
  makeLineThroughOrigin(aLine, aLineDomain);
  const gp_Circ2d       aCircle(gp_Ax22d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.), true), theRadius);
  const gp_Pnt2d        aStart(theRadius, 0.);
  const IntRes2d_Domain aCircleDomain(aStart, theFirst, 1.e-9, aStart, theLast, 1.e-9);
  theIntersection.Perform(aLine, aLineDomain, aCircle, aCircleDomain, 1.e-9, 1.e-9);
}

//==================================================================================================

// Intersects the line with a whole ellipse about the origin with a major radius of 2.
void performLineEllipse(IntCurve_IntConicConic& theIntersection, const double theMinorRadius)
{
  gp_Lin2d        aLine;
  IntRes2d_Domain aLineDomain;
  makeLineThroughOrigin(aLine, aLineDomain);
  const gp_Elips2d      anEllipse(gp_Ax22d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.), true),
                             2.,
                             theMinorRadius);
  const gp_Pnt2d        aStart(2., 0.);
  const IntRes2d_Domain anEllipseDomain(aStart, 0., 1.e-9, aStart, 2. * M_PI, 1.e-9);
  theIntersection.Perform(aLine, aLineDomain, anEllipse, anEllipseDomain, 1.e-9, 1.e-9);
}
} // namespace

//==================================================================================================

TEST(IntCurve_IntConicConicTest, LineArcJunctionPastRoundedDomainEndKeepsArcEndParameter)
{
  IntCurve_IntConicConic anIntersection;
  performSlotLineArc(anIntersection, THE_SLOT_ARC_LAST, THE_SLOT_LINE_FIRST);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbSegments(), 0);
  ASSERT_EQ(anIntersection.NbPoints(), 1);
  const IntRes2d_IntersectionPoint& aPoint = anIntersection.Point(1);
  EXPECT_EQ(aPoint.ParamOnSecond(), THE_SLOT_ARC_LAST);
  EXPECT_NEAR(aPoint.ParamOnFirst(), THE_SLOT_LINE_FIRST, THE_SLOT_TOLERANCE);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, LineArcJunctionUlpScanKeepsParametersInArcDomain)
{
  // Depending on the ulp shifts, the junction is reported once or not at all, but never
  // as another period image or away from the arc end.
  constexpr int THE_ULPS = 3;
  for (int anArcStep = -THE_ULPS; anArcStep <= THE_ULPS; ++anArcStep)
  {
    for (int aLineStep = -THE_ULPS; aLineStep <= THE_ULPS; ++aLineStep)
    {
      SCOPED_TRACE(::testing::Message() << "arc ulps " << anArcStep << " line ulps " << aLineStep);
      const double           anArcLast = ulpStep(THE_SLOT_ARC_LAST, anArcStep);
      IntCurve_IntConicConic anIntersection;
      performSlotLineArc(anIntersection, anArcLast, ulpStep(THE_SLOT_LINE_FIRST, aLineStep));
      ASSERT_TRUE(anIntersection.IsDone());
      EXPECT_EQ(anIntersection.NbSegments(), 0);
      EXPECT_LE(anIntersection.NbPoints(), 1);
      for (int anIndex = 1; anIndex <= anIntersection.NbPoints(); ++anIndex)
      {
        const double aParameter = anIntersection.Point(anIndex).ParamOnSecond();
        EXPECT_GE(aParameter, THE_SLOT_ARC_FIRST);
        EXPECT_LE(aParameter, anArcLast);
        EXPECT_NEAR(aParameter, anArcLast, 1.e-14);
      }
    }
  }
}

//==================================================================================================

// The domain of the circle is widened by its tolerance over the radius, which is infinite for a
// radius of zero and very large for a very small radius.
TEST(IntCurve_IntConicConicTest, LineCircle_ZeroOrTinyRadius_Returns)
{
  for (const double aRadius : {0., std::numeric_limits<double>::denorm_min(), 1.e-300, 1.e-20})
  {
    SCOPED_TRACE(testing::Message() << "radius " << aRadius);
    IntCurve_IntConicConic anIntersection;
    performLineCircle(anIntersection, aRadius, 0., 2. * M_PI);
    EXPECT_TRUE(anIntersection.IsDone());
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, LineEllipse_ZeroOrTinyMinorRadius_Returns)
{
  for (const double aMinorRadius : {0., 1.e-300})
  {
    SCOPED_TRACE(testing::Message() << "minor radius " << aMinorRadius);
    IntCurve_IntConicConic anIntersection;
    performLineEllipse(anIntersection, aMinorRadius);
    EXPECT_TRUE(anIntersection.IsDone());
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, LineCircle_InfiniteDomainParameter_Returns)
{
  const double anInfinity = std::numeric_limits<double>::infinity();

  IntCurve_IntConicConic aFirstInfinite;
  performLineCircle(aFirstInfinite, 1., -anInfinity, 2. * M_PI);
  EXPECT_TRUE(aFirstInfinite.IsDone());

  IntCurve_IntConicConic aLastInfinite;
  performLineCircle(aLastInfinite, 1., 0., anInfinity);
  EXPECT_TRUE(aLastInfinite.IsDone());
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CircleCircle_InfiniteDomainParameter_Returns)
{
  const gp_Circ2d       aCircle1(gp_Ax22d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.), true), 1.);
  const gp_Circ2d       aCircle2(gp_Ax22d(gp_Pnt2d(1., 0.), gp_Dir2d(1., 0.), true), 1.);
  const IntRes2d_Domain aDomain1(gp_Pnt2d(1., 0.), 0., 1.e-9, gp_Pnt2d(1., 0.), 2. * M_PI, 1.e-9);
  const IntRes2d_Domain aDomain2(gp_Pnt2d(2., 0.),
                                 -std::numeric_limits<double>::infinity(),
                                 1.e-9,
                                 gp_Pnt2d(2., 0.),
                                 2. * M_PI,
                                 1.e-9);

  IntCurve_IntConicConic anIntersection;
  anIntersection.Perform(aCircle1, aDomain1, aCircle2, aDomain2, 1.e-9, 1.e-9);
  EXPECT_TRUE(anIntersection.IsDone());
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, LineCircleAndLineEllipse_UnitSize_GiveTwoPoints)
{
  IntCurve_IntConicConic aCircleIntersection;
  performLineCircle(aCircleIntersection, 1., 0., 2. * M_PI);
  ASSERT_TRUE(aCircleIntersection.IsDone());
  EXPECT_EQ(aCircleIntersection.NbPoints(), 2);

  IntCurve_IntConicConic anEllipseIntersection;
  performLineEllipse(anEllipseIntersection, 1.);
  ASSERT_TRUE(anEllipseIntersection.IsDone());
  EXPECT_EQ(anEllipseIntersection.NbPoints(), 2);
}
