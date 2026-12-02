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
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepTopAdaptor_FClass2d.hxx>
#include <Geom_Surface.hxx>
#include <gp_Pnt.hxx>
#include <Precision.hxx>
#include <TopAbs_State.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>

#include <gtest/gtest.h>

TEST(BRepClass3d_SolidClassifierTest, PointInside_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(5.0, 5.0, 5.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_IN) << "Point (5,5,5) should be inside the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointOutside_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(20.0, 20.0, 20.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_OUT) << "Point (20,20,20) should be outside the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointOnFace_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(5.0, 5.0, 0.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_ON)
    << "Point (5,5,0) should be on the bottom face of the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointInside_Sphere)
{
  BRepPrimAPI_MakeSphere aMakeSphere(10.0);
  const TopoDS_Shape&    aSphere = aMakeSphere.Shape();
  ASSERT_TRUE(aMakeSphere.IsDone()) << "Sphere creation failed";

  BRepClass3d_SolidClassifier aClassifier(aSphere);
  aClassifier.Perform(gp_Pnt(0.0, 0.0, 0.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_IN) << "Origin should be inside the sphere";
}

TEST(BRepClass3d_SolidClassifierTest, PerformInfinitePoint)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.PerformInfinitePoint(Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_OUT) << "Infinite point should be outside the box";
}

// Every face of this box has its wires reversed, so each face is its surface minus the
// original rectangle and its infinite point classifies IN. No face then gives
// BRepClass3d_SolidExplorer::OtherSegment() a usable segment on the first pass, and the
// retry replaces each face's intersector with an unrestricted one
TEST(BRepClass3d_SolidClassifierTest, ReusedClassifierAfterIntersectorReplacement)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRep_Builder aBuilder;
  TopoDS_Shell aShell;
  aBuilder.MakeShell(aShell);
  for (TopExp_Explorer aFaceExp(aBox, TopAbs_FACE); aFaceExp.More(); aFaceExp.Next())
  {
    const TopoDS_Face&        aFace = TopoDS::Face(aFaceExp.Current());
    TopLoc_Location           aLoc;
    occ::handle<Geom_Surface> aSurf = BRep_Tool::Surface(aFace, aLoc);
    TopoDS_Face               anInverted;
    aBuilder.MakeFace(anInverted, aSurf, aLoc, BRep_Tool::Tolerance(aFace));
    for (TopExp_Explorer aWireExp(aFace.Oriented(TopAbs_FORWARD), TopAbs_WIRE); aWireExp.More();
         aWireExp.Next())
    {
      aBuilder.Add(anInverted, aWireExp.Current().Reversed());
    }
    anInverted.Orientation(aFace.Orientation());
    // The retry only replaces an intersector for a face whose infinite point is IN
    ASSERT_EQ(BRepTopAdaptor_FClass2d(anInverted, Precision::Confusion()).PerformInfinitePoint(),
              TopAbs_IN);
    aBuilder.Add(aShell, anInverted);
  }
  TopoDS_Solid aSolid;
  aBuilder.MakeSolid(aSolid);
  aBuilder.Add(aSolid, aShell);

  // One classifier keeps the replaced intersectors from earlier points; a fresh one per
  // point builds them anew. Both must agree
  BRepClass3d_SolidClassifier aReused(aSolid);
  for (const gp_Pnt& aPnt : {gp_Pnt(5.0, 5.0, 5.0), gp_Pnt(20.0, 5.0, 5.0), gp_Pnt(5.0, 5.0, 10.0)})
  {
    aReused.Perform(aPnt, Precision::Confusion());
    BRepClass3d_SolidClassifier aFresh(aSolid);
    aFresh.Perform(aPnt, Precision::Confusion());
    EXPECT_EQ(aReused.State(), aFresh.State())
      << "Point (" << aPnt.X() << "," << aPnt.Y() << "," << aPnt.Z() << ")";
  }
}
