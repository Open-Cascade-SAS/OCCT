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

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom2d_Line.hxx>
#include <TopOpeBRepDS_Curve.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Cylinder.hxx>
#include <BRep_Tool.hxx>
#include <Geom_Circle.hxx>
#include <Precision.hxx>
#include <TopOpeBRepDS_BuildTool.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopExp_Explorer.hxx>

TEST(TopOpeBRepDS_BuildToolTest, CopyReversedPeriodicEdgePreservesRange)
{
  const occ::handle<Geom_Circle> aCircle = new Geom_Circle(gp_Ax2(), 1.0);
  TopoDS_Edge                    aSource = BRepBuilderAPI_MakeEdge(aCircle);
  aSource.Reverse();

  TopOpeBRepDS_BuildTool aBuildTool;
  TopoDS_Shape           aCopy;
  aBuildTool.CopyEdge(aSource, aCopy);
  for (TopExp_Explorer aVertexIt(aSource, TopAbs_VERTEX); aVertexIt.More(); aVertexIt.Next())
  {
    aBuildTool.AddEdgeVertex(aSource, aCopy, aVertexIt.Current());
  }

  double aFirst, aLast;
  BRep_Tool::Range(TopoDS::Edge(aCopy), aFirst, aLast);
  EXPECT_NEAR(aFirst, aCircle->FirstParameter(), Precision::PConfusion());
  EXPECT_NEAR(aLast, aCircle->LastParameter(), Precision::PConfusion());
}

TEST(TopOpeBRepDS_BuildToolTest, SplitCirclePreservesSharedPCurve)
{
  const gp_Ax2                   aFrame(gp::Origin(), gp::DZ());
  const occ::handle<Geom_Circle> aCircle = new Geom_Circle(aFrame, 14.);
  TopOpeBRepDS_Curve             aCurve(aCircle, Precision::Confusion());
  aCurve.SetRange(0., 1.5);
  TopoDS_Shape aFace =
    BRepBuilderAPI_MakeFace(gp_Cylinder(gp_Ax3(aFrame), 14.), 0., 1.5, 0., 1.).Face();
  const occ::handle<Geom2d_Line> aLine = new Geom2d_Line(gp_Pnt2d(0., 0.), gp::DX2d());
  TopOpeBRepDS_BuildTool         aTool;
  TopoDS_Shape                   aLeft  = BRepBuilderAPI_MakeEdge(aCircle, 0., 0.3).Edge();
  TopoDS_Shape                   aRight = BRepBuilderAPI_MakeEdge(aCircle, 0.6, 1.5).Edge();
  aTool.PCurve(aFace, aLeft, aCurve, aLine);
  aTool.PCurve(aFace, aRight, aCurve, aLine);
  for (const TopoDS_Shape& aPiece : {aLeft, aRight})
  {
    double                          f, l;
    const occ::handle<Geom2d_Curve> aPC =
      BRep_Tool::CurveOnSurface(TopoDS::Edge(aPiece), TopoDS::Face(aFace), f, l);
    ASSERT_FALSE(aPC.IsNull());
    EXPECT_NEAR(aPC->Value(f).X(), f, Precision::PConfusion());
    EXPECT_NEAR(aPC->Value(l).X(), l, Precision::PConfusion());
  }
}
