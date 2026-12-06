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
#include <gp_Lin2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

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
