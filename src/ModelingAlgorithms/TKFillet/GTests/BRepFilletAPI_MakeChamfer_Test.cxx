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
#include <BRepAlgoAPI_Check.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_NurbsConvert.hxx>
#include <BRepGProp.hxx>
#include <ChFiDS_ChamfMode.hxx>
#include <ChFiDS_CircSection.hxx>
#include <gp.hxx>
#include <gp_Pnt.hxx>
#include <GProp_GProps.hxx>
#include <Precision.hxx>
#include <TopLoc_Location.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrim_Direction.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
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
//! Finds the two top edges of a 10mm cube that run along X, theFront at Y = 0 and theBack at
//! Y = 10
void findOpposingTopEdges(BRepPrimAPI_MakeBox& theBoxMaker,
                          TopoDS_Edge&         theFront,
                          TopoDS_Edge&         theBack)
{
  for (TopExp_Explorer anExp(theBoxMaker.TopFace(), TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());
    const gp_Pnt       aFirst = BRep_Tool::Pnt(TopExp::FirstVertex(anEdge));
    const gp_Pnt       aLast  = BRep_Tool::Pnt(TopExp::LastVertex(anEdge));
    if (std::abs(aFirst.Y() - aLast.Y()) > Precision::Confusion())
    {
      continue;
    }
    (aFirst.Y() < Precision::Confusion() ? theFront : theBack) = anEdge;
  }
  ASSERT_FALSE(theFront.IsNull());
  ASSERT_FALSE(theBack.IsNull());
}

//! Chamfers the two top edges of a 10mm cube that run along X, the front one with distance
//! theFrontDist and the back one with theBackDist, both symmetric
void chamferOpposingTopEdges(BRepFilletAPI_MakeChamfer& theChamfer,
                             BRepPrimAPI_MakeBox&       theBoxMaker,
                             const double               theFrontDist,
                             const double               theBackDist)
{
  TopoDS_Edge aFront, aBack;
  findOpposingTopEdges(theBoxMaker, aFront, aBack);
  theChamfer.Add(theFrontDist, aFront);
  theChamfer.Add(theBackDist, aBack);
}

void checkOpposingChamfersResult(BRepFilletAPI_MakeChamfer& theChamfer, const double theVolume)
{
  const TopoDS_Shape& aResult = theChamfer.Shape();
  ASSERT_FALSE(aResult.IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aResult, true, false, true).IsValid());

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aSolids;
  TopExp::MapShapes(aResult, TopAbs_SOLID, aSolids);
  EXPECT_EQ(aSolids.Extent(), 1);

  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aResult, aProps);
  EXPECT_NEAR(aProps.Mass(), theVolume, 1.e-6);
}
} // namespace

// Chamfers of distance 5 on the two opposite top edges of a 10mm cube meet in a ridge along
// the middle of the top face, which disappears. On each side face the two end caps join at
// the ridge end at a right angle (issue #1177)
TEST(BRepFilletAPI_MakeChamferTest, Issue1177_OpposingChamfersMeetInRidge)
{
  BRepPrimAPI_MakeBox       aBoxMaker(10.0, 10.0, 10.0);
  BRepFilletAPI_MakeChamfer aChamfer(aBoxMaker.Shape());
  chamferOpposingTopEdges(aChamfer, aBoxMaker, 5.0, 5.0);

  ASSERT_NO_THROW(aChamfer.Build());
  ASSERT_TRUE(aChamfer.IsDone());
  checkOpposingChamfersResult(aChamfer, 1000.0 - 10.0 * (25.0 + 25.0) / 2.0);

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces;
  TopExp::MapShapes(aChamfer.Shape(), TopAbs_FACE, aFaces);
  // The top face is gone: 5 box faces and 2 chamfers
  EXPECT_EQ(aFaces.Extent(), 7);
}

// Distance-angle chamfers, 5 on the top face at 30 and 60 degrees, so the side faces are cut
// to depths 5 tan 30 and 5 tan 60
TEST(BRepFilletAPI_MakeChamferTest, Issue1177_OpposingChamfersMeetInRidge_DistAngle)
{
  BRepPrimAPI_MakeBox       aBoxMaker(10.0, 10.0, 10.0);
  BRepFilletAPI_MakeChamfer aChamfer(aBoxMaker.Shape());
  TopoDS_Edge               aFront, aBack;
  findOpposingTopEdges(aBoxMaker, aFront, aBack);
  aChamfer.AddDA(5.0, M_PI / 6.0, aFront, aBoxMaker.TopFace());
  aChamfer.AddDA(5.0, M_PI / 3.0, aBack, aBoxMaker.TopFace());

  ASSERT_NO_THROW(aChamfer.Build());
  ASSERT_TRUE(aChamfer.IsDone());
  checkOpposingChamfersResult(
    aChamfer,
    1000.0 - 10.0 * 25.0 * (std::tan(M_PI / 6.0) + std::tan(M_PI / 3.0)) / 2.0);
}

// Two-distance chamfers, 5 on the top face and 3 and 7 down the side faces. The ridge is still
// in the middle, but the two chamfers slope differently
TEST(BRepFilletAPI_MakeChamferTest, Issue1177_OpposingChamfersMeetInRidge_TwoDistances)
{
  BRepPrimAPI_MakeBox       aBoxMaker(10.0, 10.0, 10.0);
  BRepFilletAPI_MakeChamfer aChamfer(aBoxMaker.Shape());
  TopoDS_Edge               aFront, aBack;
  findOpposingTopEdges(aBoxMaker, aFront, aBack);
  aChamfer.Add(5.0, 3.0, aFront, aBoxMaker.TopFace());
  aChamfer.Add(5.0, 7.0, aBack, aBoxMaker.TopFace());

  ASSERT_NO_THROW(aChamfer.Build());
  ASSERT_TRUE(aChamfer.IsDone());
  checkOpposingChamfersResult(aChamfer, 1000.0 - 10.0 * (15.0 + 35.0) / 2.0);
}

// Distances 3 and 7 add up to the width of the top face, so the chamfers meet in a ridge off
// the middle and the end caps on each side face join at an acute and an obtuse angle
TEST(BRepFilletAPI_MakeChamferTest, Issue1177_OpposingChamfersMeetInRidge_Asymmetric)
{
  BRepPrimAPI_MakeBox       aBoxMaker(10.0, 10.0, 10.0);
  BRepFilletAPI_MakeChamfer aChamfer(aBoxMaker.Shape());
  chamferOpposingTopEdges(aChamfer, aBoxMaker, 3.0, 7.0);

  ASSERT_NO_THROW(aChamfer.Build());
  ASSERT_TRUE(aChamfer.IsDone());
  checkOpposingChamfersResult(aChamfer, 1000.0 - 10.0 * (9.0 + 49.0) / 2.0);
}

// Distances 6 and 6 overlap on the top face: the end caps cross inside both curves, which
// joining their ends does not resolve. The builder must refuse, or build a valid solid cut by
// both chamfer planes, which meet at height 9
TEST(BRepFilletAPI_MakeChamferTest, Issue1177_OpposingChamfersOverlap_NotJoined)
{
  BRepPrimAPI_MakeBox       aBoxMaker(10.0, 10.0, 10.0);
  BRepFilletAPI_MakeChamfer aChamfer(aBoxMaker.Shape());
  chamferOpposingTopEdges(aChamfer, aBoxMaker, 6.0, 6.0);

  try
  {
    aChamfer.Build();
  }
  catch (const Standard_Failure&)
  {
    return;
  }
  if (aChamfer.IsDone())
  {
    checkOpposingChamfersResult(aChamfer, 1000.0 - 10.0 * (18.0 + 18.0 - 1.0));
  }
}

// FreeCAD #33956. The x=0, z=10 edge runs along Y. The chamfer reaches
// the hole at 8 mm and covers it completely beyond 16 mm.
static void checkChamferOverHole(const double  theWidth,
                                 const gp_Dir& theSeam,
                                 const int     theNbArcs,
                                 const bool    theSecondHole = false)
{
  SCOPED_TRACE(theWidth);
  BRepPrimAPI_MakeBox aBox(40., 30., 10.);
  const gp_Ax2        anAxis(gp_Pnt(12., 15., -1.), gp::DZ(), theSeam);
  BRepAlgoAPI_Cut     aCut(aBox.Shape(), BRepPrimAPI_MakeCylinder(anAxis, 4., 12.).Shape());
  ASSERT_TRUE(aCut.IsDone());
  TopoDS_Shape aStock = aCut.Shape();
  TopoDS_Face  aWall;
  for (TopExp_Explorer anExp(aStock, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face& aFace = TopoDS::Face(anExp.Current());
    if (BRepAdaptor_Surface(aFace).GetType() == GeomAbs_Cylinder)
    {
      aWall = aFace;
      break;
    }
  }
  ASSERT_FALSE(aWall.IsNull());
  if (theSecondHole)
  {
    const gp_Ax2    aSecond(gp_Pnt(6., 5., -1.), gp::DZ());
    BRepAlgoAPI_Cut aDrill(aStock, BRepPrimAPI_MakeCylinder(aSecond, 2., 12.).Shape());
    ASSERT_TRUE(aDrill.IsDone());
    aStock = aDrill.Shape();
  }
  const TopoDS_Face aSide  = aBox.BackFace();
  const TopoDS_Edge anEdge = aBox.Wedge().Edge(BRepPrim_XMin, BRepPrim_ZMax);
  ASSERT_FALSE(anEdge.IsNull());
  BRepFilletAPI_MakeChamfer aChamfer(aStock);
  aChamfer.Add(9., theWidth, anEdge, aSide);
  aChamfer.Build();
  ASSERT_TRUE(aChamfer.IsDone());
  const TopoDS_Shape& aResult = aChamfer.Shape();
  EXPECT_TRUE(BRepCheck_Analyzer(aResult, true, false, true).IsValid());
  EXPECT_TRUE(BRepAlgoAPI_Check(aResult).IsValid());
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aSolids, aShells;
  TopExp::MapShapes(aResult, TopAbs_SOLID, aSolids);
  TopExp::MapShapes(aResult, TopAbs_SHELL, aShells);
  EXPECT_EQ(aSolids.Extent(), 1);
  ASSERT_EQ(aShells.Extent(), 1);
  EXPECT_TRUE(BRep_Tool::IsClosed(aShells(1)));

  // At width 12 the rail bisects the opening. The overlap volume equals
  // the slope times the first moment of the half disk, 2*r^3/3.
  double aHoleVolume = 16. * M_PI * 10.;
  if (theWidth == 12.)
  {
    aHoleVolume -= (9. / 12.) * (2. * 64. / 3.);
  }
  else if (theWidth > 16.)
  {
    aHoleVolume = 16. * M_PI * (1. + 9. * 12. / theWidth);
  }
  if (theSecondHole)
  {
    aHoleVolume += 4. * M_PI * (1. + 9. * 6. / theWidth);
  }
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aResult, aProps, 1.e-9);
  EXPECT_NEAR(aProps.Mass(), 12000. - 30. * 9. * theWidth / 2. - aHoleVolume, 1.e-5);
  ASSERT_EQ(aChamfer.Modified(aWall).Extent(), theNbArcs ? 1 : 0);
  if (theNbArcs)
  {
    const TopoDS_Shape aNewWall = aChamfer.Modified(aWall).First();
    ASSERT_EQ(aChamfer.Generated(anEdge).Extent(), 1);
    const TopoDS_Shape aPatch = aChamfer.Generated(anEdge).First();
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aWallEdges;
    TopExp::MapShapes(aNewWall, TopAbs_EDGE, aWallEdges);
    int aShared = 0;
    for (TopExp_Explorer anExp(aPatch, TopAbs_EDGE); anExp.More(); anExp.Next())
    {
      if (aWallEdges.Contains(anExp.Current()))
      {
        ++aShared;
        EXPECT_EQ(BRepAdaptor_Curve(TopoDS::Edge(anExp.Current())).GetType(), GeomAbs_Ellipse);
        EXPECT_EQ(BRep_Tool::IsClosed(anExp.Current()), theWidth > 16.);
      }
    }
    EXPECT_EQ(aShared, theNbArcs);
  }
}

TEST(BRepFilletAPI_MakeChamferTest, PlanarChamferOverCylindricalHole)
{
  checkChamferOverHole(7.9, gp::DX(), 0);
  checkChamferOverHole(19., gp::DX(), 1);
  checkChamferOverHole(20., gp::DX(), 1); // Sampled SameParameter can miss the maximum deviation.
  checkChamferOverHole(16.1, gp::DX(), 1);
  checkChamferOverHole(22., gp::DX(), 1);
}

TEST(BRepFilletAPI_MakeChamferTest, PlanarChamferAcrossHoleRim)
{
  checkChamferOverHole(12., gp::DX(), 1);
  checkChamferOverHole(12., gp::DX().Reversed(), 2);
}

TEST(BRepFilletAPI_MakeChamferTest, ChamferRailThroughSeamVertex)
{
  checkChamferOverHole(12., gp::DY(), 1);
  checkChamferOverHole(12., gp::DY().Reversed(), 1);
}

TEST(BRepFilletAPI_MakeChamferTest, PartiallyAndFullyCoveredHoles)
{
  checkChamferOverHole(12., gp::DX(), 1, true);
}

// A chamfer across several walls must reproduce the result of machining the
// opening last, including the parts of a pocket floor reached by the plane.
static void checkChamferAcrossOpening(const TopoDS_Shape& theTool,
                                      const double        theWidth,
                                      const int           theNbWalls)
{
  SCOPED_TRACE(theWidth);
  BRepPrimAPI_MakeBox aBox(40., 30., 10.);
  const TopoDS_Face   aSide  = aBox.BackFace();
  const TopoDS_Edge   anEdge = aBox.Wedge().Edge(BRepPrim_XMin, BRepPrim_ZMax);
  ASSERT_FALSE(anEdge.IsNull());
  BRepAlgoAPI_Cut aStock(aBox.Shape(), theTool);
  ASSERT_TRUE(aStock.IsDone());
  BRepFilletAPI_MakeChamfer aChamfer(aStock.Shape());
  aChamfer.Add(9., theWidth, anEdge, aSide);
  aChamfer.Build();
  ASSERT_TRUE(aChamfer.IsDone());
  const TopoDS_Shape& aResult = aChamfer.Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aResult, true, false, true).IsValid());
  ASSERT_TRUE(BRepAlgoAPI_Check(aResult).IsValid());
  ASSERT_EQ(aChamfer.Generated(anEdge).Extent(), 1);
  const TopoDS_Shape aPatch = aChamfer.Generated(anEdge).First();
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aResultFaces, aPatchEdges;
  TopExp::MapShapes(aResult, TopAbs_FACE, aResultFaces);
  TopExp::MapShapes(aPatch, TopAbs_EDGE, aPatchEdges);
  ASSERT_TRUE(aResultFaces.Contains(aPatch));

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aWalls, anOuter;
  TopExp::MapShapes(aBox.Shape(), TopAbs_FACE, anOuter);
  for (const TopoDS_Shape& aTop : aStock.Modified(aBox.TopFace()))
  {
    anOuter.Add(aTop);
  }
  for (TopExp_Explorer it(aStock.Shape(), TopAbs_FACE); it.More(); it.Next())
  {
    const TopoDS_Shape& aFace = it.Current();
    if (anOuter.Contains(aFace))
    {
      continue;
    }
    for (const TopoDS_Shape& aNewFace : aChamfer.Modified(aFace))
    {
      EXPECT_TRUE(aResultFaces.Contains(aNewFace));
      for (TopExp_Explorer e(aNewFace, TopAbs_EDGE); e.More(); e.Next())
      {
        if (aPatchEdges.Contains(e.Current()))
        {
          aWalls.Add(aFace);
          break;
        }
      }
    }
  }
  EXPECT_EQ(aWalls.Extent(), theNbWalls);
  BRepFilletAPI_MakeChamfer aFirst(aBox.Shape());
  aFirst.Add(9., theWidth, anEdge, aSide);
  aFirst.Build();
  ASSERT_TRUE(aFirst.IsDone());
  BRepAlgoAPI_Cut aReference(aFirst.Shape(), theTool);
  ASSERT_TRUE(aReference.IsDone());
  GProp_GProps aProps, aRefProps;
  BRepGProp::VolumeProperties(aResult, aProps, 1.e-9);
  BRepGProp::VolumeProperties(aReference.Shape(), aRefProps, 1.e-9);
  EXPECT_NEAR(aProps.Mass(), aRefProps.Mass(), 1.e-5);
}

TEST(BRepFilletAPI_MakeChamferTest, RectangularOpening)
{
  const TopoDS_Shape aTool = BRepPrimAPI_MakeBox(gp_Pnt(8., 10., -1.), 8., 10., 12.).Shape();
  checkChamferAcrossOpening(aTool, 12., 3);
  checkChamferAcrossOpening(aTool, 19., 4);
}

TEST(BRepFilletAPI_MakeChamferTest, SlotWithTangentWalls)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(gp_Pnt(9., 10., -1.), 6., 10., 12.).Shape();
  const TopoDS_Shape anEnd1 =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(12., 10., -1.), gp::DZ()), 3., 12.).Shape();
  const TopoDS_Shape anEnd2 =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(12., 20., -1.), gp::DZ()), 3., 12.).Shape();
  BRepAlgoAPI_Fuse aTool(BRepAlgoAPI_Fuse(aBox, anEnd1).Shape(), anEnd2);
  ASSERT_TRUE(aTool.IsDone());
  aTool.SimplifyResult();
  checkChamferAcrossOpening(aTool.Shape(), 12., 3);
  checkChamferAcrossOpening(aTool.Shape(), 19., 4);
}

TEST(BRepFilletAPI_MakeChamferTest, CountersinkAndPocketBottom)
{
  const TopoDS_Shape aBore =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(12., 15., -1.), gp::DZ()), 2., 13.).Shape();
  const gp_Ax2     anAxis(gp_Pnt(12., 15., 7.), gp::DZ());
  BRepAlgoAPI_Fuse aTool(aBore, BRepPrimAPI_MakeCone(anAxis, 2., 6., 4.).Shape());
  ASSERT_TRUE(aTool.IsDone());
  checkChamferAcrossOpening(aTool.Shape(), 19., 2);
  const TopoDS_Shape aPocket =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(12., 15., 8.), gp::DZ()), 4., 4.).Shape();
  checkChamferAcrossOpening(aPocket, 19., 2);
  checkChamferAcrossOpening(aPocket, 24., 0);
}
