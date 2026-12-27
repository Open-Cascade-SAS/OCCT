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

#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <GeomProjLib.hxx>
#include <GeomProjLib_ProjectedCurve.hxx>
#include <Adaptor2d_Curve2d.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec2d.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <ProjLib_ProjectOnPlane.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_Line.hxx>
#include <NCollection_Array2.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom_OffsetCurve.hxx>
#include <Geom_Hyperbola.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_Parabola.hxx>
#include <Geom_Plane.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <GeomConvert.hxx>
#include <ProjLib_ComputeApproxOnPolarSurface.hxx>
#include <gp_Ax3.hxx>
#include <gp.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Vec.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace
{
occ::handle<Geom_Plane> makeOCC31661Plane()
{
  return new Geom_Plane(gp_Pln(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
}

gp_Ax2 makeOCC31661CurveAxis()
{
  return gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 1.0, 1.0), gp_Dir(2.0, 0.0, -2.0));
}
} // namespace

//==================================================================================================

TEST(GeomProjLibTest, ConeHyperbolaProjectionPreservesParameters)
{
  const double                           anAngle = M_PI / 12.0;
  const occ::handle<Geom_ConicalSurface> aCone   = new Geom_ConicalSurface(gp_Ax3(), anAngle, 0.0);
  const gp_Ax2 aFrame(gp_Pnt(39.0, 0.0, 0.0), gp_Dir(-1.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0));
  const occ::handle<Geom_Hyperbola> aCurve =
    new Geom_Hyperbola(aFrame, 39.0 / std::tan(anAngle), 39.0);
  for (const double aLimit : {1.0, 5.0, 9.0})
  {
    SCOPED_TRACE(aLimit);
    double                          aTolerance = Precision::Confusion();
    const occ::handle<Geom2d_Curve> aPCurve =
      GeomProjLib::Curve2d(aCurve, -aLimit, aLimit, aCone, aTolerance);
    ASSERT_FALSE(aPCurve.IsNull());
    double aMaximum = 0.0;
    for (int aSample = 0; aSample <= 1000; ++aSample)
    {
      const double   aParameter = aLimit * (2.0 * aSample / 1000.0 - 1.0);
      const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
      aMaximum =
        std::max(aMaximum, aCurve->EvalD0(aParameter).Distance(aCone->EvalD0(aUV.X(), aUV.Y())));
    }
    // Allow the existing approximation error at the distant hyperbola ends.
    EXPECT_LE(aMaximum, 50.0 * Precision::Approximation());
  }
}

// Migrated from tests/bugs/moddata_3/bug31661_1. Projection of a parabola onto
// the XY plane must preserve its conic type and the trimmed parameter range.
TEST(GeomProjLibTest, OCC31661_1_ProjectParabolaOnPlane)
{
  const occ::handle<Geom_Parabola> aParabola = new Geom_Parabola(makeOCC31661CurveAxis(), 10.0);
  const occ::handle<Geom_Plane>    aPlane    = makeOCC31661Plane();

  const occ::handle<Geom_Curve> aProjected =
    GeomProjLib::ProjectOnPlane(aParabola, aPlane, gp_Dir(0.0, 0.0, 1.0), false);
  ASSERT_FALSE(aProjected.IsNull());
  EXPECT_STREQ(aProjected->DynamicType()->Name(), "Geom_Parabola");

  const occ::handle<Geom_TrimmedCurve> aTrimmed = new Geom_TrimmedCurve(aParabola, -100.0, 100.0);
  const occ::handle<Geom_Curve>        aProjectedTrimmed =
    GeomProjLib::ProjectOnPlane(aTrimmed, aPlane, gp_Dir(0.0, 0.0, 1.0), false);
  ASSERT_FALSE(aProjectedTrimmed.IsNull());
  EXPECT_STREQ(aProjectedTrimmed->DynamicType()->Name(), "Geom_TrimmedCurve");

  const GeomAdaptor_Curve anAdaptor(aProjectedTrimmed);
  EXPECT_NEAR(GCPnts_AbscissaPoint::Length(anAdaptor, Precision::Confusion()),
              408.40363195229503,
              2.0e-5);
  // The parameter checks retain DRAW's references; the wider bound reflects
  // the relative numerical tolerance used by its checkreal command.
  EXPECT_NEAR(aProjectedTrimmed->FirstParameter(), -91.077748943768597, 2.0e-6);
  EXPECT_NEAR(aProjectedTrimmed->LastParameter(), 72.221567418462357, 2.0e-6);
}

// Migrated from tests/bugs/moddata_3/bug31661_2. Projection of a hyperbola
// must not crash and must retain the hyperbolic conic type after trimming.
TEST(GeomProjLibTest, OCC31661_2_ProjectHyperbolaOnPlane)
{
  const occ::handle<Geom_Hyperbola> aHyperbola =
    new Geom_Hyperbola(makeOCC31661CurveAxis(), 10.0, 10.0);
  const occ::handle<Geom_Plane> aPlane = makeOCC31661Plane();

  const occ::handle<Geom_Curve> aProjected =
    GeomProjLib::ProjectOnPlane(aHyperbola, aPlane, gp_Dir(0.0, 0.0, 1.0), false);
  ASSERT_FALSE(aProjected.IsNull());
  EXPECT_STREQ(aProjected->DynamicType()->Name(), "Geom_Hyperbola");

  const occ::handle<Geom_TrimmedCurve> aTrimmed = new Geom_TrimmedCurve(aHyperbola, -5.0, 5.0);
  const occ::handle<Geom_Curve>        aProjectedTrimmed =
    GeomProjLib::ProjectOnPlane(aTrimmed, aPlane, gp_Dir(0.0, 0.0, 1.0), false);
  ASSERT_FALSE(aProjectedTrimmed.IsNull());
  EXPECT_STREQ(aProjectedTrimmed->DynamicType()->Name(), "Geom_TrimmedCurve");

  const GeomAdaptor_Curve anAdaptor(aProjectedTrimmed);
  EXPECT_NEAR(GCPnts_AbscissaPoint::Length(anAdaptor, Precision::Confusion()),
              1664.3732976598988,
              2.0e-5);
  EXPECT_NEAR(aProjectedTrimmed->FirstParameter(), -5.23179933356147, 1.0e-7);
  EXPECT_NEAR(aProjectedTrimmed->LastParameter(), 4.76820064934972, 1.0e-7);
}

TEST(GeomProjLibTest, PolarProjectionPreservesIsolineAtSpherePoles)
{
  const occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(5.0, 7.0, 11.0), gp_Dir(1.0, 1.0, 1.0)), 25.0);
  const double                           aU       = 1.5 * M_PI;
  const occ::handle<Geom_BSplineSurface> aSurface = GeomConvert::SurfaceToBSplineSurface(
    new Geom_RectangularTrimmedSurface(aSphere, aU, 2.0 * M_PI, -0.5 * M_PI, 0.5 * M_PI));
  const occ::handle<Geom_Curve> aCurve = aSurface->UIso(aU);
  aCurve->Translate(gp_Vec(0.0, 0.0, 0.5 * Precision::Confusion()));
  const occ::handle<Geom2d_Line> aPCurve = new Geom2d_Line(gp_Pnt2d(aU, 0.0), gp_Dir2d(0.0, 1.0));
  const occ::handle<GeomAdaptor_Curve>   aCurveAdaptor   = new GeomAdaptor_Curve(aCurve);
  const occ::handle<GeomAdaptor_Surface> aSurfaceAdaptor = new GeomAdaptor_Surface(aSurface);
  const occ::handle<Geom2dAdaptor_Curve> aPCurveAdaptor =
    new Geom2dAdaptor_Curve(aPCurve, aCurve->FirstParameter(), aCurve->LastParameter());
  ProjLib_ComputeApproxOnPolarSurface aProjection(aPCurveAdaptor,
                                                  aCurveAdaptor,
                                                  aSurfaceAdaptor,
                                                  Precision::Confusion());
  ASSERT_TRUE(aProjection.IsDone());
  const occ::handle<Geom2d_BSplineCurve> aResult = aProjection.BSpline();
  ASSERT_FALSE(aResult.IsNull());
  for (int i = 0; i <= 32; ++i)
  {
    const double aV =
      aCurve->FirstParameter() + (aCurve->LastParameter() - aCurve->FirstParameter()) * i / 32.0;
    const gp_Pnt2d aUV = aResult->EvalD0(aV);
    EXPECT_NEAR(aUV.X(), aU, Precision::PConfusion());
    EXPECT_LE(aSurface->EvalD0(aUV.X(), aUV.Y()).Distance(aCurve->EvalD0(aV)),
              Precision::Confusion());
  }
}

//==================================================================================================

TEST(GeomProjLibTest, PolarProjectionRefinesHintOutsideGeometricConfusion)
{
  constexpr double                         aProjectionTolerance = 1.0e-3;
  const occ::handle<Geom_SphericalSurface> aSphere  = new Geom_SphericalSurface(gp_Ax3(), 25.0);
  const double                             aU       = 1.5 * M_PI;
  const occ::handle<Geom_BSplineSurface>   aSurface = GeomConvert::SurfaceToBSplineSurface(
    new Geom_RectangularTrimmedSurface(aSphere, aU, 2.0 * M_PI, -0.5 * M_PI, 0.5 * M_PI));
  const occ::handle<Geom_Curve> aCurve =
    new Geom_TrimmedCurve(aSurface->UIso(aU), -0.25 * M_PI, 0.25 * M_PI);
  const occ::handle<Geom2d_Line> aHint =
    new Geom2d_Line(gp_Pnt2d(aU + Precision::Approximation(), 0.0), gp_Dir2d(0.0, 1.0));
  const occ::handle<GeomAdaptor_Curve>   aCurveAdaptor   = new GeomAdaptor_Curve(aCurve);
  const occ::handle<GeomAdaptor_Surface> aSurfaceAdaptor = new GeomAdaptor_Surface(aSurface);
  const occ::handle<Geom2dAdaptor_Curve> aHintAdaptor =
    new Geom2dAdaptor_Curve(aHint, aCurve->FirstParameter(), aCurve->LastParameter());
  ProjLib_ComputeApproxOnPolarSurface aProjection(aHintAdaptor,
                                                  aCurveAdaptor,
                                                  aSurfaceAdaptor,
                                                  aProjectionTolerance);
  ASSERT_TRUE(aProjection.IsDone());
  const occ::handle<Geom2d_BSplineCurve> aResult = aProjection.BSpline();
  ASSERT_FALSE(aResult.IsNull());
  const double   aMiddle     = 0.5 * (aCurve->FirstParameter() + aCurve->LastParameter());
  const gp_Pnt2d anInitialUV = aHint->EvalD0(aMiddle);
  const gp_Pnt2d aFinalUV    = aResult->EvalD0(aMiddle);
  const gp_Pnt   aPoint      = aCurve->EvalD0(aMiddle);
  EXPECT_NEAR(aFinalUV.X(), aU, Precision::PConfusion());
  EXPECT_LT(aSurface->EvalD0(aFinalUV.X(), aFinalUV.Y()).Distance(aPoint),
            aSurface->EvalD0(anInitialUV.X(), anInitialUV.Y()).Distance(aPoint));
}

TEST(GeomProjLibTest, OffsetProjectionPreservesDistanceAndTrim)
{
  const gp_Pnt aLocation(10.0, 20.0, 30.0);
  for (const bool isIndirect : {false, true})
  {
    gp_Ax3 anAxes(aLocation, gp_Dir(0.0, 0.0, 1.0));
    if (isIndirect)
    {
      anAxes.YReverse();
    }
    const occ::handle<Geom_Plane> aPlane = new Geom_Plane(anAxes);
    for (const bool isBSpline : {false, true})
    {
      for (const bool isRational : {false, true})
      {
        for (const bool isPlanar : {false, true})
        {
          NCollection_Array1<gp_Pnt> aPoles(1, 4);
          aPoles.ChangeAt(0) = gp_Pnt(10.0, 20.0, 30.0);
          aPoles.ChangeAt(1) = gp_Pnt(11.0, 22.0, isPlanar ? 30.0 : 31.0);
          aPoles.ChangeAt(2) = gp_Pnt(12.0, 22.0, isPlanar ? 30.0 : 29.0);
          aPoles.ChangeAt(3) = gp_Pnt(13.0, 20.0, 30.0);
          NCollection_Array1<double> aWeights(1, 4);
          aWeights.ChangeAt(0) = 1.0;
          aWeights.ChangeAt(1) = 2.0;
          aWeights.ChangeAt(2) = 2.0;
          aWeights.ChangeAt(3) = 1.0;
          const occ::handle<Geom_BezierCurve> aBezier =
            isRational ? new Geom_BezierCurve(aPoles, aWeights) : new Geom_BezierCurve(aPoles);
          const occ::handle<Geom_Curve> aBasis = isBSpline
                                                   ? GeomConvert::CurveToBSplineCurve(aBezier)
                                                   : occ::handle<Geom_Curve>(aBezier);
          for (const double aDirection : {-1.0, 1.0})
          {
            for (const double anOffset : {-0.2, 0.2})
            {
              for (const bool isTrimmed : {false, true})
              {
                SCOPED_TRACE(isIndirect);
                SCOPED_TRACE(isBSpline);
                SCOPED_TRACE(isRational);
                SCOPED_TRACE(isPlanar);
                SCOPED_TRACE(aDirection);
                SCOPED_TRACE(anOffset);
                SCOPED_TRACE(isTrimmed);
                const occ::handle<Geom_Curve> anOffsetCurve =
                  new Geom_OffsetCurve(aBasis, anOffset, gp_Dir(0.0, 0.0, aDirection));
                const occ::handle<Geom_Curve> aCurve =
                  isTrimmed ? new Geom_TrimmedCurve(anOffsetCurve, 0.1, 0.9) : anOffsetCurve;
                const occ::handle<Geom2d_Curve> aResult =
                  GeomProjLib::Curve2d(aCurve, 0.2, 0.8, aPlane);
                ASSERT_FALSE(aResult.IsNull());
                const occ::handle<Geom_Curve> aResult3d =
                  GeomProjLib::ProjectOnPlane(aCurve, aPlane, gp_Dir(0.0, 0.0, 1.0), true);
                ASSERT_FALSE(aResult3d.IsNull());
                if (isTrimmed)
                {
                  EXPECT_DOUBLE_EQ(aResult->FirstParameter(), aCurve->FirstParameter());
                  EXPECT_DOUBLE_EQ(aResult->LastParameter(), aCurve->LastParameter());
                }
                const GeomAdaptor_Curve   aReference(aCurve);
                const Geom2dAdaptor_Curve aProjected(aResult);
                constexpr int             aNbSamples = 32;
                for (int anIndex = 0; anIndex <= aNbSamples; ++anIndex)
                {
                  const double aParameter     = 0.2 + 0.6 * double(anIndex) / aNbSamples;
                  const auto [aPoint, aD1]    = aReference.EvalD1(aParameter);
                  const auto [aPoint2d, aD1d] = aProjected.EvalD1(aParameter);
                  const gp_Vec aPosition(aLocation, aPoint);
                  const gp_Pnt aPlanarPoint(aPoint.X(), aPoint.Y(), aLocation.Z());
                  EXPECT_LE(aResult3d->EvalD0(aParameter).Distance(aPlanarPoint),
                            Precision::PConfusion());
                  EXPECT_NEAR(aPoint2d.X(),
                              aPosition.Dot(gp_Vec(anAxes.XDirection())),
                              Precision::PConfusion());
                  EXPECT_NEAR(aPoint2d.Y(),
                              aPosition.Dot(gp_Vec(anAxes.YDirection())),
                              Precision::PConfusion());
                  EXPECT_NEAR(aD1d.X(),
                              aD1.Dot(gp_Vec(anAxes.XDirection())),
                              Precision::PConfusion());
                  EXPECT_NEAR(aD1d.Y(),
                              aD1.Dot(gp_Vec(anAxes.YDirection())),
                              Precision::PConfusion());
                }
              }
            }
          }
        }
      }
    }
  }
}

//==================================================================================================

TEST(GeomProjLibTest, ProjectionPreservesTrimmedPeriodicChart)
{
  const occ::handle<Geom_Curve> aCurve =
    new Geom_TrimmedCurve(new Geom_Circle(gp_Ax2(gp_Pnt(0, 0, 5), gp_Dir(0, 0, 1)), 2),
                          7,
                          11,
                          true,
                          false);
  const occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Ax3());
  const occ::handle<Geom_Curve> aResult =
    GeomProjLib::ProjectOnPlane(aCurve, aPlane, gp_Dir(0, 0, 1), true);
  ASSERT_FALSE(aResult.IsNull());
  EXPECT_DOUBLE_EQ(aResult->FirstParameter(), 7);
  EXPECT_DOUBLE_EQ(aResult->LastParameter(), 11);
  for (const double aParameter : {7.0, 9.0, 11.0})
  {
    gp_Pnt anExpected = aCurve->EvalD0(aParameter);
    anExpected.SetZ(0);
    EXPECT_LE(aResult->EvalD0(aParameter).Distance(anExpected), 1.e-12);
  }
}

//==================================================================================================

TEST(GeomProjLibTest, NarrowEllipseProjectionKeepsRepresentableIntervals)
{
  const gp_Ax2                    anAxis(gp_Pnt(0.0, 0.0, 31371842.237994),
                      gp_Dir(0.896180225730533, -0.443690209949384, 2.45894715195094e-5),
                      gp_Dir(-2.20365981436106e-5, 1.09101077843339e-5, 0.999999999697679));
  const occ::handle<Geom_Ellipse> anEllipse   = new Geom_Ellipse(anAxis, 344456365.940189, 8470.0);
  constexpr double                aFirst      = 4.62118620655235;
  constexpr double                aLast       = 4.62119080827043;
  const occ::handle<Geom_TrimmedCurve> aCurve = new Geom_TrimmedCurve(anEllipse, aFirst, aLast);
  const occ::handle<Geom_CylindricalSurface> aSurface =
    new Geom_CylindricalSurface(gp_Ax3(gp_Pnt(0.0, 0.0, 2579.0), gp_Dir(0.0, 0.0, 1.0)), 8470.0);
  occ::handle<Geom2d_Curve> aResult;
  double                    aTolerance = Precision::PConfusion();
  ASSERT_NO_THROW(aResult = GeomProjLib::Curve2d(aCurve, aFirst, aLast, aSurface, aTolerance));
  RecordProperty("ReachedTolerance", aTolerance);
  ASSERT_TRUE(std::isfinite(aTolerance));
  ASSERT_FALSE(aResult.IsNull());
  EXPECT_DOUBLE_EQ(aResult->FirstParameter(), aFirst);
  EXPECT_DOUBLE_EQ(aResult->LastParameter(), aLast);
  for (int anIndex = 0; anIndex <= 100; ++anIndex)
  {
    const double   aParameter = aFirst + (aLast - aFirst) * (anIndex / 100.0);
    const gp_Pnt   aPoint     = aCurve->EvalD0(aParameter);
    const gp_Pnt2d aUV        = aResult->EvalD0(aParameter);
    const gp_Pnt   aProjected = aSurface->EvalD0(aUV.X(), aUV.Y());
    const double   aRadius    = std::hypot(aPoint.X(), aPoint.Y());
    const gp_Pnt   anExpected(8470.0 * aPoint.X() / aRadius,
                            8470.0 * aPoint.Y() / aRadius,
                            aPoint.Z());
    EXPECT_LE(aProjected.Distance(anExpected), aTolerance) << anIndex;
  }
}

//==================================================================================================

TEST(GeomProjLibTest, OffsetProjectionTrimNearContinuityKnot)
{
  NCollection_Array1<gp_Pnt> aPoles(size_t{6});
  aPoles.ChangeAt(0) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles.ChangeAt(1) = gp_Pnt(1.0, 0.0, 0.0);
  aPoles.ChangeAt(2) = gp_Pnt(2.0, 1.0, 0.0);
  aPoles.ChangeAt(3) = gp_Pnt(3.0, 1.0, 0.0);
  aPoles.ChangeAt(4) = gp_Pnt(4.0, 0.0, 0.0);
  aPoles.ChangeAt(5) = gp_Pnt(5.0, 0.0, 0.0);
  NCollection_Array1<double> aKnots(size_t{3});
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 0.5;
  aKnots.ChangeAt(2) = 1.0;
  NCollection_Array1<int> aMults(size_t{3});
  aMults.ChangeAt(0)                            = 4;
  aMults.ChangeAt(1)                            = 2;
  aMults.ChangeAt(2)                            = 4;
  const occ::handle<Geom_BSplineCurve> aBasis   = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
  const occ::handle<Geom_OffsetCurve>  anOffset = new Geom_OffsetCurve(aBasis, 0.1, gp::DZ());
  const occ::handle<Geom_Plane>        aPlane =
    new Geom_Plane(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.2, 1.0));
  const double                                   aBefore  = std::nextafter(0.5, 0.0);
  const double                                   anAfter  = std::nextafter(0.5, 1.0);
  const std::array<std::pair<double, double>, 8> aDomains = {{{0.5 - 1.e-12, 1.0},
                                                              {std::nextafter(aBefore, 0.0), 1.0},
                                                              {aBefore, 1.0},
                                                              {0.5, 1.0},
                                                              {0.0, 0.5 + 1.e-12},
                                                              {0.0, std::nextafter(anAfter, 1.0)},
                                                              {0.0, anAfter},
                                                              {0.0, 0.5}}};
  for (const auto& aDomain : aDomains)
  {
    const double aFirst = aDomain.first;
    const double aLast  = aDomain.second;
    SCOPED_TRACE(aFirst);
    SCOPED_TRACE(aLast);
    const occ::handle<Geom_TrimmedCurve> aCurve = new Geom_TrimmedCurve(anOffset, aFirst, aLast);
    occ::handle<Geom_Curve>              aProjected;
    ASSERT_NO_THROW(aProjected = GeomProjLib::ProjectOnPlane(aCurve, aPlane, gp::DZ(), true));
    ASSERT_FALSE(aProjected.IsNull());
    EXPECT_DOUBLE_EQ(aProjected->FirstParameter(), aFirst);
    EXPECT_DOUBLE_EQ(aProjected->LastParameter(), aLast);
    const auto aCheckPoint = [&](const double aParameter) {
      if (aParameter < aFirst || aParameter > aLast)
      {
        return;
      }
      const gp_Pnt aSource = aCurve->EvalD0(aParameter);
      const gp_Pnt anExpected(aSource.X(), aSource.Y(), -0.2 * aSource.Y());
      EXPECT_LE(aProjected->EvalD0(aParameter).Distance(anExpected), Precision::Approximation());
    };
    for (const double aParameter : {aBefore, 0.5, anAfter})
    {
      aCheckPoint(aParameter);
    }
    for (int anIndex = 0; anIndex <= 32; ++anIndex)
    {
      aCheckPoint(aFirst + (aLast - aFirst) * (anIndex / 32.0));
    }
  }
  const occ::handle<Geom_TrimmedCurve> aShortCurve = new Geom_TrimmedCurve(anOffset, aBefore, 0.5);
  occ::handle<Geom_Curve>              aFailedResult;
  ASSERT_NO_THROW(aFailedResult = GeomProjLib::ProjectOnPlane(aShortCurve, aPlane, gp::DZ(), true));
  EXPECT_TRUE(aFailedResult.IsNull());
  ASSERT_NO_THROW(aFailedResult = GeomProjLib::Project(aShortCurve, aPlane));
  EXPECT_TRUE(aFailedResult.IsNull());

  ProjLib_ProjectOnPlane aProjector(aPlane->Position(), gp::DZ());
  aProjector.Load(new GeomAdaptor_Curve(aBasis), Precision::Approximation());
  ASSERT_FALSE(aProjector.GetResult().IsNull());
  ASSERT_NO_THROW(aProjector.Load(new GeomAdaptor_Curve(aShortCurve), Precision::Approximation()));
  EXPECT_TRUE(aProjector.GetResult().IsNull());
  EXPECT_EQ(aProjector.GetType(), GeomAbs_OtherCurve);
  ASSERT_NO_THROW(aProjector.Load(new GeomAdaptor_Curve(aBasis), Precision::Approximation()));
  ASSERT_FALSE(aProjector.GetResult().IsNull());
  EXPECT_EQ(aProjector.GetType(), GeomAbs_BSplineCurve);
  EXPECT_LE(aProjector.EvalD0(0.5).Distance(gp_Pnt(2.5, 1.0, -0.2)), Precision::Approximation());
}

//==================================================================================================

TEST(GeomProjLibTest, ParabolaProjection_KeepParametrization_FitsQuadraticSpline)
{
  // A tilted plane changes both projected axis lengths, so the source chart needs a fitted curve.
  const occ::handle<Geom_Parabola> aParabola =
    new Geom_Parabola(gp_Ax2(gp_Pnt(1, 2, 3), gp_Dir(0, -0.6, 0.8), gp::DX()), 0.4);
  const occ::handle<Geom_TrimmedCurve> aSource = new Geom_TrimmedCurve(aParabola, -9.5, -9.4);
  const gp_Dir                         aNormal(0, 0.5, std::sqrt(0.75));
  const occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp::Origin(), aNormal);
  const occ::handle<Geom_Curve>        aResult =
    GeomProjLib::ProjectOnPlane(aSource, aPlane, aNormal, true);
  ASSERT_FALSE(aResult.IsNull());
  EXPECT_DOUBLE_EQ(aResult->FirstParameter(), -9.5);
  EXPECT_DOUBLE_EQ(aResult->LastParameter(), -9.4);
  for (const double aParameter : {-9.5, -9.47, -9.43, -9.4})
  {
    const gp_Pnt aPoint = aSource->EvalD0(aParameter);
    const gp_Pnt aExpected =
      aPoint.Translated(-gp_Vec(aNormal).Dot(gp_Vec(gp::Origin(), aPoint)) * gp_Vec(aNormal));
    EXPECT_LT(aResult->EvalD0(aParameter).Distance(aExpected), Precision::Approximation());
  }
}

//==================================================================================================

TEST(ProjLib_ProjectOnPlaneTest, FailedFitReportsOtherCurveWithoutResult)
{
  const occ::handle<Geom_Ellipse> anEllipse =
    new Geom_Ellipse(gp_Ax2(gp::Origin(), gp_Dir(1, 2, 3)), 5, 2);
  const occ::handle<Geom_Curve> anOffset = new Geom_OffsetCurve(anEllipse, .1, gp::DZ());
  ProjLib_ProjectOnPlane        aProjection(gp::XOY());
  // An empty range cannot be fitted.
  aProjection.Load(new GeomAdaptor_Curve(anOffset, .5, .5), 1.e-7);
  EXPECT_EQ(aProjection.GetType(), GeomAbs_OtherCurve);
  EXPECT_TRUE(aProjection.GetResult().IsNull());
}

//==================================================================================================

// Projected ends of this circle have parameters which differ only by rounding.
TEST(ProjLib_ProjectOnPlaneTest, ClosedCircle_EndsRoundToOneParameter_KeepsFullTurn)
{
  const gp_Ax2 aFrame(gp_Pnt(1.7847008902533767, -0.41515968519516644, -2.1324866924671033),
                      gp_Dir(-0.22094046977774071, 0.96976059092107747, 0.10368078467485611),
                      gp_Dir(0.97501531431282829, 0.22213765294397228, -3.469446951953615e-18));
  const occ::handle<Geom_TrimmedCurve> aCircle =
    new Geom_TrimmedCurve(new Geom_Circle(aFrame, 0.97975239799568481), 0.0, 2.0 * M_PI);
  const occ::handle<Geom_Plane> aPlane = new Geom_Plane(
    gp_Ax3(gp_Pnt(2.1062989713043381, -2.7977418155404039, 0.03254529564353037),
           gp_Dir(-0.84773804221459981, -0.32926939254436788, 0.41583876552772281),
           gp_Dir(-0.44039705687771136, -1.3877787807814457e-17, -0.89780311443737482)));
  const gp_Dir aDirection(-0.84773804781714424, -0.32926942073743498, 0.41583873178241987);

  const occ::handle<Geom_Curve> aResult =
    GeomProjLib::ProjectOnPlane(aCircle, aPlane, aDirection, false);

  ASSERT_FALSE(aResult.IsNull());
  EXPECT_NEAR(aResult->LastParameter() - aResult->FirstParameter(), 2.0 * M_PI, 1.0e-9);
}

//==================================================================================================

TEST(GeomProjLibTest, ConicProjectionRecoversEndpointsWhenParametersChange)
{
  const occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp::XOY());
  const occ::handle<Geom_Curve> aConic =
    new Geom_Ellipse(gp_Ax2(gp_Pnt(1, 2, 4), gp_Dir(1, 2, 3)), 3, 1);
  const occ::handle<Geom_Curve> aTrim = new Geom_TrimmedCurve(aConic, 0.3, 2.7);
  const occ::handle<Geom_Curve> aProjection =
    GeomProjLib::ProjectOnPlane(aTrim, aPlane, gp::DZ(), false);
  ASSERT_FALSE(aProjection.IsNull());
  gp_Pnt aFirst = aTrim->Value(aTrim->FirstParameter());
  gp_Pnt aLast  = aTrim->Value(aTrim->LastParameter());
  aFirst.SetZ(0);
  aLast.SetZ(0);
  EXPECT_LT(aFirst.Distance(aProjection->Value(aProjection->FirstParameter())),
            Precision::Confusion());
  EXPECT_LT(aLast.Distance(aProjection->Value(aProjection->LastParameter())),
            Precision::Confusion());
}

//==================================================================================================

TEST(GeomProjLibTest, PeriodicProjection_RetainsTurnsAndDirectedEndpoints)
{
  const occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp::XOY()));
  for (const gp_Dir& aNormal : {gp::DZ(), gp::DZ().Reversed()})
  {
    const occ::handle<Geom_Circle> aCircle = new Geom_Circle(gp_Ax2(gp::Origin(), aNormal), 4);
    for (const auto& anInterval :
         std::array<std::pair<double, double>, 3>{std::pair<double, double>{0.4, 2.4},
                                                  {7, 7 + 4 * M_PI},
                                                  {-8, -3}})
    {
      const occ::handle<Geom_TrimmedCurve> aSource =
        new Geom_TrimmedCurve(aCircle, anInterval.first, anInterval.second, true, false);
      const occ::handle<Geom_Curve> aResult =
        GeomProjLib::ProjectOnPlane(aSource, aPlane, gp::DZ(), false);
      ASSERT_FALSE(aResult.IsNull());
      const double aSourceWidth = anInterval.second - anInterval.first;
      EXPECT_NEAR(aResult->LastParameter() - aResult->FirstParameter(), aSourceWidth, 1.e-12);
      for (int anIndex = 0; anIndex <= 8; ++anIndex)
      {
        const double aFraction = double(anIndex) / 8;
        EXPECT_TRUE(
          aResult->EvalD0(aResult->FirstParameter() + aFraction * aSourceWidth)
            .IsEqual(aSource->EvalD0(anInterval.first + aFraction * aSourceWidth), 1.e-10));
      }
    }
  }
}

//==================================================================================================

TEST(GeomProjLibTest, ParabolaProjection_AlongItsAxis_ReturnsLine)
{
  // Parabola axis is projection direction, so projection is a line.
  const occ::handle<Geom_Parabola> aParabola =
    new Geom_Parabola(gp_Ax2(gp::Origin(), gp::DY(), gp::DZ()), 3.0);
  const occ::handle<Geom_TrimmedCurve> aSource = new Geom_TrimmedCurve(aParabola, -3.0, 4.0);
  const occ::handle<Geom_Plane>        aPlane  = new Geom_Plane(gp_Pln(gp::XOY()));

  const occ::handle<Geom_Curve> aResult =
    GeomProjLib::ProjectOnPlane(aSource, aPlane, gp::DZ(), false);

  ASSERT_FALSE(aResult.IsNull());
  EXPECT_EQ(GeomAdaptor_Curve(aResult).GetType(), GeomAbs_Line);
  for (const double aParameter : {-3.0, 0.0, 4.0})
  {
    gp_Pnt anExpected = aSource->EvalD0(aParameter);
    anExpected.SetZ(0.0);
    EXPECT_LT(aResult->EvalD0(aParameter).Distance(anExpected), Precision::Confusion());
  }
}

//==================================================================================================

TEST(GeomProjLibTest, ProjectedAdaptorPreservesParametersAndDerivatives)
{
  const occ::handle<Geom_Circle>       aCircle = new Geom_Circle(makeOCC31661CurveAxis(), 3.0);
  const occ::handle<GeomAdaptor_Curve> aSource = new GeomAdaptor_Curve(aCircle, -0.7, 2.1);
  const gp_Ax3                         aFrame(gp_Pnt(4, -2, 7), gp_Dir(1, 3, -2));
  const GeomProjLib_ProjectedCurve     aProjection(aSource, aFrame);
  EXPECT_EQ(aProjection.FirstParameter(), -0.7);
  EXPECT_EQ(aProjection.LastParameter(), 2.1);
  EXPECT_EQ(aProjection.GetType(), GeomAbs_OtherCurve);
  gp_Trsf aToPlane;
  aToPlane.SetTransformation(aFrame);
  for (const double aParameter : {-0.7, 0.3, 2.1})
  {
    const Geom_Curve::ResD3   aValue     = aSource->EvalD3(aParameter);
    const Geom2d_Curve::ResD3 aProjected = aProjection.EvalD3(aParameter);
    const gp_Pnt              aPoint     = aValue.Point.Transformed(aToPlane);
    EXPECT_NEAR(aProjected.Point.X(), aPoint.X(), 1.0e-14);
    EXPECT_NEAR(aProjected.Point.Y(), aPoint.Y(), 1.0e-14);
    const std::array<gp_Vec, 3>   aDerivatives          = {aValue.D1, aValue.D2, aValue.D3};
    const std::array<gp_Vec2d, 3> aProjectedDerivatives = {aProjected.D1,
                                                           aProjected.D2,
                                                           aProjected.D3};
    for (size_t i = 0; i < aDerivatives.size(); ++i)
    {
      const gp_Vec aVector = aDerivatives[i].Transformed(aToPlane);
      EXPECT_NEAR(aProjectedDerivatives[i].X(), aVector.X(), 1.0e-14);
      EXPECT_NEAR(aProjectedDerivatives[i].Y(), aVector.Y(), 1.0e-14);
      const gp_Vec2d aDN = aProjection.EvalDN(aParameter, static_cast<int>(i + 1));
      EXPECT_NEAR(aDN.X(), aVector.X(), 1.0e-14);
      EXPECT_NEAR(aDN.Y(), aVector.Y(), 1.0e-14);
    }
    EXPECT_LT(aProjection.EvalD0(aParameter).Distance(aProjected.Point), 1.0e-14);
    EXPECT_LT(aProjection.EvalD1(aParameter).Point.Distance(aProjected.Point), 1.0e-14);
    EXPECT_LT(aProjection.EvalD2(aParameter).Point.Distance(aProjected.Point), 1.0e-14);
  }
  const occ::handle<Adaptor2d_Curve2d> aCopy = aProjection.ShallowCopy();
  const occ::handle<Adaptor2d_Curve2d> aTrim = aProjection.Trim(0.2, 1.0, 1.0e-7);
  aSource->Load(aCircle, 4.0, 5.0);
  EXPECT_EQ(aCopy->FirstParameter(), -0.7);
  EXPECT_EQ(aTrim->FirstParameter(), 0.2);
  EXPECT_EQ(aTrim->LastParameter(), 1.0);
}

//=================================================================================================

TEST(GeomProjLibTest, ObliqueAdaptorPreservesRayAndResolution)
{
  const occ::handle<GeomAdaptor_Curve> aSource =
    new GeomAdaptor_Curve(new Geom_Circle(makeOCC31661CurveAxis(), 3.0));
  const gp_Ax3                         aFrame(gp_Pnt(4, -2, 7), gp_Dir(1, 3, -2));
  const gp_Dir                         aDirection(2, -1, 4);
  const GeomProjLib_ProjectedCurve     aProjection(aSource, aFrame, aDirection);
  const double                         aDot  = aDirection.Dot(aFrame.Direction());
  const occ::handle<Adaptor2d_Curve2d> aCopy = aProjection.ShallowCopy();
  const occ::handle<Adaptor2d_Curve2d> aTrim = aProjection.Trim(0.1, 1.2, 1.0e-7);
  for (const double aParameter : {0.1, 0.5, 1.2})
  {
    const gp_Pnt aSourcePoint = aSource->EvalD0(aParameter);
    const double aDepth =
      gp_Vec(aSourcePoint, aFrame.Location()).Dot(gp_Vec(aFrame.Direction())) / aDot;
    const gp_Pnt   aHit           = aSourcePoint.Translated(gp_Vec(aDirection) * aDepth);
    const gp_Pnt2d aUV            = aProjection.EvalD0(aParameter);
    const gp_Pnt   aReconstructed = aFrame.Location().Translated(
      gp_Vec(aFrame.XDirection()) * aUV.X() + gp_Vec(aFrame.YDirection()) * aUV.Y());
    EXPECT_LT(aHit.Distance(aReconstructed), 1.0e-13);
    EXPECT_LT(aCopy->EvalD0(aParameter).Distance(aUV), 1.0e-14);
    EXPECT_LT(aTrim->EvalD0(aParameter).Distance(aUV), 1.0e-14);
  }
  EXPECT_DOUBLE_EQ(aProjection.Resolution(1.0e-7), aSource->Resolution(1.0e-7 * std::abs(aDot)));
}

//=================================================================================================

TEST(GeomProjLibTest, ProjectedAdaptorClosureUsesFiniteEndpoints)
{
  const occ::handle<GeomAdaptor_Curve> aCircle =
    new GeomAdaptor_Curve(new Geom_Circle(gp_Ax2(), 3));
  EXPECT_TRUE(GeomProjLib_ProjectedCurve(aCircle, gp_Ax3()).IsClosed());
  const occ::handle<GeomAdaptor_Curve> aLine =
    new GeomAdaptor_Curve(new Geom_Line(gp_Pnt(), gp::DZ()));
  EXPECT_FALSE(GeomProjLib_ProjectedCurve(aLine, gp_Ax3()).IsClosed());
  aLine->Load(aLine->Curve(), 0, 1);
  EXPECT_TRUE(GeomProjLib_ProjectedCurve(aLine, gp_Ax3()).IsClosed());
}

//==================================================================================================

TEST(GeomProjLibTest, Project_NoPerpendicularFoot_ReturnsNullCurve)
{
  // Line lies beside patch, so that no point of it has a perpendicular foot.
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  for (size_t i = 0; i < 2; ++i)
  {
    for (size_t j = 0; j < 2; ++j)
    {
      aPoles.ChangeAt(i, j) = gp_Pnt(static_cast<double>(i), static_cast<double>(j), 0.0);
    }
  }
  const occ::handle<Geom_BezierSurface> aSurface = new Geom_BezierSurface(aPoles);
  const occ::handle<Geom_TrimmedCurve>  aCurve =
    new Geom_TrimmedCurve(new Geom_Line(gp_Pnt(2.0, 0.0, 1.0), gp_Dir(0.0, 1.0, 0.0)), 0.0, 1.0);

  occ::handle<Geom_Curve> aProjection;
  ASSERT_NO_THROW(aProjection = GeomProjLib::Project(aCurve, aSurface));
  EXPECT_TRUE(aProjection.IsNull());
}

//==================================================================================================

TEST(GeomProjLibTest, Project_SeveralParts_ReturnsLongestPart)
{
  // Nearest wall changes at X = 1.528, so projection has two parts.
  const double               aHeights[] = {2.0, -3.0, 3.0, -1.0, 3.0};
  NCollection_Array2<gp_Pnt> aPoles(1, 5, 1, 2);
  for (size_t i = 0; i < 5; ++i)
  {
    aPoles.ChangeAt(i, 0) = gp_Pnt(static_cast<double>(i), aHeights[i], -1.0);
    aPoles.ChangeAt(i, 1) = gp_Pnt(static_cast<double>(i), aHeights[i], 1.0);
  }
  const occ::handle<Geom_BezierSurface> aSurface = new Geom_BezierSurface(aPoles);
  const occ::handle<Geom_TrimmedCurve>  aCurve =
    new Geom_TrimmedCurve(new Geom_Line(gp_Pnt(0.0, 3.0, 0.0), gp_Dir(1.0, 0.0, 0.0)), 0.0, 4.0);

  const occ::handle<Geom_Curve> aProjection = GeomProjLib::Project(aCurve, aSurface);
  ASSERT_FALSE(aProjection.IsNull());
  EXPECT_NEAR(aProjection->FirstParameter(), 1.528, 1.0e-3);
  EXPECT_NEAR(aProjection->LastParameter(), 4.0, 1.0e-3);
}
