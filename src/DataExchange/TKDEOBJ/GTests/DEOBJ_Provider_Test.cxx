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

#include <gp_Pnt.hxx>
#include <DEOBJ_ConfigurationNode.hxx>
#include <DEOBJ_Provider.hxx>
#include <DE_Wrapper.hxx>
#include <BRep_Tool.hxx>
#include <TDocStd_Document.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopLoc_Location.hxx>
#include <TopExp_Explorer.hxx>
#include <Poly_Triangulation.hxx>
#include <XSControl_WorkSession.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <FSD_Base64.hxx>
#include <Image_Texture.hxx>
#include <NCollection_Buffer.hxx>
#include <Standard_ArrayStreamBuffer.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_VisMaterial.hxx>
#include <XCAFDoc_VisMaterialTool.hxx>
#include <NCollection_Sequence.hxx>
#include <TDF_Label.hxx>
#include <OSD_File.hxx>
#include <OSD_Path.hxx>

#include <RWObj_CafReader.hxx>
#include <BRep_Builder.hxx>
#include <TopoDS_Compound.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <UnitsMethods_LengthUnit.hxx>
#include <gtest/gtest.h>

#include <sstream>
#include <cstring>
#include <istream>

namespace
{
const char    THE_MODEL[]    = "mtllib ../materials/paint.mtl\n"
                               "o Triangle\nusemtl Red\n"
                               "v 0 0 0\nv 1 0 0\nv 0 1 0\n"
                               "vt 0 0\nvt 1 0\nvt 0 1\n"
                               "f 1/1 2/2 3/3\n";
const char    THE_MATERIAL[] = "newmtl Red\nKa 0.1 0.2 0.3\nKd 1 0 0\nKs 0.4 0.5 0.6\n"
                               "Ns 250\nd 0.75\nmap_Kd ../images/paint red.png\n";
const uint8_t THE_IMAGE[] = {0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00, 0x0d,
                             0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
                             0x08, 0x04, 0x00, 0x00, 0x00, 0xb5, 0x1c, 0x0c, 0x02, 0x00, 0x00, 0x00,
                             0x0b, 0x49, 0x44, 0x41, 0x54, 0x78, 0xda, 0x63, 0x64, 0x00, 0x01, 0x00,
                             0x00, 0x05, 0x00, 0x01, 0x0d, 0x0a, 0x2d, 0xb4, 0x00, 0x00, 0x00, 0x00,
                             0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82};

//==================================================================================================

occ::handle<DEOBJ_ConfigurationNode> configuration()
{
  occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode();
  aNode->InternalParameters.FileLengthUnit   = 0.001;
  aNode->InternalParameters.FileCS           = RWMesh_CoordinateSystem_Zup;
  aNode->InternalParameters.SystemCS         = RWMesh_CoordinateSystem_Zup;
  return aNode;
}

//==================================================================================================

int triangleCount(const TopoDS_Shape& theShape)
{
  int aCount = 0;
  for (TopExp_Explorer anExp(theShape, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    TopLoc_Location                       aLocation;
    const occ::handle<Poly_Triangulation> aMesh =
      BRep_Tool::Triangulation(TopoDS::Face(anExp.Current()), aLocation);
    if (!aMesh.IsNull())
    {
      aCount += aMesh->NbTriangles();
    }
  }
  return aCount;
}
} // namespace

TEST(DEOBJ_ProviderTest, ReadsMainStreamShapeAndSession)
{
  for (const bool aUseSession : {false, true})
  {
    std::istringstream                         anInput("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    const occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode;
    aNode->InternalParameters.FileCS                 = aNode->InternalParameters.SystemCS;
    aNode->InternalParameters.FileLengthUnit         = 0.001;
    const occ::handle<DE_Provider> aProvider         = new DEOBJ_Provider(aNode);
    EXPECT_TRUE(aNode->IsStreamSupported());
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("triangle.obj", anInput));
    TopoDS_Shape                       aShape;
    occ::handle<XSControl_WorkSession> aSession;
    ASSERT_TRUE(aUseSession ? aProvider->Read(aStreams, aShape, aSession)
                            : aProvider->Read(aStreams, aShape));
    ASSERT_FALSE(aShape.IsNull());
    TopExp_Explorer aFaces(aShape, TopAbs_FACE);
    ASSERT_TRUE(aFaces.More());
    TopLoc_Location                        aLocation;
    const occ::handle<Poly_Triangulation>& aMesh =
      BRep_Tool::Triangulation(TopoDS::Face(aFaces.Current()), aLocation);
    ASSERT_FALSE(aMesh.IsNull());
    EXPECT_EQ(aMesh->NbNodes(), 3);
    EXPECT_EQ(aMesh->NbTriangles(), 1);
    EXPECT_EQ(aMesh->Node(2).Distance(aMesh->Node(1)), 1.0);
    EXPECT_TRUE(aSession.IsNull());
  }
}

//==================================================================================================

TEST(DEOBJ_ProviderTest, ReadsMainStreamDocumentAndWrapper)
{
  for (const bool aUseSession : {false, true})
  {
    std::istringstream          anInput("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("triangle.obj", anInput));
    const occ::handle<DEOBJ_ConfigurationNode> aNode     = new DEOBJ_ConfigurationNode;
    const occ::handle<TDocStd_Document>        aDocument = new TDocStd_Document("BinXCAF");
    const occ::handle<DE_Provider>             aProvider = new DEOBJ_Provider(aNode);
    occ::handle<XSControl_WorkSession>         aSession;
    ASSERT_TRUE(aUseSession ? aProvider->Read(aStreams, aDocument, aSession)
                            : aProvider->Read(aStreams, aDocument));
    EXPECT_GT(aDocument->Main().NbChildren(), 0);
  }

  std::istringstream          anInput("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
  DE_Provider::ReadStreamList aStreams;
  aStreams.Append(DE_Provider::ReadStreamNode("triangle.obj", anInput));
  DE_Wrapper aWrapper;
  ASSERT_TRUE(aWrapper.Bind(new DEOBJ_ConfigurationNode));
  TopoDS_Shape aShape;
  ASSERT_TRUE(aWrapper.Read(aStreams, aShape));
  EXPECT_FALSE(aShape.IsNull());
}

//==================================================================================================

TEST(DEOBJ_ProviderTest, StreamShapeHonorsGroupingOption)
{
  for (const bool aCreateShapes : {false, true})
  {
    std::istringstream                         anInput("v 0 0 0\nv 1 0 0\nv 0 1 0\nv 1 1 0\n"
                                                       "g first\nf 1 2 3\ng second\nf 2 4 3\n");
    const occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode;
    aNode->InternalParameters.ReadCreateShapes       = aCreateShapes;
    DEOBJ_Provider              aProvider(aNode);
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("groups.obj", anInput));
    TopoDS_Shape aShape;
    ASSERT_TRUE(aProvider.Read(aStreams, aShape));
    int aFaceCount = 0;
    for (TopExp_Explorer anExp(aShape, TopAbs_FACE); anExp.More(); anExp.Next())
    {
      ++aFaceCount;
    }
    EXPECT_EQ(aFaceCount, aCreateShapes ? 2 : 1);
  }
}

//==================================================================================================

TEST(DEOBJ_ProviderTest, RejectsInvalidStreamInput)
{
  const occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode;
  DEOBJ_Provider                             aProvider(aNode);
  DE_Provider::ReadStreamList                aStreams;
  TopoDS_Shape                               aShape;
  EXPECT_FALSE(aProvider.Read(aStreams, aShape));
  std::istringstream anInput("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 4\n");
  aStreams.Append(DE_Provider::ReadStreamNode("invalid.obj", anInput));
  EXPECT_FALSE(aProvider.Read(aStreams, aShape));
  EXPECT_TRUE(aShape.IsNull());
  EXPECT_FALSE(aProvider.Read(aStreams, occ::handle<TDocStd_Document>()));
}

//==================================================================================================

TEST(DEOBJ_ProviderTest, FailedStreamReadPreservesExistingShape)
{
  const occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode;
  DEOBJ_Provider                             aProvider(aNode);
  const TopoDS_Shape anOriginal = BRepBuilderAPI_MakeVertex(gp_Pnt(1, 2, 3)).Vertex();
  for (const char* aText : {"", "# no mesh\n", "v 0 0 0\nf 1 2 3\n"})
  {
    std::istringstream          anInput(aText);
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("invalid.obj", anInput));
    TopoDS_Shape aShape = anOriginal;
    EXPECT_FALSE(aProvider.Read(aStreams, aShape));
    EXPECT_TRUE(aShape.IsSame(anOriginal));
  }
  std::istringstream anInput("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
  anInput.setstate(std::ios::failbit);
  DE_Provider::ReadStreamList aStreams;
  aStreams.Append(DE_Provider::ReadStreamNode("invalid.obj", anInput));
  TopoDS_Shape aShape = anOriginal;
  EXPECT_FALSE(aProvider.Read(aStreams, aShape));
  EXPECT_TRUE(aShape.IsSame(anOriginal));
}

//==================================================================================================

TEST(DEOBJ_ProviderTest, InvalidMemoryLimitPreservesExistingShape)
{
  const occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode;
  aNode->InternalParameters.ReadMemoryLimitMiB     = -2;
  DEOBJ_Provider              aProvider(aNode);
  std::istringstream          anInput("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
  DE_Provider::ReadStreamList aStreams;
  aStreams.Append(DE_Provider::ReadStreamNode("triangle.obj", anInput));
  const TopoDS_Shape anOriginal = BRepBuilderAPI_MakeVertex(gp_Pnt(1, 2, 3)).Vertex();
  TopoDS_Shape       aShape     = anOriginal;
  EXPECT_FALSE(aProvider.Read(aStreams, aShape));
  EXPECT_TRUE(aShape.IsSame(anOriginal));
}

//==================================================================================================

TEST(DEOBJ_ProviderTest, NamedMaterialRetainsDiffuseTexture)
{
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  {
    std::istringstream anObj(
      "mtllib ../materials/paint.mtl\nmtllib ../materials/other.mtl\n"
      "v 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl paint\nf 1 2 3\nusemtl other\nf 3 2 1\n");
    std::istringstream aMaterial("newmtl paint\nKd 0.2 0.4 0.6\nmap_Kd ../images/paint.png\n");
    std::istringstream anOtherMaterial(
      "newmtl other\nKd 0.6 0.4 0.2\nmap_Kd ../images/paint.png\n");
    const char* anEncodedImage = "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/"
                                 "x8AAwMCAO+aPzUAAAAASUVORK5CYII=";
    const occ::handle<NCollection_Buffer> anImage =
      FSD_Base64::Decode(anEncodedImage, std::strlen(anEncodedImage));
    ASSERT_FALSE(anImage.IsNull());
    Standard_ArrayStreamBuffer  anImageBuffer(reinterpret_cast<const char*>(anImage->Data()),
                                             anImage->Size());
    std::istream                anImageStream(&anImageBuffer);
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("models/triangle.obj", anObj));
    aStreams.Append(DE_Provider::ReadStreamNode("materials/paint.mtl", aMaterial));
    aStreams.Append(DE_Provider::ReadStreamNode("materials/other.mtl", anOtherMaterial));
    aStreams.Append(DE_Provider::ReadStreamNode("images/paint.png", anImageStream));
    const occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode;
    aNode->InternalParameters.FileCS                 = aNode->InternalParameters.SystemCS;
    aNode->InternalParameters.FileLengthUnit         = 0.001;
    DEOBJ_Provider aProvider(aNode);
    ASSERT_TRUE(aProvider.Read(aStreams, aDocument));
  }
  const occ::handle<XCAFDoc_VisMaterialTool> aTool =
    XCAFDoc_DocumentTool::VisMaterialTool(aDocument->Main());
  NCollection_Sequence<TDF_Label> aMaterials;
  aTool->GetMaterials(aMaterials);
  ASSERT_EQ(aMaterials.Size(), 2u);
  const occ::handle<XCAFDoc_VisMaterial> aMaterial = aTool->GetMaterial(aMaterials.First());
  ASSERT_FALSE(aMaterial.IsNull());
  ASSERT_TRUE(aMaterial->HasCommonMaterial());
  const occ::handle<Image_Texture>& aTexture = aMaterial->CommonMaterial().DiffuseTexture;
  ASSERT_FALSE(aTexture.IsNull());
  EXPECT_TRUE(aTexture->FilePath().IsEmpty());
  ASSERT_FALSE(aTexture->DataBuffer().IsNull());
  EXPECT_EQ(aTexture->DataBuffer()->Size(), 68u);
  const unsigned char aSignature[] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
  EXPECT_EQ(std::memcmp(aTexture->DataBuffer()->Data(), aSignature, sizeof(aSignature)), 0);
  const occ::handle<XCAFDoc_VisMaterial> anOtherMaterial = aTool->GetMaterial(aMaterials.Last());
  ASSERT_FALSE(anOtherMaterial.IsNull());
  ASSERT_TRUE(anOtherMaterial->HasCommonMaterial());
  EXPECT_EQ(anOtherMaterial->CommonMaterial().DiffuseTexture, aTexture);
}

//==================================================================================================

TEST(DEOBJ_ProviderTest, MissingCompanionPreservesExistingShape)
{
  const TopoDS_Shape anOriginal = BRepBuilderAPI_MakeVertex(gp_Pnt(1, 2, 3)).Vertex();
  for (const bool hasMaterial : {false, true})
  {
    SCOPED_TRACE(hasMaterial);
    std::istringstream          anObj("mtllib paint.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    std::istringstream          aMaterial("newmtl paint\nmap_Kd missing.png\n");
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("triangle.obj", anObj));
    aStreams.Append(
      DE_Provider::ReadStreamNode(hasMaterial ? "paint.mtl" : "other.mtl", aMaterial));
    DEOBJ_Provider aProvider(new DEOBJ_ConfigurationNode);
    TopoDS_Shape   aShape = anOriginal;
    EXPECT_FALSE(aProvider.Read(aStreams, aShape));
    EXPECT_TRUE(aShape.IsSame(anOriginal));
  }
}

//==================================================================================================

TEST(DEOBJ_ProviderTest, FileReadPreservesMaterialLookupAndMissingFileHandling)
{
  OSD_File aMaterialFile, anObjFile;
  aMaterialFile.BuildTemporary();
  ASSERT_FALSE(aMaterialFile.Failed());
  anObjFile.BuildTemporary();
  ASSERT_FALSE(anObjFile.Failed());
  const TCollection_AsciiString aMaterialText =
    "newmtl red\nKd 1 0 0\nmap_Kd missing.png\nnewmtl unused\nnewmtl blue\nKd 0 0 1";
  aMaterialFile.Write(aMaterialText, aMaterialText.Length());
  aMaterialFile.Close();
  EXPECT_FALSE(aMaterialFile.Failed());
  OSD_Path aMaterialPath, anObjPath;
  aMaterialFile.Path(aMaterialPath);
  anObjFile.Path(anObjPath);
  TCollection_AsciiString aMaterialName, anObjName, aFolder, aFileName;
  aMaterialPath.SystemName(aMaterialName);
  anObjPath.SystemName(anObjName);
  OSD_Path::FolderAndFileFromPath(aMaterialName, aFolder, aFileName);
  const TCollection_AsciiString anObjText =
    TCollection_AsciiString("mtllib ") + aFileName + "\nmtllib " + aFileName + "\nmtllib "
    + aFileName + ".missing\n"
    + "v 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl red\nf 1 2 3\nusemtl blue\nf 3 2 1\n";
  anObjFile.Write(anObjText, anObjText.Length());
  anObjFile.Close();
  EXPECT_FALSE(anObjFile.Failed());

  DEOBJ_Provider                      aProvider(new DEOBJ_ConfigurationNode());
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  const bool                          isRead    = aProvider.Read(anObjName, aDocument);
  anObjFile.Remove();
  aMaterialFile.Remove();
  ASSERT_TRUE(isRead);

  const occ::handle<XCAFDoc_VisMaterialTool> aTool =
    XCAFDoc_DocumentTool::VisMaterialTool(aDocument->Main());
  NCollection_Sequence<TDF_Label> aMaterials;
  aTool->GetMaterials(aMaterials);
  ASSERT_EQ(aMaterials.Size(), 2u);
  bool hasRed = false, hasBlue = false;
  for (const TDF_Label& aLabel : aMaterials)
  {
    const occ::handle<XCAFDoc_VisMaterial> aMaterial = aTool->GetMaterial(aLabel);
    ASSERT_FALSE(aMaterial.IsNull());
    ASSERT_TRUE(aMaterial->HasCommonMaterial());
    const XCAFDoc_VisMaterialCommon& aCommon = aMaterial->CommonMaterial();
    if (aCommon.DiffuseColor.Red() == 1.0)
    {
      hasRed = true;
      ASSERT_FALSE(aCommon.DiffuseTexture.IsNull());
      EXPECT_EQ(aCommon.DiffuseTexture->FilePath(), aFolder + "missing.png");
      EXPECT_TRUE(aCommon.DiffuseTexture->DataBuffer().IsNull());
    }
    else
    {
      hasBlue = true;
      EXPECT_DOUBLE_EQ(aCommon.DiffuseColor.Blue(), 1.0);
      EXPECT_TRUE(aCommon.DiffuseTexture.IsNull());
    }
  }
  EXPECT_TRUE(hasRed);
  EXPECT_TRUE(hasBlue);
}

//==================================================================================================

TEST(DEOBJ_Provider_Test, NamedStreamsRetainMaterialAndTexture)
{
  const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
  {
    Standard_ArrayStreamBuffer  aModelBuffer(THE_MODEL, sizeof(THE_MODEL) - 1);
    Standard_ArrayStreamBuffer  aMaterialBuffer(THE_MATERIAL, sizeof(THE_MATERIAL) - 1);
    Standard_ArrayStreamBuffer  anImageBuffer(reinterpret_cast<const char*>(THE_IMAGE),
                                             sizeof(THE_IMAGE));
    std::istream                aModelStream(&aModelBuffer);
    std::istream                aMaterialStream(&aMaterialBuffer);
    std::istream                anImageStream(&anImageBuffer);
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("models/triangle.obj", aModelStream));
    aStreams.Append(DE_Provider::ReadStreamNode("images/paint red.png", anImageStream));
    aStreams.Append(DE_Provider::ReadStreamNode("materials/paint.mtl", aMaterialStream));
    const occ::handle<DE_Provider> aProvider = new DEOBJ_Provider(configuration());
    ASSERT_TRUE(aProvider->Read(aStreams, aDocument));
  }
  NCollection_Sequence<TDF_Label>      aRoots;
  const occ::handle<XCAFDoc_ShapeTool> aShapes = XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
  aShapes->GetFreeShapes(aRoots);
  ASSERT_EQ(aRoots.Length(), 1);
  EXPECT_EQ(triangleCount(aShapes->GetShape(aRoots.First())), 1);
  NCollection_Sequence<TDF_Label>            aLabels;
  const occ::handle<XCAFDoc_VisMaterialTool> aMaterials =
    XCAFDoc_DocumentTool::VisMaterialTool(aDocument->Main());
  aMaterials->GetMaterials(aLabels);
  ASSERT_EQ(aLabels.Length(), 1);
  const occ::handle<XCAFDoc_VisMaterial> aMaterial = aMaterials->GetMaterial(aLabels.First());
  ASSERT_FALSE(aMaterial.IsNull());
  const XCAFDoc_VisMaterialCommon& aCommon = aMaterial->CommonMaterial();
  EXPECT_DOUBLE_EQ(aCommon.DiffuseColor.Red(), 1.0);
  EXPECT_DOUBLE_EQ(aCommon.DiffuseColor.Green(), 0.0);
  EXPECT_FLOAT_EQ(aCommon.Shininess, 0.25f);
  EXPECT_FLOAT_EQ(aCommon.Transparency, 0.25f);
  ASSERT_FALSE(aCommon.DiffuseTexture.IsNull());
  EXPECT_TRUE(aCommon.DiffuseTexture->FilePath().IsEmpty());
  ASSERT_FALSE(aCommon.DiffuseTexture->DataBuffer().IsNull());
  ASSERT_EQ(aCommon.DiffuseTexture->DataBuffer()->Size(), sizeof(THE_IMAGE));
  EXPECT_EQ(std::memcmp(aCommon.DiffuseTexture->DataBuffer()->Data(), THE_IMAGE, sizeof(THE_IMAGE)),
            0);
  double aUnit = 0;
  ASSERT_TRUE(
    XCAFDoc_DocumentTool::GetLengthUnit(aDocument, aUnit, UnitsMethods_LengthUnit_Millimeter));
  EXPECT_DOUBLE_EQ(aUnit, 1.0);
}

//==================================================================================================

TEST(DEOBJ_Provider_Test, WrapperSelectsNamedObjStreams)
{
  const char aText[] = "o One\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\ng Two\nf 1 3 2\n";
  Standard_ArrayStreamBuffer  aBuffer(aText, sizeof(aText) - 1);
  std::istream                aStream(&aBuffer);
  DE_Provider::ReadStreamList aStreams;
  aStreams.Append(DE_Provider::ReadStreamNode("models/groups.obj", aStream));
  DE_Wrapper aWrapper;
  ASSERT_TRUE(aWrapper.Bind(configuration()));
  TopoDS_Shape aShape;
  ASSERT_TRUE(aWrapper.Read(aStreams, aShape));
  EXPECT_EQ(triangleCount(aShape), 2);
}

//==================================================================================================

TEST(DEOBJ_Provider_Test, RejectsMissingCompanionsWithoutReplacingShape)
{
  for (const bool hasMaterial : {false, true})
  {
    Standard_ArrayStreamBuffer  aModelBuffer(THE_MODEL, sizeof(THE_MODEL) - 1);
    Standard_ArrayStreamBuffer  aMaterialBuffer(THE_MATERIAL, sizeof(THE_MATERIAL) - 1);
    std::istream                aModelStream(&aModelBuffer);
    std::istream                aMaterialStream(&aMaterialBuffer);
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("models/triangle.obj", aModelStream));
    std::istringstream anUnused;
    aStreams.Append(DE_Provider::ReadStreamNode("unused.txt", anUnused));
    if (hasMaterial)
    {
      aStreams.Append(DE_Provider::ReadStreamNode("materials/paint.mtl", aMaterialStream));
    }
    const occ::handle<DE_Provider> aProvider = new DEOBJ_Provider(configuration());
    TopoDS_Compound                aSentinel;
    BRep_Builder().MakeCompound(aSentinel);
    TopoDS_Shape aShape = aSentinel;
    EXPECT_FALSE(aProvider->Read(aStreams, aShape));
    EXPECT_TRUE(aShape.IsSame(aSentinel));
  }
}

//==================================================================================================

TEST(DEOBJ_Provider_Test, StreamShapeHonorsGroupingAndMemoryUnit)
{
  const char aText[] = "o One\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\ng Two\nf 1 3 2\n";
  const occ::handle<DEOBJ_ConfigurationNode> aNode = configuration();
  aNode->InternalParameters.ReadMemoryLimitMiB     = 1;
  DEOBJ_Provider              aProvider(aNode);
  Standard_ArrayStreamBuffer  aBuffer(aText, sizeof(aText) - 1);
  std::istream                aStream(&aBuffer);
  DE_Provider::ReadStreamList aStreams;
  aStreams.Append(DE_Provider::ReadStreamNode("groups.obj", aStream));
  for (const bool isGrouped : {false, true})
  {
    aNode->InternalParameters.ReadCreateShapes = isGrouped;
    aStream.clear();
    aStream.seekg(0);
    TopoDS_Shape                       aShape;
    occ::handle<XSControl_WorkSession> aSession;
    ASSERT_TRUE(aProvider.Read(aStreams, aShape, aSession));
    EXPECT_TRUE(aSession.IsNull());
    EXPECT_EQ(triangleCount(aShape), 2);
    EXPECT_EQ(aShape.ShapeType(), isGrouped ? TopAbs_COMPOUND : TopAbs_FACE);
  }
  aNode->InternalParameters.ReadMemoryLimitMiB = -2;
  aStream.clear();
  aStream.seekg(0);
  TopoDS_Shape aShape;
  EXPECT_FALSE(aProvider.Read(aStreams, aShape));
}

//==================================================================================================

TEST(DEOBJ_Provider_Test, ReadsLongMaterialAndImageNames)
{
  TCollection_AsciiString aName(300, 'x');
  TCollection_AsciiString aImageName = aName + ".png";
  TCollection_AsciiString aMaterial  = TCollection_AsciiString("newmtl ") + aName
                                      + "\nKd 0 1 0\nmap_Kd ../images/" + aImageName + "\n";
  TCollection_AsciiString aModel = TCollection_AsciiString("mtllib ../materials/paint.mtl\nusemtl ")
                                   + aName + "\nv 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";
  Standard_ArrayStreamBuffer  aModelBuffer(aModel.ToCString(), aModel.Length());
  Standard_ArrayStreamBuffer  aMaterialBuffer(aMaterial.ToCString(), aMaterial.Length());
  Standard_ArrayStreamBuffer  anImageBuffer(reinterpret_cast<const char*>(THE_IMAGE),
                                           sizeof(THE_IMAGE));
  std::istream                aModelStream(&aModelBuffer);
  std::istream                aMaterialStream(&aMaterialBuffer);
  std::istream                anImageStream(&anImageBuffer);
  DE_Provider::ReadStreamList aStreams;
  aStreams.Append(DE_Provider::ReadStreamNode("models/triangle.obj", aModelStream));
  aStreams.Append(DE_Provider::ReadStreamNode("materials/paint.mtl", aMaterialStream));
  aStreams.Append(
    DE_Provider::ReadStreamNode(TCollection_AsciiString("images/") + aImageName, anImageStream));
  const occ::handle<DE_Provider> aProvider = new DEOBJ_Provider(configuration());
  ASSERT_TRUE(aProvider->Read(aStreams, new TDocStd_Document("BinXCAF")));
}

//==================================================================================================

TEST(DEOBJ_Provider_Test, MissingMaterialAfterCompletedGeometryCannotFillPartialDocument)
{
  TCollection_AsciiString aModel("o Completed\nv 0 0 0\nv 1 0 0\nv 0 1 0\n");
  for (int anIndex = 0; anIndex < 200; ++anIndex)
  {
    aModel += "f 1 2 3\n";
  }
  aModel += "o Second\nmtllib missing.mtl\n";
  Standard_ArrayStreamBuffer  aBuffer(aModel.ToCString(), aModel.Length());
  std::istream                aStream(&aBuffer);
  DE_Provider::ReadStreamList aStreams;
  aStreams.Append(DE_Provider::ReadStreamNode("partial.obj", aStream));
  std::istringstream anUnused;
  aStreams.Append(DE_Provider::ReadStreamNode("unused.txt", anUnused));
  const occ::handle<DEOBJ_ConfigurationNode> aNode = configuration();
  aNode->InternalParameters.ReadFillIncomplete     = true;
  const occ::handle<DE_Provider>      aProvider    = new DEOBJ_Provider(aNode);
  const occ::handle<TDocStd_Document> aDocument    = new TDocStd_Document("BinXCAF");
  EXPECT_FALSE(aProvider->Read(aStreams, aDocument));
  NCollection_Sequence<TDF_Label> aRoots;
  XCAFDoc_DocumentTool::ShapeTool(aDocument->Main())->GetFreeShapes(aRoots);
  EXPECT_TRUE(aRoots.IsEmpty());
}

//==================================================================================================

TEST(DEOBJ_Provider_Test, RejectsEmptyInvalidAndDuplicateStreams)
{
  DEOBJ_Provider              aProvider(configuration());
  DE_Provider::ReadStreamList aStreams;
  TopoDS_Shape                aShape;
  EXPECT_FALSE(aProvider.Read(aStreams, aShape));
  const char                 aText[] = "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";
  Standard_ArrayStreamBuffer aBuffer(aText, sizeof(aText) - 1);
  std::istream               aStream(&aBuffer);
  aStreams.Append(DE_Provider::ReadStreamNode("triangle.obj", aStream));
  aStreams.Append(DE_Provider::ReadStreamNode("./triangle.obj", aStream));
  EXPECT_FALSE(aProvider.Read(aStreams, aShape));
  aStreams.Clear();
  aStreams.Append(DE_Provider::ReadStreamNode("triangle.obj", aStream));
  EXPECT_FALSE(aProvider.Read(aStreams, occ::handle<TDocStd_Document>()));
  aStream.setstate(std::ios::badbit);
  EXPECT_FALSE(aProvider.Read(aStreams, aShape));
}

//==================================================================================================

TEST(DEOBJ_Provider_Test, ReusedReaderDoesNotReuseRootsOrDocumentMaterials)
{
  const char      aModel[] = "mtllib color.mtl\nv 0 0 0\nv 1 0 0\nv 0 1 0\nusemtl Color\nf 1 2 3\n";
  RWObj_CafReader aReader;
  for (const char* aMaterial : {"newmtl Color\nKd 1 0 0\n", "newmtl Color\nKd 0 1 0\n"})
  {
    Standard_ArrayStreamBuffer aRootBuffer(aModel, sizeof(aModel) - 1),
      aMaterialBuffer(aMaterial, std::strlen(aMaterial));
    std::istream                aRootInput(&aRootBuffer), aMaterialInput(&aMaterialBuffer);
    DE_Provider::ReadStreamList aStreams;
    aStreams.Append(DE_Provider::ReadStreamNode("main.obj", aRootInput));
    aStreams.Append(DE_Provider::ReadStreamNode("color.mtl", aMaterialInput));
    aReader.SetResourceStreams(aStreams);
    const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
    aReader.SetDocument(aDocument);
    ASSERT_TRUE(aReader.Perform(aRootInput, Message_ProgressRange(), "main.obj"));
    NCollection_Sequence<TDF_Label> aRoots, aMaterials;
    XCAFDoc_DocumentTool::ShapeTool(aDocument->Main())->GetFreeShapes(aRoots);
    ASSERT_EQ(aRoots.Length(), 1);
    const occ::handle<XCAFDoc_VisMaterialTool> aTool =
      XCAFDoc_DocumentTool::VisMaterialTool(aDocument->Main());
    aTool->GetMaterials(aMaterials);
    ASSERT_EQ(aMaterials.Length(), 1);
    const XCAFDoc_VisMaterialCommon& aCommon =
      aTool->GetMaterial(aMaterials.First())->CommonMaterial();
    EXPECT_NEAR(aCommon.DiffuseColor.Green(),
                std::strstr(aMaterial, "0 1 0") != nullptr ? 1.0 : 0.0,
                1.0e-7);
  }
}
