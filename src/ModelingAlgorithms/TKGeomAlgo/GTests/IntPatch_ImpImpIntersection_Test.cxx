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

#include <Adaptor3d_TopolTool.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <IntPatch_ImpImpIntersection.hxx>
#include <IntPatch_Point.hxx>
#include <gp_Ax3.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
//! Checks number of lines and that each expected contact point is reported.
void checkContact(const occ::handle<Geom_Surface>& theSurface1,
                  const occ::handle<Geom_Surface>& theSurface2,
                  const int                        theNbLines,
                  const gp_Pnt&                    theContact)
{
  const occ::handle<GeomAdaptor_Surface> anAdaptor1 =
    new GeomAdaptor_Surface(theSurface1, 0.0, 2.0 * M_PI, -20.0, 20.0);
  const occ::handle<GeomAdaptor_Surface> anAdaptor2 =
    new GeomAdaptor_Surface(theSurface2, 0.0, 2.0 * M_PI, -20.0, 20.0);
  const IntPatch_ImpImpIntersection anInter(anAdaptor1,
                                            new Adaptor3d_TopolTool(anAdaptor1),
                                            anAdaptor2,
                                            new Adaptor3d_TopolTool(anAdaptor2),
                                            1.e-7,
                                            1.e-7);
  ASSERT_TRUE(anInter.IsDone());
  EXPECT_FALSE(anInter.IsEmpty());
  EXPECT_EQ(anInter.NbLines(), theNbLines);

  double aDistance = RealLast();
  for (int i = 1; i <= anInter.NbPnts(); ++i)
  {
    aDistance = std::min(aDistance, anInter.Point(i).Value().Distance(theContact));
  }
  EXPECT_NEAR(aDistance, 0.0, 1.e-6);
}
} // namespace

//==================================================================================================

TEST(IntPatch_ImpImpIntersectionTest, CylinderCone_IsolatedContact_IsReportedAsPoint)
{
  const double                           aHalf = std::sqrt(0.5);
  const occ::handle<Geom_ConicalSurface> aCone = new Geom_ConicalSurface(
    gp_Ax3(gp_Pnt(0, -1, 3), gp_Dir(-aHalf, 0, aHalf), gp_Dir(aHalf, 0, aHalf)),
    M_PI / 4,
    2.0);
  const occ::handle<Geom_CylindricalSurface> aCylinder = new Geom_CylindricalSurface(
    gp_Ax3(gp_Pnt(0, -3, 1), gp_Dir(aHalf, 0, aHalf), gp_Dir(aHalf, 0, -aHalf)),
    1.0);
  const gp_Pnt aContact(0.5, -3.0 + aHalf, 2.5);

  checkContact(aCylinder, aCone, 0, aContact);
  checkContact(aCone, aCylinder, 0, aContact);
}

//==================================================================================================

TEST(IntPatch_ImpImpIntersectionTest, CylinderCone_ContactBesideCurves_IsReportedAsPoint)
{
  const double                           aHalf = std::sqrt(0.5);
  const occ::handle<Geom_ConicalSurface> aCone = new Geom_ConicalSurface(
    gp_Ax3(gp_Pnt(-1, 2, 2), gp_Dir(-aHalf, aHalf, 0), gp_Dir(aHalf, aHalf, 0)),
    M_PI / 4,
    2.0);
  const occ::handle<Geom_CylindricalSurface> aCylinder = new Geom_CylindricalSurface(
    gp_Ax3(gp_Pnt(2, 1, 0), gp_Dir(-aHalf, -aHalf, 0), gp_Dir(-aHalf, aHalf, 0)),
    2.0);
  const gp_Pnt aContact(0.0, 1.0, std::sqrt(2.0));

  checkContact(aCylinder, aCone, 1, aContact);
  checkContact(aCone, aCylinder, 1, aContact);
}
