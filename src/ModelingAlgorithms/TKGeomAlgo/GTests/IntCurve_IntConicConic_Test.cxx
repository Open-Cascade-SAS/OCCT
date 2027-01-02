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
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dInt_GInter.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Ellipse.hxx>
#include <IntCurve_IConicTool.hxx>
#include <IntCurve_IntConicConic.hxx>
#include <IntCurve_IntImpConicParConic.hxx>
#include <IntCurve_PConic.hxx>
#include <IntImpParGen.hxx>
#include <IntRes2d_Domain.hxx>
#include <IntRes2d_IntersectionPoint.hxx>
#include <IntRes2d_IntersectionSegment.hxx>
#include <IntRes2d_Position.hxx>
#include <IntRes2d_Situation.hxx>
#include <IntRes2d_Transition.hxx>
#include <IntRes2d_TypeTrans.hxx>
#include <Precision.hxx>
#include <gp.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Elips2d.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

namespace
{
//==================================================================================================

// Returns full turn domain with X-axis point strictly inside.
IntRes2d_Domain fullCircleDomain(const gp_Circ2d& theCircle)
{
  const double    aFirst = .5 * M_PI;
  const double    aLast  = 2.5 * M_PI;
  IntRes2d_Domain aDomain(ElCLib::Value(aFirst, theCircle),
                          aFirst,
                          0,
                          ElCLib::Value(aLast, theCircle),
                          aLast,
                          0);
  aDomain.SetEquivalentParameters(0, 2 * M_PI);
  return aDomain;
}

// Indirect arc of a planar slot pocket loop and the line that starts at its last point.
// CDomain.Bsup rounds to the arc end + 1 ulp, which is exactly the computed contact.
constexpr double THE_SLOT_RADIUS     = 1.6500000000000128;
constexpr double THE_SLOT_ARC_FIRST  = 0.14999999999999653;
constexpr double THE_SLOT_ARC_LAST   = 0.89366905420891019;
constexpr double THE_SLOT_LINE_FIRST = 0.37911940693498947;
constexpr double THE_SLOT_LINE_LAST  = 2.5238771890448977;
constexpr double THE_SLOT_TOLERANCE  = 1.5e-7;

//==================================================================================================

// Performs slot line/arc intersection with given domain ends and zero end tolerances.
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

// Returns theValue moved by theCount ulps.
double ulpStep(double theValue, const int theCount)
{
  for (int i = 0; i < std::abs(theCount); ++i)
  {
    theValue = std::nextafter(theValue, theValue + theCount);
  }
  return theValue;
}

//! @param[in] theCircle circle carrying arc
//! @param[in] theFirst first parameter of arc
//! @param[in] theLast last parameter of arc
//! @return domain with one turn of equivalent parameters
//==================================================================================================

// Returns domain of circle arc with zero end tolerances and one turn of equivalent parameters.
IntRes2d_Domain arcDomain(const gp_Circ2d& theCircle, const double theFirst, const double theLast)
{
  IntRes2d_Domain aDomain(ElCLib::Value(theFirst, theCircle),
                          theFirst,
                          0.,
                          ElCLib::Value(theLast, theCircle),
                          theLast,
                          0.);
  aDomain.SetEquivalentParameters(theFirst, theFirst + 2. * M_PI);
  return aDomain;
}

//==================================================================================================

// Intersects two arcs of one circle for both senses and two X axes of second circle.
// Checks point count and total angular length of overlap segments.
void checkCoincidentArcs(const double theFirst1,
                         const double theLast1,
                         const double theFirst2,
                         const double theLast2,
                         const int    theNbPoints,
                         const double theOverlap)
{
  constexpr double THE_TOLERANCE = 1.e-10;
  const gp_Pnt2d   aCenter(7., -5.);
  const gp_Circ2d  aCircle1(gp_Ax22d(aCenter, gp_Dir2d(1., 0.), true), 4.);
  for (const bool isSameSense : {true, false})
  {
    for (const double aRotation : {0., 1.})
    {
      SCOPED_TRACE(::testing::Message() << "same sense " << isSameSense << " rotation " << aRotation
                                        << " arcs [" << theFirst1 << ", " << theLast1 << "] ["
                                        << theFirst2 << ", " << theLast2 << "]");
      const gp_Dir2d  aXDir2(std::cos(aRotation), std::sin(aRotation));
      const gp_Circ2d aCircle2(gp_Ax22d(aCenter, aXDir2, isSameSense), 4.);
      // Angle a of first frame is parameter a - rotation, negated for opposite sense.
      const double aFirst2 = isSameSense ? theFirst2 - aRotation : aRotation - theLast2;
      const double aLast2  = isSameSense ? theLast2 - aRotation : aRotation - theFirst2;
      const IntCurve_IntConicConic anIntersection(aCircle1,
                                                  arcDomain(aCircle1, theFirst1, theLast1),
                                                  aCircle2,
                                                  arcDomain(aCircle2, aFirst2, aLast2),
                                                  THE_TOLERANCE,
                                                  THE_TOLERANCE);
      ASSERT_TRUE(anIntersection.IsDone());
      EXPECT_EQ(anIntersection.NbPoints(), theNbPoints);
      EXPECT_EQ(anIntersection.NbSegments() > 0, theOverlap > 0.);
      const auto checkPoint = [&](const IntRes2d_IntersectionPoint& thePoint) {
        EXPECT_GE(thePoint.ParamOnFirst(), theFirst1);
        EXPECT_LE(thePoint.ParamOnFirst(), theLast1);
        EXPECT_GE(thePoint.ParamOnSecond(), aFirst2);
        EXPECT_LE(thePoint.ParamOnSecond(), aLast2);
        EXPECT_LT(ElCLib::Value(thePoint.ParamOnFirst(), aCircle1)
                    .Distance(ElCLib::Value(thePoint.ParamOnSecond(), aCircle2)),
                  1.e-12);
      };
      double aCovered1 = 0.;
      double aCovered2 = 0.;
      for (int anIndex = 1; anIndex <= anIntersection.NbSegments(); ++anIndex)
      {
        const IntRes2d_IntersectionSegment& aSegment = anIntersection.Segment(anIndex);
        ASSERT_TRUE(aSegment.HasFirstPoint());
        ASSERT_TRUE(aSegment.HasLastPoint());
        EXPECT_EQ(aSegment.IsOpposite(), !isSameSense);
        const IntRes2d_IntersectionPoint& aFirstPoint = aSegment.FirstPoint();
        const IntRes2d_IntersectionPoint& aLastPoint  = aSegment.LastPoint();
        checkPoint(aFirstPoint);
        checkPoint(aLastPoint);
        for (const IntRes2d_IntersectionPoint* aPoint : {&aFirstPoint, &aLastPoint})
        {
          EXPECT_TRUE(aPoint->ParamOnFirst() == theFirst1 || aPoint->ParamOnFirst() == theLast1
                      || aPoint->ParamOnSecond() == aFirst2 || aPoint->ParamOnSecond() == aLast2);
        }
        aCovered1 += aLastPoint.ParamOnFirst() - aFirstPoint.ParamOnFirst();
        aCovered2 += std::abs(aLastPoint.ParamOnSecond() - aFirstPoint.ParamOnSecond());
      }
      for (int anIndex = 1; anIndex <= anIntersection.NbPoints(); ++anIndex)
      {
        checkPoint(anIntersection.Point(anIndex));
      }
      EXPECT_NEAR(aCovered1, theOverlap, 1.e-12);
      EXPECT_NEAR(aCovered2, theOverlap, 1.e-12);
    }
  }
}

//==================================================================================================

// Intersects two arcs on same turn of one circle, for both senses.
// Checks exact ends of single overlap segment.
void checkExactOverlapEnds(const double theFirst1,
                           const double theLast1,
                           const double theFirst2,
                           const double theLast2,
                           const double theOverlapFirst,
                           const double theOverlapLast)
{
  const gp_Ax2d   anAxis(gp_Pnt2d(7., -5.), gp_Dir2d(1., 0.));
  const gp_Circ2d aCircle1(anAxis, 4.);
  for (const bool isSameSense : {true, false})
  {
    SCOPED_TRACE(::testing::Message()
                 << "same sense " << isSameSense << " arcs [" << theFirst1 << ", " << theLast1
                 << "] [" << theFirst2 << ", " << theLast2 << "]");
    // Angle a of first frame is parameter -a on circle of opposite sense.
    const double                 aSign = isSameSense ? 1. : -1.;
    const gp_Circ2d              aCircle2(anAxis, 4., isSameSense);
    const IntCurve_IntConicConic anIntersection(
      aCircle1,
      arcDomain(aCircle1, theFirst1, theLast1),
      aCircle2,
      arcDomain(aCircle2, isSameSense ? theFirst2 : -theLast2, isSameSense ? theLast2 : -theFirst2),
      1.e-10,
      1.e-10);
    ASSERT_TRUE(anIntersection.IsDone());
    EXPECT_EQ(anIntersection.NbPoints(), 0);
    ASSERT_EQ(anIntersection.NbSegments(), 1);
    const IntRes2d_IntersectionSegment& aSegment = anIntersection.Segment(1);
    EXPECT_EQ(aSegment.FirstPoint().ParamOnFirst(), theOverlapFirst);
    EXPECT_EQ(aSegment.LastPoint().ParamOnFirst(), theOverlapLast);
    EXPECT_EQ(aSegment.FirstPoint().ParamOnSecond(), aSign * theOverlapFirst);
    EXPECT_EQ(aSegment.LastPoint().ParamOnSecond(), aSign * theOverlapLast);
  }
}

//==================================================================================================

// Intersects arcs of two circles which meet at thePoint, on three turns, for both senses.
// Checks that single point is found with parameters inside both arcs.
void checkSharedEndContact(const gp_Circ2d& theCircle1,
                           const gp_Circ2d& theCircle2,
                           const gp_Pnt2d&  thePoint,
                           const double     theTolerance)
{
  constexpr double THE_ARC_LENGTH = .5;
  // Arc start relative to common point: arc starts at it, has it inside, ends at it.
  const std::array<double, 3> anOffsets = {0., -.5 * THE_ARC_LENGTH, -THE_ARC_LENGTH};
  for (const bool isReversed : {false, true})
  {
    const gp_Circ2d aCircle2 = isReversed ? theCircle2.Reversed() : theCircle2;
    const double    aParam1  = ElCLib::Parameter(theCircle1, thePoint);
    const double    aParam2  = ElCLib::Parameter(aCircle2, thePoint);
    for (const double anOffset1 : anOffsets)
    {
      for (const double anOffset2 : anOffsets)
      {
        for (const int aTurn : {-1, 0, 1})
        {
          SCOPED_TRACE(::testing::Message() << "reversed " << isReversed << " offsets " << anOffset1
                                            << " " << anOffset2 << " turn " << aTurn);
          const double    aFirst1 = aParam1 + anOffset1 - aTurn * 2. * M_PI;
          const double    aFirst2 = aParam2 + anOffset2 + aTurn * 2. * M_PI;
          const double    aLast1  = aFirst1 + THE_ARC_LENGTH;
          const double    aLast2  = aFirst2 + THE_ARC_LENGTH;
          IntRes2d_Domain aDomain1(ElCLib::Value(aFirst1, theCircle1),
                                   aFirst1,
                                   theTolerance,
                                   ElCLib::Value(aLast1, theCircle1),
                                   aLast1,
                                   theTolerance);
          aDomain1.SetEquivalentParameters(aFirst1, aFirst1 + 2. * M_PI);
          IntRes2d_Domain aDomain2(ElCLib::Value(aFirst2, aCircle2),
                                   aFirst2,
                                   theTolerance,
                                   ElCLib::Value(aLast2, aCircle2),
                                   aLast2,
                                   theTolerance);
          aDomain2.SetEquivalentParameters(aFirst2, aFirst2 + 2. * M_PI);
          const IntCurve_IntConicConic anIntersection(theCircle1,
                                                      aDomain1,
                                                      aCircle2,
                                                      aDomain2,
                                                      theTolerance,
                                                      theTolerance);
          ASSERT_TRUE(anIntersection.IsDone());
          EXPECT_EQ(anIntersection.NbSegments(), 0);
          ASSERT_EQ(anIntersection.NbPoints(), 1);
          const IntRes2d_IntersectionPoint& aPoint = anIntersection.Point(1);
          EXPECT_GE(aPoint.ParamOnFirst(), aFirst1);
          EXPECT_LE(aPoint.ParamOnFirst(), aLast1);
          EXPECT_GE(aPoint.ParamOnSecond(), aFirst2);
          EXPECT_LE(aPoint.ParamOnSecond(), aLast2);
          // Reported parameters may differ from common point by intersection tolerance.
          const double aDistance = 2. * theTolerance + 1.e-9;
          EXPECT_LT(ElCLib::Value(aPoint.ParamOnFirst(), theCircle1).Distance(thePoint), aDistance);
          EXPECT_LT(ElCLib::Value(aPoint.ParamOnSecond(), aCircle2).Distance(thePoint), aDistance);
        }
      }
    }
  }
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

TEST(IntCurve_IntConicConicTest, InternalTangencyIsIncludedAtZeroLocusTolerance)
{
  const gp_Circ2d aLarge(gp_Ax2d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2);
  for (const bool isReversed : {false, true})
  {
    gp_Circ2d aSmall(gp_Ax2d(gp_Pnt2d(1, 0), gp_Dir2d(1, 0)), 1);
    if (isReversed)
    {
      aSmall.Reverse();
    }
    for (const bool isSwapped : {false, true})
    {
      const gp_Circ2d&       aFirst        = isSwapped ? aSmall : aLarge;
      const gp_Circ2d&       aSecond       = isSwapped ? aLarge : aSmall;
      const IntRes2d_Domain  aFirstDomain  = fullCircleDomain(aFirst);
      const IntRes2d_Domain  aSecondDomain = fullCircleDomain(aSecond);
      IntCurve_IntConicConic anIntersection;
      anIntersection.Perform(aFirst, aFirstDomain, aSecond, aSecondDomain, 0, 0);
      ASSERT_TRUE(anIntersection.IsDone());
      ASSERT_EQ(anIntersection.NbPoints(), 1);
      EXPECT_EQ(anIntersection.NbSegments(), 0);
      const IntRes2d_IntersectionPoint& aPoint = anIntersection.Point(1);
      EXPECT_NEAR(aPoint.Value().X(), 2, 1.0e-12);
      EXPECT_NEAR(aPoint.Value().Y(), 0, 1.0e-12);
      EXPECT_GE(aPoint.ParamOnFirst(), aFirstDomain.FirstParameter());
      EXPECT_LE(aPoint.ParamOnFirst(), aFirstDomain.LastParameter());
      EXPECT_GE(aPoint.ParamOnSecond(), aSecondDomain.FirstParameter());
      EXPECT_LE(aPoint.ParamOnSecond(), aSecondDomain.LastParameter());
      EXPECT_LT(ElCLib::Value(aPoint.ParamOnFirst(), aFirst).Distance(aPoint.Value()), 1.0e-12);
      EXPECT_LT(ElCLib::Value(aPoint.ParamOnSecond(), aSecond).Distance(aPoint.Value()), 1.0e-12);
    }
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, NearbyNominalCircleRelationsPreserveIntersectionCounts)
{
  const gp_Circ2d             aLarge(gp_Ax2d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2);
  const std::array<double, 6> aDistances = {.875, 1, 1.125, 2.875, 3, 3.125};
  const std::array<int, 6>    aCounts    = {0, 1, 2, 2, 1, 0};
  for (size_t anIndex = 0; anIndex < aDistances.size(); ++anIndex)
  {
    const gp_Circ2d        aSmall(gp_Ax2d(gp_Pnt2d(aDistances[anIndex], 0), gp_Dir2d(1, 0)), 1);
    IntCurve_IntConicConic anIntersection;
    anIntersection
      .Perform(aLarge, fullCircleDomain(aLarge), aSmall, fullCircleDomain(aSmall), 0, 0);
    ASSERT_TRUE(anIntersection.IsDone());
    EXPECT_EQ(anIntersection.NbPoints(), aCounts[anIndex]) << aDistances[anIndex];
    EXPECT_EQ(anIntersection.NbSegments(), 0);
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, ClosedInternalToleranceBoundaryIsNotDropped)
{
  const gp_Circ2d        aLarge(gp_Ax2d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2);
  const gp_Circ2d        aSmall(gp_Ax2d(gp_Pnt2d(.875, 0), gp_Dir2d(1, 0)), 1);
  IntCurve_IntConicConic anIntersection;
  anIntersection
    .Perform(aLarge, fullCircleDomain(aLarge), aSmall, fullCircleDomain(aSmall), .125, .125);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_FALSE(anIntersection.IsEmpty());
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CoincidentQuarterArcsKeepSharedEndpoint)
{
  const double          aQuarter = M_PI / 2;
  const gp_Circ2d       aFirst(gp_Ax2d(gp_Pnt2d(10, 2), gp_Dir2d(0, -1)), 2);
  const gp_Circ2d       aSecond(gp_Ax2d(gp_Pnt2d(10, 2), gp_Dir2d(1, 0)), 2);
  const IntRes2d_Domain aFirstDomain(ElCLib::Value(0, aFirst),
                                     0,
                                     1e-10,
                                     ElCLib::Value(aQuarter, aFirst),
                                     aQuarter,
                                     1e-10);
  const IntRes2d_Domain aSecondDomain(ElCLib::Value(0, aSecond),
                                      0,
                                      1e-10,
                                      ElCLib::Value(aQuarter, aSecond),
                                      aQuarter,
                                      1e-10);
  for (const bool isSwapped : {false, true})
  {
    IntCurve_IntConicConic anIntersection;
    anIntersection.Perform(isSwapped ? aSecond : aFirst,
                           isSwapped ? aSecondDomain : aFirstDomain,
                           isSwapped ? aFirst : aSecond,
                           isSwapped ? aFirstDomain : aSecondDomain,
                           0,
                           0);
    ASSERT_TRUE(anIntersection.IsDone());
    ASSERT_EQ(anIntersection.NbPoints(), 1);
    EXPECT_EQ(anIntersection.NbSegments(), 0);
    const IntRes2d_IntersectionPoint& aPoint = anIntersection.Point(1);
    EXPECT_NEAR(aPoint.Value().Distance(gp_Pnt2d(12, 2)), 0, 1e-10);
    EXPECT_NEAR(aPoint.ParamOnFirst(), isSwapped ? 0 : aQuarter, 1e-14);
    EXPECT_NEAR(aPoint.ParamOnSecond(), isSwapped ? aQuarter : 0, 1e-14);
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, ComplementaryCircleEllipseArcsKeepEndpointContacts)
{
  const gp_Pnt2d            aCenter(.24000000000000002, .085000000000000006);
  const Geom2dAdaptor_Curve aLeft(
    new Geom2d_Circle(gp_Ax2d(aCenter, gp_Dir2d(1., 0.)), .012500000000000001),
    6.7831853071795702,
    9.9247779607693634);
  const occ::handle<Geom2d_Ellipse> anEllipse =
    new Geom2d_Ellipse(gp_Ax2d(aCenter, gp_Dir2d(0., 1.)),
                       .012500000000000004,
                       .012500000000000001);
  const Geom2dAdaptor_Curve aRight(anEllipse, 8.3539816339744668, 11.49557428756426);
  const Geom2dInt_GInter    anIntersector(aLeft, aRight, 1.e-7, 1.e-7);
  ASSERT_TRUE(anIntersector.IsDone());
  EXPECT_EQ(anIntersector.NbSegments(), 0);
  const Geom2dAdaptor_Curve anOverlap(anEllipse, 8.3539816339744668 - 1.e-6, 11.49557428756426);
  const Geom2dAdaptor_Curve aCompleteLeft(aLeft.Curve(), 0., 2. * M_PI);
  const Geom2dAdaptor_Curve aCompleteRight(anEllipse, 0., 2. * M_PI);
  const Geom2dInt_GInter    anOverlapIntersection(aLeft, anOverlap, 1.e-7, 1.e-7);
  ASSERT_TRUE(anOverlapIntersection.IsDone());
  EXPECT_GT(anOverlapIntersection.NbSegments(), 0);
  const Geom2dInt_GInter aCompleteIntersection(aCompleteLeft, aCompleteRight, 1.e-7, 1.e-7);
  ASSERT_TRUE(aCompleteIntersection.IsDone());
  EXPECT_GT(aCompleteIntersection.NbSegments(), 0);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, ComplementaryEllipseArcsKeepPeriodicEndpointOrder)
{
  const occ::handle<Geom2d_Ellipse> anEllipse = new Geom2d_Ellipse(
    gp_Ax2d(gp_Pnt2d(.038100000000152401, .038686740000154804), gp_Dir2d(0., 1.)),
    .0079375000000317629,
    .0079375000000317612,
    false);
  const Geom2dAdaptor_Curve aLeft(anEllipse, 1.0707963267949185, 4.212388980384687);
  const Geom2dAdaptor_Curve aRight(anEllipse, 10.495574287564274, 13.637166941154089);
  const Geom2dInt_GInter    anIntersector(aLeft, aRight, 1.e-7, 1.e-7);
  ASSERT_TRUE(anIntersector.IsDone());
  EXPECT_EQ(anIntersector.NbSegments(), 0);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, EllipseCircleJoinKeepsOneDeclaredEndpointContact)
{
  const gp_Pnt2d            aCenter(.25473025000101901, .1629092500006516);
  const Geom2dAdaptor_Curve aLeft(new Geom2d_Ellipse(gp_Ax2d(aCenter, gp_Dir2d(0., 1.)),
                                                     .015279370000061103,
                                                     .015279370000061099),
                                  1.0707963267948948,
                                  1.3663068907305191);
  const Geom2dAdaptor_Curve aRight(
    new Geom2d_Circle(gp_Ax2d(aCenter, gp_Dir2d(1., 0.)), .015279370000061099),
    5.7831853071796013,
    8.9247779607693776);
  const Geom2dInt_GInter anIntersector(aLeft, aRight, 1.e-7, 1.e-7);
  ASSERT_TRUE(anIntersector.IsDone());
  EXPECT_EQ(anIntersector.NbSegments(), 0);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, ClosedProjectionKeepsOriginalCandidateInterval)
{
  const gp_Pnt2d            aCenter(.25473025000101901, .1629092500006516);
  const IntCurve_IConicTool anImplicit(
    gp_Circ2d(gp_Ax2d(aCenter, gp_Dir2d(1., 0.)), .015279370000061099));
  const IntCurve_PConic aParametric(
    gp_Elips2d(gp_Ax2d(aCenter, gp_Dir2d(0., 1.)), .015279370000061103, .015279370000061099));
  const IntCurve_IntImpConicParConic anIntersection;
  for (const int aTurn : {-4, 0, 4})
  {
    const double         aFirst = 1.0707963267948948 + aTurn * (2. * M_PI);
    const double         aLast  = 1.3663068907305191 + aTurn * (2. * M_PI);
    const gp_Elips2d     anEllipse(gp_Ax2d(aCenter, gp_Dir2d(0., 1.)),
                               .015279370000061103,
                               .015279370000061099);
    const Geom2d_Ellipse aCurve(anEllipse);
    IntRes2d_Domain aDomain(aCurve.EvalD0(aFirst), aFirst, 0., aCurve.EvalD0(aLast), aLast, 0.);
    aDomain.SetEquivalentParameters(aFirst, aFirst + 2. * M_PI);
    gp_Pnt2d aPoint;
    EXPECT_EQ(
      anIntersection
        .FindV(8.9247779607693776, aPoint, anImplicit, aParametric, aDomain, aFirst, aFirst, 1.e-7),
      aFirst);
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, ClosedProjectionKeepsTheSelectedPeriodicTurn)
{
  const gp_Ax2d                     anAxis(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.));
  const IntCurve_IConicTool         anImplicit(gp_Circ2d(anAxis, 1.));
  const IntCurve_PConic             aParametric(gp_Elips2d(anAxis, 1., 1.));
  const occ::handle<Geom2d_Ellipse> anEllipse = new Geom2d_Ellipse(gp_Elips2d(anAxis, 1., 1.));
  IntRes2d_Domain                   aDomain(anEllipse->EvalD0(-8. * M_PI),
                          -8. * M_PI,
                          0.,
                          anEllipse->EvalD0(8. * M_PI),
                          8. * M_PI,
                          0.);
  aDomain.SetEquivalentParameters(0., 2. * M_PI);
  const IntCurve_IntImpConicParConic anIntersection;
  for (const int aTurn : {-3, -1, 1, 3})
  {
    const double aShift = aTurn * (2. * M_PI);
    gp_Pnt2d     aPoint;
    const double aParameter =
      anIntersection
        .FindV(.5, aPoint, anImplicit, aParametric, aDomain, aShift + .25, aShift + .75, 1.e-7);
    EXPECT_GE(aParameter, aShift + .25);
    EXPECT_LE(aParameter, aShift + .75);
    EXPECT_NEAR(aParameter, aShift + .5, 1.e-14);
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, ExplicitNormalizationKeepsDomainAndSelectedIntervalSemantics)
{
  const gp_Circ2d       aCircle(gp_Ax2d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.)), 1.);
  const IntRes2d_Domain aDomain = fullCircleDomain(aCircle);
  for (const double aValue : {-20., -2., .5, 2., 8., 20.})
  {
    double aParameter = aValue;
    EXPECT_EQ(IntImpParGen::NormalizeOnDomain(aParameter, aDomain),
              IntImpParGen::NormalizeOnDomain(aValue,
                                              aDomain,
                                              aDomain.FirstParameter(),
                                              aDomain.LastParameter()));
    EXPECT_EQ(aParameter, aValue);
  }
  EXPECT_DOUBLE_EQ(IntImpParGen::NormalizeOnDomain(.5, aDomain, 2. * M_PI + .25, 2. * M_PI + .75),
                   2. * M_PI + .5);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CoincidentCirclePositiveToleranceRetainsPointReduction)
{
  const double    aPeriod = 2. * M_PI;
  const gp_Circ2d aCircle(gp_Ax2d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.)), 1.);
  const auto      domain = [&](const double theFirst, const double theLast) {
    IntRes2d_Domain aDomain(ElCLib::Value(theFirst, aCircle),
                            theFirst,
                            0.,
                            ElCLib::Value(theLast, aCircle),
                            theLast,
                            0.);
    aDomain.SetEquivalentParameters(0., aPeriod);
    return aDomain;
  };
  // Arcs overlap by one rounding step of parameter at angle 0.
  const IntCurve_IntConicConic anIntersection(aCircle,
                                              domain(-1., 0.),
                                              aCircle,
                                              domain(std::nextafter(aPeriod, 0.), aPeriod + .25),
                                              1.e-7,
                                              1.e-7);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbSegments(), 0);
  EXPECT_EQ(anIntersection.NbPoints(), 1);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, ClosedProjectionClipsOnTheNearestPeriodicBranch)
{
  const gp_Elips2d          anEllipse(gp_Ax2d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.)), 120., 90.);
  const IntCurve_IConicTool anImplicit(anEllipse);
  const IntCurve_PConic     aParametric(anEllipse);
  const IntCurve_IntImpConicParConic anIntersection;
  const double                       aPeriod = 2. * M_PI;
  IntRes2d_Domain                    aDomain(ElCLib::Value(0., anEllipse),
                          0.,
                          0.,
                          ElCLib::Value(aPeriod, anEllipse),
                          aPeriod,
                          0.);
  aDomain.SetEquivalentParameters(0., aPeriod);
  for (const int aTurn : {-3, 0, 3})
  {
    const double aShift = aTurn * aPeriod;
    const double aFirst = std::nextafter(aShift, aShift + M_PI);
    const double aLast  = std::nextafter(aShift + aPeriod, aShift + M_PI);
    gp_Pnt2d     aPoint;
    EXPECT_DOUBLE_EQ(
      anIntersection
        .FindV(aPeriod, aPoint, anImplicit, aParametric, aDomain, aFirst, aShift + M_PI, 0.),
      aFirst);
    EXPECT_DOUBLE_EQ(
      anIntersection.FindV(0., aPoint, anImplicit, aParametric, aDomain, aShift + M_PI, aLast, 0.),
      aLast);
    EXPECT_DOUBLE_EQ(
      anIntersection.FindV(0., aPoint, anImplicit, aParametric, aDomain, aLast, aShift + M_PI, 0.),
      aLast);
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, ComplementaryEllipseArcsKeepEndpointCorrespondence)
{
  const gp_Elips2d anEllipse(gp_Ax2d(gp_Pnt2d(162., 144.), gp_Dir2d(6.123233995736766e-17, 1.)),
                             120.,
                             89.999999999999901);
  const occ::handle<Geom2d_Ellipse> aCurve = new Geom2d_Ellipse(anEllipse);
  const Geom2dAdaptor_Curve         aLeft(aCurve, M_PI, 2. * M_PI);
  const Geom2dAdaptor_Curve         aRight(aCurve, 4.5924254968025699e-17, M_PI);
  for (const double aTolerance : {0., .01})
  {
    const Geom2dInt_GInter anIntersection(aLeft, aRight, aTolerance, aTolerance);
    ASSERT_TRUE(anIntersection.IsDone());
    EXPECT_EQ(anIntersection.NbSegments(), 0);
    ASSERT_EQ(anIntersection.NbPoints(), 2);
    for (int anIndex = 1; anIndex <= anIntersection.NbPoints(); ++anIndex)
    {
      const IntRes2d_IntersectionPoint& aPoint = anIntersection.Point(anIndex);
      EXPECT_LT(aLeft.EvalD0(aPoint.ParamOnFirst()).Distance(aRight.EvalD0(aPoint.ParamOnSecond())),
                1.e-10);
    }
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, PeriodicEllipseProjectionRetainsOverlapAndFullPeriods)
{
  const gp_Elips2d                  anEllipse(gp_Ax2d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.)), 4., 2.);
  const occ::handle<Geom2d_Ellipse> aCurve = new Geom2d_Ellipse(anEllipse);
  const Geom2dAdaptor_Curve         aLeft(aCurve, 0., 2. * M_PI);
  for (const bool isFull : {false, true})
  {
    const double              aFirst = isFull ? 0. : .25 * M_PI;
    const double              aLast  = isFull ? 2. * M_PI : .75 * M_PI;
    const Geom2dAdaptor_Curve aRight(aCurve, aFirst, aLast);
    const Geom2dInt_GInter    anIntersection(aLeft, aRight, 0., 0.);
    ASSERT_TRUE(anIntersection.IsDone());
    ASSERT_GT(anIntersection.NbSegments(), 0);
    double aCovered = 0.;
    for (int anIndex = 1; anIndex <= anIntersection.NbSegments(); ++anIndex)
    {
      const IntRes2d_IntersectionSegment& aSegment = anIntersection.Segment(anIndex);
      ASSERT_TRUE(aSegment.HasFirstPoint());
      ASSERT_TRUE(aSegment.HasLastPoint());
      const IntRes2d_IntersectionPoint& aFirstPoint = aSegment.FirstPoint();
      const IntRes2d_IntersectionPoint& aLastPoint  = aSegment.LastPoint();
      aCovered += std::abs(aLastPoint.ParamOnSecond() - aFirstPoint.ParamOnSecond());
      for (const IntRes2d_IntersectionPoint* aPoint : {&aFirstPoint, &aLastPoint})
      {
        EXPECT_LT(
          aLeft.EvalD0(aPoint->ParamOnFirst()).Distance(aRight.EvalD0(aPoint->ParamOnSecond())),
          1.e-12);
      }
    }
    EXPECT_NEAR(aCovered, aLast - aFirst, 1.e-12);
  }
}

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

TEST(IntCurve_IntConicConicTest, CoincidentNestedArcsKeepInnerArcForBothSenses)
{
  checkCoincidentArcs(-.8, .8, -.4, .4, 0, .8);
  checkCoincidentArcs(-.4, .4, -.8, .8, 0, .8);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CoincidentArcsAcrossSeamKeepOverlap)
{
  // Second arc [6, 6.9] is [6 - 2*PI, 6.9 - 2*PI] on turn of first arc.
  checkCoincidentArcs(-.6, .4, 6., 6.9, 0, 2. * M_PI + .4 - 6.);
  checkCoincidentArcs(5.5, 7., -.5, .3, 0, .8);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CoincidentArcsWithPartialOverlapKeepCommonPart)
{
  checkCoincidentArcs(.2, 1.5, 1., 2.5, 0, .5);
  checkCoincidentArcs(-1.5, -.2, -.5, 1., 0, .3);
  // Arc [2.5, 4] leaves first arc at 3 and enters it again at -3 + 2*PI.
  checkCoincidentArcs(-3., 3., 2.5, 4., 0, 7.5 - 2. * M_PI);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CoincidentArcsTouchingAtOneEndGiveOnePoint)
{
  checkCoincidentArcs(-1., -.25, -.25, .5, 1, 0.);
  checkCoincidentArcs(-1., 0., 0., .5, 1, 0.);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CoincidentFullCircleAndArcKeepWholeArc)
{
  checkCoincidentArcs(0., 2. * M_PI, 1., 2., 0, 1.);
  checkCoincidentArcs(0., 2. * M_PI, -2., -1., 0, 1.);
  checkCoincidentArcs(-2., -1., 0., 2. * M_PI, 0, 1.);
  // Arc across bounds of full circle domain is cut there into two segments.
  checkCoincidentArcs(0., 2. * M_PI, -.4, .4, 0, .8);
  checkCoincidentArcs(-.4, .4, 0., 2. * M_PI, 0, .8);
  checkCoincidentArcs(0., 2. * M_PI, 0., 2. * M_PI, 0, 2. * M_PI);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, DisjointCoincidentArcsGiveNothing)
{
  checkCoincidentArcs(-1., -.5, .5, 1., 0, 0.);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CoincidentArcSegmentEndsAreExactArcBounds)
{
  // Nested arcs, both orders.
  checkExactOverlapEnds(-.8, .8, -.4, .4, -.4, .4);
  checkExactOverlapEnds(-.4, .4, -.8, .8, -.4, .4);
  // One shared bound.
  checkExactOverlapEnds(-.8, .4, -.4, .4, -.4, .4);
  // Partial overlap.
  checkExactOverlapEnds(.2, 1.5, 1., 2.5, 1., 1.5);
  checkExactOverlapEnds(-1.5, -.2, -.5, 1., -.5, -.2);
  // Both arcs cross angle 2*PI on same turn.
  checkExactOverlapEnds(5.5, 7., 5.9, 6.5, 5.9, 6.5);
  checkExactOverlapEnds(5.5, 6.4, 5.9, 7., 5.9, 6.4);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CoincidentArcsOnDifferentTurnsKeepOwnBoundExact)
{
  // Second arc [6, 6.9] starts inside first arc one turn later and ends outside it.
  const gp_Ax2d   anAxis(gp_Pnt2d(7., -5.), gp_Dir2d(1., 0.));
  const gp_Circ2d aCircle1(anAxis, 4.);
  for (const bool isSameSense : {true, false})
  {
    SCOPED_TRACE(::testing::Message() << "same sense " << isSameSense);
    const gp_Circ2d              aCircle2(anAxis, 4., isSameSense);
    const double                 aStart2 = isSameSense ? 6. : -6.;
    const IntCurve_IntConicConic anIntersection(
      aCircle1,
      arcDomain(aCircle1, -.6, .4),
      aCircle2,
      arcDomain(aCircle2, isSameSense ? 6. : -6.9, isSameSense ? 6.9 : -6.),
      1.e-10,
      1.e-10);
    ASSERT_TRUE(anIntersection.IsDone());
    EXPECT_EQ(anIntersection.NbPoints(), 0);
    ASSERT_EQ(anIntersection.NbSegments(), 1);
    const IntRes2d_IntersectionSegment& aSegment = anIntersection.Segment(1);
    EXPECT_EQ(aSegment.FirstPoint().ParamOnSecond(), aStart2);
    EXPECT_EQ(aSegment.LastPoint().ParamOnFirst(), .4);
    EXPECT_NEAR(aSegment.FirstPoint().ParamOnFirst(), 6. - 2. * M_PI, 1.e-14);
    EXPECT_NEAR(aSegment.LastPoint().ParamOnSecond(),
                isSameSense ? .4 + 2. * M_PI : -.4 - 2. * M_PI,
                1.e-14);
  }
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, CrossingCircleArcsSharingEndPointKeepIt)
{
  // Circles of radius 2 with centers 3 apart cross at (1.5, +-sqrt(1.75)).
  const gp_Circ2d aCircle1(gp_Ax2d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.)), 2.);
  const gp_Circ2d aCircle2(gp_Ax2d(gp_Pnt2d(3., 0.), gp_Dir2d(0., 1.)), 2.);
  const gp_Pnt2d  aPoint(1.5, std::sqrt(1.75));
  checkSharedEndContact(aCircle1, aCircle2, aPoint, 0.);
  checkSharedEndContact(aCircle1, aCircle2, aPoint, 1.e-7);
  checkSharedEndContact(aCircle2, aCircle1, aPoint, 1.e-7);
}

//==================================================================================================

TEST(IntCurve_IntConicConicTest, TangentCircleArcsSharingEndPointKeepIt)
{
  // Contact point (2, 0) has parameter 0 on first circle.
  const gp_Circ2d aCircle(gp_Ax2d(gp_Pnt2d(0., 0.), gp_Dir2d(1., 0.)), 2.);
  const gp_Circ2d anOuter(gp_Ax2d(gp_Pnt2d(4., 0.), gp_Dir2d(1., 0.)), 2.);
  const gp_Circ2d anInner(gp_Ax2d(gp_Pnt2d(1., 0.), gp_Dir2d(0., 1.)), 1.);
  const gp_Pnt2d  aPoint(2., 0.);
  checkSharedEndContact(aCircle, anOuter, aPoint, 0.);
  checkSharedEndContact(aCircle, anInner, aPoint, 0.);
  checkSharedEndContact(anInner, aCircle, aPoint, 0.);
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
