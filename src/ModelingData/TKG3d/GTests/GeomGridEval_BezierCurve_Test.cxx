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

#include <gtest/gtest.h>

#include <Geom_BezierCurve.hxx>
#include <Geom_Circle.hxx>
#include <GeomEval_RepCurveDesc.hxx>
#include <gp_Ax2.hxx>
#include <GeomGridEval_BezierCurve.hxx>
#include <gp_Pnt.hxx>
#include <NCollection_Array1.hxx>

#include <algorithm>
#include <cmath>

namespace
{
const double THE_TOLERANCE = 1e-10;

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
} // namespace

TEST(GeomGridEval_BezierCurveTest, BasicEvaluation)
{
  // Create a cubic Bezier curve
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 2, 0));
  aPoles.SetValue(3, gp_Pnt(3, 2, 0));
  aPoles.SetValue(4, gp_Pnt(4, 0, 0));

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles);

  GeomGridEval_BezierCurve anEval(aBezier);
  EXPECT_FALSE(anEval.Geometry().IsNull());

  // Test at 0, 0.5, 1
  NCollection_Array1<double> aParams(1, 3);
  aParams.SetValue(1, 0.0);
  aParams.SetValue(2, 0.5);
  aParams.SetValue(3, 1.0);

  NCollection_Array1<gp_Pnt> aGrid = anEval.EvaluateGrid(aParams);
  EXPECT_EQ(aGrid.Size(), 3);

  // Verify points
  for (int i = 1; i <= 3; ++i)
  {
    gp_Pnt aExpected = aBezier->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, DerivativeD1)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 2, 0));
  aPoles.SetValue(3, gp_Pnt(3, 2, 0));
  aPoles.SetValue(4, gp_Pnt(4, 0, 0));

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array1<GeomGridEval::CurveD1> aGrid = anEval.EvaluateGridD1(aParams);

  for (int i = 1; i <= 5; ++i)
  {
    gp_Pnt aPnt;
    gp_Vec aD1;
    aBezier->D1(aParams.Value(i), aPnt, aD1);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, DerivativeD2)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 2, 0));
  aPoles.SetValue(3, gp_Pnt(3, 2, 0));
  aPoles.SetValue(4, gp_Pnt(4, 0, 0));

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array1<GeomGridEval::CurveD2> aGrid = anEval.EvaluateGridD2(aParams);

  for (int i = 1; i <= 5; ++i)
  {
    gp_Pnt aPnt;
    gp_Vec aD1, aD2;
    aBezier->D2(aParams.Value(i), aPnt, aD1, aD2);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, DerivativeD3)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 2, 0));
  aPoles.SetValue(3, gp_Pnt(3, 2, 0));
  aPoles.SetValue(4, gp_Pnt(4, 0, 0));

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array1<GeomGridEval::CurveD3> aGrid = anEval.EvaluateGridD3(aParams);

  for (int i = 1; i <= 5; ++i)
  {
    gp_Pnt aPnt;
    gp_Vec aD1, aD2, aD3;
    aBezier->D3(aParams.Value(i), aPnt, aD1, aD2, aD3);
    EXPECT_NEAR(aGrid.Value(i).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D1 - aD1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D2 - aD2).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aGrid.Value(i).D3 - aD3).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, RationalEvaluation)
{
  // Rational Bezier curve (quarter circle)
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  NCollection_Array1<double> aWeights(1, 3);

  aPoles.SetValue(1, gp_Pnt(1, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 1, 0));
  aPoles.SetValue(3, gp_Pnt(0, 1, 0));

  aWeights.SetValue(1, 1.0);
  aWeights.SetValue(2, 1.0 / std::sqrt(2.0));
  aWeights.SetValue(3, 1.0);

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles, aWeights);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array1<gp_Pnt> aGrid = anEval.EvaluateGrid(aParams);

  for (int i = 1; i <= 11; ++i)
  {
    gp_Pnt aExpected = aBezier->Value(aParams.Value(i));
    EXPECT_NEAR(aGrid.Value(i).Distance(aExpected), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, DerivativeDN_Order1)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 2, 0));
  aPoles.SetValue(3, gp_Pnt(3, 2, 0));
  aPoles.SetValue(4, gp_Pnt(4, 0, 0));

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array1<gp_Vec> aGrid = anEval.EvaluateGridDN(aParams, 1);

  for (int i = 1; i <= 5; ++i)
  {
    gp_Vec aExpected = aBezier->DN(aParams.Value(i), 1);
    EXPECT_NEAR((aGrid.Value(i) - aExpected).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, DerivativeDN_Order2)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 2, 0));
  aPoles.SetValue(3, gp_Pnt(3, 2, 0));
  aPoles.SetValue(4, gp_Pnt(4, 0, 0));

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array1<gp_Vec> aGrid = anEval.EvaluateGridDN(aParams, 2);

  for (int i = 1; i <= 5; ++i)
  {
    gp_Vec aExpected = aBezier->DN(aParams.Value(i), 2);
    EXPECT_NEAR((aGrid.Value(i) - aExpected).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, DerivativeDN_Order3)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 2, 0));
  aPoles.SetValue(3, gp_Pnt(3, 2, 0));
  aPoles.SetValue(4, gp_Pnt(4, 0, 0));

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array1<gp_Vec> aGrid = anEval.EvaluateGridDN(aParams, 3);

  for (int i = 1; i <= 5; ++i)
  {
    gp_Vec aExpected = aBezier->DN(aParams.Value(i), 3);
    EXPECT_NEAR((aGrid.Value(i) - aExpected).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, DerivativeDN_BeyondDegree)
{
  // Cubic Bezier (degree 3), test DN for N > 3 should return zero vectors
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 2, 0));
  aPoles.SetValue(3, gp_Pnt(3, 2, 0));
  aPoles.SetValue(4, gp_Pnt(4, 0, 0));

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 5);

  // 4th derivative of cubic Bezier should be zero
  NCollection_Array1<gp_Vec> aGrid = anEval.EvaluateGridDN(aParams, 4);

  for (int i = 1; i <= 5; ++i)
  {
    EXPECT_NEAR(aGrid.Value(i).Magnitude(), 0.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_BezierCurveTest, DerivativeDN_RationalCurve)
{
  // Rational Bezier curve (quarter circle)
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  NCollection_Array1<double> aWeights(1, 3);

  aPoles.SetValue(1, gp_Pnt(1, 0, 0));
  aPoles.SetValue(2, gp_Pnt(1, 1, 0));
  aPoles.SetValue(3, gp_Pnt(0, 1, 0));

  aWeights.SetValue(1, 1.0);
  aWeights.SetValue(2, 1.0 / std::sqrt(2.0));
  aWeights.SetValue(3, 1.0);

  occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles, aWeights);
  GeomGridEval_BezierCurve      anEval(aBezier);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 11);

  // Test DN for orders 1, 2
  for (int aOrder = 1; aOrder <= 2; ++aOrder)
  {
    NCollection_Array1<gp_Vec> aGrid = anEval.EvaluateGridDN(aParams, aOrder);

    for (int i = 1; i <= 11; ++i)
    {
      gp_Vec aExpected = aBezier->DN(aParams.Value(i), aOrder);
      EXPECT_NEAR((aGrid.Value(i) - aExpected).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_BezierCurveTest, RationalDerivativeAboveDegree)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 2);
  aPoles.ChangeAt(0) = gp_Pnt(0, 0, 0);
  aPoles.ChangeAt(1) = gp_Pnt(1, 0, 0);
  NCollection_Array1<double> aWeights(1, 2);
  aWeights.ChangeAt(0)                       = 2.0;
  aWeights.ChangeAt(1)                       = 1.0;
  const occ::handle<Geom_BezierCurve> aCurve = new Geom_BezierCurve(aPoles, aWeights);
  const GeomGridEval_BezierCurve      anEval(aCurve);
  NCollection_Array1<double>          aParams(-1, 1);
  aParams.ChangeAt(0)                                 = 0.0;
  aParams.ChangeAt(1)                                 = 0.25;
  aParams.ChangeAt(2)                                 = 1.0;
  const NCollection_Array1<GeomGridEval::CurveD1> aD1 = anEval.EvaluateGridD1(aParams);
  const NCollection_Array1<GeomGridEval::CurveD2> aD2 = anEval.EvaluateGridD2(aParams);
  const NCollection_Array1<GeomGridEval::CurveD3> aD3 = anEval.EvaluateGridD3(aParams);
  for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
  {
    const Geom_Curve::ResD3 anExpected = aCurve->EvalD3(aParams.At(anIndex));
    EXPECT_NEAR(aD1.At(anIndex).Point.Distance(anExpected.Point), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aD1.At(anIndex).D1 - anExpected.D1).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aD2.At(anIndex).D2 - anExpected.D2).Magnitude(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR((aD3.At(anIndex).D3 - anExpected.D3).Magnitude(), 0.0, THE_TOLERANCE);
  }
  for (int anOrder = 2; anOrder <= 4; ++anOrder)
  {
    const NCollection_Array1<gp_Vec> aValues = anEval.EvaluateGridDN(aParams, anOrder);
    ASSERT_EQ(aValues.Size(), aParams.Size());
    for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
    {
      const gp_Vec anExpected = aCurve->EvalDN(aParams.At(anIndex), anOrder);
      const double aFactorial = anOrder == 2 ? 2.0 : (anOrder == 3 ? 6.0 : 24.0);
      const double anAnalytic = 2.0 * aFactorial / std::pow(2.0 - aParams.At(anIndex), anOrder + 1);
      EXPECT_NEAR(anExpected.X(), anAnalytic, THE_TOLERANCE);
      EXPECT_NEAR((aValues.At(anIndex) - anExpected).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_BezierCurveTest, AlternateEvaluation)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 2);
  aPoles.ChangeAt(0)                         = gp_Pnt(0, 0, 0);
  aPoles.ChangeAt(1)                         = gp_Pnt(1, 0, 0);
  const occ::handle<Geom_BezierCurve> aCurve = new Geom_BezierCurve(aPoles);
  NCollection_Array1<double>          aParams(-1, 1);
  aParams.ChangeAt(0) = 0.0;
  aParams.ChangeAt(1) = 0.25;
  aParams.ChangeAt(2) = 1.0;
  for (int aKind = 0; aKind < 3; ++aKind)
  {
    occ::handle<GeomEval_RepCurveDesc::Base> aDescriptor;
    if (aKind == 0)
    {
      aDescriptor = new GeomEval_RepCurveDesc::Full;
    }
    else if (aKind == 1)
    {
      const occ::handle<GeomEval_RepCurveDesc::DerivBounded> aBounded =
        new GeomEval_RepCurveDesc::DerivBounded;
      aBounded->MaxDerivOrder = 1;
      aDescriptor             = aBounded;
    }
    else
    {
      const occ::handle<GeomEval_RepCurveDesc::Mapped> aMapped = new GeomEval_RepCurveDesc::Mapped;
      aMapped->MaxDerivOrder                                   = 2;
      aMapped->Domain          = GeomEval_RepCurveDesc::Domain1d{0.1, 0.9};
      aMapped->ParamMap.Scale  = 2.0;
      aMapped->ParamMap.Offset = 0.5;
      aDescriptor              = aMapped;
    }
    aDescriptor->Representation =
      new Geom_Circle(gp_Ax2(gp_Pnt(100, 20, 30), gp_Dir(0, 0, 1)), 2.0);
    aCurve->SetEvalRepresentation(aDescriptor);
    const GeomGridEval_BezierCurve                  anEval(aCurve);
    const NCollection_Array1<gp_Pnt>                aD0 = anEval.EvaluateGrid(aParams);
    const NCollection_Array1<GeomGridEval::CurveD1> aD1 = anEval.EvaluateGridD1(aParams);
    const NCollection_Array1<GeomGridEval::CurveD2> aD2 = anEval.EvaluateGridD2(aParams);
    const NCollection_Array1<GeomGridEval::CurveD3> aD3 = anEval.EvaluateGridD3(aParams);
    for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
    {
      const double            aU           = aParams.At(anIndex);
      const Geom_Curve::ResD1 anExpectedD1 = aCurve->EvalD1(aU);
      const Geom_Curve::ResD2 anExpectedD2 = aCurve->EvalD2(aU);
      const Geom_Curve::ResD3 anExpectedD3 = aCurve->EvalD3(aU);
      SCOPED_TRACE(::testing::Message() << "kind=" << aKind << " U=" << aU);
      EXPECT_NEAR(aD0.At(anIndex).Distance(aCurve->EvalD0(aU)), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aD1.At(anIndex).Point.Distance(anExpectedD1.Point), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aD1.At(anIndex).D1 - anExpectedD1.D1).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aD2.At(anIndex).Point.Distance(anExpectedD2.Point), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aD2.At(anIndex).D1 - anExpectedD2.D1).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aD2.At(anIndex).D2 - anExpectedD2.D2).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aD3.At(anIndex).Point.Distance(anExpectedD3.Point), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aD3.At(anIndex).D1 - anExpectedD3.D1).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aD3.At(anIndex).D2 - anExpectedD3.D2).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aD3.At(anIndex).D3 - anExpectedD3.D3).Magnitude(), 0.0, THE_TOLERANCE);
    }
    for (int anOrder = 1; anOrder <= 4; ++anOrder)
    {
      const NCollection_Array1<gp_Vec> aDN = anEval.EvaluateGridDN(aParams, anOrder);
      for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
      {
        EXPECT_NEAR((aDN.At(anIndex) - aCurve->EvalDN(aParams.At(anIndex), anOrder)).Magnitude(),
                    0.0,
                    THE_TOLERANCE);
      }
    }
  }
}

TEST(GeomGridEval_BezierCurveTest, ClampedEndpointsMatchPoles)
{
  const gp_Pnt aPoleValues[]   = {gp_Pnt(9.0e15, 2.5e16, -1.5e16),
                                  gp_Pnt(-1.0e16, 3.5e16, 2.0e16),
                                  gp_Pnt(2.0e16, 1.5e16, 1.0e16),
                                  gp_Pnt(0.75, -1.1, 0.125)};
  const double aWeightValues[] = {0.5, 1.0, 1.5, 0.75};
  for (const bool isRational : {false, true})
  {
    for (const bool isReversed : {false, true})
    {
      NCollection_Array1<gp_Pnt> aPoles(1, 4);
      NCollection_Array1<double> aWeights(1, 4);
      for (size_t anIndex = 0; anIndex < aPoles.Size(); ++anIndex)
      {
        const size_t aSource       = isReversed ? 3 - anIndex : anIndex;
        aPoles.ChangeAt(anIndex)   = aPoleValues[aSource];
        aWeights.ChangeAt(anIndex) = aWeightValues[aSource];
      }
      const occ::handle<Geom_BezierCurve> aCurve =
        isRational ? new Geom_BezierCurve(aPoles, aWeights) : new Geom_BezierCurve(aPoles);
      const GeomGridEval_BezierCurve anEval(aCurve);
      for (const bool isDescending : {false, true})
      {
        NCollection_Array1<double> aParams(-4, 4);
        for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
        {
          aParams.ChangeAt(anIndex) = double(isDescending ? 8 - anIndex : anIndex) / 8.0;
        }
        const NCollection_Array1<gp_Pnt>                aD0 = anEval.EvaluateGrid(aParams);
        const NCollection_Array1<GeomGridEval::CurveD1> aD1 = anEval.EvaluateGridD1(aParams);
        const NCollection_Array1<GeomGridEval::CurveD2> aD2 = anEval.EvaluateGridD2(aParams);
        const NCollection_Array1<GeomGridEval::CurveD3> aD3 = anEval.EvaluateGridD3(aParams);
        for (const size_t anIndex : {size_t(0), size_t(8)})
        {
          const double  aU         = aParams.At(anIndex);
          const gp_Pnt& anExpected = aU == 0.0 ? aPoles.First() : aPoles.Last();
          SCOPED_TRACE(::testing::Message()
                       << "rational=" << isRational << " reversed=" << isReversed
                       << " descending=" << isDescending << " U=" << aU);
          EXPECT_EQ(aD0.At(anIndex).Distance(anExpected), 0.0);
          EXPECT_EQ(aD1.At(anIndex).Point.Distance(anExpected), 0.0);
          EXPECT_EQ(aD2.At(anIndex).Point.Distance(anExpected), 0.0);
          EXPECT_EQ(aD3.At(anIndex).Point.Distance(anExpected), 0.0);
          const Geom_Curve::ResD1 aScalarD1 = aCurve->EvalD1(aU);
          const Geom_Curve::ResD2 aScalarD2 = aCurve->EvalD2(aU);
          const Geom_Curve::ResD3 aScalarD3 = aCurve->EvalD3(aU);
          EXPECT_EQ((aD1.At(anIndex).D1 - aScalarD1.D1).SquareMagnitude(), 0.0);
          EXPECT_EQ((aD2.At(anIndex).D1 - aScalarD2.D1).SquareMagnitude(), 0.0);
          EXPECT_EQ((aD2.At(anIndex).D2 - aScalarD2.D2).SquareMagnitude(), 0.0);
          EXPECT_EQ((aD3.At(anIndex).D1 - aScalarD3.D1).SquareMagnitude(), 0.0);
          EXPECT_EQ((aD3.At(anIndex).D2 - aScalarD3.D2).SquareMagnitude(), 0.0);
          EXPECT_EQ((aD3.At(anIndex).D3 - aScalarD3.D3).SquareMagnitude(), 0.0);
        }
      }
    }
  }
}

TEST(GeomGridEval_BezierCurveTest, ExtrapolationAndEndpointOnlyGrids)
{
  const gp_Pnt                     aPoleValues[]   = {gp_Pnt(0, 0, 1),
                                                      gp_Pnt(1, 2, 0),
                                                      gp_Pnt(3, 2, -1),
                                                      gp_Pnt(4, 0, 1)};
  const double                     aWeightValues[] = {1.0, 0.8, 1.2, 1.0};
  const NCollection_Array1<gp_Pnt> aPoles(aPoleValues[0], 1, 4);
  const NCollection_Array1<double> aWeights(aWeightValues[0], 1, 4);
  for (const bool isRational : {false, true})
  {
    const occ::handle<Geom_BezierCurve> aCurve =
      isRational ? new Geom_BezierCurve(aPoles, aWeights) : new Geom_BezierCurve(aPoles);
    const GeomGridEval_BezierCurve anEval(aCurve);
    for (const bool isEndpointOnly : {false, true})
    {
      NCollection_Array1<double> aParams(-3, 2);
      const double               aValues[] = {-0.5, -0.01, 0.0, 1.0, 1.01, 1.5};
      for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
      {
        aParams.ChangeAt(anIndex) = isEndpointOnly ? double(anIndex % 2) : aValues[anIndex];
      }
      const NCollection_Array1<gp_Pnt>                aD0 = anEval.EvaluateGrid(aParams);
      const NCollection_Array1<GeomGridEval::CurveD1> aD1 = anEval.EvaluateGridD1(aParams);
      const NCollection_Array1<GeomGridEval::CurveD2> aD2 = anEval.EvaluateGridD2(aParams);
      const NCollection_Array1<GeomGridEval::CurveD3> aD3 = anEval.EvaluateGridD3(aParams);
      for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
      {
        const double            aU         = aParams.At(anIndex);
        const Geom_Curve::ResD3 anExpected = aCurve->EvalD3(aU);
        SCOPED_TRACE(::testing::Message() << "rational=" << isRational << " U=" << aU);
        // Cache and scalar evaluation round differently; the rational derivatives
        // outside [0, 1] grow large, so compare them relative to their magnitude.
        const double aTolD2 = THE_TOLERANCE * std::max(1.0, anExpected.D2.Magnitude());
        const double aTolD3 = THE_TOLERANCE * std::max(1.0, anExpected.D3.Magnitude());
        EXPECT_NEAR(aD0.At(anIndex).Distance(anExpected.Point), 0.0, THE_TOLERANCE);
        EXPECT_NEAR(aD1.At(anIndex).Point.Distance(anExpected.Point), 0.0, THE_TOLERANCE);
        EXPECT_NEAR((aD1.At(anIndex).D1 - anExpected.D1).Magnitude(), 0.0, THE_TOLERANCE);
        EXPECT_NEAR((aD2.At(anIndex).D1 - anExpected.D1).Magnitude(), 0.0, THE_TOLERANCE);
        EXPECT_NEAR((aD2.At(anIndex).D2 - anExpected.D2).Magnitude(), 0.0, aTolD2);
        EXPECT_NEAR((aD3.At(anIndex).D1 - anExpected.D1).Magnitude(), 0.0, THE_TOLERANCE);
        EXPECT_NEAR((aD3.At(anIndex).D2 - anExpected.D2).Magnitude(), 0.0, aTolD2);
        EXPECT_NEAR((aD3.At(anIndex).D3 - anExpected.D3).Magnitude(), 0.0, aTolD3);
      }
    }
  }
}
