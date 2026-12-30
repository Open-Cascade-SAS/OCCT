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

#include <gtest/gtest.h>

#include <Bnd_Box.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <BRepFill_Filling.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <GeomAbs_Shape.hxx>
#include <GeomAbs_CurveType.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <gp_Circ.hxx>
#include <Standard_Failure.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>

namespace
{

// Height of top circle of cone.
constexpr double THE_HEIGHT = 30.0;

//==================================================================================================

// Returns highest Z of cap on top circle of cone with radii 20 and 10, joined to conical face
// with theContinuity. Tip of cone is at Z = 60.
double capTop(const GeomAbs_Shape theContinuity)
{
  const TopoDS_Shape aCone = BRepPrimAPI_MakeCone(20.0, 10.0, THE_HEIGHT).Shape();
  TopoDS_Face        aWall;
  for (TopExp_Explorer anExp(aCone, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    const TopoDS_Face& aFace = TopoDS::Face(anExp.Current());
    if (BRepAdaptor_Surface(aFace).GetType() == GeomAbs_Cone)
    {
      aWall = aFace;
    }
  }
  TopoDS_Edge aRim;
  for (TopExp_Explorer anExp(aWall, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    const TopoDS_Edge&      anEdge = TopoDS::Edge(anExp.Current());
    const BRepAdaptor_Curve aCurve(anEdge);
    if (aCurve.GetType() == GeomAbs_Circle && aCurve.Circle().Location().Z() > 0.5 * THE_HEIGHT)
    {
      aRim = anEdge;
    }
  }

  BRepFill_Filling aFilling;
  aFilling.Add(aRim, aWall, theContinuity);
  aFilling.Build();
  if (!aFilling.IsDone())
  {
    ADD_FAILURE() << "filling is not done";
    return 0.0;
  }
  Bnd_Box aBox;
  BRepBndLib::Add(aFilling.Face(), aBox);
  return aBox.Get().Zmax;
}

} // namespace

TEST(BRepFill_FillingTest, Add_PositionOnly_GivesFlatCap)
{
  // Box of result is enlarged by its tolerance.
  EXPECT_NEAR(capTop(GeomAbs_C0), THE_HEIGHT, 1.0e-3);
}

TEST(BRepFill_FillingTest, Add_TangentJoin_GivesCapBelowTipOfCone)
{
  const double aTop = capTop(GeomAbs_G1);
  EXPECT_GT(aTop, THE_HEIGHT + 5.0);
  EXPECT_LT(aTop, 2.0 * THE_HEIGHT);
  // C1 is same order of contact as G1.
  EXPECT_DOUBLE_EQ(capTop(GeomAbs_C1), aTop);
}

TEST(BRepFill_FillingTest, Add_CurvatureJoin_GivesOtherCapThanTangentJoin)
{
  // Curvature join follows side of cone longer than tangent join.
  const double aTop = capTop(GeomAbs_G2);
  EXPECT_GT(aTop, capTop(GeomAbs_G1));
  EXPECT_DOUBLE_EQ(capTop(GeomAbs_C2), aTop);
}

TEST(BRepFill_FillingTest, Add_ContinuityAboveCurvature_Throws)
{
  EXPECT_THROW(capTop(GeomAbs_C3), Standard_Failure);
}
