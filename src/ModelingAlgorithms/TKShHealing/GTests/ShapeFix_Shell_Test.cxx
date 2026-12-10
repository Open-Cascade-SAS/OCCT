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

#include <BRep_Builder.hxx>
#include <ShapeBuild_ReShape.hxx>
#include <ShapeFix_Shell.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Wire.hxx>
#include <NCollection_IndexedMap.hxx>

#include <gtest/gtest.h>

TEST(ShapeFix_ShellTest, OrientationConflictPreservesDisconnectedFaces)
{
  BRep_Builder aBuilder;
  TopoDS_Edge  aFirst, aSecond, aThird;
  aBuilder.MakeEdge(aFirst);
  aBuilder.MakeEdge(aSecond);
  aBuilder.MakeEdge(aThird);
  TopoDS_Shell aShell;
  aBuilder.MakeShell(aShell);
  for (int i = 0; i < 3; ++i)
  {
    TopoDS_Wire aWire;
    aBuilder.MakeWire(aWire);
    if (i < 2)
    {
      // The shared edges require opposite choices for the second face.
      aBuilder.Add(aWire, aFirst);
      aBuilder.Add(aWire, i == 0 ? aSecond : aSecond.Reversed());
    }
    else
    {
      aBuilder.Add(aWire, aThird);
    }
    TopoDS_Face aFace;
    aBuilder.MakeFace(aFace);
    aBuilder.Add(aFace, aWire);
    aBuilder.Add(aShell, aFace);
  }

  ShapeFix_Shell                        aFix(aShell);
  const occ::handle<ShapeBuild_ReShape> aContext = new ShapeBuild_ReShape;
  aFix.SetContext(aContext);
  ASSERT_TRUE(aFix.FixFaceOrientation(aShell));
  EXPECT_TRUE(aFix.Status(ShapeExtend_FAIL));
  EXPECT_TRUE(aFix.Status(ShapeExtend_DONE2));
  EXPECT_EQ(aFix.ErrorFaces().NbChildren(), 1);
  EXPECT_EQ(aFix.NbShells(), 3);
  EXPECT_TRUE(aContext->Apply(aShell).IsSame(aFix.Shape()));
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces;
  TopExp::MapShapes(aShell, TopAbs_FACE, aFaces);
  for (TopExp_Explorer anExp(aFix.Shape(), TopAbs_SHELL); anExp.More(); anExp.Next())
  {
    EXPECT_EQ(anExp.Current().NbChildren(), 1);
    TopExp_Explorer aFace(anExp.Current(), TopAbs_FACE);
    ASSERT_TRUE(aFace.More());
    EXPECT_TRUE(aFaces.RemoveKey(aFace.Current()));
  }
  EXPECT_TRUE(aFaces.IsEmpty());

  aFix.Init(aShell);
  EXPECT_FALSE(aFix.Status(ShapeExtend_FAIL));
  EXPECT_TRUE(aFix.ErrorFaces().IsNull());
}
