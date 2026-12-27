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

#include <AppDef_BSplineCompute.hxx>
#include <AppDef_MultiLine.hxx>
#include <AppDef_MultiPointConstraint.hxx>
#include <AppDef_ParLeastSquareOfMyGradientOfCompute.hxx>
#include <AppParCurves_Constraint.hxx>
#include <AppParCurves_MultiBSpCurve.hxx>
#include <AppParCurves_MultiCurve.hxx>
#include <MathUtils_Vector.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>

#include <gtest/gtest.h>

#include <array>
#include <utility>

namespace
{
//==================================================================================================

AppDef_MultiLine makeLine(const int theNb3d, const int theNb2d, const bool theCurvature)
{
  AppDef_MultiLine aLine(21);
  for (int anIndex = 1; anIndex <= 21; ++anIndex)
  {
    const double                aU = (anIndex - 1) / 20.0;
    AppDef_MultiPointConstraint aPoint(theNb3d, theNb2d);
    if (theNb3d != 0)
    {
      aPoint.SetPoint(1, gp_Pnt(aU, aU * aU, aU * aU * aU));
      aPoint.SetTang(1, gp_Vec(1.0, 2.0 * aU, 3.0 * aU * aU));
      if (theCurvature)
      {
        aPoint.SetCurv(1, gp_Vec(0.0, 2.0, 6.0 * aU));
      }
    }
    if (theNb2d != 0)
    {
      aPoint.SetPoint2d(theNb3d + 1, gp_Pnt2d(aU, aU * aU));
      aPoint.SetTang2d(theNb3d + 1, gp_Vec2d(1.0, 2.0 * aU));
      if (theCurvature)
      {
        aPoint.SetCurv2d(theNb3d + 1, gp_Vec2d(0.0, 2.0));
      }
    }
    aLine.SetValue(anIndex, aPoint);
  }
  return aLine;
}

//==================================================================================================

MathUtils_Vector parameters()
{
  MathUtils_Vector aParams(1, 21);
  for (int anIndex = 1; anIndex <= 21; ++anIndex)
  {
    aParams(anIndex) = (anIndex - 1) / 20.0;
  }
  return aParams;
}

//==================================================================================================

void checkEndpoint(const AppParCurves_MultiCurve& theCurve,
                   const double                   theU,
                   const double                   theScale,
                   const bool                     theCurvature)
{
  gp_Pnt aPoint;
  gp_Vec aD1, aD2;
  theCurve.D2(1, theU, aPoint, aD1, aD2);
  EXPECT_NEAR(aPoint.Distance(gp_Pnt(theU, theU * theU, theU * theU * theU)), 0.0, 1.e-10);
  if (!theCurvature)
  {
    return;
  }
  EXPECT_NEAR((aD1 - gp_Vec(1.0, 2.0 * theU, 3.0 * theU * theU) * theScale).Magnitude(),
              0.0,
              1.e-9);
  EXPECT_NEAR((aD2 - gp_Vec(0.0, 2.0, 6.0 * theU) * (theScale * theScale)).Magnitude(), 0.0, 1.e-8);
  gp_Pnt2d aPoint2d;
  gp_Vec2d aD12d, aD22d;
  theCurve.D2(2, theU, aPoint2d, aD12d, aD22d);
  EXPECT_NEAR(aPoint2d.Distance(gp_Pnt2d(theU, theU * theU)), 0.0, 1.e-10);
  EXPECT_NEAR((aD12d - gp_Vec2d(1.0, 2.0 * theU) * theScale).Magnitude(), 0.0, 1.e-9);
  EXPECT_NEAR((aD22d - gp_Vec2d(0.0, 2.0) * (theScale * theScale)).Magnitude(), 0.0, 1.e-8);
}

//==================================================================================================

template <typename Fit>
void checkEndpointConstraints()
{
  AppDef_MultiLine aLine(21);
  MathUtils_Vector aParameters(1, 21);
  for (int anIndex = 1; anIndex <= 21; ++anIndex)
  {
    const double aU = (anIndex - 1) / 20.0;
    // SetValue shares the point arrays, so each row needs an independent object.
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(10 + aU, 20 + aU * aU, 30 + aU * aU * aU));
    aPoint.SetTang(1, gp_Vec(1, 2 * aU, 3 * aU * aU));
    aPoint.SetCurv(1, gp_Vec(0, 2, 6 * aU));
    aPoint.SetPoint2d(2, gp_Pnt2d(40 + aU, 50 + aU * aU));
    aPoint.SetTang2d(2, gp_Vec2d(1, 2 * aU));
    aPoint.SetCurv2d(2, gp_Vec2d(0, 2));
    aLine.SetValue(anIndex, aPoint);
    aParameters(anIndex) = aU;
  }

  const std::array<std::pair<AppParCurves_Constraint, AppParCurves_Constraint>, 5> aConstraints = {
    {{AppParCurves_PassPoint, AppParCurves_CurvaturePoint},
     {AppParCurves_CurvaturePoint, AppParCurves_PassPoint},
     {AppParCurves_NoConstraint, AppParCurves_CurvaturePoint},
     {AppParCurves_CurvaturePoint, AppParCurves_NoConstraint},
     {AppParCurves_CurvaturePoint, AppParCurves_CurvaturePoint}}};
  for (const auto& [aFirst, aLast] : aConstraints)
  {
    SCOPED_TRACE(testing::Message() << aFirst << "," << aLast);
    Fit aFit(aLine, 1, 21, aFirst, aLast, 8);
    // A degree-seven Bezier uses lambda = 1/7 for the supplied derivatives.
    aFit.Perform(aParameters, 1.0 / 7.0, 1.0 / 7.0);
    ASSERT_TRUE(aFit.IsDone());
    const AppParCurves_MultiCurve aCurve = aFit.BezierValue();
    for (const double aU : std::array<double, 2>{{0, 1}})
    {
      gp_Pnt aPoint;
      gp_Vec aD1, aD2;
      aCurve.D2(1, aU, aPoint, aD1, aD2);
      gp_Pnt2d aPoint2d;
      gp_Vec2d aD12d, aD22d;
      aCurve.D2(2, aU, aPoint2d, aD12d, aD22d);
      // The input is a cubic polynomial, so all endpoint values have an exact fit.
      EXPECT_NEAR(aPoint.Distance(gp_Pnt(10 + aU, 20 + aU * aU, 30 + aU * aU * aU)), 0, 1.e-9);
      EXPECT_NEAR(aPoint2d.Distance(gp_Pnt2d(40 + aU, 50 + aU * aU)), 0, 1.e-9);
      if ((aU == 0 ? aFirst : aLast) == AppParCurves_CurvaturePoint)
      {
        EXPECT_NEAR((aD1 - gp_Vec(1, 2 * aU, 3 * aU * aU)).Magnitude(), 0, 1.e-9);
        EXPECT_NEAR((aD2 - gp_Vec(0, 2, 6 * aU)).Magnitude(), 0, 1.e-8);
        EXPECT_NEAR((aD12d - gp_Vec2d(1, 2 * aU)).Magnitude(), 0, 1.e-9);
        EXPECT_NEAR((aD22d - gp_Vec2d(0, 2)).Magnitude(), 0, 1.e-8);
      }
    }
  }
}
} // namespace

TEST(AppDef_LeastSquare, NonUniformEndpointCurvature)
{
  const AppDef_MultiLine           aLine         = makeLine(1, 1, true);
  const MathUtils_Vector           aParams       = parameters();
  const double                     aKnotValues[] = {0.0, 0.2, 0.7, 1.0};
  const int                        aMultValues[] = {4, 1, 1, 4};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 4);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 4);
  for (const bool isFirst : {false, true})
  {
    for (const bool isLast : {false, true})
    {
      for (const double aScale : {1.0, 1.7})
      {
        SCOPED_TRACE(testing::Message() << isFirst << "," << isLast << "," << aScale);
        AppDef_ParLeastSquareOfMyGradientOfCompute aFit(
          aLine,
          aKnots,
          aMults,
          1,
          21,
          isFirst ? AppParCurves_CurvaturePoint : AppParCurves_PassPoint,
          isLast ? AppParCurves_CurvaturePoint : AppParCurves_PassPoint,
          6);
        aFit.Perform(aParams, aScale * 0.2 / 3.0, aScale * 0.3 / 3.0);
        ASSERT_TRUE(aFit.IsDone());
        checkEndpoint(aFit.BSplineValue(), 0.0, aScale, isFirst);
        checkEndpoint(aFit.BSplineValue(), 1.0, aScale, isLast);
      }
    }
  }
}

TEST(AppDef_LeastSquare, FullyConstrainedBezier)
{
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(makeLine(1, 1, true),
                                                  1,
                                                  21,
                                                  AppParCurves_CurvaturePoint,
                                                  AppParCurves_CurvaturePoint,
                                                  6);
  aFit.Perform(parameters(), 1.7 / 5.0, 1.7 / 5.0);
  ASSERT_TRUE(aFit.IsDone());
  checkEndpoint(aFit.BezierValue(), 0.0, 1.7, true);
  checkEndpoint(aFit.BezierValue(), 1.0, 1.7, true);
}

TEST(AppDef_LeastSquare, OverlappingConstraintsFail)
{
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(makeLine(1, 1, true),
                                                  1,
                                                  21,
                                                  AppParCurves_CurvaturePoint,
                                                  AppParCurves_CurvaturePoint,
                                                  5);
  aFit.Perform(parameters(), 0.25, 0.25);
  EXPECT_FALSE(aFit.IsDone());
}

TEST(AppDef_LeastSquare, FullyConstrainedPassPoints)
{
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(makeLine(1, 1, false),
                                                  1,
                                                  21,
                                                  AppParCurves_PassPoint,
                                                  AppParCurves_PassPoint,
                                                  2);
  aFit.Perform(parameters());
  ASSERT_TRUE(aFit.IsDone());
  checkEndpoint(aFit.BezierValue(), 0.0, 1.0, false);
  checkEndpoint(aFit.BezierValue(), 1.0, 1.0, false);
}

TEST(AppDef_LeastSquare, AutomaticCurvaturePreservesDerivatives)
{
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(makeLine(1, 1, true),
                                                  1,
                                                  21,
                                                  AppParCurves_CurvaturePoint,
                                                  AppParCurves_CurvaturePoint,
                                                  8);
  aFit.Perform(parameters());
  ASSERT_TRUE(aFit.IsDone());
  checkEndpoint(aFit.BezierValue(), 0.0, 1.0, true);
  checkEndpoint(aFit.BezierValue(), 1.0, 1.0, true);
}

TEST(AppDef_BSplineCompute, MissingCurvatureFallsBackToTangency)
{
  for (const int aNb3d : {0, 1})
  {
    for (const int aNb2d : {0, 1})
    {
      if (aNb3d + aNb2d == 0)
      {
        continue;
      }
      const AppDef_MultiLine aLine = makeLine(aNb3d, aNb2d, false);
      AppDef_BSplineCompute  aFit(parameters().Array1(), 4, 4, 1.e-6, 1.e-6, 0, false, true);
      aFit.SetConstraints(AppParCurves_CurvaturePoint, AppParCurves_CurvaturePoint);
      aFit.Perform(aLine);
      ASSERT_TRUE(aFit.IsAllApproximated());
      ASSERT_GT(aFit.Value().NbPoles(), 0);
      double anError3d, anError2d;
      aFit.Error(anError3d, anError2d);
      EXPECT_LT(anError3d, 1.e-6);
      EXPECT_LT(anError2d, 1.e-6);
    }
  }
}

TEST(AppDef_LeastSquare, LinearSplineCannotConstrainCurvature)
{
  const double                               aKnotValues[] = {0.0, 0.2, 0.4, 0.6, 0.8, 1.0};
  const int                                  aMultValues[] = {2, 1, 1, 1, 1, 2};
  const NCollection_Array1<double>           aKnots(aKnotValues[0], 1, 6);
  const NCollection_Array1<int>              aMults(aMultValues[0], 1, 6);
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(makeLine(1, 1, true),
                                                  aKnots,
                                                  aMults,
                                                  1,
                                                  21,
                                                  AppParCurves_CurvaturePoint,
                                                  AppParCurves_CurvaturePoint,
                                                  6);
  aFit.Perform(parameters(), 0.2, 0.2);
  EXPECT_FALSE(aFit.IsDone());
}

TEST(AppDef_LeastSquare, FullyConstrainedTangents)
{
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(makeLine(1, 1, false),
                                                  1,
                                                  21,
                                                  AppParCurves_TangencyPoint,
                                                  AppParCurves_TangencyPoint,
                                                  4);
  aFit.Perform(parameters());
  ASSERT_TRUE(aFit.IsDone());
  checkEndpoint(aFit.BezierValue(), 0.0, 1.0, true);
  checkEndpoint(aFit.BezierValue(), 1.0, 1.0, true);
  aFit.Perform(parameters(), 1.0 / 3.0, 1.0 / 3.0);
  ASSERT_TRUE(aFit.IsDone());
  const AppParCurves_MultiCurve aCurve = aFit.BezierValue();
  // Cubic input: Hermite interpolant reproduces D2.
  checkEndpoint(aCurve, 0.0, 1.0, true);
  checkEndpoint(aCurve, 1.0, 1.0, true);
}

TEST(AppDef_LeastSquare, AllEndpointConstraintPairs)
{
  const AppDef_MultiLine aLine = makeLine(1, 1, true);
  for (int aFirst = 0; aFirst <= 3; ++aFirst)
  {
    for (int aLast = 0; aLast <= 3; ++aLast)
    {
      SCOPED_TRACE(testing::Message() << aFirst << "," << aLast);
      for (const bool isAutomatic : {false, true})
      {
        AppDef_ParLeastSquareOfMyGradientOfCompute aFit(
          aLine,
          1,
          21,
          static_cast<AppParCurves_Constraint>(aFirst),
          static_cast<AppParCurves_Constraint>(aLast),
          6);
        if (isAutomatic)
        {
          aFit.Perform(parameters());
        }
        else
        {
          aFit.Perform(parameters(), 0.2, 0.2);
        }
        ASSERT_TRUE(aFit.IsDone());
        const AppParCurves_MultiCurve aCurve = aFit.BezierValue();
        for (int anIndex = 0; anIndex <= 20; ++anIndex)
        {
          const double aU = anIndex / 20.0;
          gp_Pnt       aPoint;
          aCurve.Value(1, aU, aPoint);
          EXPECT_NEAR(aPoint.Distance(gp_Pnt(aU, aU * aU, aU * aU * aU)), 0.0, 1.e-9);
        }
        checkEndpoint(aCurve, 0.0, 1.0, true);
        checkEndpoint(aCurve, 1.0, 1.0, true);
      }
    }
  }
}

TEST(AppDef_LeastSquare, SingularFitDoesNotPublishResult)
{
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(makeLine(1, 1, true),
                                                  1,
                                                  21,
                                                  AppParCurves_PassPoint,
                                                  AppParCurves_PassPoint,
                                                  6);
  aFit.Perform(parameters());
  ASSERT_TRUE(aFit.IsDone());
  MathUtils_Vector aRepeatedParameters(1, 21, 0.0);
  aFit.Perform(aRepeatedParameters);
  EXPECT_FALSE(aFit.IsDone());
  EXPECT_THROW(aFit.BezierValue(), Standard_Failure);
}

TEST(AppDef_LeastSquare, ReplacingConstraintsRecoversFromOverconstrainedFit)
{
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(makeLine(1, 0, true),
                                                  1,
                                                  21,
                                                  AppParCurves_CurvaturePoint,
                                                  AppParCurves_CurvaturePoint,
                                                  5);
  aFit.Perform(parameters());
  ASSERT_FALSE(aFit.IsDone());
  MathUtils_Vector aFirst(1, 3, 0.0), aLast(1, 3);
  aFirst(1) = 1.0;
  aLast(1)  = 1.0;
  aLast(2)  = 2.0;
  aLast(3)  = 3.0;
  aFit.Perform(parameters(), aFirst, aLast, 0.25, 0.25);
  ASSERT_TRUE(aFit.IsDone());
  gp_Pnt aPoint;
  aFit.BezierValue().Value(1, 1.0, aPoint);
  EXPECT_NEAR(aPoint.Distance(gp_Pnt(1.0, 1.0, 1.0)), 0.0, 1.e-12);
}

TEST(AppDef_BSplineCompute, CurvatureAcrossFittingModes)
{
  for (const bool isSquares : {false, true})
  {
    for (const bool isCutting : {false, true})
    {
      AppDef_BSplineCompute
        aFit(parameters().Array1(), 5, 5, 1.e-8, 1.e-8, 5, isCutting, isSquares);
      aFit.SetConstraints(AppParCurves_CurvaturePoint, AppParCurves_CurvaturePoint);
      aFit.Perform(makeLine(1, 1, true));
      ASSERT_TRUE(aFit.IsAllApproximated());
      ASSERT_TRUE(aFit.IsToleranceReached());
      checkEndpoint(aFit.Value(), 0.0, 1.0, true);
      checkEndpoint(aFit.Value(), 1.0, 1.0, true);
    }
  }
}

TEST(AppDef_BSplineCompute, SparseHermiteData)
{
  const AppDef_MultiLine aSource = makeLine(1, 1, true);
  AppDef_MultiLine       aLine(2);
  aLine.SetValue(1, aSource.Value(1));
  aLine.SetValue(2, aSource.Value(21));
  MathUtils_Vector aParams(1, 2);
  aParams(1) = 0.0;
  aParams(2) = 1.0;
  AppDef_BSplineCompute aFit(aParams.Array1(), 5, 5, 1.e-8, 1.e-8, 0, true, true);
  aFit.SetConstraints(AppParCurves_CurvaturePoint, AppParCurves_CurvaturePoint);
  aFit.Perform(aLine);
  ASSERT_TRUE(aFit.IsAllApproximated());
  EXPECT_TRUE(aFit.IsToleranceReached());
  checkEndpoint(aFit.Value(), 0.0, 1.0, true);
  checkEndpoint(aFit.Value(), 1.0, 1.0, true);
}

TEST(AppDef_BSplineCompute, UnmetToleranceAndFailedReuse)
{
  AppDef_MultiLine            aLine   = makeLine(1, 1, true);
  AppDef_MultiPointConstraint aMiddle = aLine.Value(11);
  aMiddle.SetPoint(1, gp_Pnt(0.5, 5.0, 0.125));
  aLine.SetValue(11, aMiddle);
  AppDef_BSplineCompute aFit(parameters().Array1(), 5, 5, 1.e-8, 1.e-8, 0, false, true);
  aFit.SetConstraints(AppParCurves_CurvaturePoint, AppParCurves_CurvaturePoint);
  aFit.Perform(aLine);
  ASSERT_TRUE(aFit.IsAllApproximated());
  EXPECT_FALSE(aFit.IsToleranceReached());
  checkEndpoint(aFit.Value(), 0.0, 1.0, true);
  checkEndpoint(aFit.Value(), 1.0, 1.0, true);
  double anError3d, anError2d;
  aFit.Error(anError3d, anError2d);
  EXPECT_GT(anError3d, 4.0);
  aFit.SetDegrees(1, 1);
  aFit.Perform(aLine);
  EXPECT_FALSE(aFit.IsAllApproximated());
  EXPECT_FALSE(aFit.IsToleranceReached());
  EXPECT_EQ(aFit.Value().NbCurves(), 0);
}

TEST(AppDef_BSplineCompute, RefinementKeepsCurvatureAndTerminatesOnRankDeficiency)
{
  AppDef_MultiLine      aLine = makeLine(1, 1, true);
  AppDef_BSplineCompute aFit(parameters().Array1(), 3, 3, 1.e-8, 1.e-8, 0, true, true);
  aFit.SetConstraints(AppParCurves_CurvaturePoint, AppParCurves_CurvaturePoint);
  aFit.Perform(aLine);
  ASSERT_TRUE(aFit.IsAllApproximated());
  ASSERT_TRUE(aFit.IsToleranceReached());
  checkEndpoint(aFit.Value(), 0.0, 1.0, true);
  checkEndpoint(aFit.Value(), 1.0, 1.0, true);
  MathUtils_Vector aParams(1, 21, 0.5);
  aParams(1)  = 0.0;
  aParams(21) = 1.0;
  aFit.SetParameters(aParams.Array1());
  aFit.Perform(aLine);
  EXPECT_FALSE(aFit.IsToleranceReached());
  if (aFit.IsAllApproximated())
  {
    checkEndpoint(aFit.Value(), 0.0, 1.0, true);
    checkEndpoint(aFit.Value(), 1.0, 1.0, true);
  }
}

TEST(AppDef_BSplineCompute, ParametersAndKnotConfigurationCanBeReplaced)
{
  MathUtils_Vector aParams(-3, 17);
  for (int anIndex = -3; anIndex <= 17; ++anIndex)
  {
    aParams(anIndex) = (anIndex + 3) / 20.0;
  }
  const double                     aKnotValues[] = {0.0, 0.2, 0.7, 1.0};
  const int                        aMultValues[] = {4, 1, 1, 4};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 4);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 4);
  AppDef_BSplineCompute            aFit(aParams.Array1(), 3, 3, 1.e-8, 1.e-8, 0, false, true);
  aFit.SetConstraints(AppParCurves_CurvaturePoint, AppParCurves_CurvaturePoint);
  aFit.SetKnotsAndMultiplicities(aKnots, aMults);
  aFit.Perform(makeLine(1, 1, true));
  ASSERT_TRUE(aFit.IsToleranceReached());
  checkEndpoint(aFit.Value(), 0.0, 1.0, true);
  checkEndpoint(aFit.Value(), 1.0, 1.0, true);
  aFit.SetDegrees(5, 5);
  const double aNewKnots[] = {0.0, 1.0};
  aFit.SetKnots(NCollection_Array1<double>(aNewKnots[0], 1, 2));
  aFit.Perform(makeLine(1, 1, true));
  ASSERT_TRUE(aFit.IsToleranceReached());
  checkEndpoint(aFit.Value(), 0.0, 1.0, true);
  checkEndpoint(aFit.Value(), 1.0, 1.0, true);
}

TEST(AppDef_LeastSquare, CurvatureDoesNotReverseSuppliedDerivatives)
{
  AppDef_MultiLine            aLine  = makeLine(1, 0, true);
  AppDef_MultiPointConstraint aFirst = aLine.Value(1);
  aFirst.SetTang(1, gp_Vec(-1.0, 0.0, 0.0));
  aLine.SetValue(1, aFirst);
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(aLine,
                                                  1,
                                                  21,
                                                  AppParCurves_CurvaturePoint,
                                                  AppParCurves_CurvaturePoint,
                                                  6);
  aFit.Perform(parameters());
  ASSERT_TRUE(aFit.IsDone());
  gp_Pnt aPoint;
  gp_Vec aD1, aD2;
  aFit.BezierValue().D2(1, 0.0, aPoint, aD1, aD2);
  EXPECT_NEAR((aD1 - gp_Vec(-1.0, 0.0, 0.0)).Magnitude(), 0.0, 1.e-12);
  EXPECT_NEAR((aD2 - gp_Vec(0.0, 2.0, 0.0)).Magnitude(), 0.0, 1.e-12);
}

TEST(AppDef_LeastSquare, ZeroTangentIsAStationaryEndpoint)
{
  AppDef_MultiLine aLine(21);
  for (int anIndex = 1; anIndex <= 21; ++anIndex)
  {
    const double                aU = (anIndex - 1) / 20.0;
    AppDef_MultiPointConstraint aPoint(1, 0);
    aPoint.SetPoint(1, gp_Pnt(aU * aU, 0.0, 0.0));
    aPoint.SetTang(1, gp_Vec(2.0 * aU, 0.0, 0.0));
    aLine.SetValue(anIndex, aPoint);
  }
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(aLine,
                                                  1,
                                                  21,
                                                  AppParCurves_TangencyPoint,
                                                  AppParCurves_TangencyPoint,
                                                  4);
  aFit.Perform(parameters());
  ASSERT_TRUE(aFit.IsDone());
  gp_Pnt aPoint;
  gp_Vec aD1;
  aFit.BezierValue().D1(1, 0.0, aPoint, aD1);
  EXPECT_NEAR(aD1.Magnitude(), 0.0, 1.e-12);
  aFit.BezierValue().D1(1, 1.0, aPoint, aD1);
  EXPECT_NEAR((aD1 - gp_Vec(2.0, 0.0, 0.0)).Magnitude(), 0.0, 1.e-12);
}

TEST(AppDef_LeastSquare, TangentDirectionsAreIndependentOfTheirMagnitude)
{
  AppDef_MultiLine            aLine  = makeLine(1, 1, false);
  AppDef_MultiPointConstraint aFirst = aLine.Value(1);
  aFirst.SetTang(1, gp_Vec(1.e-200, 0.0, 0.0));
  aFirst.SetTang2d(2, gp_Vec2d(1.e-200, 0.0));
  aLine.SetValue(1, aFirst);
  AppDef_MultiPointConstraint aLast = aLine.Value(21);
  aLast.SetTang(1, gp_Vec(1.e200, 2.e200, 3.e200));
  aLast.SetTang2d(2, gp_Vec2d(1.e200, 2.e200));
  aLine.SetValue(21, aLast);
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(aLine,
                                                  1,
                                                  21,
                                                  AppParCurves_TangencyPoint,
                                                  AppParCurves_TangencyPoint,
                                                  4);
  aFit.Perform(parameters());
  ASSERT_TRUE(aFit.IsDone());
  checkEndpoint(aFit.BezierValue(), 0.0, 1.0, true);
  checkEndpoint(aFit.BezierValue(), 1.0, 1.0, true);
}

TEST(AppDef_BSplineCompute, FailedInterpolationPreservesFitDuringRefinement)
{
  AppDef_MultiLine aLine(6);
  MathUtils_Vector aParams(1, 6);
  const double     aValues[] = {0.0, 0.2, 0.2, 0.6, 0.8, 1.0};
  for (int i = 1; i <= 6; ++i)
  {
    AppDef_MultiPointConstraint aPoint(1, 0);
    aPoint.SetPoint(1, gp_Pnt(aValues[i - 1], i % 2, 0.0));
    aLine.SetValue(i, aPoint);
    aParams(i) = aValues[i - 1];
  }
  // Conflicting points at same parameter.
  AppDef_BSplineCompute aReference(aParams.Array1(), 2, 2, 1.e-12, 1.e-12, 0, false, true);
  aReference.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
  aReference.Perform(aLine);
  ASSERT_TRUE(aReference.IsAllApproximated());
  double aReference3d, aReference2d;
  aReference.Error(aReference3d, aReference2d);
  for (const bool toRefine : {false, true})
  {
    AppDef_BSplineCompute aFit(aParams.Array1(), 2, 8, 1.e-12, 1.e-12, 0, toRefine, true);
    aFit.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
    aFit.Perform(aLine);
    ASSERT_TRUE(aFit.IsAllApproximated());
    EXPECT_FALSE(aFit.IsToleranceReached());
    double anError3d, anError2d;
    aFit.Error(anError3d, anError2d);
    EXPECT_LE(anError3d, aReference3d);
    EXPECT_EQ(aFit.Parameters().Length(), 6);
    for (int i = 1; i <= 6; ++i)
    {
      EXPECT_DOUBLE_EQ(aFit.Parameters()(i), aParams(i));
    }
  }

  aParams(3) = 0.4;
  AppDef_BSplineCompute aFit(aParams.Array1(), 8, 8, 1.e-12, 1.e-12, 0, false, true);
  aFit.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
  aFit.Perform(aLine);
  ASSERT_TRUE(aFit.IsAllApproximated());
  EXPECT_TRUE(aFit.IsToleranceReached());
  for (int i = 1; i <= 6; ++i)
  {
    gp_Pnt aPoint;
    gp_Vec aD1, aD2;
    aFit.Value().D2(1, aParams(i), aPoint, aD1, aD2);
    EXPECT_NEAR(aPoint.Distance(aLine.Value(i).Point(1)), 0.0, 1.e-12);
  }
}

TEST(AppDef_BSplineCompute, FullyConstrainedStationaryEndpoints)
{
  AppDef_MultiLine aLine(2);
  MathUtils_Vector aParams(1, 2);
  for (int i = 1; i <= 2; ++i)
  {
    AppDef_MultiPointConstraint aPoint(1, 0);
    aPoint.SetPoint(1, gp_Pnt(i - 1, 0.0, 0.0));
    aPoint.SetTang(1, gp_Vec(0.0, 0.0, 0.0));
    aLine.SetValue(i, aPoint);
    aParams(i) = i - 1;
  }
  for (const bool useSquares : {false, true})
  {
    AppDef_BSplineCompute aFit(aParams.Array1(), 3, 3, 1.e-12, 1.e-12, 0, false, useSquares);
    aFit.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
    aFit.Perform(aLine);
    ASSERT_TRUE(aFit.IsAllApproximated());
    ASSERT_TRUE(aFit.IsToleranceReached());
    for (const double aU : {0.0, 1.0})
    {
      gp_Pnt aPoint;
      gp_Vec aD1, aD2;
      aFit.Value().D2(1, aU, aPoint, aD1, aD2);
      EXPECT_NEAR(aPoint.Distance(gp_Pnt(aU, 0.0, 0.0)), 0.0, 1.e-12);
      EXPECT_NEAR(aD1.Magnitude(), 0.0, 1.e-12);
    }
  }
  AppDef_MultiPointConstraint aFirst = aLine.Value(1);
  aFirst.SetTang(1, gp_Vec(1.0, 0.0, 0.0));
  aLine.SetValue(1, aFirst);
  for (const bool useSquares : {false, true})
  {
    AppDef_BSplineCompute aFit(aParams.Array1(), 3, 3, 1.e-12, 1.e-12, 0, false, useSquares);
    aFit.SetConstraints(AppParCurves_TangencyPoint, AppParCurves_TangencyPoint);
    aFit.Perform(aLine);
    EXPECT_FALSE(aFit.IsAllApproximated());
  }
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, EndpointCurvature_MyGradientOfCompute)
{
  checkEndpointConstraints<AppDef_ParLeastSquareOfMyGradientOfCompute>();
}
