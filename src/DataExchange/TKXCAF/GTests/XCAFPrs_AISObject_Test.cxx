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

#include <AIS_InteractiveObject.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <TDocStd_Application.hxx>
#include <TDocStd_Document.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XCAFPrs_AISObject.hxx>
#include <XCAFPrs_Driver.hxx>

#include <gtest/gtest.h>

namespace
{
TDF_Label addBox(occ::handle<TDocStd_Document>& theDoc)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
  anApp->NewDocument("XmlXCAF", theDoc);
  occ::handle<XCAFDoc_ShapeTool> aShapeTool = XCAFDoc_DocumentTool::ShapeTool(theDoc->Main());
  return aShapeTool->AddShape(BRepPrimAPI_MakeBox(10., 20., 30.).Shape());
}
} // namespace

//==================================================================================================

TEST(XCAFPrs_AISObjectTest, ToDisplayNames_DefaultFalse_PerObject)
{
  occ::handle<TDocStd_Document> aDoc;
  const TDF_Label               aLabel = addBox(aDoc);
  ASSERT_FALSE(aLabel.IsNull());

  const occ::handle<XCAFPrs_AISObject> anObjA = new XCAFPrs_AISObject(aLabel);
  const occ::handle<XCAFPrs_AISObject> anObjB = new XCAFPrs_AISObject(aLabel);
  EXPECT_FALSE(anObjA->ToDisplayNames());
  anObjA->SetToDisplayNames(true);

  EXPECT_TRUE(anObjA->ToDisplayNames());
  EXPECT_FALSE(anObjB->ToDisplayNames());
}

//==================================================================================================

TEST(XCAFPrs_AISObjectTest, Driver_Update_KeepsDisplayNames)
{
  occ::handle<TDocStd_Document> aDoc;
  const TDF_Label               aLabel = addBox(aDoc);
  ASSERT_FALSE(aLabel.IsNull());

  const occ::handle<XCAFPrs_AISObject> aPrevObj = new XCAFPrs_AISObject(aLabel);
  aPrevObj->SetToDisplayNames(true);
  occ::handle<AIS_InteractiveObject> anAis = aPrevObj;

  XCAFPrs_Driver aDriver;
  ASSERT_TRUE(aDriver.Update(aLabel, anAis));

  const occ::handle<XCAFPrs_AISObject> aNewObj = occ::down_cast<XCAFPrs_AISObject>(anAis);
  ASSERT_FALSE(aNewObj.IsNull());
  EXPECT_TRUE(aNewObj->ToDisplayNames());
}
