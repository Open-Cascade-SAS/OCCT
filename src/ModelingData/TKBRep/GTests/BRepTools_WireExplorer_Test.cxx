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

#include <BRepTools_WireExplorer.hxx>
#include <BRepTools.hxx>
#include <BRep_Builder.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Line.hxx>
#include <Geom_Plane.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_LinearVector.hxx>
#include <TopExp.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <gp.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
// Number of edge occurrences in the wire.
size_t nbWireEdges(const TopoDS_Wire& theWire)
{
  size_t aCount = 0;
  for (TopoDS_Iterator anIt(theWire); anIt.More(); anIt.Next())
  {
    ++aCount;
  }
  return aCount;
}

// Returns the outer edges in traversal order and checks connectivity and coverage.
NCollection_LinearVector<TopoDS_Edge> exploreConnected(BRepTools_WireExplorer& theExplorer,
                                                       const TopoDS_Face&      theFace)
{
  const TopoDS_Wire                     aWire    = BRepTools::OuterWire(theFace);
  const size_t                          aNbEdges = nbWireEdges(aWire);
  NCollection_LinearVector<TopoDS_Edge> anEdges;
  anEdges.Reserve(aNbEdges);
  for (; theExplorer.More(); theExplorer.Next())
  {
    anEdges.Append(theExplorer.Current());
  }
  EXPECT_EQ(anEdges.Size(), aNbEdges);
  for (size_t i = 0; i + 1 < anEdges.Size(); ++i)
  {
    EXPECT_TRUE(TopExp::LastVertex(anEdges.Value(i), true)
                  .IsSame(TopExp::FirstVertex(anEdges.Value(i + 1), true)))
      << "edge " << i;
  }
  return anEdges;
}

// Tolerance of the vertices and edges of the built wires.
constexpr double THE_BUILD_TOL = 1.0e-7;

// Vertex on the XOY plane at the UV point theUV.
TopoDS_Vertex makeVertex(const gp_Pnt2d& theUV)
{
  BRep_Builder  aBuilder;
  TopoDS_Vertex aVertex;
  aBuilder.MakeVertex(aVertex, gp_Pnt(theUV.X(), theUV.Y(), 0.0), THE_BUILD_TOL);
  return aVertex;
}

// Edge with only a pcurve on theFace over [theFirst, theLast], from theStart to theEnd.
TopoDS_Edge makeEdge(const TopoDS_Face&               theFace,
                     const occ::handle<Geom2d_Curve>& thePCurve,
                     const double                     theFirst,
                     const double                     theLast,
                     const TopoDS_Vertex&             theStart,
                     const TopoDS_Vertex&             theEnd)
{
  BRep_Builder aBuilder;
  TopoDS_Edge  anEdge;
  aBuilder.MakeEdge(anEdge);
  aBuilder.UpdateEdge(anEdge, thePCurve, theFace, THE_BUILD_TOL);
  aBuilder.Range(anEdge, theFace, theFirst, theLast);
  aBuilder.Add(anEdge, theStart.Oriented(TopAbs_FORWARD));
  aBuilder.Add(anEdge, theEnd.Oriented(TopAbs_REVERSED));
  return anEdge;
}

// Straight edge on theFace from theStart (at theP1) to theEnd (at theP2).
TopoDS_Edge makeLineEdge(const TopoDS_Face&   theFace,
                         const gp_Pnt2d&      theP1,
                         const gp_Pnt2d&      theP2,
                         const TopoDS_Vertex& theStart,
                         const TopoDS_Vertex& theEnd)
{
  occ::handle<Geom2d_Line> aLine = new Geom2d_Line(theP1, gp_Dir2d(gp_Vec2d(theP1, theP2)));
  return makeEdge(theFace, aLine, 0.0, theP1.Distance(theP2), theStart, theEnd);
}

// Degree-1 B-spline pcurve from theP1 to theP2 with knots theFirst and theLast.
occ::handle<Geom2d_BSplineCurve> makeSegment(const gp_Pnt2d& theP1,
                                             const gp_Pnt2d& theP2,
                                             const double    theFirst,
                                             const double    theLast)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles.ChangeAt(0) = theP1;
  aPoles.ChangeAt(1) = theP2;
  NCollection_Array1<double> aKnots(1, 2);
  aKnots.ChangeAt(0) = theFirst;
  aKnots.ChangeAt(1) = theLast;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(2);
  return new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1);
}

// Planar face and its wire edges in the expected exploration order.
struct BranchingFace
{
  TopoDS_Face                           Face;  //!< face with the branching wire
  NCollection_LinearVector<TopoDS_Edge> Edges; //!< wire edges in the expected order
};

// Planar face with a wire e0..e6 that leaves vertex Vb (UV (1, 0)) twice:
//
//   Va --e0--> Vb --e1--> Vc --e2--> Vd --e3--> Vb --e4--> Ve --e5--> Vf --e6--> Va
//
// At Vb, e1 makes a smaller angle than e4 with the direction back along e0.
// Reversing the storage direction of e0 or e1 must preserve the order e0..e6.
BranchingFace makeBranchingFace(const occ::handle<Geom2d_Curve>& thePCurve0,
                                const double                     theFirst0,
                                const double                     theLast0,
                                const bool                       theIsReversed0,
                                const double                     theK1,
                                const double                     theK2,
                                const bool                       theIsReversed1)
{
  BRep_Builder  aBuilder;
  BranchingFace aResult;
  aBuilder.MakeFace(aResult.Face, new Geom_Plane(gp::XOY()), THE_BUILD_TOL);

  const gp_Pnt2d aUVa = thePCurve0->EvalD0(theIsReversed0 ? theLast0 : theFirst0);
  const gp_Pnt2d aUVb(1.0, 0.0), aUVc(0.0, -0.1), aUVd(0.0, -1.0), aUVe(2.0, 1.0), aUVf(0.5, 1.0);
  const TopoDS_Vertex aVa = makeVertex(aUVa), aVb = makeVertex(aUVb), aVc = makeVertex(aUVc),
                      aVd = makeVertex(aUVd), aVe = makeVertex(aUVe), aVf = makeVertex(aUVf);

  const TopoDS_Face& aFace = aResult.Face;
  if (theIsReversed0)
  {
    TopoDS_Edge anEdge = makeEdge(aFace, thePCurve0, theFirst0, theLast0, aVb, aVa);
    anEdge.Reverse();
    aResult.Edges.Append(anEdge);
  }
  else
  {
    aResult.Edges.Append(makeEdge(aFace, thePCurve0, theFirst0, theLast0, aVa, aVb));
  }
  if (theIsReversed1)
  {
    TopoDS_Edge anEdge =
      makeEdge(aFace, makeSegment(aUVc, aUVb, theK1, theK2), theK1, theK2, aVc, aVb);
    anEdge.Reverse();
    aResult.Edges.Append(anEdge);
  }
  else
  {
    aResult.Edges.Append(
      makeEdge(aFace, makeSegment(aUVb, aUVc, theK1, theK2), theK1, theK2, aVb, aVc));
  }
  aResult.Edges.Append(makeLineEdge(aFace, aUVc, aUVd, aVc, aVd));
  aResult.Edges.Append(makeLineEdge(aFace, aUVd, aUVb, aVd, aVb));
  aResult.Edges.Append(makeLineEdge(aFace, aUVb, aUVe, aVb, aVe));
  aResult.Edges.Append(makeLineEdge(aFace, aUVe, aUVf, aVe, aVf));
  aResult.Edges.Append(makeLineEdge(aFace, aUVf, aUVa, aVf, aVa));

  TopoDS_Wire aWire;
  aBuilder.MakeWire(aWire);
  for (const TopoDS_Edge& anEdge : aResult.Edges)
  {
    aBuilder.Add(aWire, anEdge);
  }
  aBuilder.Add(aResult.Face, aWire);
  return aResult;
}

// Explore theFace and check that the visited edges equal its expected edges, with orientation.
void checkExploredOrder(const BranchingFace& theFace)
{
  BRepTools_WireExplorer anExplorer(BRepTools::OuterWire(theFace.Face), theFace.Face);
  const NCollection_LinearVector<TopoDS_Edge> anEdges = exploreConnected(anExplorer, theFace.Face);
  ASSERT_EQ(anEdges.Size(), theFace.Edges.Size());
  for (size_t i = 0; i < anEdges.Size(); ++i)
  {
    EXPECT_TRUE(anEdges.Value(i).IsEqual(theFace.Edges.Value(i))) << "edge " << i;
  }
}

} // namespace

// The edge before the branching vertex spans two adjacent doubles, so every sampling step is
// below the parameter resolution. The search for its next point must end at the other end and
// give a valid direction, for both orientations of the edge in the wire.
TEST(BRepTools_WireExplorerTest, Next_AdjacentRepresentableEndpoints_Terminates)
{
  const double aFirst = 1.0;
  const double aLast  = std::nextafter(1.0, 2.0);

  // Forward: P(1) = (1, 0) is Va, P(aLast) = (1 + ulp, 0) is Vb.
  {
    SCOPED_TRACE("forward");
    occ::handle<Geom2d_Line> aLine = new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
    checkExploredOrder(makeBranchingFace(aLine, aFirst, aLast, false, 0.0, 1.0, false));
  }
  // Reversed: P(1) = (1, 0) is Vb, P(aLast) = (1 - ulp, 0) is Va.
  {
    SCOPED_TRACE("reversed");
    occ::handle<Geom2d_Line> aLine = new Geom2d_Line(gp_Pnt2d(2.0, 0.0), gp_Dir2d(-1.0, 0.0));
    checkExploredOrder(makeBranchingFace(aLine, aFirst, aLast, true, 0.0, 1.0, false));
  }
}

// A candidate edge at the branching vertex has knots near 1e12 and a range of 256 ulp, so
// range / 1000 is below half an ulp. Its direction must still be found, for both orientations.
TEST(BRepTools_WireExplorerTest, Next_CandidateBelowParameterResolution_Terminates)
{
  const double             aK1   = 1.0e12;
  const double             aK2   = aK1 + 256.0 * (std::nextafter(aK1, 2.0 * aK1) - aK1);
  occ::handle<Geom2d_Line> aLine = new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
  {
    SCOPED_TRACE("forward candidate");
    checkExploredOrder(makeBranchingFace(aLine, 0.5, 1.0, false, aK1, aK2, false));
  }
  {
    SCOPED_TRACE("reversed candidate");
    checkExploredOrder(makeBranchingFace(aLine, 0.5, 1.0, false, aK1, aK2, true));
  }
}
