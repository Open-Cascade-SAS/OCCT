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
#include <FairCurve_Batten.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
constexpr double THE_BATTEN_TOLERANCE  = 1.e-6;
constexpr int    THE_BATTEN_ITERATIONS = 50;

//==================================================================================================

double battenLength(const occ::handle<Geom2d_BSplineCurve>& theCurve)
{
  const Geom2dAdaptor_Curve anAdaptor(theCurve);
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
  return aLength;
}

//==================================================================================================

// Signed angle of tangent with X axis at a curve end.
double battenTangentAngle(const occ::handle<Geom2d_BSplineCurve>& theCurve, const bool theAtEnd)
{
  const auto [aPoint, aTangent] =
    theCurve->EvalD1(theAtEnd ? theCurve->LastParameter() : theCurve->FirstParameter());
  return gp_Vec2d(1.0, 0.0).Angle(aTangent);
}

//==================================================================================================

// Tolerances are above solver tolerance 1.e-6, but small enough to reject other local minima.
void checkBattenShape(const FairCurve_Batten& theBatten,
                      const double            theLength,
                      const double            theMidX,
                      const double            theMidY)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = theBatten.Curve();
  const gp_Pnt2d aMid = aCurve->EvalD0(0.5 * (aCurve->FirstParameter() + aCurve->LastParameter()));
  EXPECT_NEAR(battenLength(aCurve), theLength, 1.e-4);
  EXPECT_NEAR(aMid.X(), theMidX, 1.e-4);
  EXPECT_NEAR(aMid.Y(), theMidY, 1.e-4);
}

//==================================================================================================

void checkBattenEnds(const FairCurve_Batten& theBatten,
                     const gp_Pnt2d&         theStart,
                     const gp_Pnt2d&         theEnd)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = theBatten.Curve();
  EXPECT_LE(aCurve->EvalD0(aCurve->FirstParameter()).Distance(theStart), 1.e-9);
  EXPECT_LE(aCurve->EvalD0(aCurve->LastParameter()).Distance(theEnd), 1.e-9);
}

//==================================================================================================

// Mirror symmetry about perpendicular bisector of chord y = 0, x in [0, 10].
void checkBattenSymmetry(const FairCurve_Batten& theBatten)
{
  const occ::handle<Geom2d_BSplineCurve> aCurve = theBatten.Curve();
  const double                           aFirst = aCurve->FirstParameter();
  const double                           aLast  = aCurve->LastParameter();
  for (int anIndex = 1; anIndex < 10; ++anIndex)
  {
    const double   aShift  = (aLast - aFirst) * anIndex / 20.0;
    const gp_Pnt2d aPoint1 = aCurve->EvalD0(aFirst + aShift);
    const gp_Pnt2d aPoint2 = aCurve->EvalD0(aLast - aShift);
    EXPECT_NEAR(aPoint1.X() + aPoint2.X(), 10.0, 1.e-4);
    EXPECT_NEAR(aPoint1.Y(), aPoint2.Y(), 1.e-4);
  }
}

const gp_Pnt2d THE_BATTEN_START(0.0, 0.0);
const gp_Pnt2d THE_BATTEN_END(10.0, 0.0);
} // namespace

//==================================================================================================

TEST(FairCurve_BattenTest, Compute_SymmetricTangentsFixedSliding_SymmetricArc)
{
  FairCurve_Batten aBatten(THE_BATTEN_START, THE_BATTEN_END, 0.5);
  aBatten.SetAngle1(0.6);
  aBatten.SetAngle2(0.6);

  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBatten.Compute(aCode, THE_BATTEN_ITERATIONS, THE_BATTEN_TOLERANCE));
  EXPECT_EQ(aCode, FairCurve_OK);
  checkBattenEnds(aBatten, THE_BATTEN_START, THE_BATTEN_END);
  checkBattenSymmetry(aBatten);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), false), 0.6, 1.e-5);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), true), -0.6, 1.e-5);
  checkBattenShape(aBatten, 10.627493, 5.0, 1.548718);
}

//==================================================================================================

TEST(FairCurve_BattenTest, Compute_SymmetricTangentsFreeSliding_SymmetricArc)
{
  FairCurve_Batten aBatten(THE_BATTEN_START, THE_BATTEN_END, 0.5);
  aBatten.SetAngle1(0.6);
  aBatten.SetAngle2(0.6);
  aBatten.SetFreeSliding(true);

  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBatten.Compute(aCode, THE_BATTEN_ITERATIONS, THE_BATTEN_TOLERANCE));
  EXPECT_EQ(aCode, FairCurve_OK);
  checkBattenEnds(aBatten, THE_BATTEN_START, THE_BATTEN_END);
  checkBattenSymmetry(aBatten);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), false), 0.6, 1.e-5);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), true), -0.6, 1.e-5);
  checkBattenShape(aBatten, 10.643105, 5.0, 1.572988);
}

//==================================================================================================

TEST(FairCurve_BattenTest, Compute_UnequalTangentsFixedSliding_KeepsEndAngles)
{
  FairCurve_Batten aBatten(THE_BATTEN_START, THE_BATTEN_END, 0.5, 0.01);
  aBatten.SetAngle1(0.9);
  aBatten.SetAngle2(-0.3);
  aBatten.SetSlidingFactor(1.1);

  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBatten.Compute(aCode, THE_BATTEN_ITERATIONS, THE_BATTEN_TOLERANCE));
  EXPECT_EQ(aCode, FairCurve_OK);
  checkBattenEnds(aBatten, THE_BATTEN_START, THE_BATTEN_END);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), false), 0.9, 1.e-5);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), true), 0.3, 1.e-5);
  checkBattenShape(aBatten, 11.406643, 4.781296, 1.685456);
}

//==================================================================================================

TEST(FairCurve_BattenTest, Compute_OneFreeEnd_KeepsConstrainedAngle)
{
  FairCurve_Batten aBatten(THE_BATTEN_START, THE_BATTEN_END, 0.5);
  aBatten.SetConstraintOrder2(0);
  aBatten.SetAngle1(0.5);
  aBatten.SetSlidingFactor(1.05);

  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBatten.Compute(aCode, THE_BATTEN_ITERATIONS, THE_BATTEN_TOLERANCE));
  EXPECT_EQ(aCode, FairCurve_OK);
  checkBattenEnds(aBatten, THE_BATTEN_START, THE_BATTEN_END);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), false), 0.5, 1.e-5);
  checkBattenShape(aBatten, 10.694353, 5.003398, 1.70112);
}

//==================================================================================================

TEST(FairCurve_BattenTest, Compute_BothEndsFreeFixedSliding_StaysStraight)
{
  FairCurve_Batten aBatten(THE_BATTEN_START, THE_BATTEN_END, 0.5);
  aBatten.SetConstraintOrder1(0);
  aBatten.SetConstraintOrder2(0);
  aBatten.SetSlidingFactor(1.1);

  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBatten.Compute(aCode, THE_BATTEN_ITERATIONS, THE_BATTEN_TOLERANCE));
  checkBattenEnds(aBatten, THE_BATTEN_START, THE_BATTEN_END);
  // No end tangent is imposed: straight segment remains for any sliding factor.
  EXPECT_EQ(aCode, FairCurve_OK);
  checkBattenShape(aBatten, 10.0, 5.0, 0.0);
}

//==================================================================================================

TEST(FairCurve_BattenTest, Compute_SuccessiveMoves_FollowsNewConstraints)
{
  FairCurve_Batten aBatten(THE_BATTEN_START, THE_BATTEN_END, 0.5);
  aBatten.SetAngle1(0.3);
  aBatten.SetAngle2(0.3);
  FairCurve_AnalysisCode aCode = FairCurve_NotConverged;
  ASSERT_TRUE(aBatten.Compute(aCode, THE_BATTEN_ITERATIONS, THE_BATTEN_TOLERANCE));
  ASSERT_EQ(aCode, FairCurve_OK);

  // A large change of angles is applied by several homotopy steps.
  aBatten.SetP2(gp_Pnt2d(10.0, 3.0));
  aBatten.SetAngle1(1.4);
  aBatten.SetAngle2(1.0);
  ASSERT_TRUE(aBatten.Compute(aCode, THE_BATTEN_ITERATIONS, THE_BATTEN_TOLERANCE));
  EXPECT_EQ(aCode, FairCurve_OK);
  checkBattenEnds(aBatten, THE_BATTEN_START, gp_Pnt2d(10.0, 3.0));
  const double aChordAngle = std::atan2(3.0, 10.0);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), false), aChordAngle + 1.4, 1.e-5);
  EXPECT_NEAR(battenTangentAngle(aBatten.Curve(), true), aChordAngle - 1.0, 1.e-5);
  checkBattenShape(aBatten, 13.143983, 3.855478, 4.59197);
}
