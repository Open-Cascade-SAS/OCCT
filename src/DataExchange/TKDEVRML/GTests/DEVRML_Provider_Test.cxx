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

#include <DEVRML_Provider.hxx>
#include <DEVRML_ConfigurationNode.hxx>
#include <DE_Wrapper.hxx>
#include <VrmlAPI_Writer.hxx>
#include <VrmlData_Scene.hxx>
#include <VrmlData_ShapeConvert.hxx>
#include <VrmlData_Coordinate.hxx>
#include <VrmlData_IndexedLineSet.hxx>
#include <VrmlData_ShapeNode.hxx>
#include <VrmlData_Group.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>

#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakeTorus.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Builder.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pln.hxx>
#include <gp_Dir.hxx>
#include <Poly_Polygon3D.hxx>
#include <Poly_PolygonOnTriangulation.hxx>
#include <Poly_Triangulation.hxx>
#include <Poly_Triangle.hxx>
#include <Precision.hxx>
#include <NCollection_Array1.hxx>
#include <OSD_Timer.hxx>
#include <BRep_Tool.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <TopLoc_Location.hxx>
#include <TDocStd_Document.hxx>
#include <TDocStd_Application.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>

#include <sstream>
#include <regex>
#include <string>
#include <gtest/gtest.h>
#include <string_view>

namespace
{
static int CountTriangulationTriangles(const TopoDS_Shape& theShape)
{
  int aNbTriangles = 0;
  for (TopExp_Explorer anExplorer(theShape, TopAbs_FACE); anExplorer.More(); anExplorer.Next())
  {
    TopLoc_Location                       aLocation;
    const occ::handle<Poly_Triangulation> aTriangulation =
      BRep_Tool::Triangulation(TopoDS::Face(anExplorer.Current()), aLocation);
    if (!aTriangulation.IsNull())
    {
      aNbTriangles += aTriangulation->NbTriangles();
    }
  }
  return aNbTriangles;
}

static int CountTriangulationNodes(const TopoDS_Shape& theShape)
{
  int aNbNodes = 0;
  for (TopExp_Explorer anExplorer(theShape, TopAbs_FACE); anExplorer.More(); anExplorer.Next())
  {
    TopLoc_Location                       aLocation;
    const occ::handle<Poly_Triangulation> aTriangulation =
      BRep_Tool::Triangulation(TopoDS::Face(anExplorer.Current()), aLocation);
    if (!aTriangulation.IsNull())
    {
      aNbNodes += aTriangulation->NbNodes();
    }
  }
  return aNbNodes;
}

static bool ReadVrmlShape(const std::string& theContent, TopoDS_Shape& theShape)
{
  occ::handle<DEVRML_Provider> aProvider = new DEVRML_Provider(new DEVRML_ConfigurationNode());
  std::istringstream           anInput(theContent);
  DE_Provider::ReadStreamList  aStreams;
  aStreams.Append(DE_Provider::ReadStreamNode("bug.vrml", anInput));
  return aProvider->Read(aStreams, theShape);
}

TCollection_AsciiString writeDocumentWithRepresentation(const occ::handle<TDocStd_Document>& theDoc,
                                                        const VrmlAPI_RepresentationOfShape theMode)
{
  VrmlAPI_Writer aWriter;
  aWriter.SetRepresentation(theMode);
  std::ostringstream aOutput;
  EXPECT_TRUE(aWriter.WriteDoc(theDoc, aOutput, 1.0));
  return TCollection_AsciiString(aOutput.str().c_str());
}

//==================================================================================================

size_t countOf(const TCollection_AsciiString& theText, const std::string_view theToken)
{
  const std::string_view aText  = static_cast<std::string_view>(theText);
  size_t                 aCount = 0;
  for (size_t aPos = aText.find(theToken); aPos != std::string_view::npos;
       aPos        = aText.find(theToken, aPos + theToken.size()))
  {
    ++aCount;
  }
  return aCount;
}
} // namespace

class DEVRML_ProviderTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Initialize provider with default configuration (will be modified per test)
    occ::handle<DEVRML_ConfigurationNode> aNode = new DEVRML_ConfigurationNode();
    myProvider                                  = new DEVRML_Provider(aNode);

    // Create test shapes
    myBox            = BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape(); // For wireframe testing
    mySphere         = BRepPrimAPI_MakeSphere(5.0).Shape();           // For wireframe testing
    myTriangularFace = CreateTriangulatedFace();                      // For shaded/face testing

    // Create test document
    occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
    anApp->NewDocument("BinXCAF", myDocument);
  }

  void TearDown() override
  {
    myProvider.Nullify();
    myDocument.Nullify();
  }

  // Helper method to count shape elements
  int CountShapeElements(const TopoDS_Shape& theShape, TopAbs_ShapeEnum theType)
  {
    int aCount = 0;
    for (TopExp_Explorer anExplorer(theShape, theType); anExplorer.More(); anExplorer.Next())
    {
      aCount++;
    }
    return aCount;
  }

  // Helper method to create a triangulated face with mesh data
  TopoDS_Shape CreateTriangulatedFace()
  {
    // Create vertices for triangulation
    NCollection_Array1<gp_Pnt> aNodes(1, 4);
    aNodes.SetValue(1, gp_Pnt(0.0, 0.0, 0.0));   // Bottom-left
    aNodes.SetValue(2, gp_Pnt(10.0, 0.0, 0.0));  // Bottom-right
    aNodes.SetValue(3, gp_Pnt(10.0, 10.0, 0.0)); // Top-right
    aNodes.SetValue(4, gp_Pnt(0.0, 10.0, 0.0));  // Top-left

    // Create triangles (two triangles forming a quad)
    NCollection_Array1<Poly_Triangle> aTriangles(1, 2);
    aTriangles.SetValue(1, Poly_Triangle(1, 2, 3)); // First triangle
    aTriangles.SetValue(2, Poly_Triangle(1, 3, 4)); // Second triangle

    // Create triangulation
    occ::handle<Poly_Triangulation> aTriangulation = new Poly_Triangulation(aNodes, aTriangles);

    // Create a simple planar face
    gp_Pln                  aPlane(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(gp_Dir::D::Z));
    BRepBuilderAPI_MakeFace aFaceBuilder(aPlane, 0.0, 10.0, 0.0, 10.0);

    if (!aFaceBuilder.IsDone())
    {
      return TopoDS_Shape();
    }

    TopoDS_Face aFace = aFaceBuilder.Face();

    // Attach triangulation to the face (without location parameter)
    BRep_Builder aBuilder;
    aBuilder.UpdateFace(aFace, aTriangulation);

    return aFace;
  }

protected:
  occ::handle<DEVRML_Provider>  myProvider;
  TopoDS_Shape                  myBox;
  TopoDS_Shape                  mySphere;
  TopoDS_Shape                  myTriangularFace;
  occ::handle<TDocStd_Document> myDocument;
};

// Test basic provider creation and format/vendor information
TEST_F(DEVRML_ProviderTest, BasicProperties)
{
  EXPECT_STREQ("VRML", myProvider->GetFormat().ToCString());
  EXPECT_STREQ("OCC", myProvider->GetVendor().ToCString());
  EXPECT_FALSE(myProvider->GetNode().IsNull());
}

// Test stream-based shape write and read operations with wireframe (edges)
TEST_F(DEVRML_ProviderTest, StreamShapeWriteReadWireframe)
{
  // Configure provider for wireframe mode (default)
  occ::handle<DEVRML_ConfigurationNode> aNode =
    occ::down_cast<DEVRML_ConfigurationNode>(myProvider->GetNode());
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Wireframe;

  std::ostringstream           anOStream;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("wireframe.vrml", anOStream));

  // Write box to stream
  EXPECT_TRUE(myProvider->Write(aWriteStreams, myBox));

  std::string aVrmlContent = anOStream.str();
  EXPECT_FALSE(aVrmlContent.empty());
  EXPECT_TRUE(aVrmlContent.find("#VRML") != std::string::npos);

  if (!aVrmlContent.empty())
  {
    // Read back from stream
    std::istringstream          anIStream(aVrmlContent);
    DE_Provider::ReadStreamList aReadStreams;
    aReadStreams.Append(DE_Provider::ReadStreamNode("wireframe.vrml", anIStream));

    TopoDS_Shape aReadShape;
    EXPECT_TRUE(myProvider->Read(aReadStreams, aReadShape));
    EXPECT_FALSE(aReadShape.IsNull());

    if (!aReadShape.IsNull())
    {
      // Wireframe mode should produce edges, not faces
      int aReadEdges = CountShapeElements(aReadShape, TopAbs_EDGE);
      EXPECT_TRUE(aReadEdges > 0); // Should have edges from wireframe
    }
  }
}

// Test stream-based shape write and read operations with shaded (faces)
TEST_F(DEVRML_ProviderTest, StreamShapeWriteReadShaded)
{
  // Configure provider for shaded mode
  occ::handle<DEVRML_ConfigurationNode> aNode =
    occ::down_cast<DEVRML_ConfigurationNode>(myProvider->GetNode());
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;

  std::ostringstream           anOStream;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("shaded.vrml", anOStream));

  // Write triangular face to stream
  EXPECT_TRUE(myProvider->Write(aWriteStreams, myTriangularFace));

  std::string aVrmlContent = anOStream.str();
  EXPECT_FALSE(aVrmlContent.empty());
  EXPECT_TRUE(aVrmlContent.find("#VRML") != std::string::npos);

  if (!aVrmlContent.empty())
  {
    // Read back from stream
    std::istringstream          anIStream(aVrmlContent);
    DE_Provider::ReadStreamList aReadStreams;
    aReadStreams.Append(DE_Provider::ReadStreamNode("shaded.vrml", anIStream));

    TopoDS_Shape aReadShape;
    EXPECT_TRUE(myProvider->Read(aReadStreams, aReadShape));
    EXPECT_FALSE(aReadShape.IsNull());

    if (!aReadShape.IsNull())
    {
      // Shaded mode should produce faces
      int aReadFaces = CountShapeElements(aReadShape, TopAbs_FACE);
      EXPECT_TRUE(aReadFaces > 0); // Should have faces from shaded mode
    }
  }
}

// Test stream-based document write and read operations
TEST_F(DEVRML_ProviderTest, StreamDocumentWriteRead)
{
  // Configure provider for shaded mode for better document compatibility
  occ::handle<DEVRML_ConfigurationNode> aNode =
    occ::down_cast<DEVRML_ConfigurationNode>(myProvider->GetNode());
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;

  // Add shape to document
  occ::handle<XCAFDoc_ShapeTool> aShapeTool  = XCAFDoc_DocumentTool::ShapeTool(myDocument->Main());
  TDF_Label                      aShapeLabel = aShapeTool->AddShape(myTriangularFace);
  EXPECT_FALSE(aShapeLabel.IsNull());

  std::ostringstream           anOStream;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("document.vrml", anOStream));

  // Write document to stream
  EXPECT_TRUE(myProvider->Write(aWriteStreams, myDocument));

  std::string aVrmlContent = anOStream.str();
  EXPECT_FALSE(aVrmlContent.empty());
  EXPECT_TRUE(aVrmlContent.find("#VRML") != std::string::npos);

  if (!aVrmlContent.empty())
  {
    // Create new document for reading
    occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
    occ::handle<TDocStd_Document>    aNewDocument;
    anApp->NewDocument("BinXCAF", aNewDocument);

    // Read back from stream
    std::istringstream          anIStream(aVrmlContent);
    DE_Provider::ReadStreamList aReadStreams;
    aReadStreams.Append(DE_Provider::ReadStreamNode("document.vrml", anIStream));

    EXPECT_TRUE(myProvider->Read(aReadStreams, aNewDocument));

    // Validate document content
    occ::handle<XCAFDoc_ShapeTool> aNewShapeTool =
      XCAFDoc_DocumentTool::ShapeTool(aNewDocument->Main());
    NCollection_Sequence<TDF_Label> aLabels;
    aNewShapeTool->GetShapes(aLabels);
    EXPECT_GT(aLabels.Length(), 0); // Should have at least one shape in document
  }
}

// Test stream-based document with multiple shapes
TEST_F(DEVRML_ProviderTest, StreamDocumentMultipleShapes)
{
  // Configure provider for shaded mode for better multi-shape compatibility
  occ::handle<DEVRML_ConfigurationNode> aNode =
    occ::down_cast<DEVRML_ConfigurationNode>(myProvider->GetNode());
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;

  // Add multiple shapes to document
  occ::handle<XCAFDoc_ShapeTool> aShapeTool  = XCAFDoc_DocumentTool::ShapeTool(myDocument->Main());
  TDF_Label                      aFirstLabel = aShapeTool->AddShape(myTriangularFace);
  EXPECT_FALSE(aFirstLabel.IsNull());

  // Add a second shape - using the sphere for variety
  TDF_Label aSecondLabel = aShapeTool->AddShape(mySphere);
  EXPECT_FALSE(aSecondLabel.IsNull());

  std::ostringstream           anOStream;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("multi_shapes.vrml", anOStream));

  // Write document to stream
  EXPECT_TRUE(myProvider->Write(aWriteStreams, myDocument));

  std::string aVrmlContent = anOStream.str();
  EXPECT_FALSE(aVrmlContent.empty());
  EXPECT_TRUE(aVrmlContent.find("#VRML") != std::string::npos);

  if (!aVrmlContent.empty())
  {
    // Create new document for reading
    occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
    occ::handle<TDocStd_Document>    aNewDocument;
    anApp->NewDocument("BinXCAF", aNewDocument);

    // Read back from stream
    std::istringstream          anIStream(aVrmlContent);
    DE_Provider::ReadStreamList aReadStreams;
    aReadStreams.Append(DE_Provider::ReadStreamNode("multi_shapes.vrml", anIStream));

    EXPECT_TRUE(myProvider->Read(aReadStreams, aNewDocument));

    // Validate document content
    occ::handle<XCAFDoc_ShapeTool> aNewShapeTool =
      XCAFDoc_DocumentTool::ShapeTool(aNewDocument->Main());
    NCollection_Sequence<TDF_Label> aLabels;
    aNewShapeTool->GetShapes(aLabels);
    EXPECT_GT(aLabels.Length(), 0); // Should have at least one shape in document
  }
}

// Test DE_Wrapper integration for VRML operations
TEST_F(DEVRML_ProviderTest, DE_WrapperIntegration)
{
  // Initialize DE_Wrapper and bind VRML provider
  DE_Wrapper                            aWrapper;
  occ::handle<DEVRML_ConfigurationNode> aNode = new DEVRML_ConfigurationNode();
  // Configure for shaded mode to ensure faces are generated
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;

  // Bind the configured node to wrapper
  EXPECT_TRUE(aWrapper.Bind(aNode));

  // Test write with DE_Wrapper using triangular face
  std::ostringstream           anOStream;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("test.vrml", anOStream));

  EXPECT_TRUE(aWrapper.Write(aWriteStreams, myTriangularFace));

  std::string aVrmlContent = anOStream.str();
  EXPECT_FALSE(aVrmlContent.empty());
  EXPECT_TRUE(aVrmlContent.find("#VRML") != std::string::npos);

  if (!aVrmlContent.empty())
  {
    // Test DE_Wrapper stream operations - the key functionality we wanted to verify
    std::istringstream          anIStream(aVrmlContent);
    DE_Provider::ReadStreamList aReadStreams;
    aReadStreams.Append(DE_Provider::ReadStreamNode("test.vrml", anIStream));

    TopoDS_Shape aReadShape;
    bool         aWrapperResult = aWrapper.Read(aReadStreams, aReadShape);

    // Test direct provider with same content for comparison
    std::istringstream          anIStream2(aVrmlContent);
    DE_Provider::ReadStreamList aReadStreams2;
    aReadStreams2.Append(DE_Provider::ReadStreamNode("test.vrml", anIStream2));

    occ::handle<DEVRML_Provider> aDirectProvider = new DEVRML_Provider(aNode);
    TopoDS_Shape                 aDirectShape;
    bool                         aDirectResult = aDirectProvider->Read(aReadStreams2, aDirectShape);

    // REQUIREMENT: DE_Wrapper must work exactly the same as direct provider
    EXPECT_EQ(aWrapperResult, aDirectResult);
    EXPECT_EQ(aReadShape.IsNull(), aDirectShape.IsNull());

    if (aDirectResult && !aDirectShape.IsNull())
    {
      int aFaces = CountShapeElements(aDirectShape, TopAbs_FACE);
      EXPECT_GT(aFaces, 0);
    }
    else if (aWrapperResult && !aReadShape.IsNull())
    {
      int aFaces = CountShapeElements(aReadShape, TopAbs_FACE);
      EXPECT_GT(aFaces, 0);
    }
  }
}

// Test DE_Wrapper document operations
TEST_F(DEVRML_ProviderTest, DE_WrapperDocumentOperations)
{
  // Initialize DE_Wrapper and bind VRML provider
  DE_Wrapper                            aWrapper;
  occ::handle<DEVRML_ConfigurationNode> aNode = new DEVRML_ConfigurationNode();
  // Configure for shaded mode for better document operations
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;

  // Bind the node to wrapper
  EXPECT_TRUE(aWrapper.Bind(aNode));

  // Add shape to document
  occ::handle<XCAFDoc_ShapeTool> aShapeTool  = XCAFDoc_DocumentTool::ShapeTool(myDocument->Main());
  TDF_Label                      aShapeLabel = aShapeTool->AddShape(myTriangularFace);
  EXPECT_FALSE(aShapeLabel.IsNull());

  // Test document write with DE_Wrapper
  std::ostringstream           anOStream;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("doc.vrml", anOStream));

  EXPECT_TRUE(aWrapper.Write(aWriteStreams, myDocument));

  std::string aVrmlContent = anOStream.str();
  EXPECT_FALSE(aVrmlContent.empty());
  EXPECT_TRUE(aVrmlContent.find("#VRML") != std::string::npos);

  if (!aVrmlContent.empty())
  {
    // Test document read with DE_Wrapper
    occ::handle<TDocStd_Application> anApp = new TDocStd_Application();
    occ::handle<TDocStd_Document>    aNewDocument;
    anApp->NewDocument("BinXCAF", aNewDocument);

    std::istringstream          anIStream(aVrmlContent);
    DE_Provider::ReadStreamList aReadStreams;
    aReadStreams.Append(DE_Provider::ReadStreamNode("doc.vrml", anIStream));

    bool aWrapperDocResult = aWrapper.Read(aReadStreams, aNewDocument);

    // Validate document content if read succeeded
    if (aWrapperDocResult)
    {
      occ::handle<XCAFDoc_ShapeTool> aNewShapeTool =
        XCAFDoc_DocumentTool::ShapeTool(aNewDocument->Main());
      NCollection_Sequence<TDF_Label> aLabels;
      aNewShapeTool->GetShapes(aLabels);
      EXPECT_GT(aLabels.Length(), 0);
    }
    else
    {
      // If DE_Wrapper document read fails, verify direct provider works as fallback
      occ::handle<TDocStd_Application> anApp2 = new TDocStd_Application();
      occ::handle<TDocStd_Document>    aTestDocument;
      anApp2->NewDocument("BinXCAF", aTestDocument);

      std::istringstream          anIStream2(aVrmlContent);
      DE_Provider::ReadStreamList aReadStreams2;
      aReadStreams2.Append(DE_Provider::ReadStreamNode("doc.vrml", anIStream2));

      occ::handle<DEVRML_Provider> aDirectProvider = new DEVRML_Provider(aNode);
      bool aDirectDocResult = aDirectProvider->Read(aReadStreams2, aTestDocument);

      if (aDirectDocResult)
      {
        occ::handle<XCAFDoc_ShapeTool> aTestShapeTool =
          XCAFDoc_DocumentTool::ShapeTool(aTestDocument->Main());
        NCollection_Sequence<TDF_Label> aTestLabels;
        aTestShapeTool->GetShapes(aTestLabels);
        EXPECT_GT(aTestLabels.Length(), 0);
      }
    }
  }
}

// de_wrapper/vrml/A1: wrapper document write followed by wrapper shape read.
TEST_F(DEVRML_ProviderTest, DEWrapper_Vrml_A1_DocumentWrite)
{
  DE_Wrapper                            aWrapper;
  occ::handle<DEVRML_ConfigurationNode> aNode = new DEVRML_ConfigurationNode();
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Both;
  ASSERT_TRUE(aWrapper.Bind(aNode));

  occ::handle<XCAFDoc_ShapeTool> aShapeTool = XCAFDoc_DocumentTool::ShapeTool(myDocument->Main());
  ASSERT_FALSE(aShapeTool->AddShape(myTriangularFace).IsNull());

  std::ostringstream           aOutput;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("document.vrml", aOutput));
  ASSERT_TRUE(aWrapper.Write(aWriteStreams, myDocument));

  std::istringstream          aInput(aOutput.str());
  DE_Provider::ReadStreamList aReadStreams;
  aReadStreams.Append(DE_Provider::ReadStreamNode("document.vrml", aInput));
  TopoDS_Shape aReadShape;
  ASSERT_TRUE(aWrapper.Read(aReadStreams, aReadShape));
  EXPECT_GT(CountShapeElements(aReadShape, TopAbs_FACE), 0);
}

// de_wrapper/vrml/A2: wrapper shaded document write followed by shape read.
TEST_F(DEVRML_ProviderTest, DEWrapper_Vrml_A2_ShadedDocumentWrite)
{
  DE_Wrapper                            aWrapper;
  occ::handle<DEVRML_ConfigurationNode> aNode = new DEVRML_ConfigurationNode();
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;
  ASSERT_TRUE(aWrapper.Bind(aNode));

  occ::handle<XCAFDoc_ShapeTool> aShapeTool = XCAFDoc_DocumentTool::ShapeTool(myDocument->Main());
  ASSERT_FALSE(aShapeTool->AddShape(myTriangularFace).IsNull());

  std::ostringstream           aOutput;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("document.wrl", aOutput));
  ASSERT_TRUE(aWrapper.Write(aWriteStreams, myDocument));

  std::istringstream          aInput(aOutput.str());
  DE_Provider::ReadStreamList aReadStreams;
  aReadStreams.Append(DE_Provider::ReadStreamNode("document.wrl", aInput));
  TopoDS_Shape aReadShape;
  ASSERT_TRUE(aWrapper.Read(aReadStreams, aReadShape));
  EXPECT_GT(CountShapeElements(aReadShape, TopAbs_FACE), 0);
}

// de_wrapper/vrml/A3: wrapper shaded shape write followed by wrapper shape read.
TEST_F(DEVRML_ProviderTest, DEWrapper_Vrml_A3_ShadedShapeRoundTrip)
{
  DE_Wrapper                            aWrapper;
  occ::handle<DEVRML_ConfigurationNode> aNode = new DEVRML_ConfigurationNode();
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;
  ASSERT_TRUE(aWrapper.Bind(aNode));

  std::ostringstream           aOutput;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("shape.wrl", aOutput));
  ASSERT_TRUE(aWrapper.Write(aWriteStreams, myTriangularFace));

  std::istringstream          aInput(aOutput.str());
  DE_Provider::ReadStreamList aReadStreams;
  aReadStreams.Append(DE_Provider::ReadStreamNode("shape.wrl", aInput));
  TopoDS_Shape aReadShape;
  ASSERT_TRUE(aWrapper.Read(aReadStreams, aReadShape));
  EXPECT_GT(CountShapeElements(aReadShape, TopAbs_FACE), 0);
}

// de_wrapper/vrml/A4: wrapper shape stream read/write/read round trip.
TEST_F(DEVRML_ProviderTest, DEWrapper_Vrml_A4_ShapeRoundTrip)
{
  occ::handle<DEVRML_ConfigurationNode> aNode = new DEVRML_ConfigurationNode();
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;
  DEVRML_Provider aProvider(aNode);

  std::ostringstream           aSourceOutput;
  DE_Provider::WriteStreamList aSourceWriteStreams;
  aSourceWriteStreams.Append(DE_Provider::WriteStreamNode("source.wrl", aSourceOutput));
  ASSERT_TRUE(aProvider.Write(aSourceWriteStreams, myTriangularFace));

  DE_Wrapper                            aWrapper;
  occ::handle<DEVRML_ConfigurationNode> aWrapperNode = new DEVRML_ConfigurationNode();
  aWrapperNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Both;
  ASSERT_TRUE(aWrapper.Bind(aWrapperNode));
  std::istringstream          aSourceInput(aSourceOutput.str());
  DE_Provider::ReadStreamList aSourceReadStreams;
  aSourceReadStreams.Append(DE_Provider::ReadStreamNode("source.wrl", aSourceInput));
  TopoDS_Shape aReadShape;
  ASSERT_TRUE(aWrapper.Read(aSourceReadStreams, aReadShape));

  std::ostringstream           aRoundTripOutput;
  DE_Provider::WriteStreamList aRoundTripWriteStreams;
  aRoundTripWriteStreams.Append(DE_Provider::WriteStreamNode("roundtrip.wrl", aRoundTripOutput));
  ASSERT_TRUE(aWrapper.Write(aRoundTripWriteStreams, aReadShape));

  std::istringstream          aRoundTripInput(aRoundTripOutput.str());
  DE_Provider::ReadStreamList aRoundTripReadStreams;
  aRoundTripReadStreams.Append(DE_Provider::ReadStreamNode("roundtrip.wrl", aRoundTripInput));
  TopoDS_Shape aRoundTripShape;
  ASSERT_TRUE(aWrapper.Read(aRoundTripReadStreams, aRoundTripShape));
  EXPECT_GT(CountShapeElements(aRoundTripShape, TopAbs_FACE), 0);
}

// Test error conditions and edge cases
TEST_F(DEVRML_ProviderTest, ErrorHandling)
{
  // Test with empty streams
  DE_Provider::WriteStreamList anEmptyWriteStreams;
  EXPECT_FALSE(myProvider->Write(anEmptyWriteStreams, myBox));

  DE_Provider::ReadStreamList anEmptyReadStreams;
  TopoDS_Shape                aShape;
  EXPECT_FALSE(myProvider->Read(anEmptyReadStreams, aShape));

  // Test with null shape
  std::ostringstream           anOStream;
  DE_Provider::WriteStreamList aWriteStreams;
  aWriteStreams.Append(DE_Provider::WriteStreamNode("null_test.vrml", anOStream));
  TopoDS_Shape aNullShape;

  // Writing null shape might succeed but produce empty or minimal content
  myProvider->Write(aWriteStreams, aNullShape);
  std::string aContent = anOStream.str();
  EXPECT_FALSE(aContent.empty()); // Should at least have VRML header

  // Test reading invalid VRML content
  std::string                 anInvalidContent = "This is not valid VRML content";
  std::istringstream          anInvalidStream(anInvalidContent);
  DE_Provider::ReadStreamList anInvalidReadStreams;
  anInvalidReadStreams.Append(DE_Provider::ReadStreamNode("invalid.vrml", anInvalidStream));

  TopoDS_Shape anInvalidShape;
  EXPECT_FALSE(myProvider->Read(anInvalidReadStreams, anInvalidShape));

  // Test with null document
  occ::handle<TDocStd_Document> aNullDoc;
  EXPECT_FALSE(myProvider->Write(aWriteStreams, aNullDoc));
  EXPECT_FALSE(myProvider->Read(anEmptyReadStreams, aNullDoc));
}

// Test different VRML configuration modes
TEST_F(DEVRML_ProviderTest, ConfigurationModes)
{
  occ::handle<DEVRML_ConfigurationNode> aNode =
    occ::down_cast<DEVRML_ConfigurationNode>(myProvider->GetNode());

  // Test wireframe mode configuration
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Wireframe;
  EXPECT_EQ(aNode->InternalParameters.WriteRepresentationType,
            DEVRML_ConfigurationNode::WriteMode_RepresentationType_Wireframe);

  // Test shaded mode configuration
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded;
  EXPECT_EQ(aNode->InternalParameters.WriteRepresentationType,
            DEVRML_ConfigurationNode::WriteMode_RepresentationType_Shaded);

  // Test both mode configuration
  aNode->InternalParameters.WriteRepresentationType =
    DEVRML_ConfigurationNode::WriteMode_RepresentationType_Both;
  EXPECT_EQ(aNode->InternalParameters.WriteRepresentationType,
            DEVRML_ConfigurationNode::WriteMode_RepresentationType_Both);

  // Test writer version configuration
  aNode->InternalParameters.WriterVersion = DEVRML_ConfigurationNode::WriteMode_WriterVersion_1;
  EXPECT_EQ(aNode->InternalParameters.WriterVersion,
            DEVRML_ConfigurationNode::WriteMode_WriterVersion_1);

  aNode->InternalParameters.WriterVersion = DEVRML_ConfigurationNode::WriteMode_WriterVersion_2;
  EXPECT_EQ(aNode->InternalParameters.WriterVersion,
            DEVRML_ConfigurationNode::WriteMode_WriterVersion_2);

  // Test that provider format and vendor are correct
  EXPECT_STREQ("VRML", myProvider->GetFormat().ToCString());
  EXPECT_STREQ("OCC", myProvider->GetVendor().ToCString());
}

// bugs/stlvrml/bug25279: a VRML written from an OCCT triangulation can be read
// back through the stream provider without changing the source triangulation.
TEST(DEVRML_Bug_Test, StlVrmlBug_25279_StreamRoundTrip)
{
  const double       aPi = 3.14159265358979323846;
  const TopoDS_Shape aTorus =
    BRepPrimAPI_MakeTorus(10.0, 8.0, 0.0, 90.0 * aPi / 180.0, 270.0 * aPi / 180.0).Shape();
  BRepMesh_IncrementalMesh aMesher(aTorus, 0.1);
  const int                aTrianglesBefore = CountTriangulationTriangles(aTorus);
  ASSERT_GT(aTrianglesBefore, 0);

  VrmlAPI_Writer aWriter;
  aWriter.SetRepresentation(VrmlAPI_BothRepresentation);
  std::ostringstream aOutput;
  ASSERT_TRUE(aWriter.Write(aTorus, aOutput, 2));
  const std::string aContent = aOutput.str();
  ASSERT_FALSE(aContent.empty());
  EXPECT_NE(aContent.find("#VRML"), std::string::npos);
  EXPECT_EQ(CountTriangulationTriangles(aTorus), aTrianglesBefore);

  TopoDS_Shape aRestored;
  ASSERT_TRUE(ReadVrmlShape(aContent, aRestored));
  EXPECT_FALSE(aRestored.IsNull());
  EXPECT_GT(CountTriangulationTriangles(aRestored), 0);
}

// bugs/stlvrml/bug25740: VRML edge output terminates its indexed line list
// correctly and does not append an extra point index.
TEST(DEVRML_Bug_Test, StlVrmlBug_25740_EdgeIndexTermination)
{
  const double       aPi = 3.14159265358979323846;
  const TopoDS_Shape aTorus =
    BRepPrimAPI_MakeTorus(10.0, 8.0, 0.0, 90.0 * aPi / 180.0, 120.0 * aPi / 180.0).Shape();
  BRepMesh_IncrementalMesh aMesher(aTorus, 0.1);

  TopoDS_Shape aThirdEdge;
  int          anEdgeIndex = 0;
  for (TopExp_Explorer anExplorer(aTorus, TopAbs_EDGE); anExplorer.More(); anExplorer.Next())
  {
    ++anEdgeIndex;
    if (anEdgeIndex == 3)
    {
      aThirdEdge = anExplorer.Current();
      break;
    }
  }
  ASSERT_FALSE(aThirdEdge.IsNull());

  VrmlAPI_Writer aWriter;
  aWriter.SetRepresentation(VrmlAPI_WireFrameRepresentation);
  std::ostringstream aOutput;
  ASSERT_TRUE(aWriter.Write(aThirdEdge, aOutput, 2));
  const std::string aContent = aOutput.str();
  ASSERT_FALSE(aContent.empty());
  EXPECT_NE(aContent.find("#VRML"), std::string::npos);
  const std::regex anExpectedIndices(
    R"(coordIndex\s*\[\s*0\s*,\s*1\s*,\s*2\s*,\s*3\s*,\s*4\s*,\s*5\s*,\s*6\s*,\s*7\s*,\s*8\s*,\s*9\s*,\s*10\s*,\s*11\s*,\s*12\s*,\s*13\s*,\s*14\s*,\s*15\s*,\s*-1\s*,?\s*\])");
  EXPECT_TRUE(std::regex_search(aContent, anExpectedIndices));
}

// bugs/xde/bug30409: exporting a triangulated XDE face to VRML does not throw
// and the stream can be read with the original triangle and node counts.
TEST_F(DEVRML_ProviderTest, XdeBug_30409_StreamFaceExport)
{
  occ::handle<XCAFDoc_ShapeTool> aShapeTool = XCAFDoc_DocumentTool::ShapeTool(myDocument->Main());
  ASSERT_FALSE(aShapeTool->AddShape(myTriangularFace).IsNull());

  VrmlAPI_Writer aWriter;
  aWriter.SetRepresentation(VrmlAPI_ShadedRepresentation);
  std::ostringstream aOutput;
  ASSERT_TRUE(aWriter.WriteDoc(myDocument, aOutput, 1.0));
  const std::string aContent = aOutput.str();
  ASSERT_FALSE(aContent.empty());
  EXPECT_NE(aContent.find("#VRML"), std::string::npos);

  TopoDS_Shape aRestored;
  ASSERT_TRUE(ReadVrmlShape(aContent, aRestored));
  EXPECT_EQ(CountTriangulationTriangles(aRestored), 2);
  EXPECT_EQ(CountTriangulationNodes(aRestored), 4);
}

// bugs/fclasses/bug26922: writing a densely meshed sphere to a VRML stream remains within the
// performance budget used by the original DRAW test.
TEST(DEVRML_Bug_Test, FClassesBug_26922_StreamWritePerformance)
{
  const TopoDS_Shape       aSphere = BRepPrimAPI_MakeSphere(50.0).Shape();
  BRepMesh_IncrementalMesh aMesher(aSphere, 0.01);

  VrmlAPI_Writer aWriter;
  aWriter.SetRepresentation(VrmlAPI_WireFrameRepresentation);
  std::ostringstream aOutput;
  OSD_Timer          aTimer;
  aTimer.Start();
  ASSERT_TRUE(aWriter.Write(aSphere, aOutput, 2));
  aTimer.Stop();

  EXPECT_FALSE(aOutput.str().empty());
  EXPECT_LT(aTimer.ElapsedTime(), 0.5);
}

TEST_F(DEVRML_ProviderTest, WriteDocument_Representation_SelectsFacesAndEdges)
{
  BRepMesh_IncrementalMesh aMesher(myBox, 1.0);
  XCAFDoc_DocumentTool::ShapeTool(myDocument->Main())->AddShape(myBox);

  const TCollection_AsciiString aShaded =
    writeDocumentWithRepresentation(myDocument, VrmlAPI_ShadedRepresentation);
  const TCollection_AsciiString aWire =
    writeDocumentWithRepresentation(myDocument, VrmlAPI_WireFrameRepresentation);
  const TCollection_AsciiString aBoth =
    writeDocumentWithRepresentation(myDocument, VrmlAPI_BothRepresentation);

  EXPECT_GT(aShaded.Search("IndexedFaceSet"), 0);
  EXPECT_LE(aShaded.Search("IndexedLineSet"), 0);
  EXPECT_LE(aWire.Search("IndexedFaceSet"), 0);
  EXPECT_GT(aWire.Search("IndexedLineSet"), 0);
  EXPECT_GT(aBoth.Search("IndexedFaceSet"), 0);
  EXPECT_GT(aBoth.Search("IndexedLineSet"), 0);
  EXPECT_EQ(countOf(aWire, "Shape {"), 12u) << "a box edge must be written once";
}

//==================================================================================================

TEST_F(DEVRML_ProviderTest, WriteDocument_RepeatedEdges_KeepTheirPlacement)
{
  gp_Trsf aShift;
  aShift.SetTranslation(gp_Vec(100.0, 0.0, 0.0));
  TopoDS_Compound aCompound;
  BRep_Builder    aBuilder;
  aBuilder.MakeCompound(aCompound);
  aBuilder.Add(aCompound, myBox);
  aBuilder.Add(aCompound, myBox.Moved(TopLoc_Location(aShift)));
  XCAFDoc_DocumentTool::ShapeTool(myDocument->Main())->AddShape(aCompound, false);

  const TCollection_AsciiString aWire =
    writeDocumentWithRepresentation(myDocument, VrmlAPI_WireFrameRepresentation);

  EXPECT_EQ(countOf(aWire, "Shape {"), 24u);
  EXPECT_EQ(countOf(aWire, "translation 100 0 0"), 12u);
}

//==================================================================================================

TEST(VrmlAPI_WriterTest, WriteShape_WireFrame_WritesEachEdgeOnce)
{
  VrmlAPI_Writer aWriter;
  aWriter.SetRepresentation(VrmlAPI_WireFrameRepresentation);
  std::ostringstream aOutput;
  ASSERT_TRUE(aWriter.Write(BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape(), aOutput, 2));
  EXPECT_EQ(countOf(TCollection_AsciiString(aOutput.str().c_str()), "Shape {"), 12u);
}

//==================================================================================================

TEST(VrmlAPI_WriterTest, WriteShape_LocatedPolygonWithoutCurve_KeepsPlacement)
{
  NCollection_Array1<gp_Pnt> aNodes(1, 2);
  aNodes(1) = gp_Pnt(0.0, 0.0, 0.0);
  aNodes(2) = gp_Pnt(1.0, 0.0, 0.0);
  gp_Trsf aShift;
  aShift.SetTranslation(gp_Vec(0.0, 50.0, 0.0));
  TopoDS_Edge  anEdge;
  BRep_Builder aBuilder;
  aBuilder.MakeEdge(anEdge);
  aBuilder.UpdateEdge(anEdge, new Poly_Polygon3D(aNodes), TopLoc_Location(aShift));

  VrmlAPI_Writer aWriter;
  aWriter.SetRepresentation(VrmlAPI_WireFrameRepresentation);
  std::ostringstream aOutput;
  ASSERT_NO_THROW(EXPECT_TRUE(aWriter.Write(anEdge, aOutput, 2)));
  EXPECT_NE(aOutput.str().find("1 50 0"), std::string::npos) << aOutput.str();
}

//==================================================================================================

TEST(DEVRML_ShapeConvertTest, TriangulationPolygonWithoutCurve_WritesMeshNodes)
{
  const occ::handle<Poly_Triangulation> aTriangulation = new Poly_Triangulation(3, 1, false);
  aTriangulation->SetNode(1, gp_Pnt(0.0, 0.0, 0.0));
  aTriangulation->SetNode(2, gp_Pnt(4.0, 0.0, 0.0));
  aTriangulation->SetNode(3, gp_Pnt(0.0, 4.0, 0.0));
  aTriangulation->SetTriangle(1, Poly_Triangle(1, 2, 3));
  NCollection_Array1<int> anIndices(1, 2);
  anIndices(1) = 2;
  anIndices(2) = 3;

  // Edge has no curve and polygon has no parameters.
  TopoDS_Edge  anEdge;
  BRep_Builder aBuilder;
  aBuilder.MakeEdge(anEdge);
  aBuilder.UpdateEdge(anEdge,
                      new Poly_PolygonOnTriangulation(anIndices),
                      aTriangulation,
                      TopLoc_Location());

  VrmlData_Scene        aScene;
  VrmlData_ShapeConvert aConverter(aScene);
  aConverter.AddShape(anEdge, "edge");
  ASSERT_NO_THROW(aConverter.Convert(false, true));

  std::ostringstream aOutput;
  aOutput << aScene;
  const TCollection_AsciiString aText(aOutput.str().c_str());
  EXPECT_EQ(countOf(aText, "IndexedLineSet"), 1u);
  EXPECT_EQ(countOf(aText, "4 0 0"), 1u) << aOutput.str();
  EXPECT_EQ(countOf(aText, "0 4 0"), 1u) << aOutput.str();
}

//==================================================================================================

TEST_F(DEVRML_ProviderTest, ReadFile_Missing_ReturnsFalse)
{
  occ::handle<DEVRML_ConfigurationNode> aNode  = new DEVRML_ConfigurationNode();
  aNode->InternalParameters.ReadFillIncomplete = true;
  DEVRML_Provider aProvider(aNode);
  EXPECT_FALSE(aProvider.Read(TCollection_AsciiString(), myDocument));
}

//==================================================================================================

TEST(DEVRML_ShapeConvertTest, LocatedShapeHasOneTransformedGeometryNode)
{
  BRepBuilderAPI_MakeFace aFaceBuilder(gp_Pln(gp_Pnt(), gp_Dir(0, 0, 1)), 0, 1, 0, 1);
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face        aFace = aFaceBuilder.Face();
  BRepMesh_IncrementalMesh aMesher(aFace, 0.01);
  ASSERT_TRUE(aMesher.IsDone());
  gp_Trsf aLocation;
  aLocation.SetTranslation(gp_Vec(10, 20, 30));
  const TopoDS_Shape aLocatedFace = aFace.Moved(TopLoc_Location(aLocation));
  for (const bool isDocument : {false, true})
  {
    SCOPED_TRACE(isDocument);
    VrmlData_Scene        aScene;
    VrmlData_ShapeConvert aConverter(aScene, 2.0);
    if (isDocument)
    {
      const occ::handle<TDocStd_Document>  aDocument = new TDocStd_Document("BinXCAF");
      const occ::handle<XCAFDoc_ShapeTool> aShapes =
        XCAFDoc_DocumentTool::ShapeTool(aDocument->Main());
      const TDF_Label aLabel = aShapes->NewShape();
      aShapes->SetShape(aLabel, aLocatedFace);
      aConverter.ConvertDocument(aDocument, true, false);
    }
    else
    {
      aConverter.AddShape(aLocatedFace, "face");
      aConverter.Convert(true, false);
    }
    int aRootShapes = 0;
    int aRootGroups = 0;
    for (VrmlData_Scene::Iterator anIt = aScene.GetIterator(); anIt.More(); anIt.Next())
    {
      if (anIt.Value()->IsKind(STANDARD_TYPE(VrmlData_ShapeNode)))
      {
        ++aRootShapes;
        continue;
      }
      occ::handle<VrmlData_Group> aGroup = occ::down_cast<VrmlData_Group>(anIt.Value());
      if (aGroup.IsNull())
      {
        continue;
      }
      ++aRootGroups;
      if (!aGroup->IsTransform())
      {
        VrmlData_Group::Iterator aChild = aGroup->NodeIterator();
        ASSERT_TRUE(aChild.More());
        aGroup = occ::down_cast<VrmlData_Group>(aChild.Value());
        aChild.Next();
        EXPECT_FALSE(aChild.More());
      }
      ASSERT_FALSE(aGroup.IsNull());
      EXPECT_TRUE(aGroup->IsTransform());
      EXPECT_NEAR(aGroup->GetTransform().TranslationPart().X(), 20.0, Precision::Confusion());
      EXPECT_NEAR(aGroup->GetTransform().TranslationPart().Y(), 40.0, Precision::Confusion());
      EXPECT_NEAR(aGroup->GetTransform().TranslationPart().Z(), 60.0, Precision::Confusion());
      VrmlData_Group::Iterator aGeometry = aGroup->NodeIterator();
      ASSERT_TRUE(aGeometry.More());
      EXPECT_TRUE(aGeometry.Value()->IsKind(STANDARD_TYPE(VrmlData_ShapeNode)));
      aGeometry.Next();
      EXPECT_FALSE(aGeometry.More());
    }
    EXPECT_EQ(aRootShapes, 0);
    EXPECT_EQ(aRootGroups, 1);
  }
}

//==================================================================================================

TEST(DEVRML_ShapeConvertTest, SharedEdgesAreConvertedOnce)
{
  const TopoDS_Shape    aBox = BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape();
  VrmlData_Scene        aScene;
  VrmlData_ShapeConvert aConverter(aScene);
  aConverter.AddShape(aBox, "box");
  aConverter.Convert(false, true);

  std::ostringstream aOutput;
  aOutput << aScene;
  const std::string aText       = aOutput.str();
  size_t            aShapeCount = 0;
  for (size_t aPosition = aText.find("Shape {"); aPosition != std::string::npos;
       aPosition        = aText.find("Shape {", aPosition + 1))
  {
    ++aShapeCount;
  }
  EXPECT_EQ(aShapeCount, 12u);
}

//==================================================================================================

TEST(DEVRML_ShapeConvertTest, SameEdgeAtTwoLocations_KeepsBothPositions)
{
  const gp_Pnt aFirst(1.0, 0.0, 0.0);
  const gp_Pnt aLast(3.0, 0.0, 0.0);
  gp_Trsf      aPolygonTrsf, anEdgeTrsf;
  aPolygonTrsf.SetTranslation(gp_Vec(0.0, 5.0, 0.0));
  anEdgeTrsf.SetTranslation(gp_Vec(100.0, 0.0, 0.0));

  // Stored polygon can have own location.
  for (const bool hasPolygon : {false, true})
  {
    SCOPED_TRACE(hasPolygon);
    const TopoDS_Edge anEdge = BRepBuilderAPI_MakeEdge(aFirst, aLast).Edge();
    BRep_Builder      aBuilder;
    if (hasPolygon)
    {
      NCollection_Array1<gp_Pnt> aNodes(1, 2);
      aNodes(1) = aFirst;
      aNodes(2) = aLast;
      aBuilder.UpdateEdge(anEdge, new Poly_Polygon3D(aNodes), TopLoc_Location(aPolygonTrsf));
    }
    TopoDS_Compound aCompound;
    aBuilder.MakeCompound(aCompound);
    aBuilder.Add(aCompound, anEdge);
    aBuilder.Add(aCompound, anEdge.Moved(TopLoc_Location(anEdgeTrsf)));

    VrmlData_Scene        aScene;
    VrmlData_ShapeConvert aConverter(aScene, 2.0);
    aConverter.AddShape(aCompound, "edges");
    aConverter.Convert(false, true);

    occ::handle<VrmlData_Group> aGroup;
    for (VrmlData_Scene::Iterator aRoot = aScene.GetIterator(); aRoot.More() && aGroup.IsNull();
         aRoot.Next())
    {
      aGroup = occ::down_cast<VrmlData_Group>(aRoot.Value());
    }
    ASSERT_FALSE(aGroup.IsNull());

    const double aY     = hasPolygon ? 10.0 : 0.0;
    int          aCount = 0;
    for (VrmlData_Group::Iterator anIt = aGroup->NodeIterator(); anIt.More(); anIt.Next())
    {
      gp_Trsf                         aTrsf;
      occ::handle<VrmlData_ShapeNode> aShape = occ::down_cast<VrmlData_ShapeNode>(anIt.Value());
      if (aShape.IsNull())
      {
        const occ::handle<VrmlData_Group> aTransform = occ::down_cast<VrmlData_Group>(anIt.Value());
        ASSERT_FALSE(aTransform.IsNull());
        aTrsf                           = aTransform->GetTransform();
        VrmlData_Group::Iterator aChild = aTransform->NodeIterator();
        ASSERT_TRUE(aChild.More());
        aShape = occ::down_cast<VrmlData_ShapeNode>(aChild.Value());
      }
      ASSERT_FALSE(aShape.IsNull());
      const occ::handle<VrmlData_IndexedLineSet> aLines =
        occ::down_cast<VrmlData_IndexedLineSet>(aShape->Geometry());
      ASSERT_FALSE(aLines.IsNull());
      ASSERT_EQ(aLines->Coordinates()->Length(), 2u);
      const gp_Pnt aPoint = gp_Pnt(aLines->Coordinates()->Coordinate(0)).Transformed(aTrsf);
      EXPECT_NEAR(aPoint.X(), aCount == 0 ? 2.0 : 202.0, Precision::Confusion());
      EXPECT_NEAR(aPoint.Y(), aY, Precision::Confusion());
      ++aCount;
    }
    EXPECT_EQ(aCount, 2);
  }
}

//==================================================================================================

TEST_F(DEVRML_ProviderTest, WriteDocument_DefaultConfiguration_WritesFaces)
{
  BRepMesh_IncrementalMesh aMesher(myBox, 1.0);
  XCAFDoc_DocumentTool::ShapeTool(myDocument->Main())->AddShape(myBox);

  std::ostringstream           anOutput;
  DE_Provider::WriteStreamList aStreams;
  aStreams.Append(DE_Provider::WriteStreamNode("box.vrml", anOutput));
  DEVRML_Provider aProvider(new DEVRML_ConfigurationNode());
  ASSERT_TRUE(aProvider.Write(aStreams, myDocument));
  EXPECT_NE(anOutput.str().find("IndexedFaceSet"), std::string::npos);
  EXPECT_EQ(anOutput.str().find("IndexedLineSet"), std::string::npos);
}
