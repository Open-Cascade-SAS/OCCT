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
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepTools.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Ax1.hxx>
#include <gp_Trsf.hxx>

#include <gtest/gtest.h>

// Loading a face with the bounds of its boundary is the same as loading it restricted.
TEST(BRepAdaptor_SurfaceTest, InitializeWithBounds_SameAsRestricted)
{
  gp_Trsf aTrsf;
  aTrsf.SetRotation(gp_Ax1(gp_Pnt(1.0, 2.0, 3.0), gp_Dir(1.0, 1.0, 0.0)), 0.5);
  const TopoDS_Shape aCylinder =
    BRepPrimAPI_MakeCylinder(2.0, 5.0, 1.5).Shape().Moved(TopLoc_Location(aTrsf));

  int aNbFaces = 0;
  for (TopExp_Explorer anExp(aCylinder, TopAbs_FACE); anExp.More(); anExp.Next(), ++aNbFaces)
  {
    const TopoDS_Face&        aFace = TopoDS::Face(anExp.Current());
    const BRepAdaptor_Surface aRestricted(aFace, true);

    double aUMin = 0.0, aUMax = 0.0, aVMin = 0.0, aVMax = 0.0;
    BRepTools::UVBounds(aFace, aUMin, aUMax, aVMin, aVMax);
    BRepAdaptor_Surface aBounded;
    aBounded.Initialize(aFace, aUMin, aUMax, aVMin, aVMax);

    EXPECT_TRUE(aBounded.Face().IsEqual(aFace));
    EXPECT_EQ(aBounded.GetType(), aRestricted.GetType());
    EXPECT_EQ(aBounded.FirstUParameter(), aRestricted.FirstUParameter());
    EXPECT_EQ(aBounded.LastUParameter(), aRestricted.LastUParameter());
    EXPECT_EQ(aBounded.FirstVParameter(), aRestricted.FirstVParameter());
    EXPECT_EQ(aBounded.LastVParameter(), aRestricted.LastVParameter());

    const double aU = 0.5 * (aUMin + aUMax);
    const double aV = 0.5 * (aVMin + aVMax);
    EXPECT_EQ(aBounded.Value(aU, aV).Distance(aRestricted.Value(aU, aV)), 0.0);
  }
  EXPECT_EQ(aNbFaces, 5);
}
