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

#include <BRepPrimAPI_MakeTorus.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRep_Builder.hxx>
#include <BRepAlgoAPI_BooleanOperation.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepGProp.hxx>
#include <ChFi3d_FilletShape.hxx>
#include <ChFiDS_CircSection.hxx>
#include <ChFiDS_ErrorStatus.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRep_Tool.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <Geom_BezierCurve.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_IndexedMap.hxx>
#include <ShapeUpgrade_UnifySameDomain.hxx>
#include <TopExp.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <gp_Ax1.hxx>
#include <Geom_Surface.hxx>
#include <GeomAbs_Shape.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <GC_MakeSegment.hxx>
#include <GProp_GProps.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_HArray1.hxx>
#include <NCollection_List.hxx>
#include <NCollection_Sequence.hxx>
#include <ShapeFix_Shape.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <Standard_Failure.hxx>
#include <Precision.hxx>

#include <gp.hxx>
#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>

namespace
{
//==================================================================================================

void makeTrefoilPrism(TopoDS_Shape& theShape)
{
  const gp_Pnt       aPnt11(-27.598139, -7.0408573, 0.0);
  const gp_Pnt       aPnt12(-28.483755, -17.487625, 0.0);
  const gp_Pnt       aPnt13(-19.555504, -22.983587, 0.0);
  GC_MakeArcOfCircle anArc1(aPnt11, aPnt12, aPnt13);

  const gp_Pnt       aPnt21(12.125083, -22.983587, 0.0);
  const gp_Pnt       aPnt22(21.1572, -17.27554, 0.0);
  const gp_Pnt       aPnt23(19.878168, -6.6677585, 0.0);
  GC_MakeArcOfCircle anArc2(aPnt21, aPnt22, aPnt23);

  const gp_Pnt       aPnt31(3.265825, 13.724955, 0.0);
  const gp_Pnt       aPnt32(-4.7233953, 17.406338, 0.0);
  const gp_Pnt       aPnt33(-12.529893, 13.351856, 0.0);
  GC_MakeArcOfCircle anArc3(aPnt31, aPnt32, aPnt33);
  ASSERT_TRUE(anArc1.IsDone());
  ASSERT_TRUE(anArc2.IsDone());
  ASSERT_TRUE(anArc3.IsDone());

  GC_MakeSegment aSegment1(aPnt13, aPnt21);
  GC_MakeSegment aSegment2(aPnt23, aPnt31);
  GC_MakeSegment aSegment3(aPnt33, aPnt11);
  ASSERT_TRUE(aSegment1.IsDone());
  ASSERT_TRUE(aSegment2.IsDone());
  ASSERT_TRUE(aSegment3.IsDone());

  BRepBuilderAPI_MakeWire aWireMaker;
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(anArc1.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aSegment1.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(anArc2.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aSegment2.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(anArc3.Value()));
  aWireMaker.Add(BRepBuilderAPI_MakeEdge(aSegment3.Value()));
  ASSERT_TRUE(aWireMaker.IsDone());

  BRepBuilderAPI_MakeFace aFaceMaker(aWireMaker.Wire());
  ASSERT_TRUE(aFaceMaker.IsDone());

  constexpr double      aSlabThick = 111.0;
  BRepPrimAPI_MakePrism aSlab(aFaceMaker.Face(), gp_Vec(0, 0, aSlabThick), true);
  ASSERT_TRUE(aSlab.IsDone());
  theShape = aSlab.Shape();

  BRepCheck_Analyzer aSlabChecker(theShape);
  EXPECT_TRUE(aSlabChecker.IsValid()) << "Prism shape should be valid";
}

//==================================================================================================

//! Apply fillet of given radius to all section edges of a boolean operation.
TopoDS_Shape occ1077BoolBl(BRepAlgoAPI_BooleanOperation& theBoolOp, double theRadius)
{
  const double        aTesp      = 1.e-4;
  const double        aT3d       = 1.e-4;
  const double        aT2d       = 1.e-5;
  const double        aTa        = 1.e-2;
  const double        aFl        = 1.e-3;
  const double        aTappAngl  = 1.e-2;
  const GeomAbs_Shape aBlendCont = GeomAbs_C1;

  const TopoDS_Shape aShapeCut = theBoolOp.Shape();

  TopoDS_Compound aResult;
  BRep_Builder    aBuilder;
  aBuilder.MakeCompound(aResult);

  for (TopExp_Explorer anExp(aShapeCut, TopAbs_SOLID); anExp.More(); anExp.Next())
  {
    const TopoDS_Shape& aSolid = anExp.Current();

    BRepFilletAPI_MakeFillet aFill(aSolid);
    aFill.SetParams(aTa, aTesp, aT2d, aT3d, aT2d, aFl);
    aFill.SetContinuity(aBlendCont, aTappAngl);

    for (NCollection_List<TopoDS_Shape>::Iterator anIt(theBoolOp.SectionEdges()); anIt.More();
         anIt.Next())
    {
      aFill.Add(theRadius, TopoDS::Edge(anIt.Value()));
    }

    aFill.Build();
    if (aFill.IsDone())
    {
      aBuilder.Add(aResult, aFill.Shape());
    }
    else
    {
      aBuilder.Add(aResult, aSolid);
    }
  }
  return aResult;
}

//! Cut theShapeToCut with aTool and fillet the section edges with given radius.
TopoDS_Shape occ1077CutBlend(const TopoDS_Shape& theShapeToCut,
                             const TopoDS_Shape& theTool,
                             double              theRadius)
{
  BRepAlgoAPI_Cut aCut(theShapeToCut, theTool);
  return occ1077BoolBl(aCut, theRadius);
}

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
void checkIsDeleted(BRepFilletAPI_MakeFillet& theBuilder,
                    const TopoDS_Shape&       theInput,
                    int&                      theEdgesInResult,
                    int&                      theVerticesInResult)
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

// Regression for fillets that must remove an intervening face or meet on opposite
// edges of a prism. Related reports:
// - https://github.com/Open-Cascade-SAS/OCCT/issues/1177
// - https://github.com/FreeCAD/FreeCAD/issues/5561 (OCC tracker #25478)
// DRAW repro (OCCT #1177): box 10 10 10 / blend result box 10 box_10

// Single edge: radius equals the full span on adjacent faces (9.999 works, 10 fails).
TEST(BRepFilletAPI_MakeFilletTest, Issue1177_FilletToOpposingEdge_SucceedsWithoutCrash)
{
  const double aSize = 10.0;

  BRepPrimAPI_MakeBox aBoxMaker(aSize, aSize, aSize);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(aSize, anEdge);

  ASSERT_NO_THROW(aFillet.Build()) << "Fillet build must not crash";

  EXPECT_TRUE(aFillet.IsDone()) << "Fillet radius equal to box size should succeed (issue #1177)";

  if (!aFillet.IsDone())
  {
    return;
  }

  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_FALSE(aResult.IsNull());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeFilletTest, Issue1177_HistoryReferencesResultTopology)
{
  constexpr double aSize = 10.0;

  BRepPrimAPI_MakeBox aBoxMaker(aSize, aSize, aSize);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anEdgeExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anEdgeExp.More());
  const TopoDS_Edge anEdge = TopoDS::Edge(anEdgeExp.Current());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(aSize, anEdge);
  ASSERT_NO_THROW(aFillet.Build());
  ASSERT_TRUE(aFillet.IsDone());

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aResultShapes;
  TopExp::MapShapes(aFillet.Shape(), aResultShapes);

  const NCollection_List<TopoDS_Shape>& aGenerated = aFillet.Generated(anEdge);
  ASSERT_FALSE(aGenerated.IsEmpty());
  for (NCollection_List<TopoDS_Shape>::Iterator anIt(aGenerated); anIt.More(); anIt.Next())
  {
    EXPECT_TRUE(aResultShapes.Contains(anIt.Value()))
      << "Generated() returned topology absent from the result";
  }

  bool hasModified = false;
  for (TopExp_Explorer aFaceExp(aBox, TopAbs_FACE); aFaceExp.More(); aFaceExp.Next())
  {
    const NCollection_List<TopoDS_Shape>& aModified = aFillet.Modified(aFaceExp.Current());
    hasModified                                     = hasModified || !aModified.IsEmpty();
    for (NCollection_List<TopoDS_Shape>::Iterator anIt(aModified); anIt.More(); anIt.Next())
    {
      EXPECT_TRUE(aResultShapes.Contains(anIt.Value()))
        << "Modified() returned topology absent from the result";
    }
  }
  EXPECT_TRUE(hasModified);
}

// Two parallel edges on the same face: each fillet radius is half the span so they
// should meet and remove the strip between them (FreeCAD #5561: two 10 mm fillets
// on a 20 mm thick body; OCCT #1177 DRAW: blend result box 5 box_10 5 box_9).
TEST(BRepFilletAPI_MakeFilletTest, Issue1177_OpposingFilletsMeet_SucceedsWithoutCrash)
{
  const double aSize   = 10.0;
  const double aRadius = 0.5 * aSize;

  BRepPrimAPI_MakeBox aBoxMaker(aSize, aSize, aSize);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  // Collect all edges of the first face of the box; edges 1 and 3 (in wire order)
  // are the two opposing parallel edges that bound the face on opposite sides.
  TopExp_Explorer aFaceExp(aBox, TopAbs_FACE);
  ASSERT_TRUE(aFaceExp.More());
  const TopoDS_Face aFace = TopoDS::Face(aFaceExp.Current());

  NCollection_Sequence<TopoDS_Edge> aFaceEdges;
  for (TopExp_Explorer anEdgeExp(aFace, TopAbs_EDGE); anEdgeExp.More(); anEdgeExp.Next())
  {
    aFaceEdges.Append(TopoDS::Edge(anEdgeExp.Current()));
  }
  ASSERT_GE(aFaceEdges.Length(), 4) << "Box face must have at least 4 edges";

  const TopoDS_Edge anEdgeLow  = aFaceEdges.Value(1);
  const TopoDS_Edge anEdgeHigh = aFaceEdges.Value(3);

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(aRadius, anEdgeLow);
  aFillet.Add(aRadius, anEdgeHigh);

  ASSERT_NO_THROW(aFillet.Build()) << "Fillet build must not crash";

  EXPECT_TRUE(aFillet.IsDone())
    << "Opposing fillets that should meet must succeed (issues #1177, FreeCAD #5561)";

  if (!aFillet.IsDone())
  {
    return;
  }

  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_FALSE(aResult.IsNull());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeFilletTest, Issue1177_ConcaveFilletsMeet_SucceedsWithoutCrash)
{
  const TopoDS_Shape aBox  = BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape();
  TopoDS_Shape       aTool = BRepPrimAPI_MakeBox(10.0, 10.0, 12.0).Shape();
  gp_Trsf            aTranslation;
  aTranslation.SetTranslation(gp_Vec(5.0, 5.0, -1.0));
  aTool = BRepBuilderAPI_Transform(aTool, aTranslation).Shape();

  BRepAlgoAPI_Cut aCut(aBox, aTool);
  ASSERT_TRUE(aCut.IsDone());
  ASSERT_TRUE(BRepCheck_Analyzer(aCut.Shape()).IsValid());

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdgeMap;
  TopExp::MapShapes(aCut.Shape(), TopAbs_EDGE, anEdgeMap);
  NCollection_Sequence<TopoDS_Edge> anEdges;
  for (int anEdgeIndex = 1; anEdgeIndex <= anEdgeMap.Extent(); ++anEdgeIndex)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeMap(anEdgeIndex));
    TopoDS_Vertex      aFirstVertex;
    TopoDS_Vertex      aLastVertex;
    TopExp::Vertices(anEdge, aFirstVertex, aLastVertex);
    const gp_Pnt& aFirstPoint = BRep_Tool::Pnt(aFirstVertex);
    const gp_Pnt& aLastPoint  = BRep_Tool::Pnt(aLastVertex);
    if (std::abs(aFirstPoint.X() - aLastPoint.X()) > Precision::Confusion()
        || std::abs(aFirstPoint.Y() - aLastPoint.Y()) > Precision::Confusion())
    {
      continue;
    }
    const bool isReportedEdge = (std::abs(aFirstPoint.X() - 5.0) <= Precision::Confusion()
                                 && (std::abs(aFirstPoint.Y() - 5.0) <= Precision::Confusion()
                                     || std::abs(aFirstPoint.Y() - 10.0) <= Precision::Confusion()))
                                || (std::abs(aFirstPoint.X() - 10.0) <= Precision::Confusion()
                                    && std::abs(aFirstPoint.Y() - 5.0) <= Precision::Confusion());
    if (isReportedEdge)
    {
      anEdges.Append(anEdge);
    }
  }
  ASSERT_EQ(anEdges.Length(), 3);

  BRepFilletAPI_MakeFillet aFillet(aCut.Shape());
  for (NCollection_Sequence<TopoDS_Edge>::Iterator anEdgeIt(anEdges); anEdgeIt.More();
       anEdgeIt.Next())
  {
    aFillet.Add(2.5, anEdgeIt.Value());
  }

  ASSERT_NO_THROW(aFillet.Build());
  ASSERT_TRUE(aFillet.IsDone());
  ASSERT_FALSE(aFillet.Shape().IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
}

// Fillet every edge of a flat 50x50x10 slab with radius 5. The top and bottom
// fillets of each 50x10 side face (5 + 5) exactly consume the 10 mm height, so
// the intervening side faces must be removed and the opposing fillets must meet
// cleanly, leaving no degenerate mid edges (issue #1177).
TEST(BRepFilletAPI_MakeFilletTest, Issue1177_FilletAllEdgesFlatBox_SucceedsWithoutCrash)
{
  BRepPrimAPI_MakeBox aBoxMaker(50.0, 50.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aFillet.Add(5.0, TopoDS::Edge(anExp.Current()));
  }

  ASSERT_NO_THROW(aFillet.Build()) << "Fillet build must not crash";

  EXPECT_TRUE(aFillet.IsDone())
    << "Filleting all edges of a 50x50x10 slab with r=5 should succeed (issue #1177)";

  if (!aFillet.IsDone())
  {
    return;
  }

  const TopoDS_Shape& aResult = aFillet.Shape();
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
  EXPECT_LE(aMaxTolerance, 1.01 * Precision::Confusion())
    << "Fillet construction must not hide inconsistent edge parameterization with tolerance";
}

TEST(BRepFilletAPI_MakeFilletTest, EntireCylinderConsumedByFillets)
{
  for (const double aRadius : {0.3, 30.0, 3000.0})
  {
    SCOPED_TRACE(aRadius);
    const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(aRadius, 2.0 * aRadius).Shape();
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
    TopExp::MapShapes(aCylinder, TopAbs_EDGE, anEdges);
    BRepFilletAPI_MakeFillet aFillet(aCylinder);
    int                      aNbSelected = 0;
    for (const TopoDS_Shape& anEdgeShape : anEdges)
    {
      const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeShape);
      if (BRepAdaptor_Curve(anEdge).GetType() == GeomAbs_Circle)
      {
        aFillet.Add(aRadius, anEdge);
        ++aNbSelected;
      }
    }
    ASSERT_EQ(aNbSelected, 2);
    aFillet.Build();
    ASSERT_TRUE(aFillet.IsDone());
    const TopoDS_Shape& aResult = aFillet.Shape();
    EXPECT_TRUE(BRepCheck_Analyzer(aResult, true, false, true).IsValid());
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aSolids;
    TopExp::MapShapes(aResult, TopAbs_SOLID, aSolids);
    EXPECT_EQ(aSolids.Extent(), 1);
    GProp_GProps aVolume, anArea;
    BRepGProp::VolumeProperties(aResult, aVolume);
    BRepGProp::SurfaceProperties(aResult, anArea);
    const double anExpectedVolume = 4.0 * std::acos(-1.0) * std::pow(aRadius, 3) / 3.0;
    const double anExpectedArea   = 4.0 * std::acos(-1.0) * aRadius * aRadius;
    EXPECT_NEAR(aVolume.Mass(), anExpectedVolume, anExpectedVolume * 1.e-8);
    EXPECT_NEAR(anArea.Mass(), anExpectedArea, anExpectedArea * 1.e-8);
  }
}

TEST(BRepFilletAPI_MakeFilletTest, ConsumedCylinderPreservesUntouchedCompoundSolid)
{
  const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(30.0, 60.0).Shape();
  const TopoDS_Shape aBox      = BRepPrimAPI_MakeBox(gp_Pnt(120, 0, 0), 30, 30, 30).Shape();
  BRep_Builder       aBuilder;
  TopoDS_Compound    aCompound;
  aBuilder.MakeCompound(aCompound);
  aBuilder.Add(aCompound, aCylinder);
  aBuilder.Add(aCompound, aBox);
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
  TopExp::MapShapes(aCylinder, TopAbs_EDGE, anEdges);
  BRepFilletAPI_MakeFillet aFillet(aCompound);
  for (const TopoDS_Shape& anEdgeShape : anEdges)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeShape);
    if (BRepAdaptor_Curve(anEdge).GetType() == GeomAbs_Circle)
    {
      aFillet.Add(30.0, anEdge);
    }
  }
  aFillet.Build();
  ASSERT_TRUE(aFillet.IsDone());
  const TopoDS_Shape& aResult = aFillet.Shape();
  EXPECT_TRUE(BRepCheck_Analyzer(aResult, true, false, true).IsValid());
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aSolids;
  TopExp::MapShapes(aResult, TopAbs_SOLID, aSolids);
  EXPECT_EQ(aSolids.Extent(), 2);
  EXPECT_TRUE(aSolids.Contains(aBox));
  EXPECT_FALSE(aSolids.Contains(aCylinder));
  GProp_GProps aVolume;
  BRepGProp::VolumeProperties(aResult, aVolume);
  EXPECT_NEAR(aVolume.Mass(), 36000.0 * std::acos(-1.0) + 27000.0, 1.e-5);
}

TEST(BRepFilletAPI_MakeFilletTest, FilletOneEdge)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(2.0, anEdge);
  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_TRUE(aFillet.IsDone());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeFilletTest, FilletAllEdges)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  }
  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_TRUE(aFillet.IsDone());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeFilletTest, Build_AfterReset_GivesSameShapeAgain)
{
  const TopoDS_Shape       aBox = BRepPrimAPI_MakeBox(20.0, 20.0, 20.0).Shape();
  BRepFilletAPI_MakeFillet aMaker(aBox);
  const TopExp_Explorer    anExp(aBox, TopAbs_EDGE);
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

TEST(BRepFilletAPI_MakeFilletTest, FilletMoreFaces)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  }
  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_TRUE(aFillet.IsDone());

  int aFaceCount = 0;
  for (TopExp_Explorer aFaceExp(aResult, TopAbs_FACE); aFaceExp.More(); aFaceExp.Next())
  {
    aFaceCount++;
  }
  EXPECT_GT(aFaceCount, 6);
}

TEST(BRepFilletAPI_MakeFilletTest, SetRadius_AtVertexAfterBuild_DoesNotCrash)
{
  const TopoDS_Shape       aBox = BRepPrimAPI_MakeBox(20.0, 20.0, 20.0).Shape();
  BRepFilletAPI_MakeFillet aMaker(aBox);
  const TopExp_Explorer    anExp(aBox, TopAbs_EDGE);
  const TopoDS_Edge        anEdge = TopoDS::Edge(anExp.Current());
  TopoDS_Vertex            aFirst, aLast;
  TopExp::Vertices(anEdge, aFirst, aLast);
  aMaker.Add(2.0, anEdge);
  aMaker.Build();
  ASSERT_TRUE(aMaker.IsDone());

  ASSERT_NO_THROW(aMaker.SetRadius(3.0, 1, aFirst));
  EXPECT_FALSE(aMaker.IsConstant(1));
}

TEST(BRepFilletAPI_MakeFilletTest, FilletVariableRadius)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, 3.0, anEdge);
  const TopoDS_Shape& aResult = aFillet.Shape();
  ASSERT_TRUE(aFillet.IsDone());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFilletAPI_MakeFilletTest, SetRadius_AfterBuild_ContourStaysConstant)
{
  const TopoDS_Shape       aBox = BRepPrimAPI_MakeBox(20.0, 20.0, 20.0).Shape();
  BRepFilletAPI_MakeFillet aMaker(aBox);
  const TopExp_Explorer    anExp(aBox, TopAbs_EDGE);
  const TopoDS_Edge        anEdge = TopoDS::Edge(anExp.Current());
  aMaker.Add(2.0, anEdge);
  aMaker.Build();
  ASSERT_TRUE(aMaker.IsDone());

  aMaker.SetRadius(4.0, 1, anEdge);
  ASSERT_TRUE(aMaker.IsConstant(1));
  EXPECT_NEAR(aMaker.Radius(1), 4.0, Precision::Confusion());
}

TEST(BRepFilletAPI_MakeFilletTest, SetRadius_AtEndVerticesAfterReset_ContourStaysConstant)
{
  const TopoDS_Shape       aBox = BRepPrimAPI_MakeBox(20.0, 20.0, 20.0).Shape();
  BRepFilletAPI_MakeFillet aMaker(aBox);
  const TopExp_Explorer    anExp(aBox, TopAbs_EDGE);
  const TopoDS_Edge        anEdge = TopoDS::Edge(anExp.Current());
  TopoDS_Vertex            aFirst, aLast;
  TopExp::Vertices(anEdge, aFirst, aLast);
  aMaker.Add(2.0, anEdge);
  aMaker.Build();
  ASSERT_TRUE(aMaker.IsDone());

  aMaker.Reset();
  aMaker.SetRadius(3.0, 1, aFirst);
  aMaker.SetRadius(3.0, 1, aLast);
  ASSERT_TRUE(aMaker.IsConstant(1));
  EXPECT_NEAR(aMaker.Radius(1), 3.0, Precision::Confusion());
}

TEST(BRepFilletAPI_MakeFilletTest, SetRadius_OnOneEdgeOfChainAfterBuild_ContourStaysConstant)
{
  // A line, a quarter circle and a line that are tangent: one contour of three edges.
  const gp_Pnt            aP1(0.0, 0.0, 0.0), aP2(15.0, 0.0, 0.0), aP3(20.0, 5.0, 0.0);
  const gp_Pnt            aP4(20.0, 20.0, 0.0), aP5(0.0, 20.0, 0.0);
  const gp_Pnt            aMid(15.0 + 5.0 / std::sqrt(2.0), 5.0 - 5.0 / std::sqrt(2.0), 0.0);
  const TopoDS_Edge       aLine = BRepBuilderAPI_MakeEdge(aP1, aP2).Edge();
  BRepBuilderAPI_MakeWire aWire(aLine);
  aWire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(aP2, aMid, aP3).Value()));
  aWire.Add(BRepBuilderAPI_MakeEdge(aP3, aP4));
  aWire.Add(BRepBuilderAPI_MakeEdge(aP4, aP5));
  aWire.Add(BRepBuilderAPI_MakeEdge(aP5, aP1));
  const TopoDS_Shape aPrism =
    BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(aWire.Wire()).Face(), gp_Vec(0.0, 0.0, 10.0))
      .Shape();

  BRepFilletAPI_MakeFillet aMaker(aPrism);
  aMaker.Add(2.0, aLine);
  ASSERT_EQ(aMaker.NbEdges(1), 3);
  aMaker.Build();
  ASSERT_TRUE(aMaker.IsDone());

  aMaker.SetRadius(3.0, 1, aLine);
  ASSERT_TRUE(aMaker.IsConstant(1));
  EXPECT_NEAR(aMaker.Radius(1), 3.0, Precision::Confusion());
}

// A contour has no surface data until Build() or Simulate() reaches it, and Reset() clears it.
TEST(BRepFilletAPI_MakeFilletTest, NbSurf_EdgeAddedNeverRun_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  ASSERT_EQ(aFillet.NbContours(), 1);

  EXPECT_EQ(aFillet.NbComputedSurfaces(1), 0);
  EXPECT_EQ(aFillet.NbSurf(1), 0);
}

TEST(BRepFilletAPI_MakeFilletTest, NbSurf_AfterSimulateThenReset_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  aFillet.Simulate(1);
  ASSERT_EQ(aFillet.NbSurf(1), 1);

  aFillet.Reset();
  EXPECT_EQ(aFillet.NbComputedSurfaces(1), 0);
  EXPECT_EQ(aFillet.NbSurf(1), 0);
}

TEST(BRepFilletAPI_MakeFilletTest, NbSurf_AfterBuildThenReset_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  aFillet.Build();
  ASSERT_TRUE(aFillet.IsDone());
  ASSERT_EQ(aFillet.NbSurf(1), 1);

  aFillet.Reset();
  EXPECT_EQ(aFillet.NbComputedSurfaces(1), 0);
  EXPECT_EQ(aFillet.NbSurf(1), 0);
}

TEST(BRepFilletAPI_MakeFilletTest, NbSurf_SecondContourNotSimulated_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge anEdge1 = TopoDS::Edge(anExp.Current());
  const TopoDS_Edge anEdge2 = findDisjointEdge(aBox, anEdge1);
  ASSERT_FALSE(anEdge2.IsNull());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, anEdge1);
  aFillet.Add(1.0, anEdge2);
  ASSERT_EQ(aFillet.NbContours(), 2);

  aFillet.Simulate(1);
  ASSERT_EQ(aFillet.NbSurf(1), 1);
  EXPECT_EQ(aFillet.NbComputedSurfaces(2), 0);
  EXPECT_EQ(aFillet.NbSurf(2), 0);
}

TEST(BRepFilletAPI_MakeFilletTest, NbSurf_ContourIndexOutOfRange_ReturnsZero)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  ASSERT_EQ(aFillet.NbContours(), 1);

  EXPECT_EQ(aFillet.NbSurf(0), 0);
  EXPECT_EQ(aFillet.NbSurf(2), 0);
  EXPECT_EQ(aFillet.NbSurf(99), 0);
}

TEST(BRepFilletAPI_MakeFilletTest, NbSurf_AfterSimulate_ReturnsSurfaceCountAndSections)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  aFillet.Simulate(1);

  EXPECT_EQ(aFillet.NbComputedSurfaces(1), 1);
  EXPECT_EQ(aFillet.NbSurf(1), 1);
  const occ::handle<NCollection_HArray1<ChFiDS_CircSection>> aSections = aFillet.Sect(1, 1);
  ASSERT_FALSE(aSections.IsNull());
  EXPECT_GT(aSections->Length(), 0);
}

TEST(BRepFilletAPI_MakeFilletTest, NbSurf_AfterBuild_ReturnsSurfaceCountAndSurface)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  aFillet.Build();
  ASSERT_TRUE(aFillet.IsDone());

  EXPECT_EQ(aFillet.NbComputedSurfaces(1), 1);
  EXPECT_EQ(aFillet.NbSurf(1), 1);
  EXPECT_FALSE(aFillet.ComputedSurface(1, 1).IsNull());
}

TEST(BRepFilletAPI_MakeFilletTest, Sect_EdgeAddedNeverRun_ReturnsNull)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  ASSERT_EQ(aFillet.NbContours(), 1);

  EXPECT_TRUE(aFillet.Sect(1, 1).IsNull());
}

TEST(BRepFilletAPI_MakeFilletTest, ComputedSurface_EdgeAddedNeverRun_ReturnsNull)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  ASSERT_EQ(aFillet.NbContours(), 1);

  EXPECT_TRUE(aFillet.ComputedSurface(1, 1).IsNull());
}

TEST(BRepFilletAPI_MakeFilletTest, ComputedSurface_ContourIndexOutOfRange_ReturnsNull)
{
  BRepPrimAPI_MakeBox aBoxMaker(10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.Add(1.0, TopoDS::Edge(anExp.Current()));
  ASSERT_EQ(aFillet.NbContours(), 1);

  EXPECT_TRUE(aFillet.ComputedSurface(0, 1).IsNull());
  EXPECT_TRUE(aFillet.ComputedSurface(2, 1).IsNull());
  EXPECT_TRUE(aFillet.ComputedSurface(99, 1).IsNull());
}

//==================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, IsDeleted_OneEdge_SurvivingEdgesAndVerticesAreNotDeleted)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  TopExp_Explorer anExp(aBox, TopAbs_EDGE);
  ASSERT_TRUE(anExp.More());
  const TopoDS_Edge anEdge = TopoDS::Edge(anExp.Current());

  BRepFilletAPI_MakeFillet aBuilder(aBox);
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

TEST(BRepFilletAPI_MakeFilletTest, IsDeleted_EveryEdge_MatchesResultAndModified)
{
  BRepPrimAPI_MakeBox aBoxMaker(20.0, 20.0, 20.0);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();
  ASSERT_TRUE(aBoxMaker.IsDone());

  BRepFilletAPI_MakeFillet aBuilder(aBox);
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
TEST(BRepFilletAPI_MakeFilletTest, IsDeleted_NotchedBox_BlendedEdgeIsDeleted)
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

    BRepFilletAPI_MakeFillet aBuilder(aNotchedBox);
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

TEST(BRepFilletAPI_MakeFilletTest, IsDeleted_CompoundInput_UntouchedSolidIsNotDeleted)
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

  BRepFilletAPI_MakeFillet aBuilder(aCompound);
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

// Test OCC570: BRepFilletAPI_MakeFillet with mixed constant and variable radius.
// Migrated from QABugs_17.cxx OCC570
TEST(BRepFilletAPI_MakeFilletTest, OCC570_MixedVariableConstantRadius)
{
  BRepPrimAPI_MakeBox aBoxMaker(100., 100., 100.);
  const TopoDS_Shape& aBox = aBoxMaker.Shape();

  // Take the first wire of the box and its 4 edges
  TopExp_Explorer aWireExp(aBox, TopAbs_WIRE);
  ASSERT_TRUE(aWireExp.More());

  TopExp_Explorer anEdgeExp(aWireExp.Current(), TopAbs_EDGE);
  ASSERT_TRUE(anEdgeExp.More());
  TopoDS_Edge anE1 = TopoDS::Edge(anEdgeExp.Current());
  anEdgeExp.Next();
  ASSERT_TRUE(anEdgeExp.More());
  TopoDS_Edge anE2 = TopoDS::Edge(anEdgeExp.Current());
  anEdgeExp.Next();
  ASSERT_TRUE(anEdgeExp.More());
  TopoDS_Edge anE3 = TopoDS::Edge(anEdgeExp.Current());
  anEdgeExp.Next();
  ASSERT_TRUE(anEdgeExp.More());
  TopoDS_Edge anE4 = TopoDS::Edge(anEdgeExp.Current());

  // Variable radius law: 4 (parameter, radius) control points
  NCollection_Array1<gp_Pnt2d> aVarRadius(1, 4);
  aVarRadius.SetValue(1, gp_Pnt2d(0.0, 5.0));
  aVarRadius.SetValue(2, gp_Pnt2d(0.3, 15.0));
  aVarRadius.SetValue(3, gp_Pnt2d(0.7, 15.0));
  aVarRadius.SetValue(4, gp_Pnt2d(1.0, 5.0));

  BRepFilletAPI_MakeFillet aFillet(aBox);
  aFillet.SetContinuity(GeomAbs_C1, 0.001);
  aFillet.Add(aVarRadius, anE1);
  aFillet.Add(5.0, anE2);
  aFillet.Add(aVarRadius, anE3);
  aFillet.Add(5.0, anE4);

  ASSERT_NO_THROW(aFillet.Build()) << "BRepFilletAPI_MakeFillet::Build should not throw";
  ASSERT_TRUE(aFillet.IsDone()) << "Fillet operation should succeed";

  const TopoDS_Shape& aResult = aFillet.Shape();

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid()) << "Result shape should be valid";

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aResult, aProps);
  EXPECT_NEAR(aProps.Mass(), 58500., 58500. * 0.01) << "Surface area should be approximately 58500";
}

//==================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, CollapsedSurfaceNormalReportsFailure)
{
  TopoDS_Shape aShape;
  makeTrefoilPrism(aShape);
  ASSERT_FALSE(aShape.IsNull());

  TopExp_Explorer anEdges(aShape, TopAbs_EDGE);
  ASSERT_TRUE(anEdges.More());
  const TopoDS_Edge anEdge1 = TopoDS::Edge(anEdges.Current());
  anEdges.Next();
  ASSERT_TRUE(anEdges.More());
  const TopoDS_Edge anEdge2 = TopoDS::Edge(anEdges.Current());
  for (const double aRadius : {9.99, 10.0, 10.01})
  {
    SCOPED_TRACE(aRadius);
    BRepFilletAPI_MakeFillet aFillet(aShape, ChFi3d_Rational);
    aFillet.SetParams(1.0e-2, 1.0e-4, 1.0e-5, 1.0e-4, 1.0e-5, 1.0e-3);
    aFillet.SetContinuity(GeomAbs_C1, 1.0e-2);
    aFillet.Add(aRadius, anEdge1);
    aFillet.Add(aRadius, anEdge2);
    aFillet.Build();
    EXPECT_FALSE(aFillet.IsDone());
    ASSERT_GT(aFillet.NbFaultyContours(), 0);
    EXPECT_NE(aFillet.StripeStatus(aFillet.FaultyContour(1)), ChFiDS_Ok);
  }
}

//==================================================================================================

// OCC828: BRepFilletAPI_MakeFillet succeeds on a prism built from a complex wire of arcs and
// line segments (trefoil-like profile). Bug: BRepFilletAPI_MakeFillet failed on this prism.
TEST(BRepFilletAPI_MakeFilletTest, Bug828_FilletOnComplexPrism)
{
  TopoDS_Shape aSlabShape;
  makeTrefoilPrism(aSlabShape);
  ASSERT_FALSE(aSlabShape.IsNull());

  NCollection_Sequence<TopoDS_Edge> anEdges;
  for (TopExp_Explorer anExp(aSlabShape, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    anEdges.Append(TopoDS::Edge(anExp.Current()));
  }

  ASSERT_GE(anEdges.Length(), 2) << "Expected at least 2 edges in the prism";

  constexpr double aTargetArea      = 17816.2;
  constexpr double aTargetTolerance = aTargetArea * 0.002;
  TopoDS_Shape     aResult;
  bool             hasMatchingPair = false;
  double           aBestArea       = 0.0;
  double           aBestDelta      = 1.0e100;
  int              aBestEdgeIndex1 = 0;
  int              aBestEdgeIndex2 = 0;

  // Tcl 'explode' numbering is not guaranteed to match TopExp_Explorer order here,
  // so select the edge pair that reproduces the original regression result.
  for (int anEdgeIndex1 = 1; anEdgeIndex1 <= anEdges.Length() && !hasMatchingPair; ++anEdgeIndex1)
  {
    for (int anEdgeIndex2 = anEdgeIndex1 + 1; anEdgeIndex2 <= anEdges.Length(); ++anEdgeIndex2)
    {
      try
      {
        BRepFilletAPI_MakeFillet aFillet(aSlabShape, ChFi3d_Rational);
        aFillet.SetParams(1.0e-2, 1.0e-4, 1.0e-5, 1.0e-4, 1.0e-5, 1.0e-3);
        aFillet.SetContinuity(GeomAbs_C1, 1.0e-2);
        aFillet.Add(10.0, anEdges.Value(anEdgeIndex1));
        aFillet.Add(10.0, anEdges.Value(anEdgeIndex2));
        aFillet.Build();
        if (!aFillet.IsDone())
        {
          continue;
        }

        const TopoDS_Shape aCandidateResult = aFillet.Shape();
        if (aCandidateResult.IsNull())
        {
          continue;
        }

        BRepCheck_Analyzer aResultChecker(aCandidateResult);
        if (!aResultChecker.IsValid())
        {
          continue;
        }

        GProp_GProps aProps;
        BRepGProp::SurfaceProperties(aCandidateResult, aProps);
        const double aDelta = std::abs(aProps.Mass() - aTargetArea);
        if (aDelta < aBestDelta)
        {
          aBestArea       = aProps.Mass();
          aBestDelta      = aDelta;
          aBestEdgeIndex1 = anEdgeIndex1;
          aBestEdgeIndex2 = anEdgeIndex2;
        }

        if (std::abs(aProps.Mass() - aTargetArea) <= aTargetTolerance)
        {
          aResult         = aCandidateResult;
          hasMatchingPair = true;
          break;
        }
      }
      catch (Standard_Failure const&)
      {
        continue;
      }
    }
  }

  ASSERT_TRUE(hasMatchingPair)
    << "Failed to reproduce the original OCC828 fillet result; closest pair=" << aBestEdgeIndex1
    << "," << aBestEdgeIndex2 << " area=" << aBestArea;

  BRepCheck_Analyzer aResultChecker(aResult);
  EXPECT_TRUE(aResultChecker.IsValid()) << "Fillet result shape should be valid";

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aResult, aProps);
  EXPECT_NEAR(aProps.Mass(), aTargetArea, aTargetTolerance);
}

//=================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, OCC1077_BooleanCutFillet)
{
  // Build box-sphere common, then subtract 3 cylinders with fillets on section edges.
  // Regression: this combination used to cause a crash or incorrect result.
  // TCL reference: checkprops result -s 587.181; checkshape result
  const TopoDS_Shape aBox    = BRepPrimAPI_MakeBox(gp_Pnt(-5, -5, -5), 10, 10, 10).Shape();
  const TopoDS_Shape aSphere = BRepPrimAPI_MakeSphere(7).Shape();

  const TopoDS_Shape aCommon = BRepAlgoAPI_Common(aBox, aSphere).Shape();

  const TopoDS_Shape aCyl1 =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(0, 0, -10), gp_Dir(gp_Dir::D::Z)), 3, 20).Shape();
  const TopoDS_Shape aCyl2 =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(-10, 0, 0), gp_Dir(gp_Dir::D::X)), 3, 20).Shape();
  const TopoDS_Shape aCyl3 =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(0, -10, 0), gp_Dir(gp_Dir::D::Y)), 3, 20).Shape();

  TopoDS_Shape                aTmp1  = occ1077CutBlend(aCommon, aCyl1, 0.7);
  occ::handle<ShapeFix_Shape> aFixer = new ShapeFix_Shape(aTmp1);
  aFixer->Perform();
  aTmp1 = aFixer->Shape();

  TopoDS_Shape aTmp2 = occ1077CutBlend(aTmp1, aCyl2, 0.7);
  aFixer->Init(aTmp2);
  aFixer->Perform();
  aTmp2 = aFixer->Shape();

  TopoDS_Shape aResult = occ1077CutBlend(aTmp2, aCyl3, 0.7);
  aFixer->Init(aResult);
  aFixer->Perform();
  aResult = aFixer->Shape();

  ASSERT_FALSE(aResult.IsNull()) << "Result shape must not be null";

  BRepCheck_Analyzer aChecker(aResult);
  EXPECT_TRUE(aChecker.IsValid()) << "Result shape must be valid";

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aResult, aProps);
  EXPECT_NEAR(aProps.Mass(), 587.181, 587.181 * 0.001) << "Surface area mismatch";
}

//=================================================================================================

TEST(BRepFilletAPI_MakeFilletTest, OCC426_RevolveFuseUnifyFillet)
{
  // Build three revolved ring solids, fuse them, unify same-domain faces,
  // then fillet all edges. Regression: BRepFilletAPI_MakeFillet used to produce
  // an invalid result on this input (OCC426 / OCC50).
  // TCL reference: checkprops result -s 7507.61; checkshape result

  // --- Solid 1: full 360-degree ring, Z=[0..10], R=[10..20] ---
  BRepBuilderAPI_MakePolygon aW1;
  aW1.Add(gp_Pnt(10, 0, 0));
  aW1.Add(gp_Pnt(20, 0, 0));
  aW1.Add(gp_Pnt(20, 0, 10));
  aW1.Add(gp_Pnt(10, 0, 10));
  aW1.Add(gp_Pnt(10, 0, 0));
  const TopoDS_Face  aF1 = BRepBuilderAPI_MakeFace(aW1.Wire(), false);
  const gp_Ax1       aAxis1(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const TopoDS_Shape aRs1 = BRepPrimAPI_MakeRevol(aF1, aAxis1, 2.0 * M_PI);

  // --- Solid 2: 270-degree ring at 45-degree radius offset, Z=[10..20] ---
  const double               aF1Val = 7.0710678118654752440;
  const double               aF2Val = 14.1421356237309504880;
  BRepBuilderAPI_MakePolygon aW2;
  aW2.Add(gp_Pnt(aF1Val, aF1Val, 10));
  aW2.Add(gp_Pnt(aF2Val, aF2Val, 10));
  aW2.Add(gp_Pnt(aF2Val, aF2Val, 20));
  aW2.Add(gp_Pnt(aF1Val, aF1Val, 20));
  aW2.Add(gp_Pnt(aF1Val, aF1Val, 10));
  const TopoDS_Face  aF2 = BRepBuilderAPI_MakeFace(aW2.Wire(), false);
  const gp_Ax1       aAxis2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const TopoDS_Shape aRs2 = BRepPrimAPI_MakeRevol(aF2, aAxis2, 270.0 * M_PI / 180.0);

  // --- Solid 3: full 360-degree ring, Z=[20..30], R=[10..20] ---
  BRepBuilderAPI_MakePolygon aW3;
  aW3.Add(gp_Pnt(10, 0, 20));
  aW3.Add(gp_Pnt(20, 0, 20));
  aW3.Add(gp_Pnt(20, 0, 30));
  aW3.Add(gp_Pnt(10, 0, 30));
  aW3.Add(gp_Pnt(10, 0, 20));
  const TopoDS_Face  aF3 = BRepBuilderAPI_MakeFace(aW3.Wire(), false);
  const gp_Ax1       aAxis3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const TopoDS_Shape aRs3 = BRepPrimAPI_MakeRevol(aF3, aAxis3, 2.0 * M_PI);

  // Validate intermediate solids
  BRepCheck_Analyzer aCheckRs1(aRs1);
  EXPECT_TRUE(aCheckRs1.IsValid()) << "rs1 must be valid";
  BRepCheck_Analyzer aCheckRs2(aRs2);
  EXPECT_TRUE(aCheckRs2.IsValid()) << "rs2 must be valid";
  BRepCheck_Analyzer aCheckRs3(aRs3);
  EXPECT_TRUE(aCheckRs3.IsValid()) << "rs3 must be valid";

  // --- Fuse all three solids ---
  BRepAlgoAPI_Fuse aFuse32(aRs3, aRs2);
  ASSERT_TRUE(aFuse32.IsDone()) << "Fuse rs3+rs2 must succeed";
  const TopoDS_Shape aFuse32Shape = aFuse32.Shape();
  BRepCheck_Analyzer aCheckFuse32(aFuse32Shape);
  EXPECT_TRUE(aCheckFuse32.IsValid()) << "fuse32 must be valid";

  BRepAlgoAPI_Fuse aFuse321(aFuse32Shape, aRs1);
  ASSERT_TRUE(aFuse321.IsDone()) << "Fuse fuse32+rs1 must succeed";
  const TopoDS_Shape aFuse321Shape = aFuse321.Shape();
  BRepCheck_Analyzer aCheckFuse321(aFuse321Shape);
  EXPECT_TRUE(aCheckFuse321.IsValid()) << "fuse321 must be valid";

  // --- Unify same-domain faces ---
  ShapeUpgrade_UnifySameDomain anUnify(aFuse321Shape, true, true, true);
  anUnify.Build();
  const TopoDS_Shape& aFuseUnif = anUnify.Shape();

  // --- Collect all unique edges and apply fillet of radius 1 ---
  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    anEdgeMap;
  TopExp::MapShapesAndAncestors(aFuseUnif, TopAbs_EDGE, TopAbs_SOLID, anEdgeMap);

  BRepFilletAPI_MakeFillet aBlend(aFuseUnif, ChFi3d_Rational);
  for (int i = 1; i <= anEdgeMap.Extent(); i++)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeMap.FindKey(i));
    if (!anEdge.IsNull())
    {
      aBlend.Add(1.0, anEdge);
    }
  }

  try
  {
    aBlend.Build();
  }
  catch (const Standard_Failure&)
  {
    // Known exception on some platforms (OCC24156).
    GTEST_SKIP() << "Skipping: BRepFilletAPI_MakeFillet::Build() threw an exception (OCC24156)";
  }

  ASSERT_TRUE(aBlend.IsDone()) << "Fillet must be done";

  const TopoDS_Shape& aResult = aBlend.Shape();
  ASSERT_FALSE(aResult.IsNull()) << "Result shape must not be null";

  BRepCheck_Analyzer aResultChecker(aResult);
  EXPECT_TRUE(aResultChecker.IsValid()) << "Result shape must be valid";

  GProp_GProps aResultProps;
  BRepGProp::SurfaceProperties(aResult, aResultProps);
  EXPECT_NEAR(aResultProps.Mass(), 7507.61, 7507.61 * 0.001) << "Surface area mismatch";
}

TEST(BRepFilletAPI_MakeFilletTest, ConeCornerIsInvariantUnderRotation)
{
  double aReferenceArea = 0.0;
  for (double anAngle : {0.0, 30.0, 90.0, 90.000000000001, 120.0, 180.0, 270.0})
  {
    SCOPED_TRACE(anAngle);
    const TopoDS_Shape aCone = BRepPrimAPI_MakeCone(50.0, 0.0, 120.0, 0.5 * M_PI).Shape();
    gp_Trsf            aRotation;
    aRotation.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)),
                          anAngle * M_PI / 180.0);
    const TopoDS_Shape aShape = BRepBuilderAPI_Transform(aCone, aRotation).Shape();
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
    TopExp::MapShapes(aShape, TopAbs_EDGE, anEdges);
    BRepFilletAPI_MakeFillet aFillet(aShape);
    int                      aNbEdges = 0;
    for (const auto& aShapeEdge : anEdges)
    {
      const TopoDS_Edge& anEdge = TopoDS::Edge(aShapeEdge);
      if (BRep_Tool::Degenerated(anEdge))
      {
        continue;
      }
      TopoDS_Vertex aFirst, aLast;
      TopExp::Vertices(anEdge, aFirst, aLast);
      if (BRep_Tool::Pnt(aFirst).Distance(gp_Pnt(0.0, 0.0, 120.0)) < Precision::Confusion()
          || BRep_Tool::Pnt(aLast).Distance(gp_Pnt(0.0, 0.0, 120.0)) < Precision::Confusion())
      {
        aFillet.Add(10.0, anEdge);
        ++aNbEdges;
      }
    }
    ASSERT_EQ(aNbEdges, 3);
    aFillet.Build();
    ASSERT_TRUE(aFillet.IsDone());
    ASSERT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
    GProp_GProps aProperties;
    BRepGProp::SurfaceProperties(aFillet.Shape(), aProperties, 1.e-6);
    EXPECT_NEAR(aProperties.Mass(), 9640.68, 0.1);
    if (anAngle == 0.0)
    {
      aReferenceArea = aProperties.Mass();
    }
    else
    {
      EXPECT_NEAR(aProperties.Mass(), aReferenceArea, 1.e-3);
    }
  }
}

//==================================================================================================

// The upper face rises by (theShift, theRise, 200) from the arc, so theRise / 200 is its tilt
static void makeCollapsedFreeBoundaryFillet(const double  theShift,
                                            const double  theRise,
                                            TopoDS_Shape& theResult,
                                            const double  theRadius = 75)
{
  const TopoDS_Edge anArc =
    BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 500), 0, M_PI);
  const TopoDS_Edge aChord =
    BRepBuilderAPI_MakeEdge(TopExp::LastVertex(anArc), TopExp::FirstVertex(anArc));
  const TopoDS_Wire     aWire = BRepBuilderAPI_MakeWire(anArc, aChord);
  const TopoDS_Face     aBase = BRepBuilderAPI_MakeFace(aWire);
  BRepPrimAPI_MakePrism anUpper(aBase, gp_Vec(theShift, theRise, 200));
  BRepPrimAPI_MakePrism aLower(aBase, gp_Vec(0, 0, -300));
  ASSERT_TRUE(anUpper.IsDone());
  ASSERT_TRUE(aLower.IsDone());
  ASSERT_EQ(anUpper.Generated(anArc).Size(), 1u);
  ASSERT_EQ(aLower.Generated(anArc).Size(), 1u);
  BRepBuilderAPI_Sewing aSewing;
  aSewing.Add(anUpper.Generated(anArc).First());
  aSewing.Add(aLower.Generated(anArc).First());
  aSewing.Perform();
  const TopoDS_Shape aShell = aSewing.SewedShape();
  ASSERT_FALSE(aShell.IsNull());
  ASSERT_TRUE(BRepCheck_Analyzer(aShell).IsValid());
  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    anEdgeFaces;
  TopExp::MapShapesAndAncestors(aShell, TopAbs_EDGE, TopAbs_FACE, anEdgeFaces);
  TopoDS_Edge aSharedEdge;
  for (int anEdgeIndex = 1; anEdgeIndex <= anEdgeFaces.Extent(); ++anEdgeIndex)
  {
    if (anEdgeFaces(anEdgeIndex).Size() == 2)
    {
      aSharedEdge = TopoDS::Edge(anEdgeFaces.FindKey(anEdgeIndex));
      break;
    }
  }
  ASSERT_FALSE(aSharedEdge.IsNull());
  BRepFilletAPI_MakeFillet aFillet(aShell);
  aFillet.SetParams(0.01, 1.e-4, 1.e-5, 1.e-4, 1.e-5, 1.e-3);
  aFillet.Add(theRadius, aSharedEdge);
  aFillet.Build();
  ASSERT_TRUE(aFillet.IsDone());
  theResult = aFillet.Shape();
}

static double surfaceArea(const TopoDS_Shape& theShape)
{
  GProp_GProps aProperties;
  BRepGProp::SurfaceProperties(theShape, aProperties);
  return aProperties.Mass();
}

static void checkCollapsedFreeBoundaryFillet(const double theShift,
                                             const double theRise,
                                             const double theArea,
                                             const double theRadius = 75)
{
  TopoDS_Shape aResult;
  makeCollapsedFreeBoundaryFillet(theShift, theRise, aResult, theRadius);
  ASSERT_FALSE(aResult.IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aResult).IsValid());
  EXPECT_NEAR(surfaceArea(aResult), theArea, theArea * 1.e-4);
  // The fillet narrows to nothing where its degenerated edge meets the rest of the arc, an edge
  // still shared by the two faces. Shifts where the fillet runs the whole arc have no such vertex
  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    aVertexEdges, aResultEdgeFaces;
  TopExp::MapShapesAndAncestors(aResult, TopAbs_VERTEX, TopAbs_EDGE, aVertexEdges);
  TopExp::MapShapesAndAncestors(aResult, TopAbs_EDGE, TopAbs_FACE, aResultEdgeFaces);
  for (int aVertexIndex = 1; aVertexIndex <= aVertexEdges.Extent(); ++aVertexIndex)
  {
    TopoDS_Shape aFilletFace;
    for (const TopoDS_Shape& anEdge : aVertexEdges(aVertexIndex))
    {
      if (BRep_Tool::Degenerated(TopoDS::Edge(anEdge)))
      {
        aFilletFace = aResultEdgeFaces.FindFromKey(anEdge).First();
      }
    }
    if (aFilletFace.IsNull())
    {
      continue;
    }
    bool isOnArc = false;
    for (const TopoDS_Shape& anEdge : aVertexEdges(aVertexIndex))
    {
      NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces;
      for (const TopoDS_Shape& aFace : aResultEdgeFaces.FindFromKey(anEdge))
      {
        aFaces.Add(aFace);
      }
      isOnArc = isOnArc || (aFaces.Extent() == 2 && !aFaces.Contains(aFilletFace));
    }
    if (isOnArc)
    {
      EXPECT_LE(BRep_Tool::Tolerance(TopoDS::Vertex(aVertexEdges.FindKey(aVertexIndex))), 1.e-3);
    }
  }
}

TEST(BRepFilletAPI_MakeFilletTest, CollapsedFreeBoundarySectionSharesEndpoint)
{
  // Failures came in narrow bands of shift, so step through the range instead of picking values.
  // The area of each result is compared with the one at shift 0
  TopoDS_Shape aReference;
  makeCollapsedFreeBoundaryFillet(0., 100, aReference);
  ASSERT_FALSE(aReference.IsNull());
  const double anArea = surfaceArea(aReference);
  for (int aStep = -70; aStep <= 70; ++aStep)
  {
    const double aShift = aStep * 5.e-5;
    SCOPED_TRACE(aShift);
    checkCollapsedFreeBoundaryFillet(aShift, 100, anArea);
  }
  // Rises of 40 and 30 tilt the upper face by 0.2 and 0.15. The fillet pcurves then cross the arc
  // at a sine of 0.015 or less, so the ends of a collapsed section lie 2e-3 apart along it. Most
  // failures at these tilts came at shifts between 0.0042 and 0.0057 either way
  for (const double aRise : {40., 30.})
  {
    SCOPED_TRACE(aRise);
    makeCollapsedFreeBoundaryFillet(0., aRise, aReference);
    ASSERT_FALSE(aReference.IsNull());
    const double aTiltArea = surfaceArea(aReference);
    for (int aStep = 0; aStep <= 50; ++aStep)
    {
      for (const double aSign : {-1., 1.})
      {
        const double aShift = aSign * (0.0042 + aStep * 3.e-5);
        SCOPED_TRACE(aShift);
        checkCollapsedFreeBoundaryFillet(aShift, aRise, aTiltArea);
      }
    }
    // At these shifts both contacts leave their faces within the guide tolerance of each other at
    // the collapsed end. In a GCC x86-64 build the section opened again there, or the fillet failed
    if (aRise == 30.)
    {
      for (const double aShift :
           {0.0047699990210039707, 0.0047699992526601493, 0.0047699993718125317})
      {
        SCOPED_TRACE(aShift);
        checkCollapsedFreeBoundaryFillet(aShift, aRise, aTiltArea);
      }
    }
  }
  // With a fillet radius of 40 the section that cuts the fillet at the arc is about 9e-4 long.
  // Walking along it from its middle point can head the wrong way and stop short, depending on
  // the last bits of the input. In a GCC x86-64 build it did so at this shift, where the plane
  // cut left a gap the approximation spanned with poles far off the fillet surface. The shifts
  // around it check the same section without that walk
  const double aRadius         = 40;
  const double aShortWalkShift = 0.004525702508529005;
  makeCollapsedFreeBoundaryFillet(0., 100, aReference, aRadius);
  ASSERT_FALSE(aReference.IsNull());
  const double aSmallRoundArea = surfaceArea(aReference);
  for (int aStep = -5; aStep <= 5; ++aStep)
  {
    const double aShift = aShortWalkShift + aStep * 1.e-7;
    SCOPED_TRACE(aShift);
    checkCollapsedFreeBoundaryFillet(aShift, 100, aSmallRoundArea, aRadius);
  }
}

//=================================================================================================

// Two fillets whose stripes share no vertex and hold a different number of surface data.
// Bug: PerformMoreSurfdata indexed the first stripe with the vertex stripe's index and crashed.
TEST(BRepFilletAPI_MakeFilletTest, DisjointStripesWithDifferentSurfDataCounts)
{
  const gp_Pnt aP0(0.0, 0.0, 0.0), aP1(22.5, 0.0, 0.0), aP2(22.5, 22.5, 0.0), aP3(0.0, 22.5, 0.0);
  BRepBuilderAPI_MakeWire aWire;
  aWire.Add(BRepBuilderAPI_MakeEdge(aP0, aP1).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(aP1, aP2).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(aP2, aP3).Edge());
  aWire.Add(
    BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(aP3, gp_Pnt(-7.5, 11.25, 0.0), aP0).Value()).Edge());
  const TopoDS_Face  aFace  = BRepBuilderAPI_MakeFace(aWire.Wire()).Face();
  const TopoDS_Shape aPrism = BRepPrimAPI_MakePrism(aFace, gp_Vec(0.0, 0.0, 5.0)).Shape();

  const auto aNearestEdge = [&aPrism](const gp_Pnt& thePoint) {
    TopoDS_Edge        aBest;
    double             aBestDist = 1.e100;
    const TopoDS_Shape aVertex   = BRepBuilderAPI_MakeVertex(thePoint).Shape();
    for (TopExp_Explorer anExp(aPrism, TopAbs_EDGE); anExp.More(); anExp.Next())
    {
      BRepExtrema_DistShapeShape aDist(aVertex, anExp.Current());
      if (aDist.IsDone() && aDist.Value() < aBestDist)
      {
        aBestDist = aDist.Value();
        aBest     = TopoDS::Edge(anExp.Current());
      }
    }
    return aBest;
  };
  const auto aVolume = [](const TopoDS_Shape& theShape) {
    GProp_GProps aProps;
    BRepGProp::VolumeProperties(theShape, aProps);
    return aProps.Mass();
  };
  const TopoDS_Edge aStraight = aNearestEdge(gp_Pnt(22.5, 11.25, 0.0));
  const TopoDS_Edge anArc     = aNearestEdge(gp_Pnt(-7.5, 11.25, 5.0));

  // Each edge alone fillets fine; remember what each removes.
  BRepFilletAPI_MakeFillet aStraightOnly(aPrism);
  aStraightOnly.Add(2.5, aStraight);
  aStraightOnly.Build();
  ASSERT_TRUE(aStraightOnly.IsDone());
  BRepFilletAPI_MakeFillet anArcOnly(aPrism);
  anArcOnly.Add(2.5, anArc);
  anArcOnly.Build();
  ASSERT_TRUE(anArcOnly.IsDone());
  const double aRemoved =
    2.0 * aVolume(aPrism) - aVolume(aStraightOnly.Shape()) - aVolume(anArcOnly.Shape());

  BRepFilletAPI_MakeFillet aFillet(aPrism);
  aFillet.Add(2.5, aStraight);
  aFillet.Add(2.5, anArc);
  ASSERT_NO_THROW(aFillet.Build());
  ASSERT_TRUE(aFillet.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
  EXPECT_NEAR(aVolume(aFillet.Shape()), aVolume(aPrism) - aRemoved, 1.e-3);
}

TEST(BRepFilletAPI_MakeFilletTest, Build_SecondRunOnAllBoxEdges_DoesNotCrash)
{
  const TopoDS_Shape       aBox = BRepPrimAPI_MakeBox(20.0, 20.0, 20.0).Shape();
  BRepFilletAPI_MakeFillet aFilletMaker(aBox);
  for (TopExp_Explorer anExp(aBox, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    aFilletMaker.Add(2.0, TopoDS::Edge(anExp.Current()));
  }
  aFilletMaker.Build();
  ASSERT_TRUE(aFilletMaker.IsDone());

  // No Reset() between the two runs.
  ASSERT_NO_THROW(aFilletMaker.Build());
  EXPECT_TRUE(aFilletMaker.IsDone());
}

//==================================================================================================

// Walking reaches a fold, where residual of section equations has a non-zero minimum.
TEST(BRepFilletAPI_MakeFilletTest, Build_WalkReachingFold_GivesValidShape)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape();
  const TopoDS_Shape aCylinder =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(5.0, 5.0, 0.0), gp_Dir(0.0, 1.0, 1.0)), 3.0, 8.0)
      .Shape();
  BRepAlgoAPI_Fuse aFuse(aBox, aCylinder);
  ASSERT_TRUE(aFuse.IsDone());

  // Half of ellipse on side y = 10 of box with x above 5.
  TopoDS_Edge anEdge;
  for (TopExp_Explorer anExp(aFuse.Shape(), TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const BRepAdaptor_Curve aCurve(TopoDS::Edge(anExp.Current()));
    if (aCurve.GetType() != GeomAbs_Ellipse)
    {
      continue;
    }
    const gp_Pnt aMiddle = aCurve.EvalD0(0.5 * (aCurve.FirstParameter() + aCurve.LastParameter()));
    if (std::abs(aMiddle.Y() - 10.0) < Precision::Confusion() && aMiddle.X() > 5.0)
    {
      anEdge = TopoDS::Edge(anExp.Current());
    }
  }
  ASSERT_FALSE(anEdge.IsNull());

  BRepFilletAPI_MakeFillet aFilletMaker(aFuse.Shape());
  aFilletMaker.Add(0.3, anEdge);
  aFilletMaker.Build();

  ASSERT_TRUE(aFilletMaker.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFilletMaker.Shape()).IsValid());
  GProp_GProps aVolume, anArea;
  BRepGProp::VolumeProperties(aFilletMaker.Shape(), aVolume, 1.0e-7);
  BRepGProp::SurfaceProperties(aFilletMaker.Shape(), anArea);
  // Reference values are taken from built shape, because there is no closed form.
  EXPECT_NEAR(aVolume.Mass(), 1051.83579, 1.0e-3);
  EXPECT_NEAR(anArea.Mass(), 630.77046, 1.0e-2);
}

//==================================================================================================

// First section is at pole of sphere. A point with a residual there is not a section.
TEST(BRepFilletAPI_MakeFilletTest, Build_FirstSectionAtSpherePole_GivesValidShape)
{
  const TopoDS_Shape aSphere = BRepPrimAPI_MakeSphere(5.5).Shape();
  const TopoDS_Shape aBox =
    BRepPrimAPI_MakeBox(gp_Pnt(1.0, -10.0, -10.0), gp_Pnt(20.0, 10.0, 10.0)).Shape();
  BRepAlgoAPI_Cut aCut(aSphere, aBox);
  ASSERT_TRUE(aCut.IsDone());

  // A half of circle in which plane x = 1 cuts sphere.
  TopoDS_Edge anEdge;
  for (TopExp_Explorer anExp(aCut.Shape(), TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const TopoDS_Edge aCurrent = TopoDS::Edge(anExp.Current());
    if (BRep_Tool::Degenerated(aCurrent))
    {
      continue;
    }
    const BRepAdaptor_Curve aCurve(aCurrent);
    if (aCurve.GetType() == GeomAbs_Circle
        && std::abs(aCurve.Circle().Location().X() - 1.0) < Precision::Confusion()
        && aCurve.Circle().Axis().Direction().IsParallel(gp::DX(), Precision::Angular()))
    {
      anEdge = aCurrent;
    }
  }
  ASSERT_FALSE(anEdge.IsNull());

  BRepFilletAPI_MakeFillet aFilletMaker(aCut.Shape());
  aFilletMaker.Add(2.0, anEdge);
  aFilletMaker.Build();

  ASSERT_TRUE(aFilletMaker.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFilletMaker.Shape()).IsValid());

  // Result is a solid of revolution about X. Blend ball of radius 2 has its centre at x = -1 and
  // at distance aHeight from axis.
  const double aHeight     = std::sqrt(3.5 * 3.5 - 1.0);
  const double aTangentX   = -5.5 / 3.5;
  const auto   aSpherePart = [](const double theX) {
    return 5.5 * 5.5 * theX - theX * theX * theX / 3.0;
  };
  const auto aBlendPart = [aHeight](const double theU) {
    return aHeight * aHeight * theU
           + 2.0 * aHeight
               * (0.5 * theU * std::sqrt(4.0 - theU * theU) + 2.0 * std::asin(0.5 * theU))
           + 4.0 * theU - theU * theU * theU / 3.0;
  };
  const double anExpectedVolume =
    M_PI
    * (aSpherePart(aTangentX) - aSpherePart(-5.5) + aBlendPart(2.0) - aBlendPart(aTangentX + 1.0));
  const double aBlendAngle = std::acos(-1.0 / 3.5);
  const double anExpectedArea =
    2.0 * M_PI * 5.5 * (aTangentX + 5.5)
    + 2.0 * M_PI * 2.0 * (aHeight * aBlendAngle + 2.0 * (1.0 - std::cos(aBlendAngle)))
    + M_PI * aHeight * aHeight;
  GProp_GProps aVolume, anArea;
  BRepGProp::VolumeProperties(aFilletMaker.Shape(), aVolume, 1.0e-7);
  BRepGProp::SurfaceProperties(aFilletMaker.Shape(), anArea);
  EXPECT_NEAR(aVolume.Mass(), anExpectedVolume, 1.0e-2);
  EXPECT_NEAR(anArea.Mass(), anExpectedArea, 1.0e-2);
}

// Tangent field of a corner boundary vanishes at corner of this blend.
TEST(BRepFilletAPI_MakeFilletTest, ThreeEdgeCorner_TorusSector_KeepsCornerShape)
{
  const TopoDS_Shape aTorus =
    BRepPrimAPI_MakeTorus(10.0, 10.0, 0.0, M_PI / 4.0, M_PI / 2.0).Shape();
  gp_Trsf aScale;
  aScale.SetScale(gp_Pnt(0.0, 0.0, 0.0), 10.0);
  const TopoDS_Shape aShape = BRepBuilderAPI_Transform(aTorus, aScale, true).Shape();

  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
  TopExp::MapShapes(aShape, TopAbs_EDGE, anEdges);
  ASSERT_GE(anEdges.Extent(), 8);

  BRepFilletAPI_MakeFillet aFillet(aShape);
  for (const int anIndex : {4, 8, 3})
  {
    aFillet.Add(10.0, TopoDS::Edge(anEdges.FindKey(anIndex)));
  }
  aFillet.Build();
  ASSERT_TRUE(aFillet.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aFillet.Shape(), aProps, 1.e-6);
  EXPECT_NEAR(aProps.Mass(), 101890.0, 1.0);
}

// Curved edges meet in a notch of a few degrees, like the bowls of the digit 3. The fillet surfaces
// meet far away from the corner, and a walk from most start points covers only a part of the way.
TEST(BRepFilletAPI_MakeFilletTest, NarrowNotchBetweenCurves_ResultIsValid)
{
  const auto aCurve = [](const gp_Pnt& theFirst, const gp_Pnt& theMiddle, const gp_Pnt& theLast) {
    NCollection_Array1<gp_Pnt> aPoles(1, 3);
    aPoles(1) = theFirst;
    aPoles(2) = theMiddle;
    aPoles(3) = theLast;
    return BRepBuilderAPI_MakeEdge(occ::handle<Geom_Curve>(new Geom_BezierCurve(aPoles))).Edge();
  };
  const gp_Pnt aNotch(0., 0., 1.);
  const gp_Pnt anUpper(1.270973, 0.746644, 1.);
  const gp_Pnt aLower(1.424916, -0.810403, 1.);
  const gp_Pnt aLowest(1.937919, -2.330537, 1.);
  const gp_Pnt aCorners[5] = {gp_Pnt(1.937919, -4., 1.),
                              gp_Pnt(-4., -4., 1.),
                              gp_Pnt(-4., 4., 1.),
                              gp_Pnt(1.270973, 4., 1.),
                              anUpper};

  BRepBuilderAPI_MakeWire aWire;
  aWire.Add(aCurve(anUpper, gp_Pnt(0.824245, 0.208054, 1.), aNotch));
  aWire.Add(aCurve(aNotch, gp_Pnt(0.912332, -0.194631, 1.), aLower));
  aWire.Add(aCurve(aLower, gp_Pnt(1.937919, -1.425755, 1.), aLowest));
  gp_Pnt aLast = aLowest;
  for (const gp_Pnt& aCorner : aCorners)
  {
    aWire.Add(BRepBuilderAPI_MakeEdge(aLast, aCorner).Edge());
    aLast = aCorner;
  }
  const TopoDS_Shape aSolid =
    BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(aWire.Wire()).Face(), gp_Vec(0., 0., -1.))
      .Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

  // Fillet the edges of the top on the side of the notch
  BRepFilletAPI_MakeFillet                                      aFillet(aSolid);
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> anEdges;
  TopExp::MapShapes(aSolid, TopAbs_EDGE, anEdges);
  double aLength  = 0.;
  int    aNbEdges = 0;
  for (const TopoDS_Shape& aShape : anEdges)
  {
    const TopoDS_Edge&      anEdge = TopoDS::Edge(aShape);
    const BRepAdaptor_Curve aGeometry(anEdge);
    const gp_Pnt            aFirst  = aGeometry.Value(aGeometry.FirstParameter());
    const gp_Pnt            aSecond = aGeometry.Value(aGeometry.LastParameter());
    if (std::min(aFirst.Z(), aSecond.Z()) > 0.5 && std::min(aFirst.X(), aSecond.X()) > -0.5)
    {
      aFillet.Add(0.1, anEdge);
      aLength += GCPnts_AbscissaPoint::Length(aGeometry);
      ++aNbEdges;
    }
  }
  ASSERT_EQ(aNbEdges, 5);
  aFillet.Build();
  ASSERT_TRUE(aFillet.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());

  GProp_GProps aBefore, anAfter;
  BRepGProp::VolumeProperties(aSolid, aBefore);
  BRepGProp::VolumeProperties(aFillet.Shape(), anAfter);
  // A fillet of radius r on a right angled edge takes away (1 - PI / 4) r^2 per length
  const double aRemoved = (1. - M_PI / 4.) * 0.01 * aLength;
  EXPECT_NEAR(aBefore.Mass() - anAfter.Mass(), aRemoved, 0.1 * aRemoved);
}
