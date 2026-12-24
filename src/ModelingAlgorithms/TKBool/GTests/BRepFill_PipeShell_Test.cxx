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
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFill_PipeShell.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Pnt.hxx>
#include <BRepFill_TypeOfContact.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <GeomFill_PipeError.hxx>
#include <NCollection_HArray1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
TopoDS_Wire MakeSquareProfile(const gp_Pnt& theCenter, const double theHalfSide)
{
  BRepBuilderAPI_MakePolygon aPolygon;
  aPolygon.Add(gp_Pnt(theCenter.X() - theHalfSide, theCenter.Y() - theHalfSide, theCenter.Z()));
  aPolygon.Add(gp_Pnt(theCenter.X() + theHalfSide, theCenter.Y() - theHalfSide, theCenter.Z()));
  aPolygon.Add(gp_Pnt(theCenter.X() + theHalfSide, theCenter.Y() + theHalfSide, theCenter.Z()));
  aPolygon.Add(gp_Pnt(theCenter.X() - theHalfSide, theCenter.Y() + theHalfSide, theCenter.Z()));
  aPolygon.Close();
  return aPolygon.Wire();
}
} // namespace

TEST(BRepFill_PipeShellTest, MakeSolid_StraightSpineClosedProfile_ProducesClosedSolid)
{
  const TopoDS_Edge aSpineEdge =
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(0.0, 0.0, 10.0)).Edge();
  const TopoDS_Wire aSpine = BRepBuilderAPI_MakeWire(aSpineEdge).Wire();

  const TopoDS_Wire aProfile = MakeSquareProfile(gp_Pnt(0.0, 0.0, 0.0), 1.0);

  BRepFill_PipeShell aPipe(aSpine);
  aPipe.Add(aProfile);
  ASSERT_TRUE(aPipe.IsReady());
  ASSERT_TRUE(aPipe.Build());
  ASSERT_TRUE(aPipe.MakeSolid());

  const TopoDS_Shape& aResult = aPipe.Shape();
  EXPECT_FALSE(aResult.IsNull());
  EXPECT_TRUE(aResult.Closed());

  BRepCheck_Analyzer anAnalyzer(aResult);
  EXPECT_TRUE(anAnalyzer.IsValid());
}

TEST(BRepFill_PipeShellTest, MakeSolid_PolylineSpineClosedProfile_ProducesClosedSolid)
{
  BRepBuilderAPI_MakePolygon aSpinePolygon;
  aSpinePolygon.Add(gp_Pnt(0.0, 0.0, 0.0));
  aSpinePolygon.Add(gp_Pnt(0.0, 0.0, 5.0));
  aSpinePolygon.Add(gp_Pnt(0.0, 5.0, 10.0));
  const TopoDS_Wire aSpine = aSpinePolygon.Wire();

  const TopoDS_Wire aProfile = MakeSquareProfile(gp_Pnt(0.0, 0.0, 0.0), 0.5);

  BRepFill_PipeShell aPipe(aSpine);
  aPipe.SetTransition(BRepFill_Right);
  aPipe.Add(aProfile);
  ASSERT_TRUE(aPipe.IsReady());
  ASSERT_TRUE(aPipe.Build());
  ASSERT_TRUE(aPipe.MakeSolid());

  const TopoDS_Shape& aResult = aPipe.Shape();
  EXPECT_FALSE(aResult.IsNull());
  EXPECT_TRUE(aResult.Closed());
}

//==================================================================================================

TEST(BRepFill_PipeShellTest, Build_ContactJumpsBetweenSpineEdges_ReportsFailureOrError)
{
  // Spine: line and tangent arc.
  constexpr double aLength = 10.0;
  constexpr double aRadius = 10.0;
  constexpr double anAngle = 1.0;
  const gp_Circ    aCircle(
    gp_Ax2(gp_Pnt(aLength, aRadius, 0.0), gp_Dir(0.0, 0.0, 1.0), gp_Dir(0.0, -1.0, 0.0)),
    aRadius);
  const TopoDS_Edge aLine =
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(aLength, 0.0, 0.0)).Edge();
  const TopoDS_Edge anArc  = BRepBuilderAPI_MakeEdge(aCircle, 0.0, anAngle).Edge();
  const TopoDS_Wire aSpine = BRepBuilderAPI_MakeWire(aLine, anArc).Wire();

  // Guide inside section, at constant distance from spine.
  constexpr double                               aDistance = 0.6;
  const double                                   aY        = aDistance * std::cos(2.0);
  const double                                   aZ        = aDistance * std::sin(2.0);
  constexpr int                                  aNbPoints = 25;
  const occ::handle<NCollection_HArray1<gp_Pnt>> aPoints =
    new NCollection_HArray1<gp_Pnt>(1, aNbPoints);
  for (int i = 1; i <= aNbPoints; i++)
  {
    const double aS = (aLength + aRadius * anAngle) * (i - 1) / (aNbPoints - 1);
    const double aW = (aS - aLength) / aRadius;
    aPoints->SetValue(i,
                      aW <= 0.0 ? gp_Pnt(aS, aY, aZ)
                                : gp_Pnt(aLength + (aRadius - aY) * std::sin(aW),
                                         aRadius - (aRadius - aY) * std::cos(aW),
                                         aZ));
  }
  GeomAPI_Interpolate anInterpolation(aPoints, false, 1.0e-9);
  anInterpolation.Perform();
  ASSERT_TRUE(anInterpolation.IsDone());
  const TopoDS_Edge aGuideEdge = BRepBuilderAPI_MakeEdge(anInterpolation.Curve()).Edge();
  const TopoDS_Wire aGuide     = BRepBuilderAPI_MakeWire(aGuideEdge).Wire();

  constexpr double           aHalfSide = 0.6;
  BRepBuilderAPI_MakePolygon aSection;
  aSection.Add(gp_Pnt(0.0, aHalfSide, aHalfSide));
  aSection.Add(gp_Pnt(0.0, -aHalfSide, aHalfSide));
  aSection.Add(gp_Pnt(0.0, -aHalfSide, -aHalfSide));
  aSection.Add(gp_Pnt(0.0, aHalfSide, -aHalfSide));
  aSection.Close();

  BRepFill_PipeShell aPipe(aSpine);
  aPipe.Set(aGuide, true, BRepFill_ContactOnBorder);
  aPipe.Add(aSection.Wire());
  bool isBuilt = true;
  ASSERT_NO_THROW(isBuilt = aPipe.Build());
  // Size of approximation error at the jump depends on rounding.
  if (isBuilt)
  {
    EXPECT_GT(aPipe.ErrorOnSurface(), 0.1 * aHalfSide);
  }
  else
  {
    EXPECT_EQ(aPipe.GetStatus(), GeomFill_PipeNotOk);
    EXPECT_EQ(aPipe.ErrorOnSurface(), 0.0);
  }
}
