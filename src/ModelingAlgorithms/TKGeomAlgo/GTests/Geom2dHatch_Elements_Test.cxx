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

#include <Geom2d_Circle.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dHatch_Element.hxx>
#include <Geom2dHatch_Elements.hxx>
#include <Geom2dHatch_Hatcher.hxx>
#include <Geom2dHatch_Intersector.hxx>
#include <TopAbs_Orientation.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Pnt2d.hxx>
#include <Geom2dHatch_Classifier.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <NCollection_Array1.hxx>
#include <TopAbs_State.hxx>

#include <gtest/gtest.h>

namespace
{

// For a side of length L and parameter span S, the tangent magnitude is L / S.
constexpr double THE_SMALL_SPANS[] = {1.0, 1.0e3};
constexpr double THE_LARGE_SPANS[] = {1.0e6, 1.0e9, 1.0e10, 1.0e12};

// Classification tolerance, as used by Geom2dHatch_Hatcher.
constexpr double THE_CLASSIFY_TOL = 1.0e-7;

// Each span gives the same counterclockwise rectangle in UV.
void bindRectangle(Geom2dHatch_Elements&    theElements,
                   const double             theSpan,
                   const TopAbs_Orientation theOr)
{
  const gp_Pnt2d             aCorners[] = {gp_Pnt2d(0.0, 0.0),
                                           gp_Pnt2d(1.0, 0.0),
                                           gp_Pnt2d(1.0, 0.75),
                                           gp_Pnt2d(0.0, 0.75)};
  NCollection_Array1<double> aKnots(1, 2);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = theSpan;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(2);
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  for (int i = 0; i < 4; ++i)
  {
    aPoles.ChangeAt(0)                     = aCorners[i];
    aPoles.ChangeAt(1)                     = aCorners[(i + 1) % 4];
    occ::handle<Geom2d_BSplineCurve> aSide = new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1);
    theElements.Bind(i + 1, Geom2dHatch_Element(Geom2dAdaptor_Curve(aSide), theOr));
  }
}

// Reversing the orientation swaps IN and OUT.
void checkRectangleStates(const double theSpan, const TopAbs_Orientation theOr)
{
  const bool         isReversed = (theOr == TopAbs_REVERSED);
  const TopAbs_State anInside   = isReversed ? TopAbs_OUT : TopAbs_IN;
  const TopAbs_State anOutside  = isReversed ? TopAbs_IN : TopAbs_OUT;

  Geom2dHatch_Elements anElements;
  bindRectangle(anElements, theSpan, theOr);
  EXPECT_EQ(Geom2dHatch_Classifier(anElements, gp_Pnt2d(0.5, 0.375), THE_CLASSIFY_TOL).State(),
            anInside);
  EXPECT_EQ(Geom2dHatch_Classifier(anElements, gp_Pnt2d(0.25, 0.6), THE_CLASSIFY_TOL).State(),
            anInside);
  EXPECT_EQ(Geom2dHatch_Classifier(anElements, gp_Pnt2d(1.5, 0.375), THE_CLASSIFY_TOL).State(),
            anOutside);
  EXPECT_EQ(Geom2dHatch_Classifier(anElements, gp_Pnt2d(-0.2, 0.3), THE_CLASSIFY_TOL).State(),
            anOutside);
  EXPECT_EQ(Geom2dHatch_Classifier(anElements, gp_Pnt2d(1.0, 0.375), THE_CLASSIFY_TOL).State(),
            TopAbs_ON);
  EXPECT_EQ(Geom2dHatch_Classifier(anElements, gp_Pnt2d(0.5, 0.0), THE_CLASSIFY_TOL).State(),
            TopAbs_ON);
}

} // namespace

TEST(Geom2dHatch_Elements, LineHatchingAtSplineBounds)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  NCollection_Array1<double>   aKnots(1, 2);
  NCollection_Array1<int>      aMults(1, 2);
  aPoles.ChangeAt(0) = gp_Pnt2d(0.0, 0.0);
  aPoles.ChangeAt(1) = gp_Pnt2d(1.0, 1.0);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 1.0;
  aMults.Init(2);
  const occ::handle<Geom2d_BSplineCurve> aSpline =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1);
  for (const double aLast : {1.0, 2.0})
  {
    Geom2dHatch_Hatcher aHatcher(Geom2dHatch_Intersector(THE_CLASSIFY_TOL, THE_CLASSIFY_TOL),
                                 THE_CLASSIFY_TOL,
                                 THE_CLASSIFY_TOL,
                                 true,
                                 false);
    aHatcher.AddElement(Geom2dAdaptor_Curve(aSpline, 0.0, aLast));
    for (const double anX : {0.5, 1.0, 1.5, 3.0})
    {
      const int anIndex =
        aHatcher.Trim(Geom2dAdaptor_Curve(new Geom2d_Line(gp_Pnt2d(anX, 0.0), gp_Dir2d(0.0, 1.0))));
      ASSERT_TRUE(aHatcher.TrimDone(anIndex));
      EXPECT_EQ(aHatcher.NbPoints(anIndex), anX <= aLast ? 1 : 0);
      ASSERT_TRUE(aHatcher.Intersector().IsDone());
      EXPECT_EQ(aHatcher.Intersector().NbPoints(), aHatcher.NbPoints(anIndex));
    }
  }
}

static Geom2dHatch_Element makeCircleElement()
{
  gp_Ax2d                    anAxis(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));
  occ::handle<Geom2d_Circle> aCircle = new Geom2d_Circle(anAxis, 1.0);
  Geom2dAdaptor_Curve        aCurve(aCircle);
  Geom2dHatch_Element        anElem(aCurve, TopAbs_FORWARD);
  return anElem;
}

// Regression test for bug #38: CurrentEdge in const context must work
// without void* const-cast hack. Verifies that edge traversal returns
// valid curve and orientation after Bind + InitWires/InitEdges.
TEST(Geom2dHatch_Elements, CurrentEdge_ReturnsValidData)
{
  Geom2dHatch_Elements anElements;
  anElements.Bind(1, makeCircleElement());

  anElements.InitWires();
  ASSERT_TRUE(anElements.MoreWires());

  anElements.InitEdges();
  ASSERT_TRUE(anElements.MoreEdges());

  Geom2dAdaptor_Curve aEdge;
  TopAbs_Orientation  anOr = TopAbs_INTERNAL;
  anElements.CurrentEdge(aEdge, anOr);

  EXPECT_EQ(anOr, TopAbs_FORWARD);
  // Circle has parameter range [0, 2*PI].
  EXPECT_NEAR(aEdge.FirstParameter(), 0.0, 1e-10);
  EXPECT_GT(aEdge.LastParameter(), 6.0);
}

// Bind/Find/IsBound work correctly.
TEST(Geom2dHatch_Elements, BindAndFind)
{
  Geom2dHatch_Elements anElements;
  EXPECT_FALSE(anElements.IsBound(1));

  anElements.Bind(1, makeCircleElement());
  EXPECT_TRUE(anElements.IsBound(1));

  const Geom2dHatch_Element& anElem = anElements.Find(1);
  EXPECT_EQ(anElem.Orientation(), TopAbs_FORWARD);
}

// Clear removes all elements.
TEST(Geom2dHatch_Elements, Clear_RemovesAll)
{
  Geom2dHatch_Elements anElements;
  anElements.Bind(1, makeCircleElement());
  anElements.Bind(2, makeCircleElement());
  EXPECT_TRUE(anElements.IsBound(1));

  anElements.Clear();
  EXPECT_FALSE(anElements.IsBound(1));
  EXPECT_FALSE(anElements.IsBound(2));
}

// The probing ray of Segment() depends only on the UV geometry, not on the native
// parameter span of the edges.
TEST(Geom2dHatch_Elements, Segment_NativeParameterSpan_SameRayAsUnitSpan)
{
  const gp_Pnt2d aPoint(0.5, 0.375);

  Geom2dHatch_Elements aReference;
  bindRectangle(aReference, 1.0, TopAbs_FORWARD);
  gp_Lin2d aRefLine;
  double   aRefPar = 0.0;
  ASSERT_TRUE(aReference.Segment(aPoint, aRefLine, aRefPar));

  const double aSpans[] = {1.0e3, 1.0e6, 1.0e9, 1.0e10, 1.0e12};
  for (const double aSpan : aSpans)
  {
    SCOPED_TRACE(aSpan);
    Geom2dHatch_Elements anElements;
    bindRectangle(anElements, aSpan, TopAbs_FORWARD);
    gp_Lin2d aLine;
    double   aPar = 0.0;
    ASSERT_TRUE(anElements.Segment(aPoint, aLine, aPar));
    EXPECT_NEAR(aPar, aRefPar, 1.0e-12);
    EXPECT_NEAR(aLine.Direction().X(), aRefLine.Direction().X(), 1.0e-12);
    EXPECT_NEAR(aLine.Direction().Y(), aRefLine.Direction().Y(), 1.0e-12);
  }
}

// Classification of a rectangle with unit-scale edge parameters, both orientations.
TEST(Geom2dHatch_Elements, Classifier_SmallParameterSpan_InOutOn)
{
  for (const double aSpan : THE_SMALL_SPANS)
  {
    SCOPED_TRACE(aSpan);
    checkRectangleStates(aSpan, TopAbs_FORWARD);
    checkRectangleStates(aSpan, TopAbs_REVERSED);
  }
}

// At the largest span, one parameter ulp is about 1e-16 in UV.
TEST(Geom2dHatch_Elements, Classifier_LargeParameterSpan_InOutOn)
{
  for (const double aSpan : THE_LARGE_SPANS)
  {
    SCOPED_TRACE(aSpan);
    checkRectangleStates(aSpan, TopAbs_FORWARD);
    checkRectangleStates(aSpan, TopAbs_REVERSED);
  }
}
