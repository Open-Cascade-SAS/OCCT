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

#include <gtest/gtest.h>

#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <BRepOffsetAPI_MakeDraft.hxx>
#include <GProp_GProps.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <TopoDS_Wire.hxx>

// For side length 3.6 rounding puts last sample of contour above its length.
TEST(BRepOffsetAPI_MakeDraftTest, Perform_LastSampleRoundsAboveLength_BuildsWalls)
{
  const double aSide   = 3.6;
  const double anAngle = 0.1;
  const double aLength = 1.0;

  BRepBuilderAPI_MakePolygon aPolygon(gp_Pnt(0.0, 0.0, 0.0),
                                      gp_Pnt(aSide, 0.0, 0.0),
                                      gp_Pnt(aSide, aSide, 0.0),
                                      gp_Pnt(0.0, aSide, 0.0),
                                      true);

  BRepOffsetAPI_MakeDraft aDraft(aPolygon.Wire(), gp_Dir(0.0, 0.0, 1.0), anAngle);
  aDraft.Perform(aLength);
  ASSERT_TRUE(aDraft.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aDraft.Shape()).IsValid());

  GProp_GProps aProperties;
  BRepGProp::SurfaceProperties(aDraft.Shape(), aProperties);
  EXPECT_GT(aProperties.Mass(), 4.0 * aSide * aLength * 0.9);
}
