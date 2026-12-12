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
