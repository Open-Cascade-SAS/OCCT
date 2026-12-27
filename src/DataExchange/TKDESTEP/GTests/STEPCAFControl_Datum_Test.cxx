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

// Copyright (c) 2026 OPEN CASCADE SAS
// SPDX-License-Identifier: LGPL-2.1-only WITH OCCT-exception

#include <gtest/gtest.h>

#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <DESTEP_ConfigurationNode.hxx>
#include <DESTEP_Provider.hxx>
#include <gp_Pln.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <NCollection_Sequence.hxx>
#include <Standard_ArrayStreamBuffer.hxx>
#include <Standard_Handle.hxx>
#include <StepAP214.hxx>
#include <StepAP214_Protocol.hxx>
#include <StepAP242_ItemIdentifiedRepresentationUsage.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <STEPControl_Reader.hxx>
#include <StepData_StepModel.hxx>
#include <StepData_StepWriter.hxx>
#include <StepDimTol_DatumTarget.hxx>
#include <StepRepr_FeatureForDatumTargetRelationship.hxx>
#include <StepRepr_RepresentationItem.hxx>
#include <TCollection_AsciiString.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TDF_Label.hxx>
#include <TDocStd_Document.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Shape.hxx>
#include <Transfer_TransientProcess.hxx>
#include <TransferBRep.hxx>
#include <XCAFDimTolObjects_DatumObject.hxx>
#include <XCAFDimTolObjects_GeomToleranceObject.hxx>
#include <XCAFDoc_Datum.hxx>
#include <XCAFDoc_DimTolTool.hxx>
#include <XCAFDoc_GeomTolerance.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XSControl_TransferReader.hxx>
#include <XSControl_WorkSession.hxx>

#include <cstddef>
#include <istream>
#include <sstream>

namespace
{
//==================================================================================================

IFSelect_ReturnStatus readDatum(STEPCAFControl_Reader& theReader, const char* theUsages)
{
  // Two triangular faces share a diagonal. The tolerance on #13 references datum A.
  TCollection_AsciiString aText(R"STEP(ISO-10303-21;
HEADER;
FILE_DESCRIPTION(('Datum shapes'),'2;1');
FILE_NAME('datum.step','',(''),(''),'','','');
FILE_SCHEMA(('AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF'));
ENDSEC;
DATA;
#1=APPLICATION_CONTEXT('managed model based 3d engineering');
#2=PRODUCT_CONTEXT('',#1,'mechanical');
#3=PRODUCT('part','part','',(#2));
#4=PRODUCT_DEFINITION_FORMATION('','',#3);
#5=PRODUCT_DEFINITION_CONTEXT('part definition',#1,'design');
#6=PRODUCT_DEFINITION('design','',#4,#5);
#7=PRODUCT_DEFINITION_SHAPE('','',#6);
#8=SHAPE_DEFINITION_REPRESENTATION(#7,#9);
#9=MANIFOLD_SURFACE_SHAPE_REPRESENTATION('',(#10),#24);
#10=SHELL_BASED_SURFACE_MODEL('',(#11));
#11=OPEN_SHELL('',(#12,#13));
#12=FACE_SURFACE('',(#14),#22,.T.);
#13=FACE_SURFACE('',(#15),#22,.T.);
#14=FACE_OUTER_BOUND('',#16,.T.);
#15=FACE_OUTER_BOUND('',#17,.T.);
#16=POLY_LOOP('',(#18,#19,#20));
#17=POLY_LOOP('',(#18,#20,#21));
#18=CARTESIAN_POINT('',(0.,0.,0.));
#19=CARTESIAN_POINT('',(10.,0.,0.));
#20=CARTESIAN_POINT('',(10.,10.,0.));
#21=CARTESIAN_POINT('',(0.,10.,0.));
#22=PLANE('',#23);
#23=AXIS2_PLACEMENT_3D('',#18,$,$);
#24=(GEOMETRIC_REPRESENTATION_CONTEXT(3) GLOBAL_UNIT_ASSIGNED_CONTEXT((#25,#26,#27))
REPRESENTATION_CONTEXT('',''));
#25=(LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI.,.METRE.));
#26=(NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.));
#27=(NAMED_UNIT(*) SI_UNIT($,.STERADIAN.) SOLID_ANGLE_UNIT());
#28=DATUM_FEATURE('',$,#7,.T.);
#29=DATUM('',$,#7,.F.,'A');
#30=SHAPE_ASPECT_RELATIONSHIP('',$,#28,#29);
#31=DATUM_REFERENCE_COMPARTMENT('',$,#7,.F.,#29,$);
#32=DATUM_SYSTEM('',$,#7,.F.,(#31));
#33=SHAPE_ASPECT('','',#7,.T.);
#34=GEOMETRIC_ITEM_SPECIFIC_USAGE('','',#33,#9,#13);
#35=LENGTH_MEASURE_WITH_UNIT(LENGTH_MEASURE(0.1),#25);
#36=(GEOMETRIC_TOLERANCE('position','',#35,#33)
GEOMETRIC_TOLERANCE_WITH_DATUM_REFERENCE((#32)) POSITION_TOLERANCE());
)STEP");
  aText += theUsages;
  aText += "\nENDSEC;\nEND-ISO-10303-21;\n";
  Standard_ArrayStreamBuffer aBuffer(aText.ToCString(), static_cast<size_t>(aText.Length()));
  std::istream               aStream(&aBuffer);
  return theReader.ReadStream("datum.step", aStream);
}

//==================================================================================================

void checkDatumFaces(const char* theUsages, const size_t theFaceCount)
{
  STEPCAFControl_Reader aReader;
  ASSERT_EQ(readDatum(aReader, theUsages), IFSelect_RetDone);
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  ASSERT_TRUE(aReader.Transfer(aDocument));

  NCollection_Sequence<TDF_Label> aDatums;
  XCAFDoc_DocumentTool::DimTolTool(aDocument->Main())->GetDatumLabels(aDatums);
  ASSERT_EQ(aDatums.Size(), 1u);
  NCollection_Sequence<TDF_Label> aLabels, aSecondLabels;
  ASSERT_TRUE(XCAFDoc_DimTolTool::GetRefShapeLabel(aDatums.First(), aLabels, aSecondLabels));
  ASSERT_EQ(aLabels.Size(), theFaceCount);
  EXPECT_TRUE(aSecondLabels.IsEmpty());

  const occ::handle<StepData_StepModel> aModel = aReader.Reader().StepModel();
  ASSERT_FALSE(aModel.IsNull());
  ASSERT_GE(aModel->NbEntities(), 13);
  const occ::handle<Transfer_TransientProcess>& aProcess =
    aReader.Reader().WS()->TransferReader()->TransientProcess();
  ASSERT_FALSE(aProcess.IsNull());
  const TopoDS_Shape aFirst  = TransferBRep::ShapeResult(aProcess, aModel->Value(12));
  const TopoDS_Shape aSecond = TransferBRep::ShapeResult(aProcess, aModel->Value(13));
  ASSERT_FALSE(aFirst.IsNull());
  ASSERT_FALSE(aSecond.IsNull());
  ASSERT_FALSE(aFirst.IsSame(aSecond));
  bool hasFirst  = false;
  bool hasSecond = false;
  for (const auto& aLabel : aLabels)
  {
    const TopoDS_Shape aShape = XCAFDoc_ShapeTool::GetShape(aLabel);
    ASSERT_FALSE(aShape.IsNull());
    EXPECT_EQ(aShape.ShapeType(), TopAbs_FACE);
    hasFirst  = hasFirst || aShape.IsSame(aFirst);
    hasSecond = hasSecond || aShape.IsSame(aSecond);
  }
  EXPECT_TRUE(hasFirst);
  EXPECT_EQ(hasSecond, theFaceCount == 2);
}

//==================================================================================================

void checkIdentifiedItems(const occ::handle<StepData_StepModel>& theModel)
{
  ASSERT_FALSE(theModel.IsNull());
  ASSERT_GE(theModel->NbEntities(), 39);
  for (int anIndex = 37; anIndex <= 38; ++anIndex)
  {
    SCOPED_TRACE(anIndex);
    EXPECT_FALSE(theModel->IsErrorEntity(anIndex));
    const occ::handle<StepAP242_ItemIdentifiedRepresentationUsage> aUsage =
      occ::down_cast<StepAP242_ItemIdentifiedRepresentationUsage>(theModel->Value(anIndex));
    ASSERT_FALSE(aUsage.IsNull());
    ASSERT_EQ(aUsage->NbIdentifiedItem(), 2);
    ASSERT_FALSE(aUsage->IdentifiedItemValue(1).IsNull());
    ASSERT_FALSE(aUsage->IdentifiedItemValue(2).IsNull());
    EXPECT_EQ(aUsage->IdentifiedItemValue(1), theModel->Value(anIndex == 37 ? 12 : 13));
    EXPECT_EQ(aUsage->IdentifiedItemValue(2), theModel->Value(anIndex == 37 ? 13 : 12));
  }
  const occ::handle<StepAP242_ItemIdentifiedRepresentationUsage> aSingle =
    occ::down_cast<StepAP242_ItemIdentifiedRepresentationUsage>(theModel->Value(39));
  ASSERT_FALSE(aSingle.IsNull());
  EXPECT_FALSE(theModel->IsErrorEntity(39));
  ASSERT_EQ(aSingle->NbIdentifiedItem(), 1);
  EXPECT_EQ(aSingle->IdentifiedItemValue(1), theModel->Value(12));
}

//==================================================================================================

// Box with area datum target A1 on host face.
void writeAreaTarget(const TopoDS_Shape& theBox,
                     const TopoDS_Shape& theHost,
                     const TopoDS_Shape& theToleranced,
                     const TopoDS_Shape& theArea,
                     std::stringstream&  theStream)
{
  const occ::handle<TDocStd_Document>  aDocument = new TDocStd_Document("BinXCAF");
  const occ::handle<XCAFDoc_ShapeTool> aShapeTool =
    XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
  const occ::handle<XCAFDoc_DimTolTool> aDimTolTool =
    XCAFDoc_DocumentTool::DimTolTool(aDocument->Main());
  const TDF_Label aBoxLabel  = aShapeTool->AddShape(theBox, false);
  const TDF_Label aHostLabel = aShapeTool->AddSubShape(aBoxLabel, theHost);
  const TDF_Label aFaceLabel = aShapeTool->AddSubShape(aBoxLabel, theToleranced);
  ASSERT_FALSE(aHostLabel.IsNull());
  ASSERT_FALSE(aFaceLabel.IsNull());

  const TDF_Label                 aDatumLabel = aDimTolTool->AddDatum();
  NCollection_Sequence<TDF_Label> aHostLabels;
  aHostLabels.Append(aHostLabel);
  aDimTolTool->SetDatum(aHostLabels, aDatumLabel);
  occ::handle<XCAFDoc_Datum> aDatum;
  ASSERT_TRUE(aDatumLabel.FindAttribute(XCAFDoc_Datum::GetID(), aDatum));
  const occ::handle<XCAFDimTolObjects_DatumObject> aDatumObject = aDatum->GetObject();
  aDatumObject->SetName(new TCollection_HAsciiString("A"));
  aDatumObject->SetPosition(1);
  aDatumObject->IsDatumTarget(true);
  aDatumObject->SetDatumTargetType(XCAFDimTolObjects_DatumTargetType_Area);
  aDatumObject->SetDatumTargetNumber(1);
  aDatumObject->SetDatumTarget(theArea);
  aDatum->SetObject(aDatumObject);

  const TDF_Label aToleranceLabel = aDimTolTool->AddGeomTolerance();
  aDimTolTool->SetGeomTolerance(aFaceLabel, aToleranceLabel);
  occ::handle<XCAFDoc_GeomTolerance> aTolerance;
  ASSERT_TRUE(aToleranceLabel.FindAttribute(XCAFDoc_GeomTolerance::GetID(), aTolerance));
  const occ::handle<XCAFDimTolObjects_GeomToleranceObject> aToleranceObject =
    aTolerance->GetObject();
  aToleranceObject->SetType(XCAFDimTolObjects_GeomToleranceType_Parallelism);
  aToleranceObject->SetValue(0.05);
  aTolerance->SetObject(aToleranceObject);
  aDimTolTool->SetDatumToGeomTol(aDatumLabel, aToleranceLabel);

  const occ::handle<DESTEP_ConfigurationNode> aNode = new DESTEP_ConfigurationNode();
  aNode->InternalParameters.WriteSchema = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
  DESTEP_Provider              aProvider(aNode);
  DE_Provider::WriteStreamList aStreams;
  aStreams.Append(DE_Provider::WriteStreamNode("target.step", theStream));
  ASSERT_TRUE(aProvider.Write(aStreams, aDocument));
}

//==================================================================================================

void checkTargetLink(const occ::handle<StepData_StepModel>& theModel)
{
  ASSERT_FALSE(theModel.IsNull());
  int aNbLinks = 0;
  for (int anIndex = 1; anIndex <= theModel->NbEntities(); ++anIndex)
  {
    const occ::handle<StepRepr_FeatureForDatumTargetRelationship> aLink =
      occ::down_cast<StepRepr_FeatureForDatumTargetRelationship>(theModel->Value(anIndex));
    if (aLink.IsNull())
    {
      continue;
    }
    ++aNbLinks;
    const occ::handle<StepDimTol_DatumTarget> aTarget =
      occ::down_cast<StepDimTol_DatumTarget>(aLink->RelatedShapeAspect());
    ASSERT_FALSE(aTarget.IsNull());
    EXPECT_STREQ(aTarget->Description()->ToCString(), "area");
    EXPECT_STREQ(aTarget->TargetId()->ToCString(), "1");
  }
  EXPECT_EQ(aNbLinks, 1);
}

//==================================================================================================

void checkSameBounds(const TopoDS_Shape& theActual, const TopoDS_Shape& theExpected)
{
  ASSERT_FALSE(theActual.IsNull());
  Bnd_Box anActualBox, anExpectedBox;
  BRepBndLib::Add(theActual, anActualBox);
  BRepBndLib::Add(theExpected, anExpectedBox);
  const Bnd_Box::Limits anActual = anActualBox.Get(), anExpected = anExpectedBox.Get();
  EXPECT_NEAR(anActual.Xmin, anExpected.Xmin, 1.e-4);
  EXPECT_NEAR(anActual.Xmax, anExpected.Xmax, 1.e-4);
  EXPECT_NEAR(anActual.Ymin, anExpected.Ymin, 1.e-4);
  EXPECT_NEAR(anActual.Ymax, anExpected.Ymax, 1.e-4);
  EXPECT_NEAR(anActual.Zmin, anExpected.Zmin, 1.e-4);
  EXPECT_NEAR(anActual.Zmax, anExpected.Zmax, 1.e-4);
}
} // namespace

//==================================================================================================

TEST(STEPCAFControl_Datum_Test, AreaDatumTargetRoundTrip)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape();
  TopExp_Explorer    aFaces(aBox, TopAbs_FACE);
  const TopoDS_Shape aHost = aFaces.Current();
  aFaces.Next();
  const TopoDS_Shape aToleranced = aFaces.Current();
  aFaces.Next();
  // Area differs from host face.
  const TopoDS_Shape anArea = aFaces.Current();

  std::stringstream aStream;
  ASSERT_NO_FATAL_FAILURE(writeAreaTarget(aBox, aHost, aToleranced, anArea, aStream));

  STEPCAFControl_Reader aReader;
  ASSERT_EQ(aReader.ReadStream("target.step", aStream), IFSelect_RetDone);
  checkTargetLink(aReader.Reader().StepModel());
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  ASSERT_TRUE(aReader.Transfer(aDocument));

  NCollection_Sequence<TDF_Label> aDatums;
  XCAFDoc_DocumentTool::DimTolTool(aDocument->Main())->GetDatumLabels(aDatums);
  ASSERT_EQ(aDatums.Length(), 1);
  occ::handle<XCAFDoc_Datum> aDatum;
  ASSERT_TRUE(aDatums.First().FindAttribute(XCAFDoc_Datum::GetID(), aDatum));
  const occ::handle<XCAFDimTolObjects_DatumObject> anObject = aDatum->GetObject();
  EXPECT_TRUE(anObject->IsDatumTarget());
  EXPECT_STREQ(anObject->GetName()->ToCString(), "A");
  EXPECT_EQ(anObject->GetDatumTargetNumber(), 1);
  EXPECT_EQ(anObject->GetDatumTargetType(), XCAFDimTolObjects_DatumTargetType_Area);
  checkSameBounds(anObject->GetDatumTarget(), anArea);

  NCollection_Sequence<TDF_Label> aLabels, aSecondLabels;
  ASSERT_TRUE(XCAFDoc_DimTolTool::GetRefShapeLabel(aDatums.First(), aLabels, aSecondLabels));
  ASSERT_EQ(aLabels.Length(), 1);
  checkSameBounds(XCAFDoc_ShapeTool::GetShape(aLabels.First()), aHost);
}

//==================================================================================================

TEST(STEPCAFControl_Datum_Test, AreaDatumTargetWithUnwrittenFace)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape();
  TopExp_Explorer    aFaces(aBox, TopAbs_FACE);
  const TopoDS_Shape aHost = aFaces.Current();
  aFaces.Next();
  const TopoDS_Shape aToleranced = aFaces.Current();
  const TopoDS_Shape anArea      = BRepBuilderAPI_MakeFace(gp_Pln(), 0.0, 1.0, 0.0, 1.0).Shape();

  std::stringstream aStream;
  ASSERT_NO_FATAL_FAILURE(writeAreaTarget(aBox, aHost, aToleranced, anArea, aStream));

  STEPCAFControl_Reader aReader;
  ASSERT_EQ(aReader.ReadStream("target.step", aStream), IFSelect_RetDone);
  checkTargetLink(aReader.Reader().StepModel());
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  ASSERT_TRUE(aReader.Transfer(aDocument));

  // Target without geometry is not restored.
  NCollection_Sequence<TDF_Label> aDatums;
  XCAFDoc_DocumentTool::DimTolTool(aDocument->Main())->GetDatumLabels(aDatums);
  ASSERT_EQ(aDatums.Length(), 1);
  for (const TDF_Label& aLabel : aDatums)
  {
    occ::handle<XCAFDoc_Datum> aDatum;
    ASSERT_TRUE(aLabel.FindAttribute(XCAFDoc_Datum::GetID(), aDatum));
    EXPECT_FALSE(aDatum->GetObject()->IsDatumTarget());
  }
}

//==================================================================================================

TEST(STEPCAFControl_Datum_Test, GeometricUsageOnDatum)
{
  checkDatumFaces("#37=GEOMETRIC_ITEM_SPECIFIC_USAGE('','DATUM',#29,#9,#12);", 1);
}

//==================================================================================================

TEST(STEPCAFControl_Datum_Test, ItemIdentifiedUsageOnFeature)
{
  checkDatumFaces("#37=ITEM_IDENTIFIED_REPRESENTATION_USAGE('',$,#28,#9,"
                  "SET_REPRESENTATION_ITEM((#12,#13)));",
                  2);
}

//==================================================================================================

TEST(STEPCAFControl_Datum_Test, TypedIdentifiedItems_ReadWriteRead_KeepItems)
{
  STEPCAFControl_Reader aReader;
  ASSERT_EQ(readDatum(aReader,
                      "#37=ITEM_IDENTIFIED_REPRESENTATION_USAGE('',$,#28,#9,"
                      "SET_REPRESENTATION_ITEM((#12,#13)));\n"
                      "#38=GEOMETRIC_ITEM_SPECIFIC_USAGE('','',#29,#9,"
                      "LIST_REPRESENTATION_ITEM((#13,#12)));\n"
                      "#39=ITEM_IDENTIFIED_REPRESENTATION_USAGE('',$,#28,#9,"
                      "LIST_REPRESENTATION_ITEM((#12)));"),
            IFSelect_RetDone);
  const occ::handle<StepData_StepModel> aModel = aReader.Reader().StepModel();
  ASSERT_NO_FATAL_FAILURE(checkIdentifiedItems(aModel));

  StepData_StepWriter aWriter(aModel);
  aWriter.SendModel(StepAP214::Protocol());
  std::stringstream aWritten;
  ASSERT_TRUE(aWriter.Print(aWritten));
  STEPCAFControl_Reader aSecondReader;
  ASSERT_EQ(aSecondReader.ReadStream("rewritten.step", aWritten), IFSelect_RetDone);
  checkIdentifiedItems(aSecondReader.Reader().StepModel());
}

//==================================================================================================

TEST(STEPCAFControl_Datum_Test, UnknownIdentifiedItemAlternative)
{
  STEPCAFControl_Reader aReader;
  ASSERT_EQ(readDatum(aReader, "#37=ITEM_IDENTIFIED_REPRESENTATION_USAGE('',$,#28,#9,FOO(#12));"),
            IFSelect_RetDone);
  const occ::handle<StepData_StepModel> aModel = aReader.Reader().StepModel();
  ASSERT_FALSE(aModel.IsNull());
  ASSERT_GE(aModel->NbEntities(), 37);
  EXPECT_TRUE(aModel->IsErrorEntity(37));
}

//==================================================================================================

TEST(STEPCAFControl_Datum_Test, GeometricUsageOnFeature)
{
  checkDatumFaces("#37=GEOMETRIC_ITEM_SPECIFIC_USAGE('','',#28,#9,#12);", 1);
}

//==================================================================================================

TEST(STEPCAFControl_Datum_Test, OverlappingFeatureAndDatumUsages)
{
  checkDatumFaces("#37=GEOMETRIC_ITEM_SPECIFIC_USAGE('','',#28,#9,#12);\n"
                  "#38=GEOMETRIC_ITEM_SPECIFIC_USAGE('','DATUM',#29,#9,"
                  "LIST_REPRESENTATION_ITEM((#12,#13)));",
                  2);
}
