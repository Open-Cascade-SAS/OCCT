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
#include <Geom_BSplineCurve.hxx>
#include <Geom_Circle.hxx>
#include <GeomConvert.hxx>
#include <gp.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <IntTools_CommonPrt.hxx>
#include <IntTools_EdgeEdge.hxx>
#include <IntTools_Range.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Sequence.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS_Edge.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>
#include <array>

namespace
{
//==================================================================================================

occ::handle<Geom_BSplineCurve> makeQuadraticCurve(const double theHeight)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles.ChangeAt(1) = gp_Pnt(5.0, theHeight, 0.0);
  aPoles.ChangeAt(2) = gp_Pnt(10.0, 0.0, 0.0);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 1.0;
  NCollection_Array1<int> aMultiplicities(1, 2);
  aMultiplicities.ChangeAt(0) = 3;
  aMultiplicities.ChangeAt(1) = 3;
  return new Geom_BSplineCurve(aPoles, aKnots, aMultiplicities, 2);
}
} // namespace

//==================================================================================================

TEST(IntTools_EdgeEdgeTest, SeparatedContactsKeepTheirParameterGap)
{
  const occ::handle<Geom_BSplineCurve> aCurve = makeQuadraticCurve(3.0);
  BRepBuilderAPI_MakeEdge              aSplineMaker(aCurve);
  BRepBuilderAPI_MakeEdge              aLineMaker(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0));
  ASSERT_TRUE(aSplineMaker.IsDone());
  ASSERT_TRUE(aLineMaker.IsDone());
  const TopoDS_Edge aSpline = aSplineMaker.Edge();
  const TopoDS_Edge aLine   = aLineMaker.Edge();

  for (const double aFuzzyValue : std::array<double, 3>{0.25, 0.5, 0.75})
  {
    for (const bool isSwapped : std::array<bool, 2>{false, true})
    {
      SCOPED_TRACE(::testing::Message() << "fuzzy=" << aFuzzyValue << " swapped=" << isSwapped);
      ASSERT_GT(aCurve->EvalD0(0.5).Distance(gp_Pnt(5.0, 0.0, 0.0)), aFuzzyValue);
      IntTools_EdgeEdge anIntersection(isSwapped ? aLine : aSpline, isSwapped ? aSpline : aLine);
      anIntersection.UseQuickCoincidenceCheck(true);
      anIntersection.SetFuzzyValue(aFuzzyValue);
      anIntersection.Perform();
      ASSERT_TRUE(anIntersection.IsDone());
      const NCollection_Sequence<IntTools_CommonPrt>& aParts = anIntersection.CommonParts();
      ASSERT_EQ(aParts.Length(), 2);
      for (int anIndex = 1; anIndex <= aParts.Length(); ++anIndex)
      {
        const IntTools_CommonPrt& aPart = aParts(anIndex);
        EXPECT_EQ(aPart.Type(), TopAbs_VERTEX);
        ASSERT_EQ(aPart.Ranges2().Length(), 1);
        const IntTools_Range& aRange = isSwapped ? aPart.Ranges2().First() : aPart.Range1();
        EXPECT_TRUE(aRange.Last() < 0.5 || aRange.First() > 0.5);
      }
    }
  }
}

//==================================================================================================

TEST(IntTools_EdgeEdgeTest, CoincidentSplineAndLineKeepTheWholeRange)
{
  BRepBuilderAPI_MakeEdge aSplineMaker(makeQuadraticCurve(0.0));
  BRepBuilderAPI_MakeEdge aLineMaker(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(10.0, 0.0, 0.0));
  ASSERT_TRUE(aSplineMaker.IsDone());
  ASSERT_TRUE(aLineMaker.IsDone());
  for (const bool isSwapped : std::array<bool, 2>{false, true})
  {
    SCOPED_TRACE(isSwapped);
    IntTools_EdgeEdge anIntersection(isSwapped ? aLineMaker.Edge() : aSplineMaker.Edge(),
                                     isSwapped ? aSplineMaker.Edge() : aLineMaker.Edge());
    anIntersection.UseQuickCoincidenceCheck(true);
    anIntersection.SetFuzzyValue(0.5);
    anIntersection.Perform();
    ASSERT_TRUE(anIntersection.IsDone());
    const NCollection_Sequence<IntTools_CommonPrt>& aParts = anIntersection.CommonParts();
    ASSERT_EQ(aParts.Length(), 1);
    EXPECT_EQ(aParts.First().Type(), TopAbs_EDGE);
    EXPECT_DOUBLE_EQ(aParts.First().Range1().First(), 0.0);
    EXPECT_DOUBLE_EQ(aParts.First().Range1().Last(), isSwapped ? 10.0 : 1.0);
    ASSERT_EQ(aParts.First().Ranges2().Length(), 1);
    EXPECT_DOUBLE_EQ(aParts.First().Ranges2().First().First(), 0.0);
    EXPECT_DOUBLE_EQ(aParts.First().Ranges2().First().Last(), isSwapped ? 1.0 : 10.0);
  }
}

//==================================================================================================

TEST(IntTools_EdgeEdgeTest, ClosedSecondCurveKeepsSeparatedContacts)
{
  BRepBuilderAPI_MakeEdge aSplineMaker(makeQuadraticCurve(0.0));
  BRepBuilderAPI_MakeEdge aCircleMaker(gp_Circ(gp_Ax2(gp_Pnt(5.0, 0.0, 0.0), gp::DZ()), 2.0));
  ASSERT_TRUE(aSplineMaker.IsDone());
  ASSERT_TRUE(aCircleMaker.IsDone());
  for (const bool isSwapped : std::array<bool, 2>{false, true})
  {
    SCOPED_TRACE(isSwapped);
    IntTools_EdgeEdge anIntersection(isSwapped ? aCircleMaker.Edge() : aSplineMaker.Edge(),
                                     isSwapped ? aSplineMaker.Edge() : aCircleMaker.Edge());
    anIntersection.SetFuzzyValue(0.3);
    anIntersection.UseQuickCoincidenceCheck(true);
    anIntersection.Perform();
    ASSERT_TRUE(anIntersection.IsDone());
    const NCollection_Sequence<IntTools_CommonPrt>& aParts = anIntersection.CommonParts();
    ASSERT_GE(aParts.Length(), 2);
    bool hasFirstContact = false;
    bool hasLastContact  = false;
    for (const IntTools_CommonPrt& aPart : aParts)
    {
      EXPECT_EQ(aPart.Type(), TopAbs_VERTEX);
      ASSERT_EQ(aPart.Ranges2().Length(), 1);
      const IntTools_Range& aRange = isSwapped ? aPart.Ranges2().First() : aPart.Range1();
      EXPECT_TRUE(aRange.Last() < 0.5 || aRange.First() > 0.5);
      hasFirstContact = hasFirstContact || aRange.Last() < 0.5;
      hasLastContact  = hasLastContact || aRange.First() > 0.5;
    }
    EXPECT_TRUE(hasFirstContact);
    EXPECT_TRUE(hasLastContact);
  }
}

//==================================================================================================

TEST(IntTools_EdgeEdgeTest, CoincidentClosedCurvesKeepWholeRanges)
{
  const occ::handle<Geom_Circle>       aCircle = new Geom_Circle(gp_Ax2(), 2.0);
  const occ::handle<Geom_BSplineCurve> aSpline = GeomConvert::CurveToBSplineCurve(aCircle);
  BRepBuilderAPI_MakeEdge              aSplineMaker(aSpline);
  BRepBuilderAPI_MakeEdge              aCircleMaker(aCircle);
  ASSERT_TRUE(aSplineMaker.IsDone());
  ASSERT_TRUE(aCircleMaker.IsDone());
  IntTools_EdgeEdge anIntersection(aSplineMaker.Edge(), aCircleMaker.Edge());
  anIntersection.Perform();
  ASSERT_TRUE(anIntersection.IsDone());
  const NCollection_Sequence<IntTools_CommonPrt>& aParts = anIntersection.CommonParts();
  ASSERT_EQ(aParts.Length(), 1);
  EXPECT_EQ(aParts.First().Type(), TopAbs_EDGE);
  EXPECT_DOUBLE_EQ(aParts.First().Range1().First(), aSpline->FirstParameter());
  EXPECT_DOUBLE_EQ(aParts.First().Range1().Last(), aSpline->LastParameter());
  ASSERT_EQ(aParts.First().Ranges2().Length(), 1);
  EXPECT_DOUBLE_EQ(aParts.First().Ranges2().First().First(), aCircle->FirstParameter());
  EXPECT_DOUBLE_EQ(aParts.First().Ranges2().First().Last(), aCircle->LastParameter());
}
