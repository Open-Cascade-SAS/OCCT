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

#include <Geom2d_BSplineCurve.hxx>
#include <BSplCLib.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>
#include <gp_Trsf2d.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <Geom2dAdaptor_Curve.hxx>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <utility>

namespace
{
void evaluateWithCompressedKnots(const Geom2d_BSplineCurve& theCurve,
                                 const double               theParameter,
                                 gp_Pnt2d&                  thePoint,
                                 gp_Vec2d&                  theD1,
                                 gp_Vec2d&                  theD2,
                                 gp_Vec2d&                  theD3)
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
  if (aParameter < theCurve.Knots().Value(aSpanIndex))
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

void expectVectorNear(const gp_Vec2d& theActual, const gp_Vec2d& theExpected)
{
  EXPECT_NEAR(theActual.X(), theExpected.X(), 1.0e-12);
  EXPECT_NEAR(theActual.Y(), theExpected.Y(), 1.0e-12);
}

occ::handle<Geom2d_BSplineCurve> equalWeightSpline(const double theWeight = 7.9)
{
  NCollection_Array1<gp_Pnt2d> aPoles(3);
  aPoles.ChangeAt(0) = {0, 0};
  aPoles.ChangeAt(1) = {4, 8};
  aPoles.ChangeAt(2) = {8, 0};
  NCollection_Array1<double> aKnots(2);
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = 1;
  NCollection_Array1<int> aMultiplicities(2);
  aMultiplicities.Init(3);
  NCollection_Array1<double> aWeights(3);
  aWeights.Init(theWeight);
  return new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMultiplicities, 2);
}

void checkUnitWeights(const occ::handle<Geom2d_BSplineCurve>& theCurve)
{
  ASSERT_EQ(theCurve->WeightsArray().Lower(), 1);
  ASSERT_EQ(theCurve->WeightsArray().Upper(), theCurve->NbPoles());
  for (const double aWeight : theCurve->WeightsArray())
  {
    EXPECT_EQ(aWeight, 1.0);
  }
  EXPECT_FALSE(theCurve->IsRational());
  EXPECT_EQ(theCurve->Weights(), nullptr);
}
} // namespace

class Geom2d_BSplineCurve_Test : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Create a simple BSpline curve for testing
    NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
    aPoles(1) = gp_Pnt2d(0, 0);
    aPoles(2) = gp_Pnt2d(1, 1);
    aPoles(3) = gp_Pnt2d(2, 1);
    aPoles(4) = gp_Pnt2d(3, 0);

    NCollection_Array1<double> aKnots(1, 2);
    aKnots(1) = 0.0;
    aKnots(2) = 1.0;

    NCollection_Array1<int> aMults(1, 2);
    aMults(1) = 4;
    aMults(2) = 4;

    myOriginalCurve = new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3);
  }

  occ::handle<Geom2d_BSplineCurve> myOriginalCurve;
};

TEST_F(Geom2d_BSplineCurve_Test, CopyConstructorBasicProperties)
{
  // Test copy constructor
  occ::handle<Geom2d_BSplineCurve> aCopiedCurve = new Geom2d_BSplineCurve(*myOriginalCurve);

  // Verify basic properties are identical
  EXPECT_EQ(myOriginalCurve->Degree(), aCopiedCurve->Degree());
  EXPECT_EQ(myOriginalCurve->NbPoles(), aCopiedCurve->NbPoles());
  EXPECT_EQ(myOriginalCurve->NbKnots(), aCopiedCurve->NbKnots());
  EXPECT_EQ(myOriginalCurve->IsPeriodic(), aCopiedCurve->IsPeriodic());
  EXPECT_EQ(myOriginalCurve->IsRational(), aCopiedCurve->IsRational());
}

TEST_F(Geom2d_BSplineCurve_Test, CopyConstructorPoles)
{
  occ::handle<Geom2d_BSplineCurve> aCopiedCurve = new Geom2d_BSplineCurve(*myOriginalCurve);

  // Verify all poles are identical
  for (int i = 1; i <= myOriginalCurve->NbPoles(); ++i)
  {
    gp_Pnt2d anOrigPole = myOriginalCurve->Pole(i);
    gp_Pnt2d aCopyPole  = aCopiedCurve->Pole(i);
    EXPECT_TRUE(anOrigPole.IsEqual(aCopyPole, 1e-10));
  }
}

TEST_F(Geom2d_BSplineCurve_Test, CopyConstructorKnots)
{
  occ::handle<Geom2d_BSplineCurve> aCopiedCurve = new Geom2d_BSplineCurve(*myOriginalCurve);

  // Verify all knots are identical
  for (int i = 1; i <= myOriginalCurve->NbKnots(); ++i)
  {
    EXPECT_DOUBLE_EQ(myOriginalCurve->Knot(i), aCopiedCurve->Knot(i));
    EXPECT_EQ(myOriginalCurve->Multiplicity(i), aCopiedCurve->Multiplicity(i));
  }
}

TEST_F(Geom2d_BSplineCurve_Test, CopyMethodUsesOptimizedConstructor)
{
  // Test that Copy() method uses the optimized copy constructor
  occ::handle<Geom2d_Geometry>     aCopiedGeom  = myOriginalCurve->Copy();
  occ::handle<Geom2d_BSplineCurve> aCopiedCurve = occ::down_cast<Geom2d_BSplineCurve>(aCopiedGeom);

  EXPECT_FALSE(aCopiedCurve.IsNull());

  // Verify the copy is functionally identical
  EXPECT_EQ(myOriginalCurve->Degree(), aCopiedCurve->Degree());
  EXPECT_EQ(myOriginalCurve->NbPoles(), aCopiedCurve->NbPoles());

  // Test evaluation at several points
  for (double u = 0.0; u <= 1.0; u += 0.25)
  {
    gp_Pnt2d anOrigPnt = myOriginalCurve->Value(u);
    gp_Pnt2d aCopyPnt  = aCopiedCurve->Value(u);
    EXPECT_TRUE(anOrigPnt.IsEqual(aCopyPnt, 1e-10));
  }
}

TEST_F(Geom2d_BSplineCurve_Test, RationalCurveCopyConstructor)
{
  // Create a rational BSpline curve
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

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

  occ::handle<Geom2d_BSplineCurve> aRationalCurve =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2);
  occ::handle<Geom2d_BSplineCurve> aCopiedRational = new Geom2d_BSplineCurve(*aRationalCurve);

  EXPECT_TRUE(aCopiedRational->IsRational());

  // Verify weights are copied correctly
  for (int i = 1; i <= aRationalCurve->NbPoles(); ++i)
  {
    EXPECT_DOUBLE_EQ(aRationalCurve->Weight(i), aCopiedRational->Weight(i));
  }
}

TEST_F(Geom2d_BSplineCurve_Test, Evaluation_D0)
{
  gp_Pnt2d aPnt;
  myOriginalCurve->D0(0.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt2d(0, 0), 1e-10));
  myOriginalCurve->D0(1.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt2d(3, 0), 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, Evaluation_D1)
{
  gp_Pnt2d aPnt;
  gp_Vec2d aV1;
  myOriginalCurve->D1(0.5, aPnt, aV1);
  EXPECT_GT(aV1.Magnitude(), 0.0);
}

TEST_F(Geom2d_BSplineCurve_Test, Evaluation_D2)
{
  gp_Pnt2d aPnt;
  gp_Vec2d aV1, aV2;
  myOriginalCurve->D2(0.5, aPnt, aV1, aV2);
  EXPECT_GT(aV1.Magnitude(), 0.0);
}

TEST(Geom2d_BSplineCurve_EvaluationTest, FlatKnotsMatchCompressedKnots)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 10);
  for (int anIndex = 1; anIndex <= aPoles.Upper(); ++anIndex)
  {
    const double aX = static_cast<double>(anIndex - 1);
    aPoles(anIndex) = gp_Pnt2d(aX, std::sin(aX));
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
  Geom2d_BSplineCurve aCurve(aPoles, aWeights, aKnots, aMults, 3);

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
    gp_Pnt2d aRefPoint;
    gp_Vec2d aRefD1, aRefD2, aRefD3;
    evaluateWithCompressedKnots(aCurve, aParameter, aRefPoint, aRefD1, aRefD2, aRefD3);

    gp_Pnt2d aPoint;
    aCurve.D0(aParameter, aPoint);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));

    gp_Vec2d aD1;
    aCurve.D1(aParameter, aPoint, aD1);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));
    expectVectorNear(aD1, aRefD1);

    gp_Vec2d aD2;
    aCurve.D2(aParameter, aPoint, aD1, aD2);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));
    expectVectorNear(aD1, aRefD1);
    expectVectorNear(aD2, aRefD2);

    gp_Vec2d aD3;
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

TEST_F(Geom2d_BSplineCurve_Test, Evaluation_DN)
{
  gp_Vec2d aDN1 = myOriginalCurve->DN(0.5, 1);
  EXPECT_GT(aDN1.Magnitude(), 0.0);
  // DN(4) for degree 3 should be zero
  gp_Vec2d aDN4 = myOriginalCurve->DN(0.5, 4);
  EXPECT_NEAR(aDN4.Magnitude(), 0.0, 1e-10);
}

TEST_F(Geom2d_BSplineCurve_Test, StartEndPoints)
{
  gp_Pnt2d aStart = myOriginalCurve->StartPoint();
  gp_Pnt2d anEnd  = myOriginalCurve->EndPoint();
  EXPECT_TRUE(aStart.IsEqual(gp_Pnt2d(0, 0), 1e-10));
  EXPECT_TRUE(anEnd.IsEqual(gp_Pnt2d(3, 0), 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, Properties)
{
  EXPECT_EQ(myOriginalCurve->Degree(), 3);
  EXPECT_FALSE(myOriginalCurve->IsPeriodic());
  EXPECT_FALSE(myOriginalCurve->IsRational());
  EXPECT_FALSE(myOriginalCurve->IsClosed());
  EXPECT_TRUE(myOriginalCurve->IsCN(3));
}

TEST_F(Geom2d_BSplineCurve_Test, SetPole)
{
  gp_Pnt2d aNewPole(1, 5);
  myOriginalCurve->SetPole(2, aNewPole);
  EXPECT_TRUE(myOriginalCurve->Pole(2).IsEqual(aNewPole, 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, IncreaseDegree)
{
  gp_Pnt2d aValBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->IncreaseDegree(5);
  EXPECT_EQ(myOriginalCurve->Degree(), 5);
  gp_Pnt2d aValAfter = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, InsertKnot)
{
  gp_Pnt2d aValBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->InsertKnot(0.5);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 3);
  gp_Pnt2d aValAfter = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, RemoveKnot)
{
  myOriginalCurve->InsertKnot(0.5);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 3);

  bool isRemoved = myOriginalCurve->RemoveKnot(2, 0, 1e-6);
  EXPECT_TRUE(isRemoved);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 2);
}

TEST_F(Geom2d_BSplineCurve_Test, Segment)
{
  gp_Pnt2d aP25 = myOriginalCurve->Value(0.25);
  gp_Pnt2d aP75 = myOriginalCurve->Value(0.75);

  myOriginalCurve->Segment(0.25, 0.75);
  EXPECT_NEAR(myOriginalCurve->FirstParameter(), 0.25, 1e-10);
  EXPECT_NEAR(myOriginalCurve->LastParameter(), 0.75, 1e-10);
  EXPECT_TRUE(myOriginalCurve->StartPoint().IsEqual(aP25, 1e-6));
  EXPECT_TRUE(myOriginalCurve->EndPoint().IsEqual(aP75, 1e-6));
}

TEST_F(Geom2d_BSplineCurve_Test, Reverse)
{
  gp_Pnt2d aStart = myOriginalCurve->StartPoint();
  gp_Pnt2d anEnd  = myOriginalCurve->EndPoint();
  myOriginalCurve->Reverse();
  EXPECT_TRUE(myOriginalCurve->StartPoint().IsEqual(anEnd, 1e-10));
  EXPECT_TRUE(myOriginalCurve->EndPoint().IsEqual(aStart, 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, Resolution)
{
  double aUTol = 0.0;
  myOriginalCurve->Resolution(1.0, aUTol);
  EXPECT_GT(aUTol, 0.0);
}

TEST_F(Geom2d_BSplineCurve_Test, Transform)
{
  gp_Trsf2d aTrsf;
  aTrsf.SetTranslation(gp_Vec2d(10, 20));
  gp_Pnt2d aPtBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->Transform(aTrsf);
  gp_Pnt2d aPtAfter = myOriginalCurve->Value(0.5);
  EXPECT_NEAR(aPtAfter.X(), aPtBefore.X() + 10.0, 1e-10);
  EXPECT_NEAR(aPtAfter.Y(), aPtBefore.Y() + 20.0, 1e-10);
}

TEST_F(Geom2d_BSplineCurve_Test, PeriodicCurve)
{
  // Periodic BSpline: degree 3, 6 knots of mult 1 -> NbPoles = 1+4 = 5
  NCollection_Array1<gp_Pnt2d> aPoles(1, 5);
  aPoles(1) = gp_Pnt2d(1, 0);
  aPoles(2) = gp_Pnt2d(0.309, 0.951);
  aPoles(3) = gp_Pnt2d(-0.809, 0.588);
  aPoles(4) = gp_Pnt2d(-0.809, -0.588);
  aPoles(5) = gp_Pnt2d(0.309, -0.951);

  NCollection_Array1<double> aKnots(1, 6);
  for (int i = 1; i <= 6; ++i)
  {
    aKnots(i) = (i - 1) * 0.2;
  }

  NCollection_Array1<int> aMults(1, 6);
  aMults.Init(1);

  occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3, true);
  EXPECT_TRUE(aCurve->IsPeriodic());

  for (const double aParameter : {-0.1, 0.0, 0.2, 0.5, 1.0, 1.1})
  {
    gp_Pnt2d aRefPoint, aPoint;
    gp_Vec2d aRefD1, aRefD2, aRefD3, aD1, aD2, aD3;
    evaluateWithCompressedKnots(*aCurve, aParameter, aRefPoint, aRefD1, aRefD2, aRefD3);
    aCurve->D3(aParameter, aPoint, aD1, aD2, aD3);
    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, 1.0e-12));
    expectVectorNear(aD1, aRefD1);
    expectVectorNear(aD2, aRefD2);
    expectVectorNear(aD3, aRefD3);
  }

  gp_Pnt2d aVal1 = aCurve->Value(0.5);
  aCurve->SetNotPeriodic();
  EXPECT_FALSE(aCurve->IsPeriodic());

  gp_Pnt2d aVal2 = aCurve->Value(0.5);
  EXPECT_TRUE(aVal1.IsEqual(aVal2, 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, WeightsAccess_NonRational)
{
  const NCollection_Array1<double>* aWeights = myOriginalCurve->Weights();
  EXPECT_EQ(aWeights, nullptr);
}

TEST_F(Geom2d_BSplineCurve_Test, KnotAccess)
{
  EXPECT_DOUBLE_EQ(myOriginalCurve->Knot(1), 0.0);
  EXPECT_DOUBLE_EQ(myOriginalCurve->Knot(2), 1.0);

  const NCollection_Array1<double>& aKnots = myOriginalCurve->Knots();
  EXPECT_EQ(aKnots.Length(), 2);

  const NCollection_Array1<int>& aMults = myOriginalCurve->Multiplicities();
  EXPECT_EQ(aMults.Length(), 2);
  EXPECT_EQ(aMults(1), 4);
}

TEST_F(Geom2d_BSplineCurve_Test, CopyIndependence)
{
  occ::handle<Geom2d_BSplineCurve> aCopy = new Geom2d_BSplineCurve(*myOriginalCurve);
  myOriginalCurve->SetPole(2, gp_Pnt2d(10, 10));
  EXPECT_FALSE(aCopy->Pole(2).IsEqual(gp_Pnt2d(10, 10), 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, SetWeight)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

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

  occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2);

  gp_Pnt2d aMidBefore = aCurve->Value(0.5);
  aCurve->SetWeight(2, 5.0);
  EXPECT_DOUBLE_EQ(aCurve->Weight(2), 5.0);
  EXPECT_TRUE(aCurve->IsRational());

  gp_Pnt2d aMidAfter = aCurve->Value(0.5);
  EXPECT_GT(aMidAfter.Y(), aMidBefore.Y());
}

TEST_F(Geom2d_BSplineCurve_Test, MovePoint)
{
  gp_Pnt2d aTarget(1.5, 0.8);
  int      aFirst = 0, aLast = 0;
  myOriginalCurve->MovePoint(0.5, aTarget, 1, myOriginalCurve->NbPoles(), aFirst, aLast);
  EXPECT_GT(aFirst, 0);
  gp_Pnt2d aMoved = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aMoved.IsEqual(aTarget, 1e-6));
}

TEST_F(Geom2d_BSplineCurve_Test, LocateU)
{
  myOriginalCurve->InsertKnot(0.5);
  int anI1 = 0, anI2 = 0;
  myOriginalCurve->LocateU(0.25, 1e-10, anI1, anI2);
  EXPECT_GE(anI1, 1);
  EXPECT_LE(anI2, myOriginalCurve->NbKnots());
}

TEST_F(Geom2d_BSplineCurve_Test, LocalD1)
{
  myOriginalCurve->InsertKnot(0.5);
  gp_Pnt2d aPnt, aPntL;
  gp_Vec2d aV1, aV1L;
  myOriginalCurve->D1(0.25, aPnt, aV1);
  myOriginalCurve->LocalD1(0.25, 1, 2, aPntL, aV1L);
  EXPECT_TRUE(aPnt.IsEqual(aPntL, 1e-10));
  EXPECT_NEAR(aV1.X(), aV1L.X(), 1e-10);
  EXPECT_NEAR(aV1.Y(), aV1L.Y(), 1e-10);
}

TEST_F(Geom2d_BSplineCurve_Test, RationalCurveSegment)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(1, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(0, 1);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 1.0 / sqrt(2.0);
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2);

  gp_Pnt2d aMid = aCurve->Value(0.5);
  aCurve->Segment(0.25, 0.75);
  gp_Pnt2d aMidAfter = aCurve->Value(0.5);
  EXPECT_TRUE(aMid.IsEqual(aMidAfter, 1e-6));
  EXPECT_TRUE(aCurve->IsRational());
}

TEST_F(Geom2d_BSplineCurve_Test, ClosedCurve)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);
  aPoles(4) = gp_Pnt2d(0, 0);

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 4;
  aMults(2) = 4;

  occ::handle<Geom2d_BSplineCurve> aCurve = new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3);
  EXPECT_TRUE(aCurve->IsClosed());
}

TEST_F(Geom2d_BSplineCurve_Test, InsertKnots_Multiple)
{
  NCollection_Array1<double> aNewKnots(1, 2);
  aNewKnots(1) = 0.25;
  aNewKnots(2) = 0.75;

  NCollection_Array1<int> aNewMults(1, 2);
  aNewMults(1) = 1;
  aNewMults(2) = 1;

  gp_Pnt2d aValBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->InsertKnots(aNewKnots, aNewMults);
  EXPECT_EQ(myOriginalCurve->NbKnots(), 4);
  gp_Pnt2d aValAfter = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom2d_BSplineCurve_Test, WeightsArray_NonRational_ReturnsUnitWeights)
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

TEST_F(Geom2d_BSplineCurve_Test, WeightsArray_Rational_ReturnsOwning)
{
  // Create a rational BSpline
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 1);
  aPoles(4) = gp_Pnt2d(3, 0);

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

  occ::handle<Geom2d_BSplineCurve> aRational =
    new Geom2d_BSplineCurve(aPoles, aWeightsIn, aKnots, aMults, 3);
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

TEST(Geom2dBSplineCurveTest, IsG1_PeriodicTranslatedIntervals_CheckCornersAndTheSeam)
{
  NCollection_Array1<gp_Pnt2d> aPoles(4);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(4, 0);
  aPoles.ChangeAt(2) = gp_Pnt2d(4, 4);
  aPoles.ChangeAt(3) = gp_Pnt2d(0, 4);
  NCollection_Array1<double> aKnots(5);
  NCollection_Array1<int>    aMults(5);
  aMults.Init(1);
  for (size_t anIndex = 0; anIndex < aKnots.Size(); ++anIndex)
  {
    aKnots.ChangeAt(anIndex) = static_cast<double>(anIndex);
  }
  const occ::handle<Geom2d_BSplineCurve> aSource =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1, true);
  for (const double aShift : {-8.0, 0.0, 4.0, 12.0})
  {
    EXPECT_TRUE(aSource->IsG1(aShift + 0.25, aShift + 0.75, Precision::Angular()));
    EXPECT_FALSE(aSource->IsG1(aShift + 0.25, aShift + 1.75, Precision::Angular()));
    EXPECT_FALSE(aSource->IsG1(aShift - 0.25, aShift + 0.25, Precision::Angular()));
    EXPECT_FALSE(aSource->IsG1(aShift + 0.25, aShift + 4.25, Precision::Angular()));
  }
  EXPECT_EQ(aSource->FirstParameter(), 0.0);
  EXPECT_EQ(aSource->LastParameter(), 4.0);
}

TEST(Geom2d_BSplineCurve_EvaluationTest, OutsideDomainContinuesNearestNonemptyEndSpan)
{
  // Repeated end knots leave two nonempty spans. The Taylor polynomial inside each
  // span gives its exact cubic continuation outside the domain.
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
  aMults(4)                               = 2;
  aMults(6)                               = 2;
  occ::handle<Geom2d_BSplineCurve> aCurve = new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3);
  ASSERT_EQ(aCurve->FirstParameter(), 3.0);
  ASSERT_EQ(aCurve->LastParameter(), 5.0);
  Geom2dAdaptor_Curve anAdaptor(aCurve);

  const std::pair<double, double> aCases[] = {{1.5, 3.5},
                                              {std::nextafter(3.0, 0.0), 3.5},
                                              {3.0, 3.5},
                                              {5.0, 4.5},
                                              {std::nextafter(5.0, 6.0), 4.5},
                                              {6.5, 4.5}};
  for (const auto& [aParameter, aCenter] : aCases)
  {
    const Geom2d_Curve::ResD3 aJet = aCurve->EvalD3(aCenter);
    const double              aH   = aParameter - aCenter;
    const gp_Pnt2d anExpected(aJet.Point.XY() + aJet.D1.XY() * aH + aJet.D2.XY() * (aH * aH / 2.0)
                              + aJet.D3.XY() * (aH * aH * aH / 6.0));

    const gp_Pnt2d aPoint = aCurve->EvalD0(aParameter);
    ASSERT_TRUE(std::isfinite(aPoint.X()) && std::isfinite(aPoint.Y())) << "U=" << aParameter;
    EXPECT_LT(aPoint.Distance(anExpected), 1.0e-9) << "U=" << aParameter;
    EXPECT_LT(anAdaptor.EvalD0(aParameter).Distance(anExpected), 1.0e-9) << "U=" << aParameter;
  }
}

TEST(Geom2d_BSplineCurve_EvaluationTest, LocalEvaluationContinuesSelectedSpan)
{
  // Degree 1, knots 0 1 2 with multiplicities 2 1 2, pole X 0 1 0: X = U on [0, 1] and
  // X = 2 - U on [1, 2]. The knot bounds select the polynomial, also outside its interval
  // and on either side of the C0 knot.
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0.0, 0.0);
  aPoles(2) = gp_Pnt2d(1.0, 0.0);
  aPoles(3) = gp_Pnt2d(0.0, 0.0);
  NCollection_Array1<double> aKnots(1, 3);
  NCollection_Array1<int>    aMults(1, 3);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aKnots(3) = 2.0;
  aMults(1) = 2;
  aMults(2) = 1;
  aMults(3) = 2;
  const Geom2d_BSplineCurve aCurve(aPoles, aKnots, aMults, 1);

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
                         {1.0, 2, 3, 1.0, -1.0}};
  for (const Case& aCase : aCases)
  {
    gp_Pnt2d aPoint;
    gp_Vec2d aD1;
    aCurve.LocalD1(aCase.Parameter, aCase.FromK1, aCase.ToK2, aPoint, aD1);
    EXPECT_NEAR(aPoint.X(), aCase.X, 1.0e-14) << "U=" << aCase.Parameter << " K=" << aCase.FromK1;
    EXPECT_NEAR(aD1.X(), aCase.D1X, 1.0e-14) << "U=" << aCase.Parameter << " K=" << aCase.FromK1;
  }
}

TEST(Geom2d_BSplineCurve_EvaluationTest, LocalBoundsAfterDomainContinueLastSpan)
{
  // Knot bounds [2, 3] extend past the last knot and select the last span for extrapolation.
  const std::array<double, 2>            aKnotValues{3.14159265359, 6.28318530718};
  const std::array<int, 2>               aMultValues{2, 2};
  const std::array<gp_Pnt2d, 2>          aPoleValues{gp_Pnt2d(aKnotValues[0], 1.875),
                                            gp_Pnt2d(aKnotValues[1], 1.875)};
  const std::array<double, 2>            aWeightValues{1.0, 2.0};
  const occ::handle<Geom2d_BSplineCurve> aCurve = new Geom2d_BSplineCurve(
    NCollection_Array1<gp_Pnt2d>(aPoleValues.front(), aPoleValues.size(), true),
    NCollection_Array1<double>(aWeightValues.front(), aWeightValues.size(), true),
    NCollection_Array1<double>(aKnotValues.front(), aKnotValues.size(), true),
    NCollection_Array1<int>(aMultValues.front(), aMultValues.size(), true),
    1);
  const double aRight = std::nextafter(aKnotValues[1], 7.0);

  gp_Pnt2d aPoint;
  gp_Vec2d aD1;
  ASSERT_NO_THROW(aCurve->LocalD1(aRight, 2, 3, aPoint, aD1));
  const Geom2d_Curve::ResD1 anExpected = aCurve->EvalD1(aRight);
  EXPECT_LT(aPoint.Distance(anExpected.Point), 1.0e-12);
  EXPECT_LT((aD1 - anExpected.D1).Magnitude(), 1.0e-12);

  Geom2dAdaptor_Curve anAdaptor(aCurve, aRight, std::nextafter(aRight, 7.0));
  Geom2d_Curve::ResD1 anActual;
  ASSERT_NO_THROW(anActual = anAdaptor.EvalD1(aRight));
  EXPECT_LT(anActual.Point.Distance(anExpected.Point), 1.0e-12);
  EXPECT_LT((anActual.D1 - anExpected.D1).Magnitude(), 1.0e-12);
}

//==================================================================================================

TEST(Geom2d_BSplineCurveTest, Segment_TwoUlpAndCoincidentBounds_ValidCurve)
{
  constexpr double             aPi = 0x1.921fb54442d18p+1;
  NCollection_Array1<double>   aKnots(1, 23);
  NCollection_Array1<int>      aMults(1, 23);
  NCollection_Array1<gp_Pnt2d> aPoles(1, 25);
  for (int anIndex = 1; anIndex <= 23; ++anIndex)
  {
    aKnots(anIndex) = 2.0 * aPi * (anIndex - 1) / 22;
    aMults(anIndex) = anIndex == 1 || anIndex == 23 ? 4 : 1;
  }
  aKnots(12) = std::nextafter(aPi, 0.0);
  aKnots(23) = 2.0 * aPi;
  for (int anIndex = 1; anIndex <= 25; ++anIndex)
  {
    aPoles(anIndex).SetCoord(2.0 * anIndex - 1.0, 2.0 * anIndex);
  }
  const Geom2d_BSplineCurve anOriginal(aPoles, aKnots, aMults, 3, false);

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
      Geom2d_BSplineCurve aCurve(aPoles, aKnots, aMults, 3, false);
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

TEST(Geom2d_BSplineCurveTest, ExplicitEqualWeightsAreNotStored)
{
  NCollection_Array1<gp_Pnt2d> aPoles(3);
  aPoles.ChangeAt(0) = {0, 0};
  aPoles.ChangeAt(1) = {4, 8};
  aPoles.ChangeAt(2) = {8, 0};
  NCollection_Array1<double> aKnots(2);
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = 1;
  NCollection_Array1<int> aMultiplicities(2);
  aMultiplicities.Init(3);
  NCollection_Array1<double> aWeights(3);
  aWeights.Init(7.9);
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMultiplicities, 2);
  EXPECT_FALSE(aCurve->IsRational());
  EXPECT_EQ(aCurve->Weight(1), 1.0);
  EXPECT_EQ(aCurve->Weights(), nullptr);
  EXPECT_EQ(aCurve->WeightsArray().At(0), 1.0);
  const occ::handle<Geom2d_BSplineCurve> aCopy =
    occ::down_cast<Geom2d_BSplineCurve>(aCurve->Copy());
  ASSERT_FALSE(aCopy.IsNull());
  EXPECT_EQ(aCopy->Weight(1), 1.0);
  aCopy->SetWeight(2, 9.3);
  EXPECT_TRUE(aCopy->IsRational());
  EXPECT_EQ(aCopy->Weight(1), 1.0);
  EXPECT_EQ(aCopy->Weight(2), 9.3);
  EXPECT_EQ(aCurve->Weight(2), 1.0);
}

//==================================================================================================

TEST(Geom2d_BSplineCurveTest, ExplicitUnitWeightsEqualImplicitUnits)
{
  const occ::handle<Geom2d_BSplineCurve> anExplicit = equalWeightSpline(1);
  const occ::handle<Geom2d_BSplineCurve> anImplicit =
    new Geom2d_BSplineCurve(anExplicit->Poles(),
                            anExplicit->Knots(),
                            anExplicit->Multiplicities(),
                            anExplicit->Degree());
  EXPECT_EQ(anExplicit->Weights(), nullptr);
  EXPECT_EQ(anImplicit->Weights(), nullptr);
  anImplicit->SetWeight(2, 1);
  EXPECT_FALSE(anImplicit->IsRational());
  for (int anIndex = 0; anIndex <= 20; ++anIndex)
  {
    const double aParameter = static_cast<double>(anIndex) / 20;
    EXPECT_EQ(anImplicit->EvalD0(aParameter).X(), anExplicit->EvalD0(aParameter).X());
    EXPECT_EQ(anImplicit->EvalD0(aParameter).Y(), anExplicit->EvalD0(aParameter).Y());
  }
}

//==================================================================================================

TEST(Geom2d_BSplineCurveTest, EqualWeightKnotRemovalKeepsPoleIndexBounds)
{
  for (const double aWeight : {1.0, 7.9})
  {
    NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
    aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
    aPoles.ChangeAt(1) = gp_Pnt2d(1, 0);
    NCollection_Array1<double> aWeights(1, 2), aKnots(1, 2);
    aWeights.Init(aWeight);
    aKnots.ChangeAt(0) = 0;
    aKnots.ChangeAt(1) = 1;
    NCollection_Array1<int> aMults(1, 2);
    aMults.Init(2);
    Geom2d_BSplineCurve aCurve(aPoles, aWeights, aKnots, aMults, 1);
    aCurve.InsertKnot(.5, 1, 0);
    ASSERT_TRUE(aCurve.RemoveKnot(2, 0, 1e-12));
    ASSERT_EQ(aCurve.WeightsArray().Lower(), 1);
    ASSERT_EQ(aCurve.WeightsArray().Upper(), aCurve.NbPoles());
    EXPECT_FALSE(aCurve.IsRational());
    for (int aPole = 1; aPole <= aCurve.NbPoles(); ++aPole)
    {
      EXPECT_EQ(aCurve.Weight(aPole), 1.0);
    }
    for (const double aParameter : {0.0, .5, 1.0})
    {
      EXPECT_NEAR(aCurve.EvalD0(aParameter).Distance(gp_Pnt2d(aParameter, 0)), 0, 1e-12);
    }
  }
}

//==================================================================================================

TEST(Geom2d_BSplineCurveTest, ReturningToEqualWeightsDropsStorage)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = equalWeightSpline();
  aCurve->SetWeight(2, 9.3);
  EXPECT_TRUE(aCurve->IsRational());
  ASSERT_NE(aCurve->Weights(), nullptr);
  aCurve->SetWeight(2, 1.0);
  checkUnitWeights(aCurve);
  const occ::handle<Geom2d_BSplineCurve> aCopy =
    occ::down_cast<Geom2d_BSplineCurve>(aCurve->Copy());
  checkUnitWeights(aCopy);
  aCopy->SetWeight(1, 2.0);
  EXPECT_EQ(aCurve->Weight(1), 1.0);
}

//==================================================================================================

TEST(Geom2d_BSplineCurveTest, DegreeAndKnotOperationsKeepPolynomialAndGeometry)
{
  for (const double aWeight : std::array<double, 3>{7.9, 1.e200, 1.e-200})
  {
    const occ::handle<Geom2d_BSplineCurve> aSource = equalWeightSpline(aWeight);
    const occ::handle<Geom2d_BSplineCurve> aCurve =
      occ::down_cast<Geom2d_BSplineCurve>(aSource->Copy());
    aCurve->IncreaseDegree(4);
    checkUnitWeights(aCurve);
    aCurve->InsertKnot(.25, 1, 0);
    checkUnitWeights(aCurve);
    ASSERT_TRUE(aCurve->RemoveKnot(2, 0, 1.e-12));
    checkUnitWeights(aCurve);
    for (int anIndex = 0; anIndex <= 20; ++anIndex)
    {
      const double aParameter = static_cast<double>(anIndex) / 20;
      EXPECT_LT(aCurve->EvalD0(aParameter).Distance(aSource->EvalD0(aParameter)), 1.e-11);
    }
    aCurve->Segment(.2, .8, 0);
    checkUnitWeights(aCurve);
    EXPECT_LT(aCurve->EvalD0(.2).Distance(aSource->EvalD0(.2)), 1.e-11);
    EXPECT_LT(aCurve->EvalD0(.8).Distance(aSource->EvalD0(.8)), 1.e-11);
    aCurve->Reverse();
    checkUnitWeights(aCurve);
    EXPECT_LT(aCurve->EvalD0(.2).Distance(aSource->EvalD0(.8)), 1.e-11);
  }
}

//==================================================================================================

TEST(Geom2d_BSplineCurveTest, PeriodicOperationsKeepEqualWeightsPolynomial)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = equalWeightSpline();
  aCurve->SetPole(3, aCurve->Pole(1));
  ASSERT_TRUE(aCurve->IsClosed());
  aCurve->SetPeriodic();
  checkUnitWeights(aCurve);
  EXPECT_TRUE(aCurve->IsPeriodic());
  const gp_Pnt2d aPoint = aCurve->EvalD0(.5);
  aCurve->SetOrigin(2);
  checkUnitWeights(aCurve);
  EXPECT_LT(aCurve->EvalD0(.5).Distance(aPoint), 1.e-11);
  aCurve->SetNotPeriodic();
  checkUnitWeights(aCurve);
  EXPECT_FALSE(aCurve->IsPeriodic());
}

//==================================================================================================

TEST(Geom2d_BSplineCurveTest, PoleInsertionAndRemovalKeepEqualWeightsPolynomial)
{
  NCollection_Array1<gp_Pnt2d> aPoles(5);
  for (size_t anIndex = 0; anIndex < aPoles.Size(); ++anIndex)
  {
    aPoles.ChangeAt(anIndex) = {static_cast<double>(anIndex), static_cast<double>(anIndex % 2)};
  }
  NCollection_Array1<double> aKnots(4);
  for (size_t anIndex = 0; anIndex < aKnots.Size(); ++anIndex)
  {
    aKnots.ChangeAt(anIndex) = static_cast<double>(anIndex);
  }
  NCollection_Array1<int> aMultiplicities(4);
  aMultiplicities.Init(1);
  aMultiplicities.ChangeAt(0) = 3;
  aMultiplicities.ChangeAt(3) = 3;
  NCollection_Array1<double> aWeights(5);
  aWeights.Init(7.9);
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aWeights, aKnots, aMultiplicities, 2);
  aCurve->InsertPoleAfter(2, {2, 4});
  EXPECT_EQ(aCurve->NbPoles(), 6);
  checkUnitWeights(aCurve);
  aCurve->RemovePole(3);
  EXPECT_EQ(aCurve->NbPoles(), 5);
  checkUnitWeights(aCurve);
}

//==================================================================================================

TEST(Geom2d_BSplineCurveTest, RationalClassificationAndGeometryAreIndependentOfWeightScale)
{
  const occ::handle<Geom2d_BSplineCurve> aReference = equalWeightSpline(1);
  aReference->SetWeight(2, 1.1);
  for (const double aScale : std::array<double, 2>{1.e-307, 1.e200})
  {
    NCollection_Array1<double> aWeights(1, 3);
    aWeights.Init(aScale);
    aWeights.SetValue(2, 1.1 * aScale);
    const occ::handle<Geom2d_BSplineCurve> aCurve =
      new Geom2d_BSplineCurve(aReference->Poles(),
                              aWeights,
                              aReference->Knots(),
                              aReference->Multiplicities(),
                              aReference->Degree());
    EXPECT_TRUE(aCurve->IsRational());
    for (int anIndex = 0; anIndex <= 20; ++anIndex)
    {
      const double   aParameter = static_cast<double>(anIndex) / 20;
      const gp_Pnt2d aPoint     = aCurve->EvalD0(aParameter);
      EXPECT_TRUE(std::isfinite(aPoint.X()));
      EXPECT_TRUE(std::isfinite(aPoint.Y()));
      EXPECT_LT(aPoint.Distance(aReference->EvalD0(aParameter)), 1.e-11);
    }
  }
}

TEST(Geom2d_BSplineCurveTest, IsG1TranslatedPeriodicIntervalsAndSeam)
{
  NCollection_Array1<gp_Pnt2d> aPoles(size_t{4});
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(4, 0);
  aPoles.ChangeAt(2) = gp_Pnt2d(4, 4);
  aPoles.ChangeAt(3) = gp_Pnt2d(0, 4);

  NCollection_Array1<double> aKnots(size_t{5});
  NCollection_Array1<int>    aMults(size_t{5});
  aMults.Init(1);
  for (size_t i = 0; i < aKnots.Size(); ++i)
  {
    aKnots.ChangeAt(i) = static_cast<double>(i);
  }
  const Geom2d_BSplineCurve aCurve(aPoles, aKnots, aMults, 1, true);
  for (const double aShift : {-8., 0., 4., 12.})
  {
    EXPECT_TRUE(aCurve.IsG1(aShift + .25, aShift + .75, Precision::Angular()));
    EXPECT_FALSE(aCurve.IsG1(aShift + .25, aShift + 1.75, Precision::Angular()));
    EXPECT_FALSE(aCurve.IsG1(aShift + 3.75, aShift + 4.25, Precision::Angular()));
    EXPECT_FALSE(aCurve.IsG1(aShift, aShift, Precision::Angular()));
    EXPECT_FALSE(aCurve.IsG1(aShift + .25, aShift + 8.25, Precision::Angular()));
  }
}
