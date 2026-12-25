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
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <gp_Vec.hxx>
#include <BRepMesh_Delaun.hxx>
#include <BRepMesh_MeshTool.hxx>
#include <BRepMesh_CircleTool.hxx>
#include <BRepMesh_DataStructureOfDelaun.hxx>
#include <BRepMesh_Edge.hxx>
#include <BRepMesh_Triangle.hxx>
#include <BRepMesh_Vertex.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <Geom_Plane.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_IncAllocator.hxx>
#include <NCollection_LinearVector.hxx>
#include <NCollection_Shared.hxx>
#include <NCollection_DynamicArray.hxx>
#include <Poly_Triangulation.hxx>
#include <Precision.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Pln.hxx>
#include <gp_Vec2d.hxx>
#include <gp_XY.hxx>

#include <cmath>
#include <gtest/gtest.h>

namespace
{
//! Result of triangulating closed frontier loops.
struct FrontierLoopsMesh
{
  double PolygonArea   = 0.0;  //!< signed area enclosed by the loops
  double MeshArea      = 0.0;  //!< sum of signed triangle areas
  bool   IsFrontierMet = true; //!< every loop link has exactly one triangle
  bool   IsOriented    = true; //!< every triangle has positive area
  bool   IsDelaunay    = true; //!< no free link can be replaced by a better diagonal
};

//==================================================================================================

//! Checks the Delaunay property of a free link shared by two triangles: the sum of the angles
//! opposite to the link does not exceed PI. A link that is the only diagonal is accepted.
bool isDelaunayLink(const occ::handle<BRepMesh_DataStructureOfDelaun>& theMesh, const int theLink)
{
  const BRepMesh_PairOfIndex& aPair = theMesh->ElementsConnectedTo(theLink);
  const BRepMesh_Edge&        aLink = theMesh->GetLink(theLink);
  if (aLink.Movability() != BRepMesh_Free || aPair.Extent() != 2)
  {
    return true;
  }

  const gp_XY& aFirst = theMesh->GetNode(aLink.FirstNode()).Coord();
  const gp_XY& aLast  = theMesh->GetNode(aLink.LastNode()).Coord();
  gp_XY        anOpposite[2];
  double       anAngleSum = 0.0;
  for (int aTriIt = 0; aTriIt < 2; ++aTriIt)
  {
    int aNodes[3];
    theMesh->ElementNodes(theMesh->GetElement(aPair.Index(aTriIt + 1)), aNodes);
    for (const int aNode : aNodes)
    {
      if (aNode != aLink.FirstNode() && aNode != aLink.LastNode())
      {
        anOpposite[aTriIt] = theMesh->GetNode(aNode).Coord();
      }
    }
    const gp_XY aDir1 = aFirst - anOpposite[aTriIt];
    const gp_XY aDir2 = aLast - anOpposite[aTriIt];
    anAngleSum += std::atan2(std::abs(aDir1.Crossed(aDir2)), aDir1.Dot(aDir2));
  }

  const gp_XY aDiagonal = anOpposite[1] - anOpposite[0];
  const bool  isConvex =
    aDiagonal.Crossed(aFirst - anOpposite[0]) * aDiagonal.Crossed(aLast - anOpposite[0]) < 0.0;
  return !isConvex || anAngleSum < M_PI + Precision::Angular();
}

//==================================================================================================

//! Triangulates the frontier loops: the outer loop counterclockwise, holes clockwise.
FrontierLoopsMesh meshFrontierLoops(const NCollection_Array1<gp_XY>* const theLoops[],
                                    const int                              theNbLoops)
{
  const occ::handle<BRepMesh_DataStructureOfDelaun> aMesh =
    new BRepMesh_DataStructureOfDelaun(new NCollection_IncAllocator);
  aMesh->Data()->SetTolerance(Precision::PConfusion());

  FrontierLoopsMesh             aResult;
  IMeshData::VectorOfInteger    aVertices;
  NCollection_LinearVector<int> aLinks;
  for (int aLoopIt = 0; aLoopIt < theNbLoops; ++aLoopIt)
  {
    const NCollection_Array1<gp_XY>& aLoop  = *theLoops[aLoopIt];
    const int                        aFirst = aVertices.Length();
    for (const gp_XY& aPoint : aLoop)
    {
      aVertices.Append(aMesh->AddNode(BRepMesh_Vertex(aPoint, 0, BRepMesh_Frontier)));
    }
    for (size_t aPntIt = 0; aPntIt < aLoop.Size(); ++aPntIt)
    {
      const size_t aNext = (aPntIt + 1) % aLoop.Size();
      aLinks.Append(aMesh->AddLink(BRepMesh_Edge(aVertices(aFirst + static_cast<int>(aPntIt)),
                                                 aVertices(aFirst + static_cast<int>(aNext)),
                                                 BRepMesh_Frontier)));
      aResult.PolygonArea += 0.5 * aLoop.At(aPntIt).Crossed(aLoop.At(aNext));
    }
  }

  BRepMesh_Delaun aTriangulator(aMesh, aVertices, 4, 4);
  for (const int aLink : aLinks)
  {
    aResult.IsFrontierMet =
      aResult.IsFrontierMet && aMesh->ElementsConnectedTo(std::abs(aLink)).Extent() == 1;
  }
  for (const int aTriangle : aMesh->ElementsOfDomain())
  {
    int aNodes[3];
    aMesh->ElementNodes(aMesh->GetElement(aTriangle), aNodes);
    const gp_XY& aP0    = aMesh->GetNode(aNodes[0]).Coord();
    const gp_XY& aP1    = aMesh->GetNode(aNodes[1]).Coord();
    const gp_XY& aP2    = aMesh->GetNode(aNodes[2]).Coord();
    const double anArea = 0.5 * (aP1 - aP0).Crossed(aP2 - aP0);
    aResult.IsOriented  = aResult.IsOriented && anArea > 0.0;
    aResult.MeshArea += anArea;
  }
  for (int aLinkIt = 1; aLinkIt <= aMesh->NbLinks(); ++aLinkIt)
  {
    aResult.IsDelaunay = aResult.IsDelaunay && isDelaunayLink(aMesh, aLinkIt);
  }
  return aResult;
}
} // namespace

TEST(BRepMesh_DelaunTest, CircleSearchIgnoresDeletedVertices)
{
  for (const gp_XY& aDeletedPoint :
       {gp_XY(-100.0, -100.0), gp_XY(-100.0, 100.0), gp_XY(100.0, -100.0), gp_XY(100.0, 100.0)})
  {
    const occ::handle<BRepMesh_DataStructureOfDelaun> aStructure =
      new BRepMesh_DataStructureOfDelaun(new NCollection_IncAllocator);
    const int aNodes[3] = {aStructure->AddNode(BRepMesh_Vertex(0.0, 0.0, BRepMesh_Free)),
                           aStructure->AddNode(BRepMesh_Vertex(1.0, 0.0, BRepMesh_Free)),
                           aStructure->AddNode(BRepMesh_Vertex(0.0, 1.0, BRepMesh_Free))};
    int       aEdges[3];
    bool      anOrientations[3];
    for (int i = 0; i < 3; ++i)
    {
      const int anEdge =
        aStructure->AddLink(BRepMesh_Edge(aNodes[i], aNodes[(i + 1) % 3], BRepMesh_Free));
      aEdges[i]         = std::abs(anEdge);
      anOrientations[i] = anEdge > 0;
    }
    const int aTriangle =
      aStructure->AddElement(BRepMesh_Triangle(aEdges, anOrientations, BRepMesh_Free));
    const int aDeletedNode = aStructure->AddNode(BRepMesh_Vertex(aDeletedPoint, 0, BRepMesh_Free));
    aStructure->RemoveNode(aDeletedNode);
    ASSERT_EQ(aStructure->GetNode(aDeletedNode).Movability(), BRepMesh_Deleted);

    BRepMesh_Delaun                 aMesher(aStructure, 10, 10, true);
    BRepMesh_CircleTool&            aCircles = const_cast<BRepMesh_CircleTool&>(aMesher.Circles());
    const IMeshData::ListOfInteger& anInside = aCircles.Select(gp_XY(0.25, 0.25));
    ASSERT_EQ(anInside.Size(), 1u);
    EXPECT_EQ(anInside.First(), aTriangle);
    for (const gp_XY& anOutside :
         {gp_XY(-0.2, 0.5), gp_XY(1.2, 0.5), gp_XY(0.5, -0.2), gp_XY(0.5, 1.2)})
    {
      EXPECT_TRUE(aCircles.Select(anOutside).IsEmpty());
    }
  }
}

TEST(BRepMesh_DelaunTest, ContainsUsesEdgeToleranceForRefinementNodes)
{
  for (BRepMesh_DegreeOfFreedom aMovability : {BRepMesh_Free, BRepMesh_Frontier, BRepMesh_Fixed})
  {
    SCOPED_TRACE(static_cast<int>(aMovability));
    const occ::handle<BRepMesh_DataStructureOfDelaun> aStructure =
      new BRepMesh_DataStructureOfDelaun(new NCollection_IncAllocator);
    const int aNodes[3] = {aStructure->AddNode(BRepMesh_Vertex(0.0, 0.0, BRepMesh_Free)),
                           aStructure->AddNode(BRepMesh_Vertex(1.0, 0.0, BRepMesh_Free)),
                           aStructure->AddNode(BRepMesh_Vertex(0.0, 1.0, BRepMesh_Free))};
    int       aEdges[3];
    bool      anOrientations[3];
    for (int i = 0; i < 3; ++i)
    {
      const int anEdge =
        aStructure->AddLink(BRepMesh_Edge(aNodes[i], aNodes[(i + 1) % 3], aMovability));
      aEdges[i]         = std::abs(anEdge);
      anOrientations[i] = anEdge > 0;
    }
    const int aTriangle =
      aStructure->AddElement(BRepMesh_Triangle(aEdges, anOrientations, BRepMesh_Free));
    BRepMesh_Delaun  aMesher(aStructure, 2, 2, true);
    int              anEdgeOn     = 0;
    constexpr double aSqTolerance = 1.e-20;
    for (double anOffset : {-1.e-12, 0.0, 1.e-12})
    {
      SCOPED_TRACE(anOffset);
      const BRepMesh_Vertex aPoint(0.5, anOffset, BRepMesh_Free);
      EXPECT_EQ(aMesher.Contains(aTriangle, aPoint, aSqTolerance, anEdgeOn),
                aMovability == BRepMesh_Free);
      if (aMovability == BRepMesh_Free)
      {
        EXPECT_EQ(anEdgeOn, aEdges[0]);
      }
    }
    EXPECT_FALSE(aMesher.Contains(aTriangle,
                                  BRepMesh_Vertex(0.5, -1.e-6, BRepMesh_Free),
                                  aSqTolerance,
                                  anEdgeOn));
    EXPECT_TRUE(aMesher.Contains(aTriangle,
                                 BRepMesh_Vertex(0.25, 0.25, BRepMesh_Free),
                                 aSqTolerance,
                                 anEdgeOn));
    EXPECT_EQ(anEdgeOn, 0);
    const double aTolerance = std::sqrt(aSqTolerance);
    EXPECT_TRUE(aMesher.Contains(aTriangle,
                                 BRepMesh_Vertex(0.5, 2.0 * aTolerance, BRepMesh_Free),
                                 aSqTolerance,
                                 anEdgeOn));
    EXPECT_EQ(anEdgeOn, 0);
    EXPECT_FALSE(aMesher.Contains(aTriangle,
                                  BRepMesh_Vertex(0.5, -2.0 * aTolerance, BRepMesh_Free),
                                  aSqTolerance,
                                  anEdgeOn));
  }
}

// Test for bug 0032395: BRepMesh_Delaun::isVertexInsidePolygon
// The method uses winding number algorithm to check if a point is inside a polygon.
// For CCW polygons, the cumulative angle is -2*PI, but the original code only
// checked for +2*PI. This test verifies that both orientations are handled correctly.

TEST(BRepMesh_DelaunTest, Vec2dAngleSignConvention)
{
  // Verify gp_Vec2d::Angle sign convention used in isVertexInsidePolygon
  // The angle from aPrev to aCur is computed as aCur.Angle(aPrev)

  // Test CCW rotation: from (1,0) to (0,1) is 90 degrees CCW
  gp_Vec2d aVecRight(1.0, 0.0);
  gp_Vec2d aVecUp(0.0, 1.0);

  // aCur.Angle(aPrev) where aCur=up, aPrev=right
  // Going from right to up is CCW, angle should be negative in OCCT convention
  const double anAngleCCW = aVecUp.Angle(aVecRight);
  EXPECT_LT(anAngleCCW, 0.0) << "CCW rotation should give negative angle in OCCT convention";
  EXPECT_NEAR(anAngleCCW, -M_PI_2, Precision::Angular());

  // Test CW rotation: from (0,1) to (1,0) is 90 degrees CW
  const double anAngleCW = aVecRight.Angle(aVecUp);
  EXPECT_GT(anAngleCW, 0.0) << "CW rotation should give positive angle in OCCT convention";
  EXPECT_NEAR(anAngleCW, M_PI_2, Precision::Angular());
}

TEST(BRepMesh_DelaunTest, WindingAngleCCWPolygon)
{
  // Simulate the winding angle calculation for a CCW square polygon
  // with a point at the center
  // Vertices: (1,0), (0,1), (-1,0), (0,-1) - CCW order
  // Center point: (0,0)

  gp_XY aCenter(0.0, 0.0);
  gp_XY aVertices[5] = {
    gp_XY(1.0, 0.0),
    gp_XY(0.0, 1.0),
    gp_XY(-1.0, 0.0),
    gp_XY(0.0, -1.0),
    gp_XY(1.0, 0.0) // Close the polygon
  };

  gp_Vec2d aPrevDir(aVertices[0] - aCenter);
  double   aTotalAngle = 0.0;

  for (int i = 1; i < 5; ++i)
  {
    gp_Vec2d aCurDir(aVertices[i] - aCenter);
    aTotalAngle += aCurDir.Angle(aPrevDir);
    aPrevDir = aCurDir;
  }

  // For CCW polygon with point inside, total angle should be -2*PI
  EXPECT_NEAR(std::abs(aTotalAngle), 2.0 * M_PI, Precision::Angular())
    << "Winding angle magnitude should be 2*PI for point inside polygon";

  // The fix checks std::abs(std::abs(aTotalAng) - Angle2PI), so both +2PI and -2PI work
  const double Angle2PI       = 2.0 * M_PI;
  const bool   isInsideOldFix = std::abs(Angle2PI - aTotalAngle) <= Precision::Angular();
  const bool   isInsideNewFix = std::abs(std::abs(aTotalAngle) - Angle2PI) <= Precision::Angular();

  EXPECT_FALSE(isInsideOldFix) << "Old check fails for CCW polygon (angle is negative)";
  EXPECT_TRUE(isInsideNewFix) << "New check handles both CCW and CW polygons";
}

TEST(BRepMesh_DelaunTest, WindingAngleCWPolygon)
{
  // Simulate the winding angle calculation for a CW square polygon
  // Vertices in CW order: (1,0), (0,-1), (-1,0), (0,1)
  // Center point: (0,0)

  gp_XY aCenter(0.0, 0.0);
  gp_XY aVertices[5] = {
    gp_XY(1.0, 0.0),
    gp_XY(0.0, -1.0),
    gp_XY(-1.0, 0.0),
    gp_XY(0.0, 1.0),
    gp_XY(1.0, 0.0) // Close the polygon
  };

  gp_Vec2d aPrevDir(aVertices[0] - aCenter);
  double   aTotalAngle = 0.0;

  for (int i = 1; i < 5; ++i)
  {
    gp_Vec2d aCurDir(aVertices[i] - aCenter);
    aTotalAngle += aCurDir.Angle(aPrevDir);
    aPrevDir = aCurDir;
  }

  // For CW polygon with point inside, total angle should be +2*PI
  EXPECT_NEAR(aTotalAngle, 2.0 * M_PI, Precision::Angular())
    << "Winding angle should be +2*PI for CW polygon";

  const double Angle2PI       = 2.0 * M_PI;
  const bool   isInsideOldFix = std::abs(Angle2PI - aTotalAngle) <= Precision::Angular();
  const bool   isInsideNewFix = std::abs(std::abs(aTotalAngle) - Angle2PI) <= Precision::Angular();

  EXPECT_TRUE(isInsideOldFix) << "Old check works for CW polygon";
  EXPECT_TRUE(isInsideNewFix) << "New check also works for CW polygon";
}

TEST(BRepMesh_DelaunTest, MeshPlanarFaceWithHole)
{
  // Create a planar face with a hole - this exercises the Delaunay triangulation
  // code path that uses isVertexInsidePolygon during mesh refinement

  // Outer wire: square 10x10 centered at origin
  gp_Pnt aP1(-5.0, -5.0, 0.0);
  gp_Pnt aP2(5.0, -5.0, 0.0);
  gp_Pnt aP3(5.0, 5.0, 0.0);
  gp_Pnt aP4(-5.0, 5.0, 0.0);

  BRepBuilderAPI_MakeWire anOuterWireMaker;
  anOuterWireMaker.Add(BRepBuilderAPI_MakeEdge(aP1, aP2));
  anOuterWireMaker.Add(BRepBuilderAPI_MakeEdge(aP2, aP3));
  anOuterWireMaker.Add(BRepBuilderAPI_MakeEdge(aP3, aP4));
  anOuterWireMaker.Add(BRepBuilderAPI_MakeEdge(aP4, aP1));
  ASSERT_TRUE(anOuterWireMaker.IsDone());

  // Inner wire (hole): smaller square 2x2 centered at origin
  gp_Pnt aH1(-1.0, -1.0, 0.0);
  gp_Pnt aH2(1.0, -1.0, 0.0);
  gp_Pnt aH3(1.0, 1.0, 0.0);
  gp_Pnt aH4(-1.0, 1.0, 0.0);

  BRepBuilderAPI_MakeWire anInnerWireMaker;
  anInnerWireMaker.Add(BRepBuilderAPI_MakeEdge(aH1, aH2));
  anInnerWireMaker.Add(BRepBuilderAPI_MakeEdge(aH2, aH3));
  anInnerWireMaker.Add(BRepBuilderAPI_MakeEdge(aH3, aH4));
  anInnerWireMaker.Add(BRepBuilderAPI_MakeEdge(aH4, aH1));
  ASSERT_TRUE(anInnerWireMaker.IsDone());

  // Create face with hole
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp::Origin(), gp::DZ()));
  BRepBuilderAPI_MakeFace aFaceMaker(aPlane, anOuterWireMaker.Wire());
  TopoDS_Wire             anInnerWire = anInnerWireMaker.Wire();
  anInnerWire.Reverse();
  aFaceMaker.Add(anInnerWire);
  ASSERT_TRUE(aFaceMaker.IsDone());

  TopoDS_Face aFace = aFaceMaker.Face();
  ASSERT_TRUE(BRepCheck_Analyzer(aFace).IsValid()) << "The hole fixture must be a valid face";
  GProp_GProps aProperties;
  BRepGProp::SurfaceProperties(aFace, aProperties);
  EXPECT_DOUBLE_EQ(aProperties.Mass(), 96.0);

  // Mesh the face
  BRepMesh_IncrementalMesh aMesher(aFace, 0.1);
  EXPECT_TRUE(aMesher.IsDone()) << "Meshing should succeed";

  // Verify triangulation exists
  TopLoc_Location                       aLoc;
  const occ::handle<Poly_Triangulation> aTri = BRep_Tool::Triangulation(aFace, aLoc);
  ASSERT_FALSE(aTri.IsNull()) << "Triangulation should be created";
  EXPECT_GT(aTri->NbTriangles(), 0) << "Should have triangles";
  EXPECT_GT(aTri->NbNodes(), 0) << "Should have nodes";
  double aMeshArea = 0.0;
  for (int aTriangleIndex = 1; aTriangleIndex <= aTri->NbTriangles(); ++aTriangleIndex)
  {
    int aFirst, aSecond, aThird;
    aTri->Triangle(aTriangleIndex).Get(aFirst, aSecond, aThird);
    const gp_Vec aSide1(aTri->Node(aFirst), aTri->Node(aSecond));
    const gp_Vec aSide2(aTri->Node(aFirst), aTri->Node(aThird));
    aMeshArea += 0.5 * aSide1.Crossed(aSide2).Magnitude();
  }
  EXPECT_DOUBLE_EQ(aMeshArea, 96.0);
}

TEST(BRepMesh_DelaunTest, MeshBoxAllFaces)
{
  // Create and mesh a box - tests triangulation on faces with different orientations
  TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape();

  BRepMesh_IncrementalMesh aMesher(aBox, 0.5);
  EXPECT_TRUE(aMesher.IsDone()) << "Meshing should succeed";

  // Verify all faces are triangulated
  int aFaceCount = 0;
  for (TopExp_Explorer anExp(aBox, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face&                    aFace = TopoDS::Face(anExp.Current());
    TopLoc_Location                       aLoc;
    const occ::handle<Poly_Triangulation> aTri = BRep_Tool::Triangulation(aFace, aLoc);

    EXPECT_FALSE(aTri.IsNull()) << "Face " << aFaceCount << " should have triangulation";
    if (!aTri.IsNull())
    {
      EXPECT_GT(aTri->NbTriangles(), 0) << "Face " << aFaceCount << " should have triangles";
    }
    ++aFaceCount;
  }

  EXPECT_EQ(aFaceCount, 6) << "Box should have 6 faces";
}

TEST(BRepMesh_DelaunTest, MeshCylinderCurvedFaces)
{
  // Create and mesh a cylinder - curved faces may have different polygon orientations
  TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(5.0, 10.0).Shape();

  BRepMesh_IncrementalMesh aMesher(aCylinder, 0.5);
  EXPECT_TRUE(aMesher.IsDone()) << "Meshing should succeed";

  // Verify faces are triangulated
  int aTotalTriangles = 0;
  for (TopExp_Explorer anExp(aCylinder, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face&                    aFace = TopoDS::Face(anExp.Current());
    TopLoc_Location                       aLoc;
    const occ::handle<Poly_Triangulation> aTri = BRep_Tool::Triangulation(aFace, aLoc);

    EXPECT_FALSE(aTri.IsNull()) << "Face should have triangulation";
    if (!aTri.IsNull())
    {
      aTotalTriangles += aTri->NbTriangles();
    }
  }

  EXPECT_GT(aTotalTriangles, 0) << "Cylinder should have triangles";
}

TEST(BRepMesh_DelaunTest, InteriorPointNearLongFrontierIsInserted)
{
  for (const double aScale : {.1, 1., 10.})
  {
    const occ::handle<BRepMesh_DataStructureOfDelaun> aStructure =
      new BRepMesh_DataStructureOfDelaun(new NCollection_IncAllocator);
    aStructure->Data()->SetTolerance(Precision::PConfusion());
    const int aNodes[3] = {
      aStructure->AddNode(BRepMesh_Vertex(0., 0., BRepMesh_Frontier)),
      aStructure->AddNode(BRepMesh_Vertex(aScale, 0., BRepMesh_Frontier)),
      aStructure->AddNode(BRepMesh_Vertex(.5 * aScale, .25 * aScale, BRepMesh_Frontier))};
    int  aEdges[3];
    bool anOrientations[3];
    for (int anIndex = 0; anIndex < 3; ++anIndex)
    {
      const int anEdge = aStructure->AddLink(
        BRepMesh_Edge(aNodes[anIndex], aNodes[(anIndex + 1) % 3], BRepMesh_Frontier));
      aEdges[anIndex]         = std::abs(anEdge);
      anOrientations[anIndex] = anEdge > 0;
    }
    const int aTriangle =
      aStructure->AddElement(BRepMesh_Triangle(aEdges, anOrientations, BRepMesh_Free));
    BRepMesh_Delaun aMesher(aStructure, 2, 2, true);
    // The centroid height is one third of the triangle height aScale / 4.
    const BRepMesh_Vertex aPoint(.5 * aScale, aScale / 12., BRepMesh_Free);
    double                aTolU, aTolV;
    aStructure->Data()->GetTolerance(aTolU, aTolV);
    const double aSqTolerance = aTolU * aTolU + aTolV * aTolV;
    int          anEdgeOn     = 0;
    ASSERT_TRUE(aMesher.Contains(aTriangle, aPoint, aSqTolerance, anEdgeOn));
    EXPECT_EQ(anEdgeOn, 0) << "scale=" << aScale;
    NCollection_Shared<NCollection_DynamicArray<int>> aVertices;
    const int                                         aPointId = aStructure->AddNode(aPoint);
    aVertices.Append(aPointId);
    aMesher.AddVertices(aVertices);
    EXPECT_EQ(aStructure->ElementsOfDomain().Size(), 3u) << "scale=" << aScale;
    int anIncidentTriangles = 0;
    for (int anIndex : aStructure->ElementsOfDomain())
    {
      int aTriangleNodes[3];
      aStructure->ElementNodes(aStructure->GetElement(anIndex), aTriangleNodes);
      for (int aNode : aTriangleNodes)
        if (aNode == aPointId)
          ++anIncidentTriangles;
    }
    EXPECT_EQ(anIncidentTriangles, 3) << "scale=" << aScale;
  }
}

TEST(BRepMesh_DelaunTest, SharedEdgeAndBoundaryInsertionKeepConstraints)
{
  for (const int aCase : {0, 1, 2, 3})
  {
    const occ::handle<BRepMesh_DataStructureOfDelaun> aStructure =
      new BRepMesh_DataStructureOfDelaun(new NCollection_IncAllocator);
    const int aNodes[4] = {aStructure->AddNode(BRepMesh_Vertex(0., 0., BRepMesh_Frontier)),
                           aStructure->AddNode(BRepMesh_Vertex(1., 0., BRepMesh_Frontier)),
                           aStructure->AddNode(BRepMesh_Vertex(1., 1., BRepMesh_Frontier)),
                           aStructure->AddNode(BRepMesh_Vertex(0., 1., BRepMesh_Frontier))};
    int       anOuter[4];
    for (int anIndex = 0; anIndex < 4; ++anIndex)
    {
      anOuter[anIndex] = aStructure->AddLink(
        BRepMesh_Edge(aNodes[anIndex], aNodes[(anIndex + 1) % 4], BRepMesh_Frontier));
    }
    const int aDiagonal = aStructure->AddLink(
      BRepMesh_Edge(aNodes[0], aNodes[2], aCase == 3 ? BRepMesh_Fixed : BRepMesh_Free));
    const int  aTriangle1Edges[3]        = {anOuter[0], anOuter[1], aDiagonal};
    const bool aTriangle1Orientations[3] = {true, true, false};
    const int  aTriangle2Edges[3]        = {aDiagonal, anOuter[2], anOuter[3]};
    const bool aTriangle2Orientations[3] = {true, true, true};
    aStructure->AddElement(
      BRepMesh_Triangle(aTriangle1Edges, aTriangle1Orientations, BRepMesh_Free));
    aStructure->AddElement(
      BRepMesh_Triangle(aTriangle2Edges, aTriangle2Orientations, BRepMesh_Free));
    BRepMesh_Delaun aMesher(aStructure, 2, 2, true);
    const gp_XY     aParameter(.5, aCase == 1 ? 0. : (aCase == 2 ? -.5 : .5));
    const int       aPoint = aStructure->AddNode(BRepMesh_Vertex(aParameter, 0, BRepMesh_Free));
    NCollection_Shared<NCollection_DynamicArray<int>> aVertices;
    aVertices.Append(aPoint);
    aMesher.AddVertices(aVertices);
    EXPECT_EQ(aStructure->ElementsOfDomain().Size(), aCase == 0 ? 4u : 2u) << "case=" << aCase;
    int anIncident = 0;
    for (int anIndex : aStructure->ElementsOfDomain())
    {
      int aTriangleNodes[3];
      aStructure->ElementNodes(aStructure->GetElement(anIndex), aTriangleNodes);
      for (int aNode : aTriangleNodes)
      {
        if (aNode == aPoint)
        {
          ++anIncident;
        }
      }
    }
    EXPECT_EQ(anIncident, aCase == 0 ? 4 : 0) << "case=" << aCase;
    for (const int anEdge : anOuter)
    {
      EXPECT_EQ(aStructure->GetLink(anEdge).Movability(), BRepMesh_Frontier);
    }
    if (aCase == 3)
    {
      EXPECT_EQ(aStructure->GetLink(aDiagonal).Movability(), BRepMesh_Fixed);
    }
  }
}

TEST(BRepMesh_DelaunTest, RefinementKeepsInteriorTrianglesConnected)
{
  // A thin boundary has two short links near a collapsed surface corner.
  const gp_XY aBoundary[] = {
    gp_XY(0.00011603945963910254, 7.4459281200360227e-10),
    gp_XY(0.00011610092561745737, 0.0013107976537128578),
    gp_XY(0.0001161009256176277, 0.0026215946304276976),
    gp_XY(0.00011610092561779803, 0.0039323916071425311),
    gp_XY(0.00011604404777249415, 0.0039323917981815377),
    gp_XY(7.7346048423520389e-05, 0.003932391583443909),
    gp_XY(3.8648049074546611e-05, 0.0039323913687062785),
    gp_XY(-4.9950274427108742e-08, 0.003932391153968649),
    gp_XY(7.093464773956141e-16, 0.0039323911649561168),
    gp_XY(6.4681730111021397e-16, 0.0026215941096856166),
    gp_XY(5.8428812482481373e-16, 0.0013107970544151163),
    gp_XY(-8.3872698953028624e-09, 0),
    gp_XY(7.7356844002769931e-05, 4.963952079929841e-10),
    gp_XY(3.8674228366437349e-05, 2.4819760401061817e-10),
  };
  const int aLinks[][2] = {
    {1, 2},
    {2, 3},
    {3, 4},
    {4, 5},
    {5, 6},
    {6, 7},
    {7, 8},
    {8, 9},
    {9, 10},
    {10, 11},
    {11, 12},
    {13, 1},
    {14, 13},
    {12, 14},
  };
  const gp_XY aRefinement[] = {
    gp_XY(1.935015426951919e-05, 0.00036942942439047318),
    gp_XY(1.935015426951919e-05, 0.00036942942439047318),
    gp_XY(3.8700308539038379e-05, 0.00036942942439047318),
    gp_XY(3.8700308539038379e-05, 0.00036942942439047318),
    gp_XY(5.8050462808557579e-05, 0.00036942942439047318),
    gp_XY(5.8050462808557579e-05, 0.00036942942439047318),
    gp_XY(7.7400617078076758e-05, 0.00036942942439047318),
    gp_XY(7.7400617078076758e-05, 0.00036942942439047318),
    gp_XY(9.6750771347595951e-05, 0.00036942942439047318),
    gp_XY(9.6750771347595951e-05, 0.00036942942439047318),
    gp_XY(5.805046280905209e-05, 0.0019661958816992371),
    gp_XY(3.8673024212083605e-05, 0.0032769928465647626),
    gp_XY(2.9025231404570934e-05, 0.00084011323940279465),
    gp_XY(8.7075694213007476e-05, 0.00084011353905166547),
    gp_XY(4.3537847106795883e-05, 0.001075455296733391),
    gp_XY(2.9025231404849459e-05, 0.0022938949956924268),
    gp_XY(2.9025231404818194e-05, 0.0016384964680571767),
    gp_XY(8.7075694213339892e-05, 0.0022938952560634675),
    gp_XY(8.7075694213254741e-05, 0.0016384967677060473),
    gp_XY(7.7386974914855653e-05, 0.0029492937384962303),
    gp_XY(7.7386974914940817e-05, 0.003604692226853647),
    gp_XY(7.7358535992288883e-05, 0.0036046923223731504),
  };
  const int aBatchSizes[] = {10, 4, 8};
  for (const int aRotation : {0, 3, 7, 13})
  {
    for (const bool isReverseOrder : {false, true})
    {
      for (const double aScale : {1.0, 1000.0})
      {
        SCOPED_TRACE(aRotation);
        SCOPED_TRACE(isReverseOrder);
        SCOPED_TRACE(aScale);
        const occ::handle<BRepMesh_DataStructureOfDelaun> aStructure =
          new BRepMesh_DataStructureOfDelaun(new NCollection_IncAllocator);
        constexpr double aTolU = 1.1610092561711517e-09;
        constexpr double aTolV = 2.9645388397966251e-08;
        aStructure->Data()->SetCellSize(14.0 * aTolU * aScale, 14.0 * aTolV * aScale);
        aStructure->Data()->SetTolerance(aTolU * aScale, aTolV * aScale);
        IMeshData::VectorOfInteger aVertices;
        for (const gp_XY& aPoint : aBoundary)
        {
          aVertices.Append(aStructure->AddNode(
            BRepMesh_Vertex(aPoint * aScale, aVertices.Length(), BRepMesh_Frontier)));
        }
        for (int i = 0; i < 14; ++i)
        {
          const int aLinkIndex =
            isReverseOrder ? 13 - ((i + aRotation) % 14) : (i + aRotation) % 14;
          aStructure->AddLink(
            BRepMesh_Edge(aLinks[aLinkIndex][0], aLinks[aLinkIndex][1], BRepMesh_Frontier));
        }
        BRepMesh_Delaun   aMesher(aStructure, aVertices, 2, 3);
        BRepMesh_MeshTool aCleaner(aStructure);
        aCleaner.EraseFreeLinks();
        size_t                     anOffset          = 0;
        int                        aSourcePointCount = aVertices.Length();
        IMeshData::VectorOfInteger aBatch;
        for (const int aBatchSize : aBatchSizes)
        {
          aBatch.Clear(false);
          for (int i = 0; i < aBatchSize; ++i)
          {
            const int aNodeIndex = aStructure->AddNode(
              BRepMesh_Vertex(aRefinement[anOffset++] * aScale, aSourcePointCount, BRepMesh_Free));
            aBatch.Append(aNodeIndex);
            if (aNodeIndex > aSourcePointCount)
            {
              ++aSourcePointCount;
            }
          }
          ASSERT_NO_THROW(aMesher.AddVertices(aBatch));
        }
        EXPECT_FALSE(aStructure->ElementsOfDomain().IsEmpty());
        for (IMeshData::MapOfInteger::Iterator anIt(aStructure->LinksOfDomain()); anIt.More();
             anIt.Next())
        {
          const BRepMesh_Edge& aLink = aStructure->GetLink(anIt.Key());
          const bool           isBoundaryReplacement =
            aStructure->GetNode(aLink.FirstNode()).Movability() == BRepMesh_Frontier
            && aStructure->GetNode(aLink.LastNode()).Movability() == BRepMesh_Frontier;
          if (aLink.Movability() == BRepMesh_Free && !isBoundaryReplacement)
          {
            EXPECT_EQ(aStructure->ElementsConnectedTo(anIt.Key()).Extent(), 2)
              << "Free edge " << anIt.Key();
          }
        }
        for (IMeshData::MapOfInteger::Iterator anIt(aStructure->ElementsOfDomain()); anIt.More();
             anIt.Next())
        {
          const BRepMesh_Triangle& aTriangle     = aStructure->GetElement(anIt.Key());
          int                      aStartNode    = 0;
          int                      aPreviousNode = 0;
          for (int i = 0; i < 3; ++i)
          {
            const BRepMesh_Edge& aLink = aStructure->GetLink(aTriangle.myEdges[i]);
            EXPECT_NE(aLink.Movability(), BRepMesh_Deleted);
            const int aFirst = aTriangle.myOrientations[i] ? aLink.FirstNode() : aLink.LastNode();
            const int aLast  = aTriangle.myOrientations[i] ? aLink.LastNode() : aLink.FirstNode();
            if (i == 0)
            {
              aStartNode = aFirst;
            }
            else
            {
              EXPECT_EQ(aFirst, aPreviousNode);
            }
            aPreviousNode = aLast;
            EXPECT_LE(aStructure->ElementsConnectedTo(aTriangle.myEdges[i]).Extent(), 2);
          }
          EXPECT_EQ(aPreviousNode, aStartNode);
        }
      }
    }
  }
}

TEST(BRepMesh_DelaunTest, AdjacentCollinearFrontiersKeepTheirVertices)
{
  for (const double anOffset : {-1.e-11, 0.0, 1.e-11})
  {
    for (const bool isReverseOrder : {false, true})
    {
      SCOPED_TRACE(anOffset);
      SCOPED_TRACE(isReverseOrder);
      const occ::handle<BRepMesh_DataStructureOfDelaun> aStructure =
        new BRepMesh_DataStructureOfDelaun(new NCollection_IncAllocator);
      aStructure->Data()->SetCellSize(14.0 * Precision::PConfusion());
      aStructure->Data()->SetTolerance(Precision::PConfusion());
      const gp_XY                aPoints[5] = {gp_XY(0, 0),
                                               gp_XY(5.e-5, anOffset),
                                               gp_XY(1.e-4, 0),
                                               gp_XY(1.e-4, 1.e-4),
                                               gp_XY(0, 1.e-4)};
      IMeshData::VectorOfInteger aVertices;
      for (const gp_XY& aPoint : aPoints)
      {
        aVertices.Append(
          aStructure->AddNode(BRepMesh_Vertex(aPoint.X(), aPoint.Y(), BRepMesh_Frontier)));
      }
      for (int i = 0; i < 5; ++i)
      {
        const int anIndex = isReverseOrder ? 4 - i : i;
        aStructure->AddLink(BRepMesh_Edge(anIndex + 1, (anIndex + 1) % 5 + 1, BRepMesh_Frontier));
      }
      BRepMesh_Delaun   aMesher(aStructure, aVertices, 2, 2);
      BRepMesh_MeshTool aCleaner(aStructure);
      aCleaner.EraseFreeLinks();
      EXPECT_FALSE(aStructure->ElementsOfDomain().IsEmpty());
      int aLiveNodes = 0;
      for (int aNodeIndex = 1; aNodeIndex <= aStructure->NbNodes(); ++aNodeIndex)
      {
        if (aStructure->GetNode(aNodeIndex).Movability() != BRepMesh_Deleted)
        {
          ++aLiveNodes;
        }
      }
      EXPECT_EQ(aLiveNodes, 5);
      for (int i = 0; i < 5; ++i)
      {
        const int anIndex =
          aStructure->IndexOf(BRepMesh_Edge(i + 1, (i + 1) % 5 + 1, BRepMesh_Frontier));
        ASSERT_NE(anIndex, 0);
        EXPECT_EQ(aStructure->ElementsConnectedTo(anIndex).Extent(), 1);
      }
    }
  }
}

TEST(BRepMesh_DelaunTest, FrontierRecovery_ChordOutsidePolygon_KeepsItsTriangles)
{
  // Spiky non-convex contour. Recovering a frontier link visits a polygon whose two
  // vertices are joined by a free link lying outside that polygon. The triangles of
  // that link are in the domain and must survive the polygon cleanup.
  const gp_XY                            aPoints[] = {gp_XY(1.028485, 1.293897),
                                                      gp_XY(0.374472, 0.520118),
                                                      gp_XY(0.962146, 1.494279),
                                                      gp_XY(1.028041, 1.703748),
                                                      gp_XY(0.506263, 0.939055),
                                                      gp_XY(1.222493, 2.650299),
                                                      gp_XY(0.715820, 1.599436),
                                                      gp_XY(0.209147, 0.548572),
                                                      gp_XY(0.466166, 1.426817),
                                                      gp_XY(-0.993757, -2.193429)};
  const NCollection_Array1<gp_XY>        anOuter(aPoints[0], 1, 10);
  const NCollection_Array1<gp_XY>* const aLoops[] = {&anOuter};

  const FrontierLoopsMesh aMesh = meshFrontierLoops(aLoops, 1);

  EXPECT_TRUE(aMesh.IsFrontierMet);
  EXPECT_TRUE(aMesh.IsOriented);
  // Triangle areas sum to the polygon area up to rounding.
  EXPECT_NEAR(aMesh.MeshArea, aMesh.PolygonArea, 1.0e-12 * aMesh.PolygonArea);
}

TEST(BRepMesh_DelaunTest, HoleWithFreeChords_RemovesTrianglesInsideHole)
{
  // Some triangles inside the hole touch no hole link after frontier adjustment:
  // all their links are free chords between hole vertices.
  const gp_XY                            anOuterPoints[] = {gp_XY(2.728856, 0.177175),
                                                            gp_XY(-1.888499, 2.123822),
                                                            gp_XY(-2.507124, -1.512178)};
  const gp_XY                            aHolePoints[]   = {gp_XY(0.203146, 0.043920),
                                                            gp_XY(0.594523, -0.103858),
                                                            gp_XY(0.155289, -0.025948),
                                                            gp_XY(0.489240, -0.438470),
                                                            gp_XY(0.142903, -0.171007),
                                                            gp_XY(0.150444, -0.496354),
                                                            gp_XY(-0.080576, 0.120653),
                                                            gp_XY(0.224956, 0.099026)};
  const NCollection_Array1<gp_XY>        anOuter(anOuterPoints[0], 1, 3);
  const NCollection_Array1<gp_XY>        aHole(aHolePoints[0], 1, 8);
  const NCollection_Array1<gp_XY>* const aLoops[] = {&anOuter, &aHole};

  const FrontierLoopsMesh aMesh = meshFrontierLoops(aLoops, 2);

  EXPECT_TRUE(aMesh.IsFrontierMet);
  EXPECT_TRUE(aMesh.IsOriented);
  // Triangle areas sum to the polygon area up to rounding.
  EXPECT_NEAR(aMesh.MeshArea, aMesh.PolygonArea, 1.0e-12 * aMesh.PolygonArea);
}

TEST(BRepMesh_DelaunTest, FrontierRecovery_ParallelSides_SelectsNearestPoints)
{
  // Part of the UV contour of a slotted cylinder. The strip between V = 6.9 and V = 26 is
  // filled by the frontier recovery. Points of one side have the same distance to the links
  // of the other side up to rounding, so the distance does not show which point is the nearest.
  const gp_XY                            aPoints[] = {gp_XY(490.47417591978979, 26.0),
                                                      gp_XY(653.96556789305248, 16.800000000000001),
                                                      gp_XY(572.21987190642085, 16.800000000000001),
                                                      gp_XY(490.47417591978979, 6.8999999999999986),
                                                      gp_XY(572.21987190642142, 6.8999999999999986),
                                                      gp_XY(2608.0729065142505, 116.90000000000001),
                                                      gp_XY(611.47878915844103, 50.032667150107805),
                                                      gp_XY(548.74758501870224, 49.12785639993875)};
  const NCollection_Array1<gp_XY>        anOuter(aPoints[0], 1, 8);
  const NCollection_Array1<gp_XY>* const aLoops[] = {&anOuter};

  const FrontierLoopsMesh aMesh = meshFrontierLoops(aLoops, 1);

  EXPECT_TRUE(aMesh.IsFrontierMet);
  EXPECT_TRUE(aMesh.IsOriented);
  EXPECT_TRUE(aMesh.IsDelaunay);
  EXPECT_NEAR(aMesh.MeshArea, aMesh.PolygonArea, 1.0e-12 * aMesh.PolygonArea);
}

TEST(BRepMesh_DelaunTest, FrontierRecovery_NonParallelSides_KeepsDelaunayProperty)
{
  // The point nearest to the line of a link is far from the link itself.
  const gp_XY                            aPoints[] = {gp_XY(326.0, 16.8),
                                                      gp_XY(326.0, 6.9),
                                                      gp_XY(733.0, 6.9),
                                                      gp_XY(3499.0, 116.9),
                                                      gp_XY(377.0, 50.1),
                                                      gp_XY(1710.0, 46.9)};
  const NCollection_Array1<gp_XY>        anOuter(aPoints[0], 1, 6);
  const NCollection_Array1<gp_XY>* const aLoops[] = {&anOuter};

  const FrontierLoopsMesh aMesh = meshFrontierLoops(aLoops, 1);

  EXPECT_TRUE(aMesh.IsFrontierMet);
  EXPECT_TRUE(aMesh.IsOriented);
  EXPECT_TRUE(aMesh.IsDelaunay);
  EXPECT_NEAR(aMesh.MeshArea, aMesh.PolygonArea, 1.0e-12 * aMesh.PolygonArea);
}
