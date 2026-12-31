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

#include <Adaptor3d_Curve.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_Line.hxx>
#include <Geom_Parabola.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <ProjLib_PrjResolve.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
constexpr double THE_TOL_2D   = 1.0e-7;
constexpr double THE_FUNC_TOL = 1.0e-10;

//==================================================================================================

// Projects (theX, 2, 0) on y = x^2 extruded along Z. Above sqrt(2) only positive root is left.
bool project(const double theX, const double theStart, gp_Pnt2d& theSolution)
{
  const gp_Ax2 aParabolaAxes(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, -1.0), gp_Dir(0.0, 1.0, 0.0));
  const occ::handle<Geom_Parabola> aParabola = new Geom_Parabola(aParabolaAxes, 0.25);
  const GeomAdaptor_Surface        aSurface(
    new Geom_SurfaceOfLinearExtrusion(aParabola, gp_Dir(0.0, 0.0, 1.0)),
    -3.0,
    3.0,
    -1.0,
    1.0);
  const GeomAdaptor_Curve aCurve(new Geom_Line(gp_Pnt(0.0, 2.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                                 -3.0,
                                 3.0);
  ProjLib_PrjResolve      aSolver(aCurve, aSurface, 1);
  aSolver.Perform(theX,
                  theStart,
                  0.0,
                  gp_Pnt2d(THE_TOL_2D, THE_TOL_2D),
                  gp_Pnt2d(-3.0, -1.0),
                  gp_Pnt2d(3.0, 1.0),
                  THE_FUNC_TOL);
  if (!aSolver.IsDone())
  {
    return false;
  }
  theSolution = aSolver.Solution();
  return true;
}
} // namespace

//==================================================================================================

TEST(ProjLib_PrjResolveTest, Perform_BeforeBranchEnd_ReturnsRootOfTheBranch)
{
  gp_Pnt2d aSolution;
  ASSERT_TRUE(project(1.4, -0.8, aSolution));
  const double aU = aSolution.X();
  EXPECT_LT(aU, -std::sqrt(0.5));
  EXPECT_NEAR(2.0 * aU * aU * aU - 3.0 * aU, 1.4, 1.0e-9);
  EXPECT_NEAR(aSolution.Y(), 0.0, THE_TOL_2D);
}

//==================================================================================================

// A start on vanished branch must give no solution, a start on other branch must find its root.
TEST(ProjLib_PrjResolveTest, Perform_BehindBranchEnd_DoesNotReturnMinimumOfResidual)
{
  for (const double aGap : {1.0e-7, 1.0e-6, 5.0e-6, 1.0e-4})
  {
    SCOPED_TRACE(aGap);
    const double aX = std::sqrt(2.0) + aGap;
    gp_Pnt2d     aSolution;
    EXPECT_FALSE(project(aX, -0.72, aSolution));
    ASSERT_TRUE(project(aX, 1.3, aSolution));
    const double aU = aSolution.X();
    EXPECT_GT(aU, std::sqrt(0.5));
    EXPECT_NEAR(2.0 * aU * aU * aU - 3.0 * aU, aX, 1.0e-9);
  }
}
