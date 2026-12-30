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

#include <RWObj_TriangulationReader.hxx>
#include <NCollection_LinearVector.hxx>
#include <DEOBJ_ConfigurationNode.hxx>
#include <DEOBJ_Provider.hxx>
#include <BRep_Builder.hxx>
#include <TopoDS_Compound.hxx>
#include <OSD_File.hxx>
#include <OSD_Path.hxx>
#include <TDocStd_Document.hxx>
#include <TDF_Label.hxx>
#include <NCollection_Sequence.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>

#include <gtest/gtest.h>

#include <sstream>
#include <limits>

namespace
{
class TrackingReader : public RWObj_TriangulationReader
{
public:
  const NCollection_LinearVector<TCollection_AsciiString>& Groups() const { return myGroups; }

protected:
  bool addMesh(const RWObj_SubMesh& theMesh, const RWObj_SubMeshReason theReason) override
  {
    if (theReason == RWObj_SubMeshReason_NewGroup)
    {
      myGroups.Append(theMesh.Group);
    }
    return RWObj_TriangulationReader::addMesh(theMesh, theReason);
  }

private:
  NCollection_LinearVector<TCollection_AsciiString> myGroups;
};
} // namespace

TEST(RWObj_ReaderTest, ReportsInvalidFaceIndices)
{
  for (const char* aFace : {"f 1 2 4\n", "f 0 2 3\n", "f -4 -2 -1\n"})
  {
    const TCollection_AsciiString aText =
      TCollection_AsciiString("v 0 0 0\nv 1 0 0\nv 0 1 0\n") + aFace;
    std::istringstream        anInput(aText.ToCString());
    RWObj_TriangulationReader aReader;
    EXPECT_FALSE(aReader.Read(anInput, "invalid.obj", Message_ProgressRange()));
  }
}

//==================================================================================================

TEST(RWObj_ReaderTest, ReadsIndentedCommands)
{
  std::istringstream anInput(" \t# comment\n  v 0 0 0\n\tv 1 0 0\n v 0 1 0\n \tf -3 -2 -1\n");
  RWObj_TriangulationReader aReader;
  ASSERT_TRUE(aReader.Read(anInput, "indented.obj", Message_ProgressRange()));
  EXPECT_FALSE(aReader.ResultShape().IsNull());
  EXPECT_EQ(aReader.NbProbeNodes(), 3);
  EXPECT_EQ(aReader.NbProbeElems(), 1);
}

//==================================================================================================

TEST(RWObj_ReaderTest, ConvertsMemoryLimitMiB)
{
  RWObj_TriangulationReader aReader;
  ASSERT_TRUE(aReader.SetMemoryLimitMiB(-1));
  EXPECT_EQ(aReader.MemoryLimit(), std::numeric_limits<size_t>::max());
  ASSERT_TRUE(aReader.SetMemoryLimitMiB(0));
  EXPECT_EQ(aReader.MemoryLimit(), size_t(0));
  constexpr size_t aMiB = 1024 * 1024;
  for (const int aLimit : {1, 2047, 2048, 4095})
  {
    ASSERT_TRUE(aReader.SetMemoryLimitMiB(aLimit));
    EXPECT_EQ(aReader.MemoryLimit(), size_t(aLimit) * aMiB);
  }
  const int  aLargestLimit = std::numeric_limits<int>::max();
  const bool aFits         = size_t(aLargestLimit) <= std::numeric_limits<size_t>::max() / aMiB;
  EXPECT_EQ(aReader.SetMemoryLimitMiB(aLargestLimit), aFits);
  if (aFits)
  {
    EXPECT_EQ(aReader.MemoryLimit(), size_t(aLargestLimit) * aMiB);
  }
  const size_t aPrevious = aReader.MemoryLimit();
  EXPECT_FALSE(aReader.SetMemoryLimitMiB(-2));
  EXPECT_EQ(aReader.MemoryLimit(), aPrevious);
}

TEST(RWObj_ReaderTest, IgnoresIncompleteCommands)
{
  for (const char* aContent :
       {"f", "f ", "v", "v ", "vn", "vt", "g", "s", "o", "mtllib", "mtllib ", "usemtl"})
  {
    std::istringstream        anInput(aContent);
    RWObj_TriangulationReader aReader;
    EXPECT_TRUE(aReader.Read(anInput, "minimal.obj", Message_ProgressRange()));
    EXPECT_TRUE(aReader.ResultShape().IsNull());
  }
}

TEST(RWObj_ReaderTest, ParsesCompleteCommands)
{
  std::istringstream        anInput("v 0 0 0\n"
                                    "v 1 0 0\n"
                                    "v 0 1 0\n"
                                    "f 1 2 3\n");
  RWObj_TriangulationReader aReader;
  ASSERT_TRUE(aReader.Read(anInput, "triangle.obj", Message_ProgressRange()));
  EXPECT_FALSE(aReader.ResultShape().IsNull());
}

TEST(RWObj_ReaderTest, ProcessesEmptyGroupName)
{
  std::istringstream anInput("g named\ng \n");
  TrackingReader     aReader;
  ASSERT_TRUE(aReader.Read(anInput, "groups.obj", Message_ProgressRange()));
  ASSERT_EQ(aReader.Groups().Size(), 2u);
  EXPECT_TRUE(aReader.Groups().Value(0).IsEmpty());
  EXPECT_EQ(aReader.Groups().Value(1), "named");
}

TEST(RWObj_ReaderTest, ParsesFinalLineWithoutNewline)
{
  std::istringstream        anInput("v 0 0 0\n"
                                    "v 1 0 0\n"
                                    "v 0 1 0\n"
                                    "f 1 2 3");
  RWObj_TriangulationReader aReader;
  ASSERT_TRUE(aReader.Read(anInput, "triangle.obj", Message_ProgressRange()));
  EXPECT_FALSE(aReader.ResultShape().IsNull());
}

//==================================================================================================

TEST(RWObj_ReaderTest, ProviderRejectsInvalidIndicesWithoutReplacingOutput)
{
  OSD_File aFile;
  aFile.BuildTemporary();
  ASSERT_FALSE(aFile.Failed());
  const TCollection_AsciiString aContent("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 4\n");
  aFile.Write(aContent, aContent.Length());
  aFile.Close();
  EXPECT_FALSE(aFile.Failed());
  OSD_Path aPath;
  aFile.Path(aPath);
  TCollection_AsciiString aFileName;
  aPath.SystemName(aFileName);

  const occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode;
  aNode->InternalParameters.ReadFillIncomplete     = false;
  DEOBJ_Provider  aProvider(aNode);
  TopoDS_Compound aSentinel;
  BRep_Builder().MakeCompound(aSentinel);
  TopoDS_Shape aResult = aSentinel;
  EXPECT_FALSE(aProvider.Read(aFileName, aResult, Message_ProgressRange()));
  EXPECT_TRUE(aResult.IsSame(aSentinel));
  aFile.Remove();
}

//==================================================================================================

TEST(RWObj_ReaderTest, ProviderHonorsIncompleteDocumentPolicy)
{
  // More than 100 triangles exercise partial-import threshold of native reader.
  std::ostringstream anObj;
  for (int aY = 0; aY <= 10; ++aY)
  {
    for (int aX = 0; aX <= 10; ++aX)
    {
      anObj << "v " << aX << " " << aY << " 0\n";
    }
  }
  for (int aY = 0; aY < 10; ++aY)
  {
    for (int aX = 0; aX < 10; ++aX)
    {
      const int aNode = aY * 11 + aX + 1;
      anObj << "f " << aNode << " " << aNode + 1 << " " << aNode + 12 << " " << aNode + 11 << "\n";
    }
  }
  anObj << "f 1 2 99999\n";
  OSD_File aFile;
  aFile.BuildTemporary();
  ASSERT_FALSE(aFile.Failed());
  const TCollection_AsciiString aContent(anObj.str().c_str());
  aFile.Write(aContent, aContent.Length());
  aFile.Close();
  EXPECT_FALSE(aFile.Failed());
  OSD_Path aPath;
  aFile.Path(aPath);
  TCollection_AsciiString aFileName;
  aPath.SystemName(aFileName);
  for (const bool toFillIncomplete : {false, true})
  {
    SCOPED_TRACE(toFillIncomplete);
    const occ::handle<DEOBJ_ConfigurationNode> aNode = new DEOBJ_ConfigurationNode;
    aNode->InternalParameters.ReadFillIncomplete     = toFillIncomplete;
    DEOBJ_Provider                      aProvider(aNode);
    const occ::handle<TDocStd_Document> aDocument = new TDocStd_Document("BinXCAF");
    EXPECT_EQ(aProvider.Read(aFileName, aDocument, Message_ProgressRange()), toFillIncomplete);
    NCollection_Sequence<TDF_Label> aRoots;
    XCAFDoc_DocumentTool::ShapeTool(aDocument->Main())->GetFreeShapes(aRoots);
    EXPECT_EQ(aRoots.Length(), toFillIncomplete ? 1 : 0);
  }
  aFile.Remove();
}
