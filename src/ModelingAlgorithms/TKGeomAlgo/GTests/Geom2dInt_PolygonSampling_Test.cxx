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

#include <Bnd_Box2d.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Pnt2d.hxx>
#include <Adaptor2d_OffsetCurve.hxx>
#include <Geom2dInt_Geom2dCurveTool.hxx>
#include <Geom2dInt_GInter.hxx>
#include <Geom2dInt_ExactIntersectionPointOfTheIntPCurvePCurveOfGInter.hxx>
#include <Geom2dInt_ThePolygon2dOfTheIntPCurvePCurveOfGInter.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <Geom2d_Line.hxx>
#include <GeomProjLib_ProjectedCurve.hxx>
#include <Geom2dConvert.hxx>
#include <Geom2dEval_RepCurveDesc.hxx>
#include <IntRes2d_Domain.hxx>
#include <NCollection_Map.hxx>
#include <Intf_InterferencePolygon2d.hxx>
#include <Precision.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Vec2d.hxx>
#include <gp_Dir2d.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{

//==================================================================================================

//! Rational cubic with unequal weights.
occ::handle<Geom2d_BezierCurve> makeCurve()
{
  NCollection_Array1<gp_Pnt2d> aPoles(4);
  aPoles.ChangeAt(0) = gp_Pnt2d(-2.0, 0.0);
  aPoles.ChangeAt(1) = gp_Pnt2d(-1.0, 3.0);
  aPoles.ChangeAt(2) = gp_Pnt2d(2.0, -2.0);
  aPoles.ChangeAt(3) = gp_Pnt2d(4.0, 1.0);
  NCollection_Array1<double> aWeights(4);
  aWeights.ChangeAt(0) = 1.0;
  aWeights.ChangeAt(1) = 0.5;
  aWeights.ChangeAt(2) = 2.0;
  aWeights.ChangeAt(3) = 1.0;
  return new Geom2d_BezierCurve(aPoles, aWeights);
}
} // namespace

//=================================================================================================

TEST(Geom2dInt_PolygonSampling, PreservesVerticesAndMidpointDeflection)
{
  const occ::handle<Geom2d_BezierCurve>  aBezier = makeCurve();
  const occ::handle<Geom2d_BSplineCurve> aSpline = Geom2dConvert::CurveToBSplineCurve(aBezier);
  aSpline->InsertKnot(0.4, 2);
  aSpline->InsertKnot(0.7, 1);
  const occ::handle<Geom2d_Curve> aCurves[] = {occ::handle<Geom2d_Curve>(aBezier),
                                               occ::handle<Geom2d_Curve>(aSpline)};
  for (const occ::handle<Geom2d_Curve>& aCurve : aCurves)
  {
    const Geom2dAdaptor_Curve                                anAdaptor(aCurve, 0.1, 0.9);
    const IntRes2d_Domain                                    aDomain(anAdaptor.Value(0.1),
                                  0.1,
                                  1.e-7,
                                  anAdaptor.Value(0.9),
                                  0.9,
                                  1.e-7);
    const Geom2dInt_ThePolygon2dOfTheIntPCurvePCurveOfGInter aPolygon(anAdaptor,
                                                                      31,
                                                                      aDomain,
                                                                      1.e-7);
    const double                                             aStep         = (0.9 - 0.1) / 30.0;
    double                                                   aParameter    = 0.1;
    double                                                   aMidParameter = 0.1 + 0.5 * aStep;
    double                                                   aDeflection   = 1.e-9;
    ASSERT_EQ(aPolygon.NbSegments(), 30);
    for (size_t anIndex = 0; anIndex < 30; ++anIndex)
    {
      const gp_Pnt2d aFirst = anAdaptor.Value(aParameter);
      aParameter += aStep;
      const gp_Pnt2d aLast = anAdaptor.Value(aParameter);
      gp_Pnt2d       aStoredFirst, aStoredLast;
      aPolygon.Segment(static_cast<int>(anIndex + 1), aStoredFirst, aStoredLast);
      EXPECT_LT(aStoredFirst.Distance(aFirst), 2.e-14);
      EXPECT_LT(aStoredLast.Distance(aLast), 2.e-14);
      const gp_Lin2d aLine(aFirst, gp_Dir2d(gp_Vec2d(aFirst, aLast)));
      aDeflection = std::max(aDeflection, aLine.Distance(anAdaptor.Value(aMidParameter)));
      aMidParameter += aStep;
    }
    EXPECT_NEAR(aPolygon.DeflectionOverEstimation(), aDeflection, 2.e-14);
    EXPECT_DOUBLE_EQ(aPolygon.InfParameter(), 0.1);
    EXPECT_DOUBLE_EQ(aPolygon.SupParameter(), aParameter);
  }
}

//=================================================================================================

TEST(Geom2dInt_EndpointTransition, CoincidentEndpointsRetainParameterBranch)
{
  // Both curve ends are within one tolerance ball.
  NCollection_Array1<gp_Pnt2d> aPoles(4);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(1, 1);
  aPoles.ChangeAt(2) = gp_Pnt2d(-1, 1);
  aPoles.ChangeAt(3) = gp_Pnt2d(0, 0);
  const Geom2dAdaptor_Curve    aLoop(new Geom2d_BezierCurve(aPoles));
  NCollection_Array1<gp_Pnt2d> aLinePoles(2);
  aLinePoles.ChangeAt(0) = gp_Pnt2d(-1, 1.e-8);
  aLinePoles.ChangeAt(1) = gp_Pnt2d(1, 1.e-8);
  const Geom2dAdaptor_Curve aLine(new Geom2d_BezierCurve(aLinePoles));
  Geom2dInt_GInter          anIntersector;
  const IntRes2d_Domain     aLoopDomain = anIntersector.ComputeDomain(aLoop, 1.e-7);
  const IntRes2d_Domain     aLineDomain = anIntersector.ComputeDomain(aLine, 1.e-7);
  for (const bool isReversed : {false, true})
  {
    if (isReversed)
    {
      anIntersector.Perform(aLine, aLineDomain, aLoop, aLoopDomain, 1.e-7, 1.e-7);
    }
    else
    {
      anIntersector.Perform(aLoop, aLoopDomain, aLine, aLineDomain, 1.e-7, 1.e-7);
    }
    ASSERT_TRUE(anIntersector.IsDone());
    bool hasTail = false;
    for (int i = 1; i <= anIntersector.NbPoints(); ++i)
    {
      const IntRes2d_IntersectionPoint& aPoint = anIntersector.Point(i);
      const double aParameter = isReversed ? aPoint.ParamOnSecond() : aPoint.ParamOnFirst();
      if (aParameter > 0.5)
      {
        hasTail = true;
        const IntRes2d_Transition& aTransition =
          isReversed ? aPoint.TransitionOfSecond() : aPoint.TransitionOfFirst();
        EXPECT_EQ(aTransition.PositionOnCurve(), IntRes2d_End);
      }
    }
    EXPECT_TRUE(hasTail);
  }
}

//==================================================================================================

TEST(Geom2dInt_PolygonSampling, CompositeIntervalsRetainCrossings)
{
  constexpr int                n = 200;
  NCollection_Array1<gp_Pnt2d> aPoles(1, n + 1);
  NCollection_Array1<double>   aKnots(1, n + 1);
  NCollection_Array1<int>      aMults(1, n + 1);
  for (int i = 1; i <= n + 1; ++i)
  {
    aPoles(i) = gp_Pnt2d(i - 1, i % 2 ? -1 : 1);
    aKnots(i) = i - 1;
    aMults(i) = i == 1 || i == n + 1 ? 2 : 1;
  }
  const occ::handle<Geom2d_BSplineCurve> aSpline =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1);
  const Geom2dAdaptor_Curve aCurve(aSpline, 10.25, 30.75);
  for (double y : {0.0, 1.0, 3.0})
  {
    for (int i = 1; i <= n + 1; ++i)
      aPoles(i) = gp_Pnt2d(i - 1, y);
    const occ::handle<Geom2d_BSplineCurve> aHorizontal =
      new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1);
    const Geom2dAdaptor_Curve aLine(aHorizontal);
    Geom2dInt_GInter          anIntersection;
    anIntersection.Perform(aCurve,
                           anIntersection.ComputeDomain(aCurve, 1.e-9),
                           aLine,
                           anIntersection.ComputeDomain(aLine, 1.e-9),
                           1.e-9,
                           1.e-9);
    ASSERT_TRUE(anIntersection.IsDone());
    // Tangent vertices may be reported by both incident intervals.
    NCollection_Map<int> aCrossings;
    EXPECT_EQ(anIntersection.NbSegments(), 0);
    for (int i = 1; i <= anIntersection.NbPoints(); ++i)
    {
      const auto& p = anIntersection.Point(i);
      EXPECT_NEAR(p.ParamOnFirst(), p.ParamOnSecond(), 1.e-8);
      const double aGrid = y == 0 ? p.ParamOnFirst() - 0.5 : p.ParamOnFirst();
      EXPECT_NEAR(aGrid, std::round(aGrid), 1.e-8);
      aCrossings.Add(static_cast<int>(std::round(aGrid)));
      EXPECT_GE(p.ParamOnFirst(), 10.25);
      EXPECT_LE(p.ParamOnFirst(), 30.75);
    }
    EXPECT_EQ(aCrossings.Extent(), y == 0 ? 21 : y == 1 ? 10 : 0);
  }
}

//==================================================================================================

TEST(Geom2dInt_EndpointTransition, SearchWithoutRootDoesNotAffectNextSearch)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4), bPoles(1, 4);
  aPoles(1) = bPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2)             = gp_Pnt2d(6, 6);
  aPoles(3)             = gp_Pnt2d(-1, -10);
  aPoles(4)             = gp_Pnt2d(10, -3);
  bPoles(2)             = gp_Pnt2d(-10, 1);
  bPoles(3)             = gp_Pnt2d(9, -8);
  bPoles(4)             = gp_Pnt2d(-2, -6);
  const Geom2dAdaptor_Curve aFirst(new Geom2d_BezierCurve(aPoles));
  const Geom2dAdaptor_Curve aSecond(new Geom2d_BezierCurve(bPoles));
  Geom2dInt_ExactIntersectionPointOfTheIntPCurvePCurveOfGInter aSolver(aFirst, aSecond, 1.e-9);
  // Curves have no common point in this box.
  aSolver.Perform(0.5, 0.5, 0.3, 0.3, 0.7, 0.7);
  ASSERT_EQ(aSolver.NbRoots(), 0);
  // Next search finds common start point on same solver.
  aSolver.Perform(0, 0, 0, 0, 1, 1);
  ASSERT_EQ(aSolver.NbRoots(), 1);
  EXPECT_FALSE(aSolver.AnErrorOccurred());
  double u, v;
  aSolver.Roots(u, v);
  EXPECT_NEAR(u, 0, 1.e-9);
  EXPECT_NEAR(v, 0, 1.e-9);
  EXPECT_LT(aFirst.Value(u).Distance(aSecond.Value(v)), 1.e-9);
}

//==================================================================================================

TEST(Geom2dInt_EndpointTransition, SampledEndpointRetainsReturnCrossing)
{
  NCollection_Array1<gp_Pnt2d> aPoles(3);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(.5, -5);
  aPoles.ChangeAt(2) = gp_Pnt2d(1, 999990);
  const Geom2dAdaptor_Curve aCurve(new Geom2d_BezierCurve(aPoles), 0, 1);
  const Geom2dAdaptor_Curve aLine(new Geom2d_Line(gp_Pnt2d(-1, 0), gp_Dir2d(1, 0)), 0, 3);
  Geom2dInt_GInter          anIntersector;
  const double              aTolerance   = Precision::PConfusion();
  const IntRes2d_Domain     aCurveDomain = anIntersector.ComputeDomain(aCurve, aTolerance);
  const IntRes2d_Domain     aLineDomain  = anIntersector.ComputeDomain(aLine, aTolerance);
  for (const bool isCurveFirst : {false, true})
  {
    if (isCurveFirst)
    {
      anIntersector.Perform(aCurve, aCurveDomain, aLine, aLineDomain, aTolerance, aTolerance);
    }
    else
    {
      anIntersector.Perform(aLine, aLineDomain, aCurve, aCurveDomain, aTolerance, aTolerance);
    }
    ASSERT_TRUE(anIntersector.IsDone());
    ASSERT_EQ(anIntersector.NbPoints(), 2);
    ASSERT_EQ(anIntersector.NbSegments(), 0);
    bool hasEndpoint = false;
    bool hasReturn   = false;
    for (int anIndex = 1; anIndex <= anIntersector.NbPoints(); ++anIndex)
    {
      const IntRes2d_IntersectionPoint& aPoint = anIntersector.Point(anIndex);
      const double aParameter = isCurveFirst ? aPoint.ParamOnFirst() : aPoint.ParamOnSecond();
      hasEndpoint             = hasEndpoint || aParameter == 0;
      hasReturn               = hasReturn || std::abs(aParameter - 1.0e-5) <= aTolerance;
      EXPECT_LE(std::abs(aCurve.EvalD0(aParameter).Y()), aTolerance);
    }
    EXPECT_TRUE(hasEndpoint);
    EXPECT_TRUE(hasReturn);
  }
}

//==================================================================================================

TEST(Geom2dInt_PolygonSampling, AlternateEvaluationCannotBorrowNativePoleBounds)
{
  const occ::handle<Geom2d_BezierCurve>  aBezier = makeCurve();
  const occ::handle<Geom2d_BSplineCurve> aSpline = Geom2dConvert::CurveToBSplineCurve(aBezier);
  const occ::handle<Geom2dEval_RepCurveDesc::Full> aRepresentation =
    new Geom2dEval_RepCurveDesc::Full();
  aRepresentation->Representation = new Geom2d_Line(gp_Pnt2d(100, 20), gp_Dir2d(1, 0));
  aBezier->SetEvalRepresentation(aRepresentation);
  aSpline->SetEvalRepresentation(aRepresentation);
  for (const occ::handle<Geom2d_Curve>& aCurve :
       {occ::handle<Geom2d_Curve>(aBezier), occ::handle<Geom2d_Curve>(aSpline)})
  {
    const Geom2dAdaptor_Curve anAdaptor(aCurve, 0, 1);
    const Bnd_Box2d           aBounds = Geom2dInt_Geom2dCurveTool::Bounds(anAdaptor, .25, .75, 0);
    EXPECT_FALSE(aBounds.IsOut(anAdaptor.EvalD0(.5)));
  }
}

//==================================================================================================

TEST(Geom2dInt_PolygonSampling, RationalBoundsUseOnlyTheSelectedBezierPiece)
{
  constexpr int                aDegree = 2;
  NCollection_Array1<gp_Pnt2d> aPoles(1, 5);
  NCollection_Array1<double>   aWeights(1, 5);
  for (size_t i = 0; i < aPoles.Size(); ++i)
  {
    aPoles.ChangeAt(i)   = gp_Pnt2d(static_cast<double>(i), i % 2);
    aWeights.ChangeAt(i) = i % 2 ? 0.5 : 1.0;
  }
  NCollection_Array1<double> aKnots(1, 3);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = Precision::PConfusion();
  aKnots.ChangeAt(2) = 1.0;
  NCollection_Array1<int> aMults(1, 3);
  aMults.Init(aDegree + 1);
  aMults.ChangeAt(1) = aDegree;
  const Geom2dAdaptor_Curve aCurve(
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMults, aDegree));
  constexpr double aGap = 0.25;
  for (size_t i = 0; i + 1 < aKnots.Size(); ++i)
  {
    const double    aFirst = aKnots.At(i);
    const double    aLast  = aKnots.At(i + 1);
    const Bnd_Box2d aBox   = Geom2dInt_Geom2dCurveTool::Bounds(aCurve, aFirst, aLast, aGap);
    ASSERT_FALSE(aBox.IsVoid());
    ASSERT_FALSE(aBox.IsWhole());
    const Bnd_Box2d::Limits aLimits = aBox.Get();
    EXPECT_DOUBLE_EQ(aLimits.Xmin, aPoles.At(i * aDegree).X() - aGap);
    EXPECT_DOUBLE_EQ(aLimits.Xmax, aPoles.At((i + 1) * aDegree).X() + aGap);
    for (const double aU : {aFirst, (aFirst + aLast) / 2, aLast})
    {
      EXPECT_FALSE(aBox.IsOut(aCurve.EvalD0(aU)));
    }
  }
  EXPECT_TRUE(Geom2dInt_Geom2dCurveTool::Bounds(aCurve, -1, 0, 0).IsWhole());
  EXPECT_TRUE(Geom2dInt_Geom2dCurveTool::Bounds(aCurve, 1, 2, 0).IsWhole());
}
