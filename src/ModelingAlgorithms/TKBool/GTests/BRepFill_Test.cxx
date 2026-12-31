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

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepFill.hxx>
#include <Precision.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Elips.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{

// Checks axis system of BRepFill::Axe() for a vertical profile segment that starts at a point.
void checkAxis(const TopoDS_Wire& theSpine,
               const gp_Pnt&      theProfileStart,
               const gp_Pnt&      theNearest,
               const gp_Vec&      theTangent)
{
  const gp_Pnt      aProfileEnd = theProfileStart.Translated(gp_Vec(0.0, 0.0, 5.0));
  const TopoDS_Wire aProfile =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(theProfileStart, aProfileEnd));

  gp_Ax3 anAxis;
  bool   isOnSpine = true;
  BRepFill::Axe(theSpine, aProfile, anAxis, isOnSpine, Precision::Confusion());

  EXPECT_FALSE(isOnSpine);
  EXPECT_NEAR(anAxis.Location().Distance(theNearest), 0.0, Precision::Confusion());
  EXPECT_NEAR(std::abs(anAxis.XDirection().Dot(gp_Dir(theTangent))), 1.0, Precision::Angular());
}

} // namespace

TEST(BRepFillTest, Axe_TwoMinimaOnEllipse_TakesNearest)
{
  const gp_Elips    anEllipse(gp_Ax2(), 2.0, 1.0);
  const TopoDS_Wire aSpine = BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(anEllipse));

  checkAxis(aSpine, gp_Pnt(0.0, -0.1, 0.0), gp_Pnt(0.0, -1.0, 0.0), gp_Vec(1.0, 0.0, 0.0));
  checkAxis(aSpine, gp_Pnt(0.0, 0.1, 0.0), gp_Pnt(0.0, 1.0, 0.0), gp_Vec(1.0, 0.0, 0.0));
}

TEST(BRepFillTest, Axe_NoExtremumOnArc_TakesNearestEnd)
{
  const gp_Circ     aCircle(gp_Ax2(), 1.0);
  const TopoDS_Wire aSpine = BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(aCircle, 0.0, M_PI_2));

  checkAxis(aSpine, gp_Pnt(2.0, -1.0, 0.0), gp_Pnt(1.0, 0.0, 0.0), gp_Vec(0.0, 1.0, 0.0));
  checkAxis(aSpine, gp_Pnt(-1.0, 2.0, 0.0), gp_Pnt(0.0, 1.0, 0.0), gp_Vec(1.0, 0.0, 0.0));
}

TEST(BRepFillTest, Axe_ProfileNearPolygonEnd_TakesEndInsteadOfFarExtremum)
{
  // Profile start projects only on last edge, which is far away.
  BRepBuilderAPI_MakePolygon aPolygon(gp_Pnt(0.0, 0.0, 0.0),
                                      gp_Pnt(4.0, 0.0, 0.0),
                                      gp_Pnt(4.0, 4.0, 0.0),
                                      gp_Pnt(-4.0, 4.0, 0.0));
  checkAxis(aPolygon.Wire(), gp_Pnt(-1.0, 0.5, 0.0), gp_Pnt(0.0, 0.0, 0.0), gp_Vec(1.0, 0.0, 0.0));
}
