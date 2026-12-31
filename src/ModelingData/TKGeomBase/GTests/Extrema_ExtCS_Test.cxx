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

#include <algorithm>
#include <NCollection_Array2.hxx>
#include <Geom_BezierSurface.hxx>
#include <Extrema_ExtCS.hxx>
#include <Extrema_POnCurv.hxx>
#include <Extrema_POnSurf.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_Line.hxx>
#include <Geom_Parabola.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <NCollection_Array1.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Precision.hxx>
#include <Standard_OutOfRange.hxx>
#include <StdFail_NotDone.hxx>
#include <Standard_Real.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <gp_Ax3.hxx>
#include <gp_Parab.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

TEST(Extrema_ExtCS_Test, Points_ParallelLineAndPlane_Throws)
{
  occ::handle<Geom_Line>  aLine  = new Geom_Line(gp_Pnt(0, 0, 5), gp_Dir(1, 0, 0));
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));

  GeomAdaptor_Curve   aC(aLine, -10.0, 10.0);
  GeomAdaptor_Surface aS(aPlane, -10.0, 10.0, -10.0, 10.0);

  Extrema_ExtCS aExt(aC, aS, Precision::PConfusion(), Precision::PConfusion());
  ASSERT_TRUE(aExt.IsDone());
  ASSERT_TRUE(aExt.IsParallel());

  ASSERT_EQ(aExt.NbExt(), 1);
  EXPECT_NEAR(std::sqrt(aExt.SquareDistance(1)), 5.0, Precision::Confusion());

  Extrema_POnCurv aPC;
  Extrema_POnSurf aPS;
  EXPECT_THROW(aExt.Points(1, aPC, aPS), Standard_OutOfRange);
}

TEST(Extrema_ExtCS_Test, Points_LineAndSphere_ReturnsExtrema)
{
  occ::handle<Geom_Line>             aLine = new Geom_Line(gp_Pnt(0, 0, 40), gp_Dir(1, 0, 0));
  occ::handle<Geom_SphericalSurface> aSph =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 3.0);

  GeomAdaptor_Curve   aC(aLine, -10.0, 10.0);
  GeomAdaptor_Surface aS(aSph, 0.0, 2.0 * M_PI, -M_PI_2, M_PI_2);

  Extrema_ExtCS aExt(aC, aS, Precision::PConfusion(), Precision::PConfusion());
  ASSERT_TRUE(aExt.IsDone());
  ASSERT_FALSE(aExt.IsParallel());
  ASSERT_GT(aExt.NbExt(), 0);

  Extrema_POnCurv aP1;
  Extrema_POnSurf aP2;
  EXPECT_THROW(aExt.Points(0, aP1, aP2), Standard_OutOfRange);
  EXPECT_THROW(aExt.Points(aExt.NbExt() + 1, aP1, aP2), Standard_OutOfRange);

  double aMinSquareDistance = RealLast();
  for (int anI = 1; anI <= aExt.NbExt(); ++anI)
  {
    Extrema_POnCurv aPC;
    Extrema_POnSurf aPS;
    ASSERT_NO_THROW(aExt.Points(anI, aPC, aPS));
    EXPECT_NEAR(aPC.Value().Distance(aPS.Value()),
                std::sqrt(aExt.SquareDistance(anI)),
                Precision::Confusion());
    if (aExt.SquareDistance(anI) < aMinSquareDistance)
    {
      aMinSquareDistance = aExt.SquareDistance(anI);
    }
  }
  EXPECT_NEAR(std::sqrt(aMinSquareDistance), 37.0, Precision::Confusion());
}

TEST(Extrema_ExtCS_Test, Points_NotDone_Throws)
{
  Extrema_ExtCS   aExt;
  Extrema_POnCurv aP1;
  Extrema_POnSurf aP2;

  ASSERT_FALSE(aExt.IsDone());
  EXPECT_THROW(aExt.Points(1, aP1, aP2), StdFail_NotDone);
}

//==================================================================================================

namespace
{
//! Smallest extrema distance between a Bezier curve and a trimmed extrusion of a Bezier profile.
double minimalDistance(const NCollection_Array1<gp_Pnt>& theCurvePoles,
                       const NCollection_Array1<gp_Pnt>& theProfilePoles,
                       const gp_Dir&                     theDirection)
{
  occ::handle<Geom_Surface> aSurface = new Geom_RectangularTrimmedSurface(
    new Geom_SurfaceOfLinearExtrusion(new Geom_BezierCurve(theProfilePoles), theDirection),
    -5.0,
    5.0,
    false);
  const GeomAdaptor_Surface anAdaptorSurface(aSurface);
  const GeomAdaptor_Curve   anAdaptorCurve(new Geom_BezierCurve(theCurvePoles));
  const Extrema_ExtCS       anExtrema(anAdaptorCurve, anAdaptorSurface, 1.e-7, 1.e-7);
  double                    aMinimum = Precision::Infinite();
  if (anExtrema.IsDone())
  {
    for (int i = 1; i <= anExtrema.NbExt(); ++i)
    {
      aMinimum = std::min(aMinimum, std::sqrt(anExtrema.SquareDistance(i)));
    }
  }
  return aMinimum;
}
} // namespace

//==================================================================================================

// Curve crosses surface away from best samples of grid.
TEST(Extrema_ExtCS_Test, SevenPoleBezier_CrossingExtrusion_FindsIntersection)
{
  NCollection_Array1<gp_Pnt> aCurvePoles(1, 7);
  aCurvePoles(1) = gp_Pnt(-5.1450925647223062, 2.8915493253520239, -0.60302419092742721);
  aCurvePoles(2) = gp_Pnt(-2.4048491187859766, 0.81920354238937287, -2.3982428052715838);
  aCurvePoles(3) = gp_Pnt(-1.5506200148066218, -2.1270436188691435, 4.4530886407340784);
  aCurvePoles(4) = gp_Pnt(0.92774621676135016, 1.5003774988675032, -1.146910559268322);
  aCurvePoles(5) = gp_Pnt(1.5095761379382535, 0.2506212481362553, 4.1363455909632272);
  aCurvePoles(6) = gp_Pnt(3.2823264863538748, 4.0168739493781516, 3.7079548761353722);
  aCurvePoles(7) = gp_Pnt(6.0001799994600029, 3.1442525672422983, 3.7447867656397031);
  NCollection_Array1<gp_Pnt> aProfilePoles(1, 4);
  aProfilePoles(1) = gp_Pnt(-5.2170903487289539, -0.87660937017188933, -2.5275084174747473);
  aProfilePoles(2) = gp_Pnt(-2.097500374165544, -0.12126763619709147, 0.43754668735993807);
  aProfilePoles(3) = gp_Pnt(0.93240786944305865, 2.1518055445833664, 2.9907790276629171);
  aProfilePoles(4) = gp_Pnt(4.7131558605324182, -2.7281958154125538, 3.5314974055077837);

  EXPECT_NEAR(
    minimalDistance(aCurvePoles,
                    aProfilePoles,
                    gp_Dir(0.037655753840273164, -0.9398722971387006, 0.33944382344350144)),
    0.0,
    1.e-6);
}

//==================================================================================================

// Curve crosses surface away from best samples of grid.
TEST(Extrema_ExtCS_Test, FivePoleBezier_CrossingExtrusion_FindsIntersection)
{
  NCollection_Array1<gp_Pnt> aCurvePoles(1, 5);
  aCurvePoles(1) = gp_Pnt(-4.6525500423498727, 1.083082750751748, -3.8915263254210237);
  aCurvePoles(2) = gp_Pnt(-1.593701718894843, -1.017998946003162, 1.6465610603168188);
  aCurvePoles(3) = gp_Pnt(0.16372050883847367, 2.805029584911245, 0.68609994170017474);
  aCurvePoles(4) = gp_Pnt(4.432705201884394, -2.3210830367508901, 0.60318019045942828);
  aCurvePoles(5) = gp_Pnt(6.0796517610447172, 4.150385548843353, -2.2622992131023607);
  NCollection_Array1<gp_Pnt> aProfilePoles(1, 4);
  aProfilePoles(1) = gp_Pnt(-4.6156841529475408, -0.49997850006449962, -0.34694695915912233);
  aProfilePoles(2) = gp_Pnt(-1.3339266648866719, -1.3056960829117514, -3.6321771034686896);
  aProfilePoles(3) = gp_Pnt(1.4922661898680973, 1.0598568204295384, 3.7632407102778691);
  aProfilePoles(4) = gp_Pnt(4.8365614903155292, 3.1024826925519227, 1.2618642144073569);

  EXPECT_NEAR(minimalDistance(aCurvePoles,
                              aProfilePoles,
                              gp_Dir(0.7761457429609401, 0.3499165090525389, 0.5245533551280506)),
              0.0,
              1.e-6);
}

namespace
{
// Bezier patch of degree 2 over a unit grid of poles with given heights.
occ::handle<Geom_BezierSurface> makeWavyPatch(const double (&theHeights)[9])
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t j = 0; j < 3; ++j)
    {
      aPoles.ChangeAt(i, j) =
        gp_Pnt(static_cast<double>(i), static_cast<double>(j), theHeights[3 * i + j]);
    }
  }
  return new Geom_BezierSurface(aPoles);
}
} // namespace

//==================================================================================================

TEST(Extrema_ExtCS_Test, Perform_NearestPointsOnBounds_KeepsNearestDistance)
{
  // Segment between nearest points (end of curve, corner of patch) is not perpendicular.
  struct Case
  {
    double Heights[9];    // of poles of patch
    double CurvePoles[6]; // Y and Z of poles at X = 0, 1, 2
    double Distance;      // between end of curve and corner
  };

  const Case aCases[] = {
    {{0.0, -2.0, 0.0, 0.0, 0.0, -2.0, 0.0, 0.0, -1.0}, {0.0, 1.0, 2.0, 2.0, 2.0, 1.0}, 1.0},
    {{-1.0, 2.0, 0.0, -2.0, -1.0, -2.0, 0.0, 1.0, 1.0}, {1.0, 4.0, 0.0, 4.0, 2.0, 3.0}, 2.0}};
  for (const Case& aCase : aCases)
  {
    SCOPED_TRACE(aCase.Distance);
    NCollection_Array1<gp_Pnt> aCurvePoles(1, 3);
    for (size_t i = 0; i < 3; ++i)
    {
      aCurvePoles.ChangeAt(i) =
        gp_Pnt(static_cast<double>(i), aCase.CurvePoles[2 * i], aCase.CurvePoles[2 * i + 1]);
    }
    const GeomAdaptor_Curve   aCurve(new Geom_BezierCurve(aCurvePoles));
    const GeomAdaptor_Surface aSurface(makeWavyPatch(aCase.Heights));
    const Extrema_ExtCS       anExtrema(aCurve,
                                  aSurface,
                                  Precision::PConfusion(),
                                  Precision::PConfusion());
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_GE(anExtrema.NbExt(), 1);
    double aDistance = RealLast();
    for (int i = 1; i <= anExtrema.NbExt(); ++i)
    {
      aDistance = std::min(aDistance, std::sqrt(anExtrema.SquareDistance(i)));
    }
    EXPECT_NEAR(aDistance, aCase.Distance, 1.0e-6);
  }
}

//==================================================================================================

TEST(Extrema_ExtCS_Test, Perform_ParabolaInDiagonalValley_FindsNearestDistance)
{
  // Distance has a diagonal valley to U = 0; expected value is from a refined grid.
  const double               aHeights[] = {2.0, -2.0, -2.0, -1.0, 2.0, -1.0, 1.0, -2.0, -1.0};
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (size_t i = 0; i < aPoles.Size(); ++i)
  {
    const double aRow    = static_cast<double>(i / 3);
    const double aColumn = static_cast<double>(i % 3);
    aPoles.ChangeAt(i)   = gp_Pnt(2.0 * aRow - 2.0, 2.0 * aColumn - 2.0, aHeights[i]);
  }
  const gp_Parab aParabola(gp_Ax2(gp_Pnt(0.0, 0.0, 1.0), gp_Dir(0.0, -1.0, -1.0)), 1.0);

  const GeomAdaptor_Curve   aCurve(new Geom_Parabola(aParabola), -3.0, 3.0);
  const GeomAdaptor_Surface aSurface(new Geom_BezierSurface(aPoles));
  const Extrema_ExtCS anExtrema(aCurve, aSurface, Precision::PConfusion(), Precision::PConfusion());
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_GE(anExtrema.NbExt(), 1);
  double aDistance = RealLast();
  for (int i = 1; i <= anExtrema.NbExt(); ++i)
  {
    aDistance = std::min(aDistance, std::sqrt(anExtrema.SquareDistance(i)));
  }
  EXPECT_NEAR(aDistance, 0.964239, 1.0e-5);
}

//==================================================================================================

// Nearest point is an end of curve, which search must not replace by a farther point.
TEST(Extrema_ExtCS_Test, BezierAndTorus_NearestPointAtCurveEnd_IsKept)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  aPoles(1) = gp_Pnt(-2.0436824578996502, -2.702245970657724, 6.7199146789552424);
  aPoles(2) = gp_Pnt(3.8622050062905284, -1.1680913372496238, 8.4614998569744273);
  aPoles(3) = gp_Pnt(4.1099024344334323, -1.5862840107910021, 5.2628706455450471);
  aPoles(4) = gp_Pnt(5.3148715923501921, -5.6648149019806668, 2.3781805569422736);
  aPoles(5) = gp_Pnt(3.4705490840902637, -0.30373273977632298, -3.2119247908934829);
  const occ::handle<Geom_BezierCurve>     aCurve = new Geom_BezierCurve(aPoles);
  const occ::handle<Geom_ToroidalSurface> aTorus = new Geom_ToroidalSurface(
    gp_Ax3(gp_Pnt(3.0, 2.0, 1.0), gp_Dir(0.0, 1.0, 0.0), gp_Dir(0.0, 0.0, 1.0)),
    3.0,
    2.0);
  const GeomAdaptor_Curve   aCurveAdaptor(aCurve);
  const GeomAdaptor_Surface aSurfaceAdaptor(aTorus);

  const Extrema_ExtCS anExtrema(aCurveAdaptor, aSurfaceAdaptor, 1.0e-10, 1.0e-10);

  ASSERT_TRUE(anExtrema.IsDone());
  double aSmallest = std::numeric_limits<double>::max();
  for (int anIndex = 1; anIndex <= anExtrema.NbExt(); ++anIndex)
  {
    aSmallest = std::min(aSmallest, anExtrema.SquareDistance(anIndex));
  }
  // Squared distance from end of curve to torus is 0.378677.
  EXPECT_NEAR(aSmallest, 0.378677, 1.e-6);
}
