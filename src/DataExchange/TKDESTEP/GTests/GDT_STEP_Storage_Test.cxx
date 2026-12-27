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

#include <DESTEP_ConfigurationNode.hxx>
#include <DESTEP_Provider.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_HArray1.hxx>
#include <Resource_FormatType.hxx>
#include <Resource_Unicode.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <STEPCAFControl_GDTProperty.hxx>
#include <StepVisual_TessellatedGeometricSet.hxx>
#include <StepVisual_TessellatedCurveSet.hxx>
#include <gp_Circ.hxx>
#include <STEPCAFControl_Writer.hxx>
#include <STEPConstruct.hxx>
#include <StepData_StepModel.hxx>
#include <StepRepr_RepresentationItem.hxx>
#include <StepVisual_AnnotationCurveOccurrence.hxx>
#include <StepVisual_DraughtingCallout.hxx>
#include <StepVisual_DraughtingCalloutElement.hxx>
#include <StepVisual_TessellatedAnnotationOccurrence.hxx>
#include <Transfer_FinderProcess.hxx>
#include <XSControl_TransferWriter.hxx>
#include <XSControl_WorkSession.hxx>

#include <BRep_Builder.hxx>
#include <BRepBndLib.hxx>
#include <BRep_Tool.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <Bnd_Box.hxx>
#include <DE_Provider.hxx>
#include <NCollection_Sequence.hxx>
#include <Poly_Triangle.hxx>
#include <Poly_Triangulation.hxx>
#include <Precision.hxx>
#include <TDataStd_Name.hxx>
#include <TDF_ChildIterator.hxx>
#include <TDocStd_Application.hxx>
#include <TDocStd_Document.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TCollection_ExtendedString.hxx>
#include <XCAFDimTolObjects_DatumObject.hxx>
#include <XCAFDimTolObjects_DatumSingleModif.hxx>
#include <XCAFDimTolObjects_DimensionObject.hxx>
#include <XCAFDimTolObjects_DimensionType.hxx>
#include <XCAFDimTolObjects_GeomToleranceObject.hxx>
#include <XCAFDimTolObjects_GeomToleranceType.hxx>
#include <XCAFDimTolObjects_GeomToleranceTypeValue.hxx>
#include <XCAFDoc_Datum.hxx>
#include <XCAFDoc_Dimension.hxx>
#include <XCAFDoc_DimTolTool.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_GeomTolerance.hxx>
#include <XCAFDoc_MaterialTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Lin.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>

#include <sstream>
#include <regex>
#include <StepAP242_GeometricItemSpecificUsage.hxx>
#include <StepRepr_ConstructiveGeometryRepresentation.hxx>
#include <StepRepr_ConstructiveGeometryRepresentationRelationship.hxx>
#include <StepShape_GeometricCurveSet.hxx>
#include <StepGeom_Polyline.hxx>
#include <StepGeom_CartesianPoint.hxx>
#include <string>

#include <StepDimTol_DatumSystem.hxx>
#include <StepGeom_Axis2Placement3d.hxx>
#include <StepRepr_Representation.hxx>
#include <StepShape_DimensionalSize.hxx>
#include <UnitsMethods_LengthUnit.hxx>
#include <StepRepr_ShapeAspect.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <gp_Pln.hxx>
#include <gtest/gtest.h>
#include <StepVisual_CharacterizedObjAndRepresentationAndDraughtingModel.hxx>
#include <STEPControl_ActorRead.hxx>
#include <Transfer_TransientProcess.hxx>
#include <StepData_Factors.hxx>

namespace
{
//==================================================================================================

static occ::handle<TDocStd_Document> NewDocument(
  const occ::handle<TDocStd_Application>& theApplication)
{
  occ::handle<TDocStd_Document> aDocument;
  theApplication->NewDocument("BinXCAF", aDocument);
  EXPECT_FALSE(aDocument.IsNull());
  return aDocument;
}

//==================================================================================================

static TDF_Label AddBoxAndDimension(const occ::handle<TDocStd_Document>& theDocument)
{
  occ::handle<XCAFDoc_ShapeTool> aShapeTool = XCAFDoc_DocumentTool::ShapeTool(theDocument->Main());
  const TDF_Label aShapeLabel = aShapeTool->AddShape(BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape());
  occ::handle<XCAFDoc_DimTolTool> aDimTolTool =
    XCAFDoc_DocumentTool::DimTolTool(theDocument->Main());
  const TDF_Label aDimensionLabel = aDimTolTool->AddDimension();
  aDimTolTool->SetDimension(aShapeLabel, aDimensionLabel);
  return aDimensionLabel;
}

//==================================================================================================

static occ::handle<XCAFDimTolObjects_DimensionObject> DimensionObject(
  const TDF_Label& theDimensionLabel)
{
  occ::handle<XCAFDoc_Dimension> aDimension;
  if (!theDimensionLabel.FindAttribute(XCAFDoc_Dimension::GetID(), aDimension))
  {
    return nullptr;
  }
  return aDimension->GetObject();
}

//==================================================================================================

static occ::handle<XCAFDimTolObjects_DimensionObject> RestoreDimension(
  const occ::handle<TDocStd_Document>& theDocument)
{
  occ::handle<XCAFDoc_DimTolTool> aDimTolTool =
    XCAFDoc_DocumentTool::DimTolTool(theDocument->Main());
  NCollection_Sequence<TDF_Label> aDimensionLabels;
  aDimTolTool->GetDimensionLabels(aDimensionLabels);
  if (aDimensionLabels.IsEmpty())
  {
    return nullptr;
  }
  return DimensionObject(aDimensionLabels.First());
}

//==================================================================================================

static occ::handle<TDocStd_Document> RoundTrip(const occ::handle<TDocStd_Document>& theDocument,
                                               const bool theWriteNonmanifold = false)
{
  occ::handle<DESTEP_ConfigurationNode> aNode = new DESTEP_ConfigurationNode();
  aNode->InternalParameters.WriteSchema       = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
  aNode->InternalParameters.WriteNonmanifold  = theWriteNonmanifold;
  DESTEP_Provider aProvider(aNode);

  std::stringstream            aStream;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("gdt.step", aStream));
  if (!aProvider.Write(aWriteStreams, theDocument))
  {
    ADD_FAILURE() << "DESTEP_Provider failed to write the GD&T stream";
    return nullptr;
  }

  EXPECT_FALSE(aStream.str().empty());
  aStream.seekg(0);
  DE_Provider::ReadStreamList aReadStreams;
  aReadStreams.Append(DE_Provider::ReadStreamNode("gdt.step", aStream));

  occ::handle<TDocStd_Application> anApplication = new TDocStd_Application();
  occ::handle<TDocStd_Document>    aRestored     = NewDocument(anApplication);
  if (!aProvider.Read(aReadStreams, aRestored))
  {
    ADD_FAILURE() << "DESTEP_Provider failed to read the GD&T stream";
    return nullptr;
  }
  return aRestored;
}

//==================================================================================================

static bool WriteStepStream(const occ::handle<TDocStd_Document>& theDocument,
                            std::stringstream&                   theStream)
{
  occ::handle<DESTEP_ConfigurationNode> aNode = new DESTEP_ConfigurationNode();
  aNode->InternalParameters.WriteSchema       = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
  DESTEP_Provider              aProvider(aNode);
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("draw_step.stream", theStream));
  return aProvider.Write(aWriteStreams, theDocument);
}

} // namespace

//==================================================================================================

// gdt/dimensions/A7a: signed plus-minus tolerances remain present after STEP import.
TEST(GDT_STEP_Storage_Test, A7a_DimensionSignedPlusMinusTolerance)
{
  const auto checkTolerance = [](const double theLower, const double theUpper) {
    occ::handle<TDocStd_Application> anApplication   = new TDocStd_Application();
    occ::handle<TDocStd_Document>    aDocument       = NewDocument(anApplication);
    const TDF_Label                  aDimensionLabel = AddBoxAndDimension(aDocument);
    occ::handle<XCAFDoc_Dimension>   aDimension;
    ASSERT_TRUE(aDimensionLabel.FindAttribute(XCAFDoc_Dimension::GetID(), aDimension));
    occ::handle<XCAFDimTolObjects_DimensionObject> anObject = aDimension->GetObject();
    anObject->SetType(XCAFDimTolObjects_DimensionType_Size_Diameter);
    anObject->SetValue(10.0);
    ASSERT_TRUE(anObject->SetLowerTolValue(theLower));
    ASSERT_TRUE(anObject->SetUpperTolValue(theUpper));
    aDimension->SetObject(anObject);

    const occ::handle<TDocStd_Document> aRestored = RoundTrip(aDocument);
    ASSERT_FALSE(aRestored.IsNull());
    const occ::handle<XCAFDimTolObjects_DimensionObject> aRestoredObject =
      RestoreDimension(aRestored);
    ASSERT_FALSE(aRestoredObject.IsNull());
    ASSERT_TRUE(aRestoredObject->IsDimWithPlusMinusTolerance());
    EXPECT_DOUBLE_EQ(10.0, aRestoredObject->GetValue());
    EXPECT_DOUBLE_EQ(theLower, aRestoredObject->GetLowerTolValue());
    EXPECT_DOUBLE_EQ(theUpper, aRestoredObject->GetUpperTolValue());
  };

  checkTolerance(0.125, 0.25);
  checkTolerance(-0.125, 0.25);
  checkTolerance(0.125, -0.05);
}

//==================================================================================================

TEST(GDT_STEP_Storage_Test, A8b_TessellatedPresentationSkipsRepeatedTriangleIndices)
{
  occ::handle<TDocStd_Application> anApplication = new TDocStd_Application();
  occ::handle<TDocStd_Document>    aDocument     = NewDocument(anApplication);
  ASSERT_FALSE(aDocument.IsNull());
  const TDF_Label                aDimensionLabel = AddBoxAndDimension(aDocument);
  occ::handle<XCAFDoc_Dimension> aDimension;
  ASSERT_TRUE(aDimensionLabel.FindAttribute(XCAFDoc_Dimension::GetID(), aDimension));
  occ::handle<XCAFDimTolObjects_DimensionObject> anObject = aDimension->GetObject();
  anObject->SetType(XCAFDimTolObjects_DimensionType_Size_CurveLength);
  anObject->SetValue(10.0);

  NCollection_Array1<gp_Pnt> aNodes(1, 4);
  aNodes.SetValue(1, gp_Pnt(0.0, 0.0, 0.0));
  aNodes.SetValue(2, gp_Pnt(1.0, 0.0, 0.0));
  aNodes.SetValue(3, gp_Pnt(0.0, 1.0, 0.0));
  aNodes.SetValue(4, gp_Pnt(1.0, 1.0, 0.0));
  NCollection_Array1<Poly_Triangle> aTriangles(1, 2);
  aTriangles.SetValue(1, Poly_Triangle(1, 2, 3));
  aTriangles.SetValue(2, Poly_Triangle(3, 4, 4));
  BRep_Builder aBuilder;
  TopoDS_Face  aPresentation;
  aBuilder.MakeFace(aPresentation);
  aBuilder.UpdateFace(aPresentation, new Poly_Triangulation(aNodes, aTriangles));
  anObject->SetPresentation(aPresentation, new TCollection_HAsciiString("triangles"));
  aDimension->SetObject(anObject);

  const occ::handle<TDocStd_Document> aRestored = RoundTrip(aDocument);
  ASSERT_FALSE(aRestored.IsNull());
  const occ::handle<XCAFDimTolObjects_DimensionObject> aRestoredObject =
    RestoreDimension(aRestored);
  ASSERT_FALSE(aRestoredObject.IsNull());
  const TopoDS_Shape aRestoredPresentation = aRestoredObject->GetPresentation();
  ASSERT_FALSE(aRestoredPresentation.IsNull());
  TopExp_Explorer aFaceExplorer(aRestoredPresentation, TopAbs_FACE);
  ASSERT_TRUE(aFaceExplorer.More());
  const TopoDS_Face                     aRestoredFace = TopoDS::Face(aFaceExplorer.Current());
  TopLoc_Location                       aRestoredLocation;
  const occ::handle<Poly_Triangulation> aRestoredMesh =
    BRep_Tool::Triangulation(aRestoredFace, aRestoredLocation);
  ASSERT_FALSE(aRestoredMesh.IsNull());
  EXPECT_EQ(1, aRestoredMesh->NbTriangles());
  int aN1 = 0, aN2 = 0, aN3 = 0;
  aRestoredMesh->Triangle(1).Get(aN1, aN2, aN3);
  EXPECT_EQ(1, aN1);
  EXPECT_EQ(3, aN2);
  EXPECT_EQ(2, aN3);
}

//==================================================================================================

TEST(GDT_STEP_Storage_Test, CurvedPresentationSamplesGeometryInsteadOfSplinePoles)
{
  const gp_Pnt aCenter(30.0, 40.0, 50.0);
  const double aRadius     = 12.0;
  const double aDeflection = 0.005;
  const auto   anEdge =
    BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp::Origin(), gp::DZ()), aRadius), 0.2, 2.8).Edge();
  gp_Trsf aLocation;
  aLocation.SetTranslation(gp_Vec(gp::Origin(), aCenter));
  const auto aSet =
    STEPCAFControl_GDTProperty::GetTessellation(anEdge.Moved(TopLoc_Location(aLocation)),
                                                25.4,
                                                aDeflection);
  ASSERT_FALSE(aSet.IsNull());
  ASSERT_EQ(1, aSet->Items()->Length());
  const auto aCurves = occ::down_cast<StepVisual_TessellatedCurveSet>(aSet->Items()->First());
  ASSERT_FALSE(aCurves.IsNull());
  const auto aPoints = aCurves->CoordList()->Points();
  ASSERT_GT(aPoints->Length(), 3);
  for (int anIndex = aPoints->Lower(); anIndex <= aPoints->Upper(); ++anIndex)
  {
    const gp_Pnt aPoint(aPoints->Value(anIndex) * 25.4);
    EXPECT_NEAR(aRadius, aPoint.Distance(aCenter), 1.e-8);
    EXPECT_NEAR(50.0, aPoint.Z(), 1.e-8);
    if (anIndex > aPoints->Lower())
    {
      const gp_Pnt aMidpoint((aPoints->Value(anIndex - 1) + aPoints->Value(anIndex)) * 12.7);
      EXPECT_LE(aRadius - aMidpoint.Distance(aCenter), aDeflection * 1.001);
    }
  }
  EXPECT_NEAR(
    0.0,
    gp_Pnt(aPoints->First() * 25.4)
      .Distance(gp_Pnt(30.0 + aRadius * std::cos(0.2), 40.0 + aRadius * std::sin(0.2), 50.0)),
    1.e-8);
  EXPECT_NEAR(
    0.0,
    gp_Pnt(aPoints->Last() * 25.4)
      .Distance(gp_Pnt(30.0 + aRadius * std::cos(2.8), 40.0 + aRadius * std::sin(2.8), 50.0)),
    1.e-8);
}

//==================================================================================================

TEST(GDT_STEP_Storage_Test, QualifiedMeasurePreservesDecimalFormatAndType)
{
  occ::handle<TDocStd_Application> anApplication = new TDocStd_Application();
  const auto                       aDocument     = NewDocument(anApplication);
  const auto                       aLabel        = AddBoxAndDimension(aDocument);
  occ::handle<XCAFDoc_Dimension>   aDimension;
  ASSERT_TRUE(aLabel.FindAttribute(XCAFDoc_Dimension::GetID(), aDimension));
  const auto aValue = aDimension->GetObject();
  aValue->SetType(XCAFDimTolObjects_DimensionType_Size_CurveLength);
  aValue->SetValue(12.000000000048);
  aValue->SetNbOfDecimalPlaces(12, 11);
  aValue->SetQualifier(XCAFDimTolObjects_DimensionQualifier_Max);
  aDimension->SetObject(aValue);
  DESTEP_Parameters aParameters;
  aParameters.WriteSchema = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
  STEPCAFControl_Writer aWriter;
  ASSERT_TRUE(aWriter.Transfer(aDocument, aParameters));
  std::stringstream aStream;
  ASSERT_EQ(IFSelect_RetDone, aWriter.WriteStream(aStream));
  STEPCAFControl_Reader aReader;
  ASSERT_EQ(IFSelect_RetDone, aReader.ReadStream("qualified-measure.step", aStream));
  const auto aRestored = NewDocument(anApplication);
  ASSERT_TRUE(aReader.Transfer(aRestored));
  NCollection_Sequence<TDF_Label> aLabels;
  XCAFDoc_DocumentTool::DimTolTool(aRestored->Main())->GetDimensionLabels(aLabels);
  ASSERT_EQ(1, aLabels.Length());
  const auto aReadValue = DimensionObject(aLabels.First());
  ASSERT_FALSE(aReadValue.IsNull());
  int aLeft = 0, aRight = 0;
  aReadValue->GetNbOfDecimalPlaces(aLeft, aRight);
  EXPECT_EQ(12, aLeft);
  EXPECT_EQ(11, aRight);
  EXPECT_EQ(XCAFDimTolObjects_DimensionQualifier_Max, aReadValue->GetQualifier());
  EXPECT_NEAR(12.000000000048, aReadValue->GetValue(), 1.e-13);
}

//==================================================================================================

TEST(GDT_STEP_Storage_Test, MeasuringDirectionSurvivesNamedLinearTypeAndStepRoundTrip)
{
  occ::handle<TDocStd_Application> anApplication = new TDocStd_Application();
  const auto                       aDocument     = NewDocument(anApplication);
  const auto                       aShapeTool = XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
  const auto aFirst = aShapeTool->AddShape(BRepPrimAPI_MakeBox(10, 10, 10).Shape());
  const auto aSecond =
    aShapeTool->AddShape(BRepPrimAPI_MakeBox(gp_Pnt(20, 5, 0), 10, 10, 10).Shape());
  const auto aTool  = XCAFDoc_DocumentTool::DimTolTool(aDocument->Main());
  const auto aLabel = aTool->AddDimension();
  aTool->SetDimension(aFirst, aSecond, aLabel);
  occ::handle<XCAFDoc_Dimension> aDimension;
  ASSERT_TRUE(aLabel.FindAttribute(XCAFDoc_Dimension::GetID(), aDimension));
  auto   aValue     = aDimension->GetObject();
  gp_Dir aDirection = gp::DY();
  EXPECT_FALSE(aValue->GetDirection(aDirection));
  EXPECT_TRUE(aDirection.IsEqual(gp::DY(), Precision::Angular()));
  aValue->SetType(XCAFDimTolObjects_DimensionType_Location_LinearDistance);
  aValue->SetValue(20);
  const gp_Dir anExpected(1, 2, 3);
  aValue->SetDirection(anExpected);
  const occ::handle<XCAFDimTolObjects_DimensionObject> aCopy =
    new XCAFDimTolObjects_DimensionObject(aValue);
  ASSERT_TRUE(aCopy->GetDirection(aDirection));
  EXPECT_TRUE(aDirection.IsEqual(anExpected, 1.e-12));
  aDimension->SetObject(aValue);
  ASSERT_TRUE(aDimension->GetObject()->GetDirection(aDirection));
  EXPECT_TRUE(aDirection.IsEqual(anExpected, 1.e-12));
  std::stringstream aStream;
  ASSERT_TRUE(WriteStepStream(aDocument, aStream));
  const std::string aSource = std::regex_replace(aStream.str(), std::regex("[\\r\\n]"), "");
  std::smatch       anOrientation, aRepresentation;
  ASSERT_TRUE(
    std::regex_search(aSource,
                      anOrientation,
                      std::regex("(#[0-9]+)\\s*=\\s*AXIS2_PLACEMENT_3D\\('orientation',[^;]+;")));
  ASSERT_TRUE(std::regex_search(
    aSource,
    aRepresentation,
    std::regex("SHAPE_DIMENSION_REPRESENTATION\\('[^']*',\\(([^)]*)\\),(#[0-9]+)\\)")));
  {
    // Second placement after orientation.
    std::string anInput   = aSource;
    const auto  aPosition = anInput.find(anOrientation[1].str(), aRepresentation.position());
    ASSERT_NE(std::string::npos, aPosition);
    anInput.insert(aPosition + anOrientation[1].length(), ",#999993");
    anInput.insert(anInput.rfind("ENDSEC;"),
                   "#999993=AXIS2_PLACEMENT_3D('unrelated',#999994,$,$);\n"
                   "#999994=CARTESIAN_POINT('',(0.,0.,0.));\n");
    STEPCAFControl_Reader aReader;
    std::stringstream     aReadStream(anInput);
    ASSERT_EQ(IFSelect_RetDone, aReader.ReadStream("oriented.step", aReadStream));
    const auto aRestored = NewDocument(anApplication);
    ASSERT_TRUE(aReader.Transfer(aRestored));
    const auto aReadValue = RestoreDimension(aRestored);
    ASSERT_FALSE(aReadValue.IsNull());
    EXPECT_EQ(XCAFDimTolObjects_DimensionType_Location_LinearDistance, aReadValue->GetType());
    ASSERT_TRUE(aReadValue->GetDirection(aDirection));
    EXPECT_TRUE(aDirection.IsEqual(anExpected, 1.e-12));
  }
}

//==================================================================================================

TEST(GDT_STEP_Storage_Test, UnequalDisplacementRoundTrip)
{
  occ::handle<TDocStd_Application> anApplication = new TDocStd_Application();
  occ::handle<TDocStd_Document>    aDocument     = NewDocument(anApplication);
  ASSERT_FALSE(aDocument.IsNull());
  XCAFDoc_DocumentTool::SetLengthUnit(aDocument, 0.001);

  occ::handle<XCAFDoc_ShapeTool> aShapeTool = XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
  const TDF_Label aShapeLabel = aShapeTool->AddShape(BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape());
  ASSERT_FALSE(aShapeLabel.IsNull());
  occ::handle<XCAFDoc_DimTolTool> aDimTolTool = XCAFDoc_DocumentTool::DimTolTool(aDocument->Main());
  const TDF_Label                 aToleranceLabel = aDimTolTool->AddGeomTolerance();
  aDimTolTool->SetGeomTolerance(aShapeLabel, aToleranceLabel);
  const TDF_Label                 aDatumLabel = aDimTolTool->AddDatum();
  NCollection_Sequence<TDF_Label> aShapeLabels;
  aShapeLabels.Append(aShapeLabel);
  aDimTolTool->SetDatum(aShapeLabels, aDatumLabel);

  occ::handle<XCAFDoc_Datum> aDatum;
  ASSERT_TRUE(aDatumLabel.FindAttribute(XCAFDoc_Datum::GetID(), aDatum));
  occ::handle<XCAFDimTolObjects_DatumObject> aDatumObject = aDatum->GetObject();
  aDatumObject->SetName(new TCollection_HAsciiString("A"));
  aDatumObject->SetPosition(1);
  aDatumObject->AddModifier(XCAFDimTolObjects_DatumSingleModif_DistanceVariable);
  aDatum->SetObject(aDatumObject);
  aDimTolTool->SetDatumToGeomTol(aDatumLabel, aToleranceLabel);

  occ::handle<XCAFDoc_GeomTolerance> aTolerance;
  ASSERT_TRUE(aToleranceLabel.FindAttribute(XCAFDoc_GeomTolerance::GetID(), aTolerance));
  occ::handle<XCAFDimTolObjects_GeomToleranceObject> aToleranceObject = aTolerance->GetObject();
  aToleranceObject->SetValue(0.5);
  aToleranceObject->SetType(XCAFDimTolObjects_GeomToleranceType_ProfileOfSurface);
  aToleranceObject->SetTypeOfValue(XCAFDimTolObjects_GeomToleranceTypeValue_Diameter);
  aToleranceObject->SetUnequalDisplacement(0.125);
  aToleranceObject->SetSemanticName(new TCollection_HAsciiString("Profile tolerance"));
  aToleranceObject->SetDescription(new TCollection_HAsciiString("Inspect machined surface"));
  aTolerance->SetObject(aToleranceObject);

  std::stringstream aStream;
  DESTEP_Parameters aParameters;
  aParameters.WriteSchema = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
  aParameters.WriteUnit   = UnitsMethods_LengthUnit_Inch;
  STEPCAFControl_Writer aWriter;
  ASSERT_TRUE(aWriter.Transfer(aDocument, aParameters));
  ASSERT_EQ(IFSelect_RetDone, aWriter.WriteStream(aStream));
  EXPECT_NE(std::string::npos, aStream.str().find("UNEQUALLY_DISPOSED_GEOMETRIC_TOLERANCE"));
  STEPCAFControl_Reader aReader;
  ASSERT_EQ(IFSelect_RetDone, aReader.ReadStream("unequal.step", aStream));
  const auto aRestored = NewDocument(anApplication);
  ASSERT_TRUE(aReader.Transfer(aRestored));
  NCollection_Sequence<TDF_Label> aLabels;
  XCAFDoc_DocumentTool::DimTolTool(aRestored->Main())->GetGeomToleranceLabels(aLabels);
  ASSERT_EQ(1, aLabels.Length());
  ASSERT_TRUE(aLabels.First().FindAttribute(XCAFDoc_GeomTolerance::GetID(), aTolerance));
  const auto aResult = aTolerance->GetObject();
  EXPECT_EQ(XCAFDimTolObjects_GeomToleranceType_ProfileOfSurface, aResult->GetType());
  ASSERT_TRUE(aResult->GetUnequalDisplacement());
  EXPECT_NEAR(0.125, *aResult->GetUnequalDisplacement(), 1.e-9);
  ASSERT_FALSE(aResult->GetDescription().IsNull());
  EXPECT_TRUE(aResult->GetDescription()->String().IsEqual("Inspect machined surface"));
  ASSERT_FALSE(aResult->GetSemanticName().IsNull());
  EXPECT_TRUE(aResult->GetSemanticName()->String().IsEqual("Profile tolerance"));
  EXPECT_NEAR(0.5, aResult->GetValue(), 1.e-9);
}

//==================================================================================================

TEST(GDT_STEP_Storage_Test, ToleranceDefaultsAndOptionalValues)
{
  XCAFDimTolObjects_DimensionObject aDimension;
  EXPECT_EQ(XCAFDimTolObjects_DimensionType_Location_None, aDimension.GetType());
  EXPECT_EQ(XCAFDimTolObjects_DimensionQualifier_None, aDimension.GetQualifier());
  int aLeft = -1, aRight = -1;
  aDimension.GetNbOfDecimalPlaces(aLeft, aRight);
  EXPECT_EQ(0, aLeft);
  EXPECT_EQ(0, aRight);
  XCAFDimTolObjects_DatumObject aDatum;
  EXPECT_EQ(0, aDatum.GetPosition());
  EXPECT_EQ(0, aDatum.GetDatumTargetNumber());
  EXPECT_DOUBLE_EQ(0.0, aDatum.GetDatumTargetLength());
  EXPECT_DOUBLE_EQ(0.0, aDatum.GetDatumTargetWidth());

  occ::handle<XCAFDimTolObjects_GeomToleranceObject> aValue =
    new XCAFDimTolObjects_GeomToleranceObject();
  EXPECT_EQ(XCAFDimTolObjects_GeomToleranceType_None, aValue->GetType());
  EXPECT_EQ(XCAFDimTolObjects_GeomToleranceTypeValue_None, aValue->GetTypeOfValue());
  EXPECT_EQ(XCAFDimTolObjects_GeomToleranceMatReqModif_None,
            aValue->GetMaterialRequirementModifier());
  EXPECT_EQ(XCAFDimTolObjects_GeomToleranceZoneModif_None, aValue->GetZoneModifier());
  EXPECT_DOUBLE_EQ(0.0, aValue->GetValue());
  EXPECT_DOUBLE_EQ(0.0, aValue->GetMaxValueModifier());
  EXPECT_DOUBLE_EQ(0.0, aValue->GetValueOfZoneModifier());
  EXPECT_FALSE(aValue->GetUnequalDisplacement());
  occ::handle<TDocStd_Application> anApplication = new TDocStd_Application();
  const auto                       aDocument     = NewDocument(anApplication);
  const auto aLabel      = XCAFDoc_DocumentTool::DimTolTool(aDocument->Main())->AddGeomTolerance();
  const auto anAttribute = XCAFDoc_GeomTolerance::Set(aLabel);
  aValue->SetZoneModifier(XCAFDimTolObjects_GeomToleranceZoneModif_Runout);
  aValue->SetValueOfZoneModifier(-30.0);
  aValue->SetUnequalDisplacement(0.0);
  anAttribute->SetObject(aValue);
  EXPECT_DOUBLE_EQ(-30.0, anAttribute->GetObject()->GetValueOfZoneModifier());
  ASSERT_TRUE(anAttribute->GetObject()->GetUnequalDisplacement());
  EXPECT_DOUBLE_EQ(0.0, *anAttribute->GetObject()->GetUnequalDisplacement());
  occ::handle<XCAFDimTolObjects_GeomToleranceObject> aCopiedValue =
    new XCAFDimTolObjects_GeomToleranceObject(anAttribute->GetObject());
  ASSERT_TRUE(aCopiedValue->GetUnequalDisplacement());
  aCopiedValue->SetUnequalDisplacement(std::nullopt);
  anAttribute->SetObject(aCopiedValue);
  EXPECT_FALSE(anAttribute->GetObject()->GetUnequalDisplacement());
}

//==================================================================================================

TEST(GDT_STEP_Storage_Test, DatumSystemAxis_OutputUnit_KeepsPlacement)
{
  const gp_Ax2 anExpectedAxis(gp_Pnt(25.4, 50.8, 76.2), gp_Dir(0., 1., 0.), gp_Dir(0., 0., 1.));
  for (const UnitsMethods_LengthUnit anOutputUnit :
       {UnitsMethods_LengthUnit_Millimeter, UnitsMethods_LengthUnit_Inch})
  {
    SCOPED_TRACE(int(anOutputUnit));
    const occ::handle<TDocStd_Application> anApplication = new TDocStd_Application();
    const occ::handle<TDocStd_Document>    aDocument     = NewDocument(anApplication);
    XCAFDoc_DocumentTool::SetLengthUnit(aDocument, .001);
    const TDF_Label                aDimensionLabel = AddBoxAndDimension(aDocument);
    occ::handle<XCAFDoc_Dimension> aDimension;
    ASSERT_TRUE(aDimensionLabel.FindAttribute(XCAFDoc_Dimension::GetID(), aDimension));
    const occ::handle<XCAFDimTolObjects_DimensionObject> aDimensionObject = aDimension->GetObject();
    aDimensionObject->SetType(XCAFDimTolObjects_DimensionType_Size_CurveLength);
    aDimensionObject->SetValue(10.);
    aDimension->SetObject(aDimensionObject);
    const occ::handle<XCAFDoc_ShapeTool> aShapeTool =
      XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
    NCollection_Sequence<TDF_Label> aShapes;
    aShapeTool->GetFreeShapes(aShapes);
    ASSERT_EQ(aShapes.Size(), 1u);
    const occ::handle<XCAFDoc_DimTolTool> aDimTolTool =
      XCAFDoc_DocumentTool::DimTolTool(aDocument->Main());
    const TDF_Label aToleranceLabel = aDimTolTool->AddGeomTolerance();
    aDimTolTool->SetGeomTolerance(aShapes.First(), aToleranceLabel);
    const TDF_Label                 aDatumLabel = aDimTolTool->AddDatum();
    NCollection_Sequence<TDF_Label> aDatumShapes;
    aDatumShapes.Append(aShapes.First());
    aDimTolTool->SetDatum(aDatumShapes, aDatumLabel);
    occ::handle<XCAFDoc_Datum> aDatum;
    ASSERT_TRUE(aDatumLabel.FindAttribute(XCAFDoc_Datum::GetID(), aDatum));
    const occ::handle<XCAFDimTolObjects_DatumObject> aDatumObject = aDatum->GetObject();
    aDatumObject->SetName(new TCollection_HAsciiString("A"));
    aDatumObject->SetPosition(1);
    aDatum->SetObject(aDatumObject);
    aDimTolTool->SetDatumToGeomTol(aDatumLabel, aToleranceLabel);
    occ::handle<XCAFDoc_GeomTolerance> aTolerance;
    ASSERT_TRUE(aToleranceLabel.FindAttribute(XCAFDoc_GeomTolerance::GetID(), aTolerance));
    const occ::handle<XCAFDimTolObjects_GeomToleranceObject> aToleranceObject =
      aTolerance->GetObject();
    aToleranceObject->SetType(XCAFDimTolObjects_GeomToleranceType_Position);
    aToleranceObject->SetValue(.5);
    aToleranceObject->SetAxis(anExpectedAxis);
    aTolerance->SetObject(aToleranceObject);
    DESTEP_Parameters aParameters;
    aParameters.WriteSchema = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
    aParameters.WriteUnit   = anOutputUnit;
    STEPCAFControl_Writer aWriter;
    ASSERT_TRUE(aWriter.Transfer(aDocument, aParameters));
    std::stringstream aStream;
    ASSERT_EQ(aWriter.WriteStream(aStream), IFSelect_RetDone);
    STEPCAFControl_Reader aReader;
    ASSERT_EQ(aReader.ReadStream("datum-frame.step", aStream), IFSelect_RetDone);
    const occ::handle<TDocStd_Document> aRestored = NewDocument(anApplication);
    ASSERT_TRUE(aReader.Transfer(aRestored));
    NCollection_Sequence<TDF_Label> aTolerances;
    XCAFDoc_DocumentTool::DimTolTool(aRestored->Main())->GetGeomToleranceLabels(aTolerances);
    ASSERT_EQ(aTolerances.Length(), 1);
    occ::handle<XCAFDoc_GeomTolerance> aRestoredTolerance;
    ASSERT_TRUE(
      aTolerances.First().FindAttribute(XCAFDoc_GeomTolerance::GetID(), aRestoredTolerance));
    const occ::handle<XCAFDimTolObjects_GeomToleranceObject> aRestoredObject =
      aRestoredTolerance->GetObject();
    ASSERT_TRUE(aRestoredObject->HasAxis());
    EXPECT_NEAR(aRestoredObject->GetAxis().Location().Distance(anExpectedAxis.Location()),
                0.,
                1.e-8);
    EXPECT_TRUE(aRestoredObject->GetAxis().Direction().IsEqual(anExpectedAxis.Direction(), 1.e-12));
    EXPECT_TRUE(
      aRestoredObject->GetAxis().XDirection().IsEqual(anExpectedAxis.XDirection(), 1.e-12));
  }
}
