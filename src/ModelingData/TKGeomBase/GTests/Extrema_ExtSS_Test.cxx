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
#include <Extrema_ExtSS.hxx>
#include <Extrema_POnSurf.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Precision.hxx>
#include <Standard_OutOfRange.hxx>
#include <StdFail_NotDone.hxx>
#include <Standard_Real.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

#include <cmath>

TEST(Extrema_ExtSS_Test, Points_ParallelPlanes_Throws)
{
  occ::handle<Geom_Plane> aP1 = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_Plane> aP2 = new Geom_Plane(gp_Pnt(0, 0, 5), gp_Dir(0, 0, 1));

  GeomAdaptor_Surface aS1(aP1, -10.0, 10.0, -10.0, 10.0);
  GeomAdaptor_Surface aS2(aP2, -10.0, 10.0, -10.0, 10.0);

  Extrema_ExtSS aExt(aS1, aS2, Precision::PConfusion(), Precision::PConfusion());
  ASSERT_TRUE(aExt.IsDone());
  ASSERT_TRUE(aExt.IsParallel());

  ASSERT_EQ(aExt.NbExt(), 1);
  EXPECT_NEAR(std::sqrt(aExt.SquareDistance(1)), 5.0, Precision::Confusion());

  Extrema_POnSurf aPS1, aPS2;
  EXPECT_THROW(aExt.Points(1, aPS1, aPS2), Standard_OutOfRange);
}

TEST(Extrema_ExtSS_Test, Points_SeparatedSpheres_ReturnsExtrema)
{
  occ::handle<Geom_SphericalSurface> aSph1 =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 3.0);
  occ::handle<Geom_SphericalSurface> aSph2 =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(20, 0, 0), gp_Dir(0, 0, 1)), 5.0);

  GeomAdaptor_Surface aS1(aSph1, 0.0, 2.0 * M_PI, -M_PI_2, M_PI_2);
  GeomAdaptor_Surface aS2(aSph2, 0.0, 2.0 * M_PI, -M_PI_2, M_PI_2);

  Extrema_ExtSS aExt(aS1, aS2, Precision::PConfusion(), Precision::PConfusion());
  ASSERT_TRUE(aExt.IsDone());
  ASSERT_FALSE(aExt.IsParallel());
  ASSERT_GT(aExt.NbExt(), 0);

  Extrema_POnSurf aP1;
  Extrema_POnSurf aP2;
  EXPECT_THROW(aExt.Points(0, aP1, aP2), Standard_OutOfRange);
  EXPECT_THROW(aExt.Points(aExt.NbExt() + 1, aP1, aP2), Standard_OutOfRange);

  double aMinSquareDistance = RealLast();
  for (int anI = 1; anI <= aExt.NbExt(); ++anI)
  {
    Extrema_POnSurf aPS1, aPS2;
    ASSERT_NO_THROW(aExt.Points(anI, aPS1, aPS2));
    EXPECT_NEAR(aPS1.Value().Distance(aPS2.Value()),
                std::sqrt(aExt.SquareDistance(anI)),
                Precision::Confusion());
    if (aExt.SquareDistance(anI) < aMinSquareDistance)
    {
      aMinSquareDistance = aExt.SquareDistance(anI);
    }
  }
  EXPECT_NEAR(std::sqrt(aMinSquareDistance), 12.0, Precision::Confusion());
}

TEST(Extrema_ExtSS_Test, Points_NotDone_Throws)
{
  Extrema_ExtSS   aExt;
  Extrema_POnSurf aP1;
  Extrema_POnSurf aP2;

  ASSERT_FALSE(aExt.IsDone());
  EXPECT_THROW(aExt.Points(1, aP1, aP2), StdFail_NotDone);
}

namespace
{
// Bezier patch of degree 2 over a unit grid of poles with given heights.
occ::handle<Geom_BezierSurface> makeWavyPatch(const double (&theHeights)[9], const double theStartX)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (size_t i = 0; i < 3; ++i)
  {
    for (size_t j = 0; j < 3; ++j)
    {
      aPoles.ChangeAt(i, j) =
        gp_Pnt(theStartX + static_cast<double>(i), static_cast<double>(j), theHeights[3 * i + j]);
    }
  }
  return new Geom_BezierSurface(aPoles);
}
} // namespace

//==================================================================================================

TEST(Extrema_ExtSS_Test, Perform_NearestPointsOnBounds_FindsNearestDistance)
{
  // At nearest points distance still decreases across bounds of both patches.
  struct Case
  {
    double Heights1[9]; // Z of poles of first patch, V index is fastest
    double Heights2[9]; // Z of poles of second patch, V index is fastest
    double Distance;    // between a pole on boundary of each patch
  };

  const Case aCases[] = {{{-2.0, -1.0, 1.0, 0.0, 2.0, 0.0, 0.0, -1.0, 2.0},
                          {4.0, 3.0, 3.0, 4.0, 3.0, 4.0, 2.0, 4.0, 3.0},
                          std::sqrt(2.0)},
                         {{-2.0, 2.0, -1.0, 1.0, 2.0, -1.0, 2.0, -1.0, 0.0},
                          {3.0, 4.0, 4.0, 3.0, 3.0, 3.0, 4.0, 3.0, 2.0},
                          std::sqrt(3.0)}};
  for (const Case& aCase : aCases)
  {
    SCOPED_TRACE(aCase.Distance);
    const GeomAdaptor_Surface aSurface1(makeWavyPatch(aCase.Heights1, 0.0));
    const GeomAdaptor_Surface aSurface2(makeWavyPatch(aCase.Heights2, -1.0));
    const Extrema_ExtSS       anExtrema(aSurface1,
                                  aSurface2,
                                  Precision::PConfusion(),
                                  Precision::PConfusion());
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_GE(anExtrema.NbExt(), 1);
    double aDistance = RealLast();
    for (int i = 1; i <= anExtrema.NbExt(); ++i)
    {
      aDistance = std::min(aDistance, std::sqrt(anExtrema.SquareDistance(i)));
    }
    EXPECT_NEAR(aDistance, aCase.Distance, 1.0e-5);
  }
}
