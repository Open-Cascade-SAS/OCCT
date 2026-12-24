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
#include <BRep_Tool.hxx>
#include <BRepLib_FindSurface.hxx>
#include <BRepLib_MakeEdge.hxx>
#include <BRepLib_MakeEdge2d.hxx>
#include <BRepLib_MakeVertex.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom_Plane.hxx>
#include <Geom_Surface.hxx>
#include <gp.hxx>
#include <gp_Ax3.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <Precision.hxx>
#include <TopExp.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>

#include <gtest/gtest.h>

namespace
{
occ::handle<Geom_Surface> surfaceOfEdge(const TopoDS_Edge& theEdge)
{
  occ::handle<Geom2d_Curve> aPCurve;
  occ::handle<Geom_Surface> aSurface;
  TopLoc_Location           aLocation;
  double                    aFirst = 0.;
  double                    aLast  = 0.;
  BRep_Tool::CurveOnSurface(theEdge, aPCurve, aSurface, aLocation, aFirst, aLast, 1);
  return aSurface;
}
} // namespace

TEST(BRepLibTest, MakeVertex_Default_ToleranceIsConfusion)
{
  BRepLib_MakeVertex aMakeVertex(gp_Pnt(1., 2., 3.));
  ASSERT_TRUE(aMakeVertex.IsDone());
  EXPECT_EQ(BRep_Tool::Tolerance(aMakeVertex.Vertex()), Precision::Confusion());
}

TEST(BRepLibTest, MakeEdge_TwoPoints_OpenEdgeWithConfusionTolerance)
{
  const double     aDist = 10. * Precision::Confusion();
  BRepLib_MakeEdge aMakeEdge(gp_Pnt(0., 0., 0.), gp_Pnt(aDist, 0., 0.));
  ASSERT_TRUE(aMakeEdge.IsDone());

  TopoDS_Vertex aFirst;
  TopoDS_Vertex aLast;
  TopExp::Vertices(aMakeEdge.Edge(), aFirst, aLast);
  EXPECT_FALSE(aFirst.IsSame(aLast));
  EXPECT_EQ(BRep_Tool::Tolerance(aMakeEdge.Edge()), Precision::Confusion());
}

TEST(BRepLibTest, MakeEdge2d_Line_LiesOnXOYPlane)
{
  BRepLib_MakeEdge2d aMakeEdge(gp_Pnt2d(0., 0.), gp_Pnt2d(3., 0.));
  ASSERT_TRUE(aMakeEdge.IsDone());

  const occ::handle<Geom_Plane> aPlane =
    occ::down_cast<Geom_Plane>(surfaceOfEdge(aMakeEdge.Edge()));
  ASSERT_FALSE(aPlane.IsNull());
  const gp_Ax3& aPos = aPlane->Position();
  EXPECT_NEAR(aPos.Location().Distance(gp::Origin()), 0., Precision::Confusion());
  EXPECT_TRUE(aPos.Direction().IsEqual(gp::DZ(), Precision::Angular()));
  EXPECT_TRUE(aPos.XDirection().IsEqual(gp::DX(), Precision::Angular()));
}

TEST(BRepLibTest, MakeEdge2d_TwoEdges_ShareSamePlaneObject)
{
  BRepLib_MakeEdge2d aMakeEdge1(gp_Pnt2d(0., 0.), gp_Pnt2d(3., 0.));
  BRepLib_MakeEdge2d aMakeEdge2(gp_Pnt2d(0., 1.), gp_Pnt2d(3., 1.));
  ASSERT_TRUE(aMakeEdge1.IsDone());
  ASSERT_TRUE(aMakeEdge2.IsDone());

  const occ::handle<Geom_Surface> aSurface1 = surfaceOfEdge(aMakeEdge1.Edge());
  const occ::handle<Geom_Surface> aSurface2 = surfaceOfEdge(aMakeEdge2.Edge());
  ASSERT_FALSE(aSurface1.IsNull());
  EXPECT_EQ(aSurface1, aSurface2);

  double                          aFirst   = 0.;
  double                          aLast    = 0.;
  bool                            isStored = false;
  const occ::handle<Geom2d_Curve> aPCurve  = BRep_Tool::CurveOnSurface(aMakeEdge1.Edge(),
                                                                      aSurface2,
                                                                      TopLoc_Location(),
                                                                      aFirst,
                                                                      aLast,
                                                                      &isStored);
  ASSERT_FALSE(aPCurve.IsNull());
  EXPECT_TRUE(isStored);
  EXPECT_NEAR(aLast - aFirst, 3., Precision::Confusion());
}

TEST(BRepLibTest, FindSurface_EdgesFromMakeEdge2d_FindsSharedPlane)
{
  BRepLib_MakeEdge2d aMakeEdge1(gp_Pnt2d(0., 0.), gp_Pnt2d(1., 0.));
  BRepLib_MakeEdge2d aMakeEdge2(gp_Pnt2d(1., 0.), gp_Pnt2d(1., 1.));
  ASSERT_TRUE(aMakeEdge1.IsDone());
  ASSERT_TRUE(aMakeEdge2.IsDone());

  BRep_Builder    aBuilder;
  TopoDS_Compound aCompound;
  aBuilder.MakeCompound(aCompound);
  aBuilder.Add(aCompound, aMakeEdge1.Edge());
  aBuilder.Add(aCompound, aMakeEdge2.Edge());

  BRepLib_FindSurface aFinder(aCompound, -1., true, false);
  ASSERT_TRUE(aFinder.Found());
  EXPECT_TRUE(aFinder.Existed());
  EXPECT_EQ(aFinder.Surface(), surfaceOfEdge(aMakeEdge1.Edge()));
}
