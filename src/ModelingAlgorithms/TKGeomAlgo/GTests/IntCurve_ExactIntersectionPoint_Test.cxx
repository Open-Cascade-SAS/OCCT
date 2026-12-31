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

#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dConvert.hxx>
#include <Geom2dAPI_InterCurveCurve.hxx>
#include <Geom2dInt_ExactIntersectionPointOfTheIntPCurvePCurveOfGInter.hxx>
#include <Geom2dInt_GInter.hxx>
#include <IntRes2d_IntersectionPoint.hxx>
#include <NCollection_Array1.hxx>
#include <BSplCLib.hxx>
#include <gp_Ax22d.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace
{
//==================================================================================================

occ::handle<Geom2d_BSplineCurve> makeSlowMonotoneSelfCurve(const double theNoise)
{
  const double                 aAlpha = 7.5e-6, aBeta = 1.04533e-4, aBend = 100.0;
  const double                 aNoiseX[11] = {0, 1, -1, 2, -1, 0, 1, -2, 1, -1, 0};
  const double                 aNoiseY[11] = {0, -1, 1, -1, 2, 0, -1, 1, -2, 1, 0};
  const double                 aNoise = theNoise, aYBend = .0577;
  NCollection_Array1<gp_Pnt2d> aPoles(1, 21);
  for (int anIndex = 0; anIndex <= 10; ++anIndex)
  {
    aPoles.ChangeAt(anIndex) = gp_Pnt2d(aAlpha * anIndex / 10. + aNoise * aNoiseX[anIndex],
                                        5 - aBeta * anIndex / 10. + aNoise * aNoiseY[anIndex]);
  }
  const gp_Pnt2d aP = aPoles.At(10), aP9 = aPoles.At(9), aP8 = aPoles.At(8);
  const double   aD1X = 10 * (aP.X() - aP9.X()), aD1Y = 10 * (aP.Y() - aP9.Y());
  const double   aD2X = 90 * (aP.X() - 2 * aP9.X() + aP8.X()),
               aD2Y   = 90 * (aP.Y() - 2 * aP9.Y() + aP8.Y());
  for (int anIndex = 1; anIndex <= 10; ++anIndex)
  {
    const double aLinear = anIndex / 10., aQuadratic = anIndex * (anIndex - 1) / 90.,
                 aCubic   = anIndex * (anIndex - 1) * (anIndex - 2) / 720.,
                 aQuartic = anIndex * (anIndex - 1) * (anIndex - 2) * (anIndex - 3) / 5040.;
    aPoles.ChangeAt(anIndex + 10) =
      gp_Pnt2d(aP.X() + 3 * aD1X * aLinear + 4.5 * aD2X * aQuadratic - 27 * aBend * aCubic,
               aP.Y() + 3 * aD1Y * aLinear + 4.5 * aD2Y * aQuadratic - 81 * aYBend * aQuartic);
  }
  NCollection_Array1<double> aKnots(1, 3);
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = 1;
  aKnots.ChangeAt(2) = 4;
  NCollection_Array1<int> aMults(1, 3);
  aMults.ChangeAt(0) = 11;
  aMults.ChangeAt(1) = 10;
  aMults.ChangeAt(2) = 11;
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 10);
  if (!aCurve->RemoveKnot(2, 8, 1.e-8))
  {
    return nullptr;
  }
  for (int anIndex = 1; anIndex <= 17; ++anIndex)
  {
    aCurve->InsertKnot(1.0 + 3.0 * anIndex / 18.0, 1, 0.0);
  }
  return aCurve;
}

//==================================================================================================

int selfBinomial(const int theN, const int theK)
{
  int aValue = 1;
  for (int anIndex = 1; anIndex <= theK; ++anIndex)
  {
    aValue = aValue * (theN - anIndex + 1) / anIndex;
  }
  return aValue;
}

//==================================================================================================

occ::handle<Geom2d_BSplineCurve> makeSelfPolynomial(const std::array<double, 6>& theX,
                                                    const std::array<double, 6>& theY,
                                                    const int                    theDegree,
                                                    const double                 theLow,
                                                    const double                 theHigh,
                                                    const double                 theFirst,
                                                    const double                 theLast)
{
  std::array<double, 6> anX{}, aY{};
  for (int aPower = 0; aPower <= theDegree; ++aPower)
  {
    for (int anIndex = 0; anIndex <= aPower; ++anIndex)
    {
      const double aFactor = selfBinomial(aPower, anIndex) * std::pow(theHigh - theLow, anIndex)
                             * std::pow(theLow, aPower - anIndex);
      anX[anIndex] += theX[aPower] * aFactor;
      aY[anIndex] += theY[aPower] * aFactor;
    }
  }
  NCollection_Array1<gp_Pnt2d> aPoles(1, theDegree + 1);
  for (int anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    double anXValue = 0.0, aYValue = 0.0;
    for (int aPower = 0; aPower <= anIndex; ++aPower)
    {
      const double aFactor =
        double(selfBinomial(anIndex, aPower)) / selfBinomial(theDegree, aPower);
      anXValue += anX[aPower] * aFactor;
      aYValue += aY[aPower] * aFactor;
    }
    aPoles.ChangeAt(anIndex) = gp_Pnt2d(anXValue, aYValue);
  }
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    Geom2dConvert::CurveToBSplineCurve(new Geom2d_BezierCurve(aPoles));
  NCollection_Array1<double> aKnots = aCurve->Knots();
  BSplCLib::Reparametrize(theFirst, theLast, aKnots);
  aCurve->SetKnots(aKnots);
  return aCurve;
}
} // namespace

//==================================================================================================

TEST(IntCurve_SelfPointSearchTest, SlowMonotoneCurveRejectsDiagonalRoots)
{
  for (const double aNoise : std::array<double, 3>{1.e-12, 1.e-11, 1.e-10})
    for (const bool toReverse : std::array<bool, 2>{false, true})
      for (const bool toShift : std::array<bool, 2>{false, true})
        for (const bool hasNonuniformKnots : std::array<bool, 2>{false, true})
        {
          SCOPED_TRACE(::testing::Message()
                       << "noise=" << aNoise << " reversed=" << toReverse << " shifted=" << toShift
                       << " hasNonuniformKnots=" << hasNonuniformKnots);
          const occ::handle<Geom2d_BSplineCurve> aCurve = makeSlowMonotoneSelfCurve(aNoise);
          ASSERT_FALSE(aCurve.IsNull());
          if (hasNonuniformKnots)
          {
            for (const double aKnot : std::array<double, 3>{.125, .731, 2.003})
            {
              aCurve->InsertKnot(aKnot, 1, 0.0);
            }
          }
          if (toReverse)
          {
            aCurve->Reverse();
          }
          if (toShift)
          {
            NCollection_Array1<double> aKnots = aCurve->Knots();
            BSplCLib::Reparametrize(-3.0, 1.0, aKnots);
            aCurve->SetKnots(aKnots);
          }
          ASSERT_FALSE(aCurve->IsRational());
          for (int anIndex = 1; anIndex < aCurve->NbPoles(); ++anIndex)
          {
            const double aDifference = aCurve->Pole(anIndex + 1).Y() - aCurve->Pole(anIndex).Y();
            if (toReverse)
            {
              ASSERT_GT(aDifference, 0.0);
            }
            else
            {
              ASSERT_LT(aDifference, 0.0);
            }
          }
          Geom2dAPI_InterCurveCurve anIntersection(aCurve, 1.e-10);
          ASSERT_TRUE(anIntersection.Intersector().IsDone());
          EXPECT_EQ(anIntersection.NbPoints(), 0);
        }
}

//==================================================================================================

TEST(IntCurve_SelfPointSearchTest, CloseCrossingAndTangencyKeepDistinctBranches)
{
  for (const bool isTangent : std::array<bool, 2>{false, true})
    for (const bool toReverse : std::array<bool, 2>{false, true})
      for (int aDomain = 0; aDomain < 3; ++aDomain)
      {
        SCOPED_TRACE(::testing::Message() << "tangent=" << isTangent << " reversed=" << toReverse
                                          << " domain=" << aDomain);
        const double aFirst = aDomain == 2 ? 2.0 : 0.0, aLast = aDomain == 0 ? 1.0 : aFirst + 1.e-7;
        const occ::handle<Geom2d_BSplineCurve> aCurve = isTangent
                                                          ? makeSelfPolynomial({-1, 0, 1, 0, 0, 0},
                                                                               {0, 1, 0, -2, 0, 1},
                                                                               5,
                                                                               -1.5,
                                                                               1.5,
                                                                               aFirst,
                                                                               aLast)
                                                          : makeSelfPolynomial({-1, 0, 1, 0, 0, 0},
                                                                               {0, -1, 0, 1, 0, 0},
                                                                               3,
                                                                               -1.5,
                                                                               1.5,
                                                                               aFirst,
                                                                               aLast);
        if (aDomain != 0)
        {
          aCurve->Scale(gp_Pnt2d(0, 0), 1.e-5);
        }
        if (toReverse)
        {
          aCurve->Reverse();
        }
        Geom2dAPI_InterCurveCurve anIntersection(aCurve, 1.e-10);
        ASSERT_TRUE(anIntersection.Intersector().IsDone());
        ASSERT_EQ(anIntersection.NbPoints(), 1);
        EXPECT_EQ(anIntersection.NbSegments(), 0);
        const IntRes2d_IntersectionPoint& aPoint = anIntersection.Intersector().Point(1);
        const double                      aU = aPoint.ParamOnFirst(), aV = aPoint.ParamOnSecond();
        EXPECT_GT(std::abs(aU - aV), 1.e-9);
        EXPECT_LE(aCurve->EvalD0(aU).Distance(aCurve->EvalD0(aV)), 1.e-10);
        EXPECT_NEAR((std::min(aU, aV) - aFirst) / (aLast - aFirst), 1.0 / 6.0, 1.e-5);
        EXPECT_NEAR((std::max(aU, aV) - aFirst) / (aLast - aFirst), 5.0 / 6.0, 1.e-5);
      }
}

//==================================================================================================

TEST(IntCurve_SelfPointSearchTest, CuspDoesNotCreateDistinctBranches)
{
  for (int aDomain = 0; aDomain < 3; ++aDomain)
  {
    const double aFirst = aDomain == 2 ? 2.0 : 0.0, aLast = aDomain == 0 ? 1.0 : aFirst + 1.e-7;
    const occ::handle<Geom2d_BSplineCurve> aCurve =
      makeSelfPolynomial({0, 0, 1, 0, 0, 0}, {0, 0, 0, 1, 0, 0}, 3, -1.0, 1.0, aFirst, aLast);
    if (aDomain != 0)
    {
      aCurve->Scale(gp_Pnt2d(0, 0), 1.e-5);
    }
    Geom2dAPI_InterCurveCurve anIntersection(aCurve, 1.e-10);
    ASSERT_TRUE(anIntersection.Intersector().IsDone());
    EXPECT_EQ(anIntersection.NbPoints(), 0);
    EXPECT_EQ(anIntersection.NbSegments(), 0);
  }
}

//==================================================================================================

TEST(IntCurve_SelfPointSearchTest, DistinctCurveSearchKeepsItsDomains)
{
  const occ::handle<Geom2d_BSplineCurve> aFirst =
    makeSelfPolynomial({0, 1, 0, 0, 0, 0}, {0, 0, 1, 0, 0, 0}, 2, -1.0, 1.0, 0.0, 1.0);
  const occ::handle<Geom2d_BSplineCurve> aCrossing =
    makeSelfPolynomial({0, 1, 0, 0, 0, 0}, {1, 0, -1, 0, 0, 0}, 2, -1.0, 1.0, 0.0, 1.0);
  const occ::handle<Geom2d_BSplineCurve> aDisjoint =
    makeSelfPolynomial({0, 1, 0, 0, 0, 0}, {-1, 0, -1, 0, 0, 0}, 2, -1.0, 1.0, 0.0, 1.0);
  Geom2dAPI_InterCurveCurve aCrossIntersection(aFirst, aCrossing, 1.e-10);
  ASSERT_TRUE(aCrossIntersection.Intersector().IsDone());
  EXPECT_EQ(aCrossIntersection.NbPoints(), 2);
  EXPECT_EQ(aCrossIntersection.NbSegments(), 0);
  Geom2dAPI_InterCurveCurve aDisjointIntersection(aFirst, aDisjoint, 1.e-10);
  ASSERT_TRUE(aDisjointIntersection.Intersector().IsDone());
  EXPECT_EQ(aDisjointIntersection.NbPoints(), 0);
  EXPECT_EQ(aDisjointIntersection.NbSegments(), 0);
}

//==================================================================================================

TEST(IntCurve_ExactIntersectionPointTest, OsculatingContact_UnconvergedSearch_RootIsKept)
{
  // Parabola y = 1 - x * x / 2 has contact of order 4 with unit circle at (0, 1).
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt2d(-0.05, 0.99875);
  aPoles.ChangeAt(1) = gp_Pnt2d(0.0, 1.00125);
  aPoles.ChangeAt(2) = gp_Pnt2d(0.05, 0.99875);
  const Geom2dAdaptor_Curve aCircle(new Geom2d_Circle(gp_Ax22d(), 1.0));
  const Geom2dAdaptor_Curve aParabola(new Geom2d_BezierCurve(aPoles));

  Geom2dInt_ExactIntersectionPointOfTheIntPCurvePCurveOfGInter anExact(aCircle, aParabola, 1.0e-7);
  anExact.Perform(M_PI_2 - 0.015, 0.2, M_PI_2 - 0.05, 0.0, M_PI_2 + 0.05, 1.0);

  EXPECT_FALSE(anExact.AnErrorOccurred());
  ASSERT_EQ(anExact.NbRoots(), 1);
  double aU = 0.0, aV = 0.0;
  anExact.Roots(aU, aV);
  EXPECT_LE(aCircle.Value(aU).Distance(aParabola.Value(aV)), 1.0e-7);
}
