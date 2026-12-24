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

#include <Extrema_POnCurv.hxx>
#include <Geom_BSplineCurve.hxx>
#include <GeomAPI_ExtremaCurveCurve.hxx>
#include <NCollection_Array1.hxx>
#include <Extrema_ExtCC.hxx>
#include <Extrema_ExtCC2d.hxx>
#include <Extrema_POnCurv2d.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <NCollection_DynamicArray.hxx>
#include <Precision.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_Line.hxx>
#include <Geom_Parabola.hxx>
#include <Geom_Hyperbola.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <GeomConvert.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
GeomAdaptor_Curve coaxialArc(const gp_Ax2& theAxes,
                             const double  theHeight,
                             const double  theRadius,
                             const double  theU0,
                             const double  theU1)
{
  gp_Ax2 anAxes = theAxes;
  anAxes.Translate(gp_Vec(theAxes.Direction()) * theHeight);
  return GeomAdaptor_Curve(new Geom_Circle(gp_Circ(anAxes, theRadius)), theU0, theU1);
}

double minDistance(const Extrema_ExtCC& theExt)
{
  double aMin = RealLast();
  for (int i = 1; i <= theExt.NbExt(); ++i)
  {
    aMin = std::min(aMin, std::sqrt(theExt.SquareDistance(i)));
  }
  return aMin;
}
} // namespace

TEST(Extrema_ExtCC_Test, CoaxialCirclesInTwoPlanes_Parallel)
{
  const gp_Ax2            anAxes(gp_Pnt(3, -2, 7), gp_Dir(1, 2, 2), gp_Dir(2, 1, -2));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 2.0 * M_PI);
  const GeomAdaptor_Curve aC2 = coaxialArc(anAxes, 1.0, 10.0, 0.0, 2.0 * M_PI);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_TRUE(anExt.IsParallel());
  ASSERT_EQ(anExt.NbExt(), 1);
  EXPECT_NEAR(minDistance(anExt), 1.0, 1.0e-12);
}

TEST(Extrema_ExtCC_Test, CoaxialCirclesOfTwoRadiiInTwoPlanes_Parallel)
{
  const gp_Ax2            anAxes(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 2.0 * M_PI);
  const GeomAdaptor_Curve aC2 = coaxialArc(anAxes, 5.0, 12.0, 0.0, 2.0 * M_PI);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_TRUE(anExt.IsParallel());
  EXPECT_NEAR(minDistance(anExt), std::sqrt(29.0), 1.0e-12);
}

TEST(Extrema_ExtCC_Test, CoaxialArcsWithCommonRangeInTwoPlanes_Parallel)
{
  const gp_Ax2            anAxes(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 2.0);
  const GeomAdaptor_Curve aC2 = coaxialArc(anAxes, 1.0, 10.0, 1.0, 3.0);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_TRUE(anExt.IsParallel());
  EXPECT_NEAR(minDistance(anExt), 1.0, 1.0e-12);
}

TEST(Extrema_ExtCC_Test, CoaxialArcsOfOppositeAxesInTwoPlanes_Parallel)
{
  const gp_Ax2            anAxes(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const gp_Ax2            aReversed(gp_Pnt(0, 0, 0), gp_Dir(0, 0, -1), gp_Dir(1, 0, 0));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 2.0);
  const GeomAdaptor_Curve aC2 =
    coaxialArc(aReversed, -1.0, 10.0, -3.0 + 2.0 * M_PI, -1.0 + 2.0 * M_PI);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_TRUE(anExt.IsParallel());
  EXPECT_NEAR(minDistance(anExt), 1.0, 1.0e-12);
}

TEST(Extrema_ExtCC_Test, CoaxialArcsWithoutCommonRangeInTwoPlanes_FacingEnds)
{
  const gp_Ax2            anAxes(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const GeomAdaptor_Curve aC1 = coaxialArc(anAxes, 0.0, 10.0, 0.0, 1.0);
  const GeomAdaptor_Curve aC2 = coaxialArc(anAxes, 1.0, 10.0, 2.0, 3.0);

  Extrema_ExtCC anExt(aC1, aC2);
  ASSERT_TRUE(anExt.IsDone());
  EXPECT_FALSE(anExt.IsParallel());
  ASSERT_GE(anExt.NbExt(), 1);
  // The facing ends at angles 1 and 2 are the nearest pair.
  EXPECT_NEAR(minDistance(anExt), std::sqrt(1.0 + 200.0 * (1.0 - std::cos(1.0))), 1.0e-7);
}

namespace
{
//==================================================================================================

occ::handle<Geom_BSplineCurve> makeExtCCSpline(const NCollection_Array1<gp_Pnt>& thePoles,
                                               const int                         theDegree)
{
  const int                  aNbKnots = thePoles.Length() - theDegree + 1;
  NCollection_Array1<double> aKnots(1, aNbKnots);
  NCollection_Array1<int>    aMults(1, aNbKnots);
  aMults.Init(1);
  aMults(1) = aMults(aNbKnots) = theDegree + 1;
  for (int anIndex = 1; anIndex <= aNbKnots; ++anIndex)
  {
    aKnots(anIndex) = anIndex - 1.0;
  }
  return new Geom_BSplineCurve(thePoles, aKnots, aMults, theDegree);
}

//==================================================================================================

// Quadratic C1 wave on [0, 10] with three equal lowest points at x = 1, 5, 9.
occ::handle<Geom_BSplineCurve> makeExtCCWave()
{
  NCollection_Array1<gp_Pnt> aPoles(1, 7);
  aPoles(1) = gp_Pnt(0.0, 1.0, 0.0);
  aPoles(2) = gp_Pnt(1.0, -1.0, 0.0);
  aPoles(3) = gp_Pnt(3.0, 3.0, 0.0);
  aPoles(4) = gp_Pnt(5.0, -1.0, 0.0);
  aPoles(5) = gp_Pnt(7.0, 3.0, 0.0);
  aPoles(6) = gp_Pnt(9.0, -1.0, 0.0);
  aPoles(7) = gp_Pnt(10.0, 1.0, 0.0);
  return makeExtCCSpline(aPoles, 2);
}

//==================================================================================================

// Straight cubic B-spline from theStart to theEnd with two knot spans.
occ::handle<Geom_BSplineCurve> makeExtCCSegment(const gp_Pnt& theStart, const gp_Pnt& theEnd)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  const double               aRatios[5] = {0.0, 1.0 / 6.0, 0.5, 5.0 / 6.0, 1.0};
  for (int anIndex = 0; anIndex < 5; ++anIndex)
  {
    aPoles(anIndex + 1) =
      gp_Pnt(theStart.XYZ() * (1.0 - aRatios[anIndex]) + theEnd.XYZ() * aRatios[anIndex]);
  }
  return makeExtCCSpline(aPoles, 3);
}
} // namespace

//==================================================================================================

TEST(Extrema_ExtCC_Test, BSplineWaveAndLine_ReportsAllEqualMinima)
{
  const occ::handle<Geom_BSplineCurve> aWave = makeExtCCWave();
  const occ::handle<Geom_BSplineCurve> aLine =
    makeExtCCSegment(gp_Pnt(0.0, -2.0, 0.0), gp_Pnt(10.0, -2.0, 0.0));
  const GeomAPI_ExtremaCurveCurve anExtrema(aWave, aLine);
  ASSERT_EQ(anExtrema.NbExtrema(), 3);
  EXPECT_FALSE(anExtrema.Extrema().IsParallel());

  double anX[3] = {};
  for (int anIndex = 1; anIndex <= 3; ++anIndex)
  {
    EXPECT_NEAR(anExtrema.Distance(anIndex), 2.0, 1.e-7);
    gp_Pnt aPoint1, aPoint2;
    anExtrema.Points(anIndex, aPoint1, aPoint2);
    EXPECT_NEAR(aPoint1.Distance(aPoint2), anExtrema.Distance(anIndex), 1.e-7);
    anX[anIndex - 1] = aPoint1.X();
  }
  std::sort(anX, anX + 3);
  EXPECT_NEAR(anX[0], 1.0, 1.e-3);
  EXPECT_NEAR(anX[1], 5.0, 1.e-3);
  EXPECT_NEAR(anX[2], 9.0, 1.e-3);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, BSplineWaveAndLine_SingleSolutionMode_ReturnsOneMinimum)
{
  const GeomAdaptor_Curve aWave(makeExtCCWave());
  const GeomAdaptor_Curve aLine(makeExtCCSegment(gp_Pnt(0.0, -2.0, 0.0), gp_Pnt(10.0, -2.0, 0.0)));
  Extrema_ExtCC           anExtrema;
  anExtrema.SetCurve(1, aWave);
  anExtrema.SetCurve(2, aLine);
  anExtrema.SetSingleSolutionFlag(true);
  anExtrema.Perform();
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 1);
  EXPECT_NEAR(anExtrema.SquareDistance(1), 4.0, 1.e-7);
  Extrema_POnCurv aPoint1, aPoint2;
  anExtrema.Points(1, aPoint1, aPoint2);
  const double anX = aPoint1.Value().X();
  EXPECT_LE(std::min({std::abs(anX - 1.0), std::abs(anX - 5.0), std::abs(anX - 9.0)}), 1.e-3);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, ParallelBSplineSegments_PartlyOverlapping_IsParallel)
{
  const GeomAPI_ExtremaCurveCurve anExtrema(
    makeExtCCSegment(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0)),
    makeExtCCSegment(gp_Pnt(5.0, 3.0, 0.0), gp_Pnt(15.0, 3.0, 0.0)));
  EXPECT_TRUE(anExtrema.Extrema().IsParallel());
  EXPECT_NEAR(anExtrema.LowerDistance(), 3.0, 1.e-7);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, TranslatedBSplineWaves_IsParallel)
{
  const occ::handle<Geom_BSplineCurve> aFirst  = makeExtCCWave();
  occ::handle<Geom_BSplineCurve>       aSecond = makeExtCCWave();
  aSecond->Translate(gp_Vec(0.0, 0.0, 2.5));
  const GeomAPI_ExtremaCurveCurve anExtrema(aFirst, aSecond);
  EXPECT_TRUE(anExtrema.Extrema().IsParallel());
  EXPECT_NEAR(anExtrema.LowerDistance(), 2.5, 1.e-7);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, OverlappingPartsOfOneBSpline_ZeroDistance)
{
  const occ::handle<Geom_BSplineCurve> aWave = makeExtCCWave();
  const GeomAdaptor_Curve              aFirst(aWave, 0.0, 3.0);
  const GeomAdaptor_Curve              aSecond(aWave, 2.0, 5.0);
  Extrema_ExtCC                        anExtrema(aFirst, aSecond);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_GE(anExtrema.NbExt(), 1);
  for (int anIndex = 1; anIndex <= anExtrema.NbExt(); ++anIndex)
  {
    EXPECT_LE(anExtrema.SquareDistance(anIndex), 1.e-12);
  }
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, BSplineSegmentsOnOneLineWithoutOverlap_DistanceBetweenEnds)
{
  const GeomAPI_ExtremaCurveCurve anExtrema(
    makeExtCCSegment(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(4.0, 0.0, 0.0)),
    makeExtCCSegment(gp_Pnt(6.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0)));
  ASSERT_GE(anExtrema.NbExtrema(), 1);
  EXPECT_NEAR(anExtrema.LowerDistance(), 2.0, 1.e-7);
}

namespace
{
occ::handle<Geom_BSplineCurve> makeExtCCCircle(const double theRadius,
                                               const double theAngle,
                                               const double theLast = 2.0 * M_PI)
{
  const gp_Ax2 anAxes(gp_Pnt(0.0, 0.0, 0.0),
                      gp_Dir(0.0, 0.0, 1.0),
                      gp_Dir(std::cos(theAngle), std::sin(theAngle), 0.0));
  return GeomConvert::CurveToBSplineCurve(
    new Geom_TrimmedCurve(new Geom_Circle(anAxes, theRadius), 0.0, theLast));
}

void expectExtCCParallel(const occ::handle<Geom_Curve>& theFirst,
                         const occ::handle<Geom_Curve>& theSecond,
                         const double                   theDistance)
{
  GeomAdaptor_Curve aFirst(theFirst);
  GeomAdaptor_Curve aSecond(theSecond);
  Extrema_ExtCC     anExtrema(aFirst, aSecond);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_TRUE(anExtrema.IsParallel());
  EXPECT_NEAR(std::sqrt(anExtrema.SquareDistance(1)), theDistance, 1.e-7);
}
} // namespace

//==================================================================================================

TEST(Extrema_ExtCC_Test, BSplineCircleWithItself_Parallel)
{
  expectExtCCParallel(makeExtCCCircle(2.0, 0.0), makeExtCCCircle(2.0, 0.0), 0.0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, ConcentricBSplineCirclesWithShiftedSeams_Parallel)
{
  expectExtCCParallel(makeExtCCCircle(2.0, 0.0), makeExtCCCircle(3.0, 1.0), 1.0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, ConcentricBSplineArcsWithPartialOverlap_Parallel)
{
  expectExtCCParallel(makeExtCCCircle(2.0, 0.0, 2.0), makeExtCCCircle(3.0, 1.0, 2.0), 1.0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, BSplineSegmentsOfOppositeDirections_Parallel)
{
  expectExtCCParallel(makeExtCCSegment(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0)),
                      makeExtCCSegment(gp_Pnt(18.0, 1.0, 0.0), gp_Pnt(6.0, 1.0, 0.0)),
                      1.0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, BSplinesParallelOnTheirFirstHalfOnly_NotParallel)
{
  NCollection_Array1<double> aKnots(1, 3);
  NCollection_Array1<int>    aMults(1, 3);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aKnots(3) = 2.0;
  aMults(1) = 2;
  aMults(2) = 1;
  aMults(3) = 2;
  NCollection_Array1<gp_Pnt> aFirstPoles(1, 3);
  aFirstPoles(1) = gp_Pnt(0.0, 0.0, 0.0);
  aFirstPoles(2) = gp_Pnt(4.0, 0.0, 0.0);
  aFirstPoles(3) = gp_Pnt(8.0, 0.0, 0.0);
  NCollection_Array1<gp_Pnt> aSecondPoles(1, 3);
  aSecondPoles(1) = gp_Pnt(0.0, 1.0, 0.0);
  aSecondPoles(2) = gp_Pnt(4.0, 1.0, 0.0);
  aSecondPoles(3) = gp_Pnt(8.0, 2.0, 0.0);

  GeomAdaptor_Curve aFirst(new Geom_BSplineCurve(aFirstPoles, aKnots, aMults, 1));
  GeomAdaptor_Curve aSecond(new Geom_BSplineCurve(aSecondPoles, aKnots, aMults, 1));
  Extrema_ExtCC     anExtrema(aFirst, aSecond);
  ASSERT_TRUE(anExtrema.IsDone());
  EXPECT_FALSE(anExtrema.IsParallel());
}

namespace
{
//==================================================================================================

occ::handle<Geom_BezierCurve> makeExtCCBezier(const NCollection_Array1<gp_Pnt2d>& thePoles)
{
  NCollection_Array1<gp_Pnt> aPoles(1, thePoles.Length());
  for (int anIndex = 1; anIndex <= thePoles.Length(); ++anIndex)
  {
    const gp_Pnt2d& aPole = thePoles.Value(anIndex);
    aPoles(anIndex)       = gp_Pnt(aPole.X(), aPole.Y(), 0.0);
  }
  return new Geom_BezierCurve(aPoles);
}

//==================================================================================================

occ::handle<Geom2d_BezierCurve> makeExtCCBezier2d(const NCollection_Array1<gp_Pnt2d>& thePoles)
{
  return new Geom2d_BezierCurve(thePoles);
}

//==================================================================================================

// Curve y = theCoeff * x^theDegree over x in [-1, 1].
NCollection_Array1<gp_Pnt2d> powerPoles(const int theDegree, const double theCoeff)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, theDegree + 1);
  for (int aNbOnes = 0; aNbOnes <= theDegree; ++aNbOnes)
  {
    const double aSign = (theDegree - aNbOnes) % 2 == 0 ? 1.0 : -1.0;
    aPoles(aNbOnes + 1) =
      gp_Pnt2d(-1.0 + 2.0 * aNbOnes / static_cast<double>(theDegree), theCoeff * aSign);
  }
  return aPoles;
}

//==================================================================================================

NCollection_Array1<gp_Pnt2d> segmentPoles(const gp_Pnt2d& theStart, const gp_Pnt2d& theEnd)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  for (int anIndex = 0; anIndex < 4; ++anIndex)
  {
    const double aRatio = anIndex / 3.0;
    aPoles(anIndex + 1) = gp_Pnt2d(theStart.XY() * (1.0 - aRatio) + theEnd.XY() * aRatio);
  }
  return aPoles;
}

//==================================================================================================

// Checks non-parallel pairs at theDistance, and their number if theNbExt is not zero.
void expectExtCCContact(const NCollection_Array1<gp_Pnt2d>& theFirst,
                        const NCollection_Array1<gp_Pnt2d>& theSecond,
                        const double                        theDistance,
                        const int                           theNbExt)
{
  const GeomAdaptor_Curve aFirst(makeExtCCBezier(theFirst));
  const GeomAdaptor_Curve aSecond(makeExtCCBezier(theSecond));
  const Extrema_ExtCC     anExt(aFirst, aSecond);
  ASSERT_TRUE(anExt.IsDone());
  ASSERT_FALSE(anExt.IsParallel());
  ASSERT_GE(anExt.NbExt(), 1);
  EXPECT_NEAR(minDistance(anExt), theDistance, Precision::Confusion());

  const Geom2dAdaptor_Curve aFirst2d(makeExtCCBezier2d(theFirst));
  const Geom2dAdaptor_Curve aSecond2d(makeExtCCBezier2d(theSecond));
  const Extrema_ExtCC2d     anExt2d(aFirst2d, aSecond2d);
  ASSERT_TRUE(anExt2d.IsDone());
  ASSERT_FALSE(anExt2d.IsParallel());
  ASSERT_GE(anExt2d.NbExt(), 1);
  if (theNbExt != 0)
  {
    EXPECT_EQ(anExt.NbExt(), theNbExt);
    EXPECT_EQ(anExt2d.NbExt(), theNbExt);
  }
}
} // namespace

//==================================================================================================

TEST(Extrema_ExtCC_Test, CrossingAtInteriorPoints_NotParallel)
{
  NCollection_Array1<gp_Pnt2d> aParabola(1, 3);
  aParabola(1) = gp_Pnt2d(-2.0, 3.0);
  aParabola(2) = gp_Pnt2d(0.0, -5.0);
  aParabola(3) = gp_Pnt2d(2.0, 3.0);
  expectExtCCContact(aParabola, segmentPoles(gp_Pnt2d(-3.0, 0.0), gp_Pnt2d(3.0, 0.0)), 0.0, 2);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, TangentialContact_NotParallel)
{
  expectExtCCContact(powerPoles(2, 1.0),
                     segmentPoles(gp_Pnt2d(-1.5, 0.0), gp_Pnt2d(1.5, 0.0)),
                     0.0,
                     0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, HighOrderContact_NotParallel)
{
  expectExtCCContact(powerPoles(6, 1.0),
                     segmentPoles(gp_Pnt2d(-1.5, 0.0), gp_Pnt2d(1.5, 0.0)),
                     0.0,
                     0);
  expectExtCCContact(powerPoles(6, 1.0), powerPoles(6, -1.0), 0.0, 0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, EndsTouchingOnOneLine_NotParallel)
{
  expectExtCCContact(segmentPoles(gp_Pnt2d(0.0, 0.0), gp_Pnt2d(1.0, 0.0)),
                     segmentPoles(gp_Pnt2d(1.0, 0.0), gp_Pnt2d(2.0, 0.0)),
                     0.0,
                     0);
}

//==================================================================================================

// Both lines cross a closed curve at its seam.
TEST(Extrema_ExtCC_Test, CrossingAtSeamOfClosedCurve_NotParallel)
{
  const occ::handle<Geom_BSplineCurve> aCircle = makeExtCCCircle(2.0, 0.0);
  const occ::handle<Geom_BSplineCurve> aLine =
    makeExtCCSegment(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(4.0, 0.0, 0.0));
  const occ::handle<Geom_BSplineCurve> aCrossLine =
    makeExtCCSegment(gp_Pnt(2.0, 0.0, -1.0), gp_Pnt(2.0, 0.0, 1.0));
  for (const occ::handle<Geom_BSplineCurve>& aCurve : {aLine, aCrossLine})
  {
    const GeomAPI_ExtremaCurveCurve anExtrema(aCurve, aCircle);
    EXPECT_FALSE(anExtrema.Extrema().IsParallel());
    ASSERT_GE(anExtrema.NbExtrema(), 1);
    for (int anIndex = 1; anIndex <= anExtrema.NbExtrema(); ++anIndex)
    {
      gp_Pnt aPoint1, aPoint2;
      anExtrema.Points(anIndex, aPoint1, aPoint2);
      EXPECT_NEAR(aPoint1.Distance(gp_Pnt(2.0, 0.0, 0.0)), 0.0, 1.0e-6);
      EXPECT_NEAR(aPoint2.Distance(gp_Pnt(2.0, 0.0, 0.0)), 0.0, 1.0e-6);
    }
  }
}

//==================================================================================================

// All points of line are nearest to seam, so only points of curve show that they are not parallel.
TEST(Extrema_ExtCC_Test, LineCrossingPeriodicCurveAtItsSeam_NotParallel)
{
  const gp_Pnt               aControls[5] = {gp_Pnt(0.5, 1.0, 0.0),
                                             gp_Pnt(0.5, 0.309, 0.951),
                                             gp_Pnt(0.5, -0.809, 0.588),
                                             gp_Pnt(0.5, -0.809, -0.588),
                                             gp_Pnt(0.5, 0.309, -0.951)};
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  NCollection_Array1<double> aKnots(1, 6);
  NCollection_Array1<int>    aMults(1, 6);
  aMults.Init(1);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    aPoles(anIndex) = aControls[anIndex - 1];
  }
  for (int anIndex = 1; anIndex <= 6; ++anIndex)
  {
    aKnots(anIndex) = 0.2 * (anIndex - 1);
  }
  const occ::handle<Geom_BSplineCurve> aGuide =
    new Geom_BSplineCurve(aPoles, aKnots, aMults, 3, true);
  const gp_Pnt aSeam = aGuide->Value(1.0);

  NCollection_Array1<gp_Pnt> aLinePoles(1, 2);
  aLinePoles(1)                              = gp_Pnt(0.0, aSeam.Y(), aSeam.Z());
  aLinePoles(2)                              = gp_Pnt(1.0, aSeam.Y(), aSeam.Z());
  const occ::handle<Geom_BSplineCurve> aLine = makeExtCCSpline(aLinePoles, 1);

  const GeomAPI_ExtremaCurveCurve anExtrema(aLine, aGuide);
  EXPECT_FALSE(anExtrema.Extrema().IsParallel());
  ASSERT_GE(anExtrema.NbExtrema(), 1);
  for (int anIndex = 1; anIndex <= anExtrema.NbExtrema(); ++anIndex)
  {
    gp_Pnt aPoint1, aPoint2;
    anExtrema.Points(anIndex, aPoint1, aPoint2);
    EXPECT_NEAR(aPoint1.Distance(aSeam), 0.0, 1.0e-6);
    EXPECT_NEAR(aPoint2.Distance(aSeam), 0.0, 1.0e-6);
  }
}

namespace
{
//==================================================================================================

// Checks that parallel pairs are at theDistance, inside ranges and equal in a second run.
void expectParallelPairs(const occ::handle<Geom_Curve>& theFirst,
                         const occ::handle<Geom_Curve>& theSecond,
                         const double                   theDistance)
{
  const GeomAdaptor_Curve aFirst(theFirst);
  const GeomAdaptor_Curve aSecond(theSecond);
  const Extrema_ExtCC     anExt(aFirst, aSecond);
  const Extrema_ExtCC     aRepeated(aFirst, aSecond);
  ASSERT_TRUE(anExt.IsDone());
  ASSERT_TRUE(anExt.IsParallel());
  ASSERT_EQ(anExt.NbExt(), 1);
  Extrema_POnCurv aPoint1, aPoint2, aRepeated1, aRepeated2;
  anExt.Points(1, aPoint1, aPoint2);
  aRepeated.Points(1, aRepeated1, aRepeated2);
  EXPECT_NEAR(std::sqrt(anExt.SquareDistance(1)), theDistance, Precision::Confusion());
  EXPECT_NEAR(aPoint1.Value().Distance(aPoint2.Value()), theDistance, Precision::Confusion());
  EXPECT_GE(aPoint1.Parameter(), aFirst.FirstParameter());
  EXPECT_LE(aPoint1.Parameter(), aFirst.LastParameter());
  EXPECT_GE(aPoint2.Parameter(), aSecond.FirstParameter());
  EXPECT_LE(aPoint2.Parameter(), aSecond.LastParameter());
  EXPECT_LE(aPoint1.Value().Distance(aFirst.Value(aPoint1.Parameter())), Precision::Confusion());
  EXPECT_LE(aPoint2.Value().Distance(aSecond.Value(aPoint2.Parameter())), Precision::Confusion());
  EXPECT_EQ(aPoint1.Parameter(), aRepeated1.Parameter());
  EXPECT_EQ(aPoint2.Parameter(), aRepeated2.Parameter());
}

occ::handle<Geom_Curve> makeExtCCLine(const gp_Pnt& theOrigin,
                                      const gp_Dir& theDir,
                                      const double  theFirst,
                                      const double  theLast)
{
  return new Geom_TrimmedCurve(new Geom_Line(theOrigin, theDir), theFirst, theLast);
}

occ::handle<Geom_Curve> makeExtCCArc(const double theRadius,
                                     const double theHeight,
                                     const double theFirst,
                                     const double theLast)
{
  const gp_Ax2 anAxes(gp_Pnt(0.0, 0.0, theHeight), gp_Dir(0.0, 0.0, 1.0));
  return new Geom_TrimmedCurve(new Geom_Circle(anAxes, theRadius), theFirst, theLast);
}
} // namespace

//==================================================================================================

TEST(Extrema_ExtCC_Test, ParallelLines_HaveRepresentativePair)
{
  const gp_Dir aDir(1.0, 0.0, 0.0);
  const gp_Dir anOpposite(-1.0, 0.0, 0.0);
  const gp_Pnt anOrigin(0.0, 0.0, 0.0);
  const gp_Pnt aShifted(0.0, 3.0, 0.0);
  const double anInf = Precision::Infinite();
  expectParallelPairs(new Geom_Line(anOrigin, aDir), new Geom_Line(aShifted, aDir), 3.0);
  expectParallelPairs(makeExtCCLine(anOrigin, aDir, 0.0, 10.0), new Geom_Line(aShifted, aDir), 3.0);
  expectParallelPairs(makeExtCCLine(anOrigin, aDir, 0.0, 10.0),
                      makeExtCCLine(aShifted, aDir, 5.0, 15.0),
                      3.0);
  expectParallelPairs(makeExtCCLine(anOrigin, aDir, 0.0, 10.0),
                      makeExtCCLine(aShifted, anOpposite, -15.0, -5.0),
                      3.0);
  expectParallelPairs(makeExtCCLine(anOrigin, aDir, -anInf, 2.0),
                      makeExtCCLine(aShifted, aDir, -7.0, anInf),
                      3.0);
  // Coincident lines.
  expectParallelPairs(makeExtCCLine(anOrigin, aDir, 0.0, 10.0),
                      makeExtCCLine(anOrigin, aDir, 8.0, 20.0),
                      0.0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, ParallelCircles_HaveRepresentativePair)
{
  expectParallelPairs(makeExtCCArc(10.0, 0.0, 0.0, 2.0 * M_PI),
                      makeExtCCArc(12.0, 0.0, 0.0, 2.0 * M_PI),
                      2.0);
  expectParallelPairs(makeExtCCArc(10.0, 0.0, 0.0, 2.0), makeExtCCArc(12.0, 0.0, 1.0, 3.0), 2.0);
  expectParallelPairs(makeExtCCArc(10.0, 0.0, 5.0, 7.0), makeExtCCArc(10.0, 0.0, 0.0, 1.0), 0.0);
  expectParallelPairs(makeExtCCArc(10.0, 0.0, 0.0, 2.0), makeExtCCArc(10.0, 1.0, 1.0, 3.0), 1.0);
  // Second arc is inside of first one, then both cover ends of each other.
  expectParallelPairs(makeExtCCArc(10.0, 0.0, 0.0, 4.0), makeExtCCArc(12.0, 0.0, 1.0, 2.0), 2.0);
  expectParallelPairs(makeExtCCArc(10.0, 0.0, 0.0, 5.0), makeExtCCArc(12.0, 0.0, 4.0, 7.0), 2.0);
  // An arc of opposite direction.
  expectParallelPairs(
    makeExtCCArc(10.0, 0.0, 0.0, 2.0),
    new Geom_TrimmedCurve(
      new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, -1.0), gp_Dir(1.0, 0.0, 0.0)),
                      12.0),
      2.0 * M_PI - 3.0,
      2.0 * M_PI - 1.0),
    2.0);
  // Line on axis of circle: distance is radius.
  expectParallelPairs(makeExtCCLine(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0), -1.0, 1.0),
                      makeExtCCArc(10.0, 0.0, 1.0, 2.0),
                      10.0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, ParallelBSplines_HaveRepresentativePair)
{
  expectParallelPairs(makeExtCCSegment(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0)),
                      makeExtCCSegment(gp_Pnt(5.0, 3.0, 0.0), gp_Pnt(15.0, 3.0, 0.0)),
                      3.0);
  expectParallelPairs(makeExtCCCircle(2.0, 0.0), makeExtCCCircle(3.0, 1.0), 1.0);
  occ::handle<Geom_BSplineCurve> aShifted = makeExtCCWave();
  aShifted->Translate(gp_Vec(0.0, 0.0, 2.5));
  expectParallelPairs(makeExtCCWave(), aShifted, 2.5);
  expectParallelPairs(makeExtCCSegment(gp_Pnt(0.0, 3.0, 0.0), gp_Pnt(10.0, 3.0, 0.0)),
                      makeExtCCLine(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0), 2.0, 6.0),
                      3.0);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, ParallelBSplines2d_HaveRepresentativePair)
{
  const Geom2dAdaptor_Curve aFirst(
    makeExtCCBezier2d(segmentPoles(gp_Pnt2d(0.0, 0.0), gp_Pnt2d(10.0, 0.0))));
  const Geom2dAdaptor_Curve aSecond(
    makeExtCCBezier2d(segmentPoles(gp_Pnt2d(5.0, 3.0), gp_Pnt2d(15.0, 3.0))));
  const Extrema_ExtCC2d anExt(aFirst, aSecond);
  ASSERT_TRUE(anExt.IsDone());
  ASSERT_TRUE(anExt.IsParallel());
  ASSERT_EQ(anExt.NbExt(), 1);
  Extrema_POnCurv2d aPoint1, aPoint2;
  anExt.Points(1, aPoint1, aPoint2);
  EXPECT_NEAR(aPoint1.Value().Distance(aPoint2.Value()), 3.0, Precision::Confusion());
  EXPECT_GE(aPoint1.Parameter(), 0.0);
  EXPECT_LE(aPoint1.Parameter(), 1.0);
  EXPECT_GE(aPoint2.Parameter(), 0.0);
  EXPECT_LE(aPoint2.Parameter(), 1.0);
}

//==================================================================================================

// Minimum of whole curves lies outside of searched parts.
TEST(Extrema_ExtCC_Test, PartsOfBSplines_NearestPointsInsideTheParts)
{
  const auto aWave = [](const double thePhase, const double theZ) {
    constexpr int              aNbPoles = 10;
    NCollection_Array1<gp_Pnt> aPoles(1, aNbPoles);
    for (int i = 1; i <= aNbPoles; ++i)
    {
      aPoles(i) = gp_Pnt(i, 2.0 * std::sin(thePhase + 1.7 * i), theZ + std::cos(thePhase * i));
    }
    NCollection_Array1<double> aKnots(1, 8);
    NCollection_Array1<int>    aMults(1, 8);
    aMults.Init(1);
    aMults.ChangeFirst() = 4;
    aMults.ChangeLast()  = 4;
    for (int i = 1; i <= 8; ++i)
    {
      aKnots(i) = i - 1.0;
    }
    return occ::handle<Geom_BSplineCurve>(new Geom_BSplineCurve(aPoles, aKnots, aMults, 3));
  };
  const occ::handle<Geom_BSplineCurve> aCurve1 = aWave(0.3, 0.0);
  const occ::handle<Geom_BSplineCurve> aCurve2 = aWave(1.1, 2.5);
  const GeomAdaptor_Curve              anAdaptor1(aCurve1);
  const GeomAdaptor_Curve              anAdaptor2(aCurve2);

  constexpr int    aNbSteps = 200;
  constexpr double aLength  = 1.8;
  for (const double aFirst1 : {0.4, 2.2, 5.1})
  {
    for (const double aFirst2 : {0.7, 3.5, 4.9})
    {
      SCOPED_TRACE(testing::Message() << "parts from " << aFirst1 << " and " << aFirst2);
      double aSampled = Precision::Infinite();
      for (int i = 0; i <= aNbSteps; ++i)
      {
        const gp_Pnt aPoint = aCurve1->EvalD0(aFirst1 + aLength * i / aNbSteps);
        for (int j = 0; j <= aNbSteps; ++j)
        {
          aSampled =
            std::min(aSampled, aPoint.Distance(aCurve2->EvalD0(aFirst2 + aLength * j / aNbSteps)));
        }
      }

      const Extrema_ExtCC anExtrema(anAdaptor1,
                                    anAdaptor2,
                                    aFirst1,
                                    aFirst1 + aLength,
                                    aFirst2,
                                    aFirst2 + aLength);
      ASSERT_TRUE(anExtrema.IsDone());
      ASSERT_GE(anExtrema.NbExt(), 1);
      const double aFound = minDistance(anExtrema);
      EXPECT_LE(aFound, aSampled + Precision::Confusion());
      // Half of a sampling step along curves bounds error of samples.
      EXPECT_NEAR(aFound, aSampled, 0.03);
    }
  }
}

//==================================================================================================

namespace
{
//! Returns smallest square distance of extrema of two curves on their ranges.
double smallestSquareDistance(const occ::handle<Geom_Curve>& theFirst,
                              const double                   theFirstLower,
                              const double                   theFirstUpper,
                              const occ::handle<Geom_Curve>& theSecond,
                              const double                   theSecondLower,
                              const double                   theSecondUpper)
{
  const GeomAdaptor_Curve aFirst(theFirst, theFirstLower, theFirstUpper);
  const GeomAdaptor_Curve aSecond(theSecond, theSecondLower, theSecondUpper);
  const Extrema_ExtCC     anExtrema(aFirst, aSecond);
  double                  aSmallest = Precision::Infinite();
  for (int anIndex = 1; anExtrema.IsDone() && anIndex <= anExtrema.NbExt(); ++anIndex)
  {
    aSmallest = std::min(aSmallest, anExtrema.SquareDistance(anIndex));
  }
  return aSmallest;
}
} // namespace

//==================================================================================================

// Gradient is far above 1.e6. Expected distances come from dense sampling with refinement.
TEST(Extrema_ExtCC_Test, DistantParabolaAndHyperbola_FindsSmallestDistance)
{
  const occ::handle<Geom_Curve> aParabola = new Geom_Parabola(
    gp_Ax2(gp_Pnt(-260465.4954068925, 244669.62429201242, -9295.6277327932767),
           gp_Dir(-0.08325325961385506, -0.34496987564935799, -0.93491426326596094),
           gp_Dir(0, -0.93817119827126461, 0.34617163768029841)),
    186021.21449410458);
  const occ::handle<Geom_Curve> aHyperbola =
    new Geom_Hyperbola(gp_Ax2(gp_Pnt(125442.52979244344, -68237.393290291337, -270696.55800724903),
                              gp_Dir(0.5694353827899673, -0.75744344537713104, 0.31941003722811273),
                              gp_Dir(-0.79931423975115112, -0.60091326007256607, 0)),
                       129344.2776007354,
                       113551.7377142686);

  EXPECT_NEAR(smallestSquareDistance(aParabola, -2.0e6, 2.0e6, aHyperbola, -3.0, 3.0),
              85562579757.9795,
              1.0e-6 * 85562579757.9795);
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, DistantCircleAndHyperbola_FindsSmallestDistance)
{
  const occ::handle<Geom_Curve> aCircle = new Geom_Circle(
    gp_Ax2(gp_Pnt(154382.42026949849, -51486.847022637929, 190763.81491294841),
           gp_Dir(-0.84698515094939097, -0.073200864883763109, 0.52655273947773418),
           gp_Dir(-0.52796916563570773, -6.9388939039072268e-18, -0.84926353986141101)),
    365266.39787783026);
  const occ::handle<Geom_Curve> aHyperbola = new Geom_Hyperbola(
    gp_Ax2(gp_Pnt(77866.120493495022, -219871.93154106999, -105543.80205124235),
           gp_Dir(-0.1613624575919097, -0.58091836378985195, 0.79780700165617779),
           gp_Dir(0, 0.80840092529759722, 0.58863226549178294)),
    335265.5732890644,
    211580.47641231367);

  EXPECT_NEAR(smallestSquareDistance(aCircle, 0.0, 2.0 * M_PI, aHyperbola, -3.0, 3.0),
              27614188954.530067,
              1.0e-6 * 27614188954.530067);
}

TEST(Extrema_ExtCC_Test, AxisOfRoundEllipse_DistanceWithoutPoints)
{
  // Both radii are equal, so that all points of ellipse have same distance from its axis.
  const GeomAdaptor_Curve anEllipse(new Geom_Ellipse(gp_Ax2(), 1.0, 1.0));
  const GeomAdaptor_Curve anAxis(new Geom_Line(gp_Pnt(), gp_Dir(0.0, 0.0, 1.0)), -1.0, 1.0);
  const Extrema_ExtCC     anExt(anEllipse, anAxis);
  ASSERT_TRUE(anExt.IsDone());
  ASSERT_TRUE(anExt.IsParallel());
  EXPECT_NEAR(anExt.SquareDistance(1), 1.0, Precision::Confusion());
}

//==================================================================================================

TEST(Extrema_ExtCC_Test, CurveStandingOnInterval_NoFarSolutions)
{
  // Three equal poles keep each quadratic B-spline at one point during a whole knot span.
  const double aData[2][9][2] = {{{2, 5}, {3, 7}, {4, 8}, {4, 8}, {4, 8}, {5, 9}, {9, 7}},
                                 {{-1, 2}, {1, 11}, {3, 9}, {3, 9}, {3, 9}, {5, 7}, {7, 4}}};
  occ::handle<Geom_BSplineCurve> aCurves[2];
  for (size_t aCurveIdx = 0; aCurveIdx < 2; ++aCurveIdx)
  {
    NCollection_Array1<gp_Pnt> aPoles(1, 7);
    for (size_t i = 0; i < aPoles.Size(); ++i)
    {
      aPoles.ChangeAt(i) = gp_Pnt(aData[aCurveIdx][i][0], aData[aCurveIdx][i][1], 3.0);
    }
    NCollection_Array1<double> aKnots(1, 6);
    NCollection_Array1<int>    aMults(1, 6);
    for (size_t i = 0; i < aKnots.Size(); ++i)
    {
      const double aStep = aCurveIdx == 0 ? 1.0 : 0.5;
      aKnots.ChangeAt(i) = (aCurveIdx == 0 ? 1.0 : 2.0) + aStep * static_cast<double>(i);
      aMults.ChangeAt(i) = (i == 0 || i == 5) ? 3 : 1;
    }
    aCurves[aCurveIdx] = new Geom_BSplineCurve(aPoles, aKnots, aMults, 2);
  }

  const GeomAPI_ExtremaCurveCurve anExtrema(aCurves[0], aCurves[1]);
  ASSERT_GE(anExtrema.NbExtrema(), 1);
  for (int i = 1; i <= anExtrema.NbExtrema(); ++i)
  {
    // Second curve passes through this constant point of first one.
    EXPECT_LE(anExtrema.Distance(i), 1.0e-12) << "solution " << i;
  }
}
