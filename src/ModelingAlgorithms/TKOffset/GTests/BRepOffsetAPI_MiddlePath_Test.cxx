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

#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <BRepOffsetAPI_MiddlePath.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <GProp_GProps.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <BRep_Tool.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{

// Returns the face of the shape with the given index in the order of TopExp_Explorer.
TopoDS_Shape faceOf(const TopoDS_Shape& theShape, const int theIndex)
{
  int anIndex = 0;
  for (TopExp_Explorer anExp(theShape, TopAbs_FACE); anExp.More(); anExp.Next(), ++anIndex)
  {
    if (anIndex == theIndex)
    {
      return anExp.Current();
    }
  }
  return TopoDS_Shape();
}

// Returns the centre of mass of a face.
gp_Pnt centreOf(const TopoDS_Shape& theFace)
{
  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(theFace, aProps);
  return aProps.CentreOfMass();
}

// Returns a prism of height 10 on a regular hexagon of radius 5.
TopoDS_Shape makeHexagonalPrism()
{
  BRepBuilderAPI_MakePolygon aPolygon;
  for (int i = 0; i < 6; ++i)
  {
    const double anAngle = i * M_PI / 3.0;
    aPolygon.Add(gp_Pnt(5.0 * std::cos(anAngle), 5.0 * std::sin(anAngle), 0.0));
  }
  aPolygon.Close();
  return BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(aPolygon.Wire()).Face(),
                               gp_Vec(0.0, 0.0, 10.0))
    .Shape();
}

} // namespace

TEST(BRepOffsetAPI_MiddlePathTest, Box_OppositeFaces_GivesStraightPath)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape();

  BRepOffsetAPI_MiddlePath aBuilder(aBox, faceOf(aBox, 0), faceOf(aBox, 1));
  aBuilder.Build();
  ASSERT_TRUE(aBuilder.IsDone());

  GProp_GProps aProps;
  BRepGProp::LinearProperties(aBuilder.Shape(), aProps);
  EXPECT_NEAR(aProps.Mass(), 10.0, 1.0e-7);
}

// The two sections share an edge, so the paths from the shared vertices have no edge to follow.
TEST(BRepOffsetAPI_MiddlePathTest, Box_AdjacentFaces_IsNotDone)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape();

  BRepOffsetAPI_MiddlePath aBuilder(aBox, faceOf(aBox, 0), faceOf(aBox, 2));
  aBuilder.Build();
  EXPECT_FALSE(aBuilder.IsDone());
}

TEST(BRepOffsetAPI_MiddlePathTest, Box_SameFaceTwice_IsNotDone)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 10.0, 10.0).Shape();

  BRepOffsetAPI_MiddlePath aBuilder(aBox, faceOf(aBox, 0), faceOf(aBox, 0));
  aBuilder.Build();
  EXPECT_FALSE(aBuilder.IsDone());
}

// Two side faces of a hexagonal prism with one side face between them. The paths along the
// top and bottom reach the end section after one edge and the two others after three.
TEST(BRepOffsetAPI_MiddlePathTest, HexagonalPrism_SideFacesOneApart_GivesPathBetweenCentres)
{
  const TopoDS_Shape aPrism = makeHexagonalPrism();
  const TopoDS_Shape aStart = faceOf(aPrism, 0);
  const TopoDS_Shape anEnd  = faceOf(aPrism, 2);
  ASSERT_FALSE(aStart.IsNull());
  ASSERT_FALSE(anEnd.IsNull());

  BRepOffsetAPI_MiddlePath aBuilder(aPrism, aStart, anEnd);
  aBuilder.Build();
  ASSERT_TRUE(aBuilder.IsDone());
  ASSERT_EQ(aBuilder.Shape().ShapeType(), TopAbs_WIRE);
  EXPECT_TRUE(BRepCheck_Analyzer(aBuilder.Shape()).IsValid());

  TopoDS_Vertex aFirst, aLast;
  TopExp::Vertices(TopoDS::Wire(aBuilder.Shape()), aFirst, aLast);
  ASSERT_FALSE(aFirst.IsNull());
  ASSERT_FALSE(aLast.IsNull());

  const gp_Pnt aStartCentre = centreOf(aStart);
  const gp_Pnt anEndCentre  = centreOf(anEnd);
  const gp_Pnt aFirstPnt    = BRep_Tool::Pnt(aFirst);
  const gp_Pnt aLastPnt     = BRep_Tool::Pnt(aLast);
  EXPECT_NEAR(std::min(aFirstPnt.Distance(aStartCentre), aLastPnt.Distance(aStartCentre)),
              0.0,
              1.0e-6);
  EXPECT_NEAR(std::min(aFirstPnt.Distance(anEndCentre), aLastPnt.Distance(anEndCentre)),
              0.0,
              1.0e-6);

  // The path is not shorter than the chord between the centres.
  GProp_GProps aProps;
  BRepGProp::LinearProperties(aBuilder.Shape(), aProps);
  EXPECT_GE(aProps.Mass(), aStartCentre.Distance(anEndCentre) - 1.0e-7);
}
