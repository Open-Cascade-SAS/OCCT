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
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRep_Tool.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepFill_ThruSectionErrorStatus.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Precision.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Wire.hxx>
#include <gp.hxx>
#include <gp_Circ.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

#include <array>

TEST(BRepOffsetAPI_ThruSectionsTest, UnboundedSectionReturnsFailure)
{
  const TopoDS_Wire aFirst =
    BRepBuilderAPI_MakeWire(
      BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0)).Edge())
      .Wire();
  const gp_Lin      aLine(gp_Pnt(0.0, 0.0, 10.0), gp::DX());
  const TopoDS_Edge aFullLine = BRepBuilderAPI_MakeEdge(aLine).Edge();
  const TopoDS_Edge aHalfLine = BRepBuilderAPI_MakeEdge(aLine, 0.0, Precision::Infinite()).Edge();
  for (const TopoDS_Edge& anEdge : std::array<TopoDS_Edge, 2>{aFullLine, aHalfLine})
  {
    const TopoDS_Wire anUnbounded = BRepBuilderAPI_MakeWire(anEdge).Wire();
    for (const bool toCheckCompatibility : std::array<bool, 2>{false, true})
    {
      SCOPED_TRACE(toCheckCompatibility);
      BRepOffsetAPI_ThruSections aLoft;
      aLoft.CheckCompatibility(toCheckCompatibility);
      aLoft.AddWire(aFirst);
      aLoft.AddWire(anUnbounded);
      aLoft.Build();

      EXPECT_FALSE(aLoft.IsDone());
      EXPECT_EQ(aLoft.GetStatus(), BRepFill_ThruSectionErrorStatus_ProfilesInconsistent);
    }
  }
}

TEST(BRepOffsetAPI_ThruSectionsTest, BoundedOpenSectionsBuildFace)
{
  const TopoDS_Edge aFirstEdge =
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0)).Edge();
  const TopoDS_Edge aLastEdge =
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 10.0), gp_Pnt(10.0, 0.0, 10.0)).Edge();
  const TopoDS_Wire aFirst = BRepBuilderAPI_MakeWire(aFirstEdge).Wire();
  const TopoDS_Wire aLast  = BRepBuilderAPI_MakeWire(aLastEdge).Wire();
  for (const bool toCheckCompatibility : std::array<bool, 2>{false, true})
  {
    SCOPED_TRACE(toCheckCompatibility);
    BRepOffsetAPI_ThruSections aLoft;
    aLoft.CheckCompatibility(toCheckCompatibility);
    aLoft.AddWire(aFirst);
    aLoft.AddWire(aLast);
    aLoft.Build();

    ASSERT_TRUE(aLoft.IsDone());
    ASSERT_FALSE(aLoft.Shape().IsNull());
    EXPECT_TRUE(BRepCheck_Analyzer(aLoft.Shape()).IsValid());
    TopExp_Explorer anExp(aLoft.Shape(), TopAbs_FACE);
    ASSERT_TRUE(anExp.More());
    anExp.Next();
    EXPECT_FALSE(anExp.More());
  }
}

TEST(BRepOffsetAPI_ThruSectionsTest, SmoothedLoftToVertex_LowMaxDegree_BuildsSolid)
{
  const auto aCircle = [](const double theZ, const double theR) {
    const gp_Circ aCirc(gp_Ax2(gp_Pnt(0, 0, theZ), gp::DZ()), theR);
    return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(aCirc).Edge()).Wire();
  };
  for (const GeomAbs_Shape aContinuity : {GeomAbs_C1, GeomAbs_C2})
  {
    for (int aMaxDegree = 4; aMaxDegree <= 6; ++aMaxDegree)
    {
      SCOPED_TRACE(aContinuity);
      SCOPED_TRACE(aMaxDegree);
      BRepOffsetAPI_ThruSections aLoft(true, false, 1.0e-6);
      aLoft.CheckCompatibility(true);
      aLoft.SetSmoothing(true);
      aLoft.SetContinuity(aContinuity);
      aLoft.SetParType(Approx_Centripetal);
      aLoft.SetMaxDegree(aMaxDegree);
      aLoft.AddWire(aCircle(0.0, 10.0));
      aLoft.AddWire(aCircle(12.0, 6.0));
      aLoft.AddVertex(BRepBuilderAPI_MakeVertex(gp_Pnt(0, 0, 22)).Vertex());
      aLoft.Build();
      ASSERT_TRUE(aLoft.IsDone());
      EXPECT_TRUE(BRepCheck_Analyzer(aLoft.Shape()).IsValid());

      for (TopExp_Explorer anExp(aLoft.Shape(), TopAbs_FACE); anExp.More(); anExp.Next())
      {
        const occ::handle<Geom_BSplineSurface> aSurface = occ::down_cast<Geom_BSplineSurface>(
          BRep_Tool::Surface(TopoDS::Face(anExp.Current())));
        if (!aSurface.IsNull())
        {
          EXPECT_LE(aSurface->VDegree(), aMaxDegree);
        }
      }
    }
  }
}
