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

#include <Standard_DomainError.hxx>
#include <gtest/gtest.h>
#include <Approx_CurveOnSurface.hxx>
#include <Geom2d_Curve.hxx>
#include <GeomAbs_Shape.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_Line.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <Precision.hxx>
#include <ProjLib_CompProjectedCurve.hxx>
#include <gp.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>

#include <algorithm>
#include <cmath>

namespace
{
// Flat cone with apex at origin and axis along Z.
constexpr double THE_FLAT_CONE_ANGLE = 1.5705;

//==================================================================================================

// Makes C1 cubic spiral around Z axis at Z = -0.2.
// Radius grows by 5 percent of theRadius per radian.
occ::handle<Geom_BSplineCurve> makeSpiral(const double theRadius,
                                          const double theStartAngle,
                                          const double theTurnAngle,
                                          const int    theNbSpans)
{
  constexpr double           aGrowth = 0.05;
  const double               aStep   = theTurnAngle / theNbSpans;
  NCollection_Array1<gp_Pnt> aPoles(1, 2 * theNbSpans + 2);
  NCollection_Array1<double> aKnots(1, theNbSpans + 1);
  NCollection_Array1<int>    aMults(1, theNbSpans + 1);
  for (int i = 0; i <= theNbSpans; ++i)
  {
    const double anAngle = theStartAngle + i * aStep;
    const double aRadius = theRadius * (1.0 + aGrowth * i * aStep);
    const double aSpeed  = theRadius * aGrowth;
    const gp_Pnt aPoint(aRadius * std::cos(anAngle), aRadius * std::sin(anAngle), -0.2);
    const gp_Vec aThird = gp_Vec(aSpeed * std::cos(anAngle) - aRadius * std::sin(anAngle),
                                 aSpeed * std::sin(anAngle) + aRadius * std::cos(anAngle),
                                 0.0)
                          * (aStep / 3.0);
    if (i > 0)
    {
      aPoles(2 * i + 1) = aPoint.Translated(-aThird);
    }
    if (i < theNbSpans)
    {
      aPoles(2 * i + 2) = aPoint.Translated(aThird);
    }
    aKnots(i + 1) = i * aStep * theRadius;
    aMults(i + 1) = 2;
  }
  aPoles.ChangeFirst() =
    gp_Pnt(theRadius * std::cos(theStartAngle), theRadius * std::sin(theStartAngle), -0.2);
  const double aLastAngle  = theStartAngle + theTurnAngle;
  const double aLastRadius = theRadius * (1.0 + aGrowth * theTurnAngle);
  aPoles.ChangeLast() =
    gp_Pnt(aLastRadius * std::cos(aLastAngle), aLastRadius * std::sin(aLastAngle), -0.2);
  aMults.ChangeFirst() = 4;
  aMults.ChangeLast()  = 4;
  return new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
}

//==================================================================================================

// Checks that parts cover whole curve and each sample is nearest cone point.
void checkProjectionOnFlatCone(const occ::handle<Geom_BSplineCurve>& theCurve, const int theNbParts)
{
  const occ::handle<GeomAdaptor_Surface> aSurface = new GeomAdaptor_Surface(
    new Geom_ConicalSurface(gp_Ax3(gp::Origin(), gp::DZ()), THE_FLAT_CONE_ANGLE, 0.0),
    0.0,
    2.0 * M_PI,
    0.0,
    2000.0);
  const occ::handle<GeomAdaptor_Curve> aCurve = new GeomAdaptor_Curve(theCurve);
  ProjLib_CompProjectedCurve           aProjection(1.e-6, aSurface, aCurve);
  ASSERT_EQ(aProjection.NbCurves(), theNbParts);

  double aPrevious = aCurve->FirstParameter();
  for (int aPart = 1; aPart <= theNbParts; ++aPart)
  {
    double aFirst = 0.0, aLast = 0.0;
    aProjection.Bounds(aPart, aFirst, aLast);
    EXPECT_NEAR(aFirst, aPrevious, Precision::Confusion());
    aPrevious = aLast;

    constexpr int aNbSamples = 20;
    for (int i = 0; i <= aNbSamples; ++i)
    {
      const double   aParam  = aFirst + (aLast - aFirst) * i / aNbSamples;
      const gp_Pnt   aPoint  = aCurve->EvalD0(aParam);
      const gp_Pnt2d aUV     = aProjection.EvalD0(aParam);
      const double   aRadius = std::hypot(aPoint.X(), aPoint.Y());
      const double   anExpectedV =
        aRadius * std::sin(THE_FLAT_CONE_ANGLE) + aPoint.Z() * std::cos(THE_FLAT_CONE_ANGLE);
      const double anExpectedDistance = std::abs(aRadius * std::cos(THE_FLAT_CONE_ANGLE)
                                                 - aPoint.Z() * std::sin(THE_FLAT_CONE_ANGLE));
      EXPECT_NEAR(aUV.Y(), anExpectedV, 1.e-5);
      EXPECT_NEAR(aPoint.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), anExpectedDistance, 1.e-5);
    }
  }
  EXPECT_NEAR(aPrevious, aCurve->LastParameter(), Precision::Confusion());
}
} // namespace

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, SeamBoundaryIsNotReplacedByConeApex)
{
  // Curve crosses seam twice. Apex satisfies equations for V = 0, but it is a saddle point.
  checkProjectionOnFlatCone(makeSpiral(10.0, -2.6, 12.0, 16), 3);
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, ProjectionDoesNotJumpToConeApex)
{
  checkProjectionOnFlatCone(makeSpiral(500.0, -2.6, 6.0, 8), 2);
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, BranchContinuesAfterMinimumBecomesMaximum)
{
  // S(u,v)=(2u-1,(2u-1)^2,v). Point (0,y,z) projects to u=0.5, for y > 0.5 it is not a minimum.
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.ChangeAt(0)                              = gp_Pnt(-1.0, 1.0, 0.0);
  aPoles.ChangeAt(1)                              = gp_Pnt(0.0, -1.0, 0.0);
  aPoles.ChangeAt(2)                              = gp_Pnt(1.0, 1.0, 0.0);
  const occ::handle<GeomAdaptor_Surface> aSurface = new GeomAdaptor_Surface(
    new Geom_SurfaceOfLinearExtrusion(new Geom_BezierCurve(aPoles), gp_Dir(0.0, 0.0, 1.0)),
    0.0,
    1.0,
    -1.0,
    3.0);
  const occ::handle<GeomAdaptor_Curve> aCurve =
    new GeomAdaptor_Curve(new Geom_Line(gp_Pnt(0.0, 0.1, 0.0), gp_Dir(0.0, 1.0, 1.0)), 0.0, 1.0);
  ProjLib_CompProjectedCurve aProjection(aSurface, aCurve, 1.e-7, 1.e-7);
  ASSERT_EQ(aProjection.NbCurves(), 1);
  double aFirst = 0.0, aLast = 0.0;
  aProjection.Bounds(1, aFirst, aLast);
  EXPECT_NEAR(aFirst, 0.0, Precision::PConfusion());
  EXPECT_NEAR(aLast, 1.0, Precision::PConfusion());
  EXPECT_NEAR(aProjection.EvalD0(1.0).X(), 0.5, Precision::Confusion());
  EXPECT_NEAR(aProjection.EvalD0(1.0).Y(), std::sqrt(0.5), Precision::Confusion());
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, CollapsedSurfaceSideIsNotProjection)
{
  // Side U = 0 is collapsed to origin. Offset is normal to one iso line there, but not to surface.
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  aPoles.SetValue(1, 1, gp::Origin());
  aPoles.SetValue(1, 2, gp::Origin());
  aPoles.SetValue(2, 1, gp_Pnt(10.0, -5.0, 0.0));
  aPoles.SetValue(2, 2, gp_Pnt(10.0, 5.0, 0.0));
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_BezierSurface(aPoles));
  const occ::handle<GeomAdaptor_Curve> aCurve =
    new GeomAdaptor_Curve(new Geom_Line(gp_Pnt(-1.0, 4.0, 1.0), gp_Dir(1.0, 0.0, 0.0)), 0.0, 0.5);
  const ProjLib_CompProjectedCurve aProjection(aSurface, aCurve, 1.e-7, 1.e-7);
  EXPECT_EQ(aProjection.NbCurves(), 0);
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, CurveCornerLeavesBoundedSurface)
{
  NCollection_Array2<gp_Pnt> aSurfacePoles(1, 2, 1, 2);
  for (size_t i = 0; i < 2; ++i)
  {
    for (size_t j = 0; j < 2; ++j)
    {
      aSurfacePoles.ChangeAt(i, j) = gp_Pnt(double(i), double(j), 0.0);
    }
  }
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_BezierSurface(aSurfacePoles));
  const double                     aParameters[] = {0.0, 0.552, 0.553, 0.554, 1.0};
  const NCollection_Array1<double> aKnots(aParameters[0], 1, 5);
  NCollection_Array1<gp_Pnt>       aPoles(1, 5);
  NCollection_Array1<int>          aMults(1, 5);
  for (size_t i = 0; i < aKnots.Size(); ++i)
  {
    aPoles.ChangeAt(i) = gp_Pnt(i == 2 ? 1.2 : 0.5, aKnots.At(i), 0.1);
    aMults.ChangeAt(i) = (i == 0 || i + 1 == aKnots.Size()) ? 2 : 1;
  }
  const occ::handle<GeomAdaptor_Curve> aCurve =
    new GeomAdaptor_Curve(new Geom_BSplineCurve(aPoles, aKnots, aMults, 1));
  ProjLib_CompProjectedCurve aProjection(Precision::Confusion(), aSurface, aCurve);
  ASSERT_EQ(aProjection.NbCurves(), 2);
  double aFirst, aLast;
  aProjection.Bounds(1, aFirst, aLast);
  EXPECT_DOUBLE_EQ(aFirst, 0.0);
  EXPECT_NEAR(aLast, 0.552 + 0.001 * 0.5 / 0.7, Precision::PConfusion());
  aProjection.Bounds(2, aFirst, aLast);
  EXPECT_NEAR(aFirst, 0.554 - 0.001 * 0.5 / 0.7, Precision::PConfusion());
  EXPECT_DOUBLE_EQ(aLast, 1.0);
}

TEST(ProjLib_CompProjectedCurveTest, SurfaceCrossingsFollowCurveParameters)
{
  const double                     aUKnotValues[] = {0.0, 1.0};
  const double                     aVKnotValues[] = {0.0, 0.25, 0.5, 1.0};
  const int                        aUMultValues[] = {2, 2};
  const int                        aVMultValues[] = {2, 1, 1, 2};
  const double                     aYValues[]     = {0.0, 0.7, 0.9, 1.0};
  const NCollection_Array1<double> aUKnots(aUKnotValues[0], 1, 2);
  const NCollection_Array1<double> aVKnots(aVKnotValues[0], 1, 4);
  const NCollection_Array1<int>    aUMults(aUMultValues[0], 1, 2);
  const NCollection_Array1<int>    aVMults(aVMultValues[0], 1, 4);
  for (const bool isU : {false, true})
  {
    SCOPED_TRACE(isU);
    NCollection_Array2<gp_Pnt> aPoles(1, isU ? 4 : 2, 1, isU ? 2 : 4);
    for (size_t anIndex = 0; anIndex < 4; ++anIndex)
    {
      for (size_t aLinearIndex = 0; aLinearIndex < 2; ++aLinearIndex)
      {
        aPoles.ChangeAt(isU ? anIndex : aLinearIndex, isU ? aLinearIndex : anIndex) =
          gp_Pnt(isU ? aYValues[anIndex] : double(aLinearIndex),
                 isU ? double(aLinearIndex) : aYValues[anIndex],
                 0.0);
      }
    }
    const occ::handle<GeomAdaptor_Surface> aSurface =
      new GeomAdaptor_Surface(new Geom_BSplineSurface(aPoles,
                                                      isU ? aVKnots : aUKnots,
                                                      isU ? aUKnots : aVKnots,
                                                      isU ? aVMults : aUMults,
                                                      isU ? aUMults : aVMults,
                                                      1,
                                                      1));
    for (const bool isReversed : {false, true})
    {
      for (const bool isTrimmed : {false, true})
      {
        SCOPED_TRACE(isReversed);
        SCOPED_TRACE(isTrimmed);
        const double                         aStart     = isReversed ? 1.0 : 0.0;
        const double                         aDirection = isReversed ? -1.0 : 1.0;
        const double                         aFirst     = isTrimmed ? 0.05 : 0.0;
        const double                         aLast      = isTrimmed ? 0.95 : 1.0;
        const occ::handle<GeomAdaptor_Curve> aCurve     = new GeomAdaptor_Curve(
          new Geom_Line(gp_Pnt(isU ? aStart : 0.5, isU ? 0.5 : aStart, 0.0),
                        gp_Dir(isU ? aDirection : 0.0, isU ? 0.0 : aDirection, 0.0)),
          aFirst,
          aLast);
        ProjLib_CompProjectedCurve aProjection(Precision::Confusion(), aSurface, aCurve);
        ASSERT_EQ(aProjection.NbCurves(), 1);
        for (const GeomAbs_Shape aContinuity : {GeomAbs_C1, GeomAbs_C2})
        {
          SCOPED_TRACE(aContinuity);
          const int aNbIntervals = aProjection.NbIntervals(aContinuity);
          ASSERT_EQ(aNbIntervals, 3);
          NCollection_Array1<double> anIntervals(1, aNbIntervals + 1);
          aProjection.Intervals(anIntervals, aContinuity);
          EXPECT_DOUBLE_EQ(anIntervals.At(0), aFirst);
          EXPECT_NEAR(anIntervals.At(1), isReversed ? 0.1 : 0.7, Precision::PConfusion());
          EXPECT_NEAR(anIntervals.At(2), isReversed ? 0.3 : 0.9, Precision::PConfusion());
          EXPECT_DOUBLE_EQ(anIntervals.At(3), aLast);
        }
      }
    }
  }
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, RegularProjectionNearSingularSurfaceDerivatives)
{
  // S(u,v)=(u*u,u+v,0), C(t)=(t,0,0): the pcurve is (sqrt(t),-sqrt(t)).
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.ChangeAt(0)                            = gp_Pnt(0.0, 0.0, 0.0);
  aPoles.ChangeAt(1)                            = gp_Pnt(0.0, 0.5, 0.0);
  aPoles.ChangeAt(2)                            = gp_Pnt(1.0, 1.0, 0.0);
  const occ::handle<Geom_BezierCurve>    aBasis = new Geom_BezierCurve(aPoles);
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_SurfaceOfLinearExtrusion(aBasis, gp_Dir(0.0, 1.0, 0.0)),
                            0.0,
                            1.0,
                            -2.0,
                            2.0);
  constexpr double aParameterTolerance = 1.e-13;
  // At u=1e-6, D2 amplifies the relative parameter error by a factor of eight.
  constexpr double aRelativeDerivativeTolerance = 1.e-6;
  for (const double aFirst : {1.e-12, 0.25})
  {
    SCOPED_TRACE(aFirst);
    const occ::handle<GeomAdaptor_Curve> aCurve =
      new GeomAdaptor_Curve(new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                            aFirst,
                            1.0);
    ProjLib_CompProjectedCurve aProjection(aSurface,
                                           aCurve,
                                           aParameterTolerance,
                                           aParameterTolerance);
    ASSERT_EQ(aProjection.NbCurves(), 1);
    double aStart, anEnd;
    aProjection.Bounds(1, aStart, anEnd);
    ASSERT_TRUE(std::isfinite(aStart));
    ASSERT_TRUE(std::isfinite(anEnd));
    ASSERT_LE(aStart, aFirst);
    ASSERT_GE(anEnd, aFirst);

    const double              anExpectedU  = std::sqrt(aFirst);
    const double              anExpectedD1 = 0.5 / anExpectedU;
    const double              anExpectedD2 = -0.25 / (aFirst * anExpectedU);
    const Geom2d_Curve::ResD1 aD1          = aProjection.EvalD1(aFirst);
    const Geom2d_Curve::ResD2 aD2          = aProjection.EvalD2(aFirst);
    for (const gp_Pnt2d& aPoint : {aD1.Point, aD2.Point})
    {
      EXPECT_NEAR(aPoint.X(), anExpectedU, aParameterTolerance);
      EXPECT_NEAR(aPoint.Y(), -anExpectedU, aParameterTolerance);
      EXPECT_LE(aSurface->EvalD0(aPoint.X(), aPoint.Y()).Distance(aCurve->EvalD0(aFirst)),
                Precision::Confusion());
    }
    // The inverse point is resolved first; the remaining relative error is derivative arithmetic.
    for (const gp_Vec2d& aDerivative : {aD1.D1, aD2.D1})
    {
      EXPECT_NEAR(aDerivative.X(), anExpectedD1, anExpectedD1 * aRelativeDerivativeTolerance);
      EXPECT_NEAR(aDerivative.Y(), -anExpectedD1, anExpectedD1 * aRelativeDerivativeTolerance);
    }
    EXPECT_NEAR(aD2.D2.X(), anExpectedD2, std::abs(anExpectedD2) * aRelativeDerivativeTolerance);
    EXPECT_NEAR(aD2.D2.Y(), -anExpectedD2, std::abs(anExpectedD2) * aRelativeDerivativeTolerance);
  }
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, ProjectionDerivativesIncludeNormalOffsetCurvature)
{
  // S(u,v)=(u,u*u,v), C(t)=(0,t,0): the positive branch has u=sqrt(t-0.5).
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.ChangeAt(0)                            = gp_Pnt(0.0, 0.0, 0.0);
  aPoles.ChangeAt(1)                            = gp_Pnt(0.5, 0.0, 0.0);
  aPoles.ChangeAt(2)                            = gp_Pnt(1.0, 1.0, 0.0);
  const occ::handle<Geom_BezierCurve>    aBasis = new Geom_BezierCurve(aPoles);
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_SurfaceOfLinearExtrusion(aBasis, gp_Dir(0.0, 0.0, 1.0)),
                            0.0,
                            1.0,
                            -1.0,
                            1.0);
  const occ::handle<GeomAdaptor_Curve> aCurve =
    new GeomAdaptor_Curve(new Geom_Line(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 1.0, 0.0)), 0.75, 1.0);
  ProjLib_CompProjectedCurve aProjection(aSurface, aCurve, 1.e-13, 1.e-13);
  ASSERT_EQ(aProjection.NbCurves(), 1);
  const Geom2d_Curve::ResD1 aD1 = aProjection.EvalD1(0.75);
  const Geom2d_Curve::ResD2 aD2 = aProjection.EvalD2(0.75);
  EXPECT_NEAR(aD1.Point.X(), 0.5, Precision::PConfusion());
  EXPECT_NEAR(aD1.Point.Y(), 0.0, Precision::PConfusion());
  EXPECT_NEAR(aD2.Point.X(), 0.5, Precision::PConfusion());
  EXPECT_NEAR(aD2.Point.Y(), 0.0, Precision::PConfusion());
  constexpr double aDerivativeTolerance = 1.e-6;
  EXPECT_NEAR(aD1.D1.X(), 1.0, aDerivativeTolerance);
  EXPECT_NEAR(aD1.D1.Y(), 0.0, aDerivativeTolerance);
  EXPECT_NEAR(aD2.D1.X(), 1.0, aDerivativeTolerance);
  EXPECT_NEAR(aD2.D1.Y(), 0.0, aDerivativeTolerance);
  EXPECT_NEAR(aD2.D2.X(), -2.0, 2.0 * aDerivativeTolerance);
  EXPECT_NEAR(aD2.D2.Y(), 0.0, aDerivativeTolerance);
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, EvalD0_AroundBranchEnd_ReturnsProjections)
{
  // u is a root of 2u^3 - 3u - t; negative branch ends at t = sqrt(2).
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.ChangeAt(0)                            = gp_Pnt(-3.0, 9.0, 0.0);
  aPoles.ChangeAt(1)                            = gp_Pnt(0.0, -9.0, 0.0);
  aPoles.ChangeAt(2)                            = gp_Pnt(3.0, 9.0, 0.0);
  const occ::handle<Geom_BezierCurve>    aBasis = new Geom_BezierCurve(aPoles);
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_SurfaceOfLinearExtrusion(aBasis, gp_Dir(0.0, 0.0, 1.0)),
                            0.0,
                            1.0,
                            -1.0,
                            1.0);
  const occ::handle<GeomAdaptor_Curve> aCurve =
    new GeomAdaptor_Curve(new Geom_Line(gp_Pnt(0.0, 2.0, 0.0), gp_Dir(1.0, 0.0, 0.0)), -3.0, 3.0);
  constexpr double                 aTolerance = 1.0e-7;
  const ProjLib_CompProjectedCurve aProjection(aSurface, aCurve, aTolerance, aTolerance);
  ASSERT_GE(aProjection.NbCurves(), 1);

  for (int aCurveIndex = 1; aCurveIndex <= aProjection.NbCurves(); ++aCurveIndex)
  {
    double aFirst = 0.0;
    double aLast  = 0.0;
    aProjection.Bounds(aCurveIndex, aFirst, aLast);
    constexpr int aNbSamples = 2000;
    for (int i = 0; i <= aNbSamples; ++i)
    {
      const double   aT     = aFirst + (aLast - aFirst) * i / aNbSamples;
      const gp_Pnt2d aPoint = aProjection.EvalD0(aT);
      const double   aU     = 6.0 * aPoint.X() - 3.0;
      // Point is within a few tolerances of a root, and slope of polynomial is below 60.
      EXPECT_NEAR(2.0 * aU * aU * aU - 3.0 * aU, aT, 1.0e-4) << "t = " << aT;
      EXPECT_NEAR(aPoint.Y(), 0.0, 10.0 * aTolerance) << "t = " << aT;
    }
  }

  for (const double aStep : {1.0e-6, 1.0e-5, 1.0e-4, 1.0e-3})
  {
    const double aU = 6.0 * aProjection.EvalD0(std::sqrt(2.0) + aStep).X() - 3.0;
    EXPECT_NEAR(aU, 2.0 * std::sqrt(0.5), aStep) << "step = " << aStep;
  }
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, Init_BranchEndsInsideSurface_PartCanBeApproximated)
{
  // u is a root of 2u^3 - 3u - t; negative branch ends at t = sqrt(2).
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.ChangeAt(0)                            = gp_Pnt(-3.0, 9.0, 0.0);
  aPoles.ChangeAt(1)                            = gp_Pnt(0.0, -9.0, 0.0);
  aPoles.ChangeAt(2)                            = gp_Pnt(3.0, 9.0, 0.0);
  const occ::handle<Geom_BezierCurve>    aBasis = new Geom_BezierCurve(aPoles);
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_SurfaceOfLinearExtrusion(aBasis, gp_Dir(0.0, 0.0, 1.0)),
                            0.0,
                            1.0,
                            -1.0,
                            1.0);
  const occ::handle<GeomAdaptor_Curve> aCurve =
    new GeomAdaptor_Curve(new Geom_Line(gp_Pnt(0.0, 2.0, 0.0), gp_Dir(1.0, 0.0, 0.0)), -3.0, 3.0);
  const occ::handle<ProjLib_CompProjectedCurve> aProjection =
    new ProjLib_CompProjectedCurve(aSurface, aCurve, 1.0e-7, 1.0e-7);
  ASSERT_EQ(aProjection->NbCurves(), 2);

  double aFirst = 0.0, aLast = 0.0;
  aProjection->Bounds(1, aFirst, aLast);
  EXPECT_NEAR(aLast, std::sqrt(2.0), 1.0e-5);

  constexpr double      aTolerance = 1.0e-4;
  Approx_CurveOnSurface anApprox(aProjection, aSurface, aFirst, aLast, aTolerance);
  anApprox.Perform(16, 14, GeomAbs_C2);
  ASSERT_TRUE(anApprox.HasResult());
  EXPECT_LT(anApprox.MaxError3d(), 10.0 * aTolerance);
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, Init_BranchEndsInsideSurface_CoversAllPerpendicularFeet)
{
  // A line over an extruded Bezier profile. Where line passes a centre of curvature, a branch of
  // projections ends inside surface, and next one overlaps it.
  struct Profile
  {
    double Ordinates[5]; // Y of Bezier poles, whose X is their index from 0
    double LineY;        // Y of projected line, which is parallel to X axis
    double First;        // start of curve range over which profile has a perpendicular foot
  };

  const Profile aProfiles[] = {{{2.0, 0.0, -3.0, -1.0, -1.0}, 1.0, 0.0},
                               {{1.0, 0.0, 2.0, 2.0, -2.0}, 2.0, 0.5233},
                               {{1.0, 2.0, -2.0, -1.0, 2.0}, 2.0, 0.0},
                               {{0.0, 1.0, 1.0, -3.0, 2.0}, 2.0, 0.0}};
  for (const Profile& aProfile : aProfiles)
  {
    SCOPED_TRACE(testing::Message() << "profile " << (&aProfile - aProfiles));
    NCollection_Array1<gp_Pnt> aPoles(1, 5);
    for (size_t i = 0; i < 5; ++i)
    {
      aPoles.ChangeAt(i) = gp_Pnt(static_cast<double>(i), aProfile.Ordinates[i], 0.0);
    }
    const occ::handle<Geom_BezierCurve>    aBasis = new Geom_BezierCurve(aPoles);
    const occ::handle<GeomAdaptor_Surface> aSurface =
      new GeomAdaptor_Surface(new Geom_SurfaceOfLinearExtrusion(aBasis, gp_Dir(0.0, 0.0, 1.0)),
                              0.0,
                              1.0,
                              -1.0,
                              1.0);
    constexpr double                     aLastParam = 4.0;
    const occ::handle<GeomAdaptor_Curve> aCurve =
      new GeomAdaptor_Curve(new Geom_Line(gp_Pnt(0.0, aProfile.LineY, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                            0.0,
                            aLastParam);
    const ProjLib_CompProjectedCurve aProjection(aSurface, aCurve, 1.0e-7, 1.0e-7);
    ASSERT_GE(aProjection.NbCurves(), 1);

    double aCovered = aProfile.First;
    for (int aPart = 1; aPart <= aProjection.NbCurves(); ++aPart)
    {
      double aFirst = 0.0;
      double aLast  = 0.0;
      aProjection.Bounds(aPart, aFirst, aLast);
      EXPECT_NEAR(aFirst, aCovered, 1.0e-4);
      aCovered = aLast;

      gp_Pnt        aPrevious;
      constexpr int aNbSamples = 2000;
      for (int i = 0; i <= aNbSamples; ++i)
      {
        const double aT               = std::min(aLast, aFirst + (aLast - aFirst) * i / aNbSamples);
        const auto [aPoint, aTangent] = aBasis->EvalD1(aProjection.EvalD0(aT).X());
        const gp_Vec anOffset(aCurve->EvalD0(aT), aPoint);
        EXPECT_NEAR(anOffset.Dot(aTangent) / aTangent.Magnitude(), 0.0, 1.0e-4) << "t = " << aT;
        if (i > 0)
        {
          // Point moves as square root of parameter near end of a branch.
          EXPECT_LT(aPoint.Distance(aPrevious), 0.2) << "t = " << aT;
        }
        aPrevious = aPoint;
      }
    }
    EXPECT_NEAR(aCovered, aLastParam, 1.0e-7);
  }
}

//==================================================================================================

namespace
{
// Line above trough z = x^2: below height 1.45 a minimum foot near x = 1 overlaps a saddle.
ProjLib_CompProjectedCurve projectAboveTrough(const double theFirstU = 0.0)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  for (int aColumn = 1; aColumn <= 2; ++aColumn)
  {
    const double aY    = 2.0 * (aColumn - 1);
    aPoles(1, aColumn) = gp_Pnt(-1.0, aY, 1.0);
    aPoles(2, aColumn) = gp_Pnt(0.0, aY, -1.0);
    aPoles(3, aColumn) = gp_Pnt(1.0, aY, 1.0);
  }
  NCollection_Array1<gp_Pnt> aLine(1, 2);
  aLine(1) = gp_Pnt(0.1, 0.5, 2.0);
  aLine(2) = gp_Pnt(0.1, 1.5, 0.0);
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_BezierSurface(aPoles), theFirstU, 1.0, 0.0, 1.0);
  return ProjLib_CompProjectedCurve(aSurface,
                                    new GeomAdaptor_Curve(new Geom_BezierCurve(aLine)),
                                    1.0e-7,
                                    1.0e-7);
}
} // namespace

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, Init_MinimumOverlapsSaddle_MinimumKeepsItsRange)
{
  const ProjLib_CompProjectedCurve aProjection = projectAboveTrough();
  ASSERT_EQ(aProjection.NbCurves(), 2);

  double aFirst = 0.0, aLast = 0.0;
  aProjection.Bounds(1, aFirst, aLast);
  EXPECT_NEAR(aFirst, 0.0, Precision::PConfusion());
  EXPECT_NEAR(aLast, 0.275, 1.0e-6);
  aProjection.Bounds(2, aFirst, aLast);
  EXPECT_NEAR(aFirst, 0.275, 1.0e-6);
  EXPECT_NEAR(aLast, 1.0, Precision::PConfusion());

  // Foot of saddle point is near middle, foot of minimum on side x > 0.
  EXPECT_NEAR(aProjection.EvalD0(0.2).X(), 0.5, 0.05);
  for (const double aParameter : {0.3, 0.5, 0.62, 0.9})
  {
    const double aX = 2.0 * aProjection.EvalD0(aParameter).X() - 1.0;
    EXPECT_GT(aX, 0.0);
    EXPECT_NEAR(aX - 0.1 + 2.0 * aX * (aX * aX - 2.0 + 2.0 * aParameter), 0.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, Init_SaddleLeavesSurface_SaddleKeepsItsRange)
{
  constexpr double                 aFirstU     = 0.45;
  const ProjLib_CompProjectedCurve aProjection = projectAboveTrough(aFirstU);
  ASSERT_EQ(aProjection.NbCurves(), 2);

  double aFirst = 0.0, aLast = 0.0, aNextFirst = 0.0, aNextLast = 0.0;
  aProjection.Bounds(1, aFirst, aLast);
  aProjection.Bounds(2, aNextFirst, aNextLast);
  EXPECT_NEAR(aFirst, 0.0, Precision::PConfusion());
  EXPECT_NEAR(aNextFirst, aLast, 1.0e-6);
  EXPECT_NEAR(aNextLast, 1.0, Precision::PConfusion());
  // Saddle point is followed to bound of surface, past start of minimum.
  EXPECT_GT(aLast, 0.4);
  EXPECT_NEAR(aProjection.EvalD0(aLast).X(), aFirstU, 1.0e-5);
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, EvalD0_BetweenNeighbourParts_ReturnsProjection)
{
  const ProjLib_CompProjectedCurve aProjection = projectAboveTrough();
  ASSERT_EQ(aProjection.NbCurves(), 2);

  double aFirst = 0.0, aLast = 0.0, aNextFirst = 0.0, aNextLast = 0.0;
  aProjection.Bounds(1, aFirst, aLast);
  aProjection.Bounds(2, aNextFirst, aNextLast);
  ASSERT_LE(aNextFirst - aLast, Precision::PConfusion());
  // Line has Y coordinate 0.5 + t, and surface V = Y / 2.
  const double aMiddle = 0.5 * (aLast + aNextFirst);
  EXPECT_NEAR(aProjection.EvalD0(aMiddle).Y(), 0.5 * (0.5 + aMiddle), 1.0e-6);
  EXPECT_NEAR(aProjection.EvalD0(aNextLast + 0.5 * Precision::PConfusion()).Y(), 0.75, 1.0e-6);
  EXPECT_THROW(static_cast<void>(aProjection.EvalD0(aNextLast + 0.1)), Standard_DomainError);
}
