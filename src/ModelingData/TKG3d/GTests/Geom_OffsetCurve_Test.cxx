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

#include <Geom_OffsetCurve.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <Geom_Ellipse.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomGridEval_Curve.hxx>
#include <NCollection_Array1.hxx>
#include <Geom_Circle.hxx>
#include <gp_Circ.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

class Geom_OffsetCurve_Test : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Create a circle as basis curve
    gp_Circ                  aCircle(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(gp_Dir::D::Z)), 5.0);
    occ::handle<Geom_Circle> aBasisCurve = new Geom_Circle(aCircle);

    // Create offset curve
    gp_Dir anOffsetDir(gp_Dir::D::Z);
    double anOffsetValue = 2.0;

    myOriginalCurve = new Geom_OffsetCurve(aBasisCurve, anOffsetValue, anOffsetDir);
  }

  occ::handle<Geom_OffsetCurve> myOriginalCurve;
};

TEST_F(Geom_OffsetCurve_Test, CopyConstructorBasicProperties)
{
  // Test copy constructor
  occ::handle<Geom_OffsetCurve> aCopiedCurve = new Geom_OffsetCurve(*myOriginalCurve);

  // Verify basic properties are identical
  EXPECT_DOUBLE_EQ(myOriginalCurve->Offset(), aCopiedCurve->Offset());
  EXPECT_TRUE(myOriginalCurve->Direction().IsEqual(aCopiedCurve->Direction(), 1e-10));
  EXPECT_EQ(myOriginalCurve->IsPeriodic(), aCopiedCurve->IsPeriodic());
  EXPECT_EQ(myOriginalCurve->IsClosed(), aCopiedCurve->IsClosed());
}

TEST_F(Geom_OffsetCurve_Test, CopyConstructorBasisCurve)
{
  occ::handle<Geom_OffsetCurve> aCopiedCurve = new Geom_OffsetCurve(*myOriginalCurve);

  // Verify basis curves are equivalent but independent
  occ::handle<Geom_Curve> anOrigBasis = myOriginalCurve->BasisCurve();
  occ::handle<Geom_Curve> aCopyBasis  = aCopiedCurve->BasisCurve();

  // They should be different objects
  EXPECT_NE(anOrigBasis.get(), aCopyBasis.get());

  // But functionally equivalent
  EXPECT_DOUBLE_EQ(anOrigBasis->FirstParameter(), aCopyBasis->FirstParameter());
  EXPECT_DOUBLE_EQ(anOrigBasis->LastParameter(), aCopyBasis->LastParameter());
}

TEST_F(Geom_OffsetCurve_Test, CopyMethodUsesOptimizedConstructor)
{
  // Test that Copy() method uses the optimized copy constructor
  occ::handle<Geom_Geometry>    aCopiedGeom  = myOriginalCurve->Copy();
  occ::handle<Geom_OffsetCurve> aCopiedCurve = occ::down_cast<Geom_OffsetCurve>(aCopiedGeom);

  EXPECT_FALSE(aCopiedCurve.IsNull());

  // Verify the copy is functionally identical
  EXPECT_DOUBLE_EQ(myOriginalCurve->Offset(), aCopiedCurve->Offset());

  // Test evaluation at several points
  double anUFirst = myOriginalCurve->FirstParameter();
  double anULast  = myOriginalCurve->LastParameter();
  double aStep    = (anULast - anUFirst) / 4.0;

  for (double u = anUFirst; u <= anULast; u += aStep)
  {
    gp_Pnt anOrigPnt = myOriginalCurve->Value(u);
    gp_Pnt aCopyPnt  = aCopiedCurve->Value(u);
    EXPECT_TRUE(anOrigPnt.IsEqual(aCopyPnt, 1e-10));
  }
}

TEST_F(Geom_OffsetCurve_Test, CopyIndependence)
{
  occ::handle<Geom_OffsetCurve> aCopiedCurve = new Geom_OffsetCurve(*myOriginalCurve);

  // Store original offset value
  double anOrigOffset = aCopiedCurve->Offset();

  // Modify the original curve
  myOriginalCurve->SetOffsetValue(10.0);

  // Verify the copied curve is not affected
  EXPECT_DOUBLE_EQ(aCopiedCurve->Offset(), anOrigOffset);
  EXPECT_NE(aCopiedCurve->Offset(), myOriginalCurve->Offset());
}

//==================================================================================================

TEST_F(Geom_OffsetCurve_Test, PeriodicTrimPreservesNativeParameters)
{
  const occ::handle<Geom_Circle> aCircle = new Geom_Circle(gp_Ax2(), 5);
  const double                   aPeriod = aCircle->Period();
  for (const double aShift : {-2 * aPeriod, 0., aPeriod, 3 * aPeriod})
  {
    const double                  aFirst = aShift + .25, aLast = aShift + .75;
    const occ::handle<Geom_Curve> aTrim =
      new Geom_TrimmedCurve(aCircle, aFirst, aLast, true, false);
    const Geom_OffsetCurve anOffset(aTrim, 1, gp_Dir(0, 0, 1));
    EXPECT_EQ(anOffset.FirstParameter(), aFirst);
    EXPECT_EQ(anOffset.LastParameter(), aLast);
    EXPECT_EQ(anOffset.BasisCurve()->FirstParameter(), aFirst);
    EXPECT_EQ(anOffset.BasisCurve()->LastParameter(), aLast);
    for (const double aParameter : {aFirst, (aFirst + aLast) / 2, aLast})
    {
      const gp_Pnt aPoint = anOffset.EvalD0(aParameter);
      EXPECT_NEAR(aPoint.X(), 6 * std::cos(aParameter), 1.e-12);
      EXPECT_NEAR(aPoint.Y(), 6 * std::sin(aParameter), 1.e-12);
    }
    const Geom_TrimmedCurve aSecondTrim(new Geom_OffsetCurve(anOffset), aFirst, aLast, true, false);
    EXPECT_EQ(aSecondTrim.FirstParameter(), aFirst);
    EXPECT_EQ(aSecondTrim.LastParameter(), aLast);
  }
}

//==================================================================================================

TEST_F(Geom_OffsetCurve_Test, EllipseThirdOrderJetUsesNormalizedNormalDerivatives)
{
  const occ::handle<Geom_Curve>       aBasis = new Geom_Ellipse(gp_Ax2(), 2, 1);
  const occ::handle<Geom_OffsetCurve> aCurve = new Geom_OffsetCurve(aBasis, 0.25, gp_Dir(0, 0, 1));
  const GeomAdaptor_Curve             anAdaptor(aCurve);
  const GeomGridEval_Curve            anEvaluator(anAdaptor);
  NCollection_Array1<double>          aParameters(0, 0);
  aParameters.ChangeAt(0)                                 = 0;
  const NCollection_Array1<GeomGridEval::CurveD3> aGrid   = anEvaluator.EvaluateGridD3(aParameters);
  const Geom_Curve::ResD3                         aNative = aCurve->EvalD3(0);
  const Geom_Curve::ResD3                         anAdapted = anAdaptor.EvalD3(0);
  for (const auto& aResult : {aNative, anAdapted})
  {
    EXPECT_DOUBLE_EQ(aResult.Point.X(), 2.25);
    EXPECT_DOUBLE_EQ(aResult.D1.Y(), 1.5);
    EXPECT_DOUBLE_EQ(aResult.D2.X(), -3);
    EXPECT_DOUBLE_EQ(aResult.D3.Y(), -6);
  }
  ASSERT_EQ(aGrid.Size(), 1u);
  EXPECT_DOUBLE_EQ(aGrid.At(0).D2.X(), -3);
  EXPECT_DOUBLE_EQ(aGrid.At(0).D3.Y(), -6);
  EXPECT_DOUBLE_EQ(aCurve->EvalD2(0).D2.X(), -3);
}

//==================================================================================================

TEST_F(Geom_OffsetCurve_Test, ScaledParabolaHasFiniteThirdNormalDerivative)
{
  for (const double aScale : {1.0, 1.e-45, 1.e-53, 1.e53})
  {
    SCOPED_TRACE(aScale);
    NCollection_Array1<gp_Pnt> aPoles(size_t{3});
    aPoles.ChangeAt(0)                         = gp_Pnt(0, 0, 0);
    aPoles.ChangeAt(1)                         = gp_Pnt(.5 * aScale, 0, 0);
    aPoles.ChangeAt(2)                         = gp_Pnt(aScale, aScale, 0);
    const occ::handle<Geom_BezierCurve> aBasis = new Geom_BezierCurve(aPoles);
    const Geom_OffsetCurve              anOffset(aBasis, .25, gp_Dir(0, 0, 1));
    Geom_Curve::ResD3                   aAtZero;
    ASSERT_NO_THROW(aAtZero = anOffset.EvalD3(0));
    EXPECT_NEAR(aAtZero.D3.X(), -6.0, 1.e-12);
    EXPECT_NEAR(aAtZero.D3.Y(), 0.0, 1.e-12);
    const Geom_Curve::ResD3 aAtOne       = anOffset.EvalD3(1);
    const double            aDenominator = 25 * std::sqrt(5.0);
    EXPECT_NEAR(aAtOne.D3.X(), 18 / aDenominator, 1.e-12);
    EXPECT_NEAR(aAtOne.D3.Y(), 12 / aDenominator, 1.e-12);
    const Geom_Curve::ResD2 aD2 = anOffset.EvalD2(0);
    EXPECT_NEAR(aAtZero.D2.Y(), aD2.D2.Y(), 1.e-12 * std::max(1.0, aScale));
  }
}

TEST(Geom_OffsetCurve_NestedTest, SignedNormalsAndDifferentDirections)
{
  const occ::handle<Geom_Curve> aCircle = new Geom_Circle(gp_Ax2(), 2.);
  for (int aCase = 0; aCase < 4; ++aCase)
  {
    SCOPED_TRACE(aCase);
    const double                  anInnerDistance = aCase == 1 ? -3. : 1.;
    const double                  anOuterDistance = aCase == 0 ? -1. : .5;
    const gp_Dir                  aDirection      = aCase == 2 ? gp_Dir(1, 0, 1) : gp_Dir(0, 0, 1);
    const occ::handle<Geom_Curve> anInner =
      new Geom_OffsetCurve(aCircle, anInnerDistance, gp_Dir(0, 0, 1));
    const double                  aFirst = .2, aLast = 1.2;
    const occ::handle<Geom_Curve> aBasis =
      aCase == 3 ? occ::handle<Geom_Curve>(new Geom_TrimmedCurve(anInner, aFirst, aLast)) : anInner;
    const Geom_OffsetCurve anOuter(aBasis, anOuterDistance, aDirection);
    EXPECT_NE(anOuter.BasisCurve(), aBasis);
    const auto expected = [&](const double u) {
      const double r = 2. + anInnerDistance;
      const gp_Pnt p(r * std::cos(u), r * std::sin(u), 0.);
      gp_Vec       n = gp_Vec(-r * std::sin(u), r * std::cos(u), 0.).Crossed(gp_Vec(aDirection));
      n.Normalize();
      return p.Translated(n * anOuterDistance);
    };
    for (double u : {.2, .7, 1.2})
    {
      const auto actual = anOuter.EvalD1(u);
      const auto point  = expected(u);
      EXPECT_NEAR(actual.Point.Distance(point), 0., 1.e-12);
      const double h = 1.e-5;
      const gp_Vec derivative(expected(u - h), expected(u + h));
      EXPECT_NEAR(actual.D1.X(), derivative.X() / (2 * h), 1.e-9);
      EXPECT_NEAR(actual.D1.Y(), derivative.Y() / (2 * h), 1.e-9);
      EXPECT_NEAR(actual.D1.Z(), derivative.Z() / (2 * h), 1.e-9);
    }
    EXPECT_NEAR(anInner->Value(.7).X(), (2. + anInnerDistance) * std::cos(.7), 1.e-12);
    if (aCase == 3)
    {
      EXPECT_EQ(anOuter.FirstParameter(), aFirst);
      EXPECT_EQ(anOuter.LastParameter(), aLast);
    }
  }
}

//==================================================================================================

TEST(Geom_OffsetCurve_DerivativeTest, EvalDerivatives_QuinticBezierBasis_MatchCentralDifferences)
{
  const gp_Pnt                  aPoleValues[] = {gp_Pnt(0.0, 0.0, 0.0),
                                                 gp_Pnt(1.0, 0.3, 0.2),
                                                 gp_Pnt(2.0, -0.1, 0.3),
                                                 gp_Pnt(3.0, 0.4, -0.1),
                                                 gp_Pnt(4.0, 0.0, 0.1),
                                                 gp_Pnt(5.0, 0.2, 0.0)};
  const occ::handle<Geom_Curve> aBasis =
    new Geom_BezierCurve(NCollection_Array1<gp_Pnt>(aPoleValues[0], 1, 6));
  const occ::handle<Geom_Curve> aCurve = new Geom_OffsetCurve(aBasis, 0.5, gp_Dir(0, 0, 1));

  // Central difference error is about aStep^2, below aTolerance.
  constexpr double aStep      = 1.e-5;
  constexpr double aTolerance = 1.e-6;
  const auto       expectDerivative =
    [&](const gp_Vec& theActual, const gp_Vec& theBefore, const gp_Vec& theAfter) {
      const gp_Vec aDifference = (theAfter - theBefore) / (2.0 * aStep);
      EXPECT_NEAR((theActual - aDifference).Magnitude(),
                  0.0,
                  aTolerance * std::max(1.0, theActual.Magnitude()));
    };

  const double                     aParamValues[] = {0.2, 0.45, 0.8};
  const NCollection_Array1<double> aParams(aParamValues[0], 1, 3);
  GeomGridEval_Curve               anEvaluator(aCurve);
  const NCollection_Array1<gp_Vec> aGridD4 = anEvaluator.EvaluateGridDN(aParams, 4);
  ASSERT_EQ(aGridD4.Size(), aParams.Size());
  for (size_t anIndex = 0; anIndex < aParams.Size(); ++anIndex)
  {
    const double aU = aParams.At(anIndex);
    SCOPED_TRACE(aU);
    const Geom_Curve::ResD1 aD1     = aCurve->EvalD1(aU);
    const Geom_Curve::ResD2 aD2     = aCurve->EvalD2(aU);
    const Geom_Curve::ResD3 aD3     = aCurve->EvalD3(aU);
    const gp_Vec            aD4     = aCurve->EvalDN(aU, 4);
    const gp_Vec            aD5     = aCurve->EvalDN(aU, 5);
    const Geom_Curve::ResD3 aBefore = aCurve->EvalD3(aU - aStep);
    const Geom_Curve::ResD3 aAfter  = aCurve->EvalD3(aU + aStep);

    expectDerivative(aD1.D1,
                     gp_Vec(aCurve->EvalD0(aU - aStep).XYZ()),
                     gp_Vec(aCurve->EvalD0(aU + aStep).XYZ()));
    expectDerivative(aD2.D2, aCurve->EvalD1(aU - aStep).D1, aCurve->EvalD1(aU + aStep).D1);
    expectDerivative(aD3.D3, aCurve->EvalD2(aU - aStep).D2, aCurve->EvalD2(aU + aStep).D2);
    expectDerivative(aD4, aBefore.D3, aAfter.D3);
    expectDerivative(aD5, aCurve->EvalDN(aU - aStep, 4), aCurve->EvalDN(aU + aStep, 4));

    EXPECT_EQ((aCurve->EvalDN(aU, 1) - aD1.D1).SquareMagnitude(), 0.0);
    EXPECT_EQ((aCurve->EvalDN(aU, 2) - aD2.D2).SquareMagnitude(), 0.0);
    EXPECT_EQ((aCurve->EvalDN(aU, 3) - aD3.D3).SquareMagnitude(), 0.0);
    EXPECT_NEAR((aGridD4.At(anIndex) - aD4).Magnitude(), 0.0, 1.e-9);
  }
}

//==================================================================================================

TEST(Geom_OffsetCurve_DerivativeTest, EvalLowOrders_TinyTangent_SucceedWithFullOffset)
{
  // |p'| is about 1e-30, above gp::Resolution().
  constexpr double              aScale        = 1.e-30;
  constexpr double              anOffset      = 0.25;
  const gp_Pnt                  aPoleValues[] = {gp_Pnt(0.0, 0.0, 0.0),
                                                 gp_Pnt(0.5 * aScale, 0.0, 0.0),
                                                 gp_Pnt(aScale, aScale, 0.0)};
  const occ::handle<Geom_Curve> aBasis =
    new Geom_BezierCurve(NCollection_Array1<gp_Pnt>(aPoleValues[0], 1, 3));
  const Geom_OffsetCurve aCurve(aBasis, anOffset, gp_Dir(0, 0, 1));
  for (const double aU : {0.0, 0.5, 1.0})
  {
    SCOPED_TRACE(aU);
    const gp_Pnt            aBasisPoint = aBasis->EvalD0(aU);
    const gp_Pnt            aD0         = aCurve.EvalD0(aU);
    const Geom_Curve::ResD1 aD1         = aCurve.EvalD1(aU);
    const Geom_Curve::ResD2 aD2         = aCurve.EvalD2(aU);
    EXPECT_NEAR(aD0.Distance(aBasisPoint), anOffset, 1.e-12 * anOffset);
    EXPECT_NEAR(aD1.Point.Distance(aBasisPoint), anOffset, 1.e-12 * anOffset);
    EXPECT_NEAR(aD2.Point.Distance(aBasisPoint), anOffset, 1.e-12 * anOffset);
  }
}

//==================================================================================================

TEST(Geom_OffsetCurve_NestedTest, NestedOffsetOfCircle_AxisDirection_MergesDistances)
{
  const occ::handle<Geom_Curve> aCircle = new Geom_Circle(gp_Ax2(), 5.0);
  const occ::handle<Geom_Curve> anInner = new Geom_OffsetCurve(aCircle, 1.0, gp_Dir(0, 0, 1));
  const Geom_OffsetCurve        anOuter(anInner, 2.0, gp_Dir(0, 0, 1));

  ASSERT_FALSE(anOuter.BasisCurve().IsNull());
  EXPECT_TRUE(anOuter.BasisCurve()->IsKind(STANDARD_TYPE(Geom_Circle)));
  // Radius grows or shrinks by same sign for both offsets.
  const gp_Pnt anOrigin(0.0, 0.0, 0.0);
  const double anInnerStep = anInner->EvalD0(0.7).Distance(anOrigin) - 5.0;
  EXPECT_NEAR(std::abs(anInnerStep), 1.0, 1.0e-12);
  for (const double aParam : {0.0, 0.7, 2.5, 5.9})
  {
    EXPECT_NEAR(anOuter.EvalD0(aParam).Distance(anOrigin), 5.0 + 3.0 * anInnerStep, 1.0e-12);
  }
}

//==================================================================================================

TEST(Geom_OffsetCurve_NestedTest, NestedOffsetOfBezier_StaysNested)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1)                             = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2)                             = gp_Pnt(1.0, 2.0, 0.0);
  aPoles(3)                             = gp_Pnt(3.0, 2.0, 0.0);
  aPoles(4)                             = gp_Pnt(4.0, 0.0, 0.0);
  const occ::handle<Geom_Curve> aBezier = new Geom_BezierCurve(aPoles);
  const occ::handle<Geom_Curve> anInner = new Geom_OffsetCurve(aBezier, 0.1, gp_Dir(0, 0, 1));
  const Geom_OffsetCurve        anOuter(anInner, 0.2, gp_Dir(0, 0, 1));

  ASSERT_FALSE(anOuter.BasisCurve().IsNull());
  EXPECT_TRUE(anOuter.BasisCurve()->IsKind(STANDARD_TYPE(Geom_OffsetCurve)));
  EXPECT_NEAR(anOuter.Offset(), 0.2, Precision::Confusion());
  // Outer point lies at outer distance from inner point, across inner tangent.
  const auto [anInnerPoint, anInnerD1] = anInner->EvalD1(0.4);
  const gp_Pnt anOuterPoint            = anOuter.EvalD0(0.4);
  EXPECT_NEAR(anOuterPoint.Distance(anInnerPoint), 0.2, 1.0e-9);
  EXPECT_NEAR(gp_Vec(anInnerPoint, anOuterPoint).Dot(anInnerD1), 0.0, 1.0e-9);
}
