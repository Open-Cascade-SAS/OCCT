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

#include <cmath>
#include <array>

#include <Geom2d_BezierCurve.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>
#include <gp_Trsf2d.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>

TEST(Geom2d_BezierCurve_ControlTest, EqualWeightsAreNotStored)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(4, 8);
  aPoles.ChangeAt(2) = gp_Pnt2d(8, 0);
  NCollection_Array1<double> aWeights(1, 3);
  aWeights.Init(7.9);
  const Geom2d_BezierCurve aCurve(aPoles, aWeights);
  const Geom2d_BezierCurve aCopy(aCurve);
  EXPECT_FALSE(aCurve.IsRational());
  EXPECT_FALSE(aCopy.IsRational());
  EXPECT_EQ(aCurve.Weights(), nullptr);
  EXPECT_EQ(aCopy.Weights(), nullptr);
  for (int anIndex = 1; anIndex <= 3; ++anIndex)
  {
    EXPECT_EQ(aCurve.Weight(anIndex), 1.0);
    EXPECT_EQ(aCurve.WeightsArray().At(static_cast<size_t>(anIndex - 1)), 1.0);
    EXPECT_EQ(aCopy.Weight(anIndex), 1.0);
  }
}

TEST(Geom2d_BezierCurve_ControlTest, EqualizingWeightsDropsStorage)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(4, 8);
  aPoles.ChangeAt(2) = gp_Pnt2d(8, 0);
  NCollection_Array1<double> aWeights(1, 3);
  aWeights.Init(2.0);
  aWeights.ChangeAt(1) = 3.0;
  Geom2d_BezierCurve aCurve(aPoles, aWeights);
  aCurve.SetWeight(2, 2.0);
  EXPECT_FALSE(aCurve.IsRational());
  EXPECT_EQ(aCurve.Weights(), nullptr);
  EXPECT_EQ(aCurve.Weight(2), 1.0);
  // Next weight is relative to unit weights: (4, 1, 1).
  aCurve.SetWeight(1, 4.0);
  EXPECT_TRUE(aCurve.IsRational());
  EXPECT_EQ(aCurve.Weight(2), 1.0);
  EXPECT_EQ(aCurve.Weight(3), 1.0);
  const gp_Pnt2d aPoint = aCurve.EvalD0(0.5);
  EXPECT_NEAR(aPoint.X(), 16.0 / 7.0, 1.0e-12);
  EXPECT_NEAR(aPoint.Y(), 16.0 / 7.0, 1.0e-12);
}

TEST(Geom2d_BezierCurve_ControlTest, RationalityIsIndependentOfCommonWeightScale)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(4, 8);
  aPoles.ChangeAt(2) = gp_Pnt2d(8, 0);
  for (const double aScale : {3.0e-308, 1.0, 1.0e300})
  {
    NCollection_Array1<double> aWeights(1, 3);
    aWeights.Init(aScale);
    aWeights.ChangeAt(1) = aScale * (4.0 / 3.0);
    const Geom2d_BezierCurve aCurve(aPoles, aWeights);
    EXPECT_TRUE(aCurve.IsRational()) << aScale;
    const gp_Pnt2d aPoint = aCurve.EvalD0(0.5);
    EXPECT_NEAR(aPoint.Y(), 32.0 / 7.0, 1.0e-12) << aScale;
  }
}

TEST(Geom2d_BezierCurve_ControlTest, EqualWeightsStayPolynomialThroughOperations)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(4, 8);
  aPoles.ChangeAt(2) = gp_Pnt2d(8, 0);
  NCollection_Array1<double> aWeights(1, 3);
  aWeights.Init(7.9);
  Geom2d_BezierCurve aCurve(aPoles, aWeights);
  aCurve.InsertPoleAfter(1, gp_Pnt2d(2, 3));
  aCurve.InsertPoleBefore(1, gp_Pnt2d(-1, 0));
  aCurve.RemovePole(2);
  aCurve.Reverse();
  aCurve.Segment(0.2, 0.8);
  aCurve.Increase(5);
  EXPECT_FALSE(aCurve.IsRational());
  for (int anIndex = 1; anIndex <= aCurve.NbPoles(); ++anIndex)
  {
    EXPECT_EQ(aCurve.Weight(anIndex), 1.0);
  }
  // Pole inserted with another weight: weights then differ.
  aCurve.InsertPoleAfter(1, gp_Pnt2d(2, 3), 7.9);
  EXPECT_TRUE(aCurve.IsRational());
  Geom2d_BezierCurve anImplicit(aPoles);
  anImplicit.SetWeight(2, 1.0);
  EXPECT_FALSE(anImplicit.IsRational());
  EXPECT_EQ(anImplicit.Weights(), nullptr);
}

class Geom2d_BezierCurve_Test : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Create a simple Bezier curve for testing
    NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
    aPoles(1) = gp_Pnt2d(0, 0);
    aPoles(2) = gp_Pnt2d(1, 1);
    aPoles(3) = gp_Pnt2d(2, 1);
    aPoles(4) = gp_Pnt2d(3, 0);

    myOriginalCurve = new Geom2d_BezierCurve(aPoles);
  }

  occ::handle<Geom2d_BezierCurve> myOriginalCurve;
};

TEST_F(Geom2d_BezierCurve_Test, CopyConstructorBasicProperties)
{
  // Test copy constructor
  occ::handle<Geom2d_BezierCurve> aCopiedCurve = new Geom2d_BezierCurve(*myOriginalCurve);

  // Verify basic properties are identical
  EXPECT_EQ(myOriginalCurve->Degree(), aCopiedCurve->Degree());
  EXPECT_EQ(myOriginalCurve->NbPoles(), aCopiedCurve->NbPoles());
  EXPECT_EQ(myOriginalCurve->IsRational(), aCopiedCurve->IsRational());
  EXPECT_EQ(myOriginalCurve->IsClosed(), aCopiedCurve->IsClosed());
}

TEST_F(Geom2d_BezierCurve_Test, CopyConstructorPoles)
{
  occ::handle<Geom2d_BezierCurve> aCopiedCurve = new Geom2d_BezierCurve(*myOriginalCurve);

  // Verify all poles are identical
  for (int i = 1; i <= myOriginalCurve->NbPoles(); ++i)
  {
    gp_Pnt2d anOrigPole = myOriginalCurve->Pole(i);
    gp_Pnt2d aCopyPole  = aCopiedCurve->Pole(i);
    EXPECT_TRUE(anOrigPole.IsEqual(aCopyPole, 1e-10));
  }
}

TEST_F(Geom2d_BezierCurve_Test, CopyMethodUsesOptimizedConstructor)
{
  // Test that Copy() method uses the optimized copy constructor
  occ::handle<Geom2d_Geometry>    aCopiedGeom  = myOriginalCurve->Copy();
  occ::handle<Geom2d_BezierCurve> aCopiedCurve = occ::down_cast<Geom2d_BezierCurve>(aCopiedGeom);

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

TEST_F(Geom2d_BezierCurve_Test, RationalCurveCopyConstructor)
{
  // Create a rational Bezier curve
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 2.0;
  aWeights(3) = 1.0;

  occ::handle<Geom2d_BezierCurve> aRationalCurve  = new Geom2d_BezierCurve(aPoles, aWeights);
  occ::handle<Geom2d_BezierCurve> aCopiedRational = new Geom2d_BezierCurve(*aRationalCurve);

  EXPECT_TRUE(aCopiedRational->IsRational());

  // Verify weights are copied correctly
  for (int i = 1; i <= aRationalCurve->NbPoles(); ++i)
  {
    EXPECT_DOUBLE_EQ(aRationalCurve->Weight(i), aCopiedRational->Weight(i));
  }
}

TEST_F(Geom2d_BezierCurve_Test, CopyIndependence)
{
  occ::handle<Geom2d_BezierCurve> aCopiedCurve = new Geom2d_BezierCurve(*myOriginalCurve);

  // Modify the original curve
  gp_Pnt2d aNewPole(10, 10);
  myOriginalCurve->SetPole(2, aNewPole);

  // Verify the copied curve is not affected
  gp_Pnt2d anOrigPole = aCopiedCurve->Pole(2);
  EXPECT_FALSE(anOrigPole.IsEqual(aNewPole, 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, Evaluation_D0)
{
  gp_Pnt2d aPnt;
  myOriginalCurve->D0(0.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt2d(0, 0), 1e-10));
  myOriginalCurve->D0(1.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt2d(3, 0), 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, Evaluation_D1)
{
  gp_Pnt2d aPnt;
  gp_Vec2d aV1;
  myOriginalCurve->D1(0.5, aPnt, aV1);
  EXPECT_GT(aV1.Magnitude(), 0.0);
}

TEST_F(Geom2d_BezierCurve_Test, Evaluation_D2)
{
  gp_Pnt2d aPnt;
  gp_Vec2d aV1, aV2;
  myOriginalCurve->D2(0.5, aPnt, aV1, aV2);
  EXPECT_GT(aV1.Magnitude(), 0.0);
}

TEST_F(Geom2d_BezierCurve_Test, Evaluation_DN)
{
  gp_Vec2d aDN1 = myOriginalCurve->DN(0.5, 1);
  EXPECT_GT(aDN1.Magnitude(), 0.0);
  gp_Vec2d aDN4 = myOriginalCurve->DN(0.5, 4);
  EXPECT_NEAR(aDN4.Magnitude(), 0.0, 1e-10);
}

TEST_F(Geom2d_BezierCurve_Test, StartEndPoints)
{
  gp_Pnt2d aStart = myOriginalCurve->StartPoint();
  gp_Pnt2d anEnd  = myOriginalCurve->EndPoint();
  EXPECT_TRUE(aStart.IsEqual(gp_Pnt2d(0, 0), 1e-10));
  EXPECT_TRUE(anEnd.IsEqual(gp_Pnt2d(3, 0), 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, Properties)
{
  EXPECT_EQ(myOriginalCurve->Degree(), 3);
  EXPECT_FALSE(myOriginalCurve->IsPeriodic());
  EXPECT_FALSE(myOriginalCurve->IsRational());
  EXPECT_FALSE(myOriginalCurve->IsClosed());
  EXPECT_TRUE(myOriginalCurve->IsCN(100));
  EXPECT_DOUBLE_EQ(myOriginalCurve->FirstParameter(), 0.0);
  EXPECT_DOUBLE_EQ(myOriginalCurve->LastParameter(), 1.0);
}

TEST_F(Geom2d_BezierCurve_Test, SetPole)
{
  gp_Pnt2d aNewPole(1, 5);
  myOriginalCurve->SetPole(2, aNewPole);
  EXPECT_TRUE(myOriginalCurve->Pole(2).IsEqual(aNewPole, 1e-10));
  EXPECT_TRUE(myOriginalCurve->StartPoint().IsEqual(gp_Pnt2d(0, 0), 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, SetWeight)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 1.0;
  aWeights(3) = 1.0;

  occ::handle<Geom2d_BezierCurve> aCurve     = new Geom2d_BezierCurve(aPoles, aWeights);
  gp_Pnt2d                        aMidBefore = aCurve->Value(0.5);

  aCurve->SetWeight(2, 10.0);
  EXPECT_DOUBLE_EQ(aCurve->Weight(2), 10.0);
  EXPECT_TRUE(aCurve->IsRational());

  gp_Pnt2d aMidAfter = aCurve->Value(0.5);
  EXPECT_GT(aMidAfter.Y(), aMidBefore.Y());
}

TEST_F(Geom2d_BezierCurve_Test, InsertPoleAfter)
{
  int aNbBefore = myOriginalCurve->NbPoles();
  myOriginalCurve->InsertPoleAfter(2, gp_Pnt2d(1.5, 2));
  EXPECT_EQ(myOriginalCurve->NbPoles(), aNbBefore + 1);
  EXPECT_EQ(myOriginalCurve->Degree(), 4);
}

TEST_F(Geom2d_BezierCurve_Test, RemovePole)
{
  myOriginalCurve->InsertPoleAfter(2, gp_Pnt2d(1.5, 2));
  EXPECT_EQ(myOriginalCurve->NbPoles(), 5);

  myOriginalCurve->RemovePole(3);
  EXPECT_EQ(myOriginalCurve->NbPoles(), 4);
}

TEST_F(Geom2d_BezierCurve_Test, Increase)
{
  gp_Pnt2d aValBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->Increase(5);
  EXPECT_EQ(myOriginalCurve->Degree(), 5);
  gp_Pnt2d aValAfter = myOriginalCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, Segment)
{
  gp_Pnt2d aP25 = myOriginalCurve->Value(0.25);
  gp_Pnt2d aP75 = myOriginalCurve->Value(0.75);

  myOriginalCurve->Segment(0.25, 0.75);
  EXPECT_TRUE(myOriginalCurve->StartPoint().IsEqual(aP25, 1e-6));
  EXPECT_TRUE(myOriginalCurve->EndPoint().IsEqual(aP75, 1e-6));
}

TEST_F(Geom2d_BezierCurve_Test, Reverse)
{
  gp_Pnt2d aStart = myOriginalCurve->StartPoint();
  gp_Pnt2d anEnd  = myOriginalCurve->EndPoint();
  myOriginalCurve->Reverse();
  EXPECT_TRUE(myOriginalCurve->StartPoint().IsEqual(anEnd, 1e-10));
  EXPECT_TRUE(myOriginalCurve->EndPoint().IsEqual(aStart, 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, Resolution)
{
  double aUTol = 0.0;
  myOriginalCurve->Resolution(1.0, aUTol);
  EXPECT_GT(aUTol, 0.0);
}

TEST_F(Geom2d_BezierCurve_Test, Transform)
{
  gp_Trsf2d aTrsf;
  aTrsf.SetTranslation(gp_Vec2d(10, 20));
  gp_Pnt2d aPtBefore = myOriginalCurve->Value(0.5);
  myOriginalCurve->Transform(aTrsf);
  gp_Pnt2d aPtAfter = myOriginalCurve->Value(0.5);
  EXPECT_NEAR(aPtAfter.X(), aPtBefore.X() + 10.0, 1e-10);
  EXPECT_NEAR(aPtAfter.Y(), aPtBefore.Y() + 20.0, 1e-10);
}

TEST_F(Geom2d_BezierCurve_Test, PolesAccess)
{
  const NCollection_Array1<gp_Pnt2d>& aPoles = myOriginalCurve->Poles();
  EXPECT_EQ(aPoles.Length(), 4);
  EXPECT_TRUE(aPoles(1).IsEqual(gp_Pnt2d(0, 0), 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, WeightsAccess_NonRational)
{
  const NCollection_Array1<double>* aWeights = myOriginalCurve->Weights();
  EXPECT_EQ(aWeights, nullptr);
}

TEST_F(Geom2d_BezierCurve_Test, MaxDegree)
{
  EXPECT_GE(Geom2d_BezierCurve::MaxDegree(), 25);
}

TEST_F(Geom2d_BezierCurve_Test, InsertPoleAfter_GrowsToTheConstructorLimit)
{
  // MaxDegree() bounds the degree, so MaxDegree() + 1 poles are legal, as the constructor allows.
  const int aMaxPoles = Geom2d_BezierCurve::MaxDegree() + 1;

  NCollection_Array1<gp_Pnt2d> aAllPoles(1, aMaxPoles);
  for (int anIdx = 1; anIdx <= aMaxPoles; ++anIdx)
  {
    aAllPoles(anIdx) = gp_Pnt2d(anIdx, 0.0);
  }
  EXPECT_NO_THROW(new Geom2d_BezierCurve(aAllPoles));

  NCollection_Array1<gp_Pnt2d> aPoles(1, aMaxPoles - 1);
  for (int anIdx = 1; anIdx < aMaxPoles; ++anIdx)
  {
    aPoles(anIdx) = aAllPoles(anIdx);
  }
  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles);
  EXPECT_NO_THROW(aCurve->InsertPoleAfter(aMaxPoles - 1, aAllPoles(aMaxPoles)));
  EXPECT_EQ(aCurve->NbPoles(), aMaxPoles);
  EXPECT_EQ(aCurve->Degree(), Geom2d_BezierCurve::MaxDegree());
  EXPECT_NEAR(aCurve->EndPoint().X(), static_cast<double>(aMaxPoles), Precision::Confusion());

  // The refusal past this length is not checked here. Geom2d_BezierCurve::InsertPoleAfter raises it
  // with Standard_ConstructionError_Raise_if, which a release build defines away (No_Exception),
  // and a 27th pole would then index past the static knot tables. Geom_BezierCurve throws instead.
}

TEST_F(Geom2d_BezierCurve_Test, RationalCurveEvaluation)
{
  // Rational quadratic Bezier approximating circular arc
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(1, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(0, 1);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 1.0 / std::sqrt(2.0);
  aWeights(3) = 1.0;

  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles, aWeights);
  EXPECT_TRUE(aCurve->IsRational());

  gp_Pnt2d aMid    = aCurve->Value(0.5);
  double   aRadius = std::sqrt(aMid.X() * aMid.X() + aMid.Y() * aMid.Y());
  EXPECT_NEAR(aRadius, 1.0, 1e-6);
}

TEST_F(Geom2d_BezierCurve_Test, SetPoleWithWeight)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 1.0;
  aWeights(3) = 1.0;

  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles, aWeights);
  aCurve->SetPole(2, gp_Pnt2d(1, 2), 5.0);
  EXPECT_TRUE(aCurve->Pole(2).IsEqual(gp_Pnt2d(1, 2), 1e-10));
  EXPECT_DOUBLE_EQ(aCurve->Weight(2), 5.0);
  EXPECT_TRUE(aCurve->IsRational());
}

TEST_F(Geom2d_BezierCurve_Test, InsertPoleBeforeWithWeight)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 2.0;
  aWeights(3) = 1.0;

  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles, aWeights);
  aCurve->InsertPoleBefore(2, gp_Pnt2d(0.5, 0.5), 3.0);
  EXPECT_EQ(aCurve->NbPoles(), 4);
  EXPECT_DOUBLE_EQ(aCurve->Weight(2), 3.0);
}

TEST_F(Geom2d_BezierCurve_Test, ClosedCurve)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);
  aPoles(4) = gp_Pnt2d(0, 0);

  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles);
  EXPECT_TRUE(aCurve->IsClosed());
}

TEST_F(Geom2d_BezierCurve_Test, RationalSegment)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(1, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(0, 1);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 1.0 / std::sqrt(2.0);
  aWeights(3) = 1.0;

  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles, aWeights);
  gp_Pnt2d                        aMid   = aCurve->Value(0.5);

  aCurve->Segment(0.25, 0.75);
  gp_Pnt2d aMidAfter = aCurve->Value(0.5);
  EXPECT_TRUE(aMid.IsEqual(aMidAfter, 1e-6));
  EXPECT_TRUE(aCurve->IsRational());
}

TEST_F(Geom2d_BezierCurve_Test, RationalReverse)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 3.0;
  aWeights(3) = 2.0;

  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles, aWeights);
  gp_Pnt2d                        aStart = aCurve->StartPoint();
  gp_Pnt2d                        anEnd  = aCurve->EndPoint();

  aCurve->Reverse();
  EXPECT_TRUE(aCurve->StartPoint().IsEqual(anEnd, 1e-10));
  EXPECT_TRUE(aCurve->EndPoint().IsEqual(aStart, 1e-10));
  EXPECT_DOUBLE_EQ(aCurve->Weight(1), 2.0);
  EXPECT_DOUBLE_EQ(aCurve->Weight(3), 1.0);
}

TEST_F(Geom2d_BezierCurve_Test, Evaluation_D3)
{
  gp_Pnt2d aPnt;
  gp_Vec2d aV1, aV2, aV3;
  myOriginalCurve->D3(0.5, aPnt, aV1, aV2, aV3);
  // D3 of degree 3 is constant
  gp_Pnt2d aPntB;
  gp_Vec2d aV1b, aV2b, aV3b;
  myOriginalCurve->D3(0.25, aPntB, aV1b, aV2b, aV3b);
  EXPECT_NEAR(aV3.X(), aV3b.X(), 1e-8);
  EXPECT_NEAR(aV3.Y(), aV3b.Y(), 1e-8);
}

TEST_F(Geom2d_BezierCurve_Test, ReversedParameter)
{
  EXPECT_DOUBLE_EQ(myOriginalCurve->ReversedParameter(0.3), 0.7);
  EXPECT_DOUBLE_EQ(myOriginalCurve->ReversedParameter(0.0), 1.0);
}

TEST_F(Geom2d_BezierCurve_Test, LinearCurve)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(3, 4);

  occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles);
  EXPECT_EQ(aCurve->Degree(), 1);

  gp_Pnt2d aMid = aCurve->Value(0.5);
  EXPECT_TRUE(aMid.IsEqual(gp_Pnt2d(1.5, 2.0), 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, RationalIncrease)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 2.0;
  aWeights(3) = 1.0;

  occ::handle<Geom2d_BezierCurve> aCurve     = new Geom2d_BezierCurve(aPoles, aWeights);
  gp_Pnt2d                        aValBefore = aCurve->Value(0.5);

  aCurve->Increase(5);
  EXPECT_EQ(aCurve->Degree(), 5);
  EXPECT_TRUE(aCurve->IsRational());
  gp_Pnt2d aValAfter = aCurve->Value(0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom2d_BezierCurve_Test, WeightsArray_NonRational_ReturnsUnitWeights)
{
  ASSERT_FALSE(myOriginalCurve->IsRational());

  const NCollection_Array1<double>& aWeights = myOriginalCurve->WeightsArray();
  EXPECT_EQ(aWeights.Length(), myOriginalCurve->NbPoles());
  EXPECT_FALSE(aWeights.IsDeletable());
  for (int i = 1; i <= aWeights.Length(); ++i)
  {
    EXPECT_DOUBLE_EQ(aWeights(i), 1.0);
  }
  EXPECT_EQ(&aWeights, &myOriginalCurve->WeightsArray());
}

TEST_F(Geom2d_BezierCurve_Test, WeightsArray_Rational_ReturnsOwning)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 1);
  aPoles(3) = gp_Pnt2d(2, 0);

  NCollection_Array1<double> aWeightsIn(1, 3);
  aWeightsIn(1) = 1.0;
  aWeightsIn(2) = 2.0;
  aWeightsIn(3) = 1.0;

  occ::handle<Geom2d_BezierCurve> aRational = new Geom2d_BezierCurve(aPoles, aWeightsIn);
  ASSERT_TRUE(aRational->IsRational());

  const NCollection_Array1<double>& aWeights = aRational->WeightsArray();
  EXPECT_EQ(aWeights.Length(), 3);
  EXPECT_TRUE(aWeights.IsDeletable());
  EXPECT_DOUBLE_EQ(aWeights(1), 1.0);
  EXPECT_DOUBLE_EQ(aWeights(2), 2.0);
  EXPECT_DOUBLE_EQ(aWeights(3), 1.0);
  EXPECT_EQ(&aWeights, &aRational->WeightsArray());
}

TEST_F(Geom2d_BezierCurve_Test, WeightArrayBounds)
{
  // Independent lower bounds, only last weight differs.
  NCollection_Array1<gp_Pnt2d> aPoles(-2, 0);
  aPoles.ChangeAt(0) = gp_Pnt2d(0.0, 0.0);
  aPoles.ChangeAt(1) = gp_Pnt2d(1.0, 1.0);
  aPoles.ChangeAt(2) = gp_Pnt2d(2.0, 0.0);
  NCollection_Array1<double> aWeights(0, 2);
  aWeights.Init(1.0);
  aWeights.ChangeAt(2) = 2.0;

  Geom2d_BezierCurve aCurve(aPoles, aWeights);
  EXPECT_TRUE(aCurve.IsRational());
  EXPECT_DOUBLE_EQ(aCurve.Weight(3), 2.0);
  EXPECT_TRUE(aCurve.Value(0.5).IsEqual(gp_Pnt2d(1.2, 0.4), 1.0e-14));

  aWeights.Init(2.0);
  Geom2d_BezierCurve aPolynomial(aPoles, aWeights);
  EXPECT_FALSE(aPolynomial.IsRational());
  EXPECT_TRUE(aPolynomial.Value(0.5).IsEqual(gp_Pnt2d(1.0, 0.5), 1.0e-14));
}

TEST(Geom2d_BezierCurve_SegmentTest, FullRangeRetainsStoredPolesAndWeights)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles.ChangeAt(0) = gp_Pnt2d(7.4693723685345565, 11.448210728500397);
  aPoles.ChangeAt(1) = gp_Pnt2d(8.234567891, 12.567891234);
  aPoles.ChangeAt(2) = gp_Pnt2d(9.345678912, 13.678912345);
  for (const bool isClosed : {false, true})
  {
    aPoles.ChangeAt(3) = isClosed ? aPoles.At(0) : gp_Pnt2d(20.9, 8.5);
    for (const bool isRational : {false, true})
    {
      NCollection_Array1<double> aWeights(1, 4);
      aWeights.Init(isRational ? 7.9 : 1);
      aWeights.ChangeAt(1) = isRational ? 7.9 * std::sqrt(.5) : 1;
      Geom2d_BezierCurve       aCurve(aPoles, aWeights);
      const Geom2d_BezierCurve anOriginal(aCurve);
      aCurve.Segment(0, 1);
      EXPECT_EQ(aCurve.IsClosed(), anOriginal.IsClosed());
      EXPECT_EQ(aCurve.IsRational(), anOriginal.IsRational());
      for (int aPole = 1; aPole <= 4; ++aPole)
      {
        for (int aCoordinate = 1; aCoordinate <= 2; ++aCoordinate)
        {
          EXPECT_EQ(aCurve.Pole(aPole).Coord(aCoordinate),
                    anOriginal.Pole(aPole).Coord(aCoordinate));
        }
        EXPECT_EQ(aCurve.Weight(aPole), anOriginal.Weight(aPole));
      }
      for (const double aParameter : {0.0, .125, .5, .875, 1.0})
      {
        const auto [aPoint, aDerivative]                   = aCurve.EvalD1(aParameter);
        const auto [anOriginalPoint, anOriginalDerivative] = anOriginal.EvalD1(aParameter);
        for (int aCoordinate = 1; aCoordinate <= 2; ++aCoordinate)
        {
          EXPECT_EQ(aPoint.Coord(aCoordinate), anOriginalPoint.Coord(aCoordinate));
          EXPECT_EQ(aDerivative.Coord(aCoordinate), anOriginalDerivative.Coord(aCoordinate));
        }
      }
    }
  }
}

TEST(Geom2d_BezierCurve_SegmentTest, PartialAndReversedRangesKeepParameterMapping)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt2d(7.4693723685345565, 11.448210728500397);
  aPoles.ChangeAt(1) = gp_Pnt2d(8.234567891, 12.567891234);
  aPoles.ChangeAt(2) = gp_Pnt2d(9.345678912, 13.678912345);
  for (const bool isRational : {false, true})
  {
    NCollection_Array1<double> aWeights(1, 3);
    aWeights.Init(1);
    aWeights.ChangeAt(1) = isRational ? std::sqrt(.5) : 1;
    const Geom2d_BezierCurve                   anOriginal(aPoles, aWeights);
    const std::array<std::array<double, 2>, 3> aRanges = {{{.25, .75}, {1, 0}, {-.5, 1.5}}};
    for (const std::array<double, 2>& aRange : aRanges)
    {
      Geom2d_BezierCurve aCurve(anOriginal);
      aCurve.Segment(aRange[0], aRange[1]);
      for (const double aParameter : {0.0, .125, .5, .875, 1.0})
      {
        const double aSourceParameter    = aRange[0] + aParameter * (aRange[1] - aRange[0]);
        const auto [aPoint, aDerivative] = aCurve.EvalD1(aParameter);
        const auto [anOriginalPoint, anOriginalDerivative] = anOriginal.EvalD1(aSourceParameter);
        for (int aCoordinate = 1; aCoordinate <= 2; ++aCoordinate)
        {
          EXPECT_NEAR(aPoint.Coord(aCoordinate), anOriginalPoint.Coord(aCoordinate), 1e-12);
          EXPECT_NEAR(aDerivative.Coord(aCoordinate),
                      (aRange[1] - aRange[0]) * anOriginalDerivative.Coord(aCoordinate),
                      1e-12);
        }
      }
    }
  }
}

TEST(Geom2d_BezierCurve_SegmentTest, ProperSubrangeNextToFullRangeStillChangesPoles)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles.ChangeAt(0)                                 = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1)                                 = gp_Pnt2d(1, 0);
  const std::array<std::array<double, 2>, 2> aRanges = {
    {{0, std::nextafter(1.0, 0.0)}, {std::nextafter(0.0, 1.0), 1}}};
  for (const std::array<double, 2>& aRange : aRanges)
  {
    Geom2d_BezierCurve aCurve(aPoles);
    aCurve.Segment(aRange[0], aRange[1]);
    EXPECT_EQ(aCurve.Pole(1).X(), aRange[0]);
    EXPECT_EQ(aCurve.Pole(2).X(), aRange[1]);
  }
}
