// Copyright (c) 2025 OPEN CASCADE SAS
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

#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom2d_Ellipse.hxx>
#include <Geom2d_Hyperbola.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_OffsetCurve.hxx>
#include <Geom2d_Parabola.hxx>
#include <Geom2d_TrimmedCurve.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dEval_RepCurveDesc.hxx>
#include <Geom2dGridEval_BSplineCurve.hxx>
#include <Geom2dGridEval_Circle.hxx>
#include <Geom2dGridEval_Curve.hxx>
#include <Geom2dGridEval_Line.hxx>
#include <Geom2dGridEval_OtherCurve.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Pnt2d.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <iterator>

namespace
{
const double THE_TOLERANCE = 1e-10;

//! Helper function to create uniform parameters
NCollection_Array1<double> CreateUniformParams(double theFirst, double theLast, int theNbPoints)
{
  NCollection_Array1<double> aParams(1, theNbPoints);
  const double               aStep = (theLast - theFirst) / (theNbPoints - 1);
  for (int i = 1; i <= theNbPoints; ++i)
  {
    aParams.SetValue(i, theFirst + (i - 1) * aStep);
  }
  return aParams;
}

//! Helper function to create a simple 2D B-spline curve
occ::handle<Geom2d_BSplineCurve> CreateSimpleBSpline2d()
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt2d(0, 0));
  aPoles.SetValue(2, gp_Pnt2d(1, 2));
  aPoles.SetValue(3, gp_Pnt2d(3, 2));
  aPoles.SetValue(4, gp_Pnt2d(4, 0));

  NCollection_Array1<double> aKnots(1, 2);
  NCollection_Array1<int>    aMults(1, 2);
  aKnots.SetValue(1, 0.0);
  aKnots.SetValue(2, 1.0);
  aMults.SetValue(1, 4);
  aMults.SetValue(2, 4);

  return new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3);
}
} // namespace

//=================================================================================================
// Tests for Geom2dGridEval_Line
//=================================================================================================

TEST(Geom2dGridEval_LineTest, BasicEvaluation)
{
  occ::handle<Geom2d_Line> aGeomLine = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));

  Geom2dGridEval_Line anEval(aGeomLine);
  EXPECT_FALSE(anEval.Geometry().IsNull());

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 10.0, 11);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);
  EXPECT_EQ(aGrid.Size(), 11);

  for (int i = 1; i <= 11; ++i)
  {
    const double t = aParams.Value(i);
    EXPECT_NEAR(aGrid.Value(i).X(), t, THE_TOLERANCE);
    EXPECT_NEAR(aGrid.Value(i).Y(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_LineTest, NonOriginLine)
{
  occ::handle<Geom2d_Line> aGeomLine = new Geom2d_Line(gp_Pnt2d(1, 2), gp_Dir2d(1, 1));

  Geom2dGridEval_Line anEval(aGeomLine);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  EXPECT_NEAR(aGrid.Value(1).Distance(gp_Pnt2d(1, 2)), 0.0, THE_TOLERANCE);

  const double d = 5.0 / std::sqrt(2.0);
  EXPECT_NEAR(aGrid.Value(6).Distance(gp_Pnt2d(1 + d, 2 + d)), 0.0, THE_TOLERANCE);
}

TEST(Geom2dGridEval_LineTest, DerivativeD1)
{
  occ::handle<Geom2d_Line> aGeomLine = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 2));
  Geom2dGridEval_Line      anEval(aGeomLine);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array1<Geom2dGridEval::CurveD1> aGrid = anEval.EvaluateGridD1(aParams);
  EXPECT_EQ(aGrid.Size(), 6);

  gp_Dir2d aDir(1, 2);
  for (int i = 1; i <= 6; ++i)
  {
    EXPECT_NEAR(aGrid.Value(i).D1.X(), aDir.X(), THE_TOLERANCE);
    EXPECT_NEAR(aGrid.Value(i).D1.Y(), aDir.Y(), THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_LineTest, DerivativeD2D3)
{
  occ::handle<Geom2d_Line> aGeomLine = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));
  Geom2dGridEval_Line      anEval(aGeomLine);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array1<Geom2dGridEval::CurveD2> aGridD2 = anEval.EvaluateGridD2(aParams);
  NCollection_Array1<Geom2dGridEval::CurveD3> aGridD3 = anEval.EvaluateGridD3(aParams);

  for (int i = 1; i <= 6; ++i)
  {
    EXPECT_NEAR(aGridD2.Value(i).D2.Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aGridD3.Value(i).D2.Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aGridD3.Value(i).D3.Magnitude(), 0.0, THE_TOLERANCE);
  }
}

//=================================================================================================
// Tests for Geom2dGridEval_Circle
//=================================================================================================

TEST(Geom2dGridEval_CircleTest, BasicEvaluation)
{
  occ::handle<Geom2d_Circle> aGeomCircle =
    new Geom2d_Circle(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2.0);

  Geom2dGridEval_Circle anEval(aGeomCircle);
  EXPECT_FALSE(anEval.Geometry().IsNull());

  NCollection_Array1<double> aParams(1, 5);
  aParams.SetValue(1, 0.0);
  aParams.SetValue(2, M_PI / 2);
  aParams.SetValue(3, M_PI);
  aParams.SetValue(4, 3 * M_PI / 2);
  aParams.SetValue(5, 2 * M_PI);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  EXPECT_NEAR(aGrid.Value(1).X(), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrid.Value(1).Y(), 0.0, THE_TOLERANCE);

  EXPECT_NEAR(aGrid.Value(2).X(), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrid.Value(2).Y(), 2.0, THE_TOLERANCE);

  EXPECT_NEAR(aGrid.Value(3).X(), -2.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrid.Value(3).Y(), 0.0, THE_TOLERANCE);

  EXPECT_NEAR(aGrid.Value(4).X(), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrid.Value(4).Y(), -2.0, THE_TOLERANCE);

  EXPECT_NEAR(aGrid.Value(5).X(), 2.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrid.Value(5).Y(), 0.0, THE_TOLERANCE);
}

TEST(Geom2dGridEval_CircleTest, DerivativeD1)
{
  occ::handle<Geom2d_Circle> aGeomCircle =
    new Geom2d_Circle(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2.0);
  Geom2dGridEval_Circle anEval(aGeomCircle);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 2 * M_PI, 9);

  NCollection_Array1<Geom2dGridEval::CurveD1> aGrid = anEval.EvaluateGridD1(aParams);

  for (int i = 1; i <= 9; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1;
    aGeomCircle->D1(aParams.Value(i), aPnt, aD1);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CircleTest, DerivativeD2)
{
  occ::handle<Geom2d_Circle> aGeomCircle =
    new Geom2d_Circle(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2.0);
  Geom2dGridEval_Circle anEval(aGeomCircle);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 2 * M_PI, 9);

  NCollection_Array1<Geom2dGridEval::CurveD2> aGrid = anEval.EvaluateGridD2(aParams);

  for (int i = 1; i <= 9; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1, aD2;
    aGeomCircle->D2(aParams.Value(i), aPnt, aD1, aD2);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CircleTest, DerivativeD3)
{
  occ::handle<Geom2d_Circle> aGeomCircle =
    new Geom2d_Circle(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2.0);
  Geom2dGridEval_Circle anEval(aGeomCircle);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 2 * M_PI, 9);

  NCollection_Array1<Geom2dGridEval::CurveD3> aGrid = anEval.EvaluateGridD3(aParams);

  for (int i = 1; i <= 9; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1, aD2, aD3;
    aGeomCircle->D3(aParams.Value(i), aPnt, aD1, aD2, aD3);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D3 - aD3).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

//=================================================================================================
// Tests for Geom2dGridEval_BSplineCurve
//=================================================================================================

TEST(Geom2dGridEval_BSplineCurveTest, BasicEvaluation)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();

  Geom2dGridEval_BSplineCurve anEval(aCurve);
  EXPECT_FALSE(anEval.Geometry().IsNull());

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);
  EXPECT_EQ(aGrid.Size(), 11);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aExpected = aCurve->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_BSplineCurveTest, EndpointsMatch)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();

  Geom2dGridEval_BSplineCurve anEval(aCurve);

  NCollection_Array1<double> aParams(1, 2);
  aParams.SetValue(1, 0.0);
  aParams.SetValue(2, 1.0);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  EXPECT_NEAR(aGrid.Value(1).Distance(gp_Pnt2d(0, 0)), 0.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrid.Value(2).Distance(gp_Pnt2d(4, 0)), 0.0, THE_TOLERANCE);
}

TEST(Geom2dGridEval_BSplineCurveTest, DerivativeD1)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();
  Geom2dGridEval_BSplineCurve      anEval(aCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<Geom2dGridEval::CurveD1> aGrid = anEval.EvaluateGridD1(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1;
    aCurve->D1(aParams.Value(i), aPnt, aD1);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_BSplineCurveTest, DerivativeD2)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();
  Geom2dGridEval_BSplineCurve      anEval(aCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<Geom2dGridEval::CurveD2> aGrid = anEval.EvaluateGridD2(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1, aD2;
    aCurve->D2(aParams.Value(i), aPnt, aD1, aD2);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_BSplineCurveTest, DerivativeD3)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();
  Geom2dGridEval_BSplineCurve      anEval(aCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<Geom2dGridEval::CurveD3> aGrid = anEval.EvaluateGridD3(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1, aD2, aD3;
    aCurve->D3(aParams.Value(i), aPnt, aD1, aD2, aD3);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D3 - aD3).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_BSplineCurveTest, DerivativeDN_BeyondDegree)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();
  Geom2dGridEval_BSplineCurve      anEval(aCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<gp_Vec2d> aGrid = anEval.EvaluateGridDN(aParams, 4);

  for (int i = 1; i <= 11; ++i)
  {
    EXPECT_NEAR(aGrid.Value(i).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_BSplineCurveTest, MultiSpanBSpline)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 6);
  aPoles.SetValue(1, gp_Pnt2d(0, 0));
  aPoles.SetValue(2, gp_Pnt2d(1, 2));
  aPoles.SetValue(3, gp_Pnt2d(2, 2));
  aPoles.SetValue(4, gp_Pnt2d(3, 0));
  aPoles.SetValue(5, gp_Pnt2d(4, -1));
  aPoles.SetValue(6, gp_Pnt2d(5, 0));

  NCollection_Array1<double> aKnots(1, 3);
  NCollection_Array1<int>    aMults(1, 3);
  aKnots.SetValue(1, 0.0);
  aKnots.SetValue(2, 0.5);
  aKnots.SetValue(3, 1.0);
  aMults.SetValue(1, 4);
  aMults.SetValue(2, 2);
  aMults.SetValue(3, 4);

  occ::handle<Geom2d_BSplineCurve> aCurve = new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3);

  Geom2dGridEval_BSplineCurve anEval(aCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 31);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 31; ++i)
  {
    gp_Pnt2d aExpected = aCurve->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

//=================================================================================================
// Tests for Geom2dGridEval_Curve (unified dispatcher)
//=================================================================================================

TEST(Geom2dGridEval_CurveTest, LineDispatch)
{
  occ::handle<Geom2d_Line> aGeomLine = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));
  Geom2dAdaptor_Curve      anAdaptor(aGeomLine);

  Geom2dGridEval_Curve anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Line);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 10.0, 11);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);
  EXPECT_EQ(aGrid.Size(), 11);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aExpected = aGeomLine->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, CircleDispatch)
{
  occ::handle<Geom2d_Circle> aGeomCircle =
    new Geom2d_Circle(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2.0);
  Geom2dAdaptor_Curve anAdaptor(aGeomCircle);

  Geom2dGridEval_Curve anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Circle);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 2 * M_PI, 17);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 17; ++i)
  {
    gp_Pnt2d aExpected = aGeomCircle->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, EllipseDispatch)
{
  occ::handle<Geom2d_Ellipse> anEllipse =
    new Geom2d_Ellipse(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 3.0, 2.0);
  Geom2dAdaptor_Curve anAdaptor(anEllipse);

  Geom2dGridEval_Curve anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Ellipse);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 2 * M_PI, 13);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 13; ++i)
  {
    gp_Pnt2d aExpected = anEllipse->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, HyperbolaDispatch)
{
  occ::handle<Geom2d_Hyperbola> aHypr =
    new Geom2d_Hyperbola(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 3.0, 2.0);
  Geom2dAdaptor_Curve anAdaptor(aHypr);

  Geom2dGridEval_Curve anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Hyperbola);

  NCollection_Array1<double> aParams = CreateUniformParams(-2.0, 2.0, 11);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aExpected = aHypr->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, ParabolaDispatch)
{
  occ::handle<Geom2d_Parabola> aParab =
    new Geom2d_Parabola(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 1.0);
  Geom2dAdaptor_Curve anAdaptor(aParab);

  Geom2dGridEval_Curve anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Parabola);

  NCollection_Array1<double> aParams = CreateUniformParams(-2.0, 2.0, 11);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aExpected = aParab->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, BSplineDispatch)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();
  Geom2dAdaptor_Curve              anAdaptor(aCurve);

  Geom2dGridEval_Curve anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_BSplineCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 21);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 21; ++i)
  {
    gp_Pnt2d aExpected = aCurve->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, BezierCurveDispatch)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt2d(0, 0));
  aPoles.SetValue(2, gp_Pnt2d(1, 2));
  aPoles.SetValue(3, gp_Pnt2d(3, 2));
  aPoles.SetValue(4, gp_Pnt2d(4, 0));
  occ::handle<Geom2d_BezierCurve> aBezier = new Geom2d_BezierCurve(aPoles);
  Geom2dAdaptor_Curve             anAdaptor(aBezier);

  Geom2dGridEval_Curve anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_BezierCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aExpected = aBezier->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, OffsetCurveDispatch)
{
  occ::handle<Geom2d_Line>        aLine    = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));
  occ::handle<Geom2d_OffsetCurve> anOffset = new Geom2d_OffsetCurve(aLine, 1.0);

  Geom2dGridEval_Curve anEval(anOffset);
  EXPECT_EQ(anEval.GetType(), GeomAbs_OffsetCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 6; ++i)
  {
    gp_Pnt2d aExpected = anOffset->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, DirectHandleInit)
{
  occ::handle<Geom2d_Line> aGeomLine = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));

  Geom2dGridEval_Curve anEval(aGeomLine);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Line);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 10.0, 11);

  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aParams);
  EXPECT_EQ(aGrid.Size(), 11);
  EXPECT_NEAR(aGrid.Value(1).X(), 0.0, THE_TOLERANCE);
}

TEST(Geom2dGridEval_CurveTest, EmptyParams)
{
  occ::handle<Geom2d_Line> aGeomLine = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));
  Geom2dAdaptor_Curve      anAdaptor(aGeomLine);

  Geom2dGridEval_Curve anEval(anAdaptor);

  NCollection_Array1<double>   aEmptyParams;
  NCollection_Array1<gp_Pnt2d> aGrid = anEval.EvaluateGrid(aEmptyParams);
  EXPECT_TRUE(aGrid.IsEmpty());
}

TEST(Geom2dGridEval_CurveTest, UnifiedDerivativeD1)
{
  occ::handle<Geom2d_Circle> aGeomCircle =
    new Geom2d_Circle(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2.0);
  Geom2dAdaptor_Curve anAdaptor(aGeomCircle);

  Geom2dGridEval_Curve anEval(anAdaptor);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 2 * M_PI, 9);

  NCollection_Array1<Geom2dGridEval::CurveD1> aGrid = anEval.EvaluateGridD1(aParams);

  for (int i = 1; i <= 9; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1;
    aGeomCircle->D1(aParams.Value(i), aPnt, aD1);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, UnifiedDerivativeD2)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();
  Geom2dAdaptor_Curve              anAdaptor(aCurve);

  Geom2dGridEval_Curve anEval(anAdaptor);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<Geom2dGridEval::CurveD2> aGrid = anEval.EvaluateGridD2(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1, aD2;
    aCurve->D2(aParams.Value(i), aPnt, aD1, aD2);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, UnifiedDerivativeD3)
{
  occ::handle<Geom2d_BSplineCurve> aCurve = CreateSimpleBSpline2d();
  Geom2dAdaptor_Curve              anAdaptor(aCurve);

  Geom2dGridEval_Curve anEval(anAdaptor);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<Geom2dGridEval::CurveD3> aGrid = anEval.EvaluateGridD3(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1, aD2, aD3;
    aCurve->D3(aParams.Value(i), aPnt, aD1, aD2, aD3);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D3 - aD3).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_CurveTest, OffsetCurveDerivativeD3)
{
  occ::handle<Geom2d_Circle> aCircle =
    new Geom2d_Circle(gp_Ax22d(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 2.0);
  occ::handle<Geom2d_OffsetCurve> anOffset = new Geom2d_OffsetCurve(aCircle, 0.5);

  Geom2dGridEval_Curve anEval(anOffset);
  EXPECT_EQ(anEval.GetType(), GeomAbs_OffsetCurve);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 2 * M_PI, 9);

  NCollection_Array1<Geom2dGridEval::CurveD3> aGrid = anEval.EvaluateGridD3(aParams);

  for (int i = 1; i <= 9; ++i)
  {
    gp_Pnt2d aPnt;
    gp_Vec2d aD1, aD2, aD3;
    anOffset->D3(aParams.Value(i), aPnt, aD1, aD2, aD3);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D3 - aD3).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(Geom2dGridEval_BSplineCurveTest, ExtrapolationRunsMatchCurveEvaluation)
{
  // Degree 3 flat knots 0 1 2 3 3 4 5 5 6 7 8: the domain [3, 5] starts and ends with
  // spans of equal knots. Runs that start outside the domain and continue in the first or
  // last nonempty span share one span, so the grid may evaluate them through one cache.
  NCollection_Array1<gp_Pnt2d> aPoles(1, 7);
  for (int anIndex = 1; anIndex <= aPoles.Upper(); ++anIndex)
  {
    const double aX = static_cast<double>(anIndex);
    aPoles(anIndex) = gp_Pnt2d(aX, 2.0 * std::sin(aX));
  }
  NCollection_Array1<double> aKnots(1, 9);
  NCollection_Array1<int>    aMults(1, 9);
  for (int anIndex = 1; anIndex <= aKnots.Upper(); ++anIndex)
  {
    aKnots(anIndex) = static_cast<double>(anIndex - 1);
    aMults(anIndex) = 1;
  }
  aMults(4) = 2;
  aMults(6) = 2;
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3);

  const double aValues[] = {1.5, 2.5, 3.1, 3.2, 3.5, 3.9, 4.0, 4.5, 5.0, 5.5, 6.5, 2.0, 7.0};
  NCollection_Array1<double> aParams(1, static_cast<int>(std::size(aValues)));
  for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
  {
    aParams.ChangeAt(anIndex) = aValues[anIndex];
  }
  Geom2dGridEval_BSplineCurve                       anEval(aCurve);
  const NCollection_Array1<gp_Pnt2d>                aGrid   = anEval.EvaluateGrid(aParams);
  const NCollection_Array1<Geom2dGridEval::CurveD1> aGridD1 = anEval.EvaluateGridD1(aParams);
  ASSERT_EQ(aGrid.Size(), aParams.Size());
  ASSERT_EQ(aGridD1.Size(), aParams.Size());
  for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
  {
    const double              aParameter = aParams.At(anIndex);
    const Geom2d_Curve::ResD1 anExpected = aCurve->EvalD1(aParameter);
    EXPECT_LT(aGrid.At(anIndex).Distance(anExpected.Point), 1.0e-9) << "U=" << aParameter;
    EXPECT_LT(aGridD1.At(anIndex).Point.Distance(anExpected.Point), 1.0e-9) << "U=" << aParameter;
    EXPECT_LT((aGridD1.At(anIndex).D1 - anExpected.D1).Magnitude(), 1.0e-9) << "U=" << aParameter;
  }
}

TEST(Geom2dGridEval_CurveTest, AlternateCurveEvaluationMatchesScalarEvaluation)
{
  NCollection_Array1<gp_Pnt2d> aPoles(0, 1);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(1, 0);
  NCollection_Array1<double> aKnots(0, 1);
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = 1;
  NCollection_Array1<int> aMultiplicities(0, 1);
  aMultiplicities.Init(2);
  const occ::handle<Geom2dEval_RepCurveDesc::Full> aDescriptor = new Geom2dEval_RepCurveDesc::Full;
  aDescriptor->Representation = new Geom2d_Line(gp_Pnt2d(100, 20), gp_Dir2d(1, 0));
  const occ::handle<Geom2d_BezierCurve>  aBezier = new Geom2d_BezierCurve(aPoles);
  const occ::handle<Geom2d_BSplineCurve> aSpline =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMultiplicities, 1);
  const occ::handle<Geom2d_OffsetCurve> anOffset =
    new Geom2d_OffsetCurve(new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)), 0.5);
  aBezier->SetEvalRepresentation(aDescriptor);
  aSpline->SetEvalRepresentation(aDescriptor);
  anOffset->SetEvalRepresentation(aDescriptor);
  const std::array<occ::handle<Geom2d_Curve>, 3> aCurves{occ::handle<Geom2d_Curve>(aBezier.get()),
                                                         occ::handle<Geom2d_Curve>(aSpline.get()),
                                                         occ::handle<Geom2d_Curve>(anOffset.get())};
  NCollection_Array1<double>                     aParameters(-2, -1);
  aParameters.ChangeAt(0) = 0.25;
  aParameters.ChangeAt(1) = 0.75;
  for (const auto& aCurve : aCurves)
  {
    const Geom2dAdaptor_Curve  anAdaptor(aCurve);
    const Geom2dGridEval_Curve aGeometryEvaluator(aCurve), anAdaptorEvaluator(anAdaptor);
    const std::array<const Geom2dGridEval_Curve*, 2> anEvaluators{&aGeometryEvaluator,
                                                                  &anAdaptorEvaluator};
    for (const Geom2dGridEval_Curve* anEvaluator : anEvaluators)
    {
      const NCollection_Array1<Geom2dGridEval::CurveD3> aValues =
        anEvaluator->EvaluateGridD3(aParameters);
      ASSERT_EQ(aValues.Size(), aParameters.Size());
      for (size_t anIndex = 0; anIndex < aParameters.Size(); ++anIndex)
      {
        const Geom2d_Curve::ResD3 anExpected = aCurve->EvalD3(aParameters.At(anIndex));
        EXPECT_LE(aValues.At(anIndex).Point.Distance(anExpected.Point), 1.e-12);
        EXPECT_LE((aValues.At(anIndex).D1 - anExpected.D1).Magnitude(), 1.e-12);
        EXPECT_LE((aValues.At(anIndex).D2 - anExpected.D2).Magnitude(), 1.e-12);
        EXPECT_LE((aValues.At(anIndex).D3 - anExpected.D3).Magnitude(), 1.e-12);
      }
    }
  }
}

namespace
{
void checkRationalDN(const int theOrder)
{
  NCollection_Array1<gp_Pnt2d> aPoles(size_t{2});
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(1, 0);
  NCollection_Array1<double> aWeights(size_t{2});
  aWeights.ChangeAt(0) = 2;
  aWeights.ChangeAt(1) = 1;
  NCollection_Array1<double> aKnots(size_t{2});
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = 1;
  NCollection_Array1<int> aMults(size_t{2});
  aMults.Init(2);
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMults, 1);
  const Geom2dGridEval_BSplineCurve anEvaluator(aCurve);
  NCollection_Array1<double>        aParameters(-1, 1);
  aParameters.ChangeAt(0)                    = 0;
  aParameters.ChangeAt(1)                    = .3;
  aParameters.ChangeAt(2)                    = 1;
  const NCollection_Array1<gp_Vec2d> aValues = anEvaluator.EvaluateGridDN(aParameters, theOrder);
  ASSERT_EQ(aValues.Size(), aParameters.Size());
  for (size_t anIndex = 0; anIndex < aParameters.Size(); ++anIndex)
  {
    const double aU         = aParameters.At(anIndex);
    const double anExpected = theOrder == 1 ? 2 / std::pow(2 - aU, 2) : 12 / std::pow(2 - aU, 4);
    EXPECT_NEAR(aCurve->EvalDN(aU, theOrder).X(), anExpected, 1.e-12);
    EXPECT_NEAR(aValues.At(anIndex).X(), anExpected, 1.e-12);
  }
}

//==================================================================================================

occ::handle<Geom2d_BSplineCurve> makeCorner()
{
  NCollection_Array1<gp_Pnt2d> aPoles(size_t{5});
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(.25, 0);
  aPoles.ChangeAt(2) = gp_Pnt2d(.5, 0);
  aPoles.ChangeAt(3) = gp_Pnt2d(.75, 1);
  aPoles.ChangeAt(4) = gp_Pnt2d(1, 3);
  NCollection_Array1<double> aKnots(size_t{3});
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = .5;
  aKnots.ChangeAt(2) = 1;
  NCollection_Array1<int> aMults(size_t{3});
  aMults.Init(3);
  aMults.ChangeAt(1) = 2;
  return new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 2);
}
} // namespace

TEST(Geom2dGridEval_CurveTest, PolynomialHigherDerivativeControl)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = makeCorner();
  const Geom2dGridEval_BSplineCurve      anEvaluator(aCurve);
  NCollection_Array1<double>             aParameters(size_t{2});
  aParameters.ChangeAt(0)                    = .25;
  aParameters.ChangeAt(1)                    = .75;
  const NCollection_Array1<gp_Vec2d> aValues = anEvaluator.EvaluateGridDN(aParameters, 3);
  ASSERT_EQ(aValues.Size(), aParameters.Size());
  for (const gp_Vec2d& aValue : aValues)
  {
    EXPECT_EQ(aValue.SquareMagnitude(), 0);
  }
}

//==================================================================================================

TEST(Geom2dGridEval_CurveTest, RationalDNWithinDegree)
{
  checkRationalDN(1);
}

//==================================================================================================

TEST(Geom2dGridEval_CurveTest, RationalDNAboveDegree)
{
  checkRationalDN(3);
}

//==================================================================================================

TEST(Geom2dGridEval_CurveTest, DNUsesCorrectSpan)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = makeCorner();
  const Geom2dGridEval_BSplineCurve      anEvaluator(aCurve);
  NCollection_Array1<double>             aParameters(size_t{4});
  aParameters.ChangeAt(0)                    = .1;
  aParameters.ChangeAt(1)                    = .25;
  aParameters.ChangeAt(2)                    = .75;
  aParameters.ChangeAt(3)                    = .9;
  const NCollection_Array1<gp_Vec2d> aValues = anEvaluator.EvaluateGridDN(aParameters, 1);
  ASSERT_EQ(aValues.Size(), aParameters.Size());
  for (size_t anIndex = 0; anIndex < aParameters.Size(); ++anIndex)
  {
    EXPECT_NEAR((aValues.At(anIndex) - aCurve->EvalDN(aParameters.At(anIndex), 1)).Magnitude(),
                0,
                1.e-12);
  }
}

//==================================================================================================

TEST(Geom2dGridEval_CurveTest, Trimmed2dEndpointDerivative)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = makeCorner();
  const Geom2dAdaptor_Curve              anAdaptor(aCurve, 0, .5);
  const Geom2dGridEval_Curve             anEvaluator(anAdaptor);
  NCollection_Array1<double>             aParameters(size_t{2});
  aParameters.ChangeAt(0) = .25;
  aParameters.ChangeAt(1) = .5;
  const NCollection_Array1<Geom2dGridEval::CurveD1> aValues =
    anEvaluator.EvaluateGridD1(aParameters);
  ASSERT_EQ(aValues.Size(), aParameters.Size());
  for (size_t anIndex = 0; anIndex < aParameters.Size(); ++anIndex)
  {
    const Geom2d_Curve::ResD1 anExpected = anAdaptor.EvalD1(aParameters.At(anIndex));
    EXPECT_NEAR(aValues.At(anIndex).Point.Distance(anExpected.Point), 0, 1.e-12);
    EXPECT_NEAR((aValues.At(anIndex).D1 - anExpected.D1).Magnitude(), 0, 1.e-12);
  }
}

//==================================================================================================

TEST(Geom2dGridEval_CurveTest, TrimmedGeometryKeepsEndpointDerivatives)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = makeCorner();
  const occ::handle<Geom2d_Curve>        aTrim  = new Geom2d_TrimmedCurve(aCurve, 0, .5);
  const Geom2dAdaptor_Curve              anAdaptor(aTrim);
  const Geom2dGridEval_Curve             anEvaluator(aTrim);
  NCollection_Array1<double>             aParams(-2, -1);
  aParams.ChangeAt(0)                                       = .25;
  aParams.ChangeAt(1)                                       = .5;
  const NCollection_Array1<Geom2dGridEval::CurveD3> aValues = anEvaluator.EvaluateGridD3(aParams);
  const NCollection_Array1<gp_Vec2d> aDerivatives = anEvaluator.EvaluateGridDN(aParams, 1);
  ASSERT_EQ(aValues.Size(), aParams.Size());
  ASSERT_EQ(aDerivatives.Size(), aParams.Size());
  for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
  {
    const Geom2d_Curve::ResD3 anExpected = anAdaptor.EvalD3(aParams.At(anIndex));
    EXPECT_NEAR(aValues.At(anIndex).Point.Distance(anExpected.Point), 0, 1.e-12);
    EXPECT_NEAR((aValues.At(anIndex).D1 - anExpected.D1).Magnitude(), 0, 1.e-12);
    EXPECT_NEAR((aValues.At(anIndex).D2 - anExpected.D2).Magnitude(), 0, 1.e-12);
    EXPECT_NEAR((aValues.At(anIndex).D3 - anExpected.D3).Magnitude(), 0, 1.e-12);
    EXPECT_NEAR((aDerivatives.At(anIndex) - anExpected.D1).Magnitude(), 0, 1.e-12);
  }
}

//==================================================================================================

TEST(Geom2dGridEval_BSplineCurveTest, ClampedEndpointsMatchPolesWithCachedSpan)
{
  const gp_Pnt2d                     aPoleValues[]   = {gp_Pnt2d(9.0e15, 2.5e16),
                                                        gp_Pnt2d(-1.0e16, 3.5e16),
                                                        gp_Pnt2d(2.0e16, 1.5e16),
                                                        gp_Pnt2d(0.75, -1.1)};
  const double                       aKnotValues[]   = {0.0, 1.0};
  const int                          aMultValues[]   = {4, 4};
  const double                       aWeightValues[] = {0.5, 1.0, 1.5, 0.75};
  const NCollection_Array1<gp_Pnt2d> aPoles(aPoleValues[0], 1, 4);
  const NCollection_Array1<double>   aKnots(aKnotValues[0], 1, 2);
  const NCollection_Array1<int>      aMults(aMultValues[0], 1, 2);
  const NCollection_Array1<double>   aWeights(aWeightValues[0], 1, 4);
  const NCollection_Array1<double>   aParams = CreateUniformParams(0.0, 1.0, 9);
  for (const bool isRational : {false, true})
  {
    const occ::handle<Geom2d_BSplineCurve> aCurve =
      isRational ? new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMults, 3)
                 : new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3);
    const Geom2dGridEval_BSplineCurve                 anEvaluator(aCurve);
    const NCollection_Array1<gp_Pnt2d>                aPoints = anEvaluator.EvaluateGrid(aParams);
    const NCollection_Array1<Geom2dGridEval::CurveD1> aD1     = anEvaluator.EvaluateGridD1(aParams);
    const NCollection_Array1<Geom2dGridEval::CurveD2> aD2     = anEvaluator.EvaluateGridD2(aParams);
    const NCollection_Array1<Geom2dGridEval::CurveD3> aD3     = anEvaluator.EvaluateGridD3(aParams);
    EXPECT_EQ(aPoints.First().Distance(aPoles.First()), 0.0);
    EXPECT_EQ(aPoints.Last().Distance(aPoles.Last()), 0.0);
    EXPECT_EQ(aD1.Last().Point.Distance(aPoles.Last()), 0.0);
    EXPECT_EQ(aD2.Last().Point.Distance(aPoles.Last()), 0.0);
    EXPECT_EQ(aD3.Last().Point.Distance(aPoles.Last()), 0.0);
    EXPECT_EQ((aD1.Last().D1 - aCurve->EvalD1(1.0).D1).SquareMagnitude(), 0.0);
    EXPECT_EQ((aD2.Last().D2 - aCurve->EvalD2(1.0).D2).SquareMagnitude(), 0.0);
    EXPECT_EQ((aD3.Last().D3 - aCurve->EvalD3(1.0).D3).SquareMagnitude(), 0.0);
  }
}

//==================================================================================================

TEST(Geom2dGridEval_BSplineCurveTest, PeriodicSeamMatchesScalarEvaluation)
{
  const gp_Pnt2d                         aPoleValues[]   = {gp_Pnt2d(-1.1, 1.3),
                                                            gp_Pnt2d(0.5, 0.875),
                                                            gp_Pnt2d(1.5, 2.375),
                                                            gp_Pnt2d(3.75, 4.25),
                                                            gp_Pnt2d(2.125, -1.375),
                                                            gp_Pnt2d(-1.25, -2.25)};
  const double                           aKnotValues[]   = {0.0, 0.25, 0.75, 1.0};
  const int                              aMultValues[]   = {2, 2, 2, 2};
  const double                           aWeightValues[] = {1.0, 0.5, 1.0, 0.5, 1.0, 0.5};
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(NCollection_Array1<gp_Pnt2d>(aPoleValues[0], 1, 6),
                            NCollection_Array1<double>(aWeightValues[0], 1, 6),
                            NCollection_Array1<double>(aKnotValues[0], 1, 4),
                            NCollection_Array1<int>(aMultValues[0], 1, 4),
                            2,
                            true);
  const Geom2dGridEval_BSplineCurve                 anEvaluator(aCurve);
  const NCollection_Array1<double>                  aParams = CreateUniformParams(-1.0, 2.0, 49);
  const NCollection_Array1<gp_Pnt2d>                aPoints = anEvaluator.EvaluateGrid(aParams);
  const NCollection_Array1<Geom2dGridEval::CurveD3> aD3     = anEvaluator.EvaluateGridD3(aParams);
  const NCollection_Array1<gp_Vec2d>                aDN = anEvaluator.EvaluateGridDN(aParams, 5);
  for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
  {
    const double aParam = aParams.At(anIndex);
    EXPECT_NEAR((aDN.At(anIndex) - aCurve->EvalDN(aParam, 5)).Magnitude(), 0.0, 1.e-6);
    if (anIndex % 16 == 0)
    {
      const Geom2d_Curve::ResD3 anExpected = aCurve->EvalD3(aParam);
      EXPECT_EQ(aPoints.At(anIndex).Distance(anExpected.Point), 0.0);
      EXPECT_EQ((aD3.At(anIndex).D1 - anExpected.D1).SquareMagnitude(), 0.0);
      EXPECT_EQ((aD3.At(anIndex).D2 - anExpected.D2).SquareMagnitude(), 0.0);
      EXPECT_EQ((aD3.At(anIndex).D3 - anExpected.D3).SquareMagnitude(), 0.0);
    }
  }
}

//==================================================================================================

TEST(Geom2dGridEval_BSplineCurveTest, ActiveAlternateRepresentationMatchesScalarEvaluation)
{
  const occ::handle<Geom2d_BSplineCurve>           aCurve = makeCorner();
  const Geom2dGridEval_BSplineCurve                anEvaluator(aCurve);
  const Geom2dGridEval_Curve                       aFacade(aCurve);
  const gp_Pnt2d                                   aPoleValues[]   = {gp_Pnt2d(1.0, 1.0),
                                                                      gp_Pnt2d(2.0, -4.0),
                                                                      gp_Pnt2d(3.0, 5.0),
                                                                      gp_Pnt2d(4.0, -2.0),
                                                                      gp_Pnt2d(5.0, 4.0)};
  const double                                     aWeightValues[] = {1.0, 1.5, 0.5, 0.75, 1.0};
  const NCollection_Array1<gp_Pnt2d>               aPoles(aPoleValues[0], 1, 5);
  const NCollection_Array1<double>                 aWeights(aWeightValues[0], 1, 5);
  const occ::handle<Geom2dEval_RepCurveDesc::Full> aDescriptor = new Geom2dEval_RepCurveDesc::Full;
  aDescriptor->Representation = new Geom2d_BezierCurve(aPoles, aWeights);
  aCurve->SetEvalRepresentation(aDescriptor);

  const double                       aParamValues[] = {0.75, 0.0, 0.2, 0.5, 1.0, 0.2};
  const NCollection_Array1<double>   aParams(aParamValues[0], -2, 3);
  const NCollection_Array1<gp_Pnt2d> aPoints            = anEvaluator.EvaluateGrid(aParams);
  const NCollection_Array1<Geom2dGridEval::CurveD1> aD1 = anEvaluator.EvaluateGridD1(aParams);
  const NCollection_Array1<Geom2dGridEval::CurveD2> aD2 = anEvaluator.EvaluateGridD2(aParams);
  const NCollection_Array1<Geom2dGridEval::CurveD3> aD3 = anEvaluator.EvaluateGridD3(aParams);
  const NCollection_Array1<gp_Vec2d>                aDN = anEvaluator.EvaluateGridDN(aParams, 5);
  const NCollection_Array1<gp_Vec2d>                aFacadeDN = aFacade.EvaluateGridDN(aParams, 5);
  for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
  {
    const double aParam = aParams.At(anIndex);
    EXPECT_EQ(aPoints.At(anIndex).Distance(aCurve->EvalD0(aParam)), 0.0);
    EXPECT_EQ((aD1.At(anIndex).D1 - aCurve->EvalD1(aParam).D1).SquareMagnitude(), 0.0);
    EXPECT_EQ((aD2.At(anIndex).D2 - aCurve->EvalD2(aParam).D2).SquareMagnitude(), 0.0);
    EXPECT_EQ((aD3.At(anIndex).D3 - aCurve->EvalD3(aParam).D3).SquareMagnitude(), 0.0);
    const gp_Vec2d anExpected = aCurve->EvalDN(aParam, 5);
    EXPECT_EQ((aDN.At(anIndex) - anExpected).SquareMagnitude(), 0.0);
    EXPECT_EQ((aFacadeDN.At(anIndex) - anExpected).SquareMagnitude(), 0.0);
  }
  const occ::handle<Geom2dEval_RepCurveDesc::DerivBounded> aBounded =
    new Geom2dEval_RepCurveDesc::DerivBounded;
  aBounded->Representation = aDescriptor->Representation;
  aBounded->MaxDerivOrder  = 1;
  aCurve->SetEvalRepresentation(aBounded);
  EXPECT_EQ(anEvaluator.EvaluateGrid(aParams).At(0).Distance(aCurve->EvalD0(aParams.At(0))), 0.0);
  EXPECT_EQ(
    anEvaluator.EvaluateGridD2(aParams).At(0).Point.Distance(aCurve->EvalD2(aParams.At(0)).Point),
    0.0);
  EXPECT_EQ((anEvaluator.EvaluateGridDN(aParams, 5).At(0) - aCurve->EvalDN(aParams.At(0), 5))
              .SquareMagnitude(),
            0.0);
  aCurve->ClearEvalRepresentation();
  EXPECT_EQ(anEvaluator.EvaluateGrid(aParams).At(0).Distance(aCurve->EvalD0(aParams.At(0))), 0.0);
}

TEST(Geom2dGridEval_CurveTest, TrimmedBSplineDerivativeSides)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 5);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(0.25, 0);
  aPoles.ChangeAt(2) = gp_Pnt2d(0.5, 0);
  aPoles.ChangeAt(3) = gp_Pnt2d(0.75, 1);
  aPoles.ChangeAt(4) = gp_Pnt2d(1, 3);
  NCollection_Array1<double> aKnots(1, 3);
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = 0.5;
  aKnots.ChangeAt(2) = 1;
  NCollection_Array1<int> aMultiplicities(1, 3);
  aMultiplicities.ChangeAt(0) = 3;
  aMultiplicities.ChangeAt(1) = 2;
  aMultiplicities.ChangeAt(2) = 3;
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMultiplicities, 2);
  for (const bool aIsRight : {false, true})
  {
    const double                      aFirst = aIsRight ? 0.5 : 0.0;
    const double                      aLast  = aIsRight ? 1.0 : 0.5;
    const Geom2dAdaptor_Curve         anAdaptor(aCurve, aFirst, aLast);
    const Geom2dGridEval_Curve        anEvaluator(anAdaptor);
    const Geom2dGridEval_BSplineCurve aNative(aCurve, aFirst, aLast);
    const Geom2dGridEval_Curve        aWrapped(
      occ::handle<Geom2d_Curve>(new Geom2d_TrimmedCurve(aCurve, aFirst, aLast)));
    EXPECT_EQ(aNative.Geometry(), aCurve);
    NCollection_Array1<double> aParameters(-2, 2);
    aParameters.ChangeAt(0)    = aLast;
    aParameters.ChangeAt(1)    = aFirst + (aLast - aFirst) * 0.25;
    aParameters.ChangeAt(2)    = aFirst;
    aParameters.ChangeAt(3)    = aFirst + (aLast - aFirst) * 0.75;
    aParameters.ChangeAt(4)    = aLast;
    const auto aResults        = anEvaluator.EvaluateGridD3(aParameters);
    const auto aNativeResults  = aNative.EvaluateGridD3(aParameters);
    const auto aWrappedResults = aWrapped.EvaluateGridD3(aParameters);
    const auto aPoints         = anEvaluator.EvaluateGrid(aParameters);
    const auto aD1             = anEvaluator.EvaluateGridD1(aParameters);
    const auto aD2             = anEvaluator.EvaluateGridD2(aParameters);
    const auto aDN             = anEvaluator.EvaluateGridDN(aParameters, 1);
    for (size_t anIndex = 0; anIndex < aParameters.Size(); ++anIndex)
    {
      const auto anExpected = anAdaptor.EvalD3(aParameters.At(anIndex));
      EXPECT_NEAR(aPoints.At(anIndex).Distance(anExpected.Point), 0.0, 1.e-10);
      EXPECT_NEAR((aD1.At(anIndex).D1 - anExpected.D1).Magnitude(), 0.0, 1.e-10);
      EXPECT_NEAR((aD2.At(anIndex).D2 - anExpected.D2).Magnitude(), 0.0, 1.e-10);
      EXPECT_NEAR((aDN.At(anIndex) - anExpected.D1).Magnitude(), 0.0, 1.e-10);
      for (const auto* aResultPointer :
           {&aResults.At(anIndex), &aNativeResults.At(anIndex), &aWrappedResults.At(anIndex)})
      {
        const auto& aResult = *aResultPointer;
        EXPECT_NEAR(aResult.Point.Distance(anExpected.Point), 0.0, 1.e-10);
        EXPECT_NEAR((aResult.D1 - anExpected.D1).Magnitude(), 0.0, 1.e-10);
        EXPECT_NEAR((aResult.D2 - anExpected.D2).Magnitude(), 0.0, 1.e-10);
        EXPECT_NEAR((aResult.D3 - anExpected.D3).Magnitude(), 0.0, 1.e-10);
      }
    }
  }
}

TEST(Geom2dGridEval_CurveTest, RationalDerivativeAbovePolynomialDegree)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(1, 0);
  NCollection_Array1<double> aWeights(1, 2);
  aWeights.ChangeAt(0) = 2;
  aWeights.ChangeAt(1) = 1;
  NCollection_Array1<double> aKnots(1, 2);
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = 1;
  NCollection_Array1<int> aMultiplicities(1, 2);
  aMultiplicities.Init(2);
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMultiplicities, 1);
  const Geom2dGridEval_BSplineCurve anEvaluator(aCurve);
  NCollection_Array1<double>        aParameters(-1, 1);
  aParameters.ChangeAt(0) = 1;
  aParameters.ChangeAt(1) = 0.3;
  aParameters.ChangeAt(2) = 0;
  const auto aResults     = anEvaluator.EvaluateGridDN(aParameters, 3);
  for (size_t anIndex = 0; anIndex < aParameters.Size(); ++anIndex)
  {
    EXPECT_NEAR(aResults.At(anIndex).X(), 12 / std::pow(2 - aParameters.At(anIndex), 4), 1.e-10);
  }
}

TEST(Geom2dGridEval_CurveTest, PeriodicRationalTrimmedSeams)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 8);
  NCollection_Array1<double>   aWeights(1, 8);
  for (size_t anIndex = 0; anIndex < aPoles.Size(); ++anIndex)
  {
    const double anAngle       = 2.0 * M_PI * anIndex / aPoles.Size();
    aPoles.ChangeAt(anIndex)   = gp_Pnt2d(std::cos(anAngle), std::sin(anAngle));
    aWeights.ChangeAt(anIndex) = anIndex % 2 == 0 ? 1.0 : 0.7;
  }
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMultiplicities(1, 5);
  for (size_t anIndex = 0; anIndex < aKnots.Size(); ++anIndex)
  {
    aKnots.ChangeAt(anIndex) = double(anIndex);
  }
  aMultiplicities.Init(2);
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMultiplicities, 2, true);
  for (const double aFirst : {-4.0, 0.0, 4.0})
  {
    const double               aLast = aFirst + 4.0;
    const Geom2dAdaptor_Curve  anAdaptor(aCurve, aFirst, aLast);
    const Geom2dGridEval_Curve anEvaluator(anAdaptor);
    NCollection_Array1<double> aParameters(-3, 2);
    aParameters.ChangeAt(0) = aLast;
    aParameters.ChangeAt(1) = aFirst + 2.4;
    aParameters.ChangeAt(2) = aFirst;
    aParameters.ChangeAt(3) = aFirst + 0.3;
    aParameters.ChangeAt(4) = aLast;
    aParameters.ChangeAt(5) = aFirst;
    const auto aResults     = anEvaluator.EvaluateGridD3(aParameters);
    const auto aDN          = anEvaluator.EvaluateGridDN(aParameters, 3);
    for (size_t anIndex = 0; anIndex < aParameters.Size(); ++anIndex)
    {
      const auto  anExpected = anAdaptor.EvalD3(aParameters.At(anIndex));
      const auto& aResult    = aResults.At(anIndex);
      EXPECT_NEAR(aResult.Point.Distance(anExpected.Point), 0.0, 1.e-10);
      EXPECT_NEAR((aResult.D1 - anExpected.D1).Magnitude(), 0.0, 1.e-10);
      EXPECT_NEAR((aResult.D2 - anExpected.D2).Magnitude(), 0.0, 1.e-10);
      EXPECT_NEAR((aResult.D3 - anExpected.D3).Magnitude(), 0.0, 1.e-10);
      EXPECT_NEAR((aDN.At(anIndex) - anExpected.D3).Magnitude(), 0.0, 1.e-10);
    }
  }
}
