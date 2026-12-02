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

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <NCollection_List.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <gp.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
//==================================================================================================

TopoDS_Wire makeCapsuleWire(const double theX)
{
  const gp_Circ           aLeft(gp_Ax2(gp_Pnt(theX, 0.0, 0.0), gp::DZ(), gp::DX()), 5.0);
  const gp_Circ           aRight(gp_Ax2(gp_Pnt(theX + 10.0, 0.0, 0.0), gp::DZ(), gp::DX()), 5.0);
  BRepBuilderAPI_MakeWire aWire;
  aWire.Add(BRepBuilderAPI_MakeEdge(aLeft, 0.5 * M_PI, 1.5 * M_PI).Edge());
  aWire.Add(
    BRepBuilderAPI_MakeEdge(gp_Pnt(theX, -5.0, 0.0), gp_Pnt(theX + 10.0, -5.0, 0.0)).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(aRight, 1.5 * M_PI, 2.5 * M_PI).Edge());
  aWire.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(theX + 10.0, 5.0, 0.0), gp_Pnt(theX, 5.0, 0.0)).Edge());
  return aWire.Wire();
}

//==================================================================================================

TopoDS_Wire makeRegularPolygon(const int theNbSides, const double theRadius, const double theZ)
{
  BRepBuilderAPI_MakePolygon aPolygon;
  for (int i = 0; i < theNbSides; ++i)
  {
    const double anAngle = 2.0 * M_PI * i / theNbSides + M_PI / 4.0;
    aPolygon.Add(gp_Pnt(theRadius * std::cos(anAngle), theRadius * std::sin(anAngle), theZ));
  }
  aPolygon.Close();
  return aPolygon.Wire();
}

//==================================================================================================

double distance(const TopoDS_Shape& theShape1, const TopoDS_Shape& theShape2)
{
  BRepExtrema_DistShapeShape aDist(theShape1, theShape2);
  return aDist.IsDone() ? aDist.Value() : -1.0;
}
} // namespace

TEST(BRepOffsetAPI_ThruSectionsTest, RepeatedClosedSectionPreservesGeneratedFaces)
{
  const TopoDS_Wire aFirst = makeCapsuleWire(0.0);
  const gp_Circ     aCircle(gp_Ax2(gp_Pnt(50.0, 0.0, 15.0), gp::DX(), gp_Dir(0.0, 0.0, -1.0)), 3.0);
  const TopoDS_Wire aSecond =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(aCircle).Edge()).Wire();

  BRepOffsetAPI_ThruSections aLoft;
  aLoft.SetMaxDegree(5);
  aLoft.AddWire(aFirst);
  aLoft.AddWire(aSecond);
  aLoft.AddWire(makeCapsuleWire(90.0));
  aLoft.AddWire(aFirst);
  aLoft.Build();

  ASSERT_TRUE(aLoft.IsDone());
  ASSERT_FALSE(aLoft.Shape().IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aLoft.Shape()).IsValid());
  for (TopExp_Explorer anExp(aFirst, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const NCollection_List<TopoDS_Shape>& aGenerated = aLoft.Generated(anExp.Current());
    ASSERT_FALSE(aGenerated.IsEmpty());
    for (const TopoDS_Shape& aFace : aGenerated)
    {
      ASSERT_FALSE(aFace.IsNull());
      EXPECT_EQ(aFace.ShapeType(), TopAbs_FACE);
    }
  }
}

// The square's edges are split in two to match the octagon, so each of them generates two faces.
// Those faces and the edges generated from the square's corners must start on the square where
// the edge or the corner is
TEST(BRepOffsetAPI_ThruSectionsTest, SplitSectionEdgesGenerateTheirOwnFaces)
{
  const TopoDS_Wire aSquare   = makeRegularPolygon(4, 10.0, 0.0);
  const TopoDS_Wire anOctagon = makeRegularPolygon(8, 10.0, 10.0);

  BRepOffsetAPI_ThruSections aLoft(false, true);
  aLoft.AddWire(aSquare);
  aLoft.AddWire(anOctagon);
  aLoft.Build();

  ASSERT_TRUE(aLoft.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aLoft.Shape()).IsValid());
  for (TopExp_Explorer anExp(aSquare, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const NCollection_List<TopoDS_Shape>& aFaces = aLoft.Generated(anExp.Current());
    ASSERT_EQ(aFaces.Extent(), 2);
    for (const TopoDS_Shape& aFace : aFaces)
    {
      ASSERT_EQ(aFace.ShapeType(), TopAbs_FACE);
      int aNbOnEdge = 0;
      for (TopExp_Explorer aFaceEdges(aFace, TopAbs_EDGE); aFaceEdges.More(); aFaceEdges.Next())
      {
        TopoDS_Vertex aFirst, aLast;
        TopExp::Vertices(TopoDS::Edge(aFaceEdges.Current()), aFirst, aLast);
        if (distance(aFirst, anExp.Current()) < 1.e-7 && distance(aLast, anExp.Current()) < 1.e-7)
        {
          ++aNbOnEdge;
        }
      }
      EXPECT_EQ(aNbOnEdge, 1);
    }
  }
  for (TopExp_Explorer anExp(aSquare, TopAbs_VERTEX); anExp.More(); anExp.Next())
  {
    const NCollection_List<TopoDS_Shape>& anEdges = aLoft.Generated(anExp.Current());
    ASSERT_EQ(anEdges.Extent(), 1);
    ASSERT_EQ(anEdges.First().ShapeType(), TopAbs_EDGE);
    EXPECT_LT(distance(anEdges.First(), anExp.Current()), 1.e-7);
  }
}
