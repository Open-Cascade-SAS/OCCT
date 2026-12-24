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

#include <Extrema_POnSurf.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <NCollection_Array2.hxx>
#include <gtest/gtest.h>

#include <Extrema_GenLocateExtPS.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Hyperbola.hxx>
#include <Geom_Plane.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <GeomConvert.hxx>
#include <Precision.hxx>
#include <gp_Ax3.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <cmath>

TEST(Extrema_GenLocateExtPSTest, ClosedSplineNormalizesStartingParameter)
{
  for (bool isExchanged : {false, true})
  {
    const occ::handle<Geom_BSplineSurface> aSurface = GeomConvert::SurfaceToBSplineSurface(
      new Geom_RectangularTrimmedSurface(new Geom_CylindricalSurface(gp_Ax3(), 2.0),
                                         0.0,
                                         2.0 * M_PI,
                                         -1.0,
                                         1.0));
    aSurface->SetUNotPeriodic();
    if (isExchanged)
    {
      aSurface->ExchangeUV();
    }
    const GeomAdaptor_Surface anAdaptor(aSurface);
    ASSERT_TRUE(isExchanged ? anAdaptor.IsVClosed() : anAdaptor.IsUClosed());
    ASSERT_FALSE(isExchanged ? anAdaptor.IsVPeriodic() : anAdaptor.IsUPeriodic());
    for (double aParameter : {0.2, 2.0 * M_PI - 0.2})
    {
      for (int aShift : {-2, -1, 0, 1, 2})
      {
        SCOPED_TRACE(::testing::Message() << isExchanged << ' ' << aParameter << ' ' << aShift);
        const double           aStart = aParameter + aShift * 2.0 * M_PI;
        const double           aU     = isExchanged ? 0.3 : aParameter;
        const double           aV     = isExchanged ? aParameter : 0.3;
        const gp_Pnt           aPoint = aSurface->EvalD0(aU, aV);
        Extrema_GenLocateExtPS aProjection(anAdaptor,
                                           Precision::PConfusion(),
                                           Precision::PConfusion());
        aProjection.Perform(aPoint, isExchanged ? aU : aStart, isExchanged ? aStart : aV);
        ASSERT_TRUE(aProjection.IsDone());
        EXPECT_LE(aProjection.SquareDistance(), Precision::SquareConfusion());
        double aResultU, aResultV;
        aProjection.Point().Parameter(aResultU, aResultV);
        EXPECT_GE(aResultU, anAdaptor.FirstUParameter());
        EXPECT_LE(aResultU, anAdaptor.LastUParameter());
        EXPECT_GE(aResultV, anAdaptor.FirstVParameter());
        EXPECT_LE(aResultV, anAdaptor.LastVParameter());
      }
    }
  }
}

namespace
{
//==================================================================================================

void checkLocatedMinimum(const occ::handle<Geom_Surface>& theSurface,
                         const gp_Pnt&                    thePoint,
                         const double                     theU0,
                         const double                     theV0,
                         const gp_Pnt&                    theExpected)
{
  const GeomAdaptor_Surface anAdaptor(theSurface);
  Extrema_GenLocateExtPS    anExtrema(anAdaptor);
  anExtrema.Perform(thePoint, theU0, theV0, true);
  ASSERT_TRUE(anExtrema.IsDone());

  double aU = 0.0, aV = 0.0;
  anExtrema.Point().Parameter(aU, aV);
  const gp_Pnt aFound = anExtrema.Point().Value();
  EXPECT_LE(aFound.Distance(theSurface->Value(aU, aV)), 1.e-9);
  EXPECT_NEAR(anExtrema.SquareDistance(), thePoint.SquareDistance(theExpected), 1.e-6);
  EXPECT_LE(aFound.Distance(theExpected), 1.e-3);
}
} // namespace

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, DistanceCriteria_Sphere_FindsNearestPoint)
{
  const gp_Pnt aPoint(6.0, 6.0, 3.0);
  // Nearest point is on ray from center.
  checkLocatedMinimum(new Geom_SphericalSurface(gp_Ax3(), 3.0),
                      aPoint,
                      1.0,
                      0.5,
                      gp_Pnt(2.0, 2.0, 1.0));
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, DistanceCriteria_Cylinder_FindsNearestPoint)
{
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(new Geom_CylindricalSurface(gp_Ax3(), 2.0),
                                       0.0,
                                       3.0,
                                       -5.0,
                                       5.0);
  checkLocatedMinimum(aSurface, gp_Pnt(3.0, 4.0, 1.5), 0.5, 1.0, gp_Pnt(1.2, 1.6, 1.5));
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, DistanceCriteria_Torus_FindsNearestPoint)
{
  // Point is above centre circle of tube.
  checkLocatedMinimum(new Geom_ToroidalSurface(gp_Ax3(), 5.0, 1.0),
                      gp_Pnt(5.0, 0.0, 3.0),
                      0.0,
                      1.4,
                      gp_Pnt(5.0, 0.0, 1.0));
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, DistanceCriteria_BezierParaboloid_FindsNearestPoint)
{
  // z = (x - 1)^2 + (y - 1)^2 over x, y in [0, 2].
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  const double               aHeight[3] = {1.0, -1.0, 1.0};
  for (int aU = 0; aU < 3; ++aU)
  {
    for (int aV = 0; aV < 3; ++aV)
    {
      aPoles(aU + 1, aV + 1) = gp_Pnt(aU, aV, aHeight[aU] + aHeight[aV]);
    }
  }
  checkLocatedMinimum(new Geom_BezierSurface(aPoles),
                      gp_Pnt(1.0, 1.0, -2.0),
                      0.8,
                      0.3,
                      gp_Pnt(1.0, 1.0, 0.0));
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, DistanceCriteria_StartAtSolution_StaysThere)
{
  checkLocatedMinimum(new Geom_SphericalSurface(gp_Ax3(), 3.0),
                      gp_Pnt(9.0, 0.0, 0.0),
                      0.0,
                      0.0,
                      gp_Pnt(3.0, 0.0, 0.0));
}

//==================================================================================================

// Both minimizers reject a start outside of a surface that is not closed.
TEST(Extrema_GenLocateExtPSTest, DistanceCriteria_StartOutsideDomain_NotDone)
{
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(new Geom_CylindricalSurface(gp_Ax3(), 2.0),
                                       0.0,
                                       3.0,
                                       -5.0,
                                       5.0);
  const GeomAdaptor_Surface anAdaptor(aSurface);
  Extrema_GenLocateExtPS    anExtrema(anAdaptor);
  anExtrema.Perform(gp_Pnt(3.0, 4.0, 1.5), 3.5, 0.0, true);
  EXPECT_FALSE(anExtrema.IsDone());
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, DistanceCriteria_TorusOffsetStart_ReachesMinimum)
{
  const GeomAdaptor_Surface anAdaptor(new Geom_ToroidalSurface(gp_Ax3(), 5.0, 1.0));
  Extrema_GenLocateExtPS    anExtrema(anAdaptor);
  anExtrema.Perform(gp_Pnt(5.0, 0.0, 3.0), 0.4, 1.0, true);
  ASSERT_TRUE(anExtrema.IsDone());
  EXPECT_NEAR(anExtrema.SquareDistance(), 4.0, 1.e-6);
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, DistanceCriteria_SphereFarStart_ReachesMinimum)
{
  const GeomAdaptor_Surface anAdaptor(new Geom_SphericalSurface(gp_Ax3(), 3.0));
  Extrema_GenLocateExtPS    anExtrema(anAdaptor);
  anExtrema.Perform(gp_Pnt(6.0, 6.0, 3.0), 2.5, -0.5, true);
  ASSERT_TRUE(anExtrema.IsDone());
  EXPECT_NEAR(anExtrema.SquareDistance(), 36.0, 1.e-6);
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, NormalCriteria_NearSpherePole_UnconvergedSearch_IsDone)
{
  // U derivative is almost zero near pole, so steps in U stay above tolerance.
  const GeomAdaptor_Surface anAdaptor(new Geom_SphericalSurface(gp_Ax3(), 1.0),
                                      0.0,
                                      2.0,
                                      -M_PI / 2.0,
                                      0.0);
  const double              aU = 1.69, aV = -M_PI / 2.0 + 1.0e-6;
  const gp_Pnt              aPoint(0.5 * std::cos(aV) * std::cos(aU),
                      0.5 * std::cos(aV) * std::sin(aU),
                      0.5 * std::sin(aV));
  Extrema_GenLocateExtPS    anExtrema(anAdaptor, 1.0e-10, 1.0e-10);
  anExtrema.Perform(aPoint, 1.6, -M_PI / 2.0 + 7.0e-5);

  ASSERT_TRUE(anExtrema.IsDone());
  EXPECT_NEAR(anExtrema.SquareDistance(), 0.25, 1.0e-7);
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, NormalCriteria_HyperbolaExtrusion_DoneOnlyAtNormalProjection)
{
  const occ::handle<Geom_Hyperbola> aHyperbola = new Geom_Hyperbola(gp_Ax2(), 2.0, 1.0);
  const GeomAdaptor_Surface         anAdaptor(
    new Geom_SurfaceOfLinearExtrusion(aHyperbola, gp_Dir(gp_Dir::D::Z)));
  const gp_Pnt aPoint(5.0, 1.0, 3.0);

  // Squares of derivatives overflow from parameter 355, coordinates from 711.
  for (int aStart = 0; aStart <= 800; ++aStart)
  {
    SCOPED_TRACE(aStart);
    Extrema_GenLocateExtPS anExtrema(anAdaptor, 1.0e-9, 1.0e-9);
    anExtrema.Perform(aPoint, aStart, 0.0);
    if (!anExtrema.IsDone())
    {
      EXPECT_GE(aStart, 40);
      continue;
    }
    EXPECT_LT(aStart, 355);
    ASSERT_TRUE(std::isfinite(anExtrema.SquareDistance()));
    double aU = 0.0, aV = 0.0;
    anExtrema.Point().Parameter(aU, aV);
    const auto [aFoot, aD1U, aD1V] = anAdaptor.EvalD1(aU, aV);
    const gp_Vec aNormal(aPoint, aFoot);
    EXPECT_NEAR(aNormal.Dot(aD1U), 0.0, 1.0e-6);
    EXPECT_NEAR(aNormal.Dot(aD1V), 0.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(Extrema_GenLocateExtPSTest, NormalCriteria_SquareDistanceOverflows_NotDone)
{
  const GeomAdaptor_Surface anAdaptor(new Geom_Plane(gp_Ax3()));
  Extrema_GenLocateExtPS    anExtrema(anAdaptor);
  anExtrema.Perform(gp_Pnt(0.0, 0.0, 1.0e200), 0.0, 0.0);
  EXPECT_FALSE(anExtrema.IsDone());
}
