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

#include <FEmTool_LinearFlexion.hxx>
#include <FEmTool_LinearJerk.hxx>
#include <FEmTool_LinearTension.hxx>
#include <GeomAbs_Shape.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_HArray2.hxx>
#include <Standard_ConstructionError.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{

// Compares gradient with product of Hessian and coefficients.
void checkGradient(FEmTool_ElementaryCriterion& theCriterion, const int theDegree)
{
  constexpr int                            aDimension = 2;
  occ::handle<NCollection_HArray2<double>> aCoefficients =
    new NCollection_HArray2<double>(0, theDegree, 1, 2);
  for (int anIndex = 0; anIndex <= theDegree; ++anIndex)
  {
    aCoefficients->SetValue(anIndex, 1, 1.0 + anIndex);
    aCoefficients->SetValue(anIndex, 2, 0.5 - anIndex * anIndex);
  }
  theCriterion.Set(aCoefficients);
  theCriterion.Set(0.5, 2.0);

  // One more row and column than criterion has: they are filled with zeros.
  NCollection_Array2<double> aHessian(0, theDegree + 1, 0, theDegree + 1);
  aHessian.Init(7.0);
  theCriterion.Hessian(aDimension, aDimension, aHessian);
  for (int aRow = 0; aRow <= theDegree + 1; ++aRow)
  {
    for (int aCol = 0; aCol <= theDegree + 1; ++aCol)
    {
      EXPECT_EQ(aHessian(aRow, aCol), aHessian(aCol, aRow));
    }
    EXPECT_EQ(aHessian(aRow, theDegree + 1), 0.0);
  }

  NCollection_Array1<double> aGradient(0, theDegree), aShiftedGradient(-4, theDegree - 4);
  theCriterion.Gradient(aDimension, aGradient);
  theCriterion.Gradient(aDimension, aShiftedGradient);
  for (int aRow = 0; aRow <= theDegree; ++aRow)
  {
    double aSum = 0.0, aScale = 0.0;
    for (int aCol = 0; aCol <= theDegree; ++aCol)
    {
      const double aTerm = aHessian(aRow, aCol) * aCoefficients->Value(aCol, 2);
      aSum += aTerm;
      aScale += std::abs(aTerm);
    }
    EXPECT_NEAR(aGradient(aRow), aSum, 1.0e-13 * aScale);
    EXPECT_EQ(aShiftedGradient(aRow - 4), aGradient(aRow));
  }
}

} // namespace

TEST(FEmTool_LinearCriteria, SupportEachConstraintOrder)
{
  EXPECT_NO_THROW({ FEmTool_LinearFlexion aCriterion(4, GeomAbs_C0); });
  EXPECT_NO_THROW({ FEmTool_LinearFlexion aCriterion(4, GeomAbs_C1); });
  EXPECT_NO_THROW({ FEmTool_LinearFlexion aCriterion(4, GeomAbs_C2); });

  EXPECT_NO_THROW({ FEmTool_LinearJerk aCriterion(4, GeomAbs_C0); });
  EXPECT_NO_THROW({ FEmTool_LinearJerk aCriterion(4, GeomAbs_C1); });
  EXPECT_NO_THROW({ FEmTool_LinearJerk aCriterion(4, GeomAbs_C2); });

  EXPECT_NO_THROW({ FEmTool_LinearTension aCriterion(4, GeomAbs_C0); });
  EXPECT_NO_THROW({ FEmTool_LinearTension aCriterion(4, GeomAbs_C1); });
  EXPECT_NO_THROW({ FEmTool_LinearTension aCriterion(4, GeomAbs_C2); });
}

TEST(FEmTool_LinearCriteria, RejectUnsupportedDegreeAfterCacheInitialization)
{
  EXPECT_NO_THROW({ FEmTool_LinearFlexion aCriterion(14, GeomAbs_C0); });
  EXPECT_THROW({ FEmTool_LinearFlexion aCriterion(15, GeomAbs_C0); }, Standard_ConstructionError);

  EXPECT_NO_THROW({ FEmTool_LinearJerk aCriterion(14, GeomAbs_C0); });
  EXPECT_THROW({ FEmTool_LinearJerk aCriterion(15, GeomAbs_C0); }, Standard_ConstructionError);

  EXPECT_NO_THROW({ FEmTool_LinearTension aCriterion(14, GeomAbs_C0); });
  EXPECT_THROW({ FEmTool_LinearTension aCriterion(15, GeomAbs_C0); }, Standard_ConstructionError);
}

TEST(FEmTool_LinearCriteria, GradientIsHessianTimesCoefficients)
{
  constexpr int         aDegree = 6;
  FEmTool_LinearTension aTension(aDegree, GeomAbs_C1);
  FEmTool_LinearFlexion aFlexion(aDegree, GeomAbs_C1);
  FEmTool_LinearJerk    aJerk(aDegree, GeomAbs_C1);
  checkGradient(aTension, aDegree);
  checkGradient(aFlexion, aDegree);
  checkGradient(aJerk, aDegree);
}
