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

#include <FairCurve_AnalysisCode.hxx>
#include <FairCurve_MinimalVariation.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
constexpr double THE_MVC_TOLERANCE  = 1.e-6;
constexpr int    THE_MVC_ITERATIONS = 50;

//==================================================================================================

double variationTangentAngle(const occ::handle<Geom2d_BSplineCurve>& theCurve, const bool theAtEnd)
{
  const auto [aPoint, aTangent] =
    theCurve->EvalD1(theAtEnd ? theCurve->LastParameter() : theCurve->FirstParameter());
  return gp_Vec2d(1.0, 0.0).Angle(aTangent);
}

//==================================================================================================

double variationCurvature(const occ::handle<Geom2d_BSplineCurve>& theCurve, const bool theAtEnd)
{
  const auto [aPoint, aD1, aD2] =
    theCurve->EvalD2(theAtEnd ? theCurve->LastParameter() : theCurve->FirstParameter());
  return aD1.Crossed(aD2) / std::pow(aD1.Magnitude(), 3);
}

//==================================================================================================

// Checks end points, length and middle point of minimum.
void checkVariation(const FairCurve_MinimalVariation& theCurveBuilder,
                    const double                      theLength,
                    const double                      theMidX,
                    const double                      theMidY)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = theCurveBuilder.Curve();
  EXPECT_LE(aCurve->EvalD0(aCurve->FirstParameter()).Distance(gp_Pnt2d(0.0, 0.0)), 1.e-9);
  EXPECT_LE(aCurve->EvalD0(aCurve->LastParameter()).Distance(gp_Pnt2d(10.0, 0.0)), 1.e-9);

  const Geom2dAdaptor_Curve anAdaptor(aCurve);
  const double              aFirst    = anAdaptor.FirstParameter();
  const double              aRange    = anAdaptor.LastParameter() - aFirst;
  double                    aLength   = 0.0;
  gp_Pnt2d                  aPrevious = anAdaptor.EvalD0(aFirst);
  for (int anIndex = 1; anIndex <= 2000; ++anIndex)
  {
    const gp_Pnt2d aPoint = anAdaptor.EvalD0(aFirst + aRange * anIndex / 2000.0);
    aLength += aPoint.Distance(aPrevious);
    aPrevious = aPoint;
  }
  const gp_Pnt2d aMid = aCurve->EvalD0(0.5 * (aCurve->FirstParameter() + aCurve->LastParameter()));
  EXPECT_NEAR(aLength, theLength, 1.e-4);
  EXPECT_NEAR(aMid.X(), theMidX, 1.e-4);
  EXPECT_NEAR(aMid.Y(), theMidY, 1.e-4);
}

//==================================================================================================

void computeSymmetricTangents(const double thePhysicalRatio,
                              const bool   theFreeSliding,
                              const double theLength,
                              const double theMidY)
{
  FairCurve_MinimalVariation aBuilder(gp_Pnt2d(0.0, 0.0),
                                      gp_Pnt2d(10.0, 0.0),
                                      0.5,
                                      0.0,
                                      thePhysicalRatio);
  aBuilder.SetAngle1(0.6);
  aBuilder.SetAngle2(0.6);
  aBuilder.SetFreeSliding(theFreeSliding);

  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBuilder.Compute(aCode, THE_MVC_ITERATIONS, THE_MVC_TOLERANCE));
  EXPECT_EQ(aCode, FairCurve_OK);
  EXPECT_NEAR(variationTangentAngle(aBuilder.Curve(), false), 0.6, 1.e-5);
  EXPECT_NEAR(variationTangentAngle(aBuilder.Curve(), true), -0.6, 1.e-5);
  checkVariation(aBuilder, theLength, 5.0, theMidY);
}
} // namespace

//==================================================================================================

TEST(FairCurve_MinimalVariationTest, Compute_SymmetricTangentsFixedSliding_KeepsEndAngles)
{
  computeSymmetricTangents(0.0, false, 10.626193, 1.546681);
}

//==================================================================================================

TEST(FairCurve_MinimalVariationTest, Compute_SymmetricTangentsFreeSliding_KeepsEndAngles)
{
  computeSymmetricTangents(0.0, true, 10.626193, 1.546681);
}

//==================================================================================================

TEST(FairCurve_MinimalVariationTest, Compute_MixedPhysicalRatio_KeepsEndAngles)
{
  computeSymmetricTangents(0.5, false, 10.626441, 1.547089);
}

//==================================================================================================

TEST(FairCurve_MinimalVariationTest, Compute_ImposedCurvatures_KeepsAnglesAndCurvatures)
{
  FairCurve_MinimalVariation aBuilder(gp_Pnt2d(0.0, 0.0), gp_Pnt2d(10.0, 0.0), 0.5);
  aBuilder.SetConstraintOrder1(2);
  aBuilder.SetConstraintOrder2(2);
  aBuilder.SetAngle1(0.5);
  aBuilder.SetAngle2(0.4);
  aBuilder.SetCurvature1(-0.1);
  aBuilder.SetCurvature2(-0.15);

  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBuilder.Compute(aCode, THE_MVC_ITERATIONS, THE_MVC_TOLERANCE));
  EXPECT_EQ(aCode, FairCurve_OK);
  EXPECT_NEAR(variationTangentAngle(aBuilder.Curve(), false), 0.5, 1.e-5);
  EXPECT_NEAR(variationTangentAngle(aBuilder.Curve(), true), -0.4, 1.e-5);
  EXPECT_NEAR(variationCurvature(aBuilder.Curve(), false), -0.1, 1.e-5);
  EXPECT_NEAR(variationCurvature(aBuilder.Curve(), true), -0.15, 1.e-5);
  checkVariation(aBuilder, 10.298048, 4.977346, 1.019155);
}

//==================================================================================================

TEST(FairCurve_MinimalVariationTest, Compute_OneFreeEnd_KeepsConstrainedAngle)
{
  FairCurve_MinimalVariation aBuilder(gp_Pnt2d(0.0, 0.0), gp_Pnt2d(10.0, 0.0), 0.5);
  aBuilder.SetConstraintOrder2(0);
  aBuilder.SetAngle1(0.5);
  aBuilder.SetSlidingFactor(1.05);

  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBuilder.Compute(aCode, THE_MVC_ITERATIONS, THE_MVC_TOLERANCE));
  EXPECT_EQ(aCode, FairCurve_OK);
  EXPECT_NEAR(variationTangentAngle(aBuilder.Curve(), false), 0.5, 1.e-5);
  checkVariation(aBuilder, 10.627016, 5.036042, 1.545939);
}

// Hessian is not convex between start and these constraints.
TEST(FairCurve_MinimalVariationTest, Compute_CurvatureConstraintsWithSliding_ReachesEndAngle)
{
  const gp_Pnt2d   aStart(0.0, 0.0);
  const gp_Pnt2d   anEnd(10.0, 2.162056989439944);
  constexpr double anAngle1 = 0.7822795035805854;

  FairCurve_MinimalVariation aCurve(aStart,
                                    anEnd,
                                    1.6104916912911591,
                                    -0.008277119574750913,
                                    0.034292982939055139);
  aCurve.SetConstraintOrder1(2);
  aCurve.SetConstraintOrder2(2);
  aCurve.SetAngle1(anAngle1);
  aCurve.SetAngle2(-0.72938452912931795);
  aCurve.SetCurvature1(0.068786408722558562);
  aCurve.SetCurvature2(0.0044585167533041509);
  aCurve.SetFreeSliding(false);
  aCurve.SetSlidingFactor(1.1520028415581216);

  FairCurve_AnalysisCode aCode = FairCurve_OK;
  ASSERT_TRUE(aCurve.Compute(aCode, 100, 1.0e-6));
  EXPECT_EQ(aCode, FairCurve_OK);

  const gp_Vec2d aDerivative = aCurve.Curve()->EvalDN(aCurve.Curve()->FirstParameter(), 1);
  EXPECT_NEAR(std::abs(aDerivative.Angle(gp_Vec2d(aStart, anEnd))), anAngle1, 1.0e-4);
}
