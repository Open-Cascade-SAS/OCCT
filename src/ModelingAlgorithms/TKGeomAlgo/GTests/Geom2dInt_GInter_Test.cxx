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

#include <gtest/gtest.h>

#include <Geom2dInt_GInter.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Parabola.hxx>
#include <Geom2d_Line.hxx>
#include <IntCurve_IConicTool.hxx>
#include <IntRes2d_IntersectionPoint.hxx>
#include <IntRes2d_IntersectionSegment.hxx>
#include <IntRes2d_Domain.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Parab2d.hxx>
#include <gp_Vec2d.hxx>
#include <gp.hxx>

#include <array>
#include <algorithm>
#include <cmath>

namespace
{
//! Counts polygon sampling requests for a spline adaptor.
class Geom2dInt_CountingCurve : public Geom2dAdaptor_Curve
{
public:
  explicit Geom2dInt_CountingCurve(const occ::handle<Geom2d_BSplineCurve>& theCurve);
  int    NbSamples() const override;
  size_t SampleRequests() const;

private:
  mutable size_t mySampleRequests = 0; // Number of polygon sampling requests.
};

//==================================================================================================

Geom2dInt_CountingCurve::Geom2dInt_CountingCurve(const occ::handle<Geom2d_BSplineCurve>& theCurve)
    : Geom2dAdaptor_Curve(theCurve)
{
}

//==================================================================================================

int Geom2dInt_CountingCurve::NbSamples() const
{
  ++mySampleRequests;
  return Geom2dAdaptor_Curve::NbSamples();
}

//==================================================================================================

size_t Geom2dInt_CountingCurve::SampleRequests() const
{
  return mySampleRequests;
}

//==================================================================================================

occ::handle<Geom2d_BSplineCurve> makeZigzag(int theNbSpans, double theOffset, bool theRational)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, theNbSpans + 1);
  NCollection_Array1<double>   aWeights(1, theNbSpans + 1);
  NCollection_Array1<double>   aKnots(1, theNbSpans + 1);
  NCollection_Array1<int>      aMults(1, theNbSpans + 1);
  aMults.Init(1);
  aMults.ChangeAt(0) = aMults.ChangeAt(theNbSpans) = 2;
  for (int i = 0; i <= theNbSpans; ++i)
  {
    aPoles.ChangeAt(i)   = gp_Pnt2d(i, theOffset + (i % 2));
    aWeights.ChangeAt(i) = 1.0 + (i % 2);
    aKnots.ChangeAt(i)   = i;
  }
  return theRational ? new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMults, 1)
                     : new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1);
}
} // namespace

//==================================================================================================

TEST(Geom2dInt_GInterTest, DisjointCompositeCurvesAvoidQuadraticSampling)
{
  std::array<size_t, 3> aRequests;
  size_t                anIndex = 0;
  for (const int aNbSpans : {8, 16, 32})
  {
    SCOPED_TRACE(aNbSpans);
    Geom2dInt_CountingCurve aCurve1(makeZigzag(aNbSpans, 0.0, false));
    Geom2dInt_CountingCurve aCurve2(makeZigzag(aNbSpans, 0.25, false));
    Geom2dInt_GInter        anIntersection(aCurve1,
                                    aCurve2,
                                    Precision::Confusion(),
                                    Precision::Confusion());
    ASSERT_TRUE(anIntersection.IsDone());
    EXPECT_EQ(anIntersection.NbPoints(), 0);
    EXPECT_EQ(anIntersection.NbSegments(), 0);
    aRequests[anIndex++] = aCurve1.SampleRequests() + aCurve2.SampleRequests();
  }
  // Doubling the span count must not quadruple polygon sampling work.
  EXPECT_LE(aRequests[1], 3 * aRequests[0]);
  EXPECT_LE(aRequests[2], 3 * aRequests[1]);
}

//==================================================================================================

TEST(Geom2dInt_GInterTest, CompositeSplineCrossings)
{
  constexpr int                aNbSpans = 16;
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles.ChangeAt(0)                             = gp_Pnt2d(-1.0, 0.5);
  aPoles.ChangeAt(1)                             = gp_Pnt2d(aNbSpans + 1.0, 0.5);
  const double                     aKnotValues[] = {0.0, 1.0};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
  NCollection_Array1<int>          aMults(1, 2);
  aMults.Init(2);
  Geom2dAdaptor_Curve aCurve2(new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1));
  for (const bool isRational : {false, true})
  {
    SCOPED_TRACE(isRational);
    Geom2dAdaptor_Curve aCurve1(makeZigzag(aNbSpans, 0.0, isRational));
    Geom2dInt_GInter    anIntersection(aCurve1,
                                    aCurve2,
                                    Precision::Confusion(),
                                    Precision::Confusion());
    ASSERT_TRUE(anIntersection.IsDone());
    ASSERT_EQ(anIntersection.NbPoints(), aNbSpans);
    EXPECT_EQ(anIntersection.NbSegments(), 0);
    for (int i = 1; i <= anIntersection.NbPoints(); ++i)
    {
      const IntRes2d_IntersectionPoint& aPoint = anIntersection.Point(i);
      EXPECT_NEAR(aPoint.Value().Y(), 0.5, Precision::Confusion());
      EXPECT_LE(
        aCurve1.EvalD0(aPoint.ParamOnFirst()).Distance(aCurve2.EvalD0(aPoint.ParamOnSecond())),
        Precision::Confusion());
    }
    Geom2dAdaptor_Curve aTrimmed(aCurve1.Curve(), 3.25, 6.75);
    Geom2dInt_GInter    aTrimmedIntersection(aTrimmed,
                                          aCurve2,
                                          Precision::Confusion(),
                                          Precision::Confusion());
    ASSERT_TRUE(aTrimmedIntersection.IsDone());
    EXPECT_EQ(aTrimmedIntersection.NbPoints(), 4);
    EXPECT_EQ(aTrimmedIntersection.NbSegments(), 0);

    NCollection_Array1<gp_Pnt2d> aWidePoles(1, 4);
    aWidePoles.ChangeAt(0)                             = gp_Pnt2d(-1.0, 0.5);
    aWidePoles.ChangeAt(1)                             = gp_Pnt2d(1.0, 0.5);
    aWidePoles.ChangeAt(2)                             = gp_Pnt2d(13.0, 0.5);
    aWidePoles.ChangeAt(3)                             = gp_Pnt2d(17.0, 0.5);
    const double                     aWideKnotValues[] = {0.0, 1.0, 2.0};
    const int                        aWideMultValues[] = {3, 1, 3};
    const NCollection_Array1<double> aWideKnots(aWideKnotValues[0], 1, 3);
    const NCollection_Array1<int>    aWideMults(aWideMultValues[0], 1, 3);
    Geom2dAdaptor_Curve   aWide(new Geom2d_BSplineCurve(aWidePoles, aWideKnots, aWideMults, 2));
    Geom2dAdaptor_Curve   aNarrow(aWide.Curve(), 0.0, 0.25);
    const IntRes2d_Domain aDomain1 = anIntersection.ComputeDomain(aCurve1, Precision::Confusion());
    const IntRes2d_Domain aDomain2 = anIntersection.ComputeDomain(aWide, Precision::Confusion());
    // An explicit domain can extend beyond the adaptor's stored range.
    Geom2dInt_GInter anExplicitDomainIntersection(aCurve1,
                                                  aDomain1,
                                                  aNarrow,
                                                  aDomain2,
                                                  Precision::Confusion(),
                                                  Precision::Confusion());
    ASSERT_TRUE(anExplicitDomainIntersection.IsDone());
    EXPECT_EQ(anExplicitDomainIntersection.NbPoints(), aNbSpans);
  }
  NCollection_Array1<gp_Pnt2d> aPeriodicPoles(1, 3);
  aPeriodicPoles.ChangeAt(0)                             = gp_Pnt2d(0.0, 0.0);
  aPeriodicPoles.ChangeAt(1)                             = gp_Pnt2d(1.0, 1.0);
  aPeriodicPoles.ChangeAt(2)                             = gp_Pnt2d(2.0, 0.0);
  const double                     aPeriodicKnotValues[] = {0.0, 0.1, 0.9, 1.0};
  const NCollection_Array1<double> aPeriodicKnots(aPeriodicKnotValues[0], 1, 4);
  NCollection_Array1<int>          aPeriodicMults(1, 4);
  aPeriodicMults.Init(1);
  Geom2dAdaptor_Curve aPeriodicCurve(
    new Geom2d_BSplineCurve(aPeriodicPoles, aPeriodicKnots, aPeriodicMults, 1, true));
  Geom2dInt_GInter aPeriodicIntersection(aPeriodicCurve,
                                         aCurve2,
                                         Precision::Confusion(),
                                         Precision::Confusion());
  ASSERT_TRUE(aPeriodicIntersection.IsDone());
  EXPECT_EQ(aPeriodicIntersection.NbPoints(), 2);
  EXPECT_EQ(aPeriodicIntersection.NbSegments(), 0);
}

//==================================================================================================

TEST(Geom2dInt_GInterTest, CompositeSplineEndpointTolerance)
{
  const double                 aTolerance = Precision::Confusion();
  NCollection_Array1<gp_Pnt2d> aPoles1(1, 3), aPoles2(1, 3);
  aPoles1.ChangeAt(0)                            = gp_Pnt2d(0.0, 0.0);
  aPoles1.ChangeAt(1)                            = gp_Pnt2d(1.0, 0.0);
  aPoles1.ChangeAt(2)                            = gp_Pnt2d(2.0, 0.0);
  aPoles2.ChangeAt(0)                            = gp_Pnt2d(2.0 + 0.5 * aTolerance, 0.0);
  aPoles2.ChangeAt(1)                            = gp_Pnt2d(3.0, 1.0);
  aPoles2.ChangeAt(2)                            = gp_Pnt2d(4.0, 1.0);
  const double                     aKnotValues[] = {0.0, 1.0, 2.0};
  const int                        aMultValues[] = {2, 1, 2};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 3);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 3);
  Geom2dAdaptor_Curve              aCurve1(new Geom2d_BSplineCurve(aPoles1, aKnots, aMults, 1));
  Geom2dAdaptor_Curve              aCurve2(new Geom2d_BSplineCurve(aPoles2, aKnots, aMults, 1));
  Geom2dInt_GInter                 anIntersection(aCurve1, aCurve2, aTolerance, aTolerance);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbPoints(), 1);
  EXPECT_EQ(anIntersection.NbSegments(), 0);
}

//==================================================================================================

TEST(Geom2dInt_GInterTest, SmallFocalParabolaCrossesSpline)
{
  for (const double aFocal : {1.e-11, 1.e-7, 1.0})
  {
    SCOPED_TRACE(aFocal);
    const double                 aRoot  = -std::sqrt(36.0 * aFocal);
    const double                 aFirst = 2.0 * aRoot;
    NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
    aPoles.ChangeAt(0)                             = gp_Pnt2d(9.0, aFirst);
    aPoles.ChangeAt(1)                             = gp_Pnt2d(9.0, 0.0);
    const double                     aKnotValues[] = {aFirst, 0.0};
    const int                        aMultValues[] = {2, 2};
    const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
    const NCollection_Array1<int>    aMults(aMultValues[0], 1, 2);
    Geom2dAdaptor_Curve              aSpline(new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1));
    Geom2dAdaptor_Curve              aParabola(
      new Geom2d_Parabola(gp_Parab2d(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), aFocal)),
      aFirst,
      0.0);
    for (const bool isReversed : {false, true})
    {
      Geom2dInt_GInter anIntersection(isReversed ? aSpline : aParabola,
                                      isReversed ? aParabola : aSpline,
                                      Precision::Confusion(),
                                      Precision::Confusion());
      ASSERT_TRUE(anIntersection.IsDone());
      EXPECT_EQ(anIntersection.NbSegments(), 0);
      ASSERT_EQ(anIntersection.NbPoints(), 1);
      const IntRes2d_IntersectionPoint& aPoint = anIntersection.Point(1);
      const double aParabolaParameter = isReversed ? aPoint.ParamOnSecond() : aPoint.ParamOnFirst();
      const double aSplineParameter   = isReversed ? aPoint.ParamOnFirst() : aPoint.ParamOnSecond();
      EXPECT_NEAR(aParabolaParameter, aRoot, Precision::PConfusion());
      EXPECT_LE(aParabola.Value(aParabolaParameter).Distance(aSpline.Value(aSplineParameter)),
                Precision::Confusion());
    }
  }
}

//==================================================================================================

TEST(IntCurve_IConicToolTest, ParabolaDistanceHasLengthUnits)
{
  for (const double aFocal : {1.e-11, 1.e-7, 1.0, 1.e3})
  {
    SCOPED_TRACE(aFocal);
    const IntCurve_IConicTool aTool(
      gp_Parab2d(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), aFocal));
    const double aParameter = std::sqrt(4.0 * aFocal);
    EXPECT_NEAR(aTool.Distance(gp_Pnt2d(1.25, aParameter)), -0.25, Precision::PConfusion());
    const gp_Vec2d aGradient = aTool.GradDistance(gp_Pnt2d(1.25, aParameter));
    EXPECT_DOUBLE_EQ(aGradient.X(), -1.0);
    EXPECT_NEAR(aGradient.Y(),
                aParameter / (2.0 * aFocal),
                Precision::PConfusion() * std::abs(aGradient.Y()));
  }
}

//==================================================================================================

TEST(IntCurve_IConicToolTest, DegenerateParabolaUsesItsAxis)
{
  for (const double aFocal : {0.0, gp::Resolution()})
  {
    const IntCurve_IConicTool aTool(
      gp_Parab2d(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), aFocal));
    const gp_Pnt2d aPoint(2.0, 0.125);
    EXPECT_DOUBLE_EQ(std::abs(aTool.Distance(aPoint)), 0.125);
    EXPECT_DOUBLE_EQ(aTool.GradDistance(aPoint).Magnitude(), 1.0);
    EXPECT_DOUBLE_EQ(aTool.FindParameter(aPoint), 2.0);
    EXPECT_DOUBLE_EQ(aTool.Value(2.0).Distance(gp_Pnt2d(2.0, 0.0)), 0.0);
  }
}

//==================================================================================================

TEST(Geom2dInt_GInterTest, SemiInfiniteCoincidentDomains)
{
  const double        aTolerance = Precision::Confusion();
  Geom2dAdaptor_Curve aLine(new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)));
  for (const bool hasFirst : {false, true})
  {
    IntRes2d_Domain aDomain;
    aDomain.SetValues(gp_Pnt2d(0.0, 0.0), 0.0, aTolerance, hasFirst);
    for (const bool isOutside : {false, true})
    {
      SCOPED_TRACE(::testing::Message() << hasFirst << ',' << isOutside);
      const double                 aSign = hasFirst ? -1.0 : 1.0;
      NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
      aPoles.ChangeAt(0) = gp_Pnt2d(aSign, 0.0);
      aPoles.ChangeAt(1) = gp_Pnt2d(isOutside ? 2.0 * aSign : -aSign, 0.0);
      const double                     aKnotValues[] = {0.0, 1.0};
      const int                        aMultValues[] = {2, 2};
      const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
      const NCollection_Array1<int>    aMults(aMultValues[0], 1, 2);
      Geom2dAdaptor_Curve              aSpline(new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1));
      Geom2dInt_GInter                 aTool;
      const IntRes2d_Domain            aSplineDomain = aTool.ComputeDomain(aSpline, aTolerance);
      for (const bool isReversed : {false, true})
      {
        Geom2dInt_GInter anIntersection;
        ASSERT_NO_THROW(anIntersection.Perform(isReversed ? aSpline : aLine,
                                               isReversed ? aSplineDomain : aDomain,
                                               isReversed ? aLine : aSpline,
                                               isReversed ? aDomain : aSplineDomain,
                                               aTolerance,
                                               aTolerance));
        ASSERT_TRUE(anIntersection.IsDone());
        EXPECT_EQ(anIntersection.NbPoints(), 0);
        ASSERT_EQ(anIntersection.NbSegments(), isOutside ? 0 : 1);
        if (!isOutside)
        {
          const IntRes2d_IntersectionSegment& aSegment = anIntersection.Segment(1);
          ASSERT_TRUE(aSegment.HasFirstPoint());
          ASSERT_TRUE(aSegment.HasLastPoint());
          const double aFirst = aSegment.FirstPoint().Value().X();
          const double aLast  = aSegment.LastPoint().Value().X();
          EXPECT_NEAR(std::min(aFirst, aLast), hasFirst ? 0.0 : -1.0, aTolerance);
          EXPECT_NEAR(std::max(aFirst, aLast), hasFirst ? 1.0 : 0.0, aTolerance);
        }
      }
    }
  }
}

//==================================================================================================

TEST(Geom2dInt_GInterTest, NearlyParallelCurvesAboveTolerance_NoSegments)
{
  // Polygons of these curves stay coarser than the tolerance. The curves are separated by
  // much more than the tolerance and must not be reported as coincident.
  constexpr double                 aTolerance = 1.0e-10;
  constexpr double                 anOffset   = 5.0e-7;
  NCollection_Array1<gp_Pnt2d>     aPoles(1, 3);
  const double                     aKnotValues[] = {0.0, 1.0};
  const int                        aMultValues[] = {3, 3};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 2);
  aPoles.ChangeAt(0) = gp_Pnt2d(-1.0, 1.0);
  aPoles.ChangeAt(1) = gp_Pnt2d(0.0, -1.0);
  aPoles.ChangeAt(2) = gp_Pnt2d(1.0, 1.0);
  const occ::handle<Geom2d_BSplineCurve> aCurve1 =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 2);
  const occ::handle<Geom2d_BSplineCurve> aCurve2 =
    occ::down_cast<Geom2d_BSplineCurve>(aCurve1->Translated(gp_Vec2d(0.0, anOffset)));
  ASSERT_FALSE(aCurve2.IsNull());

  Geom2dAdaptor_Curve   anAdaptor1(aCurve1), anAdaptor2(aCurve2);
  Geom2dInt_GInter      aTool;
  const IntRes2d_Domain aDomain1 = aTool.ComputeDomain(anAdaptor1, aTolerance);
  const IntRes2d_Domain aDomain2 = aTool.ComputeDomain(anAdaptor2, aTolerance);

  Geom2dInt_GInter anIntersection(anAdaptor1,
                                  aDomain1,
                                  anAdaptor2,
                                  aDomain2,
                                  aTolerance,
                                  aTolerance);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_EQ(anIntersection.NbSegments(), 0);
  EXPECT_EQ(anIntersection.NbPoints(), 0);
}

//==================================================================================================

TEST(Geom2dInt_GInterTest, NearlyParallelTouchingCurves_ContactIsKept)
{
  // The curves are y = x^2 and y = x^2 + E * (x - A)^2. They touch only at x = A and
  // are separated by more than the tolerance on one side elsewhere.
  constexpr double                 aTolerance = 1.0e-10;
  constexpr double                 anE        = 1.0e-6;
  constexpr double                 anA        = 0.1234567;
  NCollection_Array1<gp_Pnt2d>     aPoles1(1, 3), aPoles2(1, 3);
  const double                     aKnotValues[] = {0.0, 1.0};
  const int                        aMultValues[] = {3, 3};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 2);
  aPoles1.ChangeAt(0) = gp_Pnt2d(-1.0, 1.0);
  aPoles1.ChangeAt(1) = gp_Pnt2d(0.0, -1.0);
  aPoles1.ChangeAt(2) = gp_Pnt2d(1.0, 1.0);
  aPoles2.ChangeAt(0) = gp_Pnt2d(-1.0, 1.0 + anE * (1.0 + anA) * (1.0 + anA));
  aPoles2.ChangeAt(1) = gp_Pnt2d(0.0, -1.0 + anE * (anA * anA - 1.0));
  aPoles2.ChangeAt(2) = gp_Pnt2d(1.0, 1.0 + anE * (1.0 - anA) * (1.0 - anA));
  const occ::handle<Geom2d_BSplineCurve> aCurve1 =
    new Geom2d_BSplineCurve(aPoles1, aKnots, aMults, 2);
  const occ::handle<Geom2d_BSplineCurve> aCurve2 =
    new Geom2d_BSplineCurve(aPoles2, aKnots, aMults, 2);

  Geom2dAdaptor_Curve   anAdaptor1(aCurve1), anAdaptor2(aCurve2);
  Geom2dInt_GInter      aTool;
  const IntRes2d_Domain aDomain1 = aTool.ComputeDomain(anAdaptor1, aTolerance);
  const IntRes2d_Domain aDomain2 = aTool.ComputeDomain(anAdaptor2, aTolerance);

  Geom2dInt_GInter anIntersection(anAdaptor1,
                                  aDomain1,
                                  anAdaptor2,
                                  aDomain2,
                                  aTolerance,
                                  aTolerance);
  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_GE(anIntersection.NbPoints() + anIntersection.NbSegments(), 1);
}

TEST(Geom2dInt_GInterTest, CoincidentNoisySplines_OverlapGivesNoIsolatedPoints)
{
  constexpr int    THE_DEGREE = 5;
  constexpr double THE_NOISE  = 5.0e-11;
  constexpr double THE_TOL    = 1.0e-7;

  int        aStep  = 0;
  const auto aValue = [&aStep]() { return std::sin(21.0 + 2.3 * ++aStep); };

  NCollection_Array1<gp_Pnt2d> aPoles(1, THE_DEGREE + 1);
  for (int i = 1; i <= aPoles.Upper(); ++i)
  {
    const double aX = 10.0 * (i - 1) + 3.0 * aValue();
    const double aY = 8.0 * aValue();
    aPoles(i)       = gp_Pnt2d(aX, aY);
  }
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(THE_DEGREE + 1);

  const occ::handle<Geom2d_BSplineCurve> aCurve1 =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, THE_DEGREE);
  const occ::handle<Geom2d_BSplineCurve> aCurve2 =
    occ::down_cast<Geom2d_BSplineCurve>(aCurve1->Copy());
  for (const double aKnot : {0.3, 0.5, 0.7})
  {
    aCurve2->InsertKnot(aKnot);
  }
  for (int i = 1; i <= aCurve2->NbPoles(); ++i)
  {
    gp_Pnt2d     aPole = aCurve2->Pole(i);
    const double aDX   = THE_NOISE * aValue();
    const double aDY   = THE_NOISE * aValue();
    aPole.SetCoord(aPole.X() + aDX, aPole.Y() + aDY);
    aCurve2->SetPole(i, aPole);
  }

  const Geom2dAdaptor_Curve anAdaptor1(aCurve1, 0.2, 1.0);
  const Geom2dAdaptor_Curve anAdaptor2(aCurve2);
  const Geom2dInt_GInter    anIntersection(anAdaptor1, anAdaptor2, THE_TOL, THE_TOL);

  ASSERT_TRUE(anIntersection.IsDone());
  EXPECT_GT(anIntersection.NbSegments(), 0);
  EXPECT_EQ(anIntersection.NbPoints(), 0);
}

TEST(Geom2dInt_GInterTest, CircleAndCurveTangentAtItsEnd_EndPointIsReturned)
{
  // Curve ends on circle and follows it within rounding over last 1.0e-7 of its range.
  const std::array<gp_Pnt2d, 9> aCoordinates = {
    gp_Pnt2d(14.621713774333999, 17.1259050154645),
    gp_Pnt2d(13.484747444552999, 19.263821678703),
    gp_Pnt2d(12.000976747577999, 21.222309846081998),
    gp_Pnt2d(10.218080616546001, 22.898521886855001),
    gp_Pnt2d(8.2299811277390003, 24.205117399628001),
    gp_Pnt2d(6.167585428982, 25.132088667708999),
    gp_Pnt2d(4.0985208100330004, 25.722919031515001),
    gp_Pnt2d(2.0492708442810001, 26.017797957894999),
    gp_Pnt2d(3.5877550930150999e-14, 26.017797957894999)};
  NCollection_Array1<gp_Pnt2d> aPoles(1, static_cast<int>(aCoordinates.size()));
  for (size_t i = 0; i < aCoordinates.size(); ++i)
  {
    aPoles.ChangeAt(i) = aCoordinates[i];
  }
  const occ::handle<Geom2d_Circle> aCircle = new Geom2d_Circle(
    gp_Ax22d(gp_Pnt2d(3.552713678801e-15, 4.017797957895), gp_Dir2d(1.0, 0.0), gp_Dir2d(0.0, 1.0)),
    22.0);

  const Geom2dInt_GInter anIntersection(Geom2dAdaptor_Curve(aCircle),
                                        Geom2dAdaptor_Curve(new Geom2d_BezierCurve(aPoles)),
                                        1.0e-9,
                                        1.0e-9);

  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbPoints(), 1);
  EXPECT_EQ(anIntersection.Point(1).ParamOnSecond(), 1.0);
}

//==================================================================================================

TEST(Geom2dInt_GInterTest, FastParametrization_CrossingsAreFoundAtAnyParameterScale)
{
  // Same parabola and line on knot ranges 1 and 1.0e-7.
  constexpr double aTolerance = 1.0e-8;
  for (const double aScale : {1.0, 1.0e-7})
  {
    SCOPED_TRACE(testing::Message() << "parameter range " << aScale);
    NCollection_Array1<gp_Pnt2d> aPoles(1, 3), aLinePoles(1, 3);
    aPoles(1)     = gp_Pnt2d(0.0, 1.0);
    aPoles(2)     = gp_Pnt2d(1.0, -2.0);
    aPoles(3)     = gp_Pnt2d(2.0, 1.0);
    aLinePoles(1) = gp_Pnt2d(0.0, 0.0);
    aLinePoles(2) = gp_Pnt2d(1.0, 0.0);
    aLinePoles(3) = gp_Pnt2d(2.0, 0.0);
    NCollection_Array1<double> aKnots(1, 2);
    aKnots(1) = 0.0;
    aKnots(2) = aScale;
    NCollection_Array1<int> aMults(1, 2);
    aMults(1) = aMults(2) = 3;
    const Geom2dAdaptor_Curve aCurve(new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 2));
    const Geom2dAdaptor_Curve aLine(new Geom2d_BSplineCurve(aLinePoles, aKnots, aMults, 2));

    const Geom2dInt_GInter anIntersection(aCurve, aLine, aTolerance, aTolerance);

    ASSERT_TRUE(anIntersection.IsDone());
    ASSERT_EQ(anIntersection.NbPoints(), 2);
    EXPECT_EQ(anIntersection.NbSegments(), 0);
    for (int i = 1; i <= 2; ++i)
    {
      const IntRes2d_IntersectionPoint& aPoint = anIntersection.Point(i);
      EXPECT_LT(aCurve.EvalD0(aPoint.ParamOnFirst()).Distance(aLine.EvalD0(aPoint.ParamOnSecond())),
                aTolerance);
      const double aNormalized = aPoint.ParamOnFirst() / aScale;
      EXPECT_NEAR(6.0 * aNormalized * aNormalized - 6.0 * aNormalized + 1.0, 0.0, aTolerance);
    }
    EXPECT_GT(anIntersection.Point(1).Value().Distance(anIntersection.Point(2).Value()), 1.0);
  }
}
