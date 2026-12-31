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

#include <TopoDS_Compound.hxx>
#include <BRep_Builder.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_NurbsConvert.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <TopoDS_Wire.hxx>
#include <BRepGProp.hxx>
#include <ChFiDS_ChamfMode.hxx>
#include <ChFiDS_CircSection.hxx>
#include <gp_Pnt.hxx>
#include <GProp_GProps.hxx>
#include <Precision.hxx>
#include <TopLoc_Location.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRep_Tool.hxx>
#include <gp_Ax2.hxx>
#include <NCollection_HArray1.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_IndexedMap.hxx>
#include <NCollection_List.hxx>
#include <Standard_ConstructionError.hxx>
#include <Standard_Failure.hxx>
#include <StdFail_NotDone.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>

#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>

namespace
{
//==================================================================================================

//! Find an edge of theShape that shares no vertex with theEdge.
TopoDS_Edge findDisjointEdge(const TopoDS_Shape& theShape, const TopoDS_Edge& theEdge)
{
  const TopoDS_Vertex aFirst = TopExp::FirstVertex(theEdge);
  const TopoDS_Vertex aLast  = TopExp::LastVertex(theEdge);
  for (TopExp_Explorer anExp(theShape, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const TopoDS_Edge&  anEdge   = TopoDS::Edge(anExp.Current());
    const TopoDS_Vertex aVertex1 = TopExp::FirstVertex(anEdge);
    const TopoDS_Vertex aVertex2 = TopExp::LastVertex(anEdge);
    if (!aVertex1.IsSame(aFirst) && !aVertex1.IsSame(aLast) && !aVertex2.IsSame(aFirst)
        && !aVertex2.IsSame(aLast))
    {
      return anEdge;
    }
  }
  return TopoDS_Edge();
}

//==================================================================================================

// A shape of the input is deleted when it is not in the result and was not modified.
void checkIsDeleted(BRepFilletAPI_MakeChamfer& theBuilder,
                    const TopoDS_Shape&        theInput,
                    int&                       theEdgesInResult,
                    int&                       theVerticesInResult)
{
  theEdgesInResult    = 0;
  theVerticesInResult = 0;
  const TopAbs_ShapeEnum aTypes[] =
    {TopAbs_SOLID, TopAbs_SHELL, TopAbs_FACE, TopAbs_WIRE, TopAbs_EDGE, TopAbs_VERTEX};
  for (const TopAbs_ShapeEnum aType : aTypes)
  {
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aResultShapes, anInputShapes;
    TopExp::MapShapes(theBuilder.Shape(), aType, aResultShapes);
    TopExp::MapShapes(theInput, aType, anInputShapes);
    for (int anIndex = 1; anIndex <= anInputShapes.Extent(); ++anIndex)
    {
      const TopoDS_Shape& aShape     = anInputShapes(anIndex);
      const bool          isInResult = aResultShapes.Contains(aShape);
      const bool          isModified = !theBuilder.Modified(aShape).IsEmpty();
      EXPECT_EQ(theBuilder.IsDeleted(aShape), !isInResult && !isModified)
        << "shape type " << aType << ", index " << anIndex;
      theEdgesInResult += (aType == TopAbs_EDGE && isInResult) ? 1 : 0;
      theVerticesInResult += (aType == TopAbs_VERTEX && isInResult) ? 1 : 0;
    }
  }
}

} // namespace

TEST(BRepFilletAPI_MakeChamferTest, SymmetricChamfer)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(2.0, anEdge);
  const TopoDS_Shape& aResult = aChamfer.Shape();
  ASSERT_TRUE(aChamfer.IsDone());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeChamferTest, AsymmetricChamfer)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    anEdgeFaceMap;
  TopExp::MapShapesAndAncestors(aBox, TopAbs_EDGE, TopAbs_FACE, anEdgeFaceMap);

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());
  const TopoDS_Face& aFace  = TopoDS::Face(anEdgeFaceMap.FindFromKey(anEdge).First());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, 3.0, anEdge, aFace);
  const TopoDS_Shape& aResult = aChamfer.Shape();
  ASSERT_TRUE(aChamfer.IsDone());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeChamferTest, Build_AfterReset_GivesSameShapeAgain)
{
  const TopoDS_Shape        aBox = BRepPrimAPI_MakeBox(20.0, 20.0, 20.0).Shape();
  BRepFilletAPI_MakeChamfer aMaker(aBox);
  const TopExp_Explorer     anExp(aBox, TopAbs_EDGE);
  aMaker.Add(2.0, TopoDS::Edge(anExp.Current()));
  aMaker.Build();
  ASSERT_TRUE(aMaker.IsDone());

  aMaker.Reset();
  aMaker.Build();
  ASSERT_TRUE(aMaker.IsDone());

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces;
  TopExp::MapShapes(aMaker.Shape(), TopAbs_FACE, aFaces);
  EXPECT_EQ(aFaces.Extent(), 7);
  EXPECT_TRUE(BRepCheck_Analyzer(aMaker.Shape()).IsValid());
}

// A contour has no surface data until Build() or Simulate() reaches it, and Reset() clears it.
TEST(BRepFilletAPI_MakeChamferTest, NbSurf_EdgeAddedNeverRun_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, TopoDS::Edge(anExp.Current()));
  ASSERT_EQ(aChamfer.NbContours(), 1);

  EXPECT_EQ(aChamfer.NbSurf(1), 0);
}

TEST(BRepFilletAPI_MakeChamferTest, NbSurf_AfterSimulateThenReset_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, TopoDS::Edge(anExp.Current()));
  aChamfer.Simulate(1);
  ASSERT_EQ(aChamfer.NbSurf(1), 1);

  aChamfer.Reset();
  EXPECT_EQ(aChamfer.NbSurf(1), 0);
}

TEST(BRepFilletAPI_MakeChamferTest, NbSurf_AfterBuildThenReset_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, TopoDS::Edge(anExp.Current()));
  aChamfer.Build();
  ASSERT_TRUE(aChamfer.IsDone());
  ASSERT_EQ(aChamfer.NbSurf(1), 1);

  aChamfer.Reset();
  EXPECT_EQ(aChamfer.NbSurf(1), 0);
}

TEST(BRepFilletAPI_MakeChamferTest, NbSurf_SecondContourNotSimulated_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge anEdge1 = TopoDS::Edge(anExp.Current());
  const TopoDS_Edge anEdge2 = findDisjointEdge(aBox, anEdge1);
  ASSERT_FALSE(anEdge2.IsNull());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, anEdge1);
  aChamfer.Add(1.0, anEdge2);
  ASSERT_EQ(aChamfer.NbContours(), 2);

  aChamfer.Simulate(1);
  ASSERT_EQ(aChamfer.NbSurf(1), 1);
  EXPECT_EQ(aChamfer.NbSurf(2), 0);
}

TEST(BRepFilletAPI_MakeChamferTest, NbSurf_ContourIndexOutOfRange_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, TopoDS::Edge(anExp.Current()));
  ASSERT_EQ(aChamfer.NbContours(), 1);

  EXPECT_EQ(aChamfer.NbSurf(0), 0);
  EXPECT_EQ(aChamfer.NbSurf(2), 0);
  EXPECT_EQ(aChamfer.NbSurf(99), 0);
}

TEST(BRepFilletAPI_MakeChamferTest, NbSurf_AfterSimulate_ReturnsSurfaceCountAndSections)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, TopoDS::Edge(anExp.Current()));
  aChamfer.Simulate(1);

  EXPECT_EQ(aChamfer.NbSurf(1), 1);
  const occ::handle<NCollection_HArray1<ChFiDS_CircSection>> aSections = aChamfer.Sect(1, 1);
  ASSERT_FALSE(aSections.IsNull());
  EXPECT_GT(aSections->Length(), 0);
}

TEST(BRepFilletAPI_MakeChamferTest, NbSurf_AfterBuild_ReturnsSurfaceCount)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, TopoDS::Edge(anExp.Current()));
  aChamfer.Build();
  ASSERT_TRUE(aChamfer.IsDone());

  EXPECT_EQ(aChamfer.NbSurf(1), 1);
}

TEST(BRepFilletAPI_MakeChamferTest, Sect_EdgeAddedNeverRun_ReturnsNull)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(1.0, TopoDS::Edge(anExp.Current()));
  ASSERT_EQ(aChamfer.NbContours(), 1);

  EXPECT_TRUE(aChamfer.Sect(1, 1).IsNull());
}

//==================================================================================================

TEST(BRepFilletAPI_MakeChamferTest, IsDeleted_OneEdge_SurvivingEdgesAndVerticesAreNotDeleted)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeChamfer aBuilder(aBox);
  aBuilder.Add(2.0, anEdge);
  aBuilder.Build();
  ASSERT_TRUE(aBuilder.IsDone());

  int anEdgesInResult   = 0;
  int aVerticesInResult = 0;
  checkIsDeleted(aBuilder, aBox, anEdgesInResult, aVerticesInResult);
  // 7 of the 12 edges and 6 of the 8 vertices of the box are in the result as they were
  EXPECT_EQ(anEdgesInResult, 7);
  EXPECT_EQ(aVerticesInResult, 6);

  // the edge is gone although the face it generated is in the result
  EXPECT_TRUE(aBuilder.IsDeleted(anEdge));
  EXPECT_FALSE(aBuilder.Generated(anEdge).IsEmpty());
}

//==================================================================================================

TEST(BRepFilletAPI_MakeChamferTest, IsDeleted_EveryEdge_MatchesResultAndModified)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  BRepFilletAPI_MakeChamfer aBuilder(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aBuilder.Add(2.0, TopoDS::Edge(anExp.Current()));
  }
  aBuilder.Build();
  ASSERT_TRUE(aBuilder.IsDone());

  int anEdgesInResult   = 0;
  int aVerticesInResult = 0;
  checkIsDeleted(aBuilder, aBox, anEdgesInResult, aVerticesInResult);
}

//==================================================================================================

// Some edges of the notch are left flagged as split with no parts when they are blended.
TEST(BRepFilletAPI_MakeChamferTest, IsDeleted_NotchedBox_BlendedEdgeIsDeleted)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  BRepPrimAPI_MakeBox aCornerMaker(gp_Pnt(10.0, 10.0, 10.0), 10.0, 10.0, 10.0);
  BRepAlgoAPI_Cut     aCut(aBoxMaker.Shape(), aCornerMaker.Shape());
  ASSERT_TRUE(aCut.IsDone());
  const TopoDS_Shape& aNotchedBox = aCut.Shape();

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
  TopExp::MapShapes(aNotchedBox, TopAbs_EDGE, anEdges);
  ASSERT_EQ(anEdges.Extent(), 21);
  for (int anIndex = 1; anIndex <= anEdges.Extent(); ++anIndex)
  {
    SCOPED_TRACE(testing::Message() << "blended edge " << anIndex);
    const TopoDS_Edge anEdge = TopoDS::Edge(anEdges(anIndex));

    BRepFilletAPI_MakeChamfer aBuilder(aNotchedBox);
    aBuilder.Add(2.0, anEdge);
    aBuilder.Build();
    ASSERT_TRUE(aBuilder.IsDone());

    EXPECT_TRUE(aBuilder.IsDeleted(anEdge));
    int anEdgesInResult   = 0;
    int aVerticesInResult = 0;
    checkIsDeleted(aBuilder, aNotchedBox, anEdgesInResult, aVerticesInResult);
  }
}

//==================================================================================================

TEST(BRepFilletAPI_MakeChamferTest, IsDeleted_CompoundInput_UntouchedSolidIsNotDeleted)
{
  BRepPrimAPI_MakeBox aBoxMaker1(20.0, 20.0, 20.0);
  BRepPrimAPI_MakeBox aBoxMaker2(gp_Pnt(40.0, 0.0, 0.0), 20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox1 = aBoxMaker1.Shape();
  const TopoDS_Shape& aBox2 = aBoxMaker2.Shape();

  BRep_Builder    aCompoundBuilder;
  TopoDS_Compound aCompound;
  aCompoundBuilder.MakeCompound(aCompound);
  aCompoundBuilder.Add(aCompound, aBox1);
  aCompoundBuilder.Add(aCompound, aBox2);

  TopExp_Explorer anExp(aBox1, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeChamfer aBuilder(aCompound);
  aBuilder.Add(2.0, TopoDS::Edge(anExp.Current()));
  aBuilder.Build();
  ASSERT_TRUE(aBuilder.IsDone());

  const TopAbs_ShapeEnum aTypes[] = {TopAbs_SOLID, TopAbs_SHELL, TopAbs_WIRE};
  for (const TopAbs_ShapeEnum aType : aTypes)
  {
    TopExp_Explorer anOtherExp(aBox2, aType);
    ASSERT_TRUE(anOtherExp.More());
    EXPECT_FALSE(aBuilder.IsDeleted(anOtherExp.Current())) << "shape type " << aType;
  }
  int anEdgesInResult   = 0;
  int aVerticesInResult = 0;
  checkIsDeleted(aBuilder, aCompound, anEdgesInResult, aVerticesInResult);
}

// Chamfer every edge of a flat 50x50x10 slab with distance 5. The top and
// bottom chamfers of each 50x10 side face (5 + 5) exactly consume the 10 mm
// height, so the intervening side faces must be removed and the opposing
// chamfers must meet cleanly, leaving no degenerate mid edges (issue #1177).
TEST(BRepFilletAPI_MakeChamferTest, Issue1177_ChamferAllEdgesFlatBox_SucceedsWithoutCrash)
{
  BRepPrimAPI_MakeBox aBoxMaker(50.0, 50.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aChamfer.Add(5.0, TopoDS::Edge(anExp.Current()));
  }

  ASSERT_NO_THROW(aChamfer.Build()) << "Chamfer build must not crash";

  EXPECT_TRUE(aChamfer.IsDone())
    << "Chamfering all edges of a 50x50x10 slab with d=5 should succeed (issue #1177)";

  if (!aChamfer.IsDone())
  {
    return;
  }

  const TopoDS_Shape& aResult = aChamfer.Shape();
  ASSERT_FALSE(aResult.IsNull());

  BRepCheck_Analyzer anAnalyzer(aResult, true, false, true);
  EXPECT_TRUE(anAnalyzer.IsValid());

  double aMaxTolerance = 0.0;
  for (TopExp_Explorer aVertexExp(aResult, TopAbs_VERTEX); aVertexExp.More(); aVertexExp.Next())
  {
    aMaxTolerance =
      std::max(aMaxTolerance, BRep_Tool::Tolerance(TopoDS::Vertex(aVertexExp.Current())));
  }
  for (TopExp_Explorer anEdgeExp(aResult, TopAbs_EDGE); anEdgeExp.More(); anEdgeExp.Next())
  {
    aMaxTolerance =
      std::max(aMaxTolerance, BRep_Tool::Tolerance(TopoDS::Edge(anEdgeExp.Current())));
  }
  EXPECT_LE(aMaxTolerance, 1.01e-4)
    << "Chamfer construction must not hide inconsistent edge parameterization with tolerance";
}

TEST(BRepFilletAPI_MakeChamferTest, ChamferMoreFaces)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeChamfer aChamfer(aBox);
  aChamfer.Add(2.0, anEdge);
  const TopoDS_Shape& aResult = aChamfer.Shape();
  ASSERT_TRUE(aChamfer.IsDone());

  int aFaceCount = 0;
  for (TopExp_Explorer aFaceExp(aResult, TopAbs_FACE); aFaceExp.More(); aFaceExp.Next())
  {
    aFaceCount++;
  }
  EXPECT_GT(aFaceCount, 6);
}

// Regression test for issue #1163: chamfer after boolean fusion must not crash
// due to null shapes in IntersectMoreCorner when topology maps carry stale data.
// Edges at vertices shared by 3+ faces are selected to exercise the complex
// corner-processing paths (IntersectMoreCorner / PerformOneCorner).
TEST(BRepFilletAPI_MakeChamferTest, ChamferAfterBooleanFusion)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  gp_Ax2                   anAxis(gp_Pnt(5.0, 0.0, 5.0), gp_Dir(0.0, 1.0, 0.0));
  BRepPrimAPI_MakeCylinder aCylMaker(anAxis, 3.0, 10.0);
  const TopoDS_Shape&      aCyl = aCylMaker.Shape();
  ASSERT_TRUE(aCylMaker.IsDone());

  BRepAlgoAPI_Fuse aFuse(aBox, aCyl);
  ASSERT_TRUE(aFuse.IsDone());
  const TopoDS_Shape& aFused = aFuse.Shape();

  // Build vertex-to-face count map to identify complex vertices (3+ faces).
  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    aVtxFaceMap;
  TopExp::MapShapesAndAncestors(aFused, TopAbs_VERTEX, TopAbs_FACE, aVtxFaceMap);

  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    anEdgeFaceMap;
  TopExp::MapShapesAndAncestors(aFused, TopAbs_EDGE, TopAbs_FACE, anEdgeFaceMap);

  // Select edges at vertices with 3+ adjacent faces (complex topology).
  // The box-cylinder fusion geometry above is deterministic and always produces
  // such edges at the intersection seam, so the assertion below is reliable.
  BRepFilletAPI_MakeChamfer aChamfer(aFused);
  int                       anEdgeCount = 0;
  for (TopExp_Explorer anEdgeExp(aFused, TopAbs_EDGE); anEdgeExp.More() && anEdgeCount < 4;
       anEdgeExp.Next())
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeExp.Current());
    if (!anEdgeFaceMap.Contains(anEdge) || anEdgeFaceMap.FindFromKey(anEdge).IsEmpty())
    {
      continue;
    }

    // Check if any vertex of this edge has 3+ faces.
    bool hasComplexVertex = false;
    for (TopExp_Explorer aVtxExp(anEdge, TopAbs_VERTEX); aVtxExp.More(); aVtxExp.Next())
    {
      if (aVtxFaceMap.Contains(aVtxExp.Current())
          && aVtxFaceMap.FindFromKey(aVtxExp.Current()).Size() >= 3)
      {
        hasComplexVertex = true;
        break;
      }
    }
    if (!hasComplexVertex)
    {
      continue;
    }

    const TopoDS_Face& aFace = TopoDS::Face(anEdgeFaceMap.FindFromKey(anEdge).First());
    aChamfer.Add(0.5, 0.5, anEdge, aFace);
    anEdgeCount++;
  }
  ASSERT_GT(anEdgeCount, 0);

  // Must not crash; may succeed or fail gracefully with IsDone() == false.
  try
  {
    aChamfer.Build();
    if (aChamfer.IsDone())
    {
      BRepCheck_Analyzer anAnalyzer(aChamfer.Shape());
      EXPECT_TRUE(anAnalyzer.IsValid());
    }
  }
  catch (const Standard_Failure&)
  {
    // Exception instead of crash is acceptable.
  }
}

// Regression test for issue #1163: sequential chamfers on the same shape
// must not crash due to stale TShape pointers in internal topology maps.
// Each iteration selects a different edge (by index) and verifies the shape
// topology changes, ensuring that successive operations actually modify the
// topology maps that trigger the bug.
TEST(BRepFilletAPI_MakeChamferTest, SequentialChamferNoCrash)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopoDS_Shape aShape        = aBox;
  int          aPrevEdges    = 0;
  int          aSuccessCount = 0;

  for (int i = 0; i < 3; ++i)
  {
    // Count edges and pick a different one each iteration.
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdgeMap;
    TopExp::MapShapes(aShape, TopAbs_EDGE, anEdgeMap);
    if (anEdgeMap.IsEmpty())
    {
      break;
    }

    // Verify topology actually changed after each successful chamfer.
    if (i > 0 && aPrevEdges > 0)
    {
      EXPECT_NE(anEdgeMap.Extent(), aPrevEdges);
    }
    aPrevEdges = anEdgeMap.Extent();

    // Select edge at different position each iteration to avoid re-chamfering the same edge.
    int                anIdx  = (i * 3 + 1) % anEdgeMap.Extent() + 1;
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeMap(anIdx));

    BRepFilletAPI_MakeChamfer aChamfer(aShape);
    aChamfer.Add(1.0, anEdge);

    try
    {
      aChamfer.Build();
      if (aChamfer.IsDone())
      {
        aShape = aChamfer.Shape();
        aSuccessCount++;
      }
      else
      {
        break;
      }
    }
    catch (const Standard_ConstructionError&)
    {
      // Null-guard from Fix 4 (Arcprolbis) - acceptable graceful failure.
      break;
    }
    catch (const StdFail_NotDone&)
    {
      // Null-guard from Fix 3 (Arcprol) or existing Fv check - acceptable.
      break;
    }
  }
  // Verify at least one chamfer iteration succeeded, ensuring the test
  // meaningfully exercises topology changes rather than trivially passing.
  EXPECT_GE(aSuccessCount, 1);
}

TEST(BRepFilletAPI_MakeChamferTest, PenetrationChamferOnClosedSplineEdge)
{
  double aReferenceVolume = 0.0;
  for (double aRadius : {10.0, std::nextafter(10.0, 0.0)})
  {
    SCOPED_TRACE(aRadius);
    const double aScale    = aRadius / 10.0;
    TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(aRadius, 50.0 * aScale).Shape();
    gp_Trsf      aTransform;
    aTransform.SetTranslation(gp_Vec(1.e-10, 0.0, 0.0));
    aCylinder.Move(TopLoc_Location(aTransform));
    const TopoDS_Shape aBox =
      BRepPrimAPI_MakeBox(gp_Pnt(-20.0 * aScale, -20.0 * aScale, -20.0 * aScale),
                          40.0 * aScale,
                          40.0 * aScale,
                          40.0 * aScale)
        .Shape();
    BRepAlgoAPI_Fuse aFuse(aCylinder, aBox);
    ASSERT_TRUE(aFuse.IsDone());
    BRepBuilderAPI_NurbsConvert aConversion(aFuse.Shape());
    ASSERT_TRUE(aConversion.IsDone());
    const TopoDS_Shape& aShape = aConversion.Shape();
    TopoDS_Face         aFace;
    TopoDS_Edge         anEdge;
    for (TopExp_Explorer aFaceIt(aShape, TopAbs_FACE); aFaceIt.More(); aFaceIt.Next())
    {
      const TopoDS_Face& aCandidateFace = TopoDS::Face(aFaceIt.Current());
      if (!BRepAdaptor_Surface(aCandidateFace).IsUPeriodic())
      {
        continue;
      }
      for (TopExp_Explorer anEdgeIt(aCandidateFace, TopAbs_EDGE); anEdgeIt.More(); anEdgeIt.Next())
      {
        const TopoDS_Edge& aCandidateEdge = TopoDS::Edge(anEdgeIt.Current());
        BRepAdaptor_Curve  aCurve(aCandidateEdge);
        if (aCurve.IsClosed()
            && std::abs(aCurve.Value(aCurve.FirstParameter()).Z() - 20.0 * aScale)
                 <= Precision::Confusion())
        {
          aFace  = aCandidateFace;
          anEdge = aCandidateEdge;
        }
      }
    }
    ASSERT_FALSE(anEdge.IsNull());
    BRepFilletAPI_MakeChamfer aChamfer(aShape);
    aChamfer.SetMode(ChFiDS_ConstThroatWithPenetrationChamfer);
    ASSERT_NO_THROW(aChamfer.Add(aScale, 2.0 * aScale, anEdge, aFace));
    aChamfer.Build();
    ASSERT_TRUE(aChamfer.IsDone());
    const TopoDS_Shape& aResult = aChamfer.Shape();
    EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid());
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces, aSolids;
    TopExp::MapShapes(aResult, TopAbs_FACE, aFaces);
    TopExp::MapShapes(aResult, TopAbs_SOLID, aSolids);
    EXPECT_EQ(aFaces.Extent(), 9);
    EXPECT_EQ(aSolids.Extent(), 1);
    GProp_GProps aProperties;
    BRepGProp::VolumeProperties(aResult, aProperties, 1.e-9);
    if (aRadius == 10.0)
    {
      aReferenceVolume = aProperties.Mass();
    }
    EXPECT_NEAR(aProperties.Mass(), aReferenceVolume, aReferenceVolume * 1.e-7);
    for (TopExp_Explorer anEdgeIt(aResult, TopAbs_EDGE); anEdgeIt.More(); anEdgeIt.Next())
    {
      EXPECT_LE(BRep_Tool::Tolerance(TopoDS::Edge(anEdgeIt.Current())), 1.e-4);
    }
    for (TopExp_Explorer aVertexIt(aResult, TopAbs_VERTEX); aVertexIt.More(); aVertexIt.Next())
    {
      EXPECT_LE(BRep_Tool::Tolerance(TopoDS::Vertex(aVertexIt.Current())), 1.e-4);
    }
  }
}

TEST(BRepFilletAPI_MakeChamferTest, Build_SecondRunOnAllBoxEdges_DoesNotCrash)
{
  const TopoDS_Shape        aBox = BRepPrimAPI_MakeBox(20.0, 20.0, 20.0).Shape();
  BRepFilletAPI_MakeChamfer aChamferMaker(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aChamferMaker.Add(2.0, TopoDS::Edge(anExp.Current()));
  }
  aChamferMaker.Build();
  ASSERT_TRUE(aChamferMaker.IsDone());

  // No Reset() between the two runs.
  ASSERT_NO_THROW(aChamferMaker.Build());
  EXPECT_TRUE(aChamferMaker.IsDone());
}

namespace
{
// Two straight chamfers end on the same 10 mm step. When the first offset
// exceeds 10, both new endpoints must lie beyond the same end of that step.
void checkSteppedChamfers(double theLength, double theAngle1, double theAngle2, bool theReverse)
{
  const gp_Pnt            aPoints[] = {{51.57, -100, 33},
                                       {10, -100, 9},
                                       {0, -100, 9},
                                       {0, -100, 0},
                                       {theLength, -100, 0},
                                       {theLength, -100, 9},
                                       {theLength - 10, -100, 9},
                                       {theLength - 51.57, -100, 33}};
  BRepBuilderAPI_MakeWire aWire;
  TopoDS_Edge             aEdges[8];
  for (int i = 0; i < 8; ++i)
  {
    aWire.Add(BRepBuilderAPI_MakeEdge(aPoints[i], aPoints[(i + 1) % 8]).Edge());
    ASSERT_TRUE(aWire.IsDone());
    aEdges[i] = aWire.Edge();
  }
  TopoDS_Wire aBoundary = aWire.Wire();
  aBoundary.Complement();
  BRepPrimAPI_MakePrism aPrism(BRepBuilderAPI_MakeFace(aBoundary).Face(), gp_Vec(0, 33.4, 0));
  ASSERT_TRUE(aPrism.IsDone());

  const double              aDepth    = 33.3;
  const double              anOffset1 = aDepth * std::tan(theAngle1 * M_PI / 180.0);
  const double              anOffset2 = aDepth * std::tan(theAngle2 * M_PI / 180.0);
  BRepFilletAPI_MakeChamfer aMaker(aPrism.Shape());
  for (int i : {theReverse ? 6 : 4, theReverse ? 4 : 6})
  {
    ASSERT_FALSE(aPrism.Generated(aEdges[i]).IsEmpty());
    const TopoDS_Face aSide = TopoDS::Face(aPrism.Generated(aEdges[i]).First());
    aMaker.Add(aDepth, i == 4 ? anOffset1 : anOffset2, aEdges[i], aSide);
  }
  aMaker.Build();
  ASSERT_TRUE(aMaker.IsDone());
  const TopoDS_Shape& aResult = aMaker.Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aResult).IsValid());
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aSolids;
  TopExp::MapShapes(aResult, TopAbs_SOLID, aSolids);
  EXPECT_EQ(aSolids.Extent(), 1);

  // The sloped edge spans 24 mm vertically. Project the normal offset onto X.
  const double aSlopeLength = aPoints[6].Distance(aPoints[7]);
  const gp_Pnt aStart(theLength - anOffset1, -100, 9);
  const gp_Pnt anEnd(theLength - 10 - anOffset2 * aSlopeLength / 24.0, -100, 9);
  // A surviving original vertex may split the step into two edges.
  bool hasStart = false, hasEnd = false;
  for (TopExp_Explorer anExp(aResult, TopAbs_VERTEX); anExp.More(); anExp.Next())
  {
    const gp_Pnt aPoint = BRep_Tool::Pnt(TopoDS::Vertex(anExp.Current()));
    hasStart |= aPoint.IsEqual(aStart, Precision::Confusion());
    hasEnd |= aPoint.IsEqual(anEnd, Precision::Confusion());
  }
  EXPECT_TRUE(hasStart);
  EXPECT_TRUE(hasEnd);

  // Each chamfer removes a triangular prism. This also detects a skipped cut.
  GProp_GProps aBefore, anAfter;
  BRepGProp::VolumeProperties(aPrism.Shape(), aBefore);
  BRepGProp::VolumeProperties(aResult, anAfter);
  const double aRemoved = 0.5 * aDepth * (9.0 * anOffset1 + aSlopeLength * anOffset2);
  EXPECT_NEAR(aBefore.Mass() - anAfter.Mass(), aRemoved, 1.e-5);
}
} // namespace

TEST(BRepFilletAPI_MakeChamferTest, StepWithinEdge)
{
  checkSteppedChamfers(2569.21, 8.70, 4.37, false);
}

TEST(BRepFilletAPI_MakeChamferTest, StepWithinEdgeReversed)
{
  checkSteppedChamfers(2569.21, 8.70, 4.37, true);
}

TEST(BRepFilletAPI_MakeChamferTest, StepBeyondEdge)
{
  checkSteppedChamfers(1959.71, 29.25, 15.64, false);
}

TEST(BRepFilletAPI_MakeChamferTest, StepBeyondEdgeReversed)
{
  checkSteppedChamfers(1959.71, 29.25, 15.64, true);
}
