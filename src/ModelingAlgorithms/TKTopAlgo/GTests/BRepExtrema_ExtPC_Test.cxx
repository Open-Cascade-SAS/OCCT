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
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepExtrema_ExtCC.hxx>
#include <BRepExtrema_ExtPC.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

//==================================================================================================

TEST(BRepExtrema_ExtPCTest, NbExt_NotPerformed_Throws)
{
  const BRepExtrema_ExtPC anExtrema;
  EXPECT_FALSE(anExtrema.IsDone());
  EXPECT_THROW(anExtrema.NbExt(), StdFail_NotDone);
  EXPECT_THROW(anExtrema.SquareDistance(1), StdFail_NotDone);
}

//==================================================================================================

TEST(BRepExtrema_ExtPCTest, SquareDistance_IndexOutOfRange_Throws)
{
  const TopoDS_Edge       anEdge  = BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(10, 0, 0));
  const TopoDS_Vertex     aVertex = BRepBuilderAPI_MakeVertex(gp_Pnt(5, 1, 0));
  const BRepExtrema_ExtPC anExtrema(aVertex, anEdge);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 1);
  EXPECT_NEAR(anExtrema.SquareDistance(1), 1.0, 1.e-12);
  EXPECT_THROW(anExtrema.SquareDistance(2), Standard_OutOfRange);
}

//==================================================================================================

TEST(BRepExtrema_ExtCCTest, NbExt_NotPerformed_Throws)
{
  const BRepExtrema_ExtCC anExtrema;
  EXPECT_FALSE(anExtrema.IsDone());
  EXPECT_THROW(anExtrema.NbExt(), StdFail_NotDone);
  EXPECT_THROW(anExtrema.SquareDistance(1), StdFail_NotDone);
  EXPECT_THROW(anExtrema.ParameterOnE1(1), StdFail_NotDone);
}
