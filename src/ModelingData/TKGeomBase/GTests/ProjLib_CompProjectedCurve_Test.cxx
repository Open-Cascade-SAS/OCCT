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
