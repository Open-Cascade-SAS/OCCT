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

#include <GeomGridEval_Surface.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gp_Trsf.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <BSplSLib.hxx>

#include <gtest/gtest.h>

#include <cmath>
#include <initializer_list>
#include <limits>
#include <utility>

namespace
{
//==================================================================================================

void expectUnitWeights(const Geom_BSplineSurface& theSurface)
{
  EXPECT_FALSE(theSurface.IsURational());
  EXPECT_FALSE(theSurface.IsVRational());
  EXPECT_EQ(theSurface.Weights(), nullptr);
  ASSERT_EQ(theSurface.WeightsArray().ColLength(), theSurface.NbUPoles());
  ASSERT_EQ(theSurface.WeightsArray().RowLength(), theSurface.NbVPoles());
  for (const double aWeight : theSurface.WeightsArray())
  {
    EXPECT_EQ(aWeight, 1.0);
  }
}
} // namespace

class Geom_BSplineSurface_Test : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Create a simple BSpline surface for testing
    NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
    for (int i = 1; i <= 3; ++i)
    {
      for (int j = 1; j <= 3; ++j)
      {
        aPoles(i, j) = gp_Pnt(i, j, (i + j) * 0.1);
      }
    }

    NCollection_Array1<double> anUKnots(1, 2);
    anUKnots(1) = 0.0;
    anUKnots(2) = 1.0;

    NCollection_Array1<double> aVKnots(1, 2);
    aVKnots(1) = 0.0;
    aVKnots(2) = 1.0;

    NCollection_Array1<int> anUMults(1, 2);
    anUMults(1) = 3;
    anUMults(2) = 3;

    NCollection_Array1<int> aVMults(1, 2);
    aVMults(1) = 3;
    aVMults(2) = 3;

    myOriginalSurface = new Geom_BSplineSurface(aPoles, anUKnots, aVKnots, anUMults, aVMults, 2, 2);
  }

  occ::handle<Geom_BSplineSurface> myOriginalSurface;
};

TEST_F(Geom_BSplineSurface_Test, CopyConstructorBasicProperties)
{
  // Test copy constructor
  occ::handle<Geom_BSplineSurface> aCopiedSurface = new Geom_BSplineSurface(*myOriginalSurface);

  // Verify basic properties are identical
  EXPECT_EQ(myOriginalSurface->UDegree(), aCopiedSurface->UDegree());
  EXPECT_EQ(myOriginalSurface->VDegree(), aCopiedSurface->VDegree());
  EXPECT_EQ(myOriginalSurface->NbUPoles(), aCopiedSurface->NbUPoles());
  EXPECT_EQ(myOriginalSurface->NbVPoles(), aCopiedSurface->NbVPoles());
  EXPECT_EQ(myOriginalSurface->NbUKnots(), aCopiedSurface->NbUKnots());
  EXPECT_EQ(myOriginalSurface->NbVKnots(), aCopiedSurface->NbVKnots());
  EXPECT_EQ(myOriginalSurface->IsUPeriodic(), aCopiedSurface->IsUPeriodic());
  EXPECT_EQ(myOriginalSurface->IsVPeriodic(), aCopiedSurface->IsVPeriodic());
}

TEST_F(Geom_BSplineSurface_Test, CopyConstructorPoles)
{
  occ::handle<Geom_BSplineSurface> aCopiedSurface = new Geom_BSplineSurface(*myOriginalSurface);

  // Verify all poles are identical
  for (int i = 1; i <= myOriginalSurface->NbUPoles(); ++i)
  {
    for (int j = 1; j <= myOriginalSurface->NbVPoles(); ++j)
    {
      gp_Pnt anOrigPole = myOriginalSurface->Pole(i, j);
      gp_Pnt aCopyPole  = aCopiedSurface->Pole(i, j);
      EXPECT_TRUE(anOrigPole.IsEqual(aCopyPole, 1e-10));
    }
  }
}

TEST_F(Geom_BSplineSurface_Test, CopyConstructorKnots)
{
  occ::handle<Geom_BSplineSurface> aCopiedSurface = new Geom_BSplineSurface(*myOriginalSurface);

  // Verify U knots are identical
  for (int i = 1; i <= myOriginalSurface->NbUKnots(); ++i)
  {
    EXPECT_DOUBLE_EQ(myOriginalSurface->UKnot(i), aCopiedSurface->UKnot(i));
    EXPECT_EQ(myOriginalSurface->UMultiplicity(i), aCopiedSurface->UMultiplicity(i));
  }

  // Verify V knots are identical
  for (int i = 1; i <= myOriginalSurface->NbVKnots(); ++i)
  {
    EXPECT_DOUBLE_EQ(myOriginalSurface->VKnot(i), aCopiedSurface->VKnot(i));
    EXPECT_EQ(myOriginalSurface->VMultiplicity(i), aCopiedSurface->VMultiplicity(i));
  }
}

TEST_F(Geom_BSplineSurface_Test, CopyMethodUsesOptimizedConstructor)
{
  // Test that Copy() method uses the optimized copy constructor
  occ::handle<Geom_Geometry>       aCopiedGeom = myOriginalSurface->Copy();
  occ::handle<Geom_BSplineSurface> aCopiedSurface =
    occ::down_cast<Geom_BSplineSurface>(aCopiedGeom);

  EXPECT_FALSE(aCopiedSurface.IsNull());

  // Verify the copy is functionally identical
  EXPECT_EQ(myOriginalSurface->UDegree(), aCopiedSurface->UDegree());
  EXPECT_EQ(myOriginalSurface->VDegree(), aCopiedSurface->VDegree());

  // Test evaluation at several points
  for (double u = 0.0; u <= 1.0; u += 0.5)
  {
    for (double v = 0.0; v <= 1.0; v += 0.5)
    {
      gp_Pnt anOrigPnt = myOriginalSurface->Value(u, v);
      gp_Pnt aCopyPnt  = aCopiedSurface->Value(u, v);
      EXPECT_TRUE(anOrigPnt.IsEqual(aCopyPnt, 1e-10));
    }
  }
}

TEST_F(Geom_BSplineSurface_Test, CopyIndependence)
{
  occ::handle<Geom_BSplineSurface> aCopiedSurface = new Geom_BSplineSurface(*myOriginalSurface);

  // Modify the original surface
  gp_Pnt aNewPole(10, 10, 10);
  myOriginalSurface->SetPole(2, 2, aNewPole);

  // Verify the copied surface is not affected
  gp_Pnt anOrigPole = aCopiedSurface->Pole(2, 2);
  EXPECT_FALSE(anOrigPole.IsEqual(aNewPole, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, Evaluation_D0)
{
  gp_Pnt aPnt;
  myOriginalSurface->D0(0.0, 0.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt(1, 1, 0.2), 1e-10));
  myOriginalSurface->D0(1.0, 1.0, aPnt);
  EXPECT_TRUE(aPnt.IsEqual(gp_Pnt(3, 3, 0.6), 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, Evaluation_D1)
{
  gp_Pnt aPnt;
  gp_Vec aD1U, aD1V;
  myOriginalSurface->D1(0.5, 0.5, aPnt, aD1U, aD1V);
  EXPECT_GT(aD1U.Magnitude(), 0.0);
  EXPECT_GT(aD1V.Magnitude(), 0.0);
}

TEST_F(Geom_BSplineSurface_Test, Evaluation_D2)
{
  gp_Pnt aPnt;
  gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV;
  myOriginalSurface->D2(0.5, 0.5, aPnt, aD1U, aD1V, aD2U, aD2V, aD2UV);
  EXPECT_GT(aD1U.Magnitude(), 0.0);
}

TEST_F(Geom_BSplineSurface_Test, Evaluation_DN)
{
  gp_Vec aDN10 = myOriginalSurface->DN(0.5, 0.5, 1, 0);
  EXPECT_GT(aDN10.Magnitude(), 0.0);
  gp_Vec aDN01 = myOriginalSurface->DN(0.5, 0.5, 0, 1);
  EXPECT_GT(aDN01.Magnitude(), 0.0);
}

TEST_F(Geom_BSplineSurface_Test, Properties)
{
  EXPECT_EQ(myOriginalSurface->UDegree(), 2);
  EXPECT_EQ(myOriginalSurface->VDegree(), 2);
  EXPECT_FALSE(myOriginalSurface->IsUPeriodic());
  EXPECT_FALSE(myOriginalSurface->IsVPeriodic());
  EXPECT_FALSE(myOriginalSurface->IsURational());
  EXPECT_FALSE(myOriginalSurface->IsVRational());
  EXPECT_EQ(myOriginalSurface->NbUPoles(), 3);
  EXPECT_EQ(myOriginalSurface->NbVPoles(), 3);
  EXPECT_EQ(myOriginalSurface->NbUKnots(), 2);
  EXPECT_EQ(myOriginalSurface->NbVKnots(), 2);
}

TEST_F(Geom_BSplineSurface_Test, Bounds)
{
  double aU1, aU2, aV1, aV2;
  myOriginalSurface->Bounds(aU1, aU2, aV1, aV2);
  EXPECT_DOUBLE_EQ(aU1, 0.0);
  EXPECT_DOUBLE_EQ(aU2, 1.0);
  EXPECT_DOUBLE_EQ(aV1, 0.0);
  EXPECT_DOUBLE_EQ(aV2, 1.0);
}

TEST_F(Geom_BSplineSurface_Test, SetPole)
{
  gp_Pnt aNewPole(5, 5, 5);
  myOriginalSurface->SetPole(2, 2, aNewPole);
  EXPECT_TRUE(myOriginalSurface->Pole(2, 2).IsEqual(aNewPole, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, SetWeight)
{
  // Create a rational surface with non-planar poles and non-uniform weights
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j)   = gp_Pnt(i, j, (i == 2 && j == 2) ? 1.0 : 0.0);
      aWeights(i, j) = 1.0;
    }
  }
  aWeights(2, 2) = 2.0;

  NCollection_Array1<double> anUKnots(1, 2), aVKnots(1, 2);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;
  aVKnots(1)  = 0.0;
  aVKnots(2)  = 1.0;

  NCollection_Array1<int> anUMults(1, 2), aVMults(1, 2);
  anUMults(1) = 3;
  anUMults(2) = 3;
  aVMults(1)  = 3;
  aVMults(2)  = 3;

  occ::handle<Geom_BSplineSurface> aSurf =
    new Geom_BSplineSurface(aPoles, aWeights, anUKnots, aVKnots, anUMults, aVMults, 2, 2);
  EXPECT_TRUE(aSurf->IsURational() || aSurf->IsVRational());

  gp_Pnt aValBefore = aSurf->Value(0.5, 0.5);
  aSurf->SetWeight(2, 2, 10.0);
  EXPECT_DOUBLE_EQ(aSurf->Weight(2, 2), 10.0);
  gp_Pnt aValAfter = aSurf->Value(0.5, 0.5);
  // Higher weight at the elevated center pole pulls surface up
  EXPECT_GT(aValAfter.Z(), aValBefore.Z());
}

TEST_F(Geom_BSplineSurface_Test, IncreaseDegree)
{
  gp_Pnt aValBefore = myOriginalSurface->Value(0.5, 0.5);
  myOriginalSurface->IncreaseDegree(4, 3);
  EXPECT_EQ(myOriginalSurface->UDegree(), 4);
  EXPECT_EQ(myOriginalSurface->VDegree(), 3);
  gp_Pnt aValAfter = myOriginalSurface->Value(0.5, 0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, InsertUKnot)
{
  gp_Pnt aValBefore = myOriginalSurface->Value(0.5, 0.5);
  myOriginalSurface->InsertUKnot(0.5, 1, 0.0);
  EXPECT_EQ(myOriginalSurface->NbUKnots(), 3);
  gp_Pnt aValAfter = myOriginalSurface->Value(0.5, 0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, InsertVKnot)
{
  gp_Pnt aValBefore = myOriginalSurface->Value(0.5, 0.5);
  myOriginalSurface->InsertVKnot(0.5, 1, 0.0);
  EXPECT_EQ(myOriginalSurface->NbVKnots(), 3);
  gp_Pnt aValAfter = myOriginalSurface->Value(0.5, 0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, RemoveUKnot)
{
  myOriginalSurface->InsertUKnot(0.5, 1, 0.0);
  EXPECT_EQ(myOriginalSurface->NbUKnots(), 3);

  gp_Pnt aValBefore = myOriginalSurface->Value(0.25, 0.5);
  bool   isRemoved  = myOriginalSurface->RemoveUKnot(2, 0, 1e-6);
  EXPECT_TRUE(isRemoved);
  EXPECT_EQ(myOriginalSurface->NbUKnots(), 2);
  gp_Pnt aValAfter = myOriginalSurface->Value(0.25, 0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-6));
}

TEST_F(Geom_BSplineSurface_Test, Segment)
{
  gp_Pnt aPntBefore = myOriginalSurface->Value(0.5, 0.5);
  myOriginalSurface->Segment(0.25, 0.75, 0.25, 0.75);

  double aU1, aU2, aV1, aV2;
  myOriginalSurface->Bounds(aU1, aU2, aV1, aV2);
  EXPECT_NEAR(aU1, 0.25, 1e-10);
  EXPECT_NEAR(aU2, 0.75, 1e-10);
  EXPECT_NEAR(aV1, 0.25, 1e-10);
  EXPECT_NEAR(aV2, 0.75, 1e-10);

  gp_Pnt aPntAfter = myOriginalSurface->Value(0.5, 0.5);
  EXPECT_TRUE(aPntBefore.IsEqual(aPntAfter, 1e-6));
}

TEST_F(Geom_BSplineSurface_Test, ExchangeUV)
{
  gp_Pnt aValBefore = myOriginalSurface->Value(0.3, 0.7);
  int    aUDeg      = myOriginalSurface->UDegree();
  int    aVDeg      = myOriginalSurface->VDegree();

  myOriginalSurface->ExchangeUV();
  EXPECT_EQ(myOriginalSurface->UDegree(), aVDeg);
  EXPECT_EQ(myOriginalSurface->VDegree(), aUDeg);

  gp_Pnt aValAfter = myOriginalSurface->Value(0.7, 0.3);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, UReverse)
{
  gp_Pnt aValBefore = myOriginalSurface->Value(0.3, 0.5);
  myOriginalSurface->UReverse();
  gp_Pnt aValAfter = myOriginalSurface->Value(0.7, 0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, VReverse)
{
  gp_Pnt aValBefore = myOriginalSurface->Value(0.5, 0.3);
  myOriginalSurface->VReverse();
  gp_Pnt aValAfter = myOriginalSurface->Value(0.5, 0.7);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, UIso)
{
  occ::handle<Geom_Curve> anIso = myOriginalSurface->UIso(0.5);
  EXPECT_FALSE(anIso.IsNull());

  // UIso at u=0.5 should match surface evaluation
  for (double v = 0.0; v <= 1.0; v += 0.25)
  {
    gp_Pnt aSurfPnt = myOriginalSurface->Value(0.5, v);
    gp_Pnt anIsoPnt = anIso->Value(v);
    EXPECT_TRUE(aSurfPnt.IsEqual(anIsoPnt, 1e-10));
  }
}

TEST_F(Geom_BSplineSurface_Test, VIso)
{
  occ::handle<Geom_Curve> anIso = myOriginalSurface->VIso(0.5);
  EXPECT_FALSE(anIso.IsNull());

  for (double u = 0.0; u <= 1.0; u += 0.25)
  {
    gp_Pnt aSurfPnt = myOriginalSurface->Value(u, 0.5);
    gp_Pnt anIsoPnt = anIso->Value(u);
    EXPECT_TRUE(aSurfPnt.IsEqual(anIsoPnt, 1e-10));
  }
}

TEST_F(Geom_BSplineSurface_Test, Resolution)
{
  double aUTol = 0.0, aVTol = 0.0;
  myOriginalSurface->Resolution(1.0, aUTol, aVTol);
  EXPECT_GT(aUTol, 0.0);
  EXPECT_GT(aVTol, 0.0);
}

TEST_F(Geom_BSplineSurface_Test, Transform)
{
  gp_Trsf aTrsf;
  aTrsf.SetTranslation(gp_Vec(10, 20, 30));
  gp_Pnt aPtBefore = myOriginalSurface->Value(0.5, 0.5);
  myOriginalSurface->Transform(aTrsf);
  gp_Pnt aPtAfter = myOriginalSurface->Value(0.5, 0.5);
  EXPECT_NEAR(aPtAfter.X(), aPtBefore.X() + 10.0, 1e-10);
  EXPECT_NEAR(aPtAfter.Y(), aPtBefore.Y() + 20.0, 1e-10);
  EXPECT_NEAR(aPtAfter.Z(), aPtBefore.Z() + 30.0, 1e-10);
}

TEST_F(Geom_BSplineSurface_Test, KnotsAccess)
{
  const NCollection_Array1<double>& aUKnots = myOriginalSurface->UKnots();
  EXPECT_EQ(aUKnots.Length(), 2);
  EXPECT_DOUBLE_EQ(aUKnots(1), 0.0);
  EXPECT_DOUBLE_EQ(aUKnots(2), 1.0);

  const NCollection_Array1<double>& aVKnots = myOriginalSurface->VKnots();
  EXPECT_EQ(aVKnots.Length(), 2);

  const NCollection_Array1<int>& aUMults = myOriginalSurface->UMultiplicities();
  EXPECT_EQ(aUMults.Length(), 2);
  EXPECT_EQ(aUMults(1), 3);

  const NCollection_Array1<int>& aVMults = myOriginalSurface->VMultiplicities();
  EXPECT_EQ(aVMults.Length(), 2);
}

TEST_F(Geom_BSplineSurface_Test, WeightsAccess_NonRational)
{
  const NCollection_Array2<double>* aWeights = myOriginalSurface->Weights();
  EXPECT_EQ(aWeights, nullptr);
}

TEST_F(Geom_BSplineSurface_Test, PeriodicSurface_SetUNotPeriodic)
{
  // U-periodic surface: degree 2, 4 U-knots of mult 1 -> NbUPoles = 1+2 = 3
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) =
        gp_Pnt(std::cos(2.0 * M_PI * (i - 1) / 3.0), std::sin(2.0 * M_PI * (i - 1) / 3.0), j * 0.5);
    }
  }

  NCollection_Array1<double> anUKnots(1, 4);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;
  anUKnots(3) = 2.0;
  anUKnots(4) = 3.0;

  NCollection_Array1<double> aVKnots(1, 2);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;

  NCollection_Array1<int> anUMults(1, 4);
  anUMults.Init(1);

  NCollection_Array1<int> aVMults(1, 2);
  aVMults(1) = 3;
  aVMults(2) = 3;

  occ::handle<Geom_BSplineSurface> aSurf =
    new Geom_BSplineSurface(aPoles, anUKnots, aVKnots, anUMults, aVMults, 2, 2, true, false);
  EXPECT_TRUE(aSurf->IsUPeriodic());

  gp_Pnt aVal = aSurf->Value(0.5, 0.5);
  aSurf->SetUNotPeriodic();
  EXPECT_FALSE(aSurf->IsUPeriodic());
  gp_Pnt aVal2 = aSurf->Value(0.5, 0.5);
  EXPECT_TRUE(aVal.IsEqual(aVal2, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, PeriodicSurface_SetVNotPeriodic)
{
  // V-periodic surface: degree 2, 4 V-knots of mult 1 -> NbVPoles = 1+2 = 3
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) =
        gp_Pnt(i * 0.5, std::cos(2.0 * M_PI * (j - 1) / 3.0), std::sin(2.0 * M_PI * (j - 1) / 3.0));
    }
  }

  NCollection_Array1<double> anUKnots(1, 2);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;

  NCollection_Array1<double> aVKnots(1, 4);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  aVKnots(3) = 2.0;
  aVKnots(4) = 3.0;

  NCollection_Array1<int> anUMults(1, 2);
  anUMults(1) = 3;
  anUMults(2) = 3;

  NCollection_Array1<int> aVMults(1, 4);
  aVMults.Init(1);

  occ::handle<Geom_BSplineSurface> aSurf =
    new Geom_BSplineSurface(aPoles, anUKnots, aVKnots, anUMults, aVMults, 2, 2, false, true);
  EXPECT_TRUE(aSurf->IsVPeriodic());

  gp_Pnt aVal = aSurf->Value(0.5, 0.5);
  aSurf->SetVNotPeriodic();
  EXPECT_FALSE(aSurf->IsVPeriodic());
  gp_Pnt aVal2 = aSurf->Value(0.5, 0.5);
  EXPECT_TRUE(aVal.IsEqual(aVal2, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, RationalSurface)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j)   = gp_Pnt(i, j, 0);
      aWeights(i, j) = 1.0;
    }
  }
  aWeights(2, 2) = 3.0;

  NCollection_Array1<double> anUKnots(1, 2), aVKnots(1, 2);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;
  aVKnots(1)  = 0.0;
  aVKnots(2)  = 1.0;

  NCollection_Array1<int> anUMults(1, 2), aVMults(1, 2);
  anUMults(1) = 3;
  anUMults(2) = 3;
  aVMults(1)  = 3;
  aVMults(2)  = 3;

  occ::handle<Geom_BSplineSurface> aSurf =
    new Geom_BSplineSurface(aPoles, aWeights, anUKnots, aVKnots, anUMults, aVMults, 2, 2);
  EXPECT_TRUE(aSurf->IsURational());
  EXPECT_TRUE(aSurf->IsVRational());

  const NCollection_Array2<double>* aW = aSurf->Weights();
  ASSERT_NE(aW, nullptr);
  EXPECT_DOUBLE_EQ((*aW)(2, 2), 3.0);

  // Evaluate
  gp_Pnt aMid = aSurf->Value(0.5, 0.5);
  // High weight at center should pull surface toward (2,2,0)
  EXPECT_NEAR(aMid.X(), 2.0, 0.1);
  EXPECT_NEAR(aMid.Y(), 2.0, 0.1);
}

TEST_F(Geom_BSplineSurface_Test, LocalEvaluation)
{
  myOriginalSurface->InsertUKnot(0.5, 1, 0.0);
  EXPECT_EQ(myOriginalSurface->NbUKnots(), 3);

  gp_Pnt aGlobal = myOriginalSurface->Value(0.25, 0.5);
  gp_Pnt aLocal;
  myOriginalSurface->LocalD0(0.25, 0.5, 1, 2, 1, 2, aLocal);
  EXPECT_TRUE(aGlobal.IsEqual(aLocal, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, SetPoleRow)
{
  NCollection_Array1<gp_Pnt> aNewRow(1, 3);
  aNewRow(1) = gp_Pnt(10, 1, 0);
  aNewRow(2) = gp_Pnt(10, 2, 0);
  aNewRow(3) = gp_Pnt(10, 3, 0);

  myOriginalSurface->SetPoleRow(2, aNewRow);
  for (int j = 1; j <= 3; ++j)
  {
    EXPECT_NEAR(myOriginalSurface->Pole(2, j).X(), 10.0, 1e-10);
  }
}

TEST_F(Geom_BSplineSurface_Test, SetPoleCol)
{
  NCollection_Array1<gp_Pnt> aNewCol(1, 3);
  aNewCol(1) = gp_Pnt(1, 10, 0);
  aNewCol(2) = gp_Pnt(2, 10, 0);
  aNewCol(3) = gp_Pnt(3, 10, 0);

  myOriginalSurface->SetPoleCol(2, aNewCol);
  for (int i = 1; i <= 3; ++i)
  {
    EXPECT_NEAR(myOriginalSurface->Pole(i, 2).Y(), 10.0, 1e-10);
  }
}

TEST_F(Geom_BSplineSurface_Test, SetWeightRow)
{
  // Create rational surface
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j)   = gp_Pnt(i, j, (i == 2 && j == 2) ? 1.0 : 0.0);
      aWeights(i, j) = 1.0;
    }
  }
  aWeights(2, 2) = 2.0;

  NCollection_Array1<double> anUKnots(1, 2), aVKnots(1, 2);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;
  aVKnots(1)  = 0.0;
  aVKnots(2)  = 1.0;

  NCollection_Array1<int> anUMults(1, 2), aVMults(1, 2);
  anUMults(1) = 3;
  anUMults(2) = 3;
  aVMults(1)  = 3;
  aVMults(2)  = 3;

  occ::handle<Geom_BSplineSurface> aSurf =
    new Geom_BSplineSurface(aPoles, aWeights, anUKnots, aVKnots, anUMults, aVMults, 2, 2);

  NCollection_Array1<double> aNewWeights(1, 3);
  aNewWeights(1) = 3.0;
  aNewWeights(2) = 4.0;
  aNewWeights(3) = 5.0;

  aSurf->SetWeightRow(2, aNewWeights);
  EXPECT_DOUBLE_EQ(aSurf->Weight(2, 1), 3.0);
  EXPECT_DOUBLE_EQ(aSurf->Weight(2, 2), 4.0);
  EXPECT_DOUBLE_EQ(aSurf->Weight(2, 3), 5.0);
}

TEST_F(Geom_BSplineSurface_Test, SetWeightCol)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j)   = gp_Pnt(i, j, (i == 2 && j == 2) ? 1.0 : 0.0);
      aWeights(i, j) = 1.0;
    }
  }
  aWeights(2, 2) = 2.0;

  NCollection_Array1<double> anUKnots(1, 2), aVKnots(1, 2);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;
  aVKnots(1)  = 0.0;
  aVKnots(2)  = 1.0;

  NCollection_Array1<int> anUMults(1, 2), aVMults(1, 2);
  anUMults(1) = 3;
  anUMults(2) = 3;
  aVMults(1)  = 3;
  aVMults(2)  = 3;

  occ::handle<Geom_BSplineSurface> aSurf =
    new Geom_BSplineSurface(aPoles, aWeights, anUKnots, aVKnots, anUMults, aVMults, 2, 2);

  NCollection_Array1<double> aNewWeights(1, 3);
  aNewWeights(1) = 6.0;
  aNewWeights(2) = 7.0;
  aNewWeights(3) = 8.0;

  aSurf->SetWeightCol(2, aNewWeights);
  EXPECT_DOUBLE_EQ(aSurf->Weight(1, 2), 6.0);
  EXPECT_DOUBLE_EQ(aSurf->Weight(2, 2), 7.0);
  EXPECT_DOUBLE_EQ(aSurf->Weight(3, 2), 8.0);
}

TEST_F(Geom_BSplineSurface_Test, RemoveVKnot)
{
  myOriginalSurface->InsertVKnot(0.5, 1, 0.0);
  EXPECT_EQ(myOriginalSurface->NbVKnots(), 3);

  gp_Pnt aValBefore = myOriginalSurface->Value(0.5, 0.25);
  bool   isRemoved  = myOriginalSurface->RemoveVKnot(2, 0, 1e-6);
  EXPECT_TRUE(isRemoved);
  EXPECT_EQ(myOriginalSurface->NbVKnots(), 2);
  gp_Pnt aValAfter = myOriginalSurface->Value(0.5, 0.25);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-6));
}

TEST_F(Geom_BSplineSurface_Test, MovePoint)
{
  gp_Pnt aTarget(2, 2, 1);
  int    aUFirst = 0, aULast = 0, aVFirst = 0, aVLast = 0;
  myOriginalSurface->MovePoint(0.5,
                               0.5,
                               aTarget,
                               1,
                               myOriginalSurface->NbUPoles(),
                               1,
                               myOriginalSurface->NbVPoles(),
                               aUFirst,
                               aULast,
                               aVFirst,
                               aVLast);
  gp_Pnt aMoved = myOriginalSurface->Value(0.5, 0.5);
  EXPECT_TRUE(aMoved.IsEqual(aTarget, 1e-6));
}

TEST_F(Geom_BSplineSurface_Test, LocateU)
{
  myOriginalSurface->InsertUKnot(0.5, 1, 0.0);
  int anI1 = 0, anI2 = 0;
  myOriginalSurface->LocateU(0.25, 1e-10, anI1, anI2);
  EXPECT_GE(anI1, 1);
  EXPECT_LE(anI2, myOriginalSurface->NbUKnots());
}

TEST_F(Geom_BSplineSurface_Test, LocateV)
{
  myOriginalSurface->InsertVKnot(0.5, 1, 0.0);
  int anI1 = 0, anI2 = 0;
  myOriginalSurface->LocateV(0.25, 1e-10, anI1, anI2);
  EXPECT_GE(anI1, 1);
  EXPECT_LE(anI2, myOriginalSurface->NbVKnots());
}

TEST_F(Geom_BSplineSurface_Test, RationalSurface_SetUNotPeriodic)
{
  // Rational U-periodic surface: exercises the SetUNotPeriodic weight-handling code
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) =
        gp_Pnt(std::cos(2.0 * M_PI * (i - 1) / 3.0), std::sin(2.0 * M_PI * (i - 1) / 3.0), j * 0.5);
      aWeights(i, j) = 1.0 + 0.5 * (i - 1);
    }
  }

  NCollection_Array1<double> anUKnots(1, 4);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;
  anUKnots(3) = 2.0;
  anUKnots(4) = 3.0;

  NCollection_Array1<double> aVKnots(1, 2);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;

  NCollection_Array1<int> anUMults(1, 4);
  anUMults.Init(1);

  NCollection_Array1<int> aVMults(1, 2);
  aVMults(1) = 3;
  aVMults(2) = 3;

  occ::handle<Geom_BSplineSurface> aSurf = new Geom_BSplineSurface(aPoles,
                                                                   aWeights,
                                                                   anUKnots,
                                                                   aVKnots,
                                                                   anUMults,
                                                                   aVMults,
                                                                   2,
                                                                   2,
                                                                   true,
                                                                   false);
  EXPECT_TRUE(aSurf->IsUPeriodic());
  EXPECT_TRUE(aSurf->IsURational() || aSurf->IsVRational());

  gp_Pnt aVal = aSurf->Value(0.5, 0.5);
  aSurf->SetUNotPeriodic();
  EXPECT_FALSE(aSurf->IsUPeriodic());
  gp_Pnt aVal2 = aSurf->Value(0.5, 0.5);
  EXPECT_TRUE(aVal.IsEqual(aVal2, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, RationalSurface_SetVNotPeriodic)
{
  // Rational V-periodic surface
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) =
        gp_Pnt(i * 0.5, std::cos(2.0 * M_PI * (j - 1) / 3.0), std::sin(2.0 * M_PI * (j - 1) / 3.0));
      aWeights(i, j) = 1.0 + 0.5 * (j - 1);
    }
  }

  NCollection_Array1<double> anUKnots(1, 2);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;

  NCollection_Array1<double> aVKnots(1, 4);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  aVKnots(3) = 2.0;
  aVKnots(4) = 3.0;

  NCollection_Array1<int> anUMults(1, 2);
  anUMults(1) = 3;
  anUMults(2) = 3;

  NCollection_Array1<int> aVMults(1, 4);
  aVMults.Init(1);

  occ::handle<Geom_BSplineSurface> aSurf = new Geom_BSplineSurface(aPoles,
                                                                   aWeights,
                                                                   anUKnots,
                                                                   aVKnots,
                                                                   anUMults,
                                                                   aVMults,
                                                                   2,
                                                                   2,
                                                                   false,
                                                                   true);
  EXPECT_TRUE(aSurf->IsVPeriodic());
  EXPECT_TRUE(aSurf->IsURational() || aSurf->IsVRational());

  gp_Pnt aVal = aSurf->Value(0.5, 0.5);
  aSurf->SetVNotPeriodic();
  EXPECT_FALSE(aSurf->IsVPeriodic());
  gp_Pnt aVal2 = aSurf->Value(0.5, 0.5);
  EXPECT_TRUE(aVal.IsEqual(aVal2, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, Evaluation_D3)
{
  gp_Pnt aPnt;
  gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV;
  gp_Vec aD3U, aD3V, aD3UUV, aD3UVV;
  myOriginalSurface->D3(0.5, 0.5, aPnt, aD1U, aD1V, aD2U, aD2V, aD2UV, aD3U, aD3V, aD3UUV, aD3UVV);
  // Degree 2 surface: D3 should be zero
  EXPECT_NEAR(aD3U.Magnitude(), 0.0, 1e-10);
  EXPECT_NEAR(aD3V.Magnitude(), 0.0, 1e-10);
}

TEST_F(Geom_BSplineSurface_Test, IncreaseUMultiplicity)
{
  myOriginalSurface->InsertUKnot(0.5, 1, 0.0);
  EXPECT_EQ(myOriginalSurface->UMultiplicity(2), 1);

  gp_Pnt aValBefore = myOriginalSurface->Value(0.5, 0.5);
  myOriginalSurface->IncreaseUMultiplicity(2, 2);
  EXPECT_EQ(myOriginalSurface->UMultiplicity(2), 2);
  gp_Pnt aValAfter = myOriginalSurface->Value(0.5, 0.5);
  EXPECT_TRUE(aValBefore.IsEqual(aValAfter, 1e-10));
}

TEST_F(Geom_BSplineSurface_Test, SetUKnot)
{
  myOriginalSurface->InsertUKnot(0.5, 1, 0.0);
  myOriginalSurface->SetUKnot(2, 0.6);
  EXPECT_DOUBLE_EQ(myOriginalSurface->UKnot(2), 0.6);
}

TEST_F(Geom_BSplineSurface_Test, SetVKnot)
{
  myOriginalSurface->InsertVKnot(0.5, 1, 0.0);
  myOriginalSurface->SetVKnot(2, 0.6);
  EXPECT_DOUBLE_EQ(myOriginalSurface->VKnot(2), 0.6);
}

TEST_F(Geom_BSplineSurface_Test, RationalSurface_UIso)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j)   = gp_Pnt(i, j, (i + j) * 0.1);
      aWeights(i, j) = 1.0 + 0.5 * ((i - 1) + (j - 1));
    }
  }

  NCollection_Array1<double> anUKnots(1, 2), aVKnots(1, 2);
  anUKnots(1) = 0.0;
  anUKnots(2) = 1.0;
  aVKnots(1)  = 0.0;
  aVKnots(2)  = 1.0;

  NCollection_Array1<int> anUMults(1, 2), aVMults(1, 2);
  anUMults(1) = 3;
  anUMults(2) = 3;
  aVMults(1)  = 3;
  aVMults(2)  = 3;

  occ::handle<Geom_BSplineSurface> aSurf =
    new Geom_BSplineSurface(aPoles, aWeights, anUKnots, aVKnots, anUMults, aVMults, 2, 2);

  occ::handle<Geom_Curve> anIso = aSurf->UIso(0.5);
  EXPECT_FALSE(anIso.IsNull());

  for (double v = 0.0; v <= 1.0; v += 0.25)
  {
    gp_Pnt aSurfPnt = aSurf->Value(0.5, v);
    gp_Pnt anIsoPnt = anIso->Value(v);
    EXPECT_TRUE(aSurfPnt.IsEqual(anIsoPnt, 1e-10));
  }
}

TEST_F(Geom_BSplineSurface_Test, CopyIndependence_Knots)
{
  occ::handle<Geom_BSplineSurface> aCopy = new Geom_BSplineSurface(*myOriginalSurface);
  myOriginalSurface->InsertUKnot(0.5, 1, 0.0);
  // Original now has 3 U-knots, copy should still have 2
  EXPECT_EQ(aCopy->NbUKnots(), 2);
  EXPECT_EQ(myOriginalSurface->NbUKnots(), 3);
}

TEST_F(Geom_BSplineSurface_Test, WeightsArray_NonRational_ReturnsUnitWeights)
{
  ASSERT_FALSE(myOriginalSurface->IsURational());
  ASSERT_FALSE(myOriginalSurface->IsVRational());

  const NCollection_Array2<double>& aWeights = myOriginalSurface->WeightsArray();
  EXPECT_EQ(aWeights.ColLength(), myOriginalSurface->NbUPoles());
  EXPECT_EQ(aWeights.RowLength(), myOriginalSurface->NbVPoles());
  EXPECT_FALSE(aWeights.IsDeletable());
  for (int i = aWeights.LowerRow(); i <= aWeights.UpperRow(); ++i)
  {
    for (int j = aWeights.LowerCol(); j <= aWeights.UpperCol(); ++j)
    {
      EXPECT_DOUBLE_EQ(aWeights(i, j), 1.0);
    }
  }
  EXPECT_EQ(&aWeights, &myOriginalSurface->WeightsArray());
}

TEST_F(Geom_BSplineSurface_Test, WeightsArray_Rational_ReturnsOwning)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  NCollection_Array2<double> aWeightsIn(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j)     = gp_Pnt(i, j, 0);
      aWeightsIn(i, j) = (i == 2 && j == 2) ? 2.0 : 1.0;
    }
  }

  NCollection_Array1<double> aKnotsU(1, 2), aKnotsV(1, 2);
  aKnotsU(1) = 0.0;
  aKnotsU(2) = 1.0;
  aKnotsV(1) = 0.0;
  aKnotsV(2) = 1.0;

  NCollection_Array1<int> aMultsU(1, 2), aMultsV(1, 2);
  aMultsU(1) = 3;
  aMultsU(2) = 3;
  aMultsV(1) = 3;
  aMultsV(2) = 3;

  occ::handle<Geom_BSplineSurface> aRational =
    new Geom_BSplineSurface(aPoles, aWeightsIn, aKnotsU, aKnotsV, aMultsU, aMultsV, 2, 2);

  const NCollection_Array2<double>& aWeights = aRational->WeightsArray();
  EXPECT_EQ(aWeights.ColLength(), 3);
  EXPECT_EQ(aWeights.RowLength(), 3);
  EXPECT_TRUE(aWeights.IsDeletable());
  EXPECT_DOUBLE_EQ(aWeights(2, 2), 2.0);
  EXPECT_DOUBLE_EQ(aWeights(1, 1), 1.0);
  EXPECT_EQ(&aWeights, &aRational->WeightsArray());
}

// OCC30990: Foundation Classes - unexpected change in numerical results on bsplines after 0029769
// Verify that evaluating a B-Spline surface at a knot gives consistent results regardless of
// which span was evaluated beforehand (i.e., the cache is updated correctly).
TEST_F(Geom_BSplineSurface_Test, OCC30990_CacheConsistencyAtKnots)
{
  // Build a degree-3 B-Spline surface with 3 interior knots in U (4 spans) and 2 in V (3 spans).
  // Poles: 7 x 5
  const int                  aNbU = 7;
  const int                  aNbV = 5;
  NCollection_Array2<gp_Pnt> aPoles(1, aNbU, 1, aNbV);
  for (int i = 1; i <= aNbU; ++i)
  {
    for (int j = 1; j <= aNbV; ++j)
    {
      aPoles(i, j) =
        gp_Pnt(static_cast<double>(i - 1),
               static_cast<double>(j - 1),
               std::sin(static_cast<double>(i) * 0.5) * std::cos(static_cast<double>(j) * 0.7));
    }
  }

  // Knot vector in U: [0, 0.25, 0.5, 0.75, 1] with multiplicities [4, 1, 1, 1, 4]
  NCollection_Array1<double> aUKnots(1, 5);
  aUKnots(1) = 0.0;
  aUKnots(2) = 0.25;
  aUKnots(3) = 0.5;
  aUKnots(4) = 0.75;
  aUKnots(5) = 1.0;
  NCollection_Array1<int> aUMults(1, 5);
  aUMults(1) = 4;
  aUMults(2) = 1;
  aUMults(3) = 1;
  aUMults(4) = 1;
  aUMults(5) = 4;

  // Knot vector in V: [0, 0.5, 1] with multiplicities [4, 1, 4]
  NCollection_Array1<double> aVKnots(1, 3);
  aVKnots(1) = 0.0;
  aVKnots(2) = 0.5;
  aVKnots(3) = 1.0;
  NCollection_Array1<int> aVMults(1, 3);
  aVMults(1) = 4;
  aVMults(2) = 1;
  aVMults(3) = 4;

  const occ::handle<Geom_BSplineSurface> aSurf =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 3, 3);
  ASSERT_FALSE(aSurf.IsNull());

  GeomAdaptor_Surface aAdaptor(aSurf);

  // For each interior U knot, verify that evaluation at the knot is consistent
  // regardless of whether the previous evaluation was in the span before or after.
  int aNbErr = 0;
  for (int i = 2; i < aSurf->NbUKnots(); ++i)
  {
    const double aUknot = aSurf->UKnot(i);
    const double aUprev = 0.5 * (aUknot + aSurf->UKnot(i - 1));
    const double aUnext = 0.5 * (aUknot + aSurf->UKnot(i + 1));

    for (int j = 1; j < aSurf->NbVKnots(); ++j)
    {
      const double aV = 0.5 * (aSurf->VKnot(j) + aSurf->VKnot(j + 1));
      aAdaptor.Value(aUprev, aV); // populate cache from span before
      const gp_Pnt aP1 = aAdaptor.Value(aUknot, aV);
      aAdaptor.Value(aUnext, aV); // populate cache from span after
      const gp_Pnt aP2 = aAdaptor.Value(aUknot, aV);

      if (aP1.X() != aP2.X() || aP1.Y() != aP2.Y() || aP1.Z() != aP2.Z())
      {
        ++aNbErr;
      }
    }
  }

  // Same check for interior V knots
  for (int j = 2; j < aSurf->NbVKnots(); ++j)
  {
    const double aVknot = aSurf->VKnot(j);
    const double aVprev = 0.5 * (aVknot + aSurf->VKnot(j - 1));
    const double aVnext = 0.5 * (aVknot + aSurf->VKnot(j + 1));

    for (int i = 1; i < aSurf->NbUKnots(); ++i)
    {
      const double aU = 0.5 * (aSurf->UKnot(i) + aSurf->UKnot(i + 1));
      aAdaptor.Value(aU, aVprev);
      const gp_Pnt aP1 = aAdaptor.Value(aU, aVknot);
      aAdaptor.Value(aU, aVnext);
      const gp_Pnt aP2 = aAdaptor.Value(aU, aVknot);

      if (aP1.X() != aP2.X() || aP1.Y() != aP2.Y() || aP1.Z() != aP2.Z())
      {
        ++aNbErr;
      }
    }
  }

  EXPECT_EQ(0, aNbErr) << "BSpline surface cache is inconsistent at span knots";
}

//==================================================================================================

TEST_F(Geom_BSplineSurface_Test, PeriodicTrimUsesInteriorSeamDerivative)
{
  for (const bool aIsU : {true, false})
  {
    SCOPED_TRACE(aIsU ? "U periodic" : "V periodic");
    NCollection_Array2<gp_Pnt> aPoles(1, aIsU ? 4 : 2, 1, aIsU ? 2 : 4);
    const gp_Pnt               aCorners[] = {gp_Pnt(1, 0, 0),
                                             gp_Pnt(0, 1, 0),
                                             gp_Pnt(-1, 0, 0),
                                             gp_Pnt(0, -1, 0)};
    for (int anItemIndex = 1; anItemIndex <= 4; ++anItemIndex)
    {
      for (int aSecondItemIndex = 1; aSecondItemIndex <= 2; ++aSecondItemIndex)
      {
        gp_Pnt aPoint = aCorners[anItemIndex - 1];
        aPoint.SetZ(aSecondItemIndex - 1);
        aPoles(aIsU ? anItemIndex : aSecondItemIndex, aIsU ? aSecondItemIndex : anItemIndex) =
          aPoint;
      }
    }
    NCollection_Array1<double> aPeriodicKnots(1, 5), aLinearKnots(1, 2);
    NCollection_Array1<int>    aPeriodicMults(1, 5), aLinearMults(1, 2);
    for (int anItemIndex = 1; anItemIndex <= 5; ++anItemIndex)
    {
      aPeriodicKnots(anItemIndex) = anItemIndex - 1;
    }
    aPeriodicMults.Init(1);
    aLinearKnots(1) = 0;
    aLinearKnots(2) = 1;
    aLinearMults.Init(2);
    const occ::handle<Geom_BSplineSurface> aSurface =
      new Geom_BSplineSurface(aPoles,
                              aIsU ? aPeriodicKnots : aLinearKnots,
                              aIsU ? aLinearKnots : aPeriodicKnots,
                              aIsU ? aPeriodicMults : aLinearMults,
                              aIsU ? aLinearMults : aPeriodicMults,
                              1,
                              1,
                              aIsU,
                              !aIsU);
    GeomAdaptor_Surface aAdaptor(aSurface);
    for (const double aSeam : {-4.0, 0.0, 4.0, 8.0})
    {
      for (const int aSide : {-1, 1})
      {
        SCOPED_TRACE(::testing::Message() << "seam " << aSeam << " side " << aSide);
        const double                         aFirst = aSeam + (aSide < 0 ? -0.25 : 0);
        const double                         aLast  = aSeam + (aSide > 0 ? 0.25 : 0);
        const occ::handle<Adaptor3d_Surface> aTrim =
          aIsU ? aAdaptor.UTrim(aFirst, aLast, 0) : aAdaptor.VTrim(aFirst, aLast, 0);
        const double              aU = aIsU ? aSeam : 0.3, aV = aIsU ? 0.3 : aSeam;
        const Geom_Surface::ResD1 aExpected =
          aAdaptor.EvalD1(aIsU ? aSeam + aSide * 1.e-6 : aU, aIsU ? aV : aSeam + aSide * 1.e-6);
        const GeomGridEval_Surface aBatch(*aTrim);
        NCollection_Array1<double> aUParameters(-3, 0);
        NCollection_Array1<double> aVParameters(7, 10);
        aUParameters.Init(aU);
        aVParameters.Init(aV);
        const NCollection_Array2<GeomGridEval::SurfD1> aGrid =
          aBatch.EvaluateGridD1(aUParameters, aVParameters);
        const NCollection_Array2<GeomGridEval::SurfD2> aGridD2 =
          aBatch.EvaluateGridD2(aUParameters, aVParameters);
        const NCollection_Array2<GeomGridEval::SurfD3> aGridD3 =
          aBatch.EvaluateGridD3(aUParameters, aVParameters);
        const NCollection_Array2<gp_Vec> aGridDN =
          aBatch.EvaluateGridDN(aUParameters, aVParameters, 1, 0);
        for (size_t anIndex = 0; anIndex < aGrid.Size(); ++anIndex)
        {
          EXPECT_TRUE(aGrid.At(anIndex).D1U.IsEqual(aExpected.D1U, 1.e-12, 1.e-12));
          EXPECT_TRUE(aGrid.At(anIndex).D1V.IsEqual(aExpected.D1V, 1.e-12, 1.e-12));
          EXPECT_TRUE(aGridD2.At(anIndex).D1U.IsEqual(aExpected.D1U, 1.e-12, 1.e-12));
          EXPECT_TRUE(aGridD3.At(anIndex).D1V.IsEqual(aExpected.D1V, 1.e-12, 1.e-12));
          EXPECT_TRUE(aGridDN.At(anIndex).IsEqual(aExpected.D1U, 1.e-12, 1.e-12));
        }
        const Geom_Surface::ResD1 aActual = aTrim->EvalD1(aU, aV);
        EXPECT_TRUE(aActual.Point.IsEqual(aAdaptor.EvalD0(aU, aV), 1.e-12));
        EXPECT_TRUE(aActual.D1U.IsEqual(aExpected.D1U, 1.e-12, 1.e-12));
        EXPECT_TRUE(aActual.D1V.IsEqual(aExpected.D1V, 1.e-12, 1.e-12));
        const Geom_Surface::ResD2 aD2 = aTrim->EvalD2(aU, aV);
        const Geom_Surface::ResD3 aD3 = aTrim->EvalD3(aU, aV);
        EXPECT_TRUE(aD2.Point.IsEqual(aActual.Point, 1.e-12));
        EXPECT_TRUE(aD3.Point.IsEqual(aActual.Point, 1.e-12));
        EXPECT_TRUE(aD2.D1U.IsEqual(aExpected.D1U, 1.e-12, 1.e-12));
        EXPECT_TRUE(aD2.D1V.IsEqual(aExpected.D1V, 1.e-12, 1.e-12));
        EXPECT_TRUE(aD3.D1U.IsEqual(aExpected.D1U, 1.e-12, 1.e-12));
        EXPECT_TRUE(aD3.D1V.IsEqual(aExpected.D1V, 1.e-12, 1.e-12));
        EXPECT_TRUE(aTrim->EvalDN(aU, aV, 1, 0).IsEqual(aExpected.D1U, 1.e-12, 1.e-12));
        EXPECT_TRUE(aTrim->EvalDN(aU, aV, 0, 1).IsEqual(aExpected.D1V, 1.e-12, 1.e-12));
        for (const double aDelta : {-1.e-12, 1.e-12})
        {
          const double                         aBound = aSeam + aDelta;
          const occ::handle<Adaptor3d_Surface> aNearTrim =
            aIsU
              ? aAdaptor.UTrim(aBound - (aSide < 0 ? .25 : 0), aBound + (aSide > 0 ? .25 : 0), 0)
              : aAdaptor.VTrim(aBound - (aSide < 0 ? .25 : 0), aBound + (aSide > 0 ? .25 : 0), 0);
          const double              aNearU      = aIsU ? aBound : aU;
          const double              aNearV      = aIsU ? aV : aBound;
          const Geom_Surface::ResD1 aDirect     = aSurface->EvalD1(aNearU, aNearV);
          const Geom_Surface::ResD1 aNearResult = aNearTrim->EvalD1(aNearU, aNearV);
          EXPECT_LE(aNearResult.Point.Distance(aDirect.Point), 1.e-14);
          EXPECT_LE((aNearResult.D1U - aDirect.D1U).Magnitude(), 1.e-12);
          EXPECT_LE((aNearResult.D1V - aDirect.D1V).Magnitude(), 1.e-12);
        }
      }
    }
  }
}

TEST_F(Geom_BSplineSurface_Test, EvaluationOutsideDomainContinuesNearestNonemptyEndSpan)
{
  // Both directions have repeated end knots. Fixing one parameter gives a cubic whose
  // Taylor polynomial predicts the extrapolated point in the other direction.
  NCollection_Array2<gp_Pnt> aPoles(1, 7, 1, 7);
  for (int aRow = 1; aRow <= 7; ++aRow)
  {
    for (int aCol = 1; aCol <= 7; ++aCol)
    {
      const double aU    = static_cast<double>(aRow);
      const double aV    = static_cast<double>(aCol);
      aPoles(aRow, aCol) = gp_Pnt(aU, aV, std::sin(aU) + 0.5 * std::cos(aV) + 0.1 * aU * aV);
    }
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
  occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 3, 3);
  double aU1 = 0.0, aU2 = 0.0, aV1 = 0.0, aV2 = 0.0;
  aSurface->Bounds(aU1, aU2, aV1, aV2);
  ASSERT_EQ(aU1, 3.0);
  ASSERT_EQ(aU2, 5.0);
  ASSERT_EQ(aV1, 3.0);
  ASSERT_EQ(aV2, 5.0);
  GeomAdaptor_Surface anAdaptor(aSurface);

  const std::pair<double, double> aCases[] = {{1.5, 3.5},
                                              {std::nextafter(3.0, 0.0), 3.5},
                                              {3.0, 3.5},
                                              {5.0, 4.5},
                                              {std::nextafter(5.0, 6.0), 4.5},
                                              {6.5, 4.5}};
  constexpr double                aFixed   = 3.75;
  for (const auto& [aParameter, aCenter] : aCases)
  {
    const double aH = aParameter - aCenter;

    const Geom_Surface::ResD3 aJetU = aSurface->EvalD3(aCenter, aFixed);
    const gp_Pnt              anExpectedU(aJetU.Point.XYZ() + aJetU.D1U.XYZ() * aH
                             + aJetU.D2U.XYZ() * (aH * aH / 2.0)
                             + aJetU.D3U.XYZ() * (aH * aH * aH / 6.0));
    const gp_Pnt              aPointU = aSurface->EvalD0(aParameter, aFixed);
    ASSERT_TRUE(std::isfinite(aPointU.X()) && std::isfinite(aPointU.Y())
                && std::isfinite(aPointU.Z()))
      << "U=" << aParameter;
    EXPECT_LT(aPointU.Distance(anExpectedU), 1.0e-9) << "U=" << aParameter;
    EXPECT_LT(anAdaptor.EvalD0(aParameter, aFixed).Distance(anExpectedU), 1.0e-9)
      << "U=" << aParameter;

    const Geom_Surface::ResD3 aJetV = aSurface->EvalD3(aFixed, aCenter);
    const gp_Pnt              anExpectedV(aJetV.Point.XYZ() + aJetV.D1V.XYZ() * aH
                             + aJetV.D2V.XYZ() * (aH * aH / 2.0)
                             + aJetV.D3V.XYZ() * (aH * aH * aH / 6.0));
    const gp_Pnt              aPointV = aSurface->EvalD0(aFixed, aParameter);
    ASSERT_TRUE(std::isfinite(aPointV.X()) && std::isfinite(aPointV.Y())
                && std::isfinite(aPointV.Z()))
      << "V=" << aParameter;
    EXPECT_LT(aPointV.Distance(anExpectedV), 1.0e-9) << "V=" << aParameter;
    EXPECT_LT(anAdaptor.EvalD0(aFixed, aParameter).Distance(anExpectedV), 1.0e-9)
      << "V=" << aParameter;
  }
}

TEST_F(Geom_BSplineSurface_Test, LocalValueUsesDistinctKnotBounds)
{
  // U: degree 2, knots 0 1 2 3 4 with multiplicities 3 2 1 1 3. Only the last pole row is
  // nonzero in X, so X = 0 on U in [2, 3] and 0.25 at U = 3.5.
  // V: degree 1, knots 0 1 2 with multiplicities 2 1 2, pole Y 0 1 0 by column: Y = V on
  // [0, 1] and 2 - V on [1, 2]. LocalValue bounds are distinct knot indices and select the
  // polynomial also outside its interval.
  NCollection_Array2<gp_Pnt> aPoles(1, 7, 1, 3);
  for (int aRow = 1; aRow <= 7; ++aRow)
  {
    for (int aCol = 1; aCol <= 3; ++aCol)
    {
      aPoles(aRow, aCol) = gp_Pnt(aRow == 7 ? 1.0 : 0.0, aCol == 2 ? 1.0 : 0.0, 0.0);
    }
  }
  NCollection_Array1<double> aUKnots(1, 5);
  NCollection_Array1<int>    aUMults(1, 5);
  const int                  aMultValues[] = {3, 2, 1, 1, 3};
  for (int anIndex = 1; anIndex <= aUKnots.Upper(); ++anIndex)
  {
    aUKnots(anIndex) = static_cast<double>(anIndex - 1);
    aUMults(anIndex) = aMultValues[anIndex - 1];
  }
  NCollection_Array1<double> aVKnots(1, 3);
  NCollection_Array1<int>    aVMults(1, 3);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  aVKnots(3) = 2.0;
  aVMults(1) = 2;
  aVMults(2) = 1;
  aVMults(3) = 2;
  const Geom_BSplineSurface aSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 2, 1);

  for (const double aU : {2.5, 3.5})
  {
    const double anExpectedX = aU < 3.0 ? 0.0 : 0.25;
    EXPECT_NEAR(aSurface.EvalD0(aU, 0.5).X(), anExpectedX, 1.0e-14) << "U=" << aU;
    // V = 0.5 on the [0, 1] piece and on the continued [1, 2] piece.
    const gp_Pnt aFirstPiece = aSurface.LocalValue(aU, 0.5, 3, 5, 1, 2);
    EXPECT_NEAR(aFirstPiece.X(), anExpectedX, 1.0e-14) << "U=" << aU;
    EXPECT_NEAR(aFirstPiece.Y(), 0.5, 1.0e-14) << "U=" << aU;
    const gp_Pnt aSecondPiece = aSurface.LocalValue(aU, 0.5, 3, 5, 2, 3);
    EXPECT_NEAR(aSecondPiece.X(), anExpectedX, 1.0e-14) << "U=" << aU;
    EXPECT_NEAR(aSecondPiece.Y(), 1.5, 1.0e-14) << "U=" << aU;
  }

  // Beyond the last U and V knots the end spans give X = (U - 3)^2 and Y = 2 - V.
  gp_Pnt aPastEnd;
  ASSERT_NO_THROW(aPastEnd = aSurface.LocalValue(4.5, 2.5, 5, 6, 3, 4));
  EXPECT_NEAR(aPastEnd.X(), 2.25, 1.0e-14);
  EXPECT_NEAR(aPastEnd.Y(), -0.5, 1.0e-14);
  EXPECT_LT(aPastEnd.Distance(aSurface.EvalD0(4.5, 2.5)), 1.0e-14);
}

TEST_F(Geom_BSplineSurface_Test, LocalDerivativesContinueSelectedSpansInBothOrientations)
{
  // Swap the quadratic and linear directions to exercise both evaluation orders.
  // Weights vary only along B, so the end polynomial along A stays (t - 3)^2.
  const int                  aAMultValues[] = {3, 2, 1, 1, 3};
  const double               aBWeights[]    = {1.0, 2.0, 1.0};
  NCollection_Array1<double> aAKnots(1, 5);
  NCollection_Array1<int>    aAMults(1, 5);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    aAKnots(anIndex) = static_cast<double>(anIndex - 1);
    aAMults(anIndex) = aAMultValues[anIndex - 1];
  }
  NCollection_Array1<double> aBKnots(1, 3);
  NCollection_Array1<int>    aBMults(1, 3);
  for (int anIndex = 1; anIndex <= 3; ++anIndex)
  {
    aBKnots(anIndex) = static_cast<double>(anIndex - 1);
    aBMults(anIndex) = anIndex == 2 ? 1 : 2;
  }

  for (const bool isTransposed : {false, true})
  {
    for (const bool isRational : {false, true})
    {
      const int                  aNbRows = isTransposed ? 3 : 7;
      const int                  aNbCols = isTransposed ? 7 : 3;
      NCollection_Array2<gp_Pnt> aPoles(1, aNbRows, 1, aNbCols);
      NCollection_Array2<double> aWeights(1, aNbRows, 1, aNbCols);
      for (int aRow = 1; aRow <= aNbRows; ++aRow)
      {
        for (int aCol = 1; aCol <= aNbCols; ++aCol)
        {
          const int anA        = isTransposed ? aCol : aRow;
          const int aB         = isTransposed ? aRow : aCol;
          aPoles(aRow, aCol)   = gp_Pnt(anA == 7 ? 1.0 : 0.0, aB == 2 ? 1.0 : 0.0, 0.0);
          aWeights(aRow, aCol) = isRational ? aBWeights[aB - 1] : 1.0;
        }
      }
      const Geom_BSplineSurface aSurface =
        isTransposed
          ? Geom_BSplineSurface(aPoles, aWeights, aBKnots, aAKnots, aBMults, aAMults, 1, 2)
          : Geom_BSplineSurface(aPoles, aWeights, aAKnots, aBKnots, aAMults, aBMults, 2, 1);

      const double aA = 4.5, aB = 2.5;
      const double aU = isTransposed ? aB : aA;
      const double aV = isTransposed ? aA : aB;
      gp_Pnt       aPoint;
      gp_Vec       aDU, aDV;
      if (isTransposed)
      {
        ASSERT_NO_THROW(aSurface.LocalD1(aU, aV, 3, 4, 5, 6, aPoint, aDU, aDV));
      }
      else
      {
        ASSERT_NO_THROW(aSurface.LocalD1(aU, aV, 5, 6, 3, 4, aPoint, aDU, aDV));
      }
      const gp_Vec& aDA = isTransposed ? aDV : aDU;
      const gp_Vec& aDB = isTransposed ? aDU : aDV;
      EXPECT_NEAR(aPoint.X(), 2.25, 1.0e-13) << isTransposed << isRational;
      EXPECT_NEAR(aDA.X(), 3.0, 1.0e-13) << isTransposed << isRational;
      // On the last span, Y is 2 - s for unit weights and (4 - 2s) / (3 - s) otherwise.
      EXPECT_NEAR(aPoint.Y(), isRational ? -2.0 : -0.5, 1.0e-13) << isTransposed << isRational;
      EXPECT_NEAR(aDB.Y(), isRational ? -8.0 : -1.0, 1.0e-12) << isTransposed << isRational;
      const Geom_Surface::ResD1 aGlobal = aSurface.EvalD1(aU, aV);
      EXPECT_LT(aPoint.Distance(aGlobal.Point), 1.0e-13) << isTransposed << isRational;
      EXPECT_LT((aDU - aGlobal.D1U).Magnitude(), 1.0e-12) << isTransposed << isRational;
      EXPECT_LT((aDV - aGlobal.D1V).Magnitude(), 1.0e-12) << isTransposed << isRational;
    }
  }
}

TEST_F(Geom_BSplineSurface_Test, LocalEvaluationKeepsPeriodicSeamSides)
{
  // V periodic, degree 1, knots 0 1 2 with multiplicities 1 1 1 (period 2), pole Y 0 1:
  // Y = V on [0, 1] and 2 - V on [1, 2]. U: degree 1 on [0, 1].
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  for (int aRow = 1; aRow <= 2; ++aRow)
  {
    for (int aCol = 1; aCol <= 2; ++aCol)
    {
      aPoles(aRow, aCol) = gp_Pnt(static_cast<double>(aRow - 1), aCol == 2 ? 1.0 : 0.0, 0.0);
    }
  }
  NCollection_Array1<double> aUKnots(1, 2);
  NCollection_Array1<int>    aUMults(1, 2);
  aUKnots(1) = 0.0;
  aUKnots(2) = 1.0;
  aUMults.Init(2);
  NCollection_Array1<double> aVKnots(1, 3);
  NCollection_Array1<int>    aVMults(1, 3);
  for (int anIndex = 1; anIndex <= 3; ++anIndex)
  {
    aVKnots(anIndex) = static_cast<double>(anIndex - 1);
  }
  aVMults.Init(1);
  const Geom_BSplineSurface aSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1, false, true);
  ASSERT_TRUE(aSurface.IsVPeriodic());

  // The C0 knot V = 1 on each side, and a parameter one period later.
  struct Case
  {
    double V;
    int    FromVK1;
    int    ToVK2;
    double Y;
    double DVY;
  };

  // Also the seam V = 0 = 2: bounds 1 2 give the right side (+1), bounds 2 3 the left (-1).
  for (const Case& aCase : {Case{1.0, 1, 2, 1.0, 1.0},
                            Case{1.0, 2, 3, 1.0, -1.0},
                            Case{2.5, 1, 2, 0.5, 1.0},
                            Case{0.0, 1, 2, 0.0, 1.0},
                            Case{2.0, 2, 3, 0.0, -1.0}})
  {
    gp_Pnt aPoint;
    gp_Vec aDU, aDV;
    aSurface.LocalD1(0.5, aCase.V, 1, 2, aCase.FromVK1, aCase.ToVK2, aPoint, aDU, aDV);
    EXPECT_NEAR(aPoint.X(), 0.5, 1.0e-14) << "V=" << aCase.V << " K=" << aCase.FromVK1;
    EXPECT_NEAR(aPoint.Y(), aCase.Y, 1.0e-14) << "V=" << aCase.V << " K=" << aCase.FromVK1;
    EXPECT_NEAR(aDV.Y(), aCase.DVY, 1.0e-14) << "V=" << aCase.V << " K=" << aCase.FromVK1;
  }

  // Hint 1 selects the span [0, 1]. Hint 3 is the last knot and requires a span search.
  struct HintCase
  {
    int    VIndex;
    double Y;
    double DVY;
  };

  for (const HintCase& aCase :
       {HintCase{3, 0.5, -1.0}, HintCase{2, 0.5, -1.0}, HintCase{1, 1.5, 1.0}})
  {
    gp_Pnt aPoint;
    gp_Vec aDU, aDV;
    ASSERT_NO_THROW(BSplSLib::D1(0.5,
                                 1.5,
                                 1,
                                 aCase.VIndex,
                                 aSurface.Poles(),
                                 nullptr,
                                 aSurface.UKnots(),
                                 aSurface.VKnots(),
                                 &aSurface.UMultiplicities(),
                                 &aSurface.VMultiplicities(),
                                 1,
                                 1,
                                 false,
                                 false,
                                 false,
                                 true,
                                 aPoint,
                                 aDU,
                                 aDV));
    EXPECT_NEAR(aPoint.Y(), aCase.Y, 1.0e-14) << "hint=" << aCase.VIndex;
    EXPECT_NEAR(aDV.Y(), aCase.DVY, 1.0e-14) << "hint=" << aCase.VIndex;
  }
}

TEST_F(Geom_BSplineSurface_Test, DirectSpanHintsOutsideLocatorRangeAreLocated)
{
  // V: degree 1 on [0, 1] in both cases.
  NCollection_Array1<double> aVKnots(1, 2);
  NCollection_Array1<int>    aVMults(1, 2);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  aVMults.Init(2);

  // Unclamped U: degree 2, knots 0 .. 6 with multiplicities 1, pole X 0 1 2 3: X = U - 1.5
  // on the domain [2, 4] and its continuation. Usable distinct-knot hints are 3 and 4.
  {
    NCollection_Array2<gp_Pnt> aPoles(1, 4, 1, 2);
    for (int aRow = 1; aRow <= 4; ++aRow)
    {
      for (int aCol = 1; aCol <= 2; ++aCol)
      {
        aPoles(aRow, aCol) = gp_Pnt(static_cast<double>(aRow - 1), aCol - 1.0, 0.0);
      }
    }
    NCollection_Array1<double> aUKnots(1, 7);
    NCollection_Array1<int>    aUMults(1, 7);
    for (int anIndex = 1; anIndex <= 7; ++anIndex)
    {
      aUKnots(anIndex) = anIndex - 1.0;
    }
    aUMults.Init(1);
    const Geom_BSplineSurface aSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 2, 1);
    for (const auto& [anIndex, aU] : {std::pair<int, double>{5, 4.5},
                                      std::pair<int, double>{4, 4.5},
                                      std::pair<int, double>{1, 2.5},
                                      std::pair<int, double>{3, 2.5},
                                      std::pair<int, double>{7, 1.5}})
    {
      gp_Pnt aPoint;
      ASSERT_NO_THROW(BSplSLib::D0(aU,
                                   0.5,
                                   anIndex,
                                   1,
                                   aSurface.Poles(),
                                   nullptr,
                                   aSurface.UKnots(),
                                   aSurface.VKnots(),
                                   &aSurface.UMultiplicities(),
                                   &aSurface.VMultiplicities(),
                                   2,
                                   1,
                                   false,
                                   false,
                                   false,
                                   false,
                                   aPoint))
        << "hint=" << anIndex;
      EXPECT_NEAR(aPoint.X(), aU - 1.5, 1.0e-13) << "hint=" << anIndex;
      EXPECT_NEAR(aPoint.Y(), 0.5, 1.0e-14) << "hint=" << anIndex;
    }
  }

  // In periodic U, valid flat span indices run from Lower + 2 to Upper - 3.
  {
    NCollection_Array2<gp_Pnt> aPoles(1, 5, 1, 2);
    for (int aRow = 1; aRow <= 5; ++aRow)
    {
      for (int aCol = 1; aCol <= 2; ++aCol)
      {
        aPoles(aRow, aCol) = gp_Pnt(std::sin(static_cast<double>(aRow)), aCol - 1.0, 0.0);
      }
    }
    NCollection_Array1<double> aUKnots(1, 6);
    NCollection_Array1<int>    aUMults(1, 6);
    for (int anIndex = 1; anIndex <= 6; ++anIndex)
    {
      aUKnots(anIndex) = anIndex - 1.0;
    }
    aUMults.Init(1);
    const Geom_BSplineSurface aSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 2, 1, true);
    ASSERT_TRUE(aSurface.IsUPeriodic());
    const NCollection_Array1<double>& aUFlat = aSurface.UKnotSequence();
    for (const double aU : {0.0, 2.5, 4.75, 5.0})
    {
      const gp_Pnt anExpected = aSurface.EvalD0(aU, 0.5);
      for (const int anIndex : {aUFlat.Lower() - 1,
                                aUFlat.Lower(),
                                aUFlat.Lower() + 1,
                                aUFlat.Upper() - 2,
                                aUFlat.Upper() - 1,
                                aUFlat.Upper()})
      {
        gp_Pnt aPoint;
        ASSERT_NO_THROW(BSplSLib::D0(aU,
                                     0.5,
                                     anIndex,
                                     0,
                                     aSurface.Poles(),
                                     nullptr,
                                     aUFlat,
                                     aSurface.VKnotSequence(),
                                     nullptr,
                                     nullptr,
                                     2,
                                     1,
                                     false,
                                     false,
                                     true,
                                     false,
                                     aPoint))
          << "U=" << aU << " hint=" << anIndex;
        EXPECT_LT(aPoint.Distance(anExpected), 1.0e-13) << "U=" << aU << " hint=" << anIndex;
      }
    }
  }
}

TEST(Geom_BSplineSurfaceTest, Segment_TwoUlpAndCoincidentBounds_ValidSurface)
{
  // Knots of the matching curve test in one direction, linear in the other.
  constexpr double           aPi = 0x1.921fb54442d18p+1;
  NCollection_Array1<double> aKnots(1, 23);
  NCollection_Array1<int>    aMults(1, 23);
  for (int anIndex = 1; anIndex <= 23; ++anIndex)
  {
    aKnots(anIndex) = 2.0 * aPi * (anIndex - 1) / 22;
    aMults(anIndex) = anIndex == 1 || anIndex == 23 ? 4 : 1;
  }
  aKnots(12) = std::nextafter(aPi, 0.0);
  aKnots(23) = 2.0 * aPi;
  NCollection_Array1<double> aLinKnots(1, 2);
  NCollection_Array1<int>    aLinMults(1, 2);
  aLinKnots(1) = 0.0;
  aLinKnots(2) = 1.0;
  aLinMults(1) = aLinMults(2) = 2;

  const double aNextUlp =
    std::nextafter(aKnots(13), std::numeric_limits<double>::infinity()) - aKnots(13);
  for (const bool isInU : {true, false})
  {
    NCollection_Array2<gp_Pnt> aPoles(1, isInU ? 25 : 2, 1, isInU ? 2 : 25);
    for (int anIndex = 1; anIndex <= 25; ++anIndex)
    {
      for (int aLin = 1; aLin <= 2; ++aLin)
      {
        const gp_Pnt aPole(2 * anIndex - 1, 2 * anIndex, anIndex % 3 + aLin);
        aPoles(isInU ? anIndex : aLin, isInU ? aLin : anIndex) = aPole;
      }
    }
    const occ::handle<Geom_BSplineSurface> anOriginal =
      isInU ? new Geom_BSplineSurface(aPoles, aKnots, aLinKnots, aMults, aLinMults, 3, 1)
            : new Geom_BSplineSurface(aPoles, aLinKnots, aKnots, aLinMults, aMults, 1, 3);
    for (const double aFirst : {aPi, aPi + 0.1, aKnots(13) - 3.0 * aNextUlp})
    {
      double aLast = aFirst;
      for (int anOffset = 0; anOffset <= 3; ++anOffset)
      {
        SCOPED_TRACE(isInU);
        SCOPED_TRACE(aFirst);
        SCOPED_TRACE(anOffset);
        const occ::handle<Geom_BSplineSurface> aSurface =
          occ::down_cast<Geom_BSplineSurface>(anOriginal->Copy());
        if (isInU)
        {
          aSurface->Segment(aFirst, aLast, 0.0, 1.0, 0.0, 0.0);
        }
        else
        {
          aSurface->Segment(0.0, 1.0, aFirst, aLast, 0.0, 0.0);
        }

        double aU1 = 0.0, aU2 = 0.0, aV1 = 0.0, aV2 = 0.0;
        aSurface->Bounds(aU1, aU2, aV1, aV2);
        const double aMin = isInU ? aU1 : aV1;
        const double aMax = isInU ? aU2 : aV2;
        ASSERT_GT(aMax, aMin);
        EXPECT_LE(aMin, aFirst);
        EXPECT_GE(aMax, aLast);
        const int aNbKnots = isInU ? aSurface->NbUKnots() : aSurface->NbVKnots();
        const int aDeg     = isInU ? aSurface->UDegree() : aSurface->VDegree();
        EXPECT_EQ(isInU ? aSurface->UMultiplicity(1) : aSurface->VMultiplicity(1), aDeg + 1);
        EXPECT_EQ(isInU ? aSurface->UMultiplicity(aNbKnots) : aSurface->VMultiplicity(aNbKnots),
                  aDeg + 1);
        for (int aSample = 0; aSample <= 8; ++aSample)
        {
          const double aParameter = aMin + (aMax - aMin) * aSample / 8;
          for (const double aLin : {0.0, 1.0})
          {
            const double aU = isInU ? aParameter : aLin;
            const double aV = isInU ? aLin : aParameter;
            EXPECT_NEAR(aSurface->EvalD0(aU, aV).Distance(anOriginal->EvalD0(aU, aV)),
                        0.0,
                        1.0e-11);
          }
        }
        aLast = std::nextafter(aLast, std::numeric_limits<double>::infinity());
      }
    }
  }
}

//==================================================================================================

TEST(Geom_BSplineSurfaceTest, EqualWeights_AreNotStored)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int anU = 1; anU <= 3; ++anU)
  {
    for (int aV = 1; aV <= 3; ++aV)
    {
      aPoles(anU, aV) = gp_Pnt(anU, aV, anU == 2 && aV == 2 ? 2.0 : 0.0);
    }
  }
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  aWeights.Init(2.5);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  const Geom_BSplineSurface aSurface(aPoles, aWeights, aKnots, aKnots, aMults, aMults, 2, 2);
  const Geom_BSplineSurface anImplicit(aPoles, aKnots, aKnots, aMults, aMults, 2, 2);

  expectUnitWeights(aSurface);
  EXPECT_EQ(aSurface.Weight(2, 3), 1.0);
  EXPECT_FALSE(anImplicit.IsURational());
  EXPECT_FALSE(anImplicit.IsVRational());
  EXPECT_EQ(anImplicit.Weight(2, 3), 1.0);

  const Geom_BSplineSurface aCopy(aSurface);
  expectUnitWeights(aCopy);

  // Equal weights cancel, so both surfaces use one polynomial evaluation.
  for (const double anU : {0.0, 0.3, 1.0})
  {
    for (const double aV : {0.0, 0.6, 1.0})
    {
      EXPECT_NEAR(aSurface.EvalD0(anU, aV).Distance(anImplicit.EvalD0(anU, aV)), 0.0, 1.0e-14);
    }
  }
}

//==================================================================================================

TEST(Geom_BSplineSurfaceTest, EqualWeights_Mutators_StayPolynomial)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int anU = 1; anU <= 3; ++anU)
  {
    for (int aV = 1; aV <= 3; ++aV)
    {
      aPoles(anU, aV) = gp_Pnt(anU, aV, anU == 2 && aV == 2 ? 2.0 : 0.0);
    }
  }
  NCollection_Array2<double> aWeights(1, 3, 1, 3);
  aWeights.Init(2.5);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;
  Geom_BSplineSurface aSurface(aPoles, aWeights, aKnots, aKnots, aMults, aMults, 2, 2);

  aSurface.IncreaseDegree(3, 3);
  expectUnitWeights(aSurface);
  aSurface.InsertUKnot(0.5, 1, 0.0);
  expectUnitWeights(aSurface);
  aSurface.InsertVKnot(0.25, 1, 0.0);
  expectUnitWeights(aSurface);
  aSurface.ExchangeUV();
  expectUnitWeights(aSurface);
  aSurface.Segment(0.1, 0.9, 0.2, 0.8);
  expectUnitWeights(aSurface);
  aSurface.UReverse();
  aSurface.VReverse();
  expectUnitWeights(aSurface);
}

//==================================================================================================

TEST(Geom_BSplineSurfaceTest, SetWeight_StoresOnlyDifferingWeights)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int anU = 1; anU <= 3; ++anU)
  {
    for (int aV = 1; aV <= 3; ++aV)
    {
      aPoles(anU, aV) = gp_Pnt(anU, aV, anU == 2 && aV == 2 ? 2.0 : 0.0);
    }
  }
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;
  Geom_BSplineSurface aSurface(aPoles, aKnots, aKnots, aMults, aMults, 2, 2);
  const gp_Pnt        aMidPolynomial = aSurface.EvalD0(0.5, 0.5);
  ASSERT_FALSE(aSurface.IsURational() || aSurface.IsVRational());

  aSurface.SetWeight(1, 1, 1.0);
  expectUnitWeights(aSurface);

  aSurface.SetWeight(2, 2, 4.0);
  EXPECT_TRUE(aSurface.IsURational());
  EXPECT_TRUE(aSurface.IsVRational());
  ASSERT_NE(aSurface.Weights(), nullptr);
  EXPECT_EQ(aSurface.Weight(2, 2), 4.0);
  EXPECT_GT(aSurface.EvalD0(0.5, 0.5).Distance(aMidPolynomial), 0.1);

  aSurface.SetWeight(2, 2, 1.0);
  expectUnitWeights(aSurface);
  EXPECT_NEAR(aSurface.EvalD0(0.5, 0.5).Distance(aMidPolynomial), 0.0, 1.0e-14);
}
