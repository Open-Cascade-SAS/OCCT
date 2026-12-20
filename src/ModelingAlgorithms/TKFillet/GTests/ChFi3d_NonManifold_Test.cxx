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

#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRep_Tool.hxx>
#include <ChFiDS_ErrorStatus.hxx>
#include <GProp_GProps.hxx>
#include <GeomAbs_CurveType.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <Precision.hxx>
#include <Standard_Failure.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <cmath>
#include <type_traits>

namespace
{
constexpr double THE_SIDE   = 10.0;
constexpr double THE_HEIGHT = 6.0;
constexpr double THE_SIZE   = 1.0;

//==================================================================================================

//! Two square prisms touching along one vertical edge (four face uses).
TopoDS_Shape makeTouchingPrisms()
{
  constexpr double aCorners[][2] = {{0.0, 0.0},
                                    {THE_SIDE, 0.0},
                                    {THE_SIDE, THE_SIDE},
                                    {2.0 * THE_SIDE, THE_SIDE},
                                    {2.0 * THE_SIDE, 2.0 * THE_SIDE},
                                    {THE_SIDE, 2.0 * THE_SIDE},
                                    {0.0, THE_SIDE}};
  // Corner 2 is visited twice and must be one shared vertex.
  constexpr int                     aLoop[]   = {0, 1, 2, 3, 4, 5, 2, 6};
  constexpr size_t                  aNbCorner = sizeof(aCorners) / sizeof(aCorners[0]);
  NCollection_Array1<TopoDS_Vertex> aVertices(0, static_cast<int>(aNbCorner) - 1);
  for (size_t anIdx = 0; anIdx < aNbCorner; ++anIdx)
  {
    aVertices.ChangeAt(anIdx) =
      BRepBuilderAPI_MakeVertex(gp_Pnt(aCorners[anIdx][0], aCorners[anIdx][1], 0.0));
  }
  BRepBuilderAPI_MakePolygon aPolygon;
  for (const int anIdx : aLoop)
  {
    aPolygon.Add(aVertices.At(static_cast<size_t>(anIdx)));
  }
  aPolygon.Close();
  const TopoDS_Face aFace = BRepBuilderAPI_MakeFace(aPolygon.Wire(), true).Face();
  return BRepPrimAPI_MakePrism(aFace, gp_Vec(0.0, 0.0, THE_HEIGHT)).Shape();
}

//==================================================================================================

TopoDS_Edge findEdge(const TopoDS_Shape& theShape, const gp_Pnt& theP1, const gp_Pnt& theP2)
{
  for (TopExp_Explorer anExp(theShape, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());
    TopoDS_Vertex      aV1, aV2;
    TopExp::Vertices(anEdge, aV1, aV2);
    const gp_Pnt aP1  = BRep_Tool::Pnt(aV1);
    const gp_Pnt aP2  = BRep_Tool::Pnt(aV2);
    const double aTol = Precision::Confusion();
    if ((aP1.IsEqual(theP1, aTol) && aP2.IsEqual(theP2, aTol))
        || (aP1.IsEqual(theP2, aTol) && aP2.IsEqual(theP1, aTol)))
    {
      return anEdge;
    }
  }
  return TopoDS_Edge();
}

//==================================================================================================

TopoDS_Edge findEdgeOfType(const TopoDS_Shape& theShape, const GeomAbs_CurveType theType)
{
  for (TopExp_Explorer anExp(theShape, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anExp.Current());
    if (BRepAdaptor_Curve(anEdge).GetType() == theType)
    {
      return anEdge;
    }
  }
  return TopoDS_Edge();
}

//==================================================================================================

size_t faceUseCount(const TopoDS_Shape& theShape, const TopoDS_Edge& theEdge)
{
  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    anEdgeFaces;
  TopExp::MapShapesAndAncestors(theShape, TopAbs_EDGE, TopAbs_FACE, anEdgeFaces);
  return anEdgeFaces.FindFromKey(theEdge).Size();
}

//==================================================================================================

double volumeOf(const TopoDS_Shape& theShape)
{
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(theShape, aProps);
  return aProps.Mass();
}

//==================================================================================================

int countFaces(const TopoDS_Shape& theShape)
{
  int aCount = 0;
  for (TopExp_Explorer anExp(theShape, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    ++aCount;
  }
  return aCount;
}

//! Cross-section area of the volume removed by a blend of unit size on a right-angle edge.
template <typename Maker>
constexpr double blendSectionArea()
{
  return std::is_same_v<Maker, BRepFilletAPI_MakeFillet> ? 1.0 - M_PI / 4.0 : 0.5;
}

//! Only the fillet reports contour status.
template <typename Maker>
void expectNonManifoldStatus(const Maker& theMaker, const int theContour)
{
  if constexpr (std::is_same_v<Maker, BRepFilletAPI_MakeFillet>)
  {
    EXPECT_EQ(ChFiDS_NonManifoldEdge, theMaker.StripeStatus(theContour));
  }
}
} // namespace

template <typename Maker>
class ChFi3d_NonManifoldTest : public testing::Test
{
};

using BlendMakers = testing::Types<BRepFilletAPI_MakeFillet, BRepFilletAPI_MakeChamfer>;
TYPED_TEST_SUITE(ChFi3d_NonManifoldTest, BlendMakers);

TYPED_TEST(ChFi3d_NonManifoldTest, ContactEdge_Fails_InputUnchanged)
{
  const TopoDS_Shape aShape = makeTouchingPrisms();
  ASSERT_FALSE(aShape.IsNull());
  const TopoDS_Edge aContact =
    findEdge(aShape, gp_Pnt(THE_SIDE, THE_SIDE, 0.0), gp_Pnt(THE_SIDE, THE_SIDE, THE_HEIGHT));
  ASSERT_FALSE(aContact.IsNull());
  ASSERT_EQ(4u, faceUseCount(aShape, aContact));
  const double aVolume  = volumeOf(aShape);
  const int    aNbFaces = countFaces(aShape);

  TypeParam aMaker(aShape);
  aMaker.Add(THE_SIZE, aContact);
  ASSERT_NO_THROW(aMaker.Build());

  EXPECT_FALSE(aMaker.IsDone());
  expectNonManifoldStatus(aMaker, 1);
  ASSERT_NO_THROW(aMaker.Build());
  EXPECT_FALSE(aMaker.IsDone());
  expectNonManifoldStatus(aMaker, 1);
  EXPECT_EQ(aNbFaces, countFaces(aShape));
  EXPECT_NEAR(aVolume, volumeOf(aShape), Precision::Confusion());
}

TYPED_TEST(ChFi3d_NonManifoldTest, MixedSelectionWithContactEdge_Fails)
{
  const TopoDS_Shape aShape = makeTouchingPrisms();
  const TopoDS_Edge  aContact =
    findEdge(aShape, gp_Pnt(THE_SIDE, THE_SIDE, 0.0), gp_Pnt(THE_SIDE, THE_SIDE, THE_HEIGHT));
  const TopoDS_Edge aValid = findEdge(aShape, gp_Pnt(), gp_Pnt(0.0, 0.0, THE_HEIGHT));
  ASSERT_FALSE(aContact.IsNull());
  ASSERT_FALSE(aValid.IsNull());

  TypeParam aMaker(aShape);
  aMaker.Add(THE_SIZE, aValid);
  aMaker.Add(THE_SIZE, aContact);
  ASSERT_NO_THROW(aMaker.Build());

  EXPECT_FALSE(aMaker.IsDone()) << "The rejected edge must not be dropped silently";
  expectNonManifoldStatus(aMaker, 2);
}

TYPED_TEST(ChFi3d_NonManifoldTest, ValidEdgeDistantFromContact_RemovesExpectedVolume)
{
  const TopoDS_Shape aShape = makeTouchingPrisms();
  const TopoDS_Edge  aValid = findEdge(aShape, gp_Pnt(), gp_Pnt(0.0, 0.0, THE_HEIGHT));
  ASSERT_FALSE(aValid.IsNull());

  TypeParam aMaker(aShape);
  aMaker.Add(THE_SIZE, aValid);
  ASSERT_NO_THROW(aMaker.Build());
  ASSERT_TRUE(aMaker.IsDone());

  const double aExpected =
    volumeOf(aShape) - blendSectionArea<TypeParam>() * THE_SIZE * THE_SIZE * THE_HEIGHT;
  EXPECT_NEAR(aExpected, volumeOf(aMaker.Shape()), Precision::Confusion());
}

// Corner construction at a vertex carrying a non-manifold edge is not supported.
TYPED_TEST(ChFi3d_NonManifoldTest, ValidEdgeAdjacentToContact_Fails_InputUnchanged)
{
  const TopoDS_Shape aShape = makeTouchingPrisms();
  const TopoDS_Edge  anAdjacent =
    findEdge(aShape, gp_Pnt(THE_SIDE, 0.0, THE_HEIGHT), gp_Pnt(THE_SIDE, THE_SIDE, THE_HEIGHT));
  ASSERT_FALSE(anAdjacent.IsNull());
  ASSERT_EQ(2u, faceUseCount(aShape, anAdjacent));
  const double aVolume  = volumeOf(aShape);
  const int    aNbFaces = countFaces(aShape);

  TypeParam aMaker(aShape);
  aMaker.Add(THE_SIZE, anAdjacent);
  ASSERT_NO_THROW(aMaker.Build());

  EXPECT_FALSE(aMaker.IsDone());
  expectNonManifoldStatus(aMaker, 1);
  EXPECT_EQ(aNbFaces, countFaces(aShape));
  EXPECT_NEAR(aVolume, volumeOf(aShape), Precision::Confusion());
}

// The circle ends on the seam vertex; the seam has two uses on one face and is a valid neighbour.
TYPED_TEST(ChFi3d_NonManifoldTest, CylinderCircleEdge_SeamOnAdjacentFace_Succeeds)
{
  const TopoDS_Shape aShape  = BRepPrimAPI_MakeCylinder(THE_SIDE, THE_SIDE).Shape();
  const TopoDS_Edge  aCircle = findEdgeOfType(aShape, GeomAbs_Circle);
  ASSERT_FALSE(aCircle.IsNull());

  TypeParam aMaker(aShape);
  aMaker.Add(THE_SIZE, aCircle);
  ASSERT_NO_THROW(aMaker.Build());
  ASSERT_TRUE(aMaker.IsDone());

  EXPECT_LT(volumeOf(aMaker.Shape()), volumeOf(aShape));
  EXPECT_TRUE(BRepCheck_Analyzer(aMaker.Shape()).IsValid());
}

// The seam is a regular (tangent) edge: no contour is built and Build raises.
TYPED_TEST(ChFi3d_NonManifoldTest, CylinderSeamEdge_TwoUsesOnOneFace_BuildRaises)
{
  const TopoDS_Shape aShape = BRepPrimAPI_MakeCylinder(THE_SIDE, THE_SIDE).Shape();
  const TopoDS_Edge  aSeam  = findEdgeOfType(aShape, GeomAbs_Line);
  ASSERT_FALSE(aSeam.IsNull());
  ASSERT_EQ(2u, faceUseCount(aShape, aSeam));

  TypeParam aMaker(aShape);
  aMaker.Add(THE_SIZE, aSeam);
  EXPECT_THROW(aMaker.Build(), Standard_Failure);
  EXPECT_FALSE(aMaker.IsDone());
}
