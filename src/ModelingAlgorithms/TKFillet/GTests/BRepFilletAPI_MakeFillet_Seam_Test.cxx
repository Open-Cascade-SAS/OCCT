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

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakeTorus.hxx>
#include <BRep_Tool.hxx>
#include <GProp_GProps.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <TopExp.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
constexpr double THE_DEGREE = M_PI / 180.0;

//==================================================================================================

double volumeOf(const TopoDS_Shape& theShape)
{
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(theShape, aProps);
  return aProps.Mass();
}

//==================================================================================================

//! Returns a frame at thePoint with main direction theAxis and X direction theX
//! turned by theAngle about theAxis. The seam of a primitive is on its X side.
gp_Ax2 turnedFrame(const gp_Pnt& thePoint,
                   const gp_Dir& theAxis,
                   const gp_Dir& theX,
                   const double  theAngle)
{
  gp_Ax2 aFrame(thePoint, theAxis, theX);
  aFrame.Rotate(gp_Ax1(thePoint, theAxis), theAngle);
  return aFrame;
}

//==================================================================================================

//! Returns the section of a square post along Z with corners at theRadius
//! from theCenter on the lines along X and Y.
NCollection_Array1<gp_Pnt> squareSection(const gp_Pnt& theCenter, const double theRadius)
{
  NCollection_Array1<gp_Pnt> aSection(1, 4);
  aSection(1) = theCenter.Translated(gp_Vec(theRadius, 0.0, 0.0));
  aSection(2) = theCenter.Translated(gp_Vec(0.0, theRadius, 0.0));
  aSection(3) = theCenter.Translated(gp_Vec(-theRadius, 0.0, 0.0));
  aSection(4) = theCenter.Translated(gp_Vec(0.0, -theRadius, 0.0));
  return aSection;
}

//==================================================================================================

//! Fuses theBase with a post of section theSection along Z, fillets the edges where
//! the sides of the post leave the curved face of theBase, checks the result and
//! returns the volume that the fillets add.
void filletPostRoot(const TopoDS_Shape&               theBase,
                    const NCollection_Array1<gp_Pnt>& theSection,
                    const double                      theHeight,
                    const double                      theRadius,
                    double&                           theAddedVolume)
{
  theAddedVolume = 0.0;
  gp_XYZ                     aCenter(0.0, 0.0, 0.0);
  BRepBuilderAPI_MakePolygon aPolygon;
  for (int i = theSection.Lower(); i <= theSection.Upper(); ++i)
  {
    aPolygon.Add(theSection(i));
    aCenter += theSection(i).XYZ();
  }
  aPolygon.Close();
  aCenter /= theSection.Length();
  const gp_Lin aPostAxis(gp_Pnt(aCenter), gp::DZ());

  BRepBuilderAPI_MakeFace aSectionFace(aPolygon.Wire(), true);
  ASSERT_TRUE(aSectionFace.IsDone());
  const TopoDS_Shape aPost =
    BRepPrimAPI_MakePrism(aSectionFace.Face(), gp_Vec(0.0, 0.0, theHeight)).Shape();
  BRepAlgoAPI_Fuse aFuse(theBase, aPost);
  ASSERT_TRUE(aFuse.IsDone());
  const TopoDS_Shape aSolid = aFuse.Shape();

  NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>
    anEdgeFaces;
  TopExp::MapShapesAndAncestors(aSolid, TopAbs_EDGE, TopAbs_FACE, anEdgeFaces);
  BRepFilletAPI_MakeFillet aFillet(aSolid);
  int                      aNbRootEdges = 0;
  for (int i = 1; i <= anEdgeFaces.Extent(); ++i)
  {
    const TopoDS_Edge& anEdge = TopoDS::Edge(anEdgeFaces.FindKey(i));
    if (BRep_Tool::Degenerated(anEdge))
    {
      continue;
    }
    bool hasPlane = false, hasCurved = false;
    for (const TopoDS_Shape& aFace : anEdgeFaces(i))
    {
      const bool isPlane = BRepAdaptor_Surface(TopoDS::Face(aFace)).GetType() == GeomAbs_Plane;
      hasPlane           = hasPlane || isPlane;
      hasCurved          = hasCurved || !isPlane;
    }
    const BRepAdaptor_Curve aCurve(anEdge);
    const gp_Pnt aMiddle = aCurve.Value(0.5 * (aCurve.FirstParameter() + aCurve.LastParameter()));
    if (hasPlane && hasCurved && aPostAxis.Distance(aMiddle) < 12.0 && aFillet.Contour(anEdge) == 0)
    {
      aFillet.Add(theRadius, anEdge);
      ++aNbRootEdges;
    }
  }
  ASSERT_GE(aNbRootEdges, theSection.Length());

  aFillet.Build();
  ASSERT_TRUE(aFillet.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
  theAddedVolume = volumeOf(aFillet.Shape()) - volumeOf(aSolid);
}

//==================================================================================================

//! Fillets the root of a post on a sphere of radius 20 whose seam is turned by theSeamAngle.
void filletPostOnSphere(const NCollection_Array1<gp_Pnt>& theSection,
                        const double                      theSeamAngle,
                        double&                           theAddedVolume)
{
  const TopoDS_Shape aSphere =
    BRepPrimAPI_MakeSphere(turnedFrame(gp::Origin(), gp::DZ(), gp::DX(), theSeamAngle), 20.0)
      .Shape();
  filletPostRoot(aSphere, theSection, 35.0, 2.0, theAddedVolume);
}
} // namespace

// The seam of the sphere passes through a corner of the post and bisects it.
TEST(BRepFilletAPI_MakeFilletTest, Build_PostCornerOnSphereSeam_SameVolumeAsSeamAway)
{
  const NCollection_Array1<gp_Pnt> aSection = squareSection(gp::Origin(), 5.0 * std::sqrt(2.0));
  double                           aVolume = 0.0, aRefVolume = 0.0;
  filletPostOnSphere(aSection, 0.0, aVolume);
  filletPostOnSphere(aSection, 45.0 * THE_DEGREE, aRefVolume);
  EXPECT_GT(aRefVolume, 17.0);
  EXPECT_NEAR(aVolume, aRefVolume, 0.02);
}

// The seam passes through a corner of the post, one fillet crosses it before the corner.
TEST(BRepFilletAPI_MakeFilletTest, Build_PostCornerOnSphereSeamOffBisector_SameVolumeAsSeamAway)
{
  const gp_Pnt aCorner(7.0, 0.0, 0.0);
  const gp_Vec aSide1(9.0 * std::cos(150.0 * THE_DEGREE), 9.0 * std::sin(150.0 * THE_DEGREE), 0.0);
  const gp_Vec aSide2(11.0 * std::cos(240.0 * THE_DEGREE),
                      11.0 * std::sin(240.0 * THE_DEGREE),
                      0.0);
  NCollection_Array1<gp_Pnt> aSection(1, 4);
  aSection(1) = aCorner;
  aSection(2) = aCorner.Translated(aSide1);
  aSection(3) = aCorner.Translated(aSide1 + aSide2);
  aSection(4) = aCorner.Translated(aSide2);

  double aVolume = 0.0, aRefVolume = 0.0;
  filletPostOnSphere(aSection, 0.0, aVolume);
  filletPostOnSphere(aSection, -13.0 * THE_DEGREE, aRefVolume);
  EXPECT_GT(aRefVolume, 17.0);
  EXPECT_NEAR(aVolume, aRefVolume, 0.02);
}

// The seam cuts a side of the post near a corner, between the end of the edge and the mitre.
TEST(BRepFilletAPI_MakeFilletTest, Build_SphereSeamNearPostCorner_SameVolumeAsSeamAway)
{
  const NCollection_Array1<gp_Pnt> aSection = squareSection(gp::Origin(), 5.0 * std::sqrt(2.0));
  double                           aVolume = 0.0, aRefVolume = 0.0;
  filletPostOnSphere(aSection, 2.0 * THE_DEGREE, aVolume);
  filletPostOnSphere(aSection, 45.0 * THE_DEGREE, aRefVolume);
  EXPECT_GT(aRefVolume, 17.0);
  EXPECT_NEAR(aVolume, aRefVolume, 0.02);
}

// Two corners of the post are on the seam of a cylinder.
TEST(BRepFilletAPI_MakeFilletTest, Build_PostCornersOnCylinderSeam_SameVolumeAsSeamAway)
{
  const NCollection_Array1<gp_Pnt> aSection    = squareSection(gp::Origin(), 6.0);
  double                           aVolumes[2] = {0.0, 0.0};
  for (int i = 0; i < 2; ++i)
  {
    const gp_Ax2 aFrame =
      turnedFrame(gp_Pnt(0.0, -30.0, 0.0), gp::DY(), gp::DZ(), i * 45.0 * THE_DEGREE);
    filletPostRoot(BRepPrimAPI_MakeCylinder(aFrame, 20.0, 60.0).Shape(),
                   aSection,
                   35.0,
                   2.0,
                   aVolumes[i]);
  }
  EXPECT_GT(aVolumes[1], 23.0);
  EXPECT_NEAR(aVolumes[0], aVolumes[1], 0.02);
}

// Two corners of the post are on the seam of a torus.
TEST(BRepFilletAPI_MakeFilletTest, Build_PostCornersOnTorusSeam_SameVolumeAsSeamAway)
{
  const NCollection_Array1<gp_Pnt> aSection    = squareSection(gp_Pnt(30.0, 0.0, 0.0), 4.0);
  double                           aVolumes[2] = {0.0, 0.0};
  for (int i = 0; i < 2; ++i)
  {
    const gp_Ax2 aFrame = turnedFrame(gp::Origin(), gp::DZ(), gp::DX(), i * 45.0 * THE_DEGREE);
    filletPostRoot(BRepPrimAPI_MakeTorus(aFrame, 30.0, 10.0).Shape(),
                   aSection,
                   25.0,
                   1.5,
                   aVolumes[i]);
  }
  EXPECT_GT(aVolumes[1], 8.0);
  EXPECT_NEAR(aVolumes[0], aVolumes[1], 0.02);
}
