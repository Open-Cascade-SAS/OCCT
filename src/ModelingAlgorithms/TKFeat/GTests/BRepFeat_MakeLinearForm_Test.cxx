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

#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFeat_MakeLinearForm.hxx>
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <GProp_GProps.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Plane.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gtest/gtest.h>

#include <cmath>
#include <utility>

namespace
{
double volumeOf(const TopoDS_Shape& theShape)
{
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(theShape, aProps);
  return aProps.Mass();
}

// Plate of thickness 1 with a wall of height 10
TopoDS_Shape makePlateWithWall()
{
  return BRepAlgoAPI_Fuse(
           BRepPrimAPI_MakeBox(gp_Pnt(-10.0, -5.0, 0.0), gp_Pnt(0.0, 5.0, 1.0)).Shape(),
           BRepPrimAPI_MakeBox(gp_Pnt(-1.0, -5.0, 0.0), gp_Pnt(0.0, 5.0, 10.0)).Shape())
    .Shape();
}

// Adds a rib of width 0.4 with a profile in plane Y = 0. Returns a null shape if it is not done.
TopoDS_Shape addRib(const TopoDS_Shape& theBase, const TopoDS_Edge& theProfile)
{
  BRepBuilderAPI_MakeWire aProfile(theProfile);
  bool                    aSliding = false;
  BRepFeat_MakeLinearForm aRib;
  aRib.Init(theBase,
            aProfile.Wire(),
            new Geom_Plane(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 1.0, 0.0)),
            gp_Vec(0.0, 0.2, 0.0),
            gp_Vec(0.0, -0.2, 0.0),
            1,
            aSliding);
  if (!aRib.IsDone())
  {
    return TopoDS_Shape();
  }
  aRib.Perform();
  return aRib.IsDone() ? aRib.Shape() : TopoDS_Shape();
}
} // namespace

// Computed parameter of profile end on wall can be slightly above last parameter of edge.
TEST(BRepFeat_MakeLinearForm, RibBetweenPlateAndWall_AllSizes)
{
  const TopoDS_Shape aPlate =
    BRepPrimAPI_MakeBox(gp_Pnt(-10.0, -5.0, 0.0), gp_Pnt(0.0, 5.0, 1.0)).Shape();
  const TopoDS_Shape aWall =
    BRepPrimAPI_MakeBox(gp_Pnt(-1.0, -5.0, 0.0), gp_Pnt(0.0, 5.0, 10.0)).Shape();
  const TopoDS_Shape aBase       = BRepAlgoAPI_Fuse(aPlate, aWall).Shape();
  const double       aBaseVolume = volumeOf(aBase);

  for (int i = 1; i <= 10; ++i)
  {
    for (int j = 1; j <= 10; ++j)
    {
      const double aLength = 0.37 * i;
      const double aHeight = 0.41 * j;
      SCOPED_TRACE(testing::Message() << "length " << aLength << ", height " << aHeight);
      const gp_Pnt            aStart(-1.0 - aLength, 0.0, 1.0);
      const gp_Pnt            anEnd(-1.0, 0.0, 1.0 + aHeight);
      BRepBuilderAPI_MakeWire aProfile(BRepBuilderAPI_MakeEdge(aStart, anEnd).Edge());
      ASSERT_TRUE(aProfile.IsDone());

      bool                    aSliding = false;
      BRepFeat_MakeLinearForm aRib;
      aRib.Init(aBase,
                aProfile.Wire(),
                new Geom_Plane(aStart, gp_Dir(0.0, 1.0, 0.0)),
                gp_Vec(0.0, 0.2, 0.0),
                gp_Vec(0.0, -0.2, 0.0),
                1,
                aSliding);
      ASSERT_TRUE(aRib.IsDone());
      aRib.Perform();
      ASSERT_TRUE(aRib.IsDone());
      EXPECT_TRUE(BRepCheck_Analyzer(aRib.Shape()).IsValid());
      EXPECT_NEAR(volumeOf(aRib.Shape()) - aBaseVolume, 0.5 * aLength * aHeight * 0.4, 1.e-6);
    }
  }
}

// Arc profiles which start at parameter 0 or 2 * PI, or pass over origin of circle.
TEST(BRepFeat_MakeLinearForm, RibWithArcProfile)
{
  const TopoDS_Shape aBase       = makePlateWithWall();
  const double       aBaseVolume = volumeOf(aBase);

  for (const auto& [aLength, aHeight] :
       {std::pair(1.0, 0.2), std::pair(1.7, 0.5), std::pair(2.1, 1.0), std::pair(3.1, 0.4)})
  {
    for (const double anOrigin : {0.0, 5.8})
    {
      SCOPED_TRACE(testing::Message() << "length " << aLength << ", height " << aHeight
                                      << ", first parameter " << anOrigin);
      const gp_Pnt aStart(-1.0 - aLength, 0.0, 1.0);
      const gp_Pnt anEnd(-1.0, 0.0, 1.0 + aHeight);
      const double aChord = aStart.Distance(anEnd);
      const gp_Dir aSide(-aHeight, 0.0, aLength);
      const gp_Pnt aMiddle =
        aStart.Translated(0.5 * gp_Vec(aStart, anEnd) + gp_Vec(aSide) * (0.1 * aChord));

      const occ::handle<Geom_TrimmedCurve> anArc =
        GC_MakeArcOfCircle(aStart, aMiddle, anEnd).Value();
      gp_Circ aCircle = occ::down_cast<Geom_Circle>(anArc->BasisCurve())->Circ();
      aCircle.Rotate(aCircle.Axis(), -anOrigin);
      const TopoDS_Edge anEdge = BRepBuilderAPI_MakeEdge(new Geom_Circle(aCircle),
                                                         anOrigin,
                                                         anOrigin + anArc->LastParameter());

      const TopoDS_Shape aRib = addRib(aBase, anEdge);
      ASSERT_FALSE(aRib.IsNull());
      EXPECT_TRUE(BRepCheck_Analyzer(aRib).IsValid());
      const double anAngle   = anArc->LastParameter();
      const double aRadius   = aCircle.Radius();
      const double aSegment  = 0.5 * aRadius * aRadius * (anAngle - std::sin(anAngle));
      const double aTriangle = 0.5 * aLength * aHeight;
      EXPECT_NEAR(volumeOf(aRib) - aBaseVolume, (aTriangle + aSegment) * 0.4, 1.e-6);
    }
  }
}

// Profile end lies on two faces of wall.
TEST(BRepFeat_MakeLinearForm, RibEndingOnTopEdgeOfWall)
{
  const TopoDS_Shape aBase = makePlateWithWall();
  const TopoDS_Shape aRib =
    addRib(aBase, BRepBuilderAPI_MakeEdge(gp_Pnt(-3.0, 0.0, 1.0), gp_Pnt(-1.0, 0.0, 10.0)));
  ASSERT_FALSE(aRib.IsNull());
  EXPECT_TRUE(BRepCheck_Analyzer(aRib).IsValid());
  EXPECT_NEAR(volumeOf(aRib) - volumeOf(aBase), 0.5 * 2.0 * 9.0 * 0.4, 1.e-6);
}
