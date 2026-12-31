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

#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_Plane.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <GeomFill_LocationDraft.hxx>
#include <gp_Dir.hxx>
#include <gp_Mat.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>

#include <gtest/gtest.h>

namespace
{
//! Compares derivatives of stop point with central differences.
void checkStopPoint(const occ::handle<Adaptor3d_Surface>& theStop)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(-3.0, 0.0, 0.1);
  aPoles(2) = gp_Pnt(-1.0, 0.8, -0.1);
  aPoles(3) = gp_Pnt(1.0, -0.6, 0.2);
  aPoles(4) = gp_Pnt(3.0, 0.4, 0.0);

  GeomFill_LocationDraft aLaw(gp::DZ(), 0.3);
  ASSERT_TRUE(aLaw.SetCurve(new GeomAdaptor_Curve(new Geom_BezierCurve(aPoles))));
  aLaw.SetStopSurf(theStop);
  ASSERT_TRUE(aLaw.IsIntersec());

  constexpr double aStep = 1.0e-3;
  for (const double aParameter : {0.23, 0.51, 0.77})
  {
    SCOPED_TRACE(aParameter);
    gp_Mat                       aM, aDM, aD2M;
    gp_Vec                       aV, aDV, aD2V;
    NCollection_Array1<gp_Pnt2d> aPoint(1, 2), aBefore(1, 2), anAfter(1, 2);
    NCollection_Array1<gp_Vec2d> aD1(1, 2), aD1Before(1, 2), aD1After(1, 2), aD1OfD2(1, 2),
      aD2(1, 2);
    ASSERT_TRUE(aLaw.D1(aParameter - aStep, aM, aV, aDM, aDV, aBefore, aD1Before));
    ASSERT_TRUE(aLaw.D1(aParameter + aStep, aM, aV, aDM, aDV, anAfter, aD1After));
    ASSERT_TRUE(aLaw.D1(aParameter, aM, aV, aDM, aDV, aPoint, aD1));
    ASSERT_TRUE(aLaw.D2(aParameter, aM, aV, aDM, aDV, aD2M, aD2V, aPoint, aD1OfD2, aD2));
    for (int i = 1; i <= 2; ++i)
    {
      const gp_Vec2d aDifference1 = gp_Vec2d(aBefore(i), anAfter(i)) / (2.0 * aStep);
      const gp_Vec2d aDifference2 = (aD1After(i) - aD1Before(i)) / (2.0 * aStep);
      EXPECT_LE((aD1(i) - aDifference1).Magnitude(), 5.0e-5) << "point " << i;
      EXPECT_LE((aD1OfD2(i) - aDifference1).Magnitude(), 5.0e-5) << "point " << i;
      EXPECT_LE((aD2(i) - aDifference2).Magnitude(), 5.0e-4) << "point " << i;
    }
  }
}
} // namespace

TEST(GeomFill_LocationDraftTest, StopPoint_ObliquePlane_DerivativesMatchDifferences)
{
  checkStopPoint(
    new GeomAdaptor_Surface(new Geom_Plane(gp_Pnt(0.0, 0.0, 5.0), gp_Dir(0.2, -0.1, 1.0)),
                            -50.0,
                            50.0,
                            -50.0,
                            50.0));
}

TEST(GeomFill_LocationDraftTest, StopPoint_BezierSurface_DerivativesMatchDifferences)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) = gp_Pnt((i - 2) * 10.0, (j - 2) * 10.0, 5.0 + ((i * 2 + j) % 3));
    }
  }
  checkStopPoint(new GeomAdaptor_Surface(new Geom_BezierSurface(aPoles)));
}
