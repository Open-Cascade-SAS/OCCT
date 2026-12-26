// Copyright (c) 2025 OPEN CASCADE SAS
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

#include <BinXCAFDrivers.hxx>
#include <BRep_Builder.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <gp_Trsf.hxx>
#include <Quantity_Color.hxx>
#include <Standard_Failure.hxx>
#include <Standard_GUID.hxx>
#include <TCollection_AsciiString.hxx>
#include <TDataStd_Name.hxx>
#include <TDF_ChildIterator.hxx>
#include <TDocStd_Application.hxx>
#include <TDocStd_Document.hxx>
#include <TopoDS_Compound.hxx>
#include <TopExp_Explorer.hxx>
#include <XCAFDoc.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_Editor.hxx>
#include <XCAFDoc_ShapeTool.hxx>

#include <gtest/gtest.h>

#include <sstream>

namespace
{
occ::handle<TDocStd_Document> createDocument(const occ::handle<TDocStd_Application>& theApp)
{
  occ::handle<TDocStd_Document> aDoc;
  theApp->NewDocument("XmlXCAF", aDoc);
  return aDoc;
}

TCollection_AsciiString labelName(const TDF_Label& theLabel)
{
  occ::handle<TDataStd_Name> aName;
  if (!theLabel.FindAttribute(TDataStd_Name::GetID(), aName))
  {
    return TCollection_AsciiString();
  }
  return TCollection_AsciiString(aName->Get());
}

TopoDS_Compound makeLocatedBoxes()
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10., 20., 30.).Shape();
  gp_Trsf            aTrsf1, aTrsf2;
  aTrsf1.SetTranslation(gp_Vec(100., 0., 0.));
  aTrsf2.SetTranslation(gp_Vec(0., 100., 0.));
  BRep_Builder    aBuilder;
  TopoDS_Compound aComp;
  aBuilder.MakeCompound(aComp);
  aBuilder.Add(aComp, aBox.Moved(TopLoc_Location(aTrsf1)));
  aBuilder.Add(aComp, aBox.Moved(TopLoc_Location(aTrsf2)));
  return aComp;
}

} // namespace

TEST(XCAFDoc_Test, OCC738_ShapeRefGUID)
{
  // Bug OCC738: The GUIDs in XCAFDoc have incorrect format
  // This test verifies that XCAFDoc::ShapeRefGUID() returns a valid GUID

  Standard_GUID aGUID;
  EXPECT_NO_THROW(aGUID = XCAFDoc::ShapeRefGUID());

  // Verify the GUID is not null (all zeros)
  Standard_GUID aNullGUID("00000000-0000-0000-0000-000000000000");
  EXPECT_NE(aGUID, aNullGUID) << "ShapeRefGUID should not be null";
}

TEST(XCAFDoc_Test, OCC738_AssemblyGUID)
{
  // Bug OCC738: The GUIDs in XCAFDoc have incorrect format
  // This test verifies that XCAFDoc::AssemblyGUID() returns a valid GUID

  Standard_GUID aGUID;
  EXPECT_NO_THROW(aGUID = XCAFDoc::AssemblyGUID());

  // Verify the GUID is not null (all zeros)
  Standard_GUID aNullGUID("00000000-0000-0000-0000-000000000000");
  EXPECT_NE(aGUID, aNullGUID) << "AssemblyGUID should not be null";
}

TEST(XCAFDoc_Test, OCC23595_AutoNaming)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
  occ::handle<TDocStd_Document>    aDoc  = createDocument(anApp);
  ASSERT_FALSE(aDoc.IsNull());

  occ::handle<XCAFDoc_ShapeTool> aShTool = XCAFDoc_DocumentTool::ShapeTool(aDoc->Main());
  EXPECT_TRUE(aShTool->AutoNaming()) << "Auto naming should be true by default";

  aShTool->SetAutoNaming(true);
  const TopoDS_Shape aShape1 = BRepPrimAPI_MakeBox(100., 200., 300.).Shape();
  const TDF_Label    aLabel1 = aShTool->AddShape(aShape1);
  EXPECT_EQ(labelName(aLabel1), "SOLID");

  aShTool->SetAutoNaming(false);
  const TopoDS_Shape         aShape2 = BRepPrimAPI_MakeBox(300., 200., 100.).Shape();
  const TDF_Label            aLabel2 = aShTool->AddShape(aShape2);
  occ::handle<TDataStd_Name> anAttr;
  EXPECT_FALSE(aLabel2.FindAttribute(TDataStd_Name::GetID(), anAttr))
    << "Shape should not have a name attribute when auto naming is false";
}

//==================================================================================================

TEST(XCAFDoc_Test, ShapeTool_AutoNaming_PerDocument)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
  occ::handle<TDocStd_Document>    aDocA = createDocument(anApp);
  occ::handle<TDocStd_Document>    aDocB = createDocument(anApp);
  ASSERT_FALSE(aDocA.IsNull());
  ASSERT_FALSE(aDocB.IsNull());

  occ::handle<XCAFDoc_ShapeTool> aToolA = XCAFDoc_DocumentTool::ShapeTool(aDocA->Main());
  occ::handle<XCAFDoc_ShapeTool> aToolB = XCAFDoc_DocumentTool::ShapeTool(aDocB->Main());
  aToolA->SetAutoNaming(false);

  const TopoDS_Shape aBox    = BRepPrimAPI_MakeBox(10., 20., 30.).Shape();
  const TDF_Label    aLabelA = aToolA->AddShape(aBox);
  const TDF_Label    aLabelB = aToolB->AddShape(aBox);
  EXPECT_TRUE(labelName(aLabelA).IsEmpty());
  EXPECT_EQ(labelName(aLabelB), "SOLID");
  EXPECT_TRUE(aToolB->AutoNaming());
  EXPECT_FALSE(aToolA->AutoNaming());
}

//==================================================================================================

TEST(XCAFDoc_Test, ShapeTool_AutoNaming_Disabled_NoAssemblyOrLinkNames)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application();

  {
    occ::handle<TDocStd_Document> aDoc = createDocument(anApp);
    ASSERT_FALSE(aDoc.IsNull());
    occ::handle<XCAFDoc_ShapeTool> aTool = XCAFDoc_DocumentTool::ShapeTool(aDoc->Main());
    aTool->SetAutoNaming(false);
    const TDF_Label anAsmLabel = aTool->AddShape(makeLocatedBoxes(), true);
    ASSERT_FALSE(anAsmLabel.IsNull());
    EXPECT_TRUE(labelName(anAsmLabel).IsEmpty());
    int aNbLabels = 0;
    for (TDF_ChildIterator anIter(aTool->Label(), true); anIter.More(); anIter.Next())
    {
      ++aNbLabels;
      EXPECT_TRUE(labelName(anIter.Value()).IsEmpty());
    }
    EXPECT_GT(aNbLabels, 2);
  }

  {
    occ::handle<TDocStd_Document> aDoc = createDocument(anApp);
    ASSERT_FALSE(aDoc.IsNull());
    occ::handle<XCAFDoc_ShapeTool> aTool = XCAFDoc_DocumentTool::ShapeTool(aDoc->Main());
    aTool->SetAutoNaming(true);
    const TDF_Label anAsmLabel = aTool->AddShape(makeLocatedBoxes(), true);
    ASSERT_FALSE(anAsmLabel.IsNull());
    EXPECT_EQ(labelName(anAsmLabel), "ASSEMBLY");
    int aNbComponents = 0;
    for (TDF_ChildIterator anIter(anAsmLabel); anIter.More(); anIter.Next())
    {
      ++aNbComponents;
      EXPECT_TRUE(labelName(anIter.Value()).StartsWith("=>["));
    }
    EXPECT_EQ(aNbComponents, 2);
  }
}

//==================================================================================================

TEST(XCAFDoc_Test, ShapeTool_AutoNamingScope_RestoresOnException)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
  occ::handle<TDocStd_Document>    aDoc  = createDocument(anApp);
  ASSERT_FALSE(aDoc.IsNull());
  occ::handle<XCAFDoc_ShapeTool> aTool = XCAFDoc_DocumentTool::ShapeTool(aDoc->Main());
  ASSERT_TRUE(aTool->AutoNaming());

  try
  {
    const XCAFDoc_ShapeTool::AutoNamingScope aScope(aTool, false);
    EXPECT_FALSE(aTool->AutoNaming());
    throw Standard_Failure("test");
  }
  catch (const Standard_Failure&)
  {
  }
  EXPECT_TRUE(aTool->AutoNaming());

  aTool->SetAutoNaming(false);
  {
    const XCAFDoc_ShapeTool::AutoNamingScope anOuter(aTool, false);
    {
      const XCAFDoc_ShapeTool::AutoNamingScope anInner(aTool, true);
      EXPECT_TRUE(aTool->AutoNaming());
    }
    EXPECT_FALSE(aTool->AutoNaming());
  }
  EXPECT_FALSE(aTool->AutoNaming());
}

//==================================================================================================

TEST(XCAFDoc_Test, ShapeTool_AutoNaming_NotPersisted)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
  BinXCAFDrivers::DefineFormat(anApp);
  occ::handle<TDocStd_Document> aDoc;
  anApp->NewDocument("BinXCAF", aDoc);
  ASSERT_FALSE(aDoc.IsNull());
  occ::handle<XCAFDoc_ShapeTool> aTool = XCAFDoc_DocumentTool::ShapeTool(aDoc->Main());
  aTool->SetAutoNaming(false);
  aTool->AddShape(BRepPrimAPI_MakeBox(10., 20., 30.).Shape());

  std::stringstream aStream(std::ios::in | std::ios::out | std::ios::binary);
  ASSERT_EQ(anApp->SaveAs(aDoc, aStream), PCDM_SS_OK);

  occ::handle<TDocStd_Document> aLoaded;
  ASSERT_EQ(anApp->Open(aStream, aLoaded), PCDM_RS_OK);
  ASSERT_FALSE(aLoaded.IsNull());
  occ::handle<XCAFDoc_ShapeTool> aLoadedTool = XCAFDoc_DocumentTool::ShapeTool(aLoaded->Main());
  EXPECT_TRUE(aLoadedTool->AutoNaming());
}

//==================================================================================================

TEST(XCAFDoc_Test, ColorTool_AutoNaming_PerDocument)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
  occ::handle<TDocStd_Document>    aDocA = createDocument(anApp);
  occ::handle<TDocStd_Document>    aDocB = createDocument(anApp);
  ASSERT_FALSE(aDocA.IsNull());
  ASSERT_FALSE(aDocB.IsNull());

  occ::handle<XCAFDoc_ColorTool> aToolA = XCAFDoc_DocumentTool::ColorTool(aDocA->Main());
  occ::handle<XCAFDoc_ColorTool> aToolB = XCAFDoc_DocumentTool::ColorTool(aDocB->Main());
  aToolA->SetAutoNaming(false);

  const TDF_Label aLabelA = aToolA->AddColor(Quantity_Color(Quantity_NOC_RED));
  const TDF_Label aLabelB = aToolB->AddColor(Quantity_Color(Quantity_NOC_RED));
  EXPECT_TRUE(labelName(aLabelA).IsEmpty());
  EXPECT_TRUE(labelName(aLabelB).StartsWith("RED"));
  EXPECT_FALSE(aToolA->AutoNaming());
  EXPECT_TRUE(aToolB->AutoNaming());
}

//==================================================================================================

TEST(XCAFDoc_Test, Editor_Expand_RestoresAutoNaming)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
  occ::handle<TDocStd_Document>    aDocA = createDocument(anApp);
  ASSERT_FALSE(aDocA.IsNull());
  occ::handle<XCAFDoc_ShapeTool> aToolA = XCAFDoc_DocumentTool::ShapeTool(aDocA->Main());
  aToolA->SetAutoNaming(true);

  const TDF_Label aCompLabel = aToolA->AddShape(makeLocatedBoxes(), false);
  ASSERT_FALSE(aCompLabel.IsNull());
  EXPECT_TRUE(XCAFDoc_Editor::Expand(aDocA->Main(), aCompLabel));

  EXPECT_TRUE(aToolA->AutoNaming());
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10., 20., 30.).Shape();
  EXPECT_EQ(labelName(aToolA->AddShape(aBox)), "SOLID");
}

// A top-level label is found even when a sub-shape label holds the same shape
TEST(XCAFDoc_Test, FindShape_TopLevelLabelAmongSubShapeLabels)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application;
  occ::handle<TDocStd_Document>    aDoc;
  anApp->NewDocument("BinXCAF", aDoc);
  occ::handle<XCAFDoc_ShapeTool> aTool = XCAFDoc_DocumentTool::ShapeTool(aDoc->Main());

  const TopoDS_Shape aBox  = BRepPrimAPI_MakeBox(1.0, 2.0, 3.0).Shape();
  const TopoDS_Shape aFace = TopExp_Explorer(aBox, TopAbs_FACE).Current();
  const TDF_Label    aMain = aTool->AddShape(aBox, false);
  const TDF_Label    aSub  = aTool->AddSubShape(aMain, aFace);
  ASSERT_FALSE(aSub.IsNull());

  TDF_Label aFound;
  EXPECT_FALSE(aTool->FindShape(aFace, aFound));
  EXPECT_TRUE(aFound.IsNull());
  EXPECT_TRUE(aTool->Search(aFace, aFound));
  EXPECT_EQ(aFound, aSub);

  const TDF_Label aFirst  = aTool->NewShape();
  const TDF_Label aSecond = aTool->NewShape();
  aTool->SetShape(aSecond, aFace);
  aTool->SetShape(aFirst, aFace);
  EXPECT_TRUE(aTool->FindShape(aFace, aFound));
  EXPECT_TRUE(aFound == aFirst || aFound == aSecond);
  EXPECT_TRUE(aTool->FindShape(aBox, aFound));
  EXPECT_EQ(aFound, aMain);
  anApp->Close(aDoc);
}

// A sub-shape of several parts belongs to the first of them
TEST(XCAFDoc_Test, FindMainShape_FirstPartWithSubShape)
{
  occ::handle<TDocStd_Application> anApp = new TDocStd_Application;
  occ::handle<TDocStd_Document>    aDoc;
  anApp->NewDocument("BinXCAF", aDoc);
  occ::handle<XCAFDoc_ShapeTool> aTool = XCAFDoc_DocumentTool::ShapeTool(aDoc->Main());

  const TopoDS_Shape anOther = BRepPrimAPI_MakeBox(4.0, 5.0, 6.0).Shape();
  const TopoDS_Shape aBox    = BRepPrimAPI_MakeBox(1.0, 2.0, 3.0).Shape();
  const TopoDS_Shape aFace   = TopExp_Explorer(aBox, TopAbs_FACE).Current();
  BRep_Builder       aBuilder;
  TopoDS_Compound    aCompound;
  aBuilder.MakeCompound(aCompound);
  aBuilder.Add(aCompound, aFace);

  aTool->AddShape(anOther, false);
  const TDF_Label aFirst  = aTool->AddShape(aCompound, false);
  const TDF_Label aSecond = aTool->AddShape(aBox, false);
  for (int i = 0; i < 2; ++i)
  {
    EXPECT_EQ(aTool->FindMainShape(aFace), aFirst);
    EXPECT_EQ(aTool->FindMainShape(TopExp_Explorer(aBox, TopAbs_EDGE).Current()), aFirst);
  }
  TopExp_Explorer aFaces(aBox, TopAbs_FACE);
  aFaces.Next();
  EXPECT_EQ(aTool->FindMainShape(aFaces.Current()), aSecond);
  EXPECT_TRUE(aTool->FindMainShape(BRepPrimAPI_MakeBox(1.0, 1.0, 1.0).Shape()).IsNull());
  anApp->Close(aDoc);
}
