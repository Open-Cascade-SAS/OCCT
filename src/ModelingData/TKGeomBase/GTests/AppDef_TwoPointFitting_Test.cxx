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

#include <AppDef_Compute.hxx>
#include <AppDef_MultiLine.hxx>
#include <AppDef_MultiPointConstraint.hxx>
#include <AppParCurves_MultiCurve.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>

#include <gtest/gtest.h>

#include <initializer_list>

//==================================================================================================

TEST(AppDef_Compute, TwoSamplesPreserveEndpointTangents)
{
  for (const int aTangents : {0, 1, 2, 3})
  {
    SCOPED_TRACE(aTangents);
    AppDef_MultiLine aLine(2);
    for (int anIndex = 1; anIndex <= 2; ++anIndex)
    {
      AppDef_MultiPointConstraint aPoint(1, 1);
      aPoint.SetPoint(1, gp_Pnt(anIndex - 1, anIndex - 1, 0.0));
      aPoint.SetPoint2d(2, gp_Pnt2d(anIndex - 1, anIndex - 1));
      if ((aTangents & (1 << (anIndex - 1))) != 0)
      {
        aPoint.SetTang(1, gp_Vec(2 - anIndex, anIndex - 1, 0.0));
        aPoint.SetTang2d(2, gp_Vec2d(2 - anIndex, anIndex - 1));
      }
      aLine.SetValue(anIndex, aPoint);
    }
    const AppDef_Compute aFit(aLine, 3, 3, 1.e-12, 1.e-12, 0, true);
    ASSERT_TRUE(aFit.IsAllApproximated());
    ASSERT_TRUE(aFit.IsToleranceReached());
    ASSERT_EQ(aFit.NbMultiCurves(), 1);
    const AppParCurves_MultiCurve& aCurve = aFit.Value(1);
    for (int anIndex = 1; anIndex <= 2; ++anIndex)
    {
      gp_Pnt   aPoint;
      gp_Pnt2d aPoint2d;
      gp_Vec   aTangent;
      gp_Vec2d aTangent2d;
      aCurve.D1(1, anIndex - 1, aPoint, aTangent);
      aCurve.D1(2, anIndex - 1, aPoint2d, aTangent2d);
      EXPECT_LT(aPoint.Distance(aLine.Value(anIndex).Point(1)), 1.e-12);
      EXPECT_LT(aPoint2d.Distance(aLine.Value(anIndex).Point2d(2)), 1.e-12);
      if ((aTangents & (1 << (anIndex - 1))) != 0)
      {
        const gp_Vec   aDirection(2 - anIndex, anIndex - 1, 0.0);
        const gp_Vec2d aDirection2d(2 - anIndex, anIndex - 1);
        EXPECT_LT(aTangent.Crossed(aDirection).Magnitude(), 1.e-12);
        EXPECT_GT(aTangent.Dot(aDirection), 0.0);
        EXPECT_NEAR(aTangent2d.Crossed(aDirection2d), 0.0, 1.e-12);
        EXPECT_GT(aTangent2d.Dot(aDirection2d), 0.0);
      }
    }
  }
}

//==================================================================================================

TEST(AppDef_Compute, TwoSamplesWithStationary3dAndMovingUV)
{
  for (const int aNb3d : {0, 1, 2})
  {
    SCOPED_TRACE(aNb3d);
    AppDef_MultiLine aLine(2);
    for (int anIndex = 1; anIndex <= 2; ++anIndex)
    {
      AppDef_MultiPointConstraint aPoint(aNb3d, 1);
      for (int aComponent = 1; aComponent <= aNb3d; ++aComponent)
      {
        aPoint.SetPoint(aComponent, gp_Pnt(anIndex - 1, 0.0, 0.0));
        aPoint.SetTang(aComponent, gp_Vec(0.0, 0.0, 0.0));
      }
      aPoint.SetPoint2d(aNb3d + 1, gp_Pnt2d(anIndex - 1, 0.0));
      aPoint.SetTang2d(aNb3d + 1, gp_Vec2d(1.0, 0.0));
      aLine.SetValue(anIndex, aPoint);
    }
    const AppDef_Compute aFit(aLine, 3, 3, 1.e-12, 1.e-12, 0, true);
    ASSERT_TRUE(aFit.IsAllApproximated());
    ASSERT_TRUE(aFit.IsToleranceReached());
    ASSERT_EQ(aFit.NbMultiCurves(), 1);
    for (const double aU : {0.0, 0.5, 1.0})
    {
      for (int aComponent = 1; aComponent <= aNb3d; ++aComponent)
      {
        gp_Pnt aPoint;
        gp_Vec aTangent;
        aFit.Value(1).D1(aComponent, aU, aPoint, aTangent);
        EXPECT_NEAR(aPoint.X(), aU, 1.e-12);
        if (aU != 0.5)
        {
          EXPECT_NEAR(aTangent.Magnitude(), 0.0, 1.e-12);
        }
      }
      gp_Pnt2d aPoint;
      gp_Vec2d aTangent;
      aFit.Value(1).D1(aNb3d + 1, aU, aPoint, aTangent);
      EXPECT_NEAR(aPoint.X(), aU, 1.e-12);
      EXPECT_GT(aTangent.X(), 0.0);
      EXPECT_NEAR(aTangent.Y(), 0.0, 1.e-12);
    }
  }
}

TEST(AppDef_Compute, TwoSamplesDoNotExceedMaximumDegree)
{
  AppDef_MultiLine aLine(2);
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    AppDef_MultiPointConstraint aPoint(1, 0);
    aPoint.SetPoint(1, gp_Pnt(anIndex - 1, anIndex - 1, 0));
    aPoint.SetTang(1, gp_Vec(2 - anIndex, anIndex - 1, 0));
    aLine.SetValue(anIndex, aPoint);
  }
  const AppDef_Compute aFit(aLine, 2, 2, 1.e-12, 1.e-12, 0, true);
  EXPECT_FALSE(aFit.IsAllApproximated());
  for (int anIndex = 1; anIndex <= aFit.NbMultiCurves(); ++anIndex)
  {
    EXPECT_LE(aFit.Value(anIndex).Degree(), 2);
  }
}
