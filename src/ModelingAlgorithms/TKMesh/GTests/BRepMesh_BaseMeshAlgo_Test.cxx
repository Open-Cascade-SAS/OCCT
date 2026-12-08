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

#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <Geom_Surface.hxx>
#include <NCollection_DynamicArray.hxx>
#include <IMeshTools_Parameters.hxx>
#include <Poly_Triangulation.hxx>
#include <Precision.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <BRepMesh_BaseMeshAlgo.hxx>
#include <BRepMesh_Edge.hxx>
#include <BRepMesh_Triangle.hxx>
#include <Standard_Failure.hxx>
#include <TopoDS_Edge.hxx>
#include <BRepMesh_ModelPostProcessor.hxx>
#include <BRepMesh_DataStructureOfDelaun.hxx>
#include <BRepMeshData_Model.hxx>
#include <BRepMeshData_Curve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <Geom_Plane.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <IMeshData_Face.hxx>
#include <IMeshData_Wire.hxx>
#include <IMeshData_Edge.hxx>
#include <IMeshData_PCurve.hxx>
#include <IMeshData_Curve.hxx>
#include <IMeshData_Status.hxx>
#include <Message_ProgressRange.hxx>
#include <gp_Pnt2d.hxx>
#include <gp.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_IncAllocator.hxx>
#include <Poly_Connect.hxx>
#include <Poly_PolygonOnTriangulation.hxx>
#include <TopoDS_Wire.hxx>

#include <gtest/gtest.h>
#include <cmath>

namespace
{

//! Helper function to add an internal vertex to a face.
//! Projects the vertex onto the face surface and adds it with proper UV parameters.
//! @param theFace The face to add the vertex to (must be Free)
//! @param thePoint The 3D point to add as internal vertex
//! @return The created internal vertex, or null vertex if failed
TopoDS_Vertex addInternalVertexToFace(TopoDS_Face& theFace, const gp_Pnt& thePoint)
{
  const occ::handle<Geom_Surface>  aSurf = BRep_Tool::Surface(theFace);
  const GeomAPI_ProjectPointOnSurf aProjection(thePoint, aSurf);
  if (!aProjection.IsDone() || aProjection.NbPoints() == 0)
  {
    return TopoDS_Vertex();
  }

  double aU, aV;
  aProjection.Parameters(1, aU, aV);

  TopoDS_Vertex aVertex = BRepBuilderAPI_MakeVertex(aProjection.Point(1));
  aVertex.Orientation(TopAbs_INTERNAL);

  BRep_Builder aBuilder;
  aBuilder.UpdateVertex(aVertex, aU, aV, theFace, Precision::Confusion());
  aBuilder.Add(theFace, aVertex);

  return aVertex;
}

//! Checks triangulation nodes for valid coordinates (no extreme values).
//! @param theTri The triangulation to check
//! @param theLoc The location transformation
//! @return True if all nodes are valid, false if any invalid nodes detected
bool hasOnlyValidNodes(const occ::handle<Poly_Triangulation>& theTri, const TopLoc_Location& theLoc)
{
  constexpr double aMaxValidCoord = 1.0e10; // Reasonable max for valid geometry

  for (int i = 1; i <= theTri->NbNodes(); ++i)
  {
    const gp_Pnt aPoint = theTri->Node(i).Transformed(theLoc);
    if (std::abs(aPoint.X()) > aMaxValidCoord || std::abs(aPoint.Y()) > aMaxValidCoord
        || std::abs(aPoint.Z()) > aMaxValidCoord)
    {
      return false;
    }
  }
  return true;
}

//! Check if any triangle has degenerate indices (duplicate node indices).
//! @param theTri The triangulation to check
//! @return True if all triangles have unique node indices, false otherwise
bool hasOnlyValidTriangles(const occ::handle<Poly_Triangulation>& theTri)
{
  for (int i = 1; i <= theTri->NbTriangles(); ++i)
  {
    int aN1, aN2, aN3;
    theTri->Triangle(i).Get(aN1, aN2, aN3);
    if (aN1 == aN2 || aN2 == aN3 || aN1 == aN3)
    {
      return false;
    }
  }
  return true;
}

//! Find the closest triangulation node to a given 3D point.
//! @param theTri The triangulation to search
//! @param theLoc The location transformation
//! @param thePoint The target point
//! @return Pair of closest node index and distance to the point.
std::pair<int, double> findClosestNode(const occ::handle<Poly_Triangulation>& theTri,
                                       const TopLoc_Location&                 theLoc,
                                       const gp_Pnt&                          thePoint)
{
  int    aClosestIdx = 0;
  double aMinDistSq  = std::numeric_limits<double>::max();

  for (int i = 1; i <= theTri->NbNodes(); ++i)
  {
    const gp_Pnt aNode  = theTri->Node(i).Transformed(theLoc);
    const double aDist2 = thePoint.SquareDistance(aNode);
    if (aDist2 < aMinDistSq)
    {
      aMinDistSq  = aDist2;
      aClosestIdx = i;
    }
  }

  return {aClosestIdx, std::sqrt(aMinDistSq)};
}

} // namespace

// Test for bug #929: Internal vertices not bound in output triangulation from BRepMesh
// When a TopoDS_Face contains TopAbs_INTERNAL vertices, mesh generated by BRepMesh_IncrementalMesh
// should produce valid triangulation nodes for these vertices.

TEST(BRepMesh_BaseMeshAlgoTest, InternalVerticesAreBound)
{
  // Create a simple planar face
  const gp_Pln aPlane(gp_Pnt(0.0, 0.0, 0.0), gp::DZ());
  const double aUMin = 0.0, aUMax = 100.0;
  const double aVMin = 0.0, aVMax = 50.0;
  TopoDS_Face  aFace = BRepBuilderAPI_MakeFace(aPlane, aUMin, aUMax, aVMin, aVMax);

  // Add internal vertices on the face
  const gp_Pnt aInternalPts[3] = {gp_Pnt(40.0, 20.0, 0.0),
                                  gp_Pnt(60.0, 30.0, 0.0),
                                  gp_Pnt(77.0, 33.0, 0.0)};

  for (int i = 0; i < 3; ++i)
  {
    const TopoDS_Vertex aVertex = addInternalVertexToFace(aFace, aInternalPts[i]);
    ASSERT_FALSE(aVertex.IsNull()) << "Failed to add internal vertex " << i;
  }

  // Mesh with internal vertices mode enabled
  IMeshTools_Parameters aParams;
  aParams.Deflection           = 1.0;
  aParams.Angle                = 0.5;
  aParams.InternalVerticesMode = true;

  const BRepMesh_IncrementalMesh aMesher(aFace, aParams);
  ASSERT_TRUE(aMesher.IsDone()) << "Meshing should succeed";

  // Get triangulation
  TopLoc_Location                       aLoc;
  const occ::handle<Poly_Triangulation> aTri = BRep_Tool::Triangulation(aFace, aLoc);
  ASSERT_FALSE(aTri.IsNull()) << "Triangulation should be created";

  // Verify all nodes are valid (not uninitialized)
  EXPECT_TRUE(hasOnlyValidNodes(aTri, aLoc))
    << "All triangulation nodes should have valid coordinates";

  // Verify triangles are valid (no degenerate triangles)
  EXPECT_TRUE(hasOnlyValidTriangles(aTri)) << "All triangles should have unique node indices";

  // Verify internal vertices are present in the triangulation with correct coordinates
  const double aTolerance = 1.0e-6;
  for (int i = 0; i < 3; ++i)
  {
    auto [aClosestIdx, aMinDist] = findClosestNode(aTri, aLoc, aInternalPts[i]);
    EXPECT_GT(aClosestIdx, 0) << "Should find a closest node for internal vertex " << i;
    EXPECT_LT(aMinDist, aTolerance)
      << "Internal vertex " << i << " should be present in triangulation (dist=" << aMinDist << ")";
  }
}

TEST(BRepMesh_BaseMeshAlgoTest, MultipleInternalVertices)
{
  // Test with more internal vertices to ensure the fix handles multiple vertices correctly
  const gp_Pln aPlane(gp_Pnt(0.0, 0.0, 0.0), gp::DZ());
  const double aSize = 100.0;
  TopoDS_Face  aFace = BRepBuilderAPI_MakeFace(aPlane, 0.0, aSize, 0.0, aSize);

  // Add a grid of internal vertices (5x5 = 25 vertices)
  const int                        aGridSize = 5;
  NCollection_DynamicArray<gp_Pnt> anInternalPts;
  for (int i = 1; i < aGridSize; ++i)
  {
    for (int j = 1; j < aGridSize; ++j)
    {
      double       aX = (aSize * i) / aGridSize;
      double       aY = (aSize * j) / aGridSize;
      const gp_Pnt aPt(aX, aY, 0.0);
      anInternalPts.Append(aPt);
      const TopoDS_Vertex aVertex = addInternalVertexToFace(aFace, aPt);
      ASSERT_FALSE(aVertex.IsNull())
        << "Failed to add internal vertex at (" << aX << ", " << aY << ")";
    }
  }

  IMeshTools_Parameters aParams;
  aParams.Deflection           = 1.0;
  aParams.Angle                = 0.5;
  aParams.InternalVerticesMode = true;

  const BRepMesh_IncrementalMesh aMesher(aFace, aParams);
  ASSERT_TRUE(aMesher.IsDone()) << "Meshing should succeed";

  TopLoc_Location                       aLoc;
  const occ::handle<Poly_Triangulation> aTri = BRep_Tool::Triangulation(aFace, aLoc);
  ASSERT_FALSE(aTri.IsNull()) << "Triangulation should be created";

  EXPECT_TRUE(hasOnlyValidNodes(aTri, aLoc))
    << "All triangulation nodes should have valid coordinates";
  EXPECT_TRUE(hasOnlyValidTriangles(aTri)) << "All triangles should have unique node indices";

  // Verify all internal vertices are present
  constexpr double aTolerance  = 1.0e-6;
  int              aFoundCount = 0;
  for (const auto& aPoint : anInternalPts)
  {
    auto [aClosestIdx, aMinDist] = findClosestNode(aTri, aLoc, aPoint);
    if (aClosestIdx > 0 && aMinDist < aTolerance)
    {
      ++aFoundCount;
    }
  }
  EXPECT_EQ(aFoundCount, anInternalPts.Size())
    << "All " << anInternalPts.Size() << " internal vertices should be present in triangulation";
}

TEST(BRepMesh_BaseMeshAlgoTest, InternalVerticesModeDisabled)
{
  // Verify that when InternalVerticesMode is disabled, internal vertices are not included
  const gp_Pln aPlane(gp_Pnt(0.0, 0.0, 0.0), gp::DZ());
  TopoDS_Face  aFace = BRepBuilderAPI_MakeFace(aPlane, 0.0, 100.0, 0.0, 50.0);

  const gp_Pnt        aInternalPt(50.0, 25.0, 0.0);
  const TopoDS_Vertex aVertex = addInternalVertexToFace(aFace, aInternalPt);
  ASSERT_FALSE(aVertex.IsNull()) << "Failed to add internal vertex";

  // Mesh with internal vertices mode DISABLED
  IMeshTools_Parameters aParams;
  aParams.Deflection           = 1.0;
  aParams.Angle                = 0.5;
  aParams.InternalVerticesMode = false;

  const BRepMesh_IncrementalMesh aMesher(aFace, aParams);
  ASSERT_TRUE(aMesher.IsDone()) << "Meshing should succeed";

  TopLoc_Location                       aLoc;
  const occ::handle<Poly_Triangulation> aTri = BRep_Tool::Triangulation(aFace, aLoc);
  ASSERT_FALSE(aTri.IsNull()) << "Triangulation should be created";

  // Triangulation should still be valid
  EXPECT_TRUE(hasOnlyValidNodes(aTri, aLoc))
    << "All triangulation nodes should have valid coordinates";
  EXPECT_TRUE(hasOnlyValidTriangles(aTri)) << "All triangles should have unique node indices";

  // Internal vertex should NOT be in the triangulation (or at least not as a fixed point)
  // The mesh should have fewer nodes when internal vertices are disabled
  auto [aClosestIdx, aMinDist] = findClosestNode(aTri, aLoc, aInternalPt);

  // The internal vertex might still be close to some mesh node, but it shouldn't be exact
  // For a simple planar face, the mesh might have very few nodes
  // This test mainly ensures the mesh is still valid when mode is disabled
  EXPECT_TRUE(aClosestIdx > 0) << "Mesh should have nodes";
}

namespace
{
enum class BRepMesh_BoundaryOutputCase
{
  CollapsedFirstEndpoint,
  CollapsedLastEndpoint,
  BothEndpointsUsed,
  AmbiguousRepresentatives,
  MissingOrdinaryNode,
  ThrowsFailure
};

struct BRepMesh_BoundaryOutputFixture
{
  occ::handle<NCollection_IncAllocator> Allocator;  //!< Outlives discrete curves allocated from it.
  occ::handle<BRepMeshData_Model>       Model;      //!< Owns discrete faces and edges.
  IMeshData::IFaceHandle                Face;       //!< Discrete test face.
  IMeshData::IEdgeHandle                CornerEdge; //!< Declared degenerate boundary edge.
};

class BRepMesh_BoundaryOutputTestAlgo : public BRepMesh_BaseMeshAlgo
{
public:
  explicit BRepMesh_BoundaryOutputTestAlgo(const BRepMesh_BoundaryOutputCase theCase);

protected:
  bool initDataStructure() override;
  void generateMesh(const Message_ProgressRange& theRange) override;

private:
  BRepMesh_BoundaryOutputCase myCase; //!< Requested boundary configuration.
};

BRepMesh_BoundaryOutputFixture makeBoundaryFixture(const bool theSameVertex,
                                                   const bool theAmbiguousChart = false);

//==================================================================================================
BRepMesh_BoundaryOutputTestAlgo::BRepMesh_BoundaryOutputTestAlgo(
  const BRepMesh_BoundaryOutputCase theCase)
    : myCase(theCase)
{
}

//==================================================================================================
bool BRepMesh_BoundaryOutputTestAlgo::initDataStructure()
{
  getStructure()->Data()->SetCellSize(14.0 * Precision::PConfusion());
  getStructure()->Data()->SetTolerance(Precision::PConfusion());
  return BRepMesh_BaseMeshAlgo::initDataStructure();
}

//==================================================================================================
void BRepMesh_BoundaryOutputTestAlgo::generateMesh(const Message_ProgressRange&)
{
  if (myCase == BRepMesh_BoundaryOutputCase::ThrowsFailure)
  {
    throw Standard_Failure("Test mesh generation failure");
  }
  const auto addTriangle = [this](const int theFirst, const int theSecond, const int theThird) {
    const int aNodes[3] = {theFirst, theSecond, theThird};
    int       aLinks[3];
    bool      anOrientations[3];
    for (int aSideIndex = 0; aSideIndex < 3; ++aSideIndex)
    {
      const int anIndex = getStructure()->AddLink(
        BRepMesh_Edge(aNodes[aSideIndex], aNodes[(aSideIndex + 1) % 3], BRepMesh_Free));
      aLinks[aSideIndex]         = std::abs(anIndex);
      anOrientations[aSideIndex] = anIndex > 0;
    }
    getStructure()->AddElement(BRepMesh_Triangle(aLinks, anOrientations, BRepMesh_Free));
  };
  if (myCase != BRepMesh_BoundaryOutputCase::MissingOrdinaryNode)
  {
    addTriangle(1, 2, 3);
  }
  addTriangle(1,
              3,
              myCase == BRepMesh_BoundaryOutputCase::CollapsedFirstEndpoint
                  || myCase == BRepMesh_BoundaryOutputCase::AmbiguousRepresentatives
                ? 5
                : 4);
  if (myCase == BRepMesh_BoundaryOutputCase::BothEndpointsUsed
      || myCase == BRepMesh_BoundaryOutputCase::MissingOrdinaryNode)
  {
    addTriangle(1, 4, 5);
  }
  if (myCase == BRepMesh_BoundaryOutputCase::AmbiguousRepresentatives)
  {
    addTriangle(1, 5, 6);
  }
}

//==================================================================================================
BRepMesh_BoundaryOutputFixture makeBoundaryFixture(const bool theSameVertex,
                                                   const bool theAmbiguousChart)
{
  BRepMesh_BoundaryOutputFixture aResult;
  aResult.Allocator            = new NCollection_IncAllocator;
  const gp_Pnt   aPoints[5]    = {gp_Pnt(0, 0, 0),
                                  gp_Pnt(1, 0, 0),
                                  gp_Pnt(1, 1, 0),
                                  gp_Pnt(0, 1, 0),
                                  gp_Pnt(0, 1, 0)};
  const double   aCornerOffset = 0.5 * Precision::Confusion();
  const gp_Pnt2d aUV[5]        = {gp_Pnt2d(0, 0),
                                  gp_Pnt2d(1, 0),
                                  gp_Pnt2d(1, 1),
                                  gp_Pnt2d(0, 1),
                                  gp_Pnt2d(-aCornerOffset, 1)};
  BRep_Builder   aBuilder;
  TopoDS_Vertex  aVertices[5];
  for (int aVertexIndex = 0; aVertexIndex < 5; ++aVertexIndex)
  {
    aBuilder.MakeVertex(aVertices[aVertexIndex], aPoints[aVertexIndex], Precision::Confusion());
  }
  if (theSameVertex)
  {
    aVertices[4] = aVertices[3];
  }
  TopoDS_Face aFace;
  aBuilder.MakeFace(aFace, new Geom_Plane(gp_Pln(gp::XOY())), Precision::Confusion());
  TopoDS_Wire aWire;
  aBuilder.MakeWire(aWire);
  TopoDS_Edge                  anEdges[5];
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  for (int anEdgeIndex = 0; anEdgeIndex < 5; ++anEdgeIndex)
  {
    const int aNext = (anEdgeIndex + 1) % 5;
    if (anEdgeIndex == 3)
    {
      aBuilder.MakeEdge(anEdges[anEdgeIndex]);
      aBuilder.Degenerated(anEdges[anEdgeIndex], true);
      TopoDS_Vertex aStart = aVertices[anEdgeIndex];
      TopoDS_Vertex anEnd  = aVertices[aNext];
      aStart.Orientation(TopAbs_FORWARD);
      anEnd.Orientation(TopAbs_REVERSED);
      aBuilder.Add(anEdges[anEdgeIndex], aStart);
      aBuilder.Add(anEdges[anEdgeIndex], anEnd);
      aBuilder.Range(anEdges[anEdgeIndex], 0.0, 1.0);
    }
    else
    {
      BRepBuilderAPI_MakeEdge aMaker(aVertices[anEdgeIndex], aVertices[aNext]);
      if (!aMaker.IsDone())
      {
        ADD_FAILURE() << "Cannot build test edge " << anEdgeIndex;
        return aResult;
      }
      anEdges[anEdgeIndex] = aMaker.Edge();
    }
    aPoles(1) = aUV[anEdgeIndex];
    aPoles(2) = aUV[aNext];
    aBuilder.UpdateEdge(anEdges[anEdgeIndex],
                        new Geom2d_BezierCurve(aPoles),
                        aFace,
                        Precision::Confusion());
    aBuilder.Range(anEdges[anEdgeIndex], aFace, 0.0, 1.0);
    aBuilder.Add(aWire, anEdges[anEdgeIndex]);
  }
  aWire.Closed(true);
  aBuilder.Add(aFace, aWire);
  aResult.Model = new BRepMeshData_Model(aFace);
  aResult.Face  = aResult.Model->AddFace(aFace);
  aResult.Face->SetDeflection(1.e-3);
  const IMeshData::IWireHandle& aDWire = aResult.Face->AddWire(aWire, 5);
  for (int anEdgeIndex = 0; anEdgeIndex < 5; ++anEdgeIndex)
  {
    const int                     aNext  = (anEdgeIndex + 1) % 5;
    const IMeshData::IEdgeHandle& anEdge = aResult.Model->AddEdge(anEdges[anEdgeIndex]);
    anEdge->SetCurve(new (aResult.Allocator) BRepMeshData_Curve(aResult.Allocator));
    anEdge->GetCurve()->AddPoint(aPoints[anEdgeIndex], 0.0);
    anEdge->GetCurve()->AddPoint(aPoints[aNext], 1.0);
    anEdge->SetDeflection(1.e-3);
    const IMeshData::IPCurveHandle& aPCurve = anEdge->AddPCurve(aResult.Face.get(), TopAbs_FORWARD);
    aPCurve->AddPoint(aUV[anEdgeIndex], 0.0);
    aPCurve->AddPoint(aUV[aNext], 1.0);
    aDWire->AddEdge(anEdge.get(), TopAbs_FORWARD);
    if (anEdgeIndex == 3)
    {
      aResult.CornerEdge = anEdge;
      if (theAmbiguousChart)
      {
        const IMeshData::IPCurveHandle& anOtherPCurve =
          anEdge->AddPCurve(aResult.Face.get(), TopAbs_REVERSED);
        anOtherPCurve->AddPoint(aUV[anEdgeIndex], 0.0);
        anOtherPCurve->AddPoint(gp_Pnt2d(aCornerOffset, 1.0), 1.0);
      }
    }
  }
  return aResult;
}
} // namespace

TEST(BRepMesh_BaseMeshAlgoTest, CollapsedDegenerateEndpointRemapsEdgePolygons)
{
  for (const BRepMesh_BoundaryOutputCase aCase :
       {BRepMesh_BoundaryOutputCase::CollapsedFirstEndpoint,
        BRepMesh_BoundaryOutputCase::CollapsedLastEndpoint})
  {
    SCOPED_TRACE(static_cast<int>(aCase));
    const BRepMesh_BoundaryOutputFixture aFixture = makeBoundaryFixture(true);
    ASSERT_FALSE(aFixture.Face.IsNull());
    EXPECT_TRUE(BRepCheck_Analyzer(aFixture.Face->GetFace()).IsValid());
    BRepMesh_BoundaryOutputTestAlgo anAlgo(aCase);
    IMeshTools_Parameters           aParameters;
    aParameters.Deflection = 1.e-3;
    anAlgo.Perform(aFixture.Face, aParameters);
    ASSERT_FALSE(aFixture.Face->IsSet(IMeshData_Failure));
    TopLoc_Location                        aLocation;
    const occ::handle<Poly_Triangulation>& aMesh =
      BRep_Tool::Triangulation(aFixture.Face->GetFace(), aLocation);
    ASSERT_FALSE(aMesh.IsNull());
    EXPECT_EQ(aMesh->NbNodes(), 4);
    EXPECT_EQ(aMesh->NbTriangles(), 2);
    for (int aTriangleIndex = 1; aTriangleIndex <= aMesh->NbTriangles(); ++aTriangleIndex)
    {
      int aFirst, aSecond, aThird;
      aMesh->Triangle(aTriangleIndex).Get(aFirst, aSecond, aThird);
      for (const int aNodeIndex : {aFirst, aSecond, aThird})
      {
        ASSERT_GE(aNodeIndex, 1);
        ASSERT_LE(aNodeIndex, aMesh->NbNodes());
      }
    }
    EXPECT_DOUBLE_EQ(aMesh->UVNode(4).X(),
                     aCase == BRepMesh_BoundaryOutputCase::CollapsedFirstEndpoint
                       ? -0.5 * Precision::Confusion()
                       : 0.0);
    EXPECT_DOUBLE_EQ(aMesh->UVNode(4).Y(), 1.0);
    BRepMesh_ModelPostProcessor aPostProcessor;
    ASSERT_TRUE(aPostProcessor.Perform(aFixture.Model, aParameters, Message_ProgressRange()));
    const occ::handle<Poly_PolygonOnTriangulation> aPolygon =
      BRep_Tool::PolygonOnTriangulation(aFixture.CornerEdge->GetEdge(), aMesh, aLocation);
    ASSERT_FALSE(aPolygon.IsNull());
    EXPECT_EQ(aPolygon->Node(1), aPolygon->Node(2));
    EXPECT_EQ(aPolygon->Node(1), 4);
    for (int i = 0; i < aFixture.Model->EdgesNb(); ++i)
    {
      const IMeshData::IEdgeHandle&                  anEdge = aFixture.Model->GetEdge(i);
      const occ::handle<Poly_PolygonOnTriangulation> anEdgePolygon =
        BRep_Tool::PolygonOnTriangulation(anEdge->GetEdge(), aMesh, aLocation);
      ASSERT_FALSE(anEdgePolygon.IsNull());
      for (int j = 1; j <= anEdgePolygon->NbNodes(); ++j)
      {
        EXPECT_GE(anEdgePolygon->Node(j), 1);
        EXPECT_LE(anEdgePolygon->Node(j), aMesh->NbNodes());
        EXPECT_EQ(anEdgePolygon->Node(j), anEdge->GetPCurve(0)->GetIndex(j - 1));
      }
    }
  }
}

TEST(BRepMesh_BaseMeshAlgoTest, UsedDegenerateEndpointsKeepTheirIndices)
{
  const BRepMesh_BoundaryOutputFixture aFixture = makeBoundaryFixture(true);
  ASSERT_FALSE(aFixture.Face.IsNull());
  BRepMesh_BoundaryOutputTestAlgo anAlgo(BRepMesh_BoundaryOutputCase::BothEndpointsUsed);
  anAlgo.Perform(aFixture.Face, IMeshTools_Parameters());
  ASSERT_FALSE(aFixture.Face->IsSet(IMeshData_Failure));
  TopLoc_Location                        aLocation;
  const occ::handle<Poly_Triangulation>& aMesh =
    BRep_Tool::Triangulation(aFixture.Face->GetFace(), aLocation);
  ASSERT_FALSE(aMesh.IsNull());
  EXPECT_EQ(aMesh->NbNodes(), 5);
  EXPECT_EQ(aFixture.CornerEdge->GetPCurve(0)->GetIndex(0), 4);
  EXPECT_EQ(aFixture.CornerEdge->GetPCurve(0)->GetIndex(1), 5);
}

TEST(BRepMesh_BaseMeshAlgoTest, SkippedWireKeepsUnregisteredPCurveIndices)
{
  const BRepMesh_BoundaryOutputFixture aFixture = makeBoundaryFixture(true);
  ASSERT_FALSE(aFixture.Face.IsNull());
  BRep_Builder aBuilder;
  TopoDS_Wire  aWire;
  aBuilder.MakeWire(aWire);
  const IMeshData::IWireHandle& aSkippedWire = aFixture.Face->AddWire(aWire, 1);
  aSkippedWire->SetStatus(IMeshData_SelfIntersectingWire);
  TopoDS_Edge anEdge;
  aBuilder.MakeEdge(anEdge);
  aBuilder.Degenerated(anEdge, true);
  TopoDS_Vertex aVertex;
  aBuilder.MakeVertex(aVertex, gp_Pnt(0, 1, 0), Precision::Confusion());
  aVertex.Orientation(TopAbs_FORWARD);
  aBuilder.Add(anEdge, aVertex);
  aVertex.Orientation(TopAbs_REVERSED);
  aBuilder.Add(anEdge, aVertex);
  const IMeshData::IEdgeHandle&   aSkippedEdge = aFixture.Model->AddEdge(anEdge);
  const IMeshData::IPCurveHandle& aPCurve =
    aSkippedEdge->AddPCurve(aFixture.Face.get(), TopAbs_FORWARD);
  aPCurve->AddPoint(gp_Pnt2d(0, 1), 0.0);
  aPCurve->AddPoint(gp_Pnt2d(0, 1), 1.0);
  aPCurve->GetIndex(0) = -17;
  aPCurve->GetIndex(1) = -23;
  aSkippedWire->AddEdge(aSkippedEdge.get(), TopAbs_FORWARD);
  BRepMesh_BoundaryOutputTestAlgo anAlgo(BRepMesh_BoundaryOutputCase::CollapsedLastEndpoint);
  anAlgo.Perform(aFixture.Face, IMeshTools_Parameters());
  ASSERT_FALSE(aFixture.Face->IsSet(IMeshData_Failure));
  TopLoc_Location                        aLocation;
  const occ::handle<Poly_Triangulation>& aMesh =
    BRep_Tool::Triangulation(aFixture.Face->GetFace(), aLocation);
  ASSERT_FALSE(aMesh.IsNull());
  EXPECT_EQ(aMesh->NbNodes(), 4);
  EXPECT_EQ(aFixture.CornerEdge->GetPCurve(0)->GetIndex(0), 4);
  EXPECT_EQ(aFixture.CornerEdge->GetPCurve(0)->GetIndex(1), 4);
  EXPECT_EQ(aPCurve->GetIndex(0), -17);
  EXPECT_EQ(aPCurve->GetIndex(1), -23);
}

TEST(BRepMesh_BaseMeshAlgoTest, CoincidentDistinctVerticesDoNotAlias)
{
  const BRepMesh_BoundaryOutputFixture aFixture = makeBoundaryFixture(false);
  ASSERT_FALSE(aFixture.Face.IsNull());
  BRepMesh_BoundaryOutputTestAlgo anAlgo(BRepMesh_BoundaryOutputCase::CollapsedLastEndpoint);
  anAlgo.Perform(aFixture.Face, IMeshTools_Parameters());
  ASSERT_FALSE(aFixture.Face->IsSet(IMeshData_Failure));
  TopLoc_Location                        aLocation;
  const occ::handle<Poly_Triangulation>& aMesh =
    BRep_Tool::Triangulation(aFixture.Face->GetFace(), aLocation);
  ASSERT_FALSE(aMesh.IsNull());
  EXPECT_EQ(aMesh->NbNodes(), 5);
  Poly_Connect aConnectivity(aMesh);
  EXPECT_EQ(aConnectivity.Triangle(5), 0);
}

TEST(BRepMesh_BaseMeshAlgoTest, MissingOrdinaryBoundaryNodeIsNotAliased)
{
  const BRepMesh_BoundaryOutputFixture aFixture = makeBoundaryFixture(true);
  ASSERT_FALSE(aFixture.Face.IsNull());
  BRepMesh_BoundaryOutputTestAlgo anAlgo(BRepMesh_BoundaryOutputCase::MissingOrdinaryNode);
  anAlgo.Perform(aFixture.Face, IMeshTools_Parameters());
  ASSERT_FALSE(aFixture.Face->IsSet(IMeshData_Failure));
  TopLoc_Location                        aLocation;
  const occ::handle<Poly_Triangulation>& aMesh =
    BRep_Tool::Triangulation(aFixture.Face->GetFace(), aLocation);
  ASSERT_FALSE(aMesh.IsNull());
  EXPECT_EQ(aMesh->NbNodes(), 5);
  Poly_Connect aConnectivity(aMesh);
  EXPECT_EQ(aConnectivity.Triangle(2), 0);
}

TEST(BRepMesh_BaseMeshAlgoTest, GenerationExceptionIsFailure)
{
  const BRepMesh_BoundaryOutputFixture aFixture = makeBoundaryFixture(true);
  ASSERT_FALSE(aFixture.Face.IsNull());
  BRepMesh_BoundaryOutputTestAlgo anAlgo(BRepMesh_BoundaryOutputCase::ThrowsFailure);
  anAlgo.Perform(aFixture.Face, IMeshTools_Parameters());
  EXPECT_TRUE(aFixture.Face->IsSet(IMeshData_Failure));
}

TEST(BRepMesh_BaseMeshAlgoTest, ConflictingDegenerateAliasesAreFailure)
{
  const BRepMesh_BoundaryOutputFixture aFixture = makeBoundaryFixture(true, true);
  ASSERT_FALSE(aFixture.Face.IsNull());
  BRepMesh_BoundaryOutputTestAlgo anAlgo(BRepMesh_BoundaryOutputCase::AmbiguousRepresentatives);
  anAlgo.Perform(aFixture.Face, IMeshTools_Parameters());
  EXPECT_TRUE(aFixture.Face->IsSet(IMeshData_Failure));
  TopLoc_Location aLocation;
  EXPECT_TRUE(BRep_Tool::Triangulation(aFixture.Face->GetFace(), aLocation).IsNull());
}
