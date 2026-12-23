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

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <Message_Msg.hxx>
#include <NCollection_DataMap.hxx>
#include <NCollection_List.hxx>
#include <ShapeBuild_ReShape.hxx>
#include <ShapeExtend_MsgRegistrator.hxx>
#include <ShapeProcess_ShapeContext.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS_Edge.hxx>
#include <gp_Pnt.hxx>

//==================================================================================================

TEST(ShapeProcess_ShapeContextTest, RecordModification_CyclicReplacement_CollectsMessagesOnce)
{
  const TopoDS_Edge anEdge1 = BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(1, 0, 0));
  const TopoDS_Edge anEdge2 = BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(2, 0, 0));
  const TopoDS_Edge anEdge3 = BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(3, 0, 0));
  const occ::handle<ShapeBuild_ReShape> aReShape = new ShapeBuild_ReShape();
  aReShape->Replace(anEdge1, anEdge2);
  aReShape->Replace(anEdge2, anEdge3);
  aReShape->Replace(anEdge3, anEdge1);
  const occ::handle<ShapeExtend_MsgRegistrator> aMessages = new ShapeExtend_MsgRegistrator();
  aMessages->Send(anEdge2, Message_Msg("Test"), Message_Warning);

  const occ::handle<ShapeProcess_ShapeContext> aContext =
    new ShapeProcess_ShapeContext(anEdge1, "");
  aContext->SetDetalisation(TopAbs_EDGE);
  aContext->RecordModification(aReShape, aMessages);

  const NCollection_List<Message_Msg>* aList = aContext->Messages()->MapShape().Seek(anEdge1);
  ASSERT_NE(aList, nullptr);
  EXPECT_EQ(aList->Size(), 1u);
}
