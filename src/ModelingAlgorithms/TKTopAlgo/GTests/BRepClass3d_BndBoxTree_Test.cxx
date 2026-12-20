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

// Copyright (c) 2026 OPEN CASCADE SAS
// SPDX-License-Identifier: LGPL-2.1-only WITH OCCT-exception

#include <BRepClass3d_BndBoxTree.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRep_Builder.hxx>
#include <Geom_BSplineCurve.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_IndexedMap.hxx>
#include <OSD_Timer.hxx>
#include <Precision.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <gp_Ax1.hxx>
#include <gp_Trsf.hxx>
#include <TopoDS_Edge.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Dir.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gp.hxx>
#include <gtest/gtest.h>

#include <cstdio>
#include <cmath>

namespace
{
//==================================================================================================

NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> makeVertices(const int theCount)
{
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aMap(theCount);
  BRep_Builder                                                  aBuilder;
  for (int i = 1; i <= theCount; ++i)
  {
    TopoDS_Vertex aVertex;
    aBuilder.MakeVertex(aVertex, gp_Pnt(i, 0, 0), Precision::Confusion());
    aMap.Add(aVertex);
  }
  return aMap;
}
} // namespace

//==================================================================================================

TEST(BRepClass3d_BndBoxTreeTest, EdgeAndVertexResultsPreserveTraversalOrderAndParameters)
{
  constexpr int                                                 aCount = 32;
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aMap(2 * aCount);
  for (int i = 1; i <= aCount; ++i)
  {
    BRepBuilderAPI_MakeEdge anEdge(gp_Pnt(i, -1, 0), gp_Pnt(i, 1, 0));
    ASSERT_TRUE(anEdge.IsDone());
    aMap.Add(anEdge.Edge());
  }
  BRep_Builder aBuilder;
  for (int i = 1; i <= aCount; ++i)
  {
    TopoDS_Vertex aVertex;
    aBuilder.MakeVertex(aVertex, gp_Pnt(i + 0.25, 0, 0), Precision::Confusion());
    aMap.Add(aVertex);
  }
  BRepClass3d_BndBoxTreeSelectorLine aSelector(aMap);
  aSelector.SetCurrentLine(gp_Lin(gp_Pnt(), gp_Dir(1, 0, 0)), aCount + 1);
  for (int i = 1; i <= aMap.Extent(); ++i)
  {
    ASSERT_TRUE(aSelector.Accept(i));
  }
  ASSERT_TRUE(aSelector.IsCorrect());
  ASSERT_EQ(aSelector.EdgeParameters().Size(), size_t(aCount));
  ASSERT_EQ(aSelector.VertexParameters().Size(), size_t(aCount));
  for (size_t i = 0; i < size_t(aCount); ++i)
  {
    const BRepClass3d_BndBoxTreeSelectorLine::EdgeParam& anEdge = aSelector.EdgeParameters()[i];
    EXPECT_TRUE(anEdge.Edge.IsSame(aMap(static_cast<int>(i) + 1)));
    const BRepAdaptor_Curve aCurve(anEdge.Edge);
    EXPECT_NEAR(aCurve.EvalD0(anEdge.Parameter).Distance(gp_Pnt(double(i + 1), 0, 0)),
                0.0,
                Precision::Confusion());
    EXPECT_NEAR(anEdge.LineParameter, double(i + 1), Precision::PConfusion());
    const BRepClass3d_BndBoxTreeSelectorLine::VertParam& aVertex = aSelector.VertexParameters()[i];
    EXPECT_TRUE(aVertex.Vertex.IsSame(aMap(aCount + static_cast<int>(i) + 1)));
    EXPECT_NEAR(aVertex.LineParameter, double(i + 1) + 0.25, Precision::PConfusion());
  }
}

//==================================================================================================

TEST(BRepClass3d_BndBoxTreeTest, ClearResultsReusesStorageAcrossQueries)
{
  const NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aMap = makeVertices(64);
  BRepClass3d_BndBoxTreeSelectorLine                                  aSelector(aMap);
  const gp_Lin aLine(gp_Pnt(), gp_Dir(1, 0, 0));
  aSelector.SetCurrentLine(aLine, 65);
  for (int i = 1; i <= aMap.Extent(); ++i)
  {
    ASSERT_TRUE(aSelector.Accept(i));
  }
  const size_t aCapacity = aSelector.VertexParameters().Capacity();
  aSelector.ClearResults();
  EXPECT_TRUE(aSelector.EdgeParameters().IsEmpty());
  EXPECT_TRUE(aSelector.VertexParameters().IsEmpty());
  EXPECT_EQ(aSelector.VertexParameters().Capacity(), aCapacity);

  aSelector.SetCurrentLine(gp_Lin(gp_Pnt(0, 10, 0), gp_Dir(1, 0, 0)), 65);
  for (int i = 1; i <= aMap.Extent(); ++i)
  {
    EXPECT_FALSE(aSelector.Accept(i));
  }
  EXPECT_TRUE(aSelector.VertexParameters().IsEmpty());
  aSelector.ClearResults();
  aSelector.SetCurrentLine(aLine, 65);
  for (int i = 1; i <= aMap.Extent(); ++i)
  {
    ASSERT_TRUE(aSelector.Accept(i));
  }
  ASSERT_EQ(aSelector.VertexParameters().Size(), 64u);
  EXPECT_EQ(aSelector.VertexParameters().Capacity(), aCapacity);
  EXPECT_NEAR(aSelector.VertexParameters().First().LineParameter, 1.0, Precision::PConfusion());
  EXPECT_NEAR(aSelector.VertexParameters().Last().LineParameter, 64.0, Precision::PConfusion());
}

//==================================================================================================

TEST(BRepClass3d_BndBoxTreeTest, ClearResultsResetsParallelEdgeStatus)
{
  BRepBuilderAPI_MakeEdge anEdge(gp_Pnt(-1, 0, 0), gp_Pnt(1, 0, 0));
  ASSERT_TRUE(anEdge.IsDone());
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aMap;
  const int                                                     anIndex = aMap.Add(anEdge.Edge());
  BRepClass3d_BndBoxTreeSelectorLine                            aSelector(aMap);
  aSelector.SetCurrentLine(gp_Lin(gp_Pnt(), gp_Dir(1, 0, 0)), 2.0);
  EXPECT_FALSE(aSelector.Accept(anIndex));
  EXPECT_FALSE(aSelector.IsCorrect());
  aSelector.ClearResults();
  EXPECT_TRUE(aSelector.IsCorrect());
  aSelector.SetCurrentLine(gp_Lin(gp_Pnt(), gp_Dir(0, 1, 0)), 2.0);
  ASSERT_TRUE(aSelector.Accept(anIndex));
  EXPECT_TRUE(aSelector.IsCorrect());
  ASSERT_EQ(aSelector.EdgeParameters().Size(), 1u);
  EXPECT_NEAR(aSelector.EdgeParameters().First().LineParameter, 0.0, Precision::PConfusion());
}

//==================================================================================================

TEST(BRepClass3d_BndBoxTreeTest, EdgeOutsideLineRangeProducesNoResult)
{
  BRepBuilderAPI_MakeEdge anEdge(gp_Pnt(2, -1, 0), gp_Pnt(2, 1, 0));
  ASSERT_TRUE(anEdge.IsDone());
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aMap;
  const int                                                     anIndex = aMap.Add(anEdge.Edge());
  BRepClass3d_BndBoxTreeSelectorLine                            aSelector(aMap);
  aSelector.SetCurrentLine(gp_Lin(gp_Pnt(), gp_Dir(1, 0, 0)), 1.0);
  EXPECT_FALSE(aSelector.Accept(anIndex));
  EXPECT_TRUE(aSelector.IsCorrect());
  EXPECT_TRUE(aSelector.EdgeParameters().IsEmpty());
}

//==================================================================================================

TEST(BRepClass3d_BndBoxTreeTest, SplineSpansKeepIntersectionsNearKnotsAndPeriodicSeam)
{
  enum class SplineKind
  {
    Clamped,
    Unclamped,
    Periodic
  };
  for (const int aDegree : {2, 3})
  {
    for (const SplineKind aKind :
         {SplineKind::Clamped, SplineKind::Unclamped, SplineKind::Periodic})
    {
      SCOPED_TRACE(aDegree);
      SCOPED_TRACE(static_cast<int>(aKind));
      const bool isPeriodic = aKind == SplineKind::Periodic;
      const int  aPoleCount = aKind == SplineKind::Clamped ? 4 * aDegree + 1 : (isPeriodic ? 8 : 9);
      const int  aKnotCount =
        aKind == SplineKind::Clamped ? 5 : (isPeriodic ? aPoleCount + 1 : aPoleCount + aDegree + 1);
      NCollection_Array1<gp_Pnt> aPoles(1, aPoleCount);
      for (int i = 1; i <= aPoleCount; ++i)
      {
        const double anAngle = 2.0 * M_PI * (i - 1) / aPoleCount;
        aPoles(i) = isPeriodic ? gp_Pnt(2.0 * std::cos(anAngle), 2.0 * std::sin(anAngle), 0.0)
                               : gp_Pnt(0.25 * (i - 1), 0.05 * (i - 1) * (i - 1), 0.0);
      }
      NCollection_Array1<double> aKnots(1, aKnotCount);
      NCollection_Array1<int>    aMults(1, aKnotCount);
      for (int i = 1; i <= aKnotCount; ++i)
      {
        aKnots(i) = i - 1;
        aMults(i) =
          aKind == SplineKind::Clamped ? ((i == 1 || i == aKnotCount) ? aDegree + 1 : aDegree) : 1;
      }
      const occ::handle<Geom_BSplineCurve> aCurve =
        new Geom_BSplineCurve(aPoles, aKnots, aMults, aDegree, isPeriodic);
      for (int aKnot = aCurve->FirstUKnotIndex(); aKnot < aCurve->LastUKnotIndex(); ++aKnot)
      {
        SCOPED_TRACE(aKnot);
        const double            aFirst = aCurve->Knot(aKnot);
        const double            aLast  = aCurve->Knot(aKnot + 1);
        BRepBuilderAPI_MakeEdge anEdge(aCurve, aFirst, aLast);
        ASSERT_TRUE(anEdge.IsDone());
        NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aMap;
        const int                          anIndex = aMap.Add(anEdge.Edge());
        BRepClass3d_BndBoxTreeSelectorLine aSelector(aMap);
        for (const double aFraction : {0.125, 0.5, 0.875})
        {
          SCOPED_TRACE(aFraction);
          const auto [aPoint, aTangent] = aCurve->EvalD1(aFirst + aFraction * (aLast - aFirst));
          ASSERT_GT(aTangent.Magnitude(), gp::Resolution());
          const gp_Dir aNormal(-aTangent.Y(), aTangent.X(), 0.0);
          const gp_Lin aLine(aPoint.Translated(-gp_Vec(aNormal)), aNormal);
          aSelector.ClearResults();
          aSelector.SetCurrentLine(aLine, 2.0);
          ASSERT_TRUE(aSelector.Accept(anIndex));
          ASSERT_TRUE(aSelector.IsCorrect());
          bool hasPoint = false;
          for (const auto& aHit : aSelector.EdgeParameters())
          {
            const gp_Pnt anIntersection = aCurve->EvalD0(aHit.Parameter);
            EXPECT_LE(aLine.Distance(anIntersection), Precision::Confusion());
            hasPoint = hasPoint || anIntersection.Distance(aPoint) <= Precision::Confusion();
          }
          EXPECT_TRUE(hasPoint);
        }
      }
    }
  }
}

//==================================================================================================

TEST(BRepClass3d_BndBoxTreeTest, ScaledLocationKeepsNearMissWithinEdgeTolerance)
{
  // Collinear poles give a flat pole box, so only the enlargement by the edge tolerance
  // keeps a line that passes the curve at a distance below that tolerance.
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2) = gp_Pnt(0.5, 0.0, 0.0);
  aPoles(3) = gp_Pnt(2.5, 0.0, 0.0);
  aPoles(4) = gp_Pnt(4.0, 0.0, 0.0);
  NCollection_Array1<double> aKnots(1, 3);
  NCollection_Array1<int>    aMults(1, 3);
  aKnots(1)                                      = 0.0;
  aKnots(2)                                      = 1.0;
  aKnots(3)                                      = 2.0;
  aMults(1)                                      = 3;
  aMults(2)                                      = 1;
  aMults(3)                                      = 3;
  const occ::handle<Geom_BSplineCurve> aCurve    = new Geom_BSplineCurve(aPoles, aKnots, aMults, 2);
  constexpr double                     anEdgeTol = 1.0e-3;

  for (const double aScale : {0.1, 3.0, -2.0})
  {
    SCOPED_TRACE(aScale);
    gp_Trsf aScaling;
    aScaling.SetScale(gp_Pnt(1.0, -2.0, 0.5), aScale);
    gp_Trsf aRotation;
    aRotation.SetRotation(gp_Ax1(gp_Pnt(0.3, 0.0, 0.0), gp_Dir(1.0, 1.0, 1.0)), 0.7);
    const gp_Trsf aTrsf = aRotation * aScaling;

    BRepBuilderAPI_MakeEdge aMaker(aCurve);
    ASSERT_TRUE(aMaker.IsDone());
    TopoDS_Edge  anEdge = aMaker.Edge();
    BRep_Builder aBuilder;
    aBuilder.UpdateEdge(anEdge, anEdgeTol);
    anEdge.Location(TopLoc_Location(aTrsf));

    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aMap;
    const int                                                     anIndex = aMap.Add(anEdge);
    BRepClass3d_BndBoxTreeSelectorLine                            aSelector(aMap);
    const BRepAdaptor_Curve                                       anAdaptor(anEdge);
    for (const double aParameter : {0.2, 1.0, 1.7})
    {
      SCOPED_TRACE(aParameter);
      const auto [aPoint, aTangent] = anAdaptor.EvalD1(aParameter);
      const gp_Dir aCurveDir(aTangent);
      const gp_Dir aLineDir = aCurveDir.Crossed(gp_Dir(0.2, 0.3, 1.0));
      const gp_Dir aGapDir  = aCurveDir.Crossed(aLineDir);
      const gp_Pnt aPass    = aPoint.Translated(0.8 * anEdgeTol * gp_Vec(aGapDir));
      const gp_Lin aLine(aPass.Translated(-gp_Vec(aLineDir)), aLineDir);

      aSelector.ClearResults();
      aSelector.SetCurrentLine(aLine, 2.0);
      ASSERT_TRUE(aSelector.Accept(anIndex));
      ASSERT_TRUE(aSelector.IsCorrect());
      ASSERT_EQ(aSelector.EdgeParameters().Size(), 1u);
      EXPECT_NEAR(aSelector.EdgeParameters().First().Parameter, aParameter, 1.0e-7);
    }
  }
}

//==================================================================================================

TEST(BRepClass3d_BndBoxTreeTest, DISABLED_RepeatedVertexQueriesRuntime)
{
  constexpr int                                                       aVertexCount = 256;
  constexpr int                                                       aQueryCount  = 2000;
  const NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aMap =
    makeVertices(aVertexCount);
  BRepClass3d_BndBoxTreeSelectorLine aSelector(aMap);
  const gp_Lin                       aLine(gp_Pnt(), gp_Dir(1, 0, 0));
  size_t                             aHitCount  = 0;
  double                             aChecksum  = 0.0;
  bool                               isAccepted = true;
  OSD_Timer                          aTimer;
  aTimer.Start();
  for (int aQuery = 0; aQuery < aQueryCount; ++aQuery)
  {
    aSelector.ClearResults();
    aSelector.SetCurrentLine(aLine, aVertexCount + 1);
    for (int i = 1; i <= aMap.Extent(); ++i)
    {
      isAccepted = aSelector.Accept(i) && isAccepted;
    }
    aHitCount += aSelector.VertexParameters().Size();
    for (const auto& aHit : aSelector.VertexParameters())
    {
      aChecksum += aHit.LineParameter;
    }
  }
  aTimer.Stop();
  EXPECT_TRUE(isAccepted);
  EXPECT_EQ(aHitCount, size_t(aQueryCount) * aVertexCount);
  EXPECT_DOUBLE_EQ(aChecksum, double(aQueryCount) * aVertexCount * (aVertexCount + 1) * 0.5);
  std::printf("BND_SELECTOR queries=%d vertices=%d elapsed_ms=%.3f\n",
              aQueryCount,
              aVertexCount,
              aTimer.ElapsedTime() * 1000.0);
}
