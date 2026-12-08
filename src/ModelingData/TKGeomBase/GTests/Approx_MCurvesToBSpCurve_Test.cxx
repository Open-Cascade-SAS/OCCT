// Copyright (c) 2026 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in
// OCCT distribution for complete text of the license and disclaimer of any
// warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

#include <Approx_MCurvesToBSpCurve.hxx>
#include <AppParCurves_MultiCurve.hxx>
#include <AppParCurves_MultiPoint.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Sequence.hxx>
#include <Precision.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_XY.hxx>
#include <cmath>

#include <gtest/gtest.h>

namespace
{
AppParCurves_MultiCurve makeSegment(const gp_Pnt&   theP1,
                                    const gp_Pnt&   theP2,
                                    const gp_Pnt&   theP3,
                                    const gp_Pnt2d& theP2d1,
                                    const gp_Pnt2d& theP2d2,
                                    const gp_Pnt2d& theP2d3)
{
  NCollection_Array1<AppParCurves_MultiPoint> aPoints(1, 3);
  const gp_Pnt                                aP3d[] = {theP1, theP2, theP3};
  const gp_Pnt2d                              aP2d[] = {theP2d1, theP2d2, theP2d3};
  for (int anIndex = 1; anIndex <= 3; ++anIndex)
  {
    AppParCurves_MultiPoint aPoint(1, 1);
    aPoint.SetPoint(1, aP3d[anIndex - 1]);
    aPoint.SetPoint2d(2, aP2d[anIndex - 1]);
    aPoints(anIndex) = aPoint;
  }
  return AppParCurves_MultiCurve(aPoints);
}
} // namespace

TEST(Approx_MCurvesToBSpCurveTest, SingleSegmentKeepsBezier)
{
  NCollection_Sequence<AppParCurves_MultiCurve> aSegments;
  aSegments.Append(makeSegment(gp_Pnt(0, 0, 0),
                               gp_Pnt(0.5, 1, 0),
                               gp_Pnt(1, 0, 0),
                               gp_Pnt2d(0, 0),
                               gp_Pnt2d(0.5, 1),
                               gp_Pnt2d(1, 0)));

  Approx_MCurvesToBSpCurve aBuilder;
  aBuilder.Perform(aSegments);
  const AppParCurves_MultiBSpCurve& aResult = aBuilder.Value();
  EXPECT_EQ(aResult.Degree(), 2);
  EXPECT_EQ(aResult.Knots().Length(), 2);
  EXPECT_EQ(aResult.Multiplicities()(1), 3);
  EXPECT_EQ(aResult.Multiplicities()(2), 3);
}

TEST(Approx_MCurvesToBSpCurveTest, PreservesCommonC1Parameterization)
{
  NCollection_Sequence<AppParCurves_MultiCurve> aSegments;
  aSegments.Append(makeSegment(gp_Pnt(0, 0, 0),
                               gp_Pnt(0.5, 0, 0),
                               gp_Pnt(1, 0, 0),
                               gp_Pnt2d(0, 0),
                               gp_Pnt2d(0.5, 0),
                               gp_Pnt2d(1, 0)));
  aSegments.Append(makeSegment(gp_Pnt(1, 0, 0),
                               gp_Pnt(1.5, 0, 0),
                               gp_Pnt(2, 0, 0),
                               gp_Pnt2d(1, 0),
                               gp_Pnt2d(1.5, 0),
                               gp_Pnt2d(2, 0)));

  Approx_MCurvesToBSpCurve aBuilder;
  aBuilder.Perform(aSegments);
  const AppParCurves_MultiBSpCurve& aResult = aBuilder.Value();
  ASSERT_EQ(aResult.Degree(), 2);
  ASSERT_EQ(aResult.Multiplicities().Length(), 3);
  EXPECT_EQ(aResult.Multiplicities()(2), 1);
}

TEST(Approx_MCurvesToBSpCurveTest, FallsBackToC0ForDifferentComponentParameterization)
{
  const AppParCurves_MultiCurve                 aFirst  = makeSegment(gp_Pnt(0, 0, 0),
                                                     gp_Pnt(0.5, 0, 0),
                                                     gp_Pnt(1, 0, 0),
                                                     gp_Pnt2d(0, 0),
                                                     gp_Pnt2d(0.5, 0),
                                                     gp_Pnt2d(1, 0));
  const AppParCurves_MultiCurve                 aSecond = makeSegment(gp_Pnt(1, 0, 0),
                                                      gp_Pnt(1.5, 0, 0),
                                                      gp_Pnt(2, 0, 0),
                                                      gp_Pnt2d(1, 0),
                                                      gp_Pnt2d(2, 0),
                                                      gp_Pnt2d(3, 0));
  NCollection_Sequence<AppParCurves_MultiCurve> aSegments;
  aSegments.Append(aFirst);
  aSegments.Append(aSecond);

  Approx_MCurvesToBSpCurve aBuilder;
  aBuilder.Perform(aSegments);
  const AppParCurves_MultiBSpCurve& aResult = aBuilder.Value();
  ASSERT_EQ(aResult.Degree(), 2);
  ASSERT_EQ(aResult.Multiplicities().Length(), 3);
  EXPECT_EQ(aResult.Multiplicities()(2), 2);

  gp_Pnt   aExpected3d;
  gp_Pnt   anActual3d;
  gp_Pnt2d aExpected2d;
  gp_Pnt2d anActual2d;
  aFirst.Value(1, 0.5, aExpected3d);
  aResult.Value(1, 0.25, anActual3d);
  aFirst.Value(2, 0.5, aExpected2d);
  aResult.Value(2, 0.25, anActual2d);
  EXPECT_LE(aExpected3d.Distance(anActual3d), Precision::Confusion());
  EXPECT_LE(aExpected2d.Distance(anActual2d), Precision::PConfusion());

  aSecond.Value(1, 0.5, aExpected3d);
  aResult.Value(1, 0.75, anActual3d);
  aSecond.Value(2, 0.5, aExpected2d);
  aResult.Value(2, 0.75, anActual2d);
  EXPECT_LE(aExpected3d.Distance(anActual3d), Precision::Confusion());
  EXPECT_LE(aExpected2d.Distance(anActual2d), Precision::PConfusion());
}

TEST(Approx_MCurvesToBSpCurveTest, MixedDegreesAndComponentDimensionsPreserveSegments)
{
  const int aDimensions[][2] = {{0, 2}, {2, 0}, {1, 1}};
  for (const auto& aDimension : aDimensions)
  {
    const int aNb3d = aDimension[0];
    const int aNb2d = aDimension[1];
    SCOPED_TRACE(aNb3d);
    NCollection_Sequence<AppParCurves_MultiCurve> aSegments;
    for (int aSegment = 0; aSegment < 2; ++aSegment)
    {
      const int                                   aDegree = 2 + aSegment;
      NCollection_Array1<AppParCurves_MultiPoint> aPoles(size_t(aDegree + 1));
      for (int aPole = 0; aPole <= aDegree; ++aPole)
      {
        AppParCurves_MultiPoint aPoint(aNb3d, aNb2d);
        for (int aComponent = 1; aComponent <= aNb3d + aNb2d; ++aComponent)
        {
          const double aScale = aComponent == 2 && aSegment == 1 ? 2.0 : 1.0;
          const double aX     = aSegment + aScale * aPole / aDegree;
          if (aComponent <= aNb3d)
          {
            aPoint.SetPoint(aComponent, gp_Pnt(aX, 0, 0));
          }
          else
          {
            aPoint.SetPoint2d(aComponent, gp_Pnt2d(aX, 0));
          }
        }
        aPoles.ChangeAt(size_t(aPole)) = aPoint;
      }
      aSegments.Append(AppParCurves_MultiCurve(aPoles));
    }
    Approx_MCurvesToBSpCurve aBuilder;
    aBuilder.Perform(aSegments);
    const AppParCurves_MultiBSpCurve& aResult = aBuilder.Value();
    ASSERT_EQ(aResult.Degree(), 3);
    ASSERT_EQ(aResult.Multiplicities().Size(), 3u);
    EXPECT_EQ(aResult.Multiplicities().At(1), 3);
    for (int aSegment = 0; aSegment < 2; ++aSegment)
    {
      for (const double aU : {0.0, 0.25, 0.5, 0.75, 1.0})
      {
        for (int aComponent = 1; aComponent <= aNb3d + aNb2d; ++aComponent)
        {
          if (aComponent <= aNb3d)
          {
            gp_Pnt anExpected, anActual;
            aSegments.Value(aSegment + 1).Value(aComponent, aU, anExpected);
            aResult.Value(aComponent, (aSegment + aU) / 2, anActual);
            EXPECT_NEAR(anActual.Distance(anExpected), 0, 1.e-12);
          }
          else
          {
            gp_Pnt2d anExpected, anActual;
            aSegments.Value(aSegment + 1).Value(aComponent, aU, anExpected);
            aResult.Value(aComponent, (aSegment + aU) / 2, anActual);
            EXPECT_NEAR(anActual.Distance(anExpected), 0, 1.e-12);
          }
        }
      }
    }
  }
}

TEST(Approx_MCurvesToBSpCurveTest, CircleArcs_DecideContinuityPerJunction)
{
  // Circle arcs give C1 junctions with non-dyadic knot ratios. The 2D component differs
  // only in the start tangent length of the third arc, so the second junction stays C0.
  const double                                  anAngles[] = {0.0, 0.3, 1.0, 2.1};
  NCollection_Sequence<AppParCurves_MultiCurve> aSegments;
  for (int aSegment = 0; aSegment < 3; ++aSegment)
  {
    const double aStart = anAngles[aSegment];
    const double anEnd  = anAngles[aSegment + 1];
    const double aMid   = 0.5 * (aStart + anEnd);
    const double aCos   = std::cos(0.5 * (anEnd - aStart));
    const gp_XY  aP0(std::cos(aStart), std::sin(aStart));
    const gp_XY  aP1 = gp_XY(std::cos(aMid), std::sin(aMid)) / aCos;
    const gp_XY  aP2(std::cos(anEnd), std::sin(anEnd));
    const gp_XY  aQ1 = aSegment == 2 ? aP0 + 1.3 * (aP1 - aP0) : aP1;
    aSegments.Append(makeSegment(gp_Pnt(aP0.X(), aP0.Y(), 0.0),
                                 gp_Pnt(aP1.X(), aP1.Y(), 0.0),
                                 gp_Pnt(aP2.X(), aP2.Y(), 0.0),
                                 gp_Pnt2d(1.7 * aP0),
                                 gp_Pnt2d(1.7 * aQ1),
                                 gp_Pnt2d(1.7 * aP2)));
  }

  Approx_MCurvesToBSpCurve aBuilder;
  aBuilder.Perform(aSegments);
  const AppParCurves_MultiBSpCurve& aResult = aBuilder.Value();
  ASSERT_EQ(aResult.Degree(), 2);
  ASSERT_EQ(aResult.Multiplicities().Length(), 4);
  EXPECT_EQ(aResult.Multiplicities()(2), 1);
  EXPECT_EQ(aResult.Multiplicities()(3), 2);
  ASSERT_EQ(aResult.NbPoles(), 6);

  const NCollection_Array1<double>& aKnots = aResult.Knots();
  for (int aSegment = 1; aSegment <= 3; ++aSegment)
  {
    for (const double aU : {0.0, 0.3, 0.7, 1.0})
    {
      const double aParam = aKnots(aSegment) + aU * (aKnots(aSegment + 1) - aKnots(aSegment));
      gp_Pnt       anExpected3d, anActual3d;
      gp_Pnt2d     anExpected2d, anActual2d;
      aSegments.Value(aSegment).Value(1, aU, anExpected3d);
      aSegments.Value(aSegment).Value(2, aU, anExpected2d);
      aResult.Value(1, aParam, anActual3d);
      aResult.Value(2, aParam, anActual2d);
      EXPECT_NEAR(anActual3d.Distance(anExpected3d), 0.0, 1.0e-12) << aSegment << " " << aU;
      EXPECT_NEAR(anActual2d.Distance(anExpected2d), 0.0, 1.0e-12) << aSegment << " " << aU;
    }
  }
}
