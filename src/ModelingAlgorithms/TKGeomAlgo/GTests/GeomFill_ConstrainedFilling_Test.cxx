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
#include <Geom2d_BezierCurve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <GeomFill_BoundWithSurf.hxx>
#include <GeomFill_ConstrainedFilling.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_Plane.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

namespace
{
//==================================================================================================

// Boundary on plane Z = 0, given by three poles of a 2d Bezier curve.
occ::handle<GeomFill_Boundary> planeBoundary(const gp_Pnt2d& theFirst,
                                             const gp_Pnt2d& theMiddle,
                                             const gp_Pnt2d& theLast)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles.ChangeAt(0) = theFirst;
  aPoles.ChangeAt(1) = theMiddle;
  aPoles.ChangeAt(2) = theLast;
  const occ::handle<Geom2dAdaptor_Curve> aPCurve =
    new Geom2dAdaptor_Curve(new Geom2d_BezierCurve(aPoles));
  const occ::handle<GeomAdaptor_Surface> aPlane = new GeomAdaptor_Surface(new Geom_Plane(gp_Ax3()));
  return new GeomFill_BoundWithSurf(Adaptor3d_CurveOnSurface(aPCurve, aPlane), 1.0e-7, 1.0e-4);
}

//==================================================================================================

// Fills unit square. At one bottom corner a side is tangent to bottom side, so field of tangency
// vanishes there. theNoise moves middle pole of this side.
occ::handle<Geom_BSplineSurface> fillSquare(const bool theIsRightCorner, const double theNoise)
{
  const double aCornerX = theIsRightCorner ? 1.0 : 0.0;
  const double aBentX   = 0.5;
  const auto   aSide    = [&](const double theX) {
    const gp_Pnt2d aMiddle = theX == aCornerX ? gp_Pnt2d(aBentX, theNoise) : gp_Pnt2d(theX, 0.5);
    return planeBoundary(gp_Pnt2d(theX, 0.0), aMiddle, gp_Pnt2d(theX, 1.0));
  };

  GeomFill_ConstrainedFilling aFilling(8, 10);
  aFilling.Init(planeBoundary(gp_Pnt2d(0.0, 0.0), gp_Pnt2d(0.5, 0.0), gp_Pnt2d(1.0, 0.0)),
                aSide(1.0),
                planeBoundary(gp_Pnt2d(1.0, 1.0), gp_Pnt2d(0.5, 1.0), gp_Pnt2d(0.0, 1.0)),
                aSide(0.0),
                true);
  return aFilling.Surface();
}
} // namespace

//==================================================================================================

TEST(GeomFill_ConstrainedFillingTest, FieldVanishingAtCorner_RoundingSign_DoesNotChangeSurface)
{
  for (const bool isRightCorner : {false, true})
  {
    const occ::handle<Geom_BSplineSurface> anExpected = fillSquare(isRightCorner, 0.0);
    ASSERT_FALSE(anExpected.IsNull());
    for (const double aNoise : {-1.0e-15, 1.0e-15})
    {
      const occ::handle<Geom_BSplineSurface> aSurface = fillSquare(isRightCorner, aNoise);
      ASSERT_FALSE(aSurface.IsNull());
      for (int i = 0; i <= 8; ++i)
      {
        for (int j = 0; j <= 8; ++j)
        {
          const gp_Pnt aPoint = aSurface->EvalD0(i / 8.0, j / 8.0);
          EXPECT_NEAR(aPoint.Distance(anExpected->EvalD0(i / 8.0, j / 8.0)), 0.0, 1.0e-9)
            << "corner " << isRightCorner << " noise " << aNoise << " at " << i << " " << j;
        }
      }
    }
  }
}
