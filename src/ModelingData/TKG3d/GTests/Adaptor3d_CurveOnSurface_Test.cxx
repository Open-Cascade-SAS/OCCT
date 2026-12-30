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

#include <Adaptor3d_CurveOnSurface.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_Line.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

namespace
{

//==================================================================================================

// Flat for u < 0.5, slope 2 for u > 0.5.
occ::handle<Geom_BSplineSurface> creasedSurface()
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  for (int aU = 1; aU <= 3; ++aU)
  {
    for (int aV = 1; aV <= 2; ++aV)
    {
      aPoles.SetValue(aU, aV, gp_Pnt(0.5 * (aU - 1), aV - 1, aU == 3 ? 1.0 : 0.0));
    }
  }
  NCollection_Array1<double> aUKnots(1, 3), aVKnots(1, 2);
  aUKnots.SetValue(1, 0.0);
  aUKnots.SetValue(2, 0.5);
  aUKnots.SetValue(3, 1.0);
  aVKnots.SetValue(1, 0.0);
  aVKnots.SetValue(2, 1.0);
  NCollection_Array1<int> aUMults(1, 3), aVMults(1, 2);
  aUMults.SetValue(1, 2);
  aUMults.SetValue(2, 1);
  aUMults.SetValue(3, 2);
  aVMults.Init(2);
  return new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1);
}
} // namespace

//==================================================================================================

TEST(Adaptor3d_CurveOnSurfaceTest, EvalD1_EndOnSurfaceKnot_UsesSideOfCurve)
{
  const occ::handle<Adaptor3d_Surface> aSurface = new GeomAdaptor_Surface(creasedSurface());
  for (const double aDirection : {1.0, -1.0})
  {
    const occ::handle<Adaptor2d_Curve2d> aPCurve =
      new Geom2dAdaptor_Curve(new Geom2d_Line(gp_Pnt2d(0.5, 0.5), gp_Dir2d(aDirection, 0.0)),
                              0.0,
                              0.4);
    const Adaptor3d_CurveOnSurface aCurve(aPCurve, aSurface);

    EXPECT_NEAR(aCurve.EvalD1(0.0).D1.Z(), aDirection > 0.0 ? 2.0 : 0.0, 1.e-12);
  }
}
