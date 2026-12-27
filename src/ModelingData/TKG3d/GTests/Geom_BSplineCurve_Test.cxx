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

#include <BSplCLib.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_Array2.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gp_Trsf.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <GeomAdaptor_Curve.hxx>

#include <gtest/gtest.h>
#include <array>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <utility>

namespace
{
void evaluateWithCompressedKnots(const Geom_BSplineCurve& theCurve,
                                 const double             theParameter,
                                 gp_Pnt&                  thePoint,
                                 gp_Vec&                  theD1,
                                 gp_Vec&                  theD2,
                                 gp_Vec&                  theD3)
{
  int    aSpanIndex = 0;
  double aParameter = theParameter;
  BSplCLib::LocateParameter(theCurve.Degree(),
                            theCurve.Knots(),
                            &theCurve.Multiplicities(),
                            theParameter,
                            theCurve.IsPeriodic(),
                            aSpanIndex,
                            aParameter);
  if (aParameter < theCurve.Knots()(aSpanIndex))
  {
    --aSpanIndex;
  }
  BSplCLib::D3(aParameter,
               aSpanIndex,
               theCurve.Degree(),
               theCurve.IsPeriodic(),
               theCurve.Poles(),
               theCurve.Weights(),
               theCurve.Knots(),
               &theCurve.Multiplicities(),
               thePoint,
               theD1,
               theD2,
               theD3);
}

void expectVectorNear(const gp_Vec& theActual, const gp_Vec& theExpected)
{
  EXPECT_NEAR(theActual.X(), theExpected.X(), 1.0e-12);
  EXPECT_NEAR(theActual.Y(), theExpected.Y(), 1.0e-12);
  EXPECT_NEAR(theActual.Z(), theExpected.Z(), 1.0e-12);
}

//==================================================================================================

void expectUnitWeights(const Geom_BSplineCurve& theCurve)
{
  EXPECT_FALSE(theCurve.IsRational());
  EXPECT_EQ(theCurve.Weights(), nullptr);
  ASSERT_EQ(theCurve.WeightsArray().Length(), theCurve.NbPoles());
  for (const double aWeight : theCurve.WeightsArray())
  {
    EXPECT_EQ(aWeight, 1.0);
  }
}
} // namespace

class Geom_BSplineCurve_Test : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Create a simple BSpline curve for testing
    NCollection_Array1<gp_Pnt> aPoles(1, 4);
    aPoles(1) = gp_Pnt(0, 0, 0);
    aPoles(2) = gp_Pnt(1, 1, 0);
    aPoles(3) = gp_Pnt(2, 1, 0);
    aPoles(4) = gp_Pnt(3, 0, 0);

    NCollection_Array1<double> aKnots(1, 2);
    aKnots(1) = 0.0;
    aKnots(2) = 1.0;

    NCollection_Array1<int> aMults(1, 2);
    aMults(1) = 4;
    aMults(2) = 4;

    myOriginalCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
  }

  occ::handle<Geom_BSplineCurve> myOriginalCurve;
};

TEST_F(Geom_BSplineCurve_Test, CopyConstructorBasicProperties)
{
  // Test copy constructor
  occ::handle<Geom_BSplineCurve> aCopiedCurve = new Geom_BSplineCurve(*myOriginalCurve);

  // Verify basic properties are identical
  EXPECT_EQ(myOriginalCurve->Degree(), aCopiedCurve->Degree());
  EXPECT_EQ(myOriginalCurve->NbPoles(), aCopiedCurve->NbPoles());
  EXPECT_EQ(myOriginalCurve->NbKnots(), aCopiedCurve->NbKnots());
  EXPECT_EQ(myOriginalCurve->IsPeriodic(), aCopiedCurve->IsPeriodic());
  EXPECT_EQ(myOriginalCurve->IsRational(), aCopiedCurve->IsRational());
}

TEST_F(Geom_BSplineCurve_Test, CopyConstructorPoles)
{
  occ::handle<Geom_BSplineCurve> aCopiedCurve = new Geom_BSplineCurve(*myOriginalCurve);

  // Verify all poles are identical
  for (int i = 1; i <= myOriginalCurve->NbPoles(); ++i)
  {
    gp_Pnt anOrigPole = myOriginalCurve->Pole(i);
    gp_Pnt aCopyPole  = aCopiedCurve->Pole(i);
    EXPECT_TRUE(anOrigPole.IsEqual(aCopyPole, 1e-10));
  }
}

TEST_F(Geom_BSplineCurve_Test, CopyConstructorKnots)
{
  occ::handle<Geom_BSplineCurve> aCopiedCurve = new Geom_BSplineCurve(*myOriginalCurve);

  // Verify all knots are identical
  for (int i = 1; i <= myOriginalCurve->NbKnots(); ++i)
  {
    EXPECT_DOUBLE_EQ(myOriginalCurve->Knot(i), aCopiedCurve->Knot(i));
    EXPECT_EQ(myOriginalCurve->Multiplicity(i), aCopiedCurve->Multiplicity(i));
  }
}

TEST_F(Geom_BSplineCurve_Test, CopyMethodUsesOptimizedConstructor)
{
  // Test that Copy() method uses the optimized copy constructor
  occ::handle<Geom_Geometry>     aCopiedGeom  = myOriginalCurve->Copy();
  occ::handle<Geom_BSplineCurve> aCopiedCurve = occ::down_cast<Geom_BSplineCurve>(aCopiedGeom);

  EXPECT_FALSE(aCopiedCurve.IsNull());

  // Verify the copy is functionally identical
  EXPECT_EQ(myOriginalCurve->Degree(), aCopiedCurve->Degree());
  EXPECT_EQ(myOriginalCurve->NbPoles(), aCopiedCurve->NbPoles());

  // Test evaluation at several points
  for (double u = 0.0; u <= 1.0; u += 0.25)
  {
    gp_Pnt anOrigPnt = myOriginalCurve->Value(u);
    gp_Pnt aCopyPnt  = aCopiedCurve->Value(u);
    EXPECT_TRUE(anOrigPnt.IsEqual(aCopyPnt, 1e-10));
  }
}

TEST_F(Geom_BSplineCurve_Test, RationalCurveCopyConstructor)
{
  // Create a rational BSpline curve
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(2, 0, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 2.0;
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  occ::handle<Geom_BSplineCurve> aRationalCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2);
  occ::handle<Geom_BSplineCurve> aCopiedRational = new Geom_BSplineCurve(*aRationalCurve);

  EXPECT_TRUE(aCopiedRational->IsRational());

  // Verify weights are copied correctly
  for (int i = 1; i <= aRationalCurve->NbPoles(); ++i)
  {
    EXPECT_DOUBLE_EQ(aRationalCurve->Weight(i), aCopiedRational->Weight(i));
  }
}

TEST_F(Geom_BSplineCurve_Test, Evaluation_D0)
{
  gp_Pnt aPnt;
  myOriginalCurve->D0(0.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt(0, 0, 0), 1e-10));
  myOriginalCurve->D0(1.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt(3, 0, 0), 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, Evaluation_D1)
{
  gp_Pnt aPnt;
  gp_Vec aV1;
  myOriginalCurve->D1(0.5, aPnt, aV1);
  EXPECT_GT(aV1.Magnitude(), 0.0);
}

TEST_F(Geom_BSplineCurve_Test, Evaluation_D2)
{
  gp_Pnt aPnt;
  gp_Vec aV1, aV2;
  myOriginalCurve->D2(0.5, aPnt, aV1, aV2);
  EXPECT_GT(aV1.Magnitude(), 0.0);
}

TEST_F(Geom_BSplineCurve_Test, Evaluation_D3)
{
  gp_Pnt aPnt;
  gp_Vec aV1, aV2, aV3;
  myOriginalCurve->D3(0.5, aPnt, aV1, aV2, aV3);
  // D3 of a degree 3 curve is constant
  gp_Vec aV3b;
  gp_Pnt aPntB;
  gp_Vec aV1b, aV2b;
  myOriginalCurve->D3(0.25, aPntB, aV1b, aV2b, aV3b);
  EXPECT_NEAR(aV3.X(), aV3b.X(), 1e-8);
  EXPECT_NEAR(aV3.Y(), aV3b.Y(), 1e-8);
  EXPECT_NEAR(aV3.Z(), aV3b.Z(), 1e-8);
}

TEST(Geom_BSplineCurve_EvaluationTest, FlatKnotsMatchCompressedKnots)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 10);
  for (int anIndex = 1; anIndex <= aPoles.Upper(); ++anIndex)
  {
    const double aX = static_cast<double>(anIndex - 1);
    aPoles(anIndex) = gp_Pnt(aX, std::sin(aX), 0.25 * aX * aX);
  }

  NCollection_Array1<double> aWeights(1, 10);
  for (int anIndex = 1; anIndex <= aWeights.Upper(); ++anIndex)
  {
    aWeights(anIndex) = 1.0 + 0.1 * static_cast<double>(anIndex % 3);
  }

  NCollection_Array1<double> aKnots(1, 5);
  aKnots(1) = 0.0;
  aKnots(2) = 0.2;
  aKnots(3) = 0.5;
  aKnots(4) = 0.75;
  aKnots(5) = 1.0;
  NCollection_Array1<int> aMults(1, 5);
  aMults(1) = 4;
  aMults(2) = 1;
  aMults(3) = 2;
  aMults(4) = 3;
  aMults(5) = 4;
  Geom_BSplineCurve aCurve(aPoles, aWeights, aKnots, aMults, 3);

  const double aParameters[] = {0.0,
                                0.1,
                                std::nextafter(0.2, 0.0),
                                0.2,
                                std::nextafter(0.2, 1.0),
                                std::nextafter(0.5, 0.0),
                                0.5,
                                std::nextafter(0.75, 0.0),
                                0.75,
                                0.9,
                                1.0};
  for (const double aParameter : aParameters)
  {
    gp_Pnt aRefPoint;
    gp_Vec aRefD1, aRefD2, aRefD3;
    evaluateWithCompressedKnots(aCurve, aParameter, aRefPoint, aRefD1, aRefD2, aRefD3);

    gp_Pnt aPoint;
    aCurve.D0(aParameter, aPoint);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));

    gp_Vec aD1;
    aCurve.D1(aParameter, aPoint, aD1);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));
    expectVectorNear(aD1, aRefD1);

    gp_Vec aD2;
    aCurve.D2(aParameter, aPoint, aD1, aD2);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));
    expectVectorNear(aD1, aRefD1);
    expectVectorNear(aD2, aRefD2);

    gp_Vec aD3;
    aCurve.D3(aParameter, aPoint, aD1, aD2, aD3);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));
    expectVectorNear(aD1, aRefD1);
    expectVectorNear(aD2, aRefD2);
    expectVectorNear(aD3, aRefD3);

    expectVectorNear(aCurve.DN(aParameter, 1), aRefD1);
    expectVectorNear(aCurve.DN(aParameter, 2), aRefD2);
    expectVectorNear(aCurve.DN(aParameter, 3), aRefD3);
  }
}

TEST_F(Geom_BSplineCurve_Test, Evaluation_DN)
{
  gp_Vec aDN = myOriginalCurve->DN(0.5, 1);
  EXPECT_GT(aDN.Magnitude(), 0.0);
  // DN(4) for a degree 3 curve should be zero
  gp_Vec aDN4 = myOriginalCurve->DN(0.5, 4);
  EXPECT_NEAR(aDN4.Magnitude(), 0.0, 1e-10);
}

TEST_F(Geom_BSplineCurve_Test, StartEndPoints)
{
  gp_Pnt aStart = myOriginalCurve->StartPoint();
  gp_Pnt anEnd  = myOriginalCurve->EndPoint();
  EXPECT_TRUE(aStart.IsEqual(gp_Pnt(0, 0, 0), 1e-10));
  EXPECT_TRUE(anEnd.IsEqual(gp_Pnt(3, 0, 0), 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, SetPole)
{
  gp_Pnt aNewPole(1, 2, 3);
  myOriginalCurve->SetPole(2, aNewPole);
  EXPECT_TRUE(myOriginalCurve->Pole(2).IsEqual(aNewPole, 1e-10));
  // End points should not change
  EXPECT_TRUE(myOriginalCurve->StartPoint().IsEqual(gp_Pnt(0, 0, 0), 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, SetWeight)
{
  // Create rational curve
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(2, 0, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 1.0;
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2);
  gp_Pnt aMidBefore = aCurve->Value(0.5);

  aCurve->SetWeight(2, 5.0);
  EXPECT_DOUBLE_EQ(aCurve->Weight(2), 5.0);
  EXPECT_TRUE(aCurve->IsRational());

  gp_Pnt aMidAfter = aCurve->Value(0.5);
  EXPECT_FALSE(aMidBefore.IsEqual(aMidAfter, 1e-6));
}

TEST_F(Geom_BSplineCurve_Test, IncreaseDegree)
{
  gp_Pnt aValBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->IncreaseDegree(5);
  EXPECT_EQ(myOriginalCurve->Degree(), 5);
  gp_Pnt aValAfter = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, InsertKnot)
{
  gp_Pnt aValBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->InsertKnot(0.5);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 3);
  gp_Pnt aValAfter = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, RemoveKnot)
{
  myOriginalCurve->InsertKnot(0.5);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 3);
  gp_Pnt aValBefore = myOriginalCurve->Value(0.25);

  bool isRemoved = myOriginalCurve->RemoveKnot(2, 0, 1e-6);
  EXPECT_TRUE(isRemoved);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 2);
  gp_Pnt aValAfter = myOriginalCurve->Value(0.25);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-6));
}

TEST_F(Geom_BSplineCurve_Test, Segment)
{
  gp_Pnt aP25 = myOriginalCurve->Value(0.25);
  gp_Pnt aP75 = myOriginalCurve->Value(0.75);

  myOriginalCurve->Segment(0.25, 0.75);
  EXPECT_NEAR(myOriginalCurve->FirstParameter(), 0.25, 1e-10);
  EXPECT_NEAR(myOriginalCurve->LastParameter(), 0.75, 1e-10);
  EXPECT_TRUE(myOriginalCurve->StartPoint().IsEqual(aP25, 1e-6));
  EXPECT_TRUE(myOriginalCurve->EndPoint().IsEqual(aP75, 1e-6));
}

TEST_F(Geom_BSplineCurve_Test, Reverse)
{
  gp_Pnt aStart = myOriginalCurve->StartPoint();
  gp_Pnt anEnd  = myOriginalCurve->EndPoint();
  myOriginalCurve->Reverse();
  EXPECT_TRUE(myOriginalCurve->StartPoint().IsEqual(anEnd, 1e-10));
  EXPECT_TRUE(myOriginalCurve->EndPoint().IsEqual(aStart, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, Resolution)
{
  double aUTol = 0.0;
  myOriginalCurve->Resolution(1.0, aUTol);
  EXPECT_GT(aUTol, 0.0);
}

TEST_F(Geom_BSplineCurve_Test, Properties)
{
  EXPECT_EQ(myOriginalCurve->Degree(), 3);
  EXPECT_FALSE(myOriginalCurve->IsPeriodic());
  EXPECT_FALSE(myOriginalCurve->IsRational());
  EXPECT_FALSE(myOriginalCurve->IsClosed());
  EXPECT_TRUE(myOriginalCurve->IsCN(3));
  EXPECT_EQ(myOriginalCurve->Continuity(), GeomAbs_CN);
}

TEST_F(Geom_BSplineCurve_Test, Transform)
{
  gp_Trsf aTrsf;
  aTrsf.SetTranslation(gp_Vec(10, 20, 30));
  gp_Pnt aPtBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->Transform(aTrsf);
  gp_Pnt aPtAfter = myOriginalCurve->Value(0.5);
  EXPECT_NEAR(aPtAfter.X(), aPtBefore.X() + 10.0, 1e-10);
  EXPECT_NEAR(aPtAfter.Y(), aPtBefore.Y() + 20.0, 1e-10);
  EXPECT_NEAR(aPtAfter.Z(), aPtBefore.Z() + 30.0, 1e-10);
}

TEST_F(Geom_BSplineCurve_Test, PeriodicCurve)
{
  // Periodic BSpline: NbPoles = Sum(Mults) - Mults(last)
  // 5 poles, degree 3, 6 knots of mult 1 -> NbPoles = 1+4 = 5
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  aPoles(1) = gp_Pnt(1, 0, 0);
  aPoles(2) = gp_Pnt(0.309, 0.951, 0);
  aPoles(3) = gp_Pnt(-0.809, 0.588, 0);
  aPoles(4) = gp_Pnt(-0.809, -0.588, 0);
  aPoles(5) = gp_Pnt(0.309, -0.951, 0);

  NCollection_Array1<double> aKnots(1, 6);
  for (int i = 1; i <= 6; ++i)
  {
    aKnots(i) = (i - 1) * 0.2;
  }

  NCollection_Array1<int> aMults(1, 6);
  aMults.Init(1);

  occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3, true);
  EXPECT_TRUE(aCurve->IsPeriodic());

  for (const double aParameter : {-0.1, 0.0, 0.2, 0.5, 1.0, 1.1})
  {
    gp_Pnt aRefPoint, aPoint;
    gp_Vec aRefD1, aRefD2, aRefD3, aD1, aD2, aD3;
    evaluateWithCompressedKnots(*aCurve, aParameter, aRefPoint, aRefD1, aRefD2, aRefD3);
    aCurve->D3(aParameter, aPoint, aD1, aD2, aD3);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));
    expectVectorNear(aD1, aRefD1);
    expectVectorNear(aD2, aRefD2);
    expectVectorNear(aD3, aRefD3);
  }

  gp_Pnt aVal1 = aCurve->Value(0.5);
  aCurve->SetNotPeriodic();
  EXPECT_FALSE(aCurve->IsPeriodic());

  gp_Pnt aVal2 = aCurve->Value(0.5);
  EXPECT_TRUE(aVal1.IsEqual(aVal2, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, MultiKnotSpan)
{
  // BSpline with 3 knot spans, degree 2
  // NbPoles = Mf + Ml - (Deg+1) + Sum(interior) = 3+3-3+1+1 = 5
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 2, 0);
  aPoles(3) = gp_Pnt(2, 0, 0);
  aPoles(4) = gp_Pnt(3, 2, 0);
  aPoles(5) = gp_Pnt(4, 0, 0);

  NCollection_Array1<double> aKnots(1, 4);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aKnots(3) = 2.0;
  aKnots(4) = 3.0;

  NCollection_Array1<int> aMults(1, 4);
  aMults(1) = 3;
  aMults(2) = 1;
  aMults(3) = 1;
  aMults(4) = 3;

  occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 2);
  EXPECT_EQ(aCurve->NbKnots(), 4);
  EXPECT_EQ(aCurve->NbPoles(), 5);

  // Evaluate at knot boundaries
  gp_Pnt aPnt;
  aCurve->D0(0.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt(0, 0, 0), 1e-10));
  aCurve->D0(3.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt(4, 0, 0), 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, IncreaseMultiplicity)
{
  // Add a knot first to have an interior knot
  myOriginalCurve->InsertKnot(0.5, 1);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 3);
  EXPECT_EQ(myOriginalCurve->Multiplicity(2), 1);

  gp_Pnt aValBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->IncreaseMultiplicity(2, 2);
  EXPECT_EQ(myOriginalCurve->Multiplicity(2), 2);
  gp_Pnt aValAfter = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, KnotAccess)
{
  EXPECT_DOUBLE_EQ(myOriginalCurve->Knot(1), 0.0);
  EXPECT_DOUBLE_EQ(myOriginalCurve->Knot(2), 1.0);
  EXPECT_EQ(myOriginalCurve->FirstUKnotIndex(), 1);
  EXPECT_EQ(myOriginalCurve->LastUKnotIndex(), 2);

  const NCollection_Array1<double>& aKnots = myOriginalCurve->Knots();
  EXPECT_EQ(aKnots.Length(), 2);

  const NCollection_Array1<double>& aFlatKnots = myOriginalCurve->KnotSequence();
  EXPECT_EQ(aFlatKnots.Length(), 8);

  const NCollection_Array1<int>& aMults = myOriginalCurve->Multiplicities();
  EXPECT_EQ(aMults.Length(), 2);
  EXPECT_EQ(aMults(1), 4);
  EXPECT_EQ(aMults(2), 4);
}

TEST_F(Geom_BSplineCurve_Test, PolesAccess)
{
  const NCollection_Array1<gp_Pnt>& aPoles = myOriginalCurve->Poles();
  EXPECT_EQ(aPoles.Length(), 4);
  EXPECT_TRUE(aPoles(1).IsEqual(gp_Pnt(0, 0, 0), 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, WeightsAccess_NonRational)
{
  const NCollection_Array1<double>* aWeights = myOriginalCurve->Weights();
  EXPECT_EQ(aWeights, nullptr);
}

TEST_F(Geom_BSplineCurve_Test, WeightsAccess_Rational)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(2, 0, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 2.0;
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2);
  const NCollection_Array1<double>* aW = aCurve->Weights();
  ASSERT_NE(aW, nullptr);
  EXPECT_DOUBLE_EQ((*aW)(2), 2.0);
}

TEST_F(Geom_BSplineCurve_Test, LocalEvaluation)
{
  // Insert a knot to create 2 spans
  myOriginalCurve->InsertKnot(0.5);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 3);

  gp_Pnt aGlobal = myOriginalCurve->Value(0.25);
  gp_Pnt aLocal  = myOriginalCurve->LocalValue(0.25, 1, 2);
  EXPECT_TRUE(aGlobal.IsEqual(aLocal, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, SetKnot)
{
  // Create a curve with 3 knots, degree 2
  // NbPoles = 3+3-3+1 = 4
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(2, 0, 0);
  aPoles(4) = gp_Pnt(3, 1, 0);

  NCollection_Array1<double> aKnots(1, 3);
  aKnots(1) = 0.0;
  aKnots(2) = 0.5;
  aKnots(3) = 1.0;

  NCollection_Array1<int> aMults(1, 3);
  aMults(1) = 3;
  aMults(2) = 1;
  aMults(3) = 3;

  occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 2);

  aCurve->SetKnot(2, 0.6);
  EXPECT_DOUBLE_EQ(aCurve->Knot(2), 0.6);
}

TEST_F(Geom_BSplineCurve_Test, CopyIndependence)
{
  occ::handle<Geom_BSplineCurve> aCopy = new Geom_BSplineCurve(*myOriginalCurve);
  myOriginalCurve->SetPole(2, gp_Pnt(10, 10, 10));
  EXPECT_FALSE(aCopy->Pole(2).IsEqual(gp_Pnt(10, 10, 10), 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, MovePoint)
{
  gp_Pnt aTarget(1.5, 0.8, 0);
  int    aFirst = 0, aLast = 0;
  myOriginalCurve->MovePoint(0.5, aTarget, 1, myOriginalCurve->NbPoles(), aFirst, aLast);
  EXPECT_GT(aFirst, 0);
  gp_Pnt aMoved = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aMoved.IsEqual(aTarget, 1e-6));
}

TEST_F(Geom_BSplineCurve_Test, LocateU)
{
  myOriginalCurve->InsertKnot(0.5);
  int anI1 = 0, anI2 = 0;
  myOriginalCurve->LocateU(0.25, 1e-10, anI1, anI2);
  EXPECT_GE(anI1, 1);
  EXPECT_LE(anI2, myOriginalCurve->NbKnots());
  EXPECT_LE(myOriginalCurve->Knot(anI1), 0.25 + 1e-10);
  EXPECT_GE(myOriginalCurve->Knot(anI2), 0.25 - 1e-10);
}

TEST_F(Geom_BSplineCurve_Test, IsEqual)
{
  occ::handle<Geom_BSplineCurve> aCopy = new Geom_BSplineCurve(*myOriginalCurve);
  EXPECT_TRUE(myOriginalCurve->IsEqual(aCopy, 1e-10));

  aCopy->SetPole(2, gp_Pnt(10, 10, 10));
  EXPECT_FALSE(myOriginalCurve->IsEqual(aCopy, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, KnotDistribution)
{
  GeomAbs_BSplKnotDistribution aDistr = myOriginalCurve->KnotDistribution();
  // Single span with end mults = degree+1 -> PiecewiseBezier
  EXPECT_EQ(aDistr, GeomAbs_PiecewiseBezier);
}

TEST_F(Geom_BSplineCurve_Test, RationalCurveSegment)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(1, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(0, 1, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 1.0 / std::sqrt(2.0);
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2);
  EXPECT_TRUE(aCurve->IsRational());

  gp_Pnt aMid = aCurve->Value(0.5);
  aCurve->Segment(0.25, 0.75);
  gp_Pnt aMidAfter = aCurve->Value(0.5);
  EXPECT_TRUE(aMid.IsEqual(aMidAfter, 1e-6));
  EXPECT_TRUE(aCurve->IsRational());
}

TEST_F(Geom_BSplineCurve_Test, RationalCurveIncreaseDegree)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(2, 0, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 2.0;
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2);
  gp_Pnt aValBefore = aCurve->Value(0.5);

  aCurve->IncreaseDegree(4);
  EXPECT_EQ(aCurve->Degree(), 4);
  EXPECT_TRUE(aCurve->IsRational());
  gp_Pnt aValAfter = aCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, PeriodicCurve_SetOrigin)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  aPoles(1) = gp_Pnt(1, 0, 0);
  aPoles(2) = gp_Pnt(0.309, 0.951, 0);
  aPoles(3) = gp_Pnt(-0.809, 0.588, 0);
  aPoles(4) = gp_Pnt(-0.809, -0.588, 0);
  aPoles(5) = gp_Pnt(0.309, -0.951, 0);

  NCollection_Array1<double> aKnots(1, 6);
  for (int i = 1; i <= 6; ++i)
  {
    aKnots(i) = (i - 1) * 0.2;
  }

  NCollection_Array1<int> aMults(1, 6);
  aMults.Init(1);

  occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3, true);
  EXPECT_TRUE(aCurve->IsPeriodic());

  aCurve->SetOrigin(3);
  EXPECT_TRUE(aCurve->IsPeriodic());

  // Curve shape unchanged, just reparameterized -- can evaluate without crash
  gp_Pnt aVal2 = aCurve->Value(aCurve->FirstParameter());
  EXPECT_GT(aVal2.X() * aVal2.X() + aVal2.Y() * aVal2.Y(), 0.0);
}

TEST_F(Geom_BSplineCurve_Test, InsertKnots_Multiple)
{
  NCollection_Array1<double> aNewKnots(1, 2);
  aNewKnots(1) = 0.25;
  aNewKnots(2) = 0.75;

  NCollection_Array1<int> aNewMults(1, 2);
  aNewMults(1) = 1;
  aNewMults(2) = 1;

  gp_Pnt aValBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->InsertKnots(aNewKnots, aNewMults);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 4);
  gp_Pnt aValAfter = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineCurve_Test, ClosedCurve)
{
  // Create a closed BSpline (first pole == last pole)
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(2, 0, 0);
  aPoles(4) = gp_Pnt(0, 0, 0);

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 4;
  aMults(2) = 4;

  occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
  EXPECT_TRUE(aCurve->IsClosed());
}

TEST_F(Geom_BSplineCurve_Test, LocalD1)
{
  myOriginalCurve->InsertKnot(0.5);
  gp_Pnt aPnt, aPntL;
  gp_Vec aV1, aV1L;
  myOriginalCurve->D1(0.25, aPnt, aV1);
  myOriginalCurve->LocalD1(0.25, 1, 2, aPntL, aV1L);
  EXPECT_TRUE(aPnt.IsEqual(aPntL, 1e-10));
  EXPECT_NEAR(aV1.X(), aV1L.X(), 1e-10);
  EXPECT_NEAR(aV1.Y(), aV1L.Y(), 1e-10);
}

TEST_F(Geom_BSplineCurve_Test, WeightsArray_NonRational_ReturnsUnitWeights)
{
  ASSERT_FALSE(myOriginalCurve->IsRational());

  const NCollection_Array1<double>& aWeights = myOriginalCurve->WeightsArray();
  EXPECT_EQ(aWeights.Length(), myOriginalCurve->NbPoles());
  EXPECT_FALSE(aWeights.IsDeletable());
  for (int i = 1; i <= aWeights.Length(); ++i)
  {
    EXPECT_DOUBLE_EQ(aWeights(i), 1.0);
  }
  // Verify that the reference is stable
  EXPECT_EQ(&aWeights, &myOriginalCurve->WeightsArray());
}

TEST_F(Geom_BSplineCurve_Test, WeightsArray_Rational_ReturnsOwning)
{
  // Create a rational BSpline
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(2, 1, 0);
  aPoles(4) = gp_Pnt(3, 0, 0);

  NCollection_Array1<double> aWeightsIn(1, 4);
  aWeightsIn(1) = 1.0;
  aWeightsIn(2) = 2.0;
  aWeightsIn(3) = 3.0;
  aWeightsIn(4) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 4;
  aMults(2) = 4;

  occ::handle<Geom_BSplineCurve> aRational =
    new Geom_BSplineCurve(aPoles, aWeightsIn, aKnots, aMults, 3);
  ASSERT_TRUE(aRational->IsRational());

  const NCollection_Array1<double>& aWeights = aRational->WeightsArray();
  EXPECT_EQ(aWeights.Length(), 4);
  EXPECT_TRUE(aWeights.IsDeletable());
  EXPECT_DOUBLE_EQ(aWeights(1), 1.0);
  EXPECT_DOUBLE_EQ(aWeights(2), 2.0);
  EXPECT_DOUBLE_EQ(aWeights(3), 3.0);
  EXPECT_DOUBLE_EQ(aWeights(4), 1.0);
  // Verify that the reference is stable
  EXPECT_EQ(&aWeights, &aRational->WeightsArray());
}

//==================================================================================================

TEST(Geom_BSplineCurveTest, IsG1TranslatedPeriodicIntervalsAndSeam)
{
  NCollection_Array1<gp_Pnt> aPoles(size_t{4});
  aPoles.ChangeAt(0) = gp_Pnt(0, 0, 0);
  aPoles.ChangeAt(1) = gp_Pnt(4, 0, 0);
  aPoles.ChangeAt(2) = gp_Pnt(4, 4, 0);
  aPoles.ChangeAt(3) = gp_Pnt(0, 4, 0);

  NCollection_Array1<double> aKnots(size_t{5});
  NCollection_Array1<int>    aMults(size_t{5});
  aMults.Init(1);
  for (size_t i = 0; i < aKnots.Size(); ++i)
  {
    aKnots.ChangeAt(i) = static_cast<double>(i);
  }
  const Geom_BSplineCurve aCurve(aPoles, aKnots, aMults, 1, true);
  for (const double aShift : {-8., 0., 4., 12.})
  {
    EXPECT_TRUE(aCurve.IsG1(aShift + .25, aShift + .75, Precision::Angular()));
    EXPECT_FALSE(aCurve.IsG1(aShift + .25, aShift + 1.75, Precision::Angular()));
    EXPECT_FALSE(aCurve.IsG1(aShift + 3.75, aShift + 4.25, Precision::Angular()));
    EXPECT_FALSE(aCurve.IsG1(aShift, aShift, Precision::Angular()));
    EXPECT_FALSE(aCurve.IsG1(aShift + .25, aShift + 8.25, Precision::Angular()));
  }
}

TEST(Geom_BSplineCurve_EvaluationTest, OutsideDomainContinuesNearestNonemptyEndSpan)
{
  // Repeated end knots leave two nonempty spans. The Taylor polynomial inside each
  // span gives its exact cubic continuation outside the domain.
  NCollection_Array1<gp_Pnt> aPoles(1, 7);
  for (int anIndex = 1; anIndex <= aPoles.Upper(); ++anIndex)
  {
    const double aX = static_cast<double>(anIndex);
    aPoles(anIndex) = gp_Pnt(aX, 2.0 * std::sin(aX), 0.5 * std::cos(aX));
  }
  NCollection_Array1<double> aKnots(1, 9);
  NCollection_Array1<int>    aMults(1, 9);
  for (int anIndex = 1; anIndex <= aKnots.Upper(); ++anIndex)
  {
    aKnots(anIndex) = static_cast<double>(anIndex - 1);
    aMults(anIndex) = 1;
  }
  aMults(4)                             = 2;
  aMults(6)                             = 2;
  occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
  ASSERT_EQ(aCurve->FirstParameter(), 3.0);
  ASSERT_EQ(aCurve->LastParameter(), 5.0);
  GeomAdaptor_Curve anAdaptor(aCurve);

  const std::pair<double, double> aCases[] = {{1.5, 3.5},
                                              {2.5, 3.5},
                                              {std::nextafter(3.0, 0.0), 3.5},
                                              {3.0, 3.5},
                                              {5.0, 4.5},
                                              {std::nextafter(5.0, 6.0), 4.5},
                                              {5.5, 4.5},
                                              {6.5, 4.5}};
  for (const auto& [aParameter, aCenter] : aCases)
  {
    const Geom_Curve::ResD3 aJet = aCurve->EvalD3(aCenter);
    const double            aH   = aParameter - aCenter;
    const gp_Pnt anExpected(aJet.Point.XYZ() + aJet.D1.XYZ() * aH + aJet.D2.XYZ() * (aH * aH / 2.0)
                            + aJet.D3.XYZ() * (aH * aH * aH / 6.0));
    const gp_Vec anExpectedD1(aJet.D1.XYZ() + aJet.D2.XYZ() * aH + aJet.D3.XYZ() * (aH * aH / 2.0));

    const gp_Pnt aPoint = aCurve->EvalD0(aParameter);
    ASSERT_TRUE(std::isfinite(aPoint.X()) && std::isfinite(aPoint.Y()) && std::isfinite(aPoint.Z()))
      << "U=" << aParameter;
    EXPECT_LT(aPoint.Distance(anExpected), 1.0e-9) << "U=" << aParameter;

    const Geom_Curve::ResD1 aD1 = aCurve->EvalD1(aParameter);
    EXPECT_LT(aD1.Point.Distance(anExpected), 1.0e-9) << "U=" << aParameter;
    EXPECT_LT((aD1.D1 - anExpectedD1).Magnitude(), 1.0e-9) << "U=" << aParameter;

    // The adaptor evaluates through its span cache.
    EXPECT_LT(anAdaptor.EvalD0(aParameter).Distance(anExpected), 1.0e-9) << "U=" << aParameter;
  }
}

TEST(Geom_BSplineCurve_EvaluationTest, LocalValueUsesDistinctKnotBounds)
{
  // LocalValue takes distinct knot indices. Indices [3, 5] select parameters [2, 4].
  NCollection_Array1<gp_Pnt> aPoles(1, 7);
  for (int anIndex = 1; anIndex <= aPoles.Upper(); ++anIndex)
  {
    aPoles(anIndex) = gp_Pnt(anIndex == 7 ? 1.0 : 0.0, 0.0, 0.0);
  }
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMults(1, 5);
  const int                  aMultValues[] = {3, 2, 1, 1, 3};
  for (int anIndex = 1; anIndex <= aKnots.Upper(); ++anIndex)
  {
    aKnots(anIndex) = static_cast<double>(anIndex - 1);
    aMults(anIndex) = aMultValues[anIndex - 1];
  }
  const Geom_BSplineCurve aCurve(aPoles, aKnots, aMults, 2);

  // Only the last pole is nonzero: X = 0 on [2, 3] and ((U - 3))^2 on [3, 4].
  for (const double aParameter : {2.5, 3.5})
  {
    const double anExpected = aParameter < 3.0 ? 0.0 : 0.25;
    EXPECT_NEAR(aCurve.LocalValue(aParameter, 3, 5).X(), anExpected, 1.0e-14) << "U=" << aParameter;
    EXPECT_NEAR(aCurve.EvalD0(aParameter).X(), anExpected, 1.0e-14) << "U=" << aParameter;
  }
}

TEST(Geom_BSplineCurve_EvaluationTest, LocalEvaluationContinuesSelectedSpan)
{
  // Degree 1, knots 0 1 2 with multiplicities 2 1 2, pole X 0 1 0: X = U on [0, 1] and
  // X = 2 - U on [1, 2]. The knot bounds select the polynomial, also outside its interval
  // and on either side of the C0 knot.
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2) = gp_Pnt(1.0, 0.0, 0.0);
  aPoles(3) = gp_Pnt(0.0, 0.0, 0.0);
  NCollection_Array1<double> aKnots(1, 3);
  NCollection_Array1<int>    aMults(1, 3);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aKnots(3) = 2.0;
  aMults(1) = 2;
  aMults(2) = 1;
  aMults(3) = 2;
  const Geom_BSplineCurve aCurve(aPoles, aKnots, aMults, 1);

  struct Case
  {
    double Parameter;
    int    FromK1;
    int    ToK2;
    double X;
    double D1X;
  };

  const Case aCases[] = {{0.5, 2, 3, 1.5, -1.0},
                         {1.5, 1, 2, 1.5, 1.0},
                         {1.0, 1, 2, 1.0, 1.0},
                         {1.0, 2, 3, 1.0, -1.0},
                         {0.5, 1, 2, 0.5, 1.0},
                         {1.5, 2, 3, 0.5, -1.0}};
  for (const Case& aCase : aCases)
  {
    gp_Pnt aPoint;
    gp_Vec aD1;
    aCurve.LocalD1(aCase.Parameter, aCase.FromK1, aCase.ToK2, aPoint, aD1);
    EXPECT_NEAR(aPoint.X(), aCase.X, 1.0e-14) << "U=" << aCase.Parameter << " K=" << aCase.FromK1;
    EXPECT_NEAR(aD1.X(), aCase.D1X, 1.0e-14) << "U=" << aCase.Parameter << " K=" << aCase.FromK1;
    EXPECT_NEAR(aCurve.LocalValue(aCase.Parameter, aCase.FromK1, aCase.ToK2).X(), aCase.X, 1.0e-14)
      << "U=" << aCase.Parameter << " K=" << aCase.FromK1;
  }
}

TEST(Geom_BSplineCurve_EvaluationTest, LocalBoundsAfterDomainContinueLastSpan)
{
  // At a trim end beyond the domain, GeomAdaptor_Curve passes knot bounds [2, 3]
  // to local evaluation. Both curves must continue the last span.
  const std::array<double, 2> aKnotValues{3.14159265359, 6.28318530718};
  const std::array<int, 2>    aMultValues{2, 2};
  for (const bool isRational : {false, true})
  {
    const std::array<gp_Pnt, 2>          aPoleValues{gp_Pnt(aKnotValues[0], 1.875, 0.0),
                                            gp_Pnt(aKnotValues[1], 1.875, 0.0)};
    const std::array<double, 2>          aWeightValues{1.0, isRational ? 2.0 : 1.0};
    const occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(
      NCollection_Array1<gp_Pnt>(aPoleValues.front(), aPoleValues.size(), true),
      NCollection_Array1<double>(aWeightValues.front(), aWeightValues.size(), true),
      NCollection_Array1<double>(aKnotValues.front(), aKnotValues.size(), true),
      NCollection_Array1<int>(aMultValues.front(), aMultValues.size(), true),
      1);
    const double aRight = std::nextafter(aKnotValues[1], 7.0);
    const double aLeft  = 3.0;
    for (const auto& [aFirst, aLast] :
         {std::pair<double, double>{aRight, std::nextafter(aRight, 7.0)},
          std::pair<double, double>{aLeft, std::nextafter(aKnotValues[0], 0.0)}})
    {
      const Geom_Curve::ResD1 anExpected = aCurve->EvalD1(aFirst);
      ASSERT_TRUE(std::isfinite(anExpected.Point.X()) && std::isfinite(anExpected.D1.X()));
      GeomAdaptor_Curve anAdaptor(aCurve, aFirst, aLast);
      Geom_Curve::ResD1 anActual;
      ASSERT_NO_THROW(anActual = anAdaptor.EvalD1(aFirst)) << "U=" << aFirst;
      EXPECT_LT(anActual.Point.Distance(anExpected.Point), 1.0e-12) << "U=" << aFirst;
      EXPECT_LT((anActual.D1 - anExpected.D1).Magnitude(), 1.0e-12) << "U=" << aFirst;
    }

    gp_Pnt aPoint;
    gp_Vec aD1;
    ASSERT_NO_THROW(aCurve->LocalD1(aRight, 2, 3, aPoint, aD1));
    const Geom_Curve::ResD1 anExpected = aCurve->EvalD1(aRight);
    EXPECT_LT(aPoint.Distance(anExpected.Point), 1.0e-12);
    EXPECT_LT((aD1 - anExpected.D1).Magnitude(), 1.0e-12);
  }
}

//==================================================================================================

TEST(Geom_BSplineCurveTest, Segment_TwoUlpAndCoincidentBounds_ValidCurve)
{
  constexpr double           aPi = 0x1.921fb54442d18p+1;
  NCollection_Array1<double> aKnots(1, 23);
  NCollection_Array1<int>    aMults(1, 23);
  NCollection_Array1<gp_Pnt> aPoles(1, 25);
  for (int anIndex = 1; anIndex <= 23; ++anIndex)
  {
    aKnots(anIndex) = 2.0 * aPi * (anIndex - 1) / 22;
    aMults(anIndex) = anIndex == 1 || anIndex == 23 ? 4 : 1;
  }
  aKnots(12) = std::nextafter(aPi, 0.0);
  aKnots(23) = 2.0 * aPi;
  for (int anIndex = 1; anIndex <= 25; ++anIndex)
  {
    aPoles(anIndex).SetCoord(2 * anIndex - 1, 2 * anIndex, anIndex % 3);
  }
  const Geom_BSplineCurve anOriginal(aPoles, aKnots, aMults, 3, false);

  // Include an upper boundary that snaps to the next original knot.
  const double aNextUlp =
    std::nextafter(aKnots(13), std::numeric_limits<double>::infinity()) - aKnots(13);
  for (const double aFirst : {aPi, aPi + 0.1, aKnots(13) - 3.0 * aNextUlp})
  {
    double aLast = aFirst;
    for (int anOffset = 0; anOffset <= 3; ++anOffset)
    {
      SCOPED_TRACE(aFirst);
      SCOPED_TRACE(anOffset);
      Geom_BSplineCurve aCurve(aPoles, aKnots, aMults, 3, false);
      aCurve.Segment(aFirst, aLast, 0.0);

      ASSERT_GE(aCurve.NbKnots(), 2);
      ASSERT_GT(aCurve.LastParameter(), aCurve.FirstParameter());
      EXPECT_FALSE(aCurve.IsPeriodic());
      EXPECT_LE(aCurve.FirstParameter(), aFirst);
      EXPECT_GE(aCurve.LastParameter(), aLast);
      EXPECT_EQ(aCurve.Multiplicity(1), 4);
      EXPECT_EQ(aCurve.Multiplicity(aCurve.NbKnots()), 4);
      ASSERT_EQ(aCurve.NbPoles(), BSplCLib::NbPoles(3, false, aCurve.Multiplicities()));
      EXPECT_NEAR(aCurve.EvalD0(aFirst).Distance(anOriginal.EvalD0(aFirst)), 0.0, 1.0e-11);
      EXPECT_NEAR(aCurve.EvalD0(aLast).Distance(anOriginal.EvalD0(aLast)), 0.0, 1.0e-11);
      // Segment uses a machine-precision floor even with tolerance zero. If
      // the boundaries merge, its enclosing span must still preserve geometry.
      for (int aSample = 0; aSample <= 8; ++aSample)
      {
        const double aParameter =
          aCurve.FirstParameter()
          + (aCurve.LastParameter() - aCurve.FirstParameter()) * aSample / 8;
        EXPECT_NEAR(aCurve.EvalD0(aParameter).Distance(anOriginal.EvalD0(aParameter)),
                    0.0,
                    1.0e-11);
      }
      aLast = std::nextafter(aLast, std::numeric_limits<double>::infinity());
    }
  }
}

//==================================================================================================

TEST_F(Geom_BSplineCurve_Test, PeriodicLocalEvaluationKeepsLastSpan)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt(1, 0, 0);
  aPoles.ChangeAt(1) = gp_Pnt(0, 1, 0);
  aPoles.ChangeAt(2) = gp_Pnt(-1, 0, 0);
  NCollection_Array1<gp_Pnt2d> aPoles2d(1, 3);
  aPoles2d.ChangeAt(0) = gp_Pnt2d(1, 0);
  aPoles2d.ChangeAt(1) = gp_Pnt2d(0, 1);
  aPoles2d.ChangeAt(2) = gp_Pnt2d(-1, 0);
  NCollection_Array1<double> aWeights(1, 3);
  aWeights.ChangeAt(0) = 1;
  aWeights.ChangeAt(1) = 2;
  aWeights.ChangeAt(2) = 3;
  NCollection_Array1<double> aKnots(1, 4);
  NCollection_Array1<int>    aMults(1, 4);
  aMults.Init(1);
  for (size_t anIndex = 0; anIndex < aKnots.Size(); ++anIndex)
  {
    aKnots.ChangeAt(anIndex) = double(anIndex);
  }
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 1, true);
  const occ::handle<Geom2d_BSplineCurve> aCurve2d =
    new Geom2d_BSplineCurve(aPoles2d, aWeights, aKnots, aMults, 1, true);
  const double aFirst = aCurve->FirstParameter(), aLast = aCurve->LastParameter();
  const double aBefore = std::nextafter(aFirst, aFirst - 1.0);
  gp_Pnt       aReference;
  gp_Vec       aD1Ref, aD2Ref, aD3Ref;
  // On the last span, X(u) = (-3 + 4*u) / (3 - 2*u), with u in [0, 1].
  aCurve->LocalD3(aLast, 3, 4, aReference, aD1Ref, aD2Ref, aD3Ref);
  EXPECT_NEAR(aReference.X(), 1.0, 1.e-14);
  EXPECT_NEAR(aReference.Y(), 0.0, 1.e-14);
  EXPECT_NEAR(aD1Ref.X(), 6.0, 1.e-14);
  EXPECT_NEAR(aD2Ref.X(), 24.0, 1.e-13);
  EXPECT_NEAR(aD3Ref.X(), 144.0, 1.e-12);
  gp_Pnt aPoint;
  gp_Vec aD1, aD2, aD3;
  aCurve->LocalD0(aBefore, 3, 4, aPoint);
  EXPECT_LT(aPoint.Distance(aReference), 1.e-14);
  aCurve->LocalD1(aBefore, 3, 4, aPoint, aD1);
  EXPECT_LT(aPoint.Distance(aReference), 1.e-14);
  EXPECT_LT((aD1 - aD1Ref).Magnitude(), 1.e-14);
  aCurve->LocalD2(aBefore, 3, 4, aPoint, aD1, aD2);
  EXPECT_LT((aD2 - aD2Ref).Magnitude(), 1.e-13);
  aCurve->LocalD3(aBefore, 3, 4, aPoint, aD1, aD2, aD3);
  EXPECT_LT((aD3 - aD3Ref).Magnitude(), 1.e-12);
  EXPECT_NEAR(aCurve->LocalDN(aBefore, 3, 4, 4).X(), 1152.0, 1.e-11);
  GeomAdaptor_Curve anAdaptor(aCurve, aFirst - (aLast - aFirst), aBefore);
  EXPECT_LT(anAdaptor.EvalD0(aBefore).Distance(aReference), 1.e-14);
  gp_Pnt2d aPoint2d;
  gp_Vec2d aD12d, aD22d, aD32d;
  aCurve2d->LocalD3(aBefore, 3, 4, aPoint2d, aD12d, aD22d, aD32d);
  EXPECT_NEAR(aPoint2d.X(), 1.0, 1.e-14);
  EXPECT_NEAR(aD12d.X(), 6.0, 1.e-14);
  EXPECT_NEAR(aD22d.X(), 24.0, 1.e-13);
  EXPECT_NEAR(aD32d.X(), 144.0, 1.e-12);
  EXPECT_NEAR(aCurve2d->LocalDN(aBefore, 3, 4, 4).X(), 1152.0, 1.e-11);
  aCurve->LocalD1(aFirst, 3, 4, aPoint, aD1);
  EXPECT_NEAR(aPoint.X(), -11.0 / 7.0, 1.e-14);
  EXPECT_NEAR(aD1.X(), 6.0 / 49.0, 1.e-14);

  NCollection_Array2<gp_Pnt> aSurfacePoles(1, 3, 1, 2);
  NCollection_Array2<double> aSurfaceWeights(1, 3, 1, 2);
  for (size_t anIndex = 0; anIndex < 3; ++anIndex)
  {
    for (size_t aV = 0; aV < 2; ++aV)
    {
      const gp_Pnt& aPole                   = aPoles.At(anIndex);
      aSurfacePoles.ChangeAt(anIndex, aV)   = gp_Pnt(aPole.X(), aPole.Y(), double(aV));
      aSurfaceWeights.ChangeAt(anIndex, aV) = aWeights.At(anIndex);
    }
  }
  NCollection_Array1<double> aVKnots(1, 2);
  aVKnots.ChangeAt(0) = 0;
  aVKnots.ChangeAt(1) = 1;
  NCollection_Array1<int> aVMults(1, 2);
  aVMults.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface = new Geom_BSplineSurface(aSurfacePoles,
                                                                            aSurfaceWeights,
                                                                            aKnots,
                                                                            aVKnots,
                                                                            aMults,
                                                                            aVMults,
                                                                            1,
                                                                            1,
                                                                            true,
                                                                            false);
  gp_Vec                                 aDU, aDV, aDUU, aDVV, aDUV, aDUUU, aDVVV, aDUUV, aDUVV;
  aSurface->LocalD3(aBefore,
                    .5,
                    3,
                    4,
                    1,
                    2,
                    aPoint,
                    aDU,
                    aDV,
                    aDUU,
                    aDVV,
                    aDUV,
                    aDUUU,
                    aDVVV,
                    aDUUV,
                    aDUVV);
  EXPECT_NEAR(aPoint.X(), 1.0, 1.e-14);
  EXPECT_NEAR(aPoint.Z(), .5, 1.e-14);
  EXPECT_NEAR(aDU.X(), 6.0, 1.e-14);
  EXPECT_NEAR(aDUU.X(), 24.0, 1.e-13);
  EXPECT_NEAR(aDUUU.X(), 144.0, 1.e-12);
  EXPECT_NEAR(aDV.Z(), 1.0, 1.e-14);
  EXPECT_NEAR(aDUV.Magnitude(), 0.0, 1.e-14);
  EXPECT_NEAR(aSurface->LocalDN(aBefore, .5, 3, 4, 1, 2, 4, 0).X(), 1152.0, 1.e-11);
}

//==================================================================================================

TEST(Geom_BSplineCurveTest, EqualWeights_AreNotStored)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 2, 1);
  aPoles(3) = gp_Pnt(3, 2, -1);
  aPoles(4) = gp_Pnt(4, 0, 0);
  NCollection_Array1<double> aWeights(1, 4);
  aWeights.Init(2.5);
  NCollection_Array1<double> aKnots(1, 3);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aKnots(3) = 2.0;
  NCollection_Array1<int> aMults(1, 3);
  aMults(1) = 3;
  aMults(2) = 1;
  aMults(3) = 3;

  const Geom_BSplineCurve aCurve(aPoles, aWeights, aKnots, aMults, 2);
  const Geom_BSplineCurve anImplicit(aPoles, aKnots, aMults, 2);

  expectUnitWeights(aCurve);
  EXPECT_EQ(aCurve.Weight(3), 1.0);
  EXPECT_FALSE(anImplicit.IsRational());
  EXPECT_EQ(anImplicit.Weight(3), 1.0);

  const Geom_BSplineCurve aCopy(aCurve);
  expectUnitWeights(aCopy);

  // Equal weights cancel, so both curves use one polynomial evaluation.
  for (const double aParam : {0.0, 0.4, 1.0, 1.7, 2.0})
  {
    EXPECT_NEAR(aCurve.EvalD0(aParam).Distance(anImplicit.EvalD0(aParam)), 0.0, 1.0e-14);
  }
}

//==================================================================================================

TEST(Geom_BSplineCurveTest, EqualWeights_Mutators_StayPolynomial)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 2, 1);
  aPoles(3) = gp_Pnt(3, 2, -1);
  aPoles(4) = gp_Pnt(4, 0, 0);
  NCollection_Array1<double> aWeights(1, 4);
  aWeights.Init(2.5);
  NCollection_Array1<double> aKnots(1, 3);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aKnots(3) = 2.0;
  NCollection_Array1<int> aMults(1, 3);
  aMults(1) = 3;
  aMults(2) = 1;
  aMults(3) = 3;
  Geom_BSplineCurve aCurve(aPoles, aWeights, aKnots, aMults, 2);

  aCurve.IncreaseDegree(3);
  expectUnitWeights(aCurve);
  aCurve.InsertKnot(0.5);
  expectUnitWeights(aCurve);
  aCurve.Segment(0.2, 1.5);
  expectUnitWeights(aCurve);
  aCurve.Reverse();
  expectUnitWeights(aCurve);
}

//==================================================================================================

TEST(Geom_BSplineCurveTest, SetWeight_StoresOnlyDifferingWeights)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 2, 0);
  aPoles(3) = gp_Pnt(2, 0, 0);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;
  Geom_BSplineCurve aCurve(aPoles, aKnots, aMults, 2);
  const gp_Pnt      aMidPolynomial = aCurve.EvalD0(0.5);
  ASSERT_FALSE(aCurve.IsRational());

  aCurve.SetWeight(1, 1.0);
  expectUnitWeights(aCurve);

  aCurve.SetWeight(2, 4.0);
  EXPECT_TRUE(aCurve.IsRational());
  ASSERT_NE(aCurve.Weights(), nullptr);
  EXPECT_EQ(aCurve.Weight(2), 4.0);
  EXPECT_GT(aCurve.EvalD0(0.5).Distance(aMidPolynomial), 0.1);

  aCurve.SetWeight(2, 1.0);
  expectUnitWeights(aCurve);
  EXPECT_NEAR(aCurve.EvalD0(0.5).Distance(aMidPolynomial), 0.0, 1.0e-14);
}
