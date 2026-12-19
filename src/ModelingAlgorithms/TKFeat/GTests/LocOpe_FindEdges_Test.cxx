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

#include <BRep_Tool.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <Geom_Plane.hxx>
#include <LocOpe_FindEdges.hxx>
#include <LocOpe_FindEdgesInFace.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <gtest/gtest.h>

namespace
{
//! Edges of a shape that are degenerated: they have a 2D curve and no 3D curve.
int countDegeneratedEdges(const TopoDS_Shape& theShape)
{
  int aNb = 0;
  for (TopExp_Explorer anExp(theShape, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    if (BRep_Tool::Degenerated(TopoDS::Edge(anExp.Current())))
    {
      ++aNb;
    }
  }
  return aNb;
}

//! The first face of a shape that lies on a plane.
TopoDS_Face findPlanarFace(const TopoDS_Shape& theShape)
{
  for (TopExp_Explorer anExp(theShape, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face& aFace = TopoDS::Face(anExp.Current());
    if (!occ::down_cast<Geom_Plane>(BRep_Tool::Surface(aFace)).IsNull())
    {
      return aFace;
    }
  }
  return TopoDS_Face();
}
} // namespace

TEST(LocOpe_FindEdgesInFace, ShapeWithoutDegeneratedEdgesIsUnchanged)
{
  const TopoDS_Shape aBox  = BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape();
  const TopoDS_Face  aFace = findPlanarFace(aBox);
  ASSERT_FALSE(aFace.IsNull());

  LocOpe_FindEdgesInFace aFinder;
  ASSERT_NO_THROW(aFinder.Set(aBox, aFace));
  int aNb = 0;
  for (aFinder.Init(); aFinder.More(); aFinder.Next())
  {
    ++aNb;
  }
  // the four edges of the face
  EXPECT_EQ(aNb, 4);
}

// The apex of a cone is a degenerated edge, and so is each pole of a sphere. Such an edge has no
// 3D curve, and the finder used to read one for every edge of the shape.
TEST(LocOpe_FindEdgesInFace, ShapeWithDegeneratedEdgeIsSkipped)
{
  const TopoDS_Shape aCone = BRepPrimAPI_MakeCone(10.0, 0.0, 20.0).Shape();
  ASSERT_GT(countDegeneratedEdges(aCone), 0);
  const TopoDS_Face aBase = findPlanarFace(aCone);
  ASSERT_FALSE(aBase.IsNull());

  LocOpe_FindEdgesInFace aFinder;
  ASSERT_NO_THROW(aFinder.Set(aCone, aBase));
  int aNb = 0;
  for (aFinder.Init(); aFinder.More(); aFinder.Next())
  {
    EXPECT_FALSE(BRep_Tool::Degenerated(aFinder.Edge()));
    ++aNb;
  }
  // the circle bounding the base
  EXPECT_EQ(aNb, 1);
}

TEST(LocOpe_FindEdges, ShapesWithoutDegeneratedEdgesAreUnchanged)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape();

  LocOpe_FindEdges aFinder;
  ASSERT_NO_THROW(aFinder.Set(aBox, aBox));
  int aNb = 0;
  for (aFinder.InitIterator(); aFinder.More(); aFinder.Next())
  {
    EXPECT_TRUE(aFinder.EdgeFrom().IsSame(aFinder.EdgeTo()));
    ++aNb;
  }
  // every edge of the box pairs with itself, once per face that uses it
  EXPECT_EQ(aNb, 24);
}

TEST(LocOpe_FindEdges, ShapesWithDegeneratedEdgesAreSkipped)
{
  const TopoDS_Shape aCone   = BRepPrimAPI_MakeCone(10.0, 0.0, 20.0).Shape();
  const TopoDS_Shape aSphere = BRepPrimAPI_MakeSphere(10.0).Shape();
  for (const TopoDS_Shape& aShape : {aCone, aSphere})
  {
    ASSERT_GT(countDegeneratedEdges(aShape), 0);

    LocOpe_FindEdges aFinder;
    ASSERT_NO_THROW(aFinder.Set(aShape, aShape));
    for (aFinder.InitIterator(); aFinder.More(); aFinder.Next())
    {
      EXPECT_FALSE(BRep_Tool::Degenerated(aFinder.EdgeFrom()));
      EXPECT_FALSE(BRep_Tool::Degenerated(aFinder.EdgeTo()));
    }
  }
}
