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

#include <Geom2dInt_TheIntersectorOfTheIntConicCurveOfGInter.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <IntCurve_IConicTool.hxx>
#include <IntImpParGen.hxx>
#include <IntRes2d_Domain.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Lin2d.hxx>
#include <IntRes2d_Transition.hxx>
#include <gp_Vec2d.hxx>
#include <Precision.hxx>

#include <gtest/gtest.h>

TEST(IntImpParGenTest, TransitionIsIndependentOfParameterSpeed)
{
  for (double aScale : {1.e-150, 1.e-14, 1.0, 1.e150})
  {
    SCOPED_TRACE(aScale);
    gp_Vec2d            aTangent1(aScale, 3.0 * aScale);
    gp_Vec2d            aTangent2(-aScale, 2.0 * aScale);
    IntRes2d_Transition aTransition1, aTransition2;
    ASSERT_TRUE(IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                                  aTangent1,
                                                  aTransition1,
                                                  IntRes2d_Middle,
                                                  aTangent2,
                                                  aTransition2,
                                                  1.e-7));
    EXPECT_EQ(aTransition1.TransitionType(), IntRes2d_Out);
    EXPECT_EQ(aTransition2.TransitionType(), IntRes2d_In);
  }
}

TEST(IntImpParGenTest, NonzeroFirstDerivativeKeepsItsOrientation)
{
  // On approach to a stationary point, the second derivative can point
  // opposite to the first derivative. A slow parameterization still has
  // a defined traversal direction.
  gp_Vec2d            aTangent1(1.e-14, 3.e-14), aTangent2(-1.e-15, 2.e-15);
  const gp_Vec2d      aDerivative2OnFirst(-133.0, -400.0), aDerivative2OnSecond(-1.0, 2.0);
  IntRes2d_Transition aTransition1, aTransition2;
  IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                    aTangent1,
                                    aDerivative2OnFirst,
                                    aTransition1,
                                    IntRes2d_Middle,
                                    aTangent2,
                                    aDerivative2OnSecond,
                                    aTransition2,
                                    1.e-7);
  EXPECT_EQ(aTransition1.TransitionType(), IntRes2d_Out);
  EXPECT_EQ(aTransition2.TransitionType(), IntRes2d_In);
  EXPECT_EQ(aTangent1.X(), 1.e-14);
  EXPECT_EQ(aTangent2.X(), -1.e-15);
}

TEST(IntImpParGenTest, ZeroDerivativesRemainUndecided)
{
  gp_Vec2d            aTangent1(0.0, 0.0), aTangent2(1.0, 0.0);
  const gp_Vec2d      aDerivative2(0.0, 0.0);
  IntRes2d_Transition aTransition1, aTransition2;
  EXPECT_FALSE(IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                                 aTangent1,
                                                 aTransition1,
                                                 IntRes2d_Middle,
                                                 aTangent2,
                                                 aTransition2,
                                                 1.e-7));
  IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                    aTangent1,
                                    aDerivative2,
                                    aTransition1,
                                    IntRes2d_Middle,
                                    aTangent2,
                                    aDerivative2,
                                    aTransition2,
                                    1.e-7);
  EXPECT_EQ(aTransition1.TransitionType(), IntRes2d_Undecided);
  EXPECT_EQ(aTransition2.TransitionType(), IntRes2d_Undecided);
}

TEST(IntImpParGenTest, StationaryEndpointTransitionIsIndependentOfScale)
{
  for (const double aScale : {1.e-150, 1.0, 1.e150})
  {
    SCOPED_TRACE(aScale);
    for (const IntRes2d_Position aPosition : {IntRes2d_Head, IntRes2d_End})
    {
      SCOPED_TRACE(aPosition);
      for (const bool isFirst : {false, true})
      {
        SCOPED_TRACE(isFirst);
        gp_Vec2d            aTangent(0.0, -1.e-15 * aScale);
        gp_Vec2d            aLineTangent(0.0, aScale);
        const gp_Vec2d      aSecondDerivative(6.0 * aScale, 0.0);
        const gp_Vec2d      aLineSecondDerivative(0.0, 0.0);
        IntRes2d_Transition aCurveTransition, aLineTransition;
        if (isFirst)
        {
          IntImpParGen::DetermineTransition(aPosition,
                                            aTangent,
                                            aSecondDerivative,
                                            aCurveTransition,
                                            IntRes2d_Middle,
                                            aLineTangent,
                                            aLineSecondDerivative,
                                            aLineTransition,
                                            1.e-7);
          EXPECT_EQ(aCurveTransition.TransitionType(), IntRes2d_Out);
          EXPECT_EQ(aLineTransition.TransitionType(), IntRes2d_In);
        }
        else
        {
          IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                            aLineTangent,
                                            aLineSecondDerivative,
                                            aLineTransition,
                                            aPosition,
                                            aTangent,
                                            aSecondDerivative,
                                            aCurveTransition,
                                            1.e-7);
          EXPECT_EQ(aCurveTransition.TransitionType(), IntRes2d_Out);
          EXPECT_EQ(aLineTransition.TransitionType(), IntRes2d_In);
        }
      }
    }
  }
}

TEST(IntImpParGenTest, RegularEndpointRetainsFirstDerivative)
{
  for (const double aScale : {1.e-150, 1.0, 1.e150})
  {
    SCOPED_TRACE(aScale);
    for (const double aCurvature : {0.0, 0.5 / Precision::PConfusion()})
    {
      SCOPED_TRACE(aCurvature);
      gp_Vec2d            aTangent1(aScale, 0.0), aTangent2(0.0, aScale);
      const gp_Vec2d      aSecondDerivative(-aCurvature * aScale, 0.0);
      IntRes2d_Transition aTransition1, aTransition2;
      IntImpParGen::DetermineTransition(IntRes2d_Head,
                                        aTangent1,
                                        aSecondDerivative,
                                        aTransition1,
                                        IntRes2d_End,
                                        aTangent2,
                                        gp_Vec2d(),
                                        aTransition2,
                                        1.e-7);
      EXPECT_EQ(aTransition1.TransitionType(), IntRes2d_Out);
      EXPECT_EQ(aTransition2.TransitionType(), IntRes2d_In);
      EXPECT_EQ(aTangent1.X(), aScale);
      EXPECT_EQ(aTangent2.Y(), aScale);
    }
  }
}

TEST(IntImpParGenTest, DetermineTransition_TangentContact_IndependentOfParameterScale)
{
  const double aScales[][2] = {{1.0, 1.0},
                               {2.0, 1.0},
                               {1.0, 2.0},
                               {1.0e6, 1.0},
                               {1.0, 1.0e-3},
                               {1.0e150, 1.0},
                               {1.0, 1.0e-150}};
  for (const bool isOpposite : {false, true})
  {
    for (const auto& aScale : aScales)
    {
      const double s1 = aScale[0], s2 = aScale[1];
      SCOPED_TRACE(testing::Message() << "s1 " << s1 << " s2 " << s2 << " opposite " << isOpposite);

      gp_Vec2d       aTan1(s1, 0.0);
      const gp_Vec2d aD2On1(0.0, 2.0 * s1 * s1);
      gp_Vec2d       aTan2(isOpposite ? -s2 : s2, 0.0);
      const gp_Vec2d aD2On2(0.0, 4.0 * s2 * s2);

      IntRes2d_Transition aTrans1, aTrans2;
      IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                        aTan1,
                                        aD2On1,
                                        aTrans1,
                                        IntRes2d_Middle,
                                        aTan2,
                                        aD2On2,
                                        aTrans2,
                                        0.0);
      ASSERT_EQ(aTrans1.TransitionType(), IntRes2d_Touch);
      ASSERT_EQ(aTrans2.TransitionType(), IntRes2d_Touch);
      EXPECT_EQ(aTrans1.IsOpposite(), isOpposite);
      EXPECT_EQ(aTrans2.Situation(), IntRes2d_Inside);
      EXPECT_EQ(aTrans1.Situation(), isOpposite ? IntRes2d_Inside : IntRes2d_Outside);
    }
  }
}

//==================================================================================================

TEST(IntImpParGenTest, DetermineTransition_NearlyStraightSlowCurve_KeepsTouchUnknown)
{
  // Normal acceleration is smaller than the uncertainty from the tangent direction.
  const double aScales[][2] = {{1.0, 1.0}, {1.e-100, 1.e100}, {1.e100, 1.e-100}};
  for (const auto& aScale : aScales)
  {
    SCOPED_TRACE(testing::Message() << "s1 " << aScale[0] << " s2 " << aScale[1]);
    gp_Vec2d       aTangent1(-0.52017970835273886 * aScale[0], 1.8167697431050533 * aScale[0]);
    const gp_Vec2d aD2On1(4.038221193715799 * aScale[0] * aScale[0],
                          -14.103814437461551 * aScale[0] * aScale[0]);
    gp_Vec2d       aTangent2(0.0052482066280535519 * aScale[1], -0.018329786522373201 * aScale[1]);
    const gp_Vec2d aD2On2(5.3836920999201539 * aScale[1] * aScale[1],
                          -18.802980501321144 * aScale[1] * aScale[1]);
    IntRes2d_Transition aTransition1, aTransition2;
    IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                      aTangent1,
                                      aD2On1,
                                      aTransition1,
                                      IntRes2d_Middle,
                                      aTangent2,
                                      aD2On2,
                                      aTransition2,
                                      0.0);
    EXPECT_EQ(aTransition1.TransitionType(), IntRes2d_Touch);
    EXPECT_EQ(aTransition2.TransitionType(), IntRes2d_Touch);
    EXPECT_EQ(aTransition1.Situation(), IntRes2d_Unknown);
    EXPECT_EQ(aTransition2.Situation(), IntRes2d_Unknown);
  }
}

//==================================================================================================

TEST(IntImpParGenTest, DetermineTransition_LargeTangentialAcceleration_KeepsClearCurvatureOrder)
{
  const double aScales[][2] = {{1.0, 1.0}, {1.e150, 1.0}, {1.0, 1.e-150}};
  for (const bool isOpposite : {false, true})
  {
    for (const auto& aScale : aScales)
    {
      SCOPED_TRACE(testing::Message()
                   << "s1 " << aScale[0] << " s2 " << aScale[1] << " opposite " << isOpposite);
      const double        aScale1 = aScale[0], aScale2 = aScale[1];
      gp_Vec2d            aTangent1(aScale1, 0.0), aTangent2(isOpposite ? -aScale2 : aScale2, 0.0);
      const gp_Vec2d      aD2On1(1.e6 * aScale1 * aScale1, 2.0 * aScale1 * aScale1);
      const gp_Vec2d      aD2On2(1.e6 * aScale2 * aScale2, 4.0 * aScale2 * aScale2);
      IntRes2d_Transition aTransition1, aTransition2;
      IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                        aTangent1,
                                        aD2On1,
                                        aTransition1,
                                        IntRes2d_Middle,
                                        aTangent2,
                                        aD2On2,
                                        aTransition2,
                                        0.0);
      EXPECT_EQ(aTransition1.TransitionType(), IntRes2d_Touch);
      EXPECT_EQ(aTransition2.TransitionType(), IntRes2d_Touch);
      EXPECT_EQ(aTransition1.Situation(), isOpposite ? IntRes2d_Inside : IntRes2d_Outside);
      EXPECT_EQ(aTransition2.Situation(), IntRes2d_Inside);
    }
  }
}

//==================================================================================================

TEST(IntImpParGenTest, DetermineTransition_CurvatureComparisonExceedsDoubleRange_KeepsTouchUnknown)
{
  for (const bool hasFiniteCurvature : {false, true})
  {
    SCOPED_TRACE(hasFiniteCurvature);
    const double        aTangentialAcceleration = hasFiniteCurvature ? 1.e200 : 0.0;
    const double        aNormalAcceleration     = hasFiniteCurvature ? 1.e-200 : 1.e200;
    gp_Vec2d            aTangent1(1.e-200, 0.0), aTangent2(1.e-200, 0.0);
    const gp_Vec2d      aD2On1(aTangentialAcceleration, aNormalAcceleration);
    const gp_Vec2d      aD2On2(aTangentialAcceleration, 2.0 * aNormalAcceleration);
    IntRes2d_Transition aTransition1, aTransition2;
    IntImpParGen::DetermineTransition(IntRes2d_Middle,
                                      aTangent1,
                                      aD2On1,
                                      aTransition1,
                                      IntRes2d_Middle,
                                      aTangent2,
                                      aD2On2,
                                      aTransition2,
                                      0.0);
    EXPECT_EQ(aTransition1.TransitionType(), IntRes2d_Touch);
    EXPECT_EQ(aTransition2.TransitionType(), IntRes2d_Touch);
    EXPECT_EQ(aTransition1.Situation(), IntRes2d_Unknown);
    EXPECT_EQ(aTransition2.Situation(), IntRes2d_Unknown);
  }
}

//==================================================================================================

// A parametric domain whose ends coincide is examined as one point.
TEST(IntImpParGenTest, ParametricDomainOfZeroLength_IsDone)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0.0, -1.0);
  aPoles(2) = gp_Pnt2d(1.0, 0.0);
  aPoles(3) = gp_Pnt2d(2.0, 1.0);
  const Geom2dAdaptor_Curve aCurve(new Geom2d_BezierCurve(aPoles));
  const IntCurve_IConicTool aLine(gp_Lin2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)));

  const IntRes2d_Domain aLineDomain(gp_Pnt2d(-5.0, 0.0),
                                    -5.0,
                                    1.e-7,
                                    gp_Pnt2d(5.0, 0.0),
                                    5.0,
                                    1.e-7);

  // Curve meets line at parameter 0.5.
  for (const double aParameter : {0.5, 0.25})
  {
    SCOPED_TRACE(aParameter);
    const IntRes2d_Domain                                    aCurveDomain(aCurve.Value(aParameter),
                                       aParameter,
                                       1.e-7,
                                       aCurve.Value(aParameter),
                                       aParameter,
                                       1.e-7);
    const Geom2dInt_TheIntersectorOfTheIntConicCurveOfGInter anIntersector(aLine,
                                                                           aLineDomain,
                                                                           aCurve,
                                                                           aCurveDomain,
                                                                           1.e-7,
                                                                           1.e-7);
    ASSERT_TRUE(anIntersector.IsDone());
    EXPECT_EQ(anIntersector.NbPoints() + anIntersector.NbSegments(), aParameter == 0.5 ? 1 : 0);
  }
}
