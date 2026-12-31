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

#include <AppDef_MultiLine.hxx>
#include <AppDef_MultiPointConstraint.hxx>
#include <AppDef_Variational.hxx>
#include <AppParCurves_ConstraintCouple.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_HArray1.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

#include <algorithm>

//==================================================================================================

TEST(AppDef_VariationalTest, SetMaxDegree_BelowElementBase_ReturnsFalse)
{
  constexpr int    aNbPoints = 7;
  AppDef_MultiLine aLine(aNbPoints);
  for (int anIndex = 1; anIndex <= aNbPoints; ++anIndex)
  {
    const double                aT = (anIndex - 1) / double(aNbPoints - 1);
    AppDef_MultiPointConstraint aPoint(1, 0);
    aPoint.SetPoint(1, gp_Pnt(aT, aT * aT, 0.0));
    aLine.SetValue(anIndex, aPoint);
  }
  occ::handle<NCollection_HArray1<AppParCurves_ConstraintCouple>> aConstraints =
    new NCollection_HArray1<AppParCurves_ConstraintCouple>(1, aNbPoints);
  for (int anIndex = 1; anIndex <= aNbPoints; ++anIndex)
  {
    aConstraints->SetValue(anIndex,
                           AppParCurves_ConstraintCouple(anIndex, AppParCurves_NoConstraint));
  }
  aConstraints->ChangeValue(1).SetConstraint(AppParCurves_PassPoint);
  aConstraints->ChangeValue(aNbPoints).SetConstraint(AppParCurves_PassPoint);

  // The minimum degree is 6 for C2 and 4 for C1.
  AppDef_Variational aVariation(aLine, 1, aNbPoints, aConstraints);
  ASSERT_TRUE(aVariation.IsCreated());
  EXPECT_FALSE(AppDef_Variational(aLine, 1, aNbPoints, aConstraints, 5).IsCreated());
  EXPECT_FALSE(aVariation.SetMaxDegree(31));
  EXPECT_FALSE(aVariation.SetMaxDegree(5));
  EXPECT_EQ(aVariation.MaxDegree(), 14);
  EXPECT_TRUE(aVariation.SetContinuity(GeomAbs_C1));
  EXPECT_TRUE(aVariation.SetMaxDegree(4));
  EXPECT_FALSE(aVariation.SetContinuity(GeomAbs_C2));
  EXPECT_EQ(aVariation.Continuity(), GeomAbs_C1);

  aVariation.Approximate();
  ASSERT_TRUE(aVariation.IsDone());
  EXPECT_LE(aVariation.Value().Degree(), 4);

  // Columns can start at any index.
  NCollection_Array2<double> aDistances(1, 1, -3, aNbPoints - 4);
  aVariation.Distance(aDistances);
  double aMaximum = 0.0;
  for (int anIndex = 1; anIndex <= aNbPoints; ++anIndex)
  {
    gp_Pnt aPoint;
    aVariation.Value().Value(1, aVariation.Parameters()->Value(anIndex), aPoint);
    EXPECT_NEAR(aDistances(1, anIndex - 4),
                aPoint.Distance(aLine.Value(anIndex).Point(1)),
                1.0e-15);
    aMaximum = std::max(aMaximum, aDistances(1, anIndex - 4));
  }
  EXPECT_NEAR(aMaximum, aVariation.MaxError(), 1.0e-12);
}
