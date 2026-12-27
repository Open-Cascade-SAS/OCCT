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

#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <Standard_Type.hxx>
#include <StepAP214.hxx>
#include <StepAP214_Protocol.hxx>
#include <StepAP242_DraughtingModelItemAssociation.hxx>
#include <StepAP242_DraughtingModelItemAssociationWithPlaceholder.hxx>
#include <StepAP242_ItemIdentifiedRepresentationUsageDefinition.hxx>
#include <STEPControl_Reader.hxx>
#include <StepData_StepModel.hxx>
#include <StepData_StepWriter.hxx>
#include <StepRepr_Representation.hxx>
#include <StepRepr_RepresentationItem.hxx>
#include <StepVisual_AnnotationOccurrence.hxx>
#include <StepVisual_AnnotationPlaceholderOccurrence.hxx>
#include <StepVisual_DraughtingCallout.hxx>
#include <StepVisual_DraughtingCalloutElement.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <sstream>
#include <IFSelect_ReturnStatus.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <NCollection_Sequence.hxx>
#include <Precision.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <Standard_ArrayStreamBuffer.hxx>
#include <TCollection_AsciiString.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TDF_Label.hxx>
#include <TDocStd_Document.hxx>
#include <TopoDS_Shape.hxx>
#include <XCAFDimTolObjects_DimensionObject.hxx>
#include <XCAFDimTolObjects_DimensionQualifier.hxx>
#include <XCAFDoc_DimTolTool.hxx>
#include <XCAFDoc_Dimension.hxx>
#include <XCAFDoc_DocumentTool.hxx>

#include <gtest/gtest.h>
#include <initializer_list>
#include <istream>
#include <string_view>

namespace
{
// ==================================================================================================

void checkDimension(const char* const theItems,
                    const double      theNominal,
                    const double      theLower,
                    const double      theUpper,
                    const bool        theHasNominal,
                    const char*       theFormat          = "NR2 12.3",
                    const char*       theTolerance       = "",
                    const char*       theUpperName       = "upper limit",
                    const char*       theSingleQualifier = nullptr,
                    const bool        theInches          = false)
{
  // The polyline gives the dimensional size a transferred shape owner.
  TCollection_AsciiString aText(
    "ISO-10303-21;\nHEADER;\n"
    "FILE_DESCRIPTION(('Dimension limits'),'2;1');\n"
    "FILE_NAME('dimension.step','',(''),(''),'','','');\n"
    "FILE_SCHEMA(('AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF'));\n"
    "ENDSEC;\nDATA;\n"
    "#1=APPLICATION_CONTEXT('managed model based 3d engineering');\n"
    "#2=PRODUCT_CONTEXT('',#1,'mechanical');\n"
    "#3=PRODUCT('part','part','',(#2));\n"
    "#4=PRODUCT_DEFINITION_FORMATION('','',#3);\n"
    "#5=PRODUCT_DEFINITION_CONTEXT('part definition',#1,'design');\n"
    "#6=PRODUCT_DEFINITION('design','',#4,#5);\n"
    "#7=PRODUCT_DEFINITION_SHAPE('','',#6);\n"
    "#8=SHAPE_DEFINITION_REPRESENTATION(#7,#9);\n"
    "#9=GEOMETRICALLY_BOUNDED_WIREFRAME_SHAPE_REPRESENTATION('',(#10),#14);\n"
    "#10=GEOMETRIC_CURVE_SET('',(#11));\n"
    "#11=POLYLINE('',(#12,#13));\n"
    "#12=CARTESIAN_POINT('',(0.,0.,0.));\n"
    "#13=CARTESIAN_POINT('',(35.,0.,0.));\n"
    "#14=(GEOMETRIC_REPRESENTATION_CONTEXT(3)GLOBAL_UNIT_ASSIGNED_CONTEXT((#15,#16,#17))"
    "REPRESENTATION_CONTEXT('',''));\n"
    "#16=(NAMED_UNIT(*)PLANE_ANGLE_UNIT()SI_UNIT($,.RADIAN.));\n"
    "#17=(NAMED_UNIT(*)SI_UNIT($,.STERADIAN.)SOLID_ANGLE_UNIT());\n"
    "#18=SHAPE_ASPECT('','',#7,.T.);\n"
    "#19=GEOMETRIC_ITEM_SPECIFIC_USAGE('','',#18,#9,#11);\n"
    "#20=DIMENSIONAL_SIZE(#18,'curve length');\n"
    "#21=DIMENSIONAL_CHARACTERISTIC_REPRESENTATION(#20,#22);\n"
    "#22=SHAPE_DIMENSION_REPRESENTATION('',(");
  aText += theItems;
  aText += ",#33),#14);\n#23=(LENGTH_MEASURE_WITH_UNIT()MEASURE_REPRESENTATION_ITEM()"
           "MEASURE_WITH_UNIT(LENGTH_MEASURE(";
  aText += TCollection_AsciiString(theNominal);
  aText +=
    "),#15)QUALIFIED_REPRESENTATION_ITEM((#26,#27,#28,#29))REPRESENTATION_ITEM('nominal value'));\n"
    "#24=(LENGTH_MEASURE_WITH_UNIT()MEASURE_REPRESENTATION_ITEM()MEASURE_WITH_UNIT(LENGTH_MEASURE(";
  aText += TCollection_AsciiString(theLower);
  aText += "),#15)REPRESENTATION_ITEM('lower limit'));\n"
           "#25=(LENGTH_MEASURE_WITH_UNIT()MEASURE_REPRESENTATION_ITEM()"
           "MEASURE_WITH_UNIT(LENGTH_MEASURE(";
  aText += TCollection_AsciiString(theUpper);
  aText += "),#15)QUALIFIED_REPRESENTATION_ITEM((#30,#31,#28))"
           "REPRESENTATION_ITEM('";
  aText += theUpperName;
  aText += "'));\n"
           "#26=TYPE_QUALIFIER('average');\n"
           "#27=TYPE_QUALIFIER('designed');\n"
           "#28=PRECISION_QUALIFIER(3);\n"
           "#29=VALUE_FORMAT_TYPE_QUALIFIER('";
  aText += theFormat;
  aText += "');\n"
           "#30=TYPE_QUALIFIER('";
  aText += theSingleQualifier != nullptr ? theSingleQualifier : "maximum";
  aText += "');\n"
           "#31=VALUE_FORMAT_TYPE_QUALIFIER('NR2 0.3');\n"
           "#32=MEASURE_QUALIFICATION('','',#24,(#28,#30,#31));\n"
           "#33=DESCRIPTIVE_REPRESENTATION_ITEM('drawing note','authored description');\n";
  aText += theTolerance;
  if (theInches)
  {
    aText += "#15=(CONVERSION_BASED_UNIT('INCH',#50)LENGTH_UNIT()NAMED_UNIT(#51));\n"
             "#50=LENGTH_MEASURE_WITH_UNIT(LENGTH_MEASURE(25.4),#52);\n"
             "#51=DIMENSIONAL_EXPONENTS(1.,0.,0.,0.,0.,0.,0.);\n"
             "#52=(LENGTH_UNIT()NAMED_UNIT(*)SI_UNIT(.MILLI.,.METRE.));\n";
  }
  else
  {
    aText += "#15=(LENGTH_UNIT()NAMED_UNIT(*)SI_UNIT(.MILLI.,.METRE.));\n";
  }
  if (theSingleQualifier != nullptr)
  {
    aText += "#40=ANNOTATION_CURVE_OCCURRENCE('Qualified dimension',(#43),#10);\n"
             "#41=DRAUGHTING_CALLOUT('Qualified dimension',(#40));\n"
             "#42=DRAUGHTING_MODEL_ITEM_ASSOCIATION('','',#20,#9,#41);\n"
             "#43=PRESENTATION_STYLE_ASSIGNMENT((#44));\n"
             "#44=CURVE_STYLE('',#45,POSITIVE_LENGTH_MEASURE(0.1),#46);\n"
             "#45=DRAUGHTING_PRE_DEFINED_CURVE_FONT('continuous');\n"
             "#46=COLOUR_RGB('',0.,0.,0.);\n";
  }
  aText += "ENDSEC;\nEND-ISO-10303-21;\n";
  Standard_ArrayStreamBuffer aBuffer(aText.ToCString(), static_cast<size_t>(aText.Length()));
  std::istream               aStream(&aBuffer);
  STEPCAFControl_Reader      aReader;
  ASSERT_EQ(aReader.ReadStream("dimension.step", aStream), IFSelect_RetDone);
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  ASSERT_TRUE(aReader.Transfer(aDocument));
  const occ::handle<XCAFDoc_DimTolTool> aTool = XCAFDoc_DocumentTool::DimTolTool(aDocument->Main());
  NCollection_Sequence<TDF_Label>       aLabels;
  aTool->GetDimensionLabels(aLabels);
  ASSERT_EQ(aLabels.Length(), 1);
  occ::handle<XCAFDoc_Dimension> aDimension;
  ASSERT_TRUE(aLabels.First().FindAttribute(XCAFDoc_Dimension::GetID(), aDimension));
  const occ::handle<XCAFDimTolObjects_DimensionObject> anObject = aDimension->GetObject();
  ASSERT_FALSE(anObject.IsNull());
  if (theSingleQualifier != nullptr)
  {
    const TopoDS_Shape aPresentation = anObject->GetPresentation();
    ASSERT_FALSE(aPresentation.IsNull());
    GProp_GProps aProperties;
    BRepGProp::LinearProperties(aPresentation, aProperties);
    const double aFactor = theInches ? 25.4 : 1.0;
    EXPECT_NEAR(aProperties.Mass(), 35.0 * aFactor, Precision::Confusion());
    EXPECT_NEAR(aProperties.CentreOfMass().X(), 17.5 * aFactor, Precision::Confusion());
    EXPECT_FALSE(anObject->IsDimWithRange());
    EXPECT_FALSE(anObject->IsDimWithPlusMinusTolerance());
    EXPECT_DOUBLE_EQ(anObject->GetValue(), theUpper * aFactor);
    EXPECT_EQ(anObject->GetQualifier(),
              std::string_view(theSingleQualifier) == "minimum"
                ? XCAFDimTolObjects_DimensionQualifier_Min
                : XCAFDimTolObjects_DimensionQualifier_Max);
  }
  ASSERT_EQ(anObject->NbDescriptions(), 1);
  EXPECT_STREQ(anObject->GetDescriptionName(0)->ToCString(), "drawing note");
  EXPECT_STREQ(anObject->GetDescription(0)->ToCString(), "authored description");
  int aLeft = 0, aRight = 0;
  anObject->GetNbOfDecimalPlaces(aLeft, aRight);
  const bool hasFormat = std::string_view(theItems).find("#23") != std::string_view::npos
                         && std::string_view(theFormat) == "NR2 12.3";
  EXPECT_EQ(aLeft, hasFormat ? 12 : 0);
  EXPECT_EQ(aRight, hasFormat || theSingleQualifier != nullptr ? 3 : 0);
  if (theSingleQualifier != nullptr)
  {
    return;
  }
  if (theHasNominal)
  {
    ASSERT_TRUE(anObject->IsDimWithPlusMinusTolerance());
    EXPECT_DOUBLE_EQ(anObject->GetValue(), theNominal);
    EXPECT_NEAR(anObject->GetLowerTolValue(), theNominal - theLower, Precision::Confusion());
    EXPECT_NEAR(anObject->GetUpperTolValue(), theUpper - theNominal, Precision::Confusion());
    EXPECT_EQ(anObject->GetQualifier(), XCAFDimTolObjects_DimensionQualifier_Avg);
  }
  else
  {
    ASSERT_TRUE(anObject->IsDimWithRange());
    EXPECT_DOUBLE_EQ(anObject->GetLowerBound(), theLower);
    EXPECT_DOUBLE_EQ(anObject->GetUpperBound(), theUpper);
  }
}

//==================================================================================================

TCollection_AsciiString dimensionPrefix()
{
  return TCollection_AsciiString(
    "ISO-10303-21;\nHEADER;\n"
    "FILE_DESCRIPTION(('Dimension limits'),'2;1');\n"
    "FILE_NAME('dimension.step','',(''),(''),'','','');\n"
    "FILE_SCHEMA(('AP242_MANAGED_MODEL_BASED_3D_ENGINEERING_MIM_LF'));\n"
    "ENDSEC;\nDATA;\n"
    "#1=APPLICATION_CONTEXT('managed model based 3d engineering');\n"
    "#2=PRODUCT_CONTEXT('',#1,'mechanical');\n"
    "#3=PRODUCT('part','part','',(#2));\n"
    "#4=PRODUCT_DEFINITION_FORMATION('','',#3);\n"
    "#5=PRODUCT_DEFINITION_CONTEXT('part definition',#1,'design');\n"
    "#6=PRODUCT_DEFINITION('design','',#4,#5);\n"
    "#7=PRODUCT_DEFINITION_SHAPE('','',#6);\n"
    "#8=SHAPE_DEFINITION_REPRESENTATION(#7,#9);\n"
    "#9=GEOMETRICALLY_BOUNDED_WIREFRAME_SHAPE_REPRESENTATION('',(#10),#14);\n"
    "#10=GEOMETRIC_CURVE_SET('',(#11));\n"
    "#11=POLYLINE('',(#12,#13));\n"
    "#12=CARTESIAN_POINT('',(0.,0.,0.));\n"
    "#13=CARTESIAN_POINT('',(35.,0.,0.));\n"
    "#14=(GEOMETRIC_REPRESENTATION_CONTEXT(3)GLOBAL_UNIT_ASSIGNED_CONTEXT((#15,#16,#17))"
    "REPRESENTATION_CONTEXT('',''));\n"
    "#15=(LENGTH_UNIT()NAMED_UNIT(*)SI_UNIT(.MILLI.,.METRE.));\n"
    "#16=(NAMED_UNIT(*)PLANE_ANGLE_UNIT()SI_UNIT($,.RADIAN.));\n"
    "#17=(NAMED_UNIT(*)SI_UNIT($,.STERADIAN.)SOLID_ANGLE_UNIT());\n"
    "#18=SHAPE_ASPECT('','',#7,.T.);\n"
    "#19=GEOMETRIC_ITEM_SPECIFIC_USAGE('','',#18,#9,#11);\n"
    "#20=DIMENSIONAL_SIZE(#18,'curve length');\n"
    "#21=DIMENSIONAL_CHARACTERISTIC_REPRESENTATION(#20,#22);\n"
    "#22=SHAPE_DIMENSION_REPRESENTATION('',(");
}

//==================================================================================================

TCollection_AsciiString dimensionWithPlaceholder(const bool theWithGraphics)
{
  // Part uses millimeters. Draughting model uses centimeters.
  TCollection_AsciiString aText = dimensionPrefix();
  aText += R"STEP(#23),#14);
#23=(LENGTH_MEASURE_WITH_UNIT()MEASURE_REPRESENTATION_ITEM()
MEASURE_WITH_UNIT(LENGTH_MEASURE(35.),#15)REPRESENTATION_ITEM('nominal value'));
#24=DRAUGHTING_MODEL_ITEM_ASSOCIATION_WITH_PLACEHOLDER(
'PMI representation to presentation link','',#20,#25,#26,#27);
#25=(DRAUGHTING_MODEL() REPRESENTATION('',(#26,#28),#29)
SHAPE_REPRESENTATION() TESSELLATED_SHAPE_REPRESENTATION());
)STEP";
  aText += theWithGraphics ? "#26=DRAUGHTING_CALLOUT('length',(#37,#27));\n"
                           : "#26=DRAUGHTING_CALLOUT('length',(#27));\n";
  aText += R"STEP(#27=ANNOTATION_PLACEHOLDER_OCCURRENCE('length',(#30),#31,.GPS_DATA.,0.7);
#28=ANNOTATION_PLANE('length',(#30),#32,(#26));
#29=(GEOMETRIC_REPRESENTATION_CONTEXT(3) GLOBAL_UNIT_ASSIGNED_CONTEXT((#33,#16,#17))
REPRESENTATION_CONTEXT('',''));
#30=PRESENTATION_STYLE_ASSIGNMENT((NULL_STYLE(.NULL.)));
#31=GEOMETRIC_SET('curve length',(#41,#34));
#32=PLANE('',#35);
#33=(LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.CENTI.,.METRE.));
#34=AXIS2_PLACEMENT_3D('',#36,$,$);
#35=AXIS2_PLACEMENT_3D('',#41,$,$);
#36=CARTESIAN_POINT('',(4.,-2.,0.));
)STEP";
  if (theWithGraphics)
  {
    aText += R"STEP(#37=TESSELLATED_ANNOTATION_OCCURRENCE('length',(#30),#38);
#38=TESSELLATED_GEOMETRIC_SET('',(#39));
#39=TESSELLATED_CURVE_SET('',#40,((1,2)));
#40=COORDINATES_LIST('',2,((1.,0.,0.),(3.,0.,0.)));
)STEP";
  }
  aText += "#41=CARTESIAN_POINT('',(0.,0.,0.));\nENDSEC;\nEND-ISO-10303-21;\n";
  return aText;
}

//==================================================================================================

void checkPlaceholderFields(const occ::handle<StepData_StepModel>& theModel)
{
  ASSERT_FALSE(theModel.IsNull());
  ASSERT_GE(theModel->NbEntities(), 31);
  EXPECT_FALSE(theModel->IsErrorEntity(24));
  EXPECT_FALSE(theModel->IsErrorEntity(26));
  EXPECT_FALSE(theModel->IsErrorEntity(27));
  const occ::handle<StepAP242_DraughtingModelItemAssociationWithPlaceholder> aLink =
    occ::down_cast<StepAP242_DraughtingModelItemAssociationWithPlaceholder>(theModel->Value(24));
  ASSERT_FALSE(aLink.IsNull());
  EXPECT_TRUE(aLink->IsKind(STANDARD_TYPE(StepAP242_DraughtingModelItemAssociation)));
  ASSERT_FALSE(aLink->Name().IsNull());
  EXPECT_STREQ(aLink->Name()->ToCString(), "PMI representation to presentation link");
  ASSERT_FALSE(aLink->Description().IsNull());
  EXPECT_EQ(aLink->Description()->Length(), 0);
  EXPECT_EQ(aLink->Definition().Value(), theModel->Value(20));
  EXPECT_EQ(aLink->UsedRepresentation(), theModel->Value(25));
  ASSERT_EQ(aLink->NbIdentifiedItem(), 1);
  EXPECT_EQ(aLink->IdentifiedItemValue(1), theModel->Value(26));
  EXPECT_EQ(aLink->AnnotationPlaceholder(), theModel->Value(27));

  const occ::handle<StepVisual_DraughtingCallout> aCallout =
    occ::down_cast<StepVisual_DraughtingCallout>(aLink->IdentifiedItemValue(1));
  ASSERT_FALSE(aCallout.IsNull());
  ASSERT_EQ(aCallout->NbContents(), 2);
  const occ::handle<StepVisual_AnnotationPlaceholderOccurrence> aPlaceholder =
    aCallout->ContentsValue(2).AnnotationPlaceholderOccurrence();
  ASSERT_FALSE(aPlaceholder.IsNull());
  EXPECT_EQ(aPlaceholder, aLink->AnnotationPlaceholder());
  EXPECT_EQ(aPlaceholder->Item(), theModel->Value(31));
  EXPECT_EQ(aPlaceholder->Role(), StepVisual_AnnotationPlaceholderOccurrence::RoleType::GpsData);
  EXPECT_DOUBLE_EQ(aPlaceholder->LineSpacing(), 0.7);
}
} // namespace

TEST(STEPCAFControl_Dimension_Test, NominalAndLimitsKeepIndependentValues)
{
  for (const char* const anItems :
       {"#23,#24,#25", "#23,#25,#24", "#24,#23,#25", "#24,#25,#23", "#25,#23,#24", "#25,#24,#23"})
  {
    SCOPED_TRACE(anItems);
    checkDimension(anItems, 34.9, 34.8, 35.2, true);
    checkDimension(anItems, -0.1, -0.2, 0.2, true);
  }
}

TEST(STEPCAFControl_Dimension_Test, MidpointNominalAndLimitsRemainARange)
{
  // STEPCAFControl_Writer writes a range as its midpoint nominal value and both limits.
  for (const char* const anItems : {"#23,#24,#25", "#25,#24,#23"})
  {
    SCOPED_TRACE(anItems);
    checkDimension(anItems, 35., 34.8, 35.2, false);
    checkDimension(anItems, 0., -0.2, 0.2, false);
  }
}

TEST(STEPCAFControl_Dimension_Test, BoundsOnlyRemainARange)
{
  checkDimension("#24,#25", 35., 34.8, 35.2, false);
  checkDimension("#25,#24", 35., 34.8, 35.2, false);
}

TEST(STEPCAFControl_Dimension_Test, SingleLimitAndNominal)
{
  checkDimension("#23,#24", 10., 8., 10., false);
  checkDimension("#25,#23", 10., 10., 12., false, "NR2 12.3", "", "");
}

//==================================================================================================

TEST(STEPCAFControl_Dimension_Test, MinimumOnlyRetainsPresentationAndUnits)
{
  for (const bool isInches : {false, true})
  {
    SCOPED_TRACE(isInches);
    for (const double aValue : {0.0, 0.26})
    {
      SCOPED_TRACE(aValue);
      checkDimension("#25", 0., 0., aValue, false, "NR2 12.3", "", "", "minimum", isInches);
    }
  }
}

//==================================================================================================

TEST(STEPCAFControl_Dimension_Test, MaximumOnlyRetainsPresentationAndUnits)
{
  for (const bool isInches : {false, true})
  {
    SCOPED_TRACE(isInches);
    for (const double aValue : {0.0, 0.26})
    {
      SCOPED_TRACE(aValue);
      checkDimension("#25", 0., 0., aValue, false, "NR2 12.3", "", "", "maximum", isInches);
    }
  }
}

TEST(STEPCAFControl_Dimension_Test, InvalidDecimalFormat)
{
  for (const char* aFormat : {"NR2 +2.+3", "NR2 2 . 3", "NR2 2147483648.3", "NR2S 0.3"})
  {
    SCOPED_TRACE(aFormat);
    checkDimension("#23,#24,#25", 10., 8., 13., true, aFormat);
  }
}

TEST(STEPCAFControl_Dimension_Test, PositiveLowerDeviation)
{
  checkDimension("#23",
                 10.,
                 11.,
                 12.,
                 true,
                 "NR2 12.3",
                 "#34=PLUS_MINUS_TOLERANCE(#35,#20);\n"
                 "#35=TOLERANCE_VALUE(#36,#37);\n"
                 "#36=LENGTH_MEASURE_WITH_UNIT(LENGTH_MEASURE(1.),#15);\n"
                 "#37=LENGTH_MEASURE_WITH_UNIT(LENGTH_MEASURE(2.),#15);\n");
}

//==================================================================================================

TEST(STEPCAFControl_Dimension_Test, PlaceholderAssociationPreservesFields)
{
  const TCollection_AsciiString aText = dimensionWithPlaceholder(true);
  Standard_ArrayStreamBuffer    aBuffer(aText.ToCString(), static_cast<size_t>(aText.Length()));
  std::istream                  aStream(&aBuffer);
  STEPCAFControl_Reader         aReader;
  ASSERT_EQ(aReader.ReadStream("placeholder.step", aStream), IFSelect_RetDone);
  const occ::handle<StepData_StepModel> aModel = aReader.Reader().StepModel();
  ASSERT_NO_FATAL_FAILURE(checkPlaceholderFields(aModel));

  StepData_StepWriter aWriter(aModel);
  aWriter.SendModel(StepAP214::Protocol());
  std::stringstream aWritten;
  ASSERT_TRUE(aWriter.Print(aWritten));
  STEPCAFControl_Reader aSecondReader;
  ASSERT_EQ(aSecondReader.ReadStream("rewritten.step", aWritten), IFSelect_RetDone);
  checkPlaceholderFields(aSecondReader.Reader().StepModel());
}

//==================================================================================================

TEST(STEPCAFControl_Dimension_Test, InvalidPlaceholderFields)
{
  for (const char* aField : {".INVALID.,0.7", ".GPS_DATA.,-1."})
  {
    SCOPED_TRACE(aField);
    TCollection_AsciiString       aText = dimensionWithPlaceholder(false);
    const TCollection_AsciiString aValid(".GPS_DATA.,0.7");
    const int                     aPosition = aText.Search(aValid);
    ASSERT_GT(aPosition, 0);
    aText.Remove(aPosition, aValid.Length());
    aText.Insert(aPosition, aField);
    Standard_ArrayStreamBuffer aBuffer(aText.ToCString(), static_cast<size_t>(aText.Length()));
    std::istream               aStream(&aBuffer);
    STEPCAFControl_Reader      aReader;
    ASSERT_EQ(aReader.ReadStream("placeholder.step", aStream), IFSelect_RetDone);
    const occ::handle<StepData_StepModel> aModel = aReader.Reader().StepModel();
    ASSERT_FALSE(aModel.IsNull());
    ASSERT_GE(aModel->NbEntities(), 27);
    EXPECT_TRUE(aModel->IsErrorEntity(27));
    const occ::handle<StepVisual_AnnotationPlaceholderOccurrence> aPlaceholder =
      occ::down_cast<StepVisual_AnnotationPlaceholderOccurrence>(aModel->Value(27));
    ASSERT_FALSE(aPlaceholder.IsNull());
    EXPECT_TRUE(aPlaceholder->Item().IsNull());
  }
}

//==================================================================================================

TEST(STEPCAFControl_Dimension_Test, PlaceholderOriginDefinesTextPoint)
{
  for (const bool hasGraphics : {true, false})
  {
    SCOPED_TRACE(hasGraphics);
    TCollection_AsciiString aText = dimensionWithPlaceholder(hasGraphics);
    const int aLink = aText.Search("#24=DRAUGHTING_MODEL_ITEM_ASSOCIATION_WITH_PLACEHOLDER");
    ASSERT_GT(aLink, 0);
    aText.Insert(aLink, "#42=DRAUGHTING_MODEL_ITEM_ASSOCIATION('unrelated','',#20,#25,#26);\n");
    Standard_ArrayStreamBuffer aBuffer(aText.ToCString(), static_cast<size_t>(aText.Length()));
    std::istream               aStream(&aBuffer);
    STEPCAFControl_Reader      aReader;
    ASSERT_EQ(aReader.ReadStream("placeholder.step", aStream), IFSelect_RetDone);
    const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
    ASSERT_TRUE(aReader.Transfer(aDocument));
    const occ::handle<StepData_StepModel> aModel = aReader.Reader().StepModel();
    ASSERT_FALSE(aModel.IsNull());
    ASSERT_GE(aModel->NbEntities(), 25);
    const occ::handle<StepAP242_DraughtingModelItemAssociationWithPlaceholder> aPlaceholder =
      occ::down_cast<StepAP242_DraughtingModelItemAssociationWithPlaceholder>(aModel->Value(25));
    ASSERT_FALSE(aPlaceholder.IsNull());
    ASSERT_FALSE(aPlaceholder->Name().IsNull());
    EXPECT_STREQ(aPlaceholder->Name()->ToCString(), "PMI representation to presentation link");

    NCollection_Sequence<TDF_Label> aLabels;
    XCAFDoc_DocumentTool::DimTolTool(aDocument->Main())->GetDimensionLabels(aLabels);
    ASSERT_EQ(aLabels.Size(), 1u);
    occ::handle<XCAFDoc_Dimension> aDimension;
    ASSERT_TRUE(aLabels.First().FindAttribute(XCAFDoc_Dimension::GetID(), aDimension));
    const occ::handle<XCAFDimTolObjects_DimensionObject> anObject = aDimension->GetObject();
    ASSERT_FALSE(anObject.IsNull());
    ASSERT_TRUE(anObject->HasPlane());
    EXPECT_NEAR(anObject->GetPlane().Location().Distance(gp_Pnt(0., 0., 0.)),
                0.,
                Precision::Confusion());
    ASSERT_TRUE(anObject->HasTextPoint());
    EXPECT_NEAR(anObject->GetPointTextAttach().Distance(gp_Pnt(40., -20., 0.)),
                0.,
                Precision::Confusion());
    const TopoDS_Shape aPresentation = anObject->GetPresentation();
    ASSERT_EQ(aPresentation.IsNull(), !hasGraphics);
    if (hasGraphics)
    {
      // Only tessellated line belongs to presentation.
      Bnd_Box aBox;
      BRepBndLib::AddClose(aPresentation, aBox);
      ASSERT_FALSE(aBox.IsVoid());
      const Bnd_Box::Limits aBounds = aBox.Get();
      EXPECT_NEAR(aBounds.Xmin, 10., Precision::Confusion());
      EXPECT_NEAR(aBounds.Xmax, 30., Precision::Confusion());
    }
  }
}

//==================================================================================================

TEST(STEPCAFControl_Dimension_Test, AbsentQualifierListKeepsValues)
{
  // '$' is not valid qualifier set.
  TCollection_AsciiString aText = dimensionPrefix();
  aText += R"STEP(#23,#24,#25,#26),#14);
#23=(LENGTH_MEASURE_WITH_UNIT()MEASURE_REPRESENTATION_ITEM()
MEASURE_WITH_UNIT(LENGTH_MEASURE(34.9),#15)QUALIFIED_REPRESENTATION_ITEM($)
REPRESENTATION_ITEM('nominal value'));
#24=(LENGTH_MEASURE_WITH_UNIT()MEASURE_REPRESENTATION_ITEM()
MEASURE_WITH_UNIT(LENGTH_MEASURE(34.8),#15)QUALIFIED_REPRESENTATION_ITEM($)
REPRESENTATION_ITEM('lower limit'));
#25=(LENGTH_MEASURE_WITH_UNIT()MEASURE_REPRESENTATION_ITEM()
MEASURE_WITH_UNIT(LENGTH_MEASURE(35.2),#15)REPRESENTATION_ITEM('upper limit'));
#26=QUALIFIED_REPRESENTATION_ITEM('',$);
ENDSEC;
END-ISO-10303-21;
)STEP";
  Standard_ArrayStreamBuffer aBuffer(aText.ToCString(), static_cast<size_t>(aText.Length()));
  std::istream               aStream(&aBuffer);
  STEPCAFControl_Reader      aReader;
  ASSERT_EQ(aReader.ReadStream("dimension.step", aStream), IFSelect_RetDone);
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  ASSERT_TRUE(aReader.Transfer(aDocument));

  NCollection_Sequence<TDF_Label> aLabels;
  XCAFDoc_DocumentTool::DimTolTool(aDocument->Main())->GetDimensionLabels(aLabels);
  ASSERT_EQ(aLabels.Size(), 1u);
  occ::handle<XCAFDoc_Dimension> aDimension;
  ASSERT_TRUE(aLabels.First().FindAttribute(XCAFDoc_Dimension::GetID(), aDimension));
  const occ::handle<XCAFDimTolObjects_DimensionObject> anObject = aDimension->GetObject();
  ASSERT_FALSE(anObject.IsNull());
  ASSERT_TRUE(anObject->IsDimWithPlusMinusTolerance());
  EXPECT_DOUBLE_EQ(anObject->GetValue(), 34.9);
  EXPECT_NEAR(anObject->GetLowerTolValue(), 0.1, Precision::Confusion());
  EXPECT_NEAR(anObject->GetUpperTolValue(), 0.3, Precision::Confusion());
  EXPECT_EQ(anObject->GetQualifier(), XCAFDimTolObjects_DimensionQualifier_None);
}
