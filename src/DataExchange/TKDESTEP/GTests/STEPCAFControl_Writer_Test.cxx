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

#include <BRepPrimAPI_MakeBox.hxx>
#include <BRep_Builder.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <DESTEP_Parameters.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <NCollection_Sequence.hxx>
#include <Quantity_Color.hxx>
#include <Precision.hxx>
#include <STEPCAFControl_Controller.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <STEPCAFControl_Writer.hxx>
#include <STEPConstruct_UnitContext.hxx>
#include <StepBasic_MeasureWithUnit.hxx>
#include <StepBasic_MeasureValueMember.hxx>
#include <StepBasic_NamedUnit.hxx>
#include <StepBasic_PlaneAngleMeasureWithUnit.hxx>
#include <StepData_Factors.hxx>
#include <StepData_StepModel.hxx>
#include <StepDimTol_RunoutZoneDefinition.hxx>
#include <StepDimTol_RunoutZoneOrientation.hxx>
#include <StepRepr_ReprItemAndMeasureWithUnit.hxx>
#include <StepShape_ToleranceValue.hxx>
#include <TCollection_HAsciiString.hxx>
#include <TCollection_ExtendedString.hxx>
#include <TDocStd_Document.hxx>
#include <TDF_Label.hxx>
#include <UnitsMethods_LengthUnit.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Pnt.hxx>
#include <XCAFDimTolObjects_DimensionObject.hxx>
#include <XCAFDimTolObjects_GeomToleranceObject.hxx>
#include <XCAFDoc_DimTolTool.hxx>
#include <XCAFDoc_Dimension.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <XCAFDoc_LayerTool.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_GeomTolerance.hxx>
#include <XCAFDoc_ShapeTool.hxx>

#include <gtest/gtest.h>

#include <cmath>
#include <sstream>

//==================================================================================================

TEST(STEPCAFControl_WriterTest, PlusMinusTolerance_PreservesMeasureType)
{
  STEPCAFControl_Controller::Init();
  for (const bool isAngle : {false, true})
  {
    SCOPED_TRACE(isAngle);
    const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
    XCAFDoc_DocumentTool::SetLengthUnit(aDocument, 0.001);
    const occ::handle<XCAFDoc_ShapeTool> aShapes =
      XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
    const TDF_Label aShape = aShapes->AddShape(BRepPrimAPI_MakeBox(10, 10, 10).Shape());
    const occ::handle<XCAFDoc_DimTolTool> aTool =
      XCAFDoc_DocumentTool::DimTolTool(aDocument->Main());
    const TDF_Label aLabel = aTool->AddDimension();
    aTool->SetDimension(aShape, aLabel);
    const occ::handle<XCAFDimTolObjects_DimensionObject> anObject =
      new XCAFDimTolObjects_DimensionObject;
    anObject->SetType(isAngle ? XCAFDimTolObjects_DimensionType_Size_Angular
                              : XCAFDimTolObjects_DimensionType_Size_Diameter);
    anObject->SetValue(isAngle ? 45.0 : 8.0);
    anObject->SetUpperTolValue(0.1);
    anObject->SetLowerTolValue(0.05);
    XCAFDoc_Dimension::Set(aLabel)->SetObject(anObject);
    DESTEP_Parameters aParameters;
    aParameters.WriteSchema = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
    STEPCAFControl_Writer aWriter;
    ASSERT_TRUE(aWriter.Transfer(aDocument, aParameters));
    const occ::handle<StepData_StepModel> aModel      = aWriter.ChangeWriter().Model();
    int                                   aTolerances = 0;
    for (int anIndex = 1; anIndex <= aModel->NbEntities(); ++anIndex)
    {
      const occ::handle<StepShape_ToleranceValue> aTolerance =
        occ::down_cast<StepShape_ToleranceValue>(aModel->Entity(anIndex));
      if (aTolerance.IsNull())
      {
        continue;
      }
      ++aTolerances;
      const occ::handle<StepBasic_MeasureWithUnit> aLower =
        occ::down_cast<StepBasic_MeasureWithUnit>(aTolerance->LowerBound());
      const occ::handle<StepBasic_MeasureWithUnit> anUpper =
        occ::down_cast<StepBasic_MeasureWithUnit>(aTolerance->UpperBound());
      ASSERT_FALSE(aLower.IsNull());
      ASSERT_FALSE(anUpper.IsNull());
      for (const auto& aMeasure : {aLower, anUpper})
      {
        ASSERT_FALSE(aMeasure->ValueComponentMember().IsNull());
        EXPECT_STREQ(aMeasure->ValueComponentMember()->Name(),
                     isAngle ? "PLANE_ANGLE_MEASURE" : "LENGTH_MEASURE");
      }
      STEPConstruct_UnitContext aContext;
      ASSERT_EQ(aContext.ComputeFactors(aLower->UnitComponent().NamedUnit(), StepData_Factors()),
                0);
      const double aFactor =
        isAngle ? aContext.PlaneAngleFactor() * 180.0 / M_PI : aContext.LengthFactor();
      const double aToleranceValue = isAngle ? Precision::Angular() : Precision::Confusion();
      EXPECT_NEAR(aLower->ValueComponent() * aFactor, -0.05, aToleranceValue);
      EXPECT_NEAR(anUpper->ValueComponent() * aFactor, 0.1, aToleranceValue);
    }
    EXPECT_EQ(aTolerances, 1);
  }
}

//==================================================================================================

TEST(STEPCAFControl_WriterTest, LengthDimensionUsesOutputUnit)
{
  STEPCAFControl_Controller::Init();
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  XCAFDoc_DocumentTool::SetLengthUnit(aDocument, 0.001);
  const occ::handle<XCAFDoc_ShapeTool> aShapes = XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
  const TDF_Label aShape = aShapes->AddShape(BRepPrimAPI_MakeBox(25.4, 10, 10).Shape());
  const occ::handle<XCAFDoc_DimTolTool> aTool = XCAFDoc_DocumentTool::DimTolTool(aDocument->Main());
  const TDF_Label                       aLabel = aTool->AddDimension();
  aTool->SetDimension(aShape, aLabel);
  const occ::handle<XCAFDimTolObjects_DimensionObject> anObject =
    new XCAFDimTolObjects_DimensionObject;
  anObject->SetType(XCAFDimTolObjects_DimensionType_Size_CurveLength);
  anObject->SetValue(25.4);
  XCAFDoc_Dimension::Set(aLabel)->SetObject(anObject);
  DESTEP_Parameters aParameters;
  aParameters.WriteSchema = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
  aParameters.WriteUnit   = UnitsMethods_LengthUnit_Inch;
  STEPCAFControl_Writer aWriter;
  ASSERT_TRUE(aWriter.Transfer(aDocument, aParameters));
  const occ::handle<StepData_StepModel> aModel = aWriter.ChangeWriter().Model();
  int                                   aFound = 0;
  for (int anIndex = 1; anIndex <= aModel->NbEntities(); ++anIndex)
  {
    const occ::handle<StepRepr_ReprItemAndMeasureWithUnit> aMeasure =
      occ::down_cast<StepRepr_ReprItemAndMeasureWithUnit>(aModel->Entity(anIndex));
    if (aMeasure.IsNull())
    {
      continue;
    }
    ASSERT_FALSE(aMeasure->Name().IsNull());
    if (!aMeasure->Name()->String().IsEqual("nominal value"))
    {
      continue;
    }
    ++aFound;
    const occ::handle<StepBasic_MeasureWithUnit> aValue = aMeasure->GetMeasureWithUnit();
    ASSERT_FALSE(aValue.IsNull());
    STEPConstruct_UnitContext aContext;
    ASSERT_EQ(aContext.ComputeFactors(aValue->UnitComponent().NamedUnit(), StepData_Factors()), 0);
    EXPECT_NEAR(aValue->ValueComponent() * aContext.LengthFactor(), 25.4, Precision::Confusion());
  }
  EXPECT_EQ(aFound, 1);
}

//==================================================================================================

TEST(STEPCAFControl_WriterTest, RunoutOnlyCreatedForRunoutModifier)
{
  STEPCAFControl_Controller::Init();
  for (const bool isRunout : {false, true})
  {
    SCOPED_TRACE(isRunout);
    const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
    XCAFDoc_DocumentTool::SetLengthUnit(aDocument, 0.001);
    const occ::handle<XCAFDoc_ShapeTool> aShapes =
      XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
    const TDF_Label aShape = aShapes->AddShape(BRepPrimAPI_MakeBox(10, 10, 10).Shape());
    const occ::handle<XCAFDoc_DimTolTool> aTool =
      XCAFDoc_DocumentTool::DimTolTool(aDocument->Main());
    const TDF_Label aLabel = aTool->AddGeomTolerance();
    aTool->SetGeomTolerance(aShape, aLabel);
    const occ::handle<XCAFDimTolObjects_GeomToleranceObject> anObject =
      new XCAFDimTolObjects_GeomToleranceObject;
    anObject->SetType(XCAFDimTolObjects_GeomToleranceType_Position);
    anObject->SetValue(0.1);
    anObject->SetTypeOfValue(XCAFDimTolObjects_GeomToleranceTypeValue_Diameter);
    if (isRunout)
    {
      anObject->SetZoneModifier(XCAFDimTolObjects_GeomToleranceZoneModif_Runout);
      anObject->SetValueOfZoneModifier(30.0);
    }
    XCAFDoc_GeomTolerance::Set(aLabel)->SetObject(anObject);
    DESTEP_Parameters aParameters;
    aParameters.WriteSchema = DESTEP_Parameters::WriteMode_StepSchema_AP242DIS;
    STEPCAFControl_Writer aWriter;
    ASSERT_TRUE(aWriter.Transfer(aDocument, aParameters));
    const occ::handle<StepData_StepModel> aModel   = aWriter.ChangeWriter().Model();
    int                                   aRunouts = 0;
    for (int anIndex = 1; anIndex <= aModel->NbEntities(); ++anIndex)
    {
      const occ::handle<StepDimTol_RunoutZoneDefinition> aDefinition =
        occ::down_cast<StepDimTol_RunoutZoneDefinition>(aModel->Entity(anIndex));
      if (aDefinition.IsNull())
      {
        continue;
      }
      ++aRunouts;
      if (isRunout)
      {
        ASSERT_FALSE(aDefinition->Orientation().IsNull());
        const occ::handle<StepBasic_PlaneAngleMeasureWithUnit> anAngle =
          aDefinition->Orientation()->Angle();
        ASSERT_FALSE(anAngle.IsNull());
        STEPConstruct_UnitContext aContext;
        ASSERT_EQ(aContext.ComputeFactors(anAngle->UnitComponent().NamedUnit(), StepData_Factors()),
                  0);
        const double aDegrees =
          anAngle->ValueComponent() * aContext.PlaneAngleFactor() * 180.0 / M_PI;
        EXPECT_NEAR(aDegrees, 30.0, Precision::Angular() * 180.0 / M_PI);
      }
    }
    EXPECT_EQ(aRunouts, isRunout ? 1 : 0);
  }
}

//==================================================================================================

TEST(STEPCAFControl_WriterTest, CompoundAttributesKeepTheirOwner)
{
  STEPCAFControl_Controller::Init();
  for (int aMode = 0; aMode < 4; ++aMode)
  {
    SCOPED_TRACE(aMode);
    const bool                           toWriteColor = (aMode & 1) != 0;
    const bool                           toWriteLayer = (aMode & 2) != 0;
    const occ::handle<TDocStd_Document>  aDocument    = new TDocStd_Document("BinXCAF");
    const occ::handle<XCAFDoc_ShapeTool> aShapes =
      XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
    const occ::handle<XCAFDoc_ColorTool> aColors =
      XCAFDoc_DocumentTool::ColorTool(aDocument->Main());
    const occ::handle<XCAFDoc_LayerTool> aLayers =
      XCAFDoc_DocumentTool::LayerTool(aDocument->Main());

    const TopoDS_Shape aSolid = BRepPrimAPI_MakeBox(1.0, 2.0, 3.0).Shape();
    const TopoDS_Shape anotherSolid =
      BRepPrimAPI_MakeBox(gp_Pnt(5.0, 0.0, 0.0), 2.0, 3.0, 4.0).Shape();
    TopExp_Explorer aShell(anotherSolid, TopAbs_SHELL);
    ASSERT_TRUE(aShell.More());
    BRep_Builder    aBuilder;
    TopoDS_Compound aCompound;
    aBuilder.MakeCompound(aCompound);
    aBuilder.Add(aCompound, aSolid);
    aBuilder.Add(aCompound, aShell.Current());
    const TDF_Label aParent = aShapes->AddShape(aCompound, false);
    ASSERT_FALSE(aParent.IsNull());
    aColors->SetColor(aParent, Quantity_Color(Quantity_NOC_WHITE), XCAFDoc_ColorSurf);
    aLayers->SetLayer(aParent, TCollection_ExtendedString("0"));
    const TDF_Label aChild = aShapes->AddSubShape(aParent, aSolid);
    ASSERT_FALSE(aChild.IsNull());
    aColors->SetColor(aChild, Quantity_Color(Quantity_NOC_RED), XCAFDoc_ColorSurf);

    DESTEP_Parameters aParameters;
    aParameters.WriteSchema = DESTEP_Parameters::WriteMode_StepSchema_AP214IS;
    STEPCAFControl_Writer aWriter;
    aWriter.SetColorMode(toWriteColor);
    aWriter.SetLayerMode(toWriteLayer);
    ASSERT_TRUE(aWriter.Transfer(aDocument, aParameters));
    std::stringstream aStream;
    ASSERT_EQ(aWriter.WriteStream(aStream), IFSelect_RetDone);
    aStream.seekg(0);
    STEPCAFControl_Reader aReader;
    ASSERT_EQ(aReader.ReadStream("compound.step", aStream), IFSelect_RetDone);
    const occ::handle<TDocStd_Document> aRestored = new TDocStd_Document("BinXCAF");
    ASSERT_TRUE(aReader.Transfer(aRestored));
    const occ::handle<XCAFDoc_ShapeTool> aRestoredShapes =
      XCAFDoc_DocumentTool::ShapeTool(aRestored->Main());
    const occ::handle<XCAFDoc_ColorTool> aRestoredColors =
      XCAFDoc_DocumentTool::ColorTool(aRestored->Main());
    const occ::handle<XCAFDoc_LayerTool> aRestoredLayers =
      XCAFDoc_DocumentTool::LayerTool(aRestored->Main());
    NCollection_Sequence<TDF_Label> aFreeShapes;
    aRestoredShapes->GetFreeShapes(aFreeShapes);
    ASSERT_EQ(aFreeShapes.Length(), 1);
    const TDF_Label aRestoredParent = aFreeShapes.First();
    Quantity_Color  aColor;
    EXPECT_EQ(aRestoredColors->GetColor(aRestoredParent, XCAFDoc_ColorSurf, aColor), toWriteColor);
    if (toWriteColor)
    {
      EXPECT_EQ(aColor, Quantity_Color(Quantity_NOC_WHITE));
    }
    EXPECT_EQ(aRestoredLayers->IsSet(aRestoredParent, TCollection_ExtendedString("0")),
              toWriteLayer);
    const TopoDS_Shape aRestoredShape = aRestoredShapes->GetShape(aRestoredParent);
    ASSERT_FALSE(aRestoredShape.IsNull());
    EXPECT_TRUE(BRepCheck_Analyzer(aRestoredShape).IsValid());
    TopExp_Explorer aSolidExplorer(aRestoredShape, TopAbs_SOLID);
    ASSERT_TRUE(aSolidExplorer.More());
    if (toWriteColor)
    {
      TDF_Label aRestoredChild;
      ASSERT_TRUE(
        aRestoredShapes->FindSubShape(aRestoredParent, aSolidExplorer.Current(), aRestoredChild));
      ASSERT_TRUE(aRestoredColors->GetColor(aRestoredChild, XCAFDoc_ColorSurf, aColor));
      EXPECT_EQ(aColor, Quantity_Color(Quantity_NOC_RED));
    }
    aSolidExplorer.Next();
    EXPECT_FALSE(aSolidExplorer.More());
    TopExp_Explorer aFreeShell(aRestoredShape, TopAbs_SHELL, TopAbs_SOLID);
    ASSERT_TRUE(aFreeShell.More());
    aFreeShell.Next();
    EXPECT_FALSE(aFreeShell.More());
  }
}
