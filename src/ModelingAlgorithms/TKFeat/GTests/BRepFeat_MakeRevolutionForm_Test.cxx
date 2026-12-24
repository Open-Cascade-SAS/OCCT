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
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFeat_MakeRevolutionForm.hxx>
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRep_Tool.hxx>
#include <GProp_GProps.hxx>
#include <Geom_Plane.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <NCollection_IndexedMap.hxx>
#include <NCollection_List.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Ax1.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gtest/gtest.h>

namespace
{
double volumeOf(const TopoDS_Shape& theShape)
{
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(theShape, aProps);
  return aProps.Mass();
}

bool hasDegeneratedEdge(const TopoDS_Shape& theShape)
{
  for (TopExp_Explorer anExp(theShape, TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    if (BRep_Tool::Degenerated(TopoDS::Edge(anExp.Current())))
    {
      return true;
    }
  }
  return false;
}

//==================================================================================================

//! Performs a rib of revolution about the Z axis through theStart, theMiddle and theEnd.
bool performRib(BRepFeat_MakeRevolutionForm& theRib,
                const TopoDS_Shape&          theBase,
                const gp_Pnt&                theStart,
                const gp_Pnt&                theMiddle,
                const gp_Pnt&                theEnd)
{
  BRepBuilderAPI_MakeWire aProfile;
  aProfile.Add(BRepBuilderAPI_MakeEdge(theStart, theMiddle).Edge());
  aProfile.Add(BRepBuilderAPI_MakeEdge(theMiddle, theEnd).Edge());
  const occ::handle<Geom_Plane> aPlane   = new Geom_Plane(theStart, gp_Dir(-1.0, 0.0, 0.0));
  bool                          aSliding = true;

  theRib.Init(theBase,
              aProfile.Wire(),
              aPlane,
              gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)),
              0.2,
              0.2,
              1,
              aSliding);
  if (!theRib.IsDone())
  {
    return false;
  }
  theRib.Perform();
  return theRib.IsDone();
}

//==================================================================================================

//! Returns the volume added by the rib, or -1 on failure.
double addRib(const TopoDS_Shape& theBase,
              const gp_Pnt&       theStart,
              const gp_Pnt&       theMiddle,
              const gp_Pnt&       theEnd)
{
  BRepFeat_MakeRevolutionForm aRib;
  if (!performRib(aRib, theBase, theStart, theMiddle, theEnd)
      || !BRepCheck_Analyzer(aRib.Shape()).IsValid())
  {
    return -1.0;
  }
  return volumeOf(aRib.Shape()) - volumeOf(theBase);
}

//==================================================================================================

TopoDS_Shape findModifiedFace(BRepFeat_MakeRevolutionForm& theRib, const TopoDS_Shape& theBase)
{
  for (TopExp_Explorer anExp(theBase, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    if (!theRib.Modified(anExp.Current()).IsEmpty())
    {
      return anExp.Current();
    }
  }
  return TopoDS_Shape();
}
} // namespace

// A rib of revolution slides on the face it starts and ends on. The apex of a cone and the poles of
// a sphere are degenerated edges, which have no 3D curve, and the rib used to read one for every
// edge of the base.
TEST(BRepFeat_MakeRevolutionForm, RibOnConeWithApex)
{
  // r(z) = 4 - z / 2: both ends of the profile lie on the cone, and the profile bulges out between
  const gp_Pnt aStart(0.0, -3.0, 2.0);
  const gp_Pnt aMiddle(0.0, -4.5, 4.0);
  const gp_Pnt anEnd(0.0, -1.0, 6.0);

  // the same cone cut off at z = 7, above the rib, so it has no apex
  const TopoDS_Shape aCutOff = BRepPrimAPI_MakeCone(4.0, 0.5, 7.0).Shape();
  ASSERT_FALSE(hasDegeneratedEdge(aCutOff));
  const double aCutOffRib = addRib(aCutOff, aStart, aMiddle, anEnd);
  ASSERT_GT(aCutOffRib, 0.0);

  const TopoDS_Shape aCone = BRepPrimAPI_MakeCone(4.0, 0.0, 8.0).Shape();
  ASSERT_TRUE(hasDegeneratedEdge(aCone));
  double aConeRib = -1.0;
  ASSERT_NO_THROW(aConeRib = addRib(aCone, aStart, aMiddle, anEnd));
  // the apex is out of the rib's reach, so it adds the same material as on the cut-off cone
  EXPECT_NEAR(aConeRib, aCutOffRib, 1.e-6);
}

TEST(BRepFeat_MakeRevolutionForm, RibOnSphere)
{
  const TopoDS_Shape aSphere = BRepPrimAPI_MakeSphere(5.0).Shape();
  ASSERT_TRUE(hasDegeneratedEdge(aSphere));
  double aRib = -1.0;
  ASSERT_NO_THROW(
    aRib = addRib(aSphere, gp_Pnt(0.0, -4.0, 3.0), gp_Pnt(0.0, -5.2, 4.2), gp_Pnt(0.0, -3.0, 4.0)));
  EXPECT_GT(aRib, 0.0);
}

TEST(BRepFeat_MakeRevolutionForm, Modified_TwoRibs_ResultsAreIndependent)
{
  const gp_Pnt aStart(0.0, -3.0, 2.0);
  const gp_Pnt aMiddle(0.0, -4.5, 4.0);
  const gp_Pnt anEnd(0.0, -1.0, 6.0);

  const TopoDS_Shape aBase1 = BRepPrimAPI_MakeCone(4.0, 0.5, 7.0).Shape();
  const TopoDS_Shape aBase2 = BRepPrimAPI_MakeCone(4.0, 0.5, 7.0).Shape();

  BRepFeat_MakeRevolutionForm aRib1;
  BRepFeat_MakeRevolutionForm aRib2;
  ASSERT_TRUE(performRib(aRib1, aBase1, aStart, aMiddle, anEnd));
  ASSERT_TRUE(performRib(aRib2, aBase2, aStart, aMiddle, anEnd));

  const TopoDS_Shape aFace1 = findModifiedFace(aRib1, aBase1);
  ASSERT_FALSE(aFace1.IsNull());
  const NCollection_List<TopoDS_Shape>& aMod1      = aRib1.Modified(aFace1);
  const NCollection_List<TopoDS_Shape>  anExpected = aMod1;

  const TopoDS_Shape aFace2 = findModifiedFace(aRib2, aBase2);
  ASSERT_FALSE(aFace2.IsNull());

  ASSERT_EQ(aMod1.Size(), anExpected.Size());
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aResultFaces;
  TopExp::MapShapes(aRib1.Shape(), TopAbs_FACE, aResultFaces);
  NCollection_List<TopoDS_Shape>::Iterator aModIt(aMod1);
  NCollection_List<TopoDS_Shape>::Iterator anExpIt(anExpected);
  for (; aModIt.More() && anExpIt.More(); aModIt.Next(), anExpIt.Next())
  {
    EXPECT_TRUE(aModIt.Value().IsSame(anExpIt.Value()));
    EXPECT_TRUE(aResultFaces.Contains(aModIt.Value()));
  }
}
