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

#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <GProp_GProps.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <cmath>

namespace
{
constexpr double THE_RADIUS       = 3.0;
constexpr double THE_CROSS_LENGTH = 42.0;

// The drill ends in a flat face centred on M = (96, 0, 0) and the cross drill
// of equal radius has its axis through M, so its lateral face touches the
// drill's end circle at the seam vertex. Point symmetry through M puts exactly
// half of the equal-radius bicylinder inside the drill: 8 r^3 / (3 sin theta).
struct CrossedDrills
{
  TopoDS_Shape Drill;
  TopoDS_Shape Cross;
  double       DrillVolume;
  double       CrossVolume;
  double       Common;
};

CrossedDrills makeCrossedDrills(const gp_Pnt& theCrossOrigin, const gp_Dir& theCrossAxis)
{
  const gp_Dir aDrillAxis(-0.63240063852734207, 0.27383750916708915, -0.72462573164591293);
  const gp_Dir aDrillX(-0.75342465753424670, -2.7626190331806641e-17, 0.65753424657534232);
  const double aDrillLength = 75.901251636583694;

  CrossedDrills aDrills;
  aDrills.Drill = BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(96.0, 0.0, 0.0), aDrillAxis, aDrillX),
                                           THE_RADIUS,
                                           aDrillLength)
                    .Shape();
  aDrills.Cross =
    BRepPrimAPI_MakeCylinder(gp_Ax2(theCrossOrigin, theCrossAxis, gp_Dir(0.0, 0.0, 1.0)),
                             THE_RADIUS,
                             THE_CROSS_LENGTH)
      .Shape();

  const double aSin   = std::sqrt(1.0 - std::pow(aDrillAxis.Dot(theCrossAxis), 2));
  aDrills.DrillVolume = M_PI * THE_RADIUS * THE_RADIUS * aDrillLength;
  aDrills.CrossVolume = M_PI * THE_RADIUS * THE_RADIUS * THE_CROSS_LENGTH;
  aDrills.Common      = 8.0 * std::pow(THE_RADIUS, 3) / (3.0 * aSin);
  return aDrills;
}

double volumeOf(const TopoDS_Shape& theShape)
{
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(theShape, aProps);
  return aProps.Mass();
}

void checkBooleans(const CrossedDrills& theDrills)
{
  BRepAlgoAPI_Cut aCut(theDrills.Drill, theDrills.Cross);
  ASSERT_TRUE(aCut.IsDone());
  BRepAlgoAPI_Common aCommon(theDrills.Drill, theDrills.Cross);
  ASSERT_TRUE(aCommon.IsDone());
  BRepAlgoAPI_Fuse aFuse(theDrills.Drill, theDrills.Cross);
  ASSERT_TRUE(aFuse.IsDone());

  const double aCutExpected  = theDrills.DrillVolume - theDrills.Common;
  const double aFuseExpected = theDrills.DrillVolume + theDrills.CrossVolume - theDrills.Common;
  EXPECT_NEAR(volumeOf(aCut.Shape()), aCutExpected, 1.0e-9 * aCutExpected);
  EXPECT_NEAR(volumeOf(aCommon.Shape()), theDrills.Common, 1.0e-9 * theDrills.Common);
  EXPECT_NEAR(volumeOf(aFuse.Shape()), aFuseExpected, 1.0e-9 * aFuseExpected);
}
} // namespace

// IntTools bounds one section arc about 1e-6 short of the tangent seam vertex
// that already bounds the other arcs; the section must still close on it.
TEST(BOPAlgo_TangentVertexSectionTest, EqualCrossDrillThroughEndCircle)
{
  checkBooleans(makeCrossedDrills(gp_Pnt(96.0, 21.0, 0.0), gp_Dir(0.0, -1.0, 0.0)));
}

TEST(BOPAlgo_TangentVertexSectionTest, EqualCrossDrillThroughEndCircleReversed)
{
  checkBooleans(makeCrossedDrills(gp_Pnt(96.0, -21.0, 0.0), gp_Dir(0.0, 1.0, 0.0)));
}
