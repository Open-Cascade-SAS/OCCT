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

#include <Geom2dInt_Geom2dCurveTool.hxx>

#include <Bnd_Box2d.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <NCollection_Array1.hxx>
#include <gp.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

//==================================================================================================

TEST(Geom2dInt_Geom2dCurveToolTest, Bounds_SplineSpan_UsesActivePolesOnly)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0.0, 0.0);
  aPoles(2) = gp_Pnt2d(1.0, 0.0);
  aPoles(3) = gp_Pnt2d(1.0, 5.0);
  NCollection_Array1<double> aKnots(1, 3);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aKnots(3) = 2.0;
  NCollection_Array1<int> aMults(1, 3);
  aMults(1) = 2;
  aMults(2) = 1;
  aMults(3) = 2;
  const Geom2dAdaptor_Curve aCurve(new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1));

  const Bnd_Box2d aBox = Geom2dInt_Geom2dCurveTool::Bounds(aCurve, 0.25, 0.75, 0.0);

  ASSERT_FALSE(aBox.IsVoid());
  const auto [aXMin, aXMax, aYMin, aYMax] = aBox.Get();
  EXPECT_EQ(aXMin, 0.0);
  EXPECT_EQ(aXMax, 1.0);
  EXPECT_EQ(aYMin, 0.0);
  EXPECT_EQ(aYMax, 0.0);
}

//==================================================================================================

TEST(Geom2dInt_Geom2dCurveToolTest, Bounds_Circle_IncludesToleranceGap)
{
  const Geom2dAdaptor_Curve aCurve(new Geom2d_Circle(gp_Ax22d(), 2.0));

  const Bnd_Box2d aBox = Geom2dInt_Geom2dCurveTool::Bounds(aCurve, 0.0, 2.0 * M_PI, 0.25);

  const auto [aXMin, aXMax, aYMin, aYMax] = aBox.Get();
  EXPECT_NEAR(aXMin, -2.25, 1.0e-7);
  EXPECT_NEAR(aXMax, 2.25, 1.0e-7);
  EXPECT_NEAR(aYMin, -2.25, 1.0e-7);
  EXPECT_NEAR(aYMax, 2.25, 1.0e-7);
}
