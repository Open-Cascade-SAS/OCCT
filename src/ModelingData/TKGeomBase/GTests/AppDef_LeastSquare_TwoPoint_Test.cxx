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

#include <AppDef_ParLeastSquareOfMyGradientOfCompute.hxx>
#include <AppDef_ParLeastSquareOfTheGradient.hxx>
#include <AppDef_TheLeastSquares.hxx>
#include <AppDef_ParLeastSquareOfMyGradientbisOfBSplineCompute.hxx>
#include <AppDef_BSpParLeastSquareOfMyBSplGradientOfBSplineCompute.hxx>
#include <AppDef_MultiLine.hxx>
#include <AppDef_MyGradientOfCompute.hxx>
#include <AppDef_ParFunctionOfMyGradientOfCompute.hxx>
#include <AppDef_ParFunctionOfMyGradientbisOfBSplineCompute.hxx>
#include <AppDef_ParFunctionOfTheGradient.hxx>
#include <AppDef_TheFunction.hxx>
#include <AppDef_BSpParFunctionOfMyBSplGradientOfBSplineCompute.hxx>
#include <math_BFGS.hxx>
#include <AppDef_MyBSplGradientOfBSplineCompute.hxx>
#include <NCollection_HArray1.hxx>
#include <NCollection_Array1.hxx>
#include <Standard_Handle.hxx>
#include <AppParCurves_ConstraintCouple.hxx>
#include <AppDef_Compute.hxx>
#include <AppDef_BSplineCompute.hxx>
#include <AppDef_MultiPointConstraint.hxx>
#include <AppParCurves_MultiCurve.hxx>
#include <AppParCurves_MultiBSpCurve.hxx>
#include <AppParCurves_Constraint.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>
#include <math_Vector.hxx>

#include <gtest/gtest.h>
#include <cmath>
#include <array>
#include <utility>

namespace
{
//==================================================================================================

AppDef_MultiLine makeEndpointLine(const int theNb3d, const int theNb2d)
{
  AppDef_MultiLine aLine(2);
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(theNb3d, theNb2d);
    for (int aChannel = 1; aChannel <= theNb3d; ++aChannel)
    {
      aPoint.SetPoint(
        aChannel,
        gp_Pnt(10 * aChannel + anIndex, -20 * aChannel + 2 * anIndex, 30 * aChannel - 3 * anIndex));
    }
    for (int aChannel = 1; aChannel <= theNb2d; ++aChannel)
    {
      aPoint.SetPoint2d(theNb3d + aChannel,
                        gp_Pnt2d(-40 * aChannel + 4 * anIndex, 50 * aChannel - 5 * anIndex));
    }
    aLine.SetValue(anIndex, aPoint);
  }
  return aLine;
}

//==================================================================================================

void checkLine(const AppParCurves_MultiCurve& theCurve,
               const AppDef_MultiLine&        theLine,
               const int                      theNb3d,
               const int                      theNb2d)
{
  const AppDef_MultiPointConstraint aFirstPoint = theLine.Value(1);
  const AppDef_MultiPointConstraint aLastPoint  = theLine.Value(2);
  for (const double aU : std::array<double, 5>{0., .25, .5, .75, 1.})
  {
    for (int aChannel = 1; aChannel <= theNb3d; ++aChannel)
    {
      const gp_Pnt& aFirst = aFirstPoint.Point(aChannel);
      const gp_Pnt& aLast  = aLastPoint.Point(aChannel);
      gp_Pnt        aPoint;
      theCurve.Value(aChannel, aU, aPoint);
      EXPECT_NEAR(aPoint.Distance(aFirst.Translated(gp_Vec(aFirst, aLast) * aU)), 0., 1.e-11);
    }
    for (int aChannel = theNb3d + 1; aChannel <= theNb3d + theNb2d; ++aChannel)
    {
      const gp_Pnt2d& aFirst = aFirstPoint.Point2d(aChannel);
      const gp_Pnt2d& aLast  = aLastPoint.Point2d(aChannel);
      gp_Pnt2d        aPoint;
      theCurve.Value(aChannel, aU, aPoint);
      EXPECT_NEAR(aPoint.Distance(aFirst.Translated(gp_Vec2d(aFirst, aLast) * aU)), 0., 1.e-11);
    }
  }
}

//==================================================================================================

template <typename Fit>
void checkFullyDeterminedEndpoints()
{
  for (const auto& [aNb3d, aNb2d] : std::array<std::pair<int, int>, 3>{{{1, 1}, {2, 2}, {0, 2}}})
  {
    SCOPED_TRACE(testing::Message() << aNb3d << "," << aNb2d);
    const AppDef_MultiLine aLine = makeEndpointLine(aNb3d, aNb2d);
    math_Vector            aParameters(1, 2);
    aParameters(1) = 0.;
    aParameters(2) = 1.;
    Fit aFit(aLine, 1, 2, AppParCurves_PassPoint, AppParCurves_PassPoint, aParameters, 2);
    ASSERT_TRUE(aFit.IsDone());
    const AppParCurves_MultiCurve aCurve = aFit.BezierValue();
    checkLine(aCurve, aLine, aNb3d, aNb2d);
    double aF, aError3d, aError2d;
    aFit.Error(aF, aError3d, aError2d);
    EXPECT_EQ(aError3d, 0.);
    EXPECT_EQ(aError2d, 0.);
  }
}

//==================================================================================================

template <typename Fit>
void checkUnderdeterminedEndpoints()
{
  const AppDef_MultiLine aLine = makeEndpointLine(2, 2);
  math_Vector            aParameters(1, 2);
  aParameters(1) = 0.;
  aParameters(2) = 1.;
  for (const int aNbPoles : std::array<int, 3>{3, 4, 6})
  {
    Fit aFit(aLine, 1, 2, AppParCurves_PassPoint, AppParCurves_PassPoint, aParameters, aNbPoles);
    EXPECT_FALSE(aFit.IsDone());
  }
}
} // namespace

//==================================================================================================

TEST(AppDef_LeastSquareTest, FullyConstrainedLinearMixedChannels)
{
  checkFullyDeterminedEndpoints<AppDef_ParLeastSquareOfMyGradientOfCompute>();
  checkFullyDeterminedEndpoints<AppDef_ParLeastSquareOfTheGradient>();
  checkFullyDeterminedEndpoints<AppDef_TheLeastSquares>();
  checkFullyDeterminedEndpoints<AppDef_ParLeastSquareOfMyGradientbisOfBSplineCompute>();
  checkFullyDeterminedEndpoints<AppDef_BSpParLeastSquareOfMyBSplGradientOfBSplineCompute>();
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, EndpointsDoNotDetermineInteriorPoles)
{
  checkUnderdeterminedEndpoints<AppDef_ParLeastSquareOfMyGradientOfCompute>();
  checkUnderdeterminedEndpoints<AppDef_ParLeastSquareOfTheGradient>();
  checkUnderdeterminedEndpoints<AppDef_TheLeastSquares>();
  checkUnderdeterminedEndpoints<AppDef_ParLeastSquareOfMyGradientbisOfBSplineCompute>();
  checkUnderdeterminedEndpoints<AppDef_BSpParLeastSquareOfMyBSplGradientOfBSplineCompute>();
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, RepeatedParametersRejectSingularInteriorPole)
{
  AppDef_MultiLine aLine(4);
  math_Vector      aParameters(1, 4);
  for (int anIndex = 1; anIndex <= 4; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(anIndex, 2 * anIndex, 3 * anIndex));
    aPoint.SetPoint2d(2, gp_Pnt2d(4 * anIndex, 5 * anIndex));
    aLine.SetValue(anIndex, aPoint);
    aParameters(anIndex) = anIndex == 4 ? 1. : 0.;
  }
  AppDef_ParLeastSquareOfMyGradientOfCompute
    aFit(aLine, 1, 4, AppParCurves_PassPoint, AppParCurves_PassPoint, aParameters, 3);
  EXPECT_FALSE(aFit.IsDone());
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, ExplicitTangentScalesDetermineCubic)
{
  const AppDef_MultiLine aLine = makeEndpointLine(2, 2);
  math_Vector            aParameters(1, 2);
  aParameters(1) = 0.;
  aParameters(2) = 1.;
  math_Vector aTangent(1, 10);
  for (int aChannel = 0; aChannel < 2; ++aChannel)
  {
    aTangent(3 * aChannel + 1) = 1.;
    aTangent(3 * aChannel + 2) = 2.;
    aTangent(3 * aChannel + 3) = -3.;
  }
  for (int aChannel = 0; aChannel < 2; ++aChannel)
  {
    aTangent(7 + 2 * aChannel) = 4.;
    aTangent(8 + 2 * aChannel) = -5.;
  }
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(aLine,
                                                  1,
                                                  2,
                                                  AppParCurves_PassPoint,
                                                  AppParCurves_PassPoint,
                                                  4);
  aFit.Perform(aParameters, aTangent, aTangent, 1. / 3, 1. / 3);
  ASSERT_TRUE(aFit.IsDone());
  const AppParCurves_MultiCurve aCurve = aFit.BezierValue();
  checkLine(aCurve, aLine, 2, 2);
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, ExplicitCurvatureScalesDetermineQuintic)
{
  const AppDef_MultiLine aLine = makeEndpointLine(2, 2);
  math_Vector            aParameters(1, 2);
  aParameters(1) = 0.;
  aParameters(2) = 1.;
  math_Vector aTangent(1, 10), aCurvature(1, 10, 0.);
  for (int aChannel = 0; aChannel < 2; ++aChannel)
  {
    aTangent(3 * aChannel + 1) = 1.;
    aTangent(3 * aChannel + 2) = 2.;
    aTangent(3 * aChannel + 3) = -3.;
  }
  for (int aChannel = 0; aChannel < 2; ++aChannel)
  {
    aTangent(7 + 2 * aChannel) = 4.;
    aTangent(8 + 2 * aChannel) = -5.;
  }
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(aLine,
                                                  1,
                                                  2,
                                                  AppParCurves_PassPoint,
                                                  AppParCurves_PassPoint,
                                                  6);
  aFit.Perform(aParameters, aTangent, aTangent, aCurvature, aCurvature, 1. / 5, 1. / 5);
  ASSERT_TRUE(aFit.IsDone());
  const AppParCurves_MultiCurve aCurve = aFit.BezierValue();
  checkLine(aCurve, aLine, 2, 2);
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, TwoPointComputePreservesMixedCoordinatesWithoutTangents)
{
  const AppDef_MultiLine aLine = makeEndpointLine(2, 2);
  AppDef_Compute         aFit(4, 8, 1.e-10, 1.e-10, 0, true);
  aFit.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
  aFit.Perform(aLine);
  ASSERT_TRUE(aFit.IsAllApproximated());
  ASSERT_TRUE(aFit.IsToleranceReached());
  ASSERT_EQ(aFit.NbMultiCurves(), 1);
  checkLine(aFit.Value(1), aLine, 2, 2);
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, SingularSquaresComputeDoesNotConsumeFailedResult)
{
  AppDef_MultiLine aLine(4);
  math_Vector      aParameters(1, 4);
  for (int anIndex = 1; anIndex <= 4; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(anIndex, 2 * anIndex, 3 * anIndex));
    aPoint.SetPoint2d(2, gp_Pnt2d(4 * anIndex, 5 * anIndex));
    aLine.SetValue(anIndex, aPoint);
    aParameters(anIndex) = anIndex == 4 ? 1. : 0.;
  }
  AppDef_Compute aFit(aParameters, 3, 3, 1.e-10, 1.e-10, 0, false, true);
  aFit.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
  EXPECT_NO_THROW(aFit.Perform(aLine));
  EXPECT_FALSE(aFit.IsToleranceReached());
  EXPECT_EQ(aFit.NbMultiCurves(), 0);
}

namespace
{
//==================================================================================================

template <typename Fit>
void checkFixedScalesNeedInteriorData(const bool theWithCurvature)
{
  const AppDef_MultiLine aLine = makeEndpointLine(2, 2);
  math_Vector            aParameters(1, 2);
  aParameters(1) = 0.;
  aParameters(2) = 1.;
  math_Vector aTangent(1, 10), aCurvature(1, 10, 0.);
  for (int aChannel = 0; aChannel < 2; ++aChannel)
  {
    aTangent(3 * aChannel + 1) = 1.;
    aTangent(3 * aChannel + 2) = 2.;
    aTangent(3 * aChannel + 3) = -3.;
    aTangent(7 + 2 * aChannel) = 4.;
    aTangent(8 + 2 * aChannel) = -5.;
  }
  for (const int aFreePoles : std::array<int, 2>{1, 2})
  {
    const int aNbPoles = (theWithCurvature ? 6 : 4) + aFreePoles;
    Fit       aFit(aLine, 1, 2, AppParCurves_PassPoint, AppParCurves_PassPoint, aNbPoles);
    if (theWithCurvature)
    {
      aFit.Perform(aParameters,
                   aTangent,
                   aTangent,
                   aCurvature,
                   aCurvature,
                   1. / (aNbPoles - 1),
                   1. / (aNbPoles - 1));
    }
    else
    {
      aFit.Perform(aParameters, aTangent, aTangent, 1. / (aNbPoles - 1), 1. / (aNbPoles - 1));
    }
    EXPECT_FALSE(aFit.IsDone()) << aNbPoles;
  }
}
} // namespace

//==================================================================================================

TEST(AppDef_LeastSquareTest, ExplicitTangentScalesDoNotDetermineFreeInteriorPoles)
{
  checkFixedScalesNeedInteriorData<AppDef_ParLeastSquareOfMyGradientOfCompute>(false);
  checkFixedScalesNeedInteriorData<AppDef_ParLeastSquareOfTheGradient>(false);
  checkFixedScalesNeedInteriorData<AppDef_TheLeastSquares>(false);
  checkFixedScalesNeedInteriorData<AppDef_ParLeastSquareOfMyGradientbisOfBSplineCompute>(false);
  checkFixedScalesNeedInteriorData<AppDef_BSpParLeastSquareOfMyBSplGradientOfBSplineCompute>(false);
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, ExplicitCurvatureScalesDoNotDetermineFreeInteriorPoles)
{
  checkFixedScalesNeedInteriorData<AppDef_ParLeastSquareOfMyGradientOfCompute>(true);
  checkFixedScalesNeedInteriorData<AppDef_ParLeastSquareOfTheGradient>(true);
  checkFixedScalesNeedInteriorData<AppDef_TheLeastSquares>(true);
  checkFixedScalesNeedInteriorData<AppDef_ParLeastSquareOfMyGradientbisOfBSplineCompute>(true);
  checkFixedScalesNeedInteriorData<AppDef_BSpParLeastSquareOfMyBSplGradientOfBSplineCompute>(true);
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, ExplicitTangentScalesRejectRankDeficientInteriorData)
{
  AppDef_MultiLine aLine(4);
  math_Vector      aParameters(1, 4);
  for (int anIndex = 1; anIndex <= 4; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(anIndex, 2 * anIndex, 3 * anIndex));
    aPoint.SetPoint2d(2, gp_Pnt2d(4 * anIndex, 5 * anIndex));
    aLine.SetValue(anIndex, aPoint);
    aParameters(anIndex) = anIndex == 4 ? 1. : 0.;
  }
  math_Vector aTangent(1, 5);
  aTangent(1) = 1.;
  aTangent(2) = 2.;
  aTangent(3) = 3.;
  aTangent(4) = 4.;
  aTangent(5) = 5.;
  AppDef_ParLeastSquareOfMyGradientOfCompute aFit(aLine,
                                                  1,
                                                  4,
                                                  AppParCurves_PassPoint,
                                                  AppParCurves_PassPoint,
                                                  5);
  aFit.Perform(aParameters, aTangent, aTangent, .25, .25);
  EXPECT_FALSE(aFit.IsDone());
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, UnknownTangentScalesWithoutInteriorDataFail)
{
  AppDef_MultiLine aLine(2);
  math_Vector      aParameters(1, 2);
  aParameters(1) = 0.;
  aParameters(2) = 1.;
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(anIndex, 2 * anIndex, 3 * anIndex));
    aPoint.SetPoint2d(2, gp_Pnt2d(4 * anIndex, 5 * anIndex));
    aPoint.SetTang(1, gp_Vec(1., 2., 3.));
    aPoint.SetTang2d(2, gp_Vec2d(4., 5.));
    aLine.SetValue(anIndex, aPoint);
  }
  AppDef_ParLeastSquareOfMyGradientOfCompute
    aFit(aLine, 1, 2, AppParCurves_TangencyPoint, AppParCurves_TangencyPoint, aParameters, 5);
  EXPECT_FALSE(aFit.IsDone());
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplineGradientReportsUnderdeterminedTangentFit)
{
  AppDef_MultiLine aLine(2);
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(anIndex, 2 * anIndex, 3 * anIndex));
    aPoint.SetPoint2d(2, gp_Pnt2d(4 * anIndex, 5 * anIndex));
    aPoint.SetTang(1, gp_Vec(1., 2., 3.));
    aPoint.SetTang2d(2, gp_Vec2d(4., 5.));
    aLine.SetValue(anIndex, aPoint);
  }
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    new NCollection_HArray1<AppParCurves_ConstraintCouple>(1, 2);
  aConstraints->SetValue(1, AppParCurves_ConstraintCouple(1, AppParCurves_TangencyPoint));
  aConstraints->SetValue(2, AppParCurves_ConstraintCouple(2, AppParCurves_TangencyPoint));
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.;
  aKnots(2) = 1.;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(5);
  math_Vector aParameters(1, 2);
  aParameters(1) = 0.;
  aParameters(2) = 1.;
  EXPECT_NO_THROW({
    const AppDef_MyBSplGradientOfBSplineCompute
      aFit(aLine, 1, 2, aConstraints, aParameters, aKnots, aMults, 4, 1.e-10, 1.e-10, 0, .25, .25);
    EXPECT_FALSE(aFit.IsDone());
  });
  EXPECT_NO_THROW({
    const AppDef_MyBSplGradientOfBSplineCompute
      aFit(aLine, 1, 2, aConstraints, aParameters, aKnots, aMults, 4, 1.e-10, 1.e-10, 0);
    EXPECT_FALSE(aFit.IsDone());
  });
}

namespace
{
class RepeatedBSplineGradient : public AppDef_MyBSplGradientOfBSplineCompute
{
public:
  using AppDef_MyBSplGradientOfBSplineCompute::AppDef_MyBSplGradientOfBSplineCompute;
  using AppDef_MyBSplGradientOfBSplineCompute::Perform;
};
} // namespace

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplineGradientReuseClearsFailedResultAndKeepsConfiguredScales)
{
  for (const bool aWithConfiguredScales : std::array<bool, 2>{false, true})
  {
    SCOPED_TRACE(aWithConfiguredScales);
    AppDef_MultiLine aGoodLine(5), aBadLine(2);
    math_Vector      aGoodParameters(1, 5), aBadParameters(1, 2);
    aBadParameters(1) = 0.;
    aBadParameters(2) = 1.;
    for (int anIndex = 1; anIndex <= 5; ++anIndex)
    {
      const double                aU = (anIndex - 1) / 4.;
      AppDef_MultiPointConstraint aPoint(1, 1);
      aPoint.SetPoint(1, gp_Pnt(10 + aU, 20 + aU * aU, 30 + aU * aU * aU));
      aPoint.SetPoint2d(2, gp_Pnt2d(40 + aU, 50 + aU * aU));
      aPoint.SetTang(1, gp_Vec(1., 2 * aU, 3 * aU * aU));
      aPoint.SetTang2d(2, gp_Vec2d(1., 2 * aU));
      aGoodLine.SetValue(anIndex, aPoint);
      aGoodParameters(anIndex) = aU;
    }
    aBadLine.SetValue(1, aGoodLine.Value(1));
    aBadLine.SetValue(2, aGoodLine.Value(5));
    const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
      new NCollection_HArray1<AppParCurves_ConstraintCouple>(1, 2);
    aConstraints->SetValue(1, AppParCurves_ConstraintCouple(1, AppParCurves_TangencyPoint));
    aConstraints->SetValue(2, AppParCurves_ConstraintCouple(5, AppParCurves_TangencyPoint));
    NCollection_Array1<double> aKnots(1, 2);
    aKnots(1) = 0.;
    aKnots(2) = 1.;
    NCollection_Array1<int> aMults(1, 2);
    aMults.Init(5);
    RepeatedBSplineGradient aFit = aWithConfiguredScales ? RepeatedBSplineGradient(aGoodLine,
                                                                                   1,
                                                                                   5,
                                                                                   aConstraints,
                                                                                   aGoodParameters,
                                                                                   aKnots,
                                                                                   aMults,
                                                                                   4,
                                                                                   1.e-10,
                                                                                   1.e-10,
                                                                                   0,
                                                                                   .25,
                                                                                   .25)
                                                         : RepeatedBSplineGradient(aGoodLine,
                                                                                   1,
                                                                                   5,
                                                                                   aConstraints,
                                                                                   aGoodParameters,
                                                                                   aKnots,
                                                                                   aMults,
                                                                                   4,
                                                                                   1.e-10,
                                                                                   1.e-10,
                                                                                   0);
    ASSERT_TRUE(aFit.IsDone());
    ASSERT_EQ(aFit.Value().NbCurves(), 2);
    aConstraints->SetValue(2, AppParCurves_ConstraintCouple(2, AppParCurves_TangencyPoint));
    EXPECT_NO_THROW(aFit.Perform(aBadLine,
                                 1,
                                 2,
                                 aConstraints,
                                 aBadParameters,
                                 aKnots,
                                 aMults,
                                 4,
                                 1.e-10,
                                 1.e-10,
                                 0));
    EXPECT_FALSE(aFit.IsDone());
    EXPECT_EQ(aFit.Value().NbCurves(), 0);
    EXPECT_EQ(aFit.MaxError3d(), 0.);
    EXPECT_EQ(aFit.MaxError2d(), 0.);
    EXPECT_EQ(aFit.AverageError(), 0.);
    EXPECT_EQ(aFit.Error(1), 0.);
    aConstraints->SetValue(2, AppParCurves_ConstraintCouple(5, AppParCurves_TangencyPoint));
    EXPECT_NO_THROW(aFit.Perform(aGoodLine,
                                 1,
                                 5,
                                 aConstraints,
                                 aGoodParameters,
                                 aKnots,
                                 aMults,
                                 4,
                                 1.e-10,
                                 1.e-10,
                                 0));
    ASSERT_TRUE(aFit.IsDone());
    ASSERT_EQ(aFit.Value().NbCurves(), 2);
    const AppParCurves_MultiBSpCurve aCurve = aFit.Value();
    gp_Pnt                           aPoint;
    aCurve.Value(1, .5, aPoint);
    EXPECT_NEAR(aPoint.Distance(gp_Pnt(10.5, 20.25, 30.125)), 0., 1.e-10);
  }
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplineGradientReuseResizesErrorsForSuccessfulRanges)
{
  AppDef_MultiLine aLine(9), aWarmupLine(9);
  math_Vector      aParameters(1, 9);
  for (int anIndex = 1; anIndex <= 9; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(anIndex, 2.0 * anIndex, -anIndex));
    aPoint.SetPoint2d(2, gp_Pnt2d(anIndex, -3.0 * anIndex));
    aLine.SetValue(anIndex, aPoint);
    AppDef_MultiPointConstraint aWarmupPoint(1, 1);
    aWarmupPoint.SetPoint(1, gp_Pnt(anIndex, double(anIndex * anIndex), -anIndex));
    aWarmupPoint.SetPoint2d(2, gp_Pnt2d(anIndex, -3.0 * anIndex));
    aWarmupLine.SetValue(anIndex, aWarmupPoint);
    aParameters(anIndex) = double(anIndex - 1) / 8.0;
  }
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    new NCollection_HArray1<AppParCurves_ConstraintCouple>(1, 2);
  aConstraints->SetValue(1, AppParCurves_ConstraintCouple(1, AppParCurves_PassPoint));
  aConstraints->SetValue(2, AppParCurves_ConstraintCouple(9, AppParCurves_PassPoint));
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(2);
  constexpr double aTolerance = 1.e-10;
  RepeatedBSplineGradient
    aFit(aWarmupLine, 1, 9, aConstraints, aParameters, aKnots, aMults, 1, 100.0, 100.0, 0);
  ASSERT_TRUE(aFit.IsDone());
  ASSERT_GT(aFit.Error(8), 1.0);
  const std::array<std::pair<int, int>, 5> aRanges = {{{1, 2}, {1, 7}, {3, 9}, {4, 5}, {1, 2}}};
  for (const auto& [aFirst, aLast] : aRanges)
  {
    SCOPED_TRACE(testing::Message() << aFirst << ',' << aLast);
    math_Vector aRangeParameters(aFirst, aLast);
    for (int anIndex = aFirst; anIndex <= aLast; ++anIndex)
    {
      aRangeParameters(anIndex) = double(anIndex - aFirst) / double(aLast - aFirst);
    }
    aConstraints->SetValue(1, AppParCurves_ConstraintCouple(aFirst, AppParCurves_PassPoint));
    aConstraints->SetValue(2, AppParCurves_ConstraintCouple(aLast, AppParCurves_PassPoint));
    ASSERT_NO_THROW(aFit.Perform(aLine,
                                 aFirst,
                                 aLast,
                                 aConstraints,
                                 aRangeParameters,
                                 aKnots,
                                 aMults,
                                 1,
                                 aTolerance,
                                 aTolerance,
                                 0));
    ASSERT_TRUE(aFit.IsDone());
    EXPECT_LE(aFit.MaxError3d(), aTolerance);
    EXPECT_LE(aFit.MaxError2d(), aTolerance);
    EXPECT_LE(aFit.AverageError(), aTolerance);
    ASSERT_EQ(aFit.Value().NbCurves(), 2);
    for (int anIndex = aFirst; anIndex <= aLast; ++anIndex)
    {
      EXPECT_LE(aFit.Error(anIndex), aTolerance);
      gp_Pnt   aPoint;
      gp_Pnt2d aPoint2d;
      aFit.Value().Value(1, aRangeParameters(anIndex), aPoint);
      aFit.Value().Value(2, aRangeParameters(anIndex), aPoint2d);
      EXPECT_LE(aPoint.Distance(aLine.Value(anIndex).Point(1)), aTolerance);
      EXPECT_LE(aPoint2d.Distance(aLine.Value(anIndex).Point2d(2)), aTolerance);
    }
  }
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplineComputeReuseClearsFailedResult)
{
  AppDef_MultiLine aLine(5);
  math_Vector      aGoodParameters(1, 5), aBadParameters(1, 5);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    const double                aU = (anIndex - 1) / 4.;
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(10 + aU, 20 + aU * aU, 30 + aU * aU * aU));
    aPoint.SetPoint2d(2, gp_Pnt2d(40 + aU, 50 + aU * aU));
    aLine.SetValue(anIndex, aPoint);
    aGoodParameters(anIndex) = aU;
    aBadParameters(anIndex)  = anIndex == 5 ? 1. : 0.;
  }
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.;
  aKnots(2) = 1.;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(5);
  AppDef_BSplineCompute aFit(aGoodParameters, 4, 4, 1.e-10, 1.e-10, 0, false, true);
  aFit.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
  aFit.SetKnotsAndMultiplicities(aKnots, aMults);
  aFit.Perform(aLine);
  ASSERT_TRUE(aFit.IsAllApproximated());
  ASSERT_EQ(aFit.Value().NbCurves(), 2);
  aFit.SetParameters(aBadParameters);
  EXPECT_NO_THROW(aFit.Perform(aLine));
  EXPECT_FALSE(aFit.IsAllApproximated());
  EXPECT_FALSE(aFit.IsToleranceReached());
  EXPECT_EQ(aFit.Value().NbCurves(), 0);
  aFit.SetParameters(aGoodParameters);
  aFit.Perform(aLine);
  ASSERT_TRUE(aFit.IsAllApproximated());
  ASSERT_EQ(aFit.Value().NbCurves(), 2);
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplineInterpolationFailureClearsPriorSuccess)
{
  const AppDef_MultiLine aLine = makeEndpointLine(1, 1);
  math_Vector            aGoodParameters(1, 2), aBadParameters(1, 2, 0.);
  aGoodParameters(1) = 0.;
  aGoodParameters(2) = 1.;
  AppDef_BSplineCompute aFit(aGoodParameters, 1, 1, 1.e-10, 1.e-10, 0, false, true);
  aFit.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
  aFit.Perform(aLine);
  ASSERT_TRUE(aFit.IsAllApproximated());
  ASSERT_EQ(aFit.Value().NbCurves(), 2);
  aFit.SetParameters(aBadParameters);
  EXPECT_NO_THROW(aFit.Interpol(aLine));
  EXPECT_FALSE(aFit.IsAllApproximated());
  EXPECT_FALSE(aFit.IsToleranceReached());
  EXPECT_EQ(aFit.Value().NbCurves(), 0);
  aFit.SetParameters(aGoodParameters);
  EXPECT_NO_THROW(aFit.Interpol(aLine));
  ASSERT_TRUE(aFit.IsAllApproximated());
  EXPECT_TRUE(aFit.IsToleranceReached());
  EXPECT_EQ(aFit.Value().NbCurves(), 2);
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplinePerformStopsFailedTerminalInterpolationAndRecovers)
{
  const AppDef_MultiLine aLine = makeEndpointLine(1, 1);
  math_Vector            aGoodParameters(1, 2), aBadParameters(1, 2, 0.0);
  aGoodParameters(1) = 0.0;
  aGoodParameters(2) = 1.0;
  for (const bool isCutting : {false, true})
  {
    SCOPED_TRACE(isCutting);
    AppDef_BSplineCompute aFit(aGoodParameters, 4, 4, 1.e-10, 1.e-10, 0, isCutting, true);
    aFit.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
    ASSERT_NO_THROW(aFit.Perform(aLine));
    ASSERT_TRUE(aFit.IsAllApproximated());
    ASSERT_EQ(aFit.Value().NbCurves(), 2);
    aFit.SetParameters(aBadParameters);
    EXPECT_NO_THROW(aFit.Perform(aLine));
    EXPECT_FALSE(aFit.IsAllApproximated());
    EXPECT_FALSE(aFit.IsToleranceReached());
    EXPECT_EQ(aFit.Value().NbCurves(), 0);
    aFit.SetParameters(aGoodParameters);
    ASSERT_NO_THROW(aFit.Perform(aLine));
    ASSERT_TRUE(aFit.IsAllApproximated());
    EXPECT_TRUE(aFit.IsToleranceReached());
    ASSERT_EQ(aFit.Value().NbCurves(), 2);
    checkLine(aFit.Value(), aLine, 1, 1);
  }
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplinePerformKeepsOrdinaryKnotRefinement)
{
  constexpr int    aCount     = 17;
  constexpr double aTolerance = 1.e-6;
  AppDef_MultiLine aLine(aCount);
  math_Vector      aParameters(1, aCount);
  for (int anIndex = 1; anIndex <= aCount; ++anIndex)
  {
    const double                aParameter = double(anIndex - 1) / double(aCount - 1);
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(aParameter, std::sin(6.0 * aParameter), aParameter * aParameter));
    aPoint.SetPoint2d(2, gp_Pnt2d(aParameter, std::sin(6.0 * aParameter)));
    aLine.SetValue(anIndex, aPoint);
    aParameters(anIndex) = aParameter;
  }
  AppDef_BSplineCompute aFit(aParameters, 3, 3, aTolerance, aTolerance, 0, true, true);
  aFit.SetConstraints(AppParCurves_PassPoint, AppParCurves_PassPoint);
  ASSERT_NO_THROW(aFit.Perform(aLine));
  ASSERT_TRUE(aFit.IsAllApproximated());
  EXPECT_TRUE(aFit.IsToleranceReached());
  ASSERT_EQ(aFit.Value().NbCurves(), 2);
  EXPECT_GT(aFit.Value().Knots().Size(), size_t{2});
  for (int anIndex = 1; anIndex <= aCount; ++anIndex)
  {
    gp_Pnt   aPoint;
    gp_Pnt2d aPoint2d;
    aFit.Value().Value(1, aParameters(anIndex), aPoint);
    aFit.Value().Value(2, aParameters(anIndex), aPoint2d);
    EXPECT_LE(aPoint.Distance(aLine.Value(anIndex).Point(1)), aTolerance);
    EXPECT_LE(aPoint2d.Distance(aLine.Value(anIndex).Point2d(2)), aTolerance);
  }
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplineGradientProjectionFailureClearsInitialFit)
{
  const std::array<double, 5> aCoordinates = {0., 1., -1., 1., 0.};
  const std::array<double, 5> aValues      = {0., .05, .5, .95, 1.};
  AppDef_MultiLine            aLine(5);
  math_Vector                 aParameters(1, 5);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(aCoordinates[anIndex - 1], 2., 3.));
    aPoint.SetPoint2d(2, gp_Pnt2d(aCoordinates[anIndex - 1], 5.));
    aLine.SetValue(anIndex, aPoint);
    aParameters(anIndex) = aValues[anIndex - 1];
  }
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    new NCollection_HArray1<AppParCurves_ConstraintCouple>(1, 2);
  aConstraints->SetValue(1, AppParCurves_ConstraintCouple(1, AppParCurves_PassPoint));
  aConstraints->SetValue(2, AppParCurves_ConstraintCouple(5, AppParCurves_PassPoint));
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.;
  aKnots(2) = 1.;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(4);
  const AppDef_MyBSplGradientOfBSplineCompute
    aFit(aLine, 1, 5, aConstraints, aParameters, aKnots, aMults, 3, 1.e-10, 1.e-10, 0);
  EXPECT_EQ(aParameters(2), 0.);
  EXPECT_EQ(aParameters(3), .5);
  EXPECT_EQ(aParameters(4), 1.);
  EXPECT_FALSE(aFit.IsDone());
  EXPECT_EQ(aFit.Value().NbCurves(), 0);
  EXPECT_EQ(aFit.MaxError3d(), 0.);
  EXPECT_EQ(aFit.MaxError2d(), 0.);
  EXPECT_EQ(aFit.AverageError(), 0.);
  EXPECT_EQ(aFit.Error(2), 0.);
}

namespace
{
//==================================================================================================

AppDef_MultiLine makeCallbackLine()
{
  AppDef_MultiLine aLine(5);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    const double                aU = (anIndex - 1) / 4.;
    AppDef_MultiPointConstraint aPoint(2, 2);
    for (int aChannel = 1; aChannel <= 2; ++aChannel)
    {
      aPoint.SetPoint(
        aChannel,
        gp_Pnt(10 * aChannel + aU, 20 * aChannel + aU * aU, 30 * aChannel + aU * aU * aU));
      aPoint.SetPoint2d(2 + aChannel, gp_Pnt2d(-40 * aChannel + aU, 50 * aChannel + aU * aU));
    }
    aLine.SetValue(anIndex, aPoint);
  }
  return aLine;
}

//==================================================================================================

template <typename Function>
void checkCallbackFailure(Function&          theFunction,
                          const math_Vector& theGood,
                          const math_Vector& theBad)
{
  constexpr double aSentinel = 12345.;
  math_Vector      aGradient(1, 5, aSentinel);
  double           aValue = aSentinel;
  ASSERT_TRUE(theFunction.Values(theGood, aValue, aGradient));
  EXPECT_TRUE(std::isfinite(aValue));
  EXPECT_LT(aValue, 1.e-10);
  const math_Vector anExpectedGradient = aGradient;
  const double      anExpectedValue    = aValue;
  aGradient.Init(aSentinel);
  EXPECT_FALSE(theFunction.Gradient(theBad, aGradient));
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    EXPECT_EQ(aGradient(anIndex), aSentinel);
  }
  aValue = aSentinel;
  EXPECT_FALSE(theFunction.Values(theBad, aValue, aGradient));
  EXPECT_EQ(aValue, aSentinel);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    EXPECT_EQ(aGradient(anIndex), aSentinel);
  }
  aValue = aSentinel;
  EXPECT_FALSE(theFunction.Value(theBad, aValue));
  EXPECT_EQ(aValue, aSentinel);
  ASSERT_TRUE(theFunction.Gradient(theGood, aGradient));
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    EXPECT_NEAR(aGradient(anIndex), anExpectedGradient(anIndex), 1.e-10);
  }
  ASSERT_TRUE(theFunction.Values(theGood, aValue, aGradient));
  EXPECT_NEAR(aValue, anExpectedValue, 1.e-10);
  math_BFGS aGoodSolver(theFunction.NbVariables(), 1.e-10, 3);
  aGoodSolver.Perform(theFunction, theGood);
  ASSERT_TRUE(aGoodSolver.IsDone());
  math_BFGS aBadSolver(theFunction.NbVariables(), 1.e-10, 3);
  aBadSolver.Perform(theFunction, theBad);
  EXPECT_FALSE(aBadSolver.IsDone());
  ASSERT_TRUE(theFunction.Values(theGood, aValue, aGradient));
  EXPECT_NEAR(aValue, anExpectedValue, 1.e-10);
}

//==================================================================================================

template <typename Function>
void checkBezierCallbackFailure()
{
  const AppDef_MultiLine aLine = makeCallbackLine();
  math_Vector            aGood(1, 5), aBad(1, 5);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    aGood(anIndex) = (anIndex - 1) / 4.;
    aBad(anIndex)  = anIndex == 5 ? 1. : 0.;
  }
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    new NCollection_HArray1<AppParCurves_ConstraintCouple>(1, 2);
  aConstraints->SetValue(1, AppParCurves_ConstraintCouple(1, AppParCurves_PassPoint));
  aConstraints->SetValue(2, AppParCurves_ConstraintCouple(5, AppParCurves_PassPoint));
  Function aFunction(aLine, 1, 5, aConstraints, aGood, 3);
  checkCallbackFailure(aFunction, aGood, aBad);
}
} // namespace

//==================================================================================================

TEST(AppDef_LeastSquareTest, BezierCallbacksKeepOutputsOnRankFailureAndRecover)
{
  checkBezierCallbackFailure<AppDef_ParFunctionOfMyGradientOfCompute>();
  checkBezierCallbackFailure<AppDef_ParFunctionOfMyGradientbisOfBSplineCompute>();
  checkBezierCallbackFailure<AppDef_ParFunctionOfTheGradient>();
  checkBezierCallbackFailure<AppDef_TheFunction>();
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplineCallbacksKeepOutputsOnRankFailureAndRecover)
{
  const AppDef_MultiLine aLine = makeCallbackLine();
  math_Vector            aGood(1, 5), aBad(1, 5);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    aGood(anIndex) = (anIndex - 1) / 4.;
    aBad(anIndex)  = anIndex == 5 ? 1. : 0.;
  }
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    new NCollection_HArray1<AppParCurves_ConstraintCouple>(1, 2);
  aConstraints->SetValue(1, AppParCurves_ConstraintCouple(1, AppParCurves_PassPoint));
  aConstraints->SetValue(2, AppParCurves_ConstraintCouple(5, AppParCurves_PassPoint));
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.;
  aKnots(2) = 1.;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(4);
  AppDef_BSpParFunctionOfMyBSplGradientOfBSplineCompute
    aFunction(aLine, 1, 5, aConstraints, aGood, aKnots, aMults, 4);
  aFunction.SetFirstLambda(0.);
  aFunction.SetLastLambda(0.);
  checkCallbackFailure(aFunction, aGood, aBad);
}

namespace
{
//==================================================================================================

AppDef_MultiLine makeOptimizerTrialLine(math_Vector& theParameters)
{
  const std::array<double, 5> aX          = {0., -.75, 1.75, -1.25, 0.};
  const std::array<double, 5> aY          = {0., 1., -1.25, .25, 0.};
  const std::array<double, 5> aParameters = {0., .05 + 1.e-8, .5, .95 - 1.e-8, 1.};
  AppDef_MultiLine            aLine(5);
  for (int anIndex = 1; anIndex <= 5; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 1);
    aPoint.SetPoint(1, gp_Pnt(aX[anIndex - 1], aY[anIndex - 1], 2.));
    aPoint.SetPoint2d(2, gp_Pnt2d(aX[anIndex - 1], aY[anIndex - 1]));
    aLine.SetValue(anIndex, aPoint);
    theParameters(anIndex) = aParameters[anIndex - 1];
  }
  return aLine;
}

//==================================================================================================

occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> makeOptimizerConstraints()
{
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    new NCollection_HArray1<AppParCurves_ConstraintCouple>(1, 2);
  aConstraints->SetValue(1, AppParCurves_ConstraintCouple(1, AppParCurves_PassPoint));
  aConstraints->SetValue(2, AppParCurves_ConstraintCouple(5, AppParCurves_PassPoint));
  return aConstraints;
}

//==================================================================================================

void checkOptimizerCurve(
  const AppParCurves_MultiCurve&                                         theCurve,
  const AppDef_MultiLine&                                                theLine,
  const math_Vector&                                                     theParameters,
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>>& theConstraints,
  const bool                                                             theBSpline = false)
{
  ASSERT_EQ(theCurve.NbCurves(), 2);
  AppParCurves_MultiCurve aExpected;
  if (theBSpline)
  {
    NCollection_Array1<double> aKnots(1, 2);
    aKnots(1) = 0.;
    aKnots(2) = 1.;
    NCollection_Array1<int> aMults(1, 2);
    aMults.Init(4);
    AppDef_BSpParFunctionOfMyBSplGradientOfBSplineCompute
           aFunction(theLine, 1, 5, theConstraints, theParameters, aKnots, aMults, 4);
    double aValue = 0.;
    ASSERT_TRUE(aFunction.Value(theParameters, aValue));
    aExpected = aFunction.CurveValue();
  }
  else
  {
    AppDef_ParFunctionOfMyGradientOfCompute aFunction(theLine,
                                                      1,
                                                      5,
                                                      theConstraints,
                                                      theParameters,
                                                      3);
    double                                  aValue = 0.;
    ASSERT_TRUE(aFunction.Value(theParameters, aValue));
    aExpected = aFunction.CurveValue();
  }
  ASSERT_EQ(theCurve.NbPoles(), aExpected.NbPoles());
  for (int aPole = 1; aPole <= aExpected.NbPoles(); ++aPole)
  {
    EXPECT_NEAR(theCurve.Value(aPole).Point(1).Distance(aExpected.Value(aPole).Point(1)),
                0.,
                1.e-10);
    EXPECT_NEAR(theCurve.Value(aPole).Point2d(2).Distance(aExpected.Value(aPole).Point2d(2)),
                0.,
                1.e-10);
  }
}
} // namespace

//==================================================================================================

TEST(AppDef_LeastSquareTest, BezierOptimizerConsumesSelectedLocationAfterRejectedTrial)
{
  math_Vector            aParameters(1, 5);
  const AppDef_MultiLine aLine = makeOptimizerTrialLine(aParameters);
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    makeOptimizerConstraints();
  EXPECT_NO_THROW({
    const AppDef_MyGradientOfCompute
      aFit(aLine, 1, 5, aConstraints, aParameters, 3, 1.e-12, 1.e-12, 10);
    checkOptimizerCurve(aFit.Value(), aLine, aParameters, aConstraints);
  });
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, BSplineOptimizerConsumesSelectedLocationAfterRejectedTrial)
{
  math_Vector            aParameters(1, 5);
  const AppDef_MultiLine aLine = makeOptimizerTrialLine(aParameters);
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    makeOptimizerConstraints();
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.;
  aKnots(2) = 1.;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(4);
  EXPECT_NO_THROW({
    const AppDef_MyBSplGradientOfBSplineCompute
      aFit(aLine, 1, 5, aConstraints, aParameters, aKnots, aMults, 3, 1.e-12, 1.e-12, 10);
    checkOptimizerCurve(aFit.Value(), aLine, aParameters, aConstraints, true);
  });
}

//==================================================================================================

TEST(AppDef_LeastSquareTest, OptimizerIterationLimitKeepsCoherentBestFit)
{
  const occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    makeOptimizerConstraints();
  math_Vector            aParameters(1, 5);
  const AppDef_MultiLine aLine = makeOptimizerTrialLine(aParameters);
  const AppDef_MyGradientOfCompute
    aBezier(aLine, 1, 5, aConstraints, aParameters, 3, 1.e-12, 1.e-12, 1);
  EXPECT_FALSE(aBezier.IsDone());
  checkOptimizerCurve(aBezier.Value(), aLine, aParameters, aConstraints);
  const AppDef_MultiLine     aSecondLine = makeOptimizerTrialLine(aParameters);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.;
  aKnots(2) = 1.;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(4);
  const AppDef_MyBSplGradientOfBSplineCompute
    aBSpline(aSecondLine, 1, 5, aConstraints, aParameters, aKnots, aMults, 3, 1.e-12, 1.e-12, 1);
  EXPECT_FALSE(aBSpline.IsDone());
  checkOptimizerCurve(aBSpline.Value(), aSecondLine, aParameters, aConstraints, true);
}
