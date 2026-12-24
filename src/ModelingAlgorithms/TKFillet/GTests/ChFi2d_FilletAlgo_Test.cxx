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
#include <BRep_Tool.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <ChFi2d_FilletAlgo.hxx>
#include <GProp_GProps.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Lin.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <TopExp.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
//=================================================================================================

double edgeLength(const TopoDS_Edge& theEdge)
{
  GProp_GProps aProps;
  BRepGProp::LinearProperties(theEdge, aProps);
  return aProps.Mass();
}
} // namespace

//=================================================================================================

TEST(ChFi2d_FilletAlgoTest, Perform_DisconnectedCircleAndLine_UsesProjectionDistance)
{
  // Unit circle arc [0, 5] and a line y = -2. The edges do not touch, so the iterative
  // algorithm is used. The fillet of radius 1.5 is tangent to the circle from outside:
  //
  //   center (-sqrt(6), -0.5), arc angle acos(-0.2)
  //
  // The internal-tangency candidate crosses the circle along its radius and is not valid.
  const gp_Pln      aPlane(gp::Origin(), gp::DZ());
  const TopoDS_Edge anEdge1 =
    BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp::Origin(), gp::DZ()), 1.0), 0.0, 5.0);
  const TopoDS_Edge anEdge2 =
    BRepBuilderAPI_MakeEdge(gp_Lin(gp_Pnt(0.0, -2.0, 0.0), gp::DX()), -5.0, 5.0);

  ChFi2d_FilletAlgo anAlgo(anEdge1, anEdge2, aPlane);
  ASSERT_TRUE(anAlgo.Perform(1.5));

  // Reference point: the end of edge 1 that is closest to edge 2.
  const gp_Pnt aRefPoint(1.0, 0.0, 0.0);
  ASSERT_GT(anAlgo.NbResults(aRefPoint), 0);

  TopoDS_Edge       aTrimmed1;
  TopoDS_Edge       aTrimmed2;
  const TopoDS_Edge aFillet = anAlgo.Result(aRefPoint, aTrimmed1, aTrimmed2);
  ASSERT_FALSE(aFillet.IsNull());
  ASSERT_FALSE(aTrimmed1.IsNull());
  ASSERT_FALSE(aTrimmed2.IsNull());

  EXPECT_NEAR(edgeLength(aFillet), 1.5 * std::acos(-0.2), 1e-6);
  EXPECT_NEAR(edgeLength(aTrimmed1), std::acos(-1.0) + std::asin(0.2), 1e-6);

  // The trimmed line ends at the tangency point (-sqrt(6), -2), which is also the end of the arc.
  // The algorithm does not choose which side of the line is kept.
  TopoDS_Vertex aVFirst;
  TopoDS_Vertex aVLast;
  TopExp::Vertices(aTrimmed2, aVFirst, aVLast);
  const gp_Pnt aTangency(-std::sqrt(6.0), -2.0, 0.0);
  const double aDistFirst = BRep_Tool::Pnt(aVFirst).Distance(aTangency);
  const double aDistLast  = BRep_Tool::Pnt(aVLast).Distance(aTangency);
  EXPECT_NEAR(std::min(aDistFirst, aDistLast), 0.0, 1e-6);
  EXPECT_TRUE(BRepCheck_Analyzer(aTrimmed1).IsValid());
  EXPECT_TRUE(BRepCheck_Analyzer(aTrimmed2).IsValid());
}
