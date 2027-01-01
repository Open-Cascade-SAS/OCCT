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

#include <BRepAdaptor_Surface.hxx>
#include <BVH_Distance.hxx>
#include <BVH_Triangulation.hxx>
#include <BVH_Tools.hxx>
#include <Geom_BSplineSurface.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepMesh_DiscretAlgoFactory.hxx>
#include <BRepMesh_DiscretRoot.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepLib.hxx>
#include <BRepTools.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <Geom_Circle.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Line.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_TrimmedCurve.hxx>
#include <GC_MakeSegment2d.hxx>
#include <IMeshData_Status.hxx>
#include <IMeshTools_Parameters.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <Poly_PolygonOnTriangulation.hxx>
#include <Poly_Triangulation.hxx>
#include <Precision.hxx>
#include <TopAbs_Orientation.hxx>
#include <TopLoc_Location.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <gp_Ax3.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Dir2d.hxx>
#include <gp.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Trsf.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <utility>

// Test OCC26407: BRepMesh_Delaun must not fail on a planar polygon with frontier edges.
// The key check is that GetStatusFlags() == 0 (success) after meshing.
// Migrated from QABugs_19.cxx OCC26407
TEST(BRepMesh_IncrementalMeshTest, OCC26407_PlanarPolygonMeshStatus)
{
  // Hardcoded octagon-like polygon lying in the Z=88.5 plane
  NCollection_Array1<gp_Pnt> aPnts(1, 8);
  aPnts(1) = gp_Pnt(587.90000000000009094947, 40.6758179230516248026106, 88.5);
  aPnts(2) = gp_Pnt(807.824182076948432040808, 260.599999999999965893949, 88.5);
  aPnts(3) =
    gp_Pnt(644.174182076948454778176, 424.249999999999943156581, 88.5000000000000142108547);
  aPnts(4) = gp_Pnt(629.978025792618950617907, 424.25, 88.5);
  aPnts(5) = gp_Pnt(793.628025792618700506864, 260.599999999999852207111, 88.5);
  aPnts(6) = gp_Pnt(587.900000000000204636308, 54.8719742073813492311274, 88.5);
  aPnts(7) = gp_Pnt(218.521974207381418864315, 424.250000000000056843419, 88.5);
  aPnts(8) = gp_Pnt(204.325817923051886282337, 424.249999999999943156581, 88.5);

  NCollection_Array1<TopoDS_Vertex> aVertices(1, aPnts.Length());
  for (int anIndex = aPnts.Lower(); anIndex <= aPnts.Upper(); ++anIndex)
  {
    aVertices(anIndex) = BRepBuilderAPI_MakeVertex(aPnts(anIndex));
  }

  BRepBuilderAPI_MakeWire aWireBuilder;
  for (int anIndex = aVertices.Lower(); anIndex <= aVertices.Upper(); ++anIndex)
  {
    const TopoDS_Vertex& aV = aVertices(anIndex);
    const int aNextIndex    = anIndex == aVertices.Upper() ? aVertices.Lower() : anIndex + 1;
    const TopoDS_Vertex& aW = aVertices(aNextIndex);
    aWireBuilder.Add(BRepBuilderAPI_MakeEdge(aV, aW));
  }
  ASSERT_TRUE(aWireBuilder.IsDone()) << "Wire construction failed";

  const gp_Pnt& aV0         = aPnts(1);
  const gp_Pnt& aV1         = aPnts(2);
  const gp_Pnt& aV2         = aPnts(aPnts.Upper());
  const gp_Vec  aFaceNormal = gp_Vec(aV0, aV1).Crossed(gp_Vec(aV0, aV2));

  const TopoDS_Face aFace = BRepBuilderAPI_MakeFace(gp_Pln(aV0, aFaceNormal), aWireBuilder.Wire());

  BRepMesh_IncrementalMesh aMesher(aFace, 1.e-7);
  EXPECT_EQ(aMesher.GetStatusFlags(), 0)
    << "Meshing of the planar polygon face should succeed (status 0)";
}

TEST(BRepMesh_IncrementalMeshTest, TrimmedCylinder_RespectsUVRangeAndDeflection)
{
  constexpr double THE_RADIUS     = 5.0;
  constexpr double THE_FIRST_U    = 0.4;
  constexpr double THE_LAST_U     = 5.7;
  constexpr double THE_FIRST_V    = -2.0;
  constexpr double THE_LAST_V     = 7.0;
  constexpr double THE_DEFLECTION = 0.05;

  occ::handle<Geom_CylindricalSurface> aCylinder =
    new Geom_CylindricalSurface(gp_Ax3(gp::Origin(), gp::DZ()), THE_RADIUS);
  BRepBuilderAPI_MakeFace aFaceBuilder(aCylinder,
                                       THE_FIRST_U,
                                       THE_LAST_U,
                                       THE_FIRST_V,
                                       THE_LAST_V,
                                       Precision::Confusion());
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();

  BRepMesh_IncrementalMesh aMesher(aFace, THE_DEFLECTION);
  ASSERT_TRUE(aMesher.IsDone());

  TopLoc_Location                       aLocation;
  const occ::handle<Poly_Triangulation> aTriangulation = BRep_Tool::Triangulation(aFace, aLocation);
  ASSERT_FALSE(aTriangulation.IsNull());
  ASSERT_TRUE(aTriangulation->HasUVNodes());
  ASSERT_GT(aTriangulation->NbTriangles(), 0);

  for (int aNodeIdx = 1; aNodeIdx <= aTriangulation->NbNodes(); ++aNodeIdx)
  {
    const gp_Pnt2d aUV = aTriangulation->UVNode(aNodeIdx);
    EXPECT_GE(aUV.X(), THE_FIRST_U - Precision::PConfusion());
    EXPECT_LE(aUV.X(), THE_LAST_U + Precision::PConfusion());
    EXPECT_GE(aUV.Y(), THE_FIRST_V - Precision::PConfusion());
    EXPECT_LE(aUV.Y(), THE_LAST_V + Precision::PConfusion());

    const gp_Pnt anExpectedPoint = aCylinder->Value(aUV.X(), aUV.Y());
    const gp_Pnt anActualPoint   = aTriangulation->Node(aNodeIdx).Transformed(aLocation);
    EXPECT_LE(anActualPoint.Distance(anExpectedPoint), Precision::Confusion());
  }

  for (int aTriangleIdx = 1; aTriangleIdx <= aTriangulation->NbTriangles(); ++aTriangleIdx)
  {
    int aNode1 = 0;
    int aNode2 = 0;
    int aNode3 = 0;
    aTriangulation->Triangle(aTriangleIdx).Get(aNode1, aNode2, aNode3);

    const gp_Pnt2d aUV1            = aTriangulation->UVNode(aNode1);
    const gp_Pnt2d aUV2            = aTriangulation->UVNode(aNode2);
    const gp_Pnt2d aUV3            = aTriangulation->UVNode(aNode3);
    const gp_Pnt   anExpectedPoint = aCylinder->Value((aUV1.X() + aUV2.X() + aUV3.X()) / 3.0,
                                                    (aUV1.Y() + aUV2.Y() + aUV3.Y()) / 3.0);
    const gp_Pnt   aPoint1         = aTriangulation->Node(aNode1).Transformed(aLocation);
    const gp_Pnt   aPoint2         = aTriangulation->Node(aNode2).Transformed(aLocation);
    const gp_Pnt   aPoint3         = aTriangulation->Node(aNode3).Transformed(aLocation);
    const gp_Pnt   anActualPoint((aPoint1.XYZ() + aPoint2.XYZ() + aPoint3.XYZ()) / 3.0);
    EXPECT_LE(anActualPoint.Distance(anExpectedPoint), THE_DEFLECTION);
  }
}

TEST(BRepMesh_IncrementalMeshTest, BooleanTrimmedTorus_CrossingSeamProducesDenseMesh)
{
  BRepPrimAPI_MakeBox aBoxBuilder(gp_Pnt(-187.0, -20.0, -67.5), gp_Pnt(187.0, 0.0, 67.5));
  const TopoDS_Shape  aBox = aBoxBuilder.Shape();
  ASSERT_TRUE(aBoxBuilder.IsDone());

  const gp_Circ           aCircle(gp_Ax2(gp_Pnt(200.0, -20.0, 0.0), gp_Dir(0.0, -1.0, 0.0)), 17.5);
  BRepBuilderAPI_MakeEdge anEdgeBuilder(aCircle);
  const TopoDS_Edge       anEdge = anEdgeBuilder.Edge();
  ASSERT_TRUE(anEdgeBuilder.IsDone());

  BRepBuilderAPI_MakeWire aWireBuilder(anEdge);
  const TopoDS_Wire       aWire = aWireBuilder.Wire();
  ASSERT_TRUE(aWireBuilder.IsDone());

  BRepBuilderAPI_MakeFace aFaceBuilder(aWire, true);
  const TopoDS_Face       aProfile = aFaceBuilder.Face();
  ASSERT_TRUE(aFaceBuilder.IsDone());

  const gp_Ax1          anAxis(gp_Pnt(0.0, -20.0, 0.0), gp_Dir(0.0, 0.0, -1.0));
  BRepPrimAPI_MakeRevol aRingBuilder(aProfile, anAxis, 2.0 * M_PI);
  const TopoDS_Shape    aRing = aRingBuilder.Shape();
  ASSERT_TRUE(aRingBuilder.IsDone());

  BRepAlgoAPI_Fuse aFuse(aBox, aRing);
  aFuse.Build();
  ASSERT_TRUE(aFuse.IsDone());

  const TopoDS_Shape aFused = aFuse.Shape();
  ASSERT_FALSE(aFused.IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aFused).IsValid());

  IMeshTools_Parameters aParameters;
  aParameters.Deflection = 0.1;
  aParameters.Angle      = 0.4;
  BRepMesh_IncrementalMesh aMesher(aFused, aParameters);
  ASSERT_TRUE(aMesher.IsDone());

  int aTorusFaces     = 0;
  int aTorusNodes     = 0;
  int aTorusTriangles = 0;
  for (TopExp_Explorer anExplorer(aFused, TopAbs_FACE); anExplorer.More(); anExplorer.Next())
  {
    const TopoDS_Face&  aFace = TopoDS::Face(anExplorer.Current());
    BRepAdaptor_Surface aSurface(aFace);
    if (aSurface.GetType() != GeomAbs_Torus)
    {
      continue;
    }

    ++aTorusFaces;
    TopLoc_Location                       aLocation;
    const occ::handle<Poly_Triangulation> aTriangulation =
      BRep_Tool::Triangulation(aFace, aLocation);
    ASSERT_FALSE(aTriangulation.IsNull());
    aTorusNodes += aTriangulation->NbNodes();
    aTorusTriangles += aTriangulation->NbTriangles();
  }

  ASSERT_GT(aTorusFaces, 0);
  // The regression produced fewer than 450 triangles for the whole fused shape.
  EXPECT_GT(aTorusNodes, 1000);
  EXPECT_GT(aTorusTriangles, 1000);
}

TEST(BRepMesh_IncrementalMeshTest, ClosedCylinder_SeamPolygonsReferenceValidMeshNodes)
{
  BRepPrimAPI_MakeCylinder aCylinderBuilder(5.0, 10.0);
  const TopoDS_Shape       aCylinder = aCylinderBuilder.Shape();
  ASSERT_TRUE(aCylinderBuilder.IsDone());

  BRepMesh_IncrementalMesh aMesher(aCylinder, 0.1);
  ASSERT_TRUE(aMesher.IsDone());

  int aSeamEdges = 0;
  for (TopExp_Explorer aFaceExplorer(aCylinder, TopAbs_FACE); aFaceExplorer.More();
       aFaceExplorer.Next())
  {
    const TopoDS_Face&                    aFace = TopoDS::Face(aFaceExplorer.Current());
    TopLoc_Location                       aLocation;
    const occ::handle<Poly_Triangulation> aTriangulation =
      BRep_Tool::Triangulation(aFace, aLocation);
    ASSERT_FALSE(aTriangulation.IsNull());

    for (TopExp_Explorer anEdgeExplorer(aFace, TopAbs_EDGE); anEdgeExplorer.More();
         anEdgeExplorer.Next())
    {
      const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeExplorer.Current());
      if (!BRep_Tool::IsClosed(anEdge, aFace))
      {
        continue;
      }

      const occ::handle<Poly_PolygonOnTriangulation>& aForwardPolygon =
        BRep_Tool::PolygonOnTriangulation(anEdge, aTriangulation, aLocation);
      const TopoDS_Edge aReversedEdge = TopoDS::Edge(anEdge.Reversed());
      const occ::handle<Poly_PolygonOnTriangulation>& aReversedPolygon =
        BRep_Tool::PolygonOnTriangulation(aReversedEdge, aTriangulation, aLocation);
      ASSERT_FALSE(aForwardPolygon.IsNull());
      ASSERT_FALSE(aReversedPolygon.IsNull());

      for (int aNodeIndex = 1; aNodeIndex <= aForwardPolygon->NbNodes(); ++aNodeIndex)
      {
        EXPECT_GE(aForwardPolygon->Node(aNodeIndex), 1);
        EXPECT_LE(aForwardPolygon->Node(aNodeIndex), aTriangulation->NbNodes());
      }
      for (int aNodeIndex = 1; aNodeIndex <= aReversedPolygon->NbNodes(); ++aNodeIndex)
      {
        EXPECT_GE(aReversedPolygon->Node(aNodeIndex), 1);
        EXPECT_LE(aReversedPolygon->Node(aNodeIndex), aTriangulation->NbNodes());
      }

      ++aSeamEdges;
    }
  }

  EXPECT_GT(aSeamEdges, 0);
}

// Migrated from tests/bugs/mesh/bug32692_3.  An unbounded cylindrical face
// must be handled without a crash and must report the expected mesh status.
TEST(BRepMesh_IncrementalMeshTest, OCC32692_UnboundedCylinderFaceReportsFailure)
{
  const occ::handle<Geom_CylindricalSurface> aCylinder =
    new Geom_CylindricalSurface(gp::XOY(), 10.0);
  BRepBuilderAPI_MakeFace aFaceBuilder(aCylinder, Precision::Confusion());
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();

  BRepMesh_IncrementalMesh aMesher(aFace, 0.01, false, 0.5, true);
  EXPECT_TRUE(aMesher.IsDone());
  // The infinite seam of the face gets no discretization, so the face cannot be meshed.
  EXPECT_EQ(aMesher.GetStatusFlags(), IMeshData_Failure);

  int aNbFaces = 0;
  for (TopExp_Explorer anExplorer(aFace, TopAbs_FACE); anExplorer.More(); anExplorer.Next())
  {
    ++aNbFaces;
  }
  EXPECT_EQ(aNbFaces, 1);

  TopLoc_Location                       aLocation;
  const occ::handle<Poly_Triangulation> aTriangulation = BRep_Tool::Triangulation(aFace, aLocation);
  int                                   aNbNodes       = 0;
  int                                   aNbTriangles   = 0;
  if (!aTriangulation.IsNull())
  {
    aNbNodes     = aTriangulation->NbNodes();
    aNbTriangles = aTriangulation->NbTriangles();
  }
  EXPECT_EQ(aNbNodes, 0);
  EXPECT_EQ(aNbTriangles, 0);
}

// Migrated from tests/bugs/demo/bug25445.  The DRAW test verifies that the
// angular deflection is forwarded to BRepMesh by comparing the two meshes.
TEST(BRepMesh_IncrementalMeshTest, OCC25445_AngularDeflectionChangesMesh)
{
  struct MeshCounts
  {
    int NbNodes;
    int NbTriangles;
  };

  const auto countMeshElements = [](const TopoDS_Shape& theShape, const double theAngleDegrees) {
    IMeshTools_Parameters aParameters;
    aParameters.Deflection = 0.01;
    aParameters.Angle      = theAngleDegrees * M_PI / 180.0;

    BRepMesh_IncrementalMesh aMesher(theShape, aParameters);
    EXPECT_TRUE(aMesher.IsDone());

    int aNbNodes     = 0;
    int aNbTriangles = 0;
    for (TopExp_Explorer anExplorer(theShape, TopAbs_FACE); anExplorer.More(); anExplorer.Next())
    {
      TopLoc_Location                       aLocation;
      const occ::handle<Poly_Triangulation> aTriangulation =
        BRep_Tool::Triangulation(TopoDS::Face(anExplorer.Current()), aLocation);
      EXPECT_FALSE(aTriangulation.IsNull());
      if (!aTriangulation.IsNull())
      {
        aNbNodes += aTriangulation->NbNodes();
        aNbTriangles += aTriangulation->NbTriangles();
      }
    }
    return MeshCounts{aNbNodes, aNbTriangles};
  };

  const TopoDS_Shape aCoarseAngleShape = BRepPrimAPI_MakeCone(100.0, 10.0, 100.0).Shape();
  const TopoDS_Shape aFineAngleShape   = BRepPrimAPI_MakeCone(100.0, 10.0, 100.0).Shape();

  const MeshCounts aCoarseMesh = countMeshElements(aCoarseAngleShape, 10.0);
  const MeshCounts aFineMesh   = countMeshElements(aFineAngleShape, 1.0);

  EXPECT_NE(aCoarseMesh.NbNodes, aFineMesh.NbNodes);
  EXPECT_NE(aCoarseMesh.NbTriangles, aFineMesh.NbTriangles);
}

// Migrated from tests/bugs/mesh/bug30234.  A zero-radius free edge is a
// legitimate degenerate input and must not acquire a face triangulation.
TEST(BRepMesh_IncrementalMeshTest, OCC30234_ZeroLengthFreeEdgeHasNoTriangles)
{
  const occ::handle<Geom_Circle> aCircle = new Geom_Circle(gp_Ax2(gp::Origin(), gp::DZ()), 0.0);
  BRepBuilderAPI_MakeEdge        aEdgeBuilder(aCircle);
  ASSERT_TRUE(aEdgeBuilder.IsDone());

  IMeshTools_Parameters aParameters;
  aParameters.Deflection = 0.005;
  aParameters.Relative   = true;
  BRepMesh_IncrementalMesh aMesher(aEdgeBuilder.Edge(), aParameters);
  EXPECT_TRUE(aMesher.IsDone());

  int aNbNodes     = 0;
  int aNbTriangles = 0;
  for (TopExp_Explorer anExplorer(aEdgeBuilder.Edge(), TopAbs_FACE); anExplorer.More();
       anExplorer.Next())
  {
    TopLoc_Location                       aLocation;
    const occ::handle<Poly_Triangulation> aTriangulation =
      BRep_Tool::Triangulation(TopoDS::Face(anExplorer.Current()), aLocation);
    ASSERT_FALSE(aTriangulation.IsNull());
    aNbNodes += aTriangulation->NbNodes();
    aNbTriangles += aTriangulation->NbTriangles();
  }
  EXPECT_EQ(aNbNodes, 0);
  EXPECT_EQ(aNbTriangles, 0);
}

// Migrated from tests/bugs/mesh/bug31125.  Meshing an empty compound is a
// no-op and must complete without dereferencing a missing face.
TEST(BRepMesh_IncrementalMeshTest, OCC31125_EmptyCompoundDoesNotCrash)
{
  BRep_Builder    aBuilder;
  TopoDS_Compound anEmptyCompound;
  aBuilder.MakeCompound(anEmptyCompound);

  IMeshTools_Parameters aParameters;
  aParameters.Deflection = 1.0;
  EXPECT_NO_THROW(BRepMesh_IncrementalMesh(anEmptyCompound, aParameters));
}

// Migrated from tests/bugs/mesh/bug31461.  A second pass with
// AllowQualityDecrease must replace the fine sphere mesh with the requested
// coarser one.
TEST(BRepMesh_IncrementalMeshTest, OCC31461_AllowQualityDecreaseRebuildsMesh)
{
  const TopoDS_Shape aSphere = BRepPrimAPI_MakeSphere(10.0).Shape();

  struct MeshCounts
  {
    int NbNodes;
    int NbTriangles;
  };

  const auto countMeshElements = [](const TopoDS_Shape& theShape) {
    int aNbNodes     = 0;
    int aNbTriangles = 0;
    for (TopExp_Explorer anExplorer(theShape, TopAbs_FACE); anExplorer.More(); anExplorer.Next())
    {
      TopLoc_Location                       aLocation;
      const occ::handle<Poly_Triangulation> aTriangulation =
        BRep_Tool::Triangulation(TopoDS::Face(anExplorer.Current()), aLocation);
      EXPECT_FALSE(aTriangulation.IsNull());
      if (!aTriangulation.IsNull())
      {
        aNbNodes += aTriangulation->NbNodes();
        aNbTriangles += aTriangulation->NbTriangles();
      }
    }
    return MeshCounts{aNbNodes, aNbTriangles};
  };

  IMeshTools_Parameters aFineParameters;
  aFineParameters.Deflection = 0.01;
  BRepMesh_IncrementalMesh aFineMesher(aSphere, aFineParameters);
  ASSERT_TRUE(aFineMesher.IsDone());
  const MeshCounts aFineMesh = countMeshElements(aSphere);
  ASSERT_GT(aFineMesh.NbNodes, 0);
  ASSERT_GT(aFineMesh.NbTriangles, 0);

  IMeshTools_Parameters aCoarseParameters;
  aCoarseParameters.Deflection           = 0.1;
  aCoarseParameters.AllowQualityDecrease = true;
  BRepMesh_IncrementalMesh aCoarseMesher(aSphere, aCoarseParameters);
  ASSERT_TRUE(aCoarseMesher.IsDone());
  const MeshCounts aCoarseMesh = countMeshElements(aSphere);
  EXPECT_LT(aCoarseMesh.NbNodes, aFineMesh.NbNodes);
  EXPECT_LT(aCoarseMesh.NbTriangles, aFineMesh.NbTriangles);

  BRepTools::CleanGeometry(aSphere);
  IMeshTools_Parameters aFineAfterCleanParameters;
  aFineAfterCleanParameters.Deflection = 0.01;
  BRepMesh_IncrementalMesh aFineAfterCleanMesher(aSphere, aFineAfterCleanParameters);
  ASSERT_TRUE(aFineAfterCleanMesher.IsDone());

  BRepTools::Clean(aSphere);
  const MeshCounts aAfterCleanMesh = countMeshElements(aSphere);
  EXPECT_EQ(aAfterCleanMesh.NbNodes, aCoarseMesh.NbNodes);
  EXPECT_EQ(aAfterCleanMesh.NbTriangles, aCoarseMesh.NbTriangles);
}

namespace
{
class TriangulationDistance
    : public BVH_Distance<double, 3, BVH_Vec3d, BVH_Triangulation<double, 3>>
{
  bool RejectNode(const BVH_Vec3d& theMin,
                  const BVH_Vec3d& theMax,
                  double&          theDistance) const override;

  bool Accept(int theIndex, const double&) override;
};

bool TriangulationDistance::RejectNode(const BVH_Vec3d& theMin,
                                       const BVH_Vec3d& theMax,
                                       double&          theDistance) const
{
  theDistance = BVH_Tools<double, 3>::PointBoxSquareDistance(myObject, theMin, theMax);
  return RejectMetric(theDistance);
}

bool TriangulationDistance::Accept(int theIndex, const double&)
{
  const BVH_Vec4i& aTriangle = BVH::Array<int, 4>::Value(myBVHSet->Elements, theIndex);
  const double     aDistance = BVH_Tools<double, 3>::PointTriangleSquareDistance(
    myObject,
    BVH::Array<double, 3>::Value(myBVHSet->Vertices, aTriangle.x()),
    BVH::Array<double, 3>::Value(myBVHSet->Vertices, aTriangle.y()),
    BVH::Array<double, 3>::Value(myBVHSet->Vertices, aTriangle.z()));
  if (aDistance < myDistance)
  {
    myDistance = aDistance;
    return true;
  }
  return false;
}
} // namespace

TEST(BRepMesh_IncrementalMeshTest, LocalizedSplinePeaksRespectDeflection)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 8, 1, 8);
  for (int aU = 1; aU <= 8; ++aU)
  {
    for (int aV = 1; aV <= 8; ++aV)
    {
      aPoles(aU, aV) =
        gp_Pnt(10.0 * (aU - 1), 10.0 * (aV - 1), (aU == aV && (aU == 2 || aU == 7)) ? 999.0 : 0.0);
    }
  }
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMults(1, 5);
  for (size_t anIndex = 0; anIndex < 5; ++anIndex)
  {
    aKnots.ChangeAt(anIndex) = static_cast<double>(anIndex);
    aMults.ChangeAt(anIndex) = anIndex == 0 || anIndex == 4 ? 5 : 1;
  }
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 4, 4);
  for (IMeshTools_MeshAlgoType anAlgorithm :
       {IMeshTools_MeshAlgoType_Watson, IMeshTools_MeshAlgoType_Delabella})
  {
    SCOPED_TRACE(static_cast<int>(anAlgorithm));
    const TopoDS_Face     aFace = BRepBuilderAPI_MakeFace(aSurface, Precision::Confusion());
    IMeshTools_Parameters aParameters;
    aParameters.MeshAlgo   = anAlgorithm;
    aParameters.Deflection = 0.01;
    aParameters.Angle      = 0.5;
    BRepMesh_IncrementalMesh aMesher(aFace, aParameters);
    ASSERT_TRUE(aMesher.IsDone());
    ASSERT_EQ(aMesher.GetStatusFlags(), 0);
    TopLoc_Location                       aLocation;
    const occ::handle<Poly_Triangulation> aTriangulation =
      BRep_Tool::Triangulation(aFace, aLocation);
    ASSERT_FALSE(aTriangulation.IsNull());
    ASSERT_TRUE(aTriangulation->HasUVNodes());
    BVH_Triangulation<double, 3> aMesh;
    for (int anIndex = 1; anIndex <= aTriangulation->NbNodes(); ++anIndex)
    {
      const gp_Pnt aPoint = aTriangulation->Node(anIndex).Transformed(aLocation.Transformation());
      BVH::Array<double, 3>::Append(aMesh.Vertices, BVH_Vec3d(aPoint.X(), aPoint.Y(), aPoint.Z()));
    }
    for (int anIndex = 1; anIndex <= aTriangulation->NbTriangles(); ++anIndex)
    {
      int aNodes[3];
      aTriangulation->Triangle(anIndex).Get(aNodes[0], aNodes[1], aNodes[2]);
      BVH::Array<int, 4>::Append(aMesh.Elements,
                                 BVH_Vec4i(aNodes[0] - 1, aNodes[1] - 1, aNodes[2] - 1, 0));
    }
    aMesh.MarkDirty();
    aMesh.BVH();
    double aMaxDistance = 0.0;
    for (int anIndex = 1; anIndex <= aTriangulation->NbTriangles(); ++anIndex)
    {
      int aNodes[3];
      aTriangulation->Triangle(anIndex).Get(aNodes[0], aNodes[1], aNodes[2]);
      const gp_XY aUV[3] = {aTriangulation->UVNode(aNodes[0]).XY(),
                            aTriangulation->UVNode(aNodes[1]).XY(),
                            aTriangulation->UVNode(aNodes[2]).XY()};
      // Include edge midpoints and interior samples independent of refinement nodes.
      constexpr int aSubdivisions = 8;
      for (int aRow = 0; aRow <= aSubdivisions; ++aRow)
      {
        for (int aColumn = 0; aColumn <= aSubdivisions - aRow; ++aColumn)
        {
          const gp_XY aParameter =
            (aRow * aUV[0] + aColumn * aUV[1] + (aSubdivisions - aRow - aColumn) * aUV[2])
            / static_cast<double>(aSubdivisions);
          const gp_Pnt          aPoint = aSurface->EvalD0(aParameter.X(), aParameter.Y());
          TriangulationDistance aDistance;
          aDistance.SetBVHSet(&aMesh);
          aDistance.SetObject(BVH_Vec3d(aPoint.X(), aPoint.Y(), aPoint.Z()));
          const double aSquaredDistance = aDistance.ComputeDistance();
          ASSERT_TRUE(aDistance.IsDone());
          aMaxDistance = std::max(aMaxDistance, std::sqrt(aSquaredDistance));
        }
      }
    }
    EXPECT_LE(aMaxDistance, aParameters.Deflection);
  }
}

TEST(BRepMesh_IncrementalMeshTest, ConeWithTiltedSeamPCurves_IsTriangulated)
{
  const double                           aVMin = -25.0 * std::sqrt(2.0);
  const occ::handle<Geom_ConicalSurface> aCone =
    new Geom_ConicalSurface(gp::XOY(), M_PI / 4.0, 36.4);
  const gp_Pnt aTopPnt    = aCone->EvalD0(0.0, 0.0);
  const gp_Pnt aBottomPnt = aCone->EvalD0(0.0, aVMin);

  int aReferenceTriangles = 0;
  for (const double aTilt : {0.0, 2.0e-16, -2.0e-16})
  {
    SCOPED_TRACE(aTilt);
    const TopoDS_Vertex aTopVertex    = BRepBuilderAPI_MakeVertex(aTopPnt);
    const TopoDS_Vertex aBottomVertex = BRepBuilderAPI_MakeVertex(aBottomPnt);
    const TopoDS_Edge   aTopEdge =
      BRepBuilderAPI_MakeEdge(aCone->VIso(0.0), aTopVertex, aTopVertex, 0.0, 2.0 * M_PI);
    const TopoDS_Edge aBottomEdge =
      BRepBuilderAPI_MakeEdge(aCone->VIso(aVMin), aBottomVertex, aBottomVertex, 0.0, 2.0 * M_PI);
    const TopoDS_Edge aSeamEdge =
      BRepBuilderAPI_MakeEdge(new Geom_Line(aTopPnt, gp_Dir(gp_Vec(aTopPnt, aBottomPnt))),
                              aTopVertex,
                              aBottomVertex,
                              0.0,
                              -aVMin);

    BRep_Builder aBuilder;
    TopoDS_Face  aFace;
    aBuilder.MakeFace(aFace, aCone, Precision::Confusion());
    aBuilder.UpdateEdge(aTopEdge,
                        new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)),
                        aFace,
                        Precision::Confusion());
    aBuilder.UpdateEdge(aBottomEdge,
                        new Geom2d_Line(gp_Pnt2d(0.0, aVMin), gp_Dir2d(1.0, 0.0)),
                        aFace,
                        Precision::Confusion());
    aBuilder.UpdateEdge(aSeamEdge,
                        new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp_Dir2d(aTilt, -1.0)),
                        new Geom2d_Line(gp_Pnt2d(2.0 * M_PI, 0.0), gp_Dir2d(aTilt, -1.0)),
                        aFace,
                        Precision::Confusion());

    TopoDS_Wire aWire;
    aBuilder.MakeWire(aWire);
    aBuilder.Add(aWire, aTopEdge.Reversed());
    aBuilder.Add(aWire, aSeamEdge);
    aBuilder.Add(aWire, aBottomEdge);
    aBuilder.Add(aWire, aSeamEdge.Reversed());
    aBuilder.Add(aFace, aWire);

    for (const TopAbs_Orientation anOrientation : {TopAbs_FORWARD, TopAbs_REVERSED})
    {
      SCOPED_TRACE(anOrientation);
      aFace.Orientation(anOrientation);
      BRepMesh_IncrementalMesh aMesher(aFace, 0.01);
      ASSERT_TRUE(aMesher.IsDone());
      EXPECT_EQ(aMesher.GetStatusFlags(), IMeshData_NoError);

      TopLoc_Location                       aLocation;
      const occ::handle<Poly_Triangulation> aTriangulation =
        BRep_Tool::Triangulation(aFace, aLocation);
      ASSERT_FALSE(aTriangulation.IsNull());
      if (aTilt == 0.0 && anOrientation == TopAbs_FORWARD)
      {
        aReferenceTriangles = aTriangulation->NbTriangles();
        ASSERT_GT(aReferenceTriangles, 0);
      }
      EXPECT_EQ(aTriangulation->NbTriangles(), aReferenceTriangles);
      ASSERT_TRUE(aTriangulation->HasUVNodes());
      for (int aNodeIndex = 1; aNodeIndex <= aTriangulation->NbNodes(); ++aNodeIndex)
      {
        const gp_Pnt2d aUV           = aTriangulation->UVNode(aNodeIndex);
        const gp_Pnt   aSurfacePoint = aCone->EvalD0(aUV.X(), aUV.Y());
        const gp_Pnt   aMeshPoint    = aTriangulation->Node(aNodeIndex).Transformed(aLocation);
        EXPECT_LE(aMeshPoint.Distance(aSurfacePoint), Precision::Confusion()) << aNodeIndex;
      }

      // Both orientations share the face and edge mesh data.
      BRepTools::Clean(aFace);
    }
  }
}

//==================================================================================================

TEST(BRepMesh_IncrementalMeshTest, CrossingWireUsesSurfaceParameterResolution)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  aPoles(1, 1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2, 1) = gp_Pnt(100.0, 0.0, 0.0);
  aPoles(1, 2) = gp_Pnt(0.0, 100.0, 0.0);
  aPoles(2, 2) = gp_Pnt(100.0, 100.0, 0.0);
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(2);
  for (const double aLastParam : std::array<double, 2>{1.0, 100.0})
  {
    NCollection_Array1<double> aKnots(1, 2);
    aKnots(1) = 0.0;
    aKnots(2) = aLastParam;
    const occ::handle<Geom_Surface> aSurface =
      new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 1, 1);

    const double                  aLow = 0.25 * aLastParam, aHigh = 0.75 * aLastParam;
    const std::array<gp_Pnt2d, 4> aUV = {gp_Pnt2d(aLow, aLow),
                                         gp_Pnt2d(aHigh, aHigh),
                                         gp_Pnt2d(aLow, aHigh),
                                         gp_Pnt2d(aHigh, aLow)};
    BRepBuilderAPI_MakeWire       aWire;
    for (size_t i = 0; i < aUV.size(); ++i)
    {
      const occ::handle<Geom2d_TrimmedCurve> aPCurve =
        GC_MakeSegment2d(aUV[i], aUV[(i + 1) % aUV.size()]).Value();
      BRepBuilderAPI_MakeEdge anEdge(aPCurve, aSurface);
      ASSERT_TRUE(anEdge.IsDone());
      aWire.Add(anEdge.Edge());
      ASSERT_TRUE(aWire.IsDone());
    }
    BRep_Builder aBuilder;
    TopoDS_Face  aFace;
    aBuilder.MakeFace(aFace, aSurface, Precision::Confusion());
    aBuilder.Add(aFace, aWire.Wire());
    ASSERT_TRUE(BRepLib::BuildCurves3d(aFace));

    const BRepMesh_IncrementalMesh aMesh(aFace, 0.1);
    EXPECT_NE(aMesh.GetStatusFlags() & IMeshData_SelfIntersectingWire, 0);
    TopLoc_Location aLocation;
    EXPECT_TRUE(BRep_Tool::Triangulation(aFace, aLocation).IsNull());
  }
}

//=================================================================================================

TEST(BRepMesh_IncrementalMeshTest, Factory_UsesParallelDefault)
{
  const bool aDefault = BRepMesh_IncrementalMesh::IsParallelDefault();

  const occ::handle<BRepMesh_DiscretAlgoFactory> aFactory =
    BRepMesh_DiscretAlgoFactory::FindFactory("FastDiscret");
  ASSERT_FALSE(aFactory.IsNull());

  const TopoDS_Shape                          aBox = BRepPrimAPI_MakeBox(1.0, 1.0, 1.0).Shape();
  const occ::handle<BRepMesh_IncrementalMesh> aMesh =
    occ::down_cast<BRepMesh_IncrementalMesh>(aFactory->CreateAlgorithm(aBox, 0.1, 0.5));
  ASSERT_FALSE(aMesh.IsNull());
  EXPECT_EQ(aMesh->Parameters().InParallel, aDefault);
}

//=================================================================================================

TEST(BRepMesh_IncrementalMeshTest, Discret_UsesParallelDefault)
{
  const bool aDefault = BRepMesh_IncrementalMesh::IsParallelDefault();

  const TopoDS_Shape    aBox = BRepPrimAPI_MakeBox(1.0, 1.0, 1.0).Shape();
  BRepMesh_DiscretRoot* aRaw = nullptr;
  EXPECT_EQ(BRepMesh_IncrementalMesh::Discret(aBox, 0.1, 0.5, aRaw), 0);
  ASSERT_NE(aRaw, nullptr);
  const occ::handle<BRepMesh_DiscretRoot> aRoot(aRaw);

  const occ::handle<BRepMesh_IncrementalMesh> aMesh =
    occ::down_cast<BRepMesh_IncrementalMesh>(aRoot);
  ASSERT_FALSE(aMesh.IsNull());
  EXPECT_EQ(aMesh->Parameters().InParallel, aDefault);
}

//==================================================================================================

TEST(BRepMesh_IncrementalMeshTest, InternallyTangentWires_AreTriangulated)
{
  // Hole with R=20 touches outer circle with R=30 at (30, 0).
  // Outer circle is turned, so vertex of hole lies outside of outer polygon near this point.
  // Small shifts of hole check that result does not depend on rounding.
  const auto makeWire = [](const gp_Ax2& theAxis, const double theRadius) {
    const gp_Circ aCircle(theAxis, theRadius);
    return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(aCircle, 0.0, M_PI).Edge(),
                                   BRepBuilderAPI_MakeEdge(aCircle, M_PI, 2.0 * M_PI).Edge())
      .Wire();
  };
  const double anExpectedArea = M_PI * (30.0 * 30.0 - 20.0 * 20.0);
  for (const auto& [aDeflection, aShift] : std::array<std::pair<double, double>, 5>{
         {{1.362, 0.0}, {1.0, 0.0}, {0.5, 0.0}, {1.0, 4.0e-15}, {1.0, -1.0e-10}}})
  {
    const gp_Ax2 anInnerAxis(gp_Pnt(10.0 + aShift, 0.0, 0.0), gp::DZ(), gp::DX());
    for (const double aTurnDeg : std::array<double, 9>{0.2, 0.3, 0.9, 1.0, 1.6, 2.0, 3.0, 4.0, 5.0})
    {
      SCOPED_TRACE(testing::Message() << aDeflection << " " << aShift << " " << aTurnDeg);
      gp_Ax2 anOuterAxis(gp::Origin(), gp::DZ(), gp::DX());
      anOuterAxis.Rotate(gp::OZ(), aTurnDeg * M_PI / 180.0);
      BRepBuilderAPI_MakeFace aFaceMaker(gp_Pln(gp::XOY()), makeWire(anOuterAxis, 30.0));
      aFaceMaker.Add(TopoDS::Wire(makeWire(anInnerAxis, 20.0).Reversed()));
      ASSERT_TRUE(aFaceMaker.IsDone());
      const TopoDS_Face aFace = aFaceMaker.Face();

      const BRepMesh_IncrementalMesh aMesh(aFace, aDeflection, false, 10.0 * M_PI / 180.0);
      EXPECT_EQ(aMesh.GetStatusFlags(), IMeshData_NoError);
      TopLoc_Location                       aLocation;
      const occ::handle<Poly_Triangulation> aTriangulation =
        BRep_Tool::Triangulation(aFace, aLocation);
      ASSERT_FALSE(aTriangulation.IsNull());
      double anArea = 0.0;
      for (int aTriangle = 1; aTriangle <= aTriangulation->NbTriangles(); ++aTriangle)
      {
        int aN1, aN2, aN3;
        aTriangulation->Triangle(aTriangle).Get(aN1, aN2, aN3);
        const gp_Pnt aP1 = aTriangulation->Node(aN1);
        anArea += 0.5
                  * gp_Vec(aP1, aTriangulation->Node(aN2))
                      .CrossMagnitude(gp_Vec(aP1, aTriangulation->Node(aN3)));
      }
      // Area error of polygon is below its length multiplied by deflection.
      EXPECT_NEAR(anArea, anExpectedArea, 2.0 * M_PI * 50.0 * aDeflection);
    }
  }
}

//==================================================================================================

TEST(BRepMesh_IncrementalMeshTest, SmallLoopOnRationalSurface_IsTriangulated)
{
  // Very different weights make derivative bound of surface much larger than real derivatives.
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  NCollection_Array2<double> aWeights(1, 3, 1, 2);
  for (int aRow = 1; aRow <= 3; ++aRow)
  {
    for (int aCol = 1; aCol <= 2; ++aCol)
    {
      aPoles(aRow, aCol)   = gp_Pnt(50.0 * (aRow - 1), 100.0 * (aCol - 1), 0.0);
      aWeights(aRow, aCol) = aRow == 1 ? 1.0 : (aRow == 2 ? 0.1 : 0.001);
    }
  }
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aUMults(1, 2), aVMults(1, 2);
  aUMults.Init(3);
  aVMults.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aWeights, aKnots, aKnots, aUMults, aVMults, 2, 1);

  // Two edges cross near their corner and make loop with area 0.08.
  // Limit for deflection 0.1 is circle with radius 0.2 and area 0.126.
  const std::array<gp_Pnt2d, 5> aUV = {gp_Pnt2d(0.1, 0.1),
                                       gp_Pnt2d(0.4, 0.1),
                                       gp_Pnt2d(0.4, 0.41),
                                       gp_Pnt2d(0.41, 0.4),
                                       gp_Pnt2d(0.1, 0.4)};
  BRepBuilderAPI_MakeWire       aWire;
  for (size_t i = 0; i < aUV.size(); ++i)
  {
    const occ::handle<Geom2d_TrimmedCurve> aPCurve =
      GC_MakeSegment2d(aUV[i], aUV[(i + 1) % aUV.size()]).Value();
    BRepBuilderAPI_MakeEdge anEdge(aPCurve, aSurface);
    ASSERT_TRUE(anEdge.IsDone());
    aWire.Add(anEdge.Edge());
    ASSERT_TRUE(aWire.IsDone());
  }
  BRep_Builder aBuilder;
  TopoDS_Face  aFace;
  aBuilder.MakeFace(aFace, aSurface, Precision::Confusion());
  aBuilder.Add(aFace, aWire.Wire());
  ASSERT_TRUE(BRepLib::BuildCurves3d(aFace));

  const BRepMesh_IncrementalMesh aMesh(aFace, 0.1);
  EXPECT_EQ(aMesh.GetStatusFlags(), IMeshData_NoError);
  TopLoc_Location                       aLocation;
  const occ::handle<Poly_Triangulation> aTriangulation = BRep_Tool::Triangulation(aFace, aLocation);
  ASSERT_FALSE(aTriangulation.IsNull());
  const gp_Pnt aP1    = aSurface->EvalD0(0.1, 0.1);
  const gp_Pnt aP2    = aSurface->EvalD0(0.4, 0.1);
  const gp_Pnt aP3    = aSurface->EvalD0(0.1, 0.4);
  const double anArea = gp_Vec(aP1, aP2).CrossMagnitude(gp_Vec(aP1, aP3));
  gp_Vec       aMeshArea;
  for (int aTriangle = 1; aTriangle <= aTriangulation->NbTriangles(); ++aTriangle)
  {
    int aN1, aN2, aN3;
    aTriangulation->Triangle(aTriangle).Get(aN1, aN2, aN3);
    const gp_Pnt aNode = aTriangulation->Node(aN1);
    aMeshArea +=
      0.5
      * gp_Vec(aNode, aTriangulation->Node(aN2)).Crossed(gp_Vec(aNode, aTriangulation->Node(aN3)));
  }
  // Signed areas are used because triangle between crossing edges is reversed.
  // Mesh can differ from face only by ignored loop.
  EXPECT_NEAR(aMeshArea.Magnitude(), anArea, 0.126);
}

TEST(BRepMesh_IncrementalMeshTest, ConeWithScaledLocation_SeamNodes_LieOnCone)
{
  // Lateral face of cone gets additional nodes on its seam edge.
  const double       aBottomRadius = 10.0, aTopRadius = 5.0, aHeight = 10.0;
  const TopoDS_Shape aCone = BRepPrimAPI_MakeCone(aBottomRadius, aTopRadius, aHeight).Shape();
  gp_Trsf            aScale;
  aScale.SetScale(gp_Pnt(0.0, 0.0, 0.0), 0.1);
  const TopoDS_Shape aScaledCone = aCone.Moved(TopLoc_Location(aScale), false);

  const BRepMesh_IncrementalMesh aMesher(aScaledCone, 0.05, false, 20.0 * M_PI / 180.0);
  ASSERT_TRUE(aMesher.IsDone());

  bool hasConeFace = false;
  for (TopExp_Explorer anExp(aScaledCone, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face& aFace = TopoDS::Face(anExp.Current());
    if (BRepAdaptor_Surface(aFace).GetType() != GeomAbs_Cone)
    {
      continue;
    }
    hasConeFace = true;
    TopLoc_Location                        aLocation;
    const occ::handle<Poly_Triangulation>& aTriangulation =
      BRep_Tool::Triangulation(aFace, aLocation);
    ASSERT_FALSE(aTriangulation.IsNull());
    // Nodes are stored without face location, on cone of original size.
    for (int aNodeIndex = 1; aNodeIndex <= aTriangulation->NbNodes(); ++aNodeIndex)
    {
      const gp_Pnt aNode   = aTriangulation->Node(aNodeIndex);
      const double aRadius = std::hypot(aNode.X(), aNode.Y());
      const double anExpectedRadius =
        aBottomRadius + (aTopRadius - aBottomRadius) * aNode.Z() / aHeight;
      EXPECT_NEAR(aRadius, anExpectedRadius, Precision::Confusion()) << "node " << aNodeIndex;
    }
  }
  EXPECT_TRUE(hasConeFace);
}
