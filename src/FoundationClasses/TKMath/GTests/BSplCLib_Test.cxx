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

#include <BSplCLib.hxx>
#include <Standard_OutOfRange.hxx>
#include <MathUtils_Matrix.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_LocalArray.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>
#include <Standard_Real.hxx>
#include <Precision.hxx>
#include <BSplCLib_CacheParams.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cfenv>
#include <cmath>
#include <iterator>
#include <limits>
#include <utility>

namespace
{
//==================================================================================================

template <class Point, class Vector, int Dimension>
void checkRationalDerivativeTranslation()
{
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(3);
  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1)            = 1.0;
  aWeights(2)            = 0.5;
  aWeights(3)            = 1.0;
  const auto aCoordinate = [](const auto& theValue, int theIndex) {
    if constexpr (Dimension == 1)
    {
      return theValue;
    }
    else
    {
      return theValue.Coord(theIndex + 1);
    }
  };
  for (const bool isConstant : {false, true})
  {
    for (const double aHeight : {0.0, 1000015.0, -1000015.0})
    {
      NCollection_Array1<Point> aPoles(1, 3), aRefPoles(1, 3);
      for (int anIndex = 1; anIndex <= 3; ++anIndex)
      {
        const double aX = isConstant ? 0.0 : 10.0 * anIndex;
        if constexpr (Dimension == 1)
        {
          aRefPoles(anIndex) = aX;
          aPoles(anIndex)    = aX + aHeight;
        }
        else if constexpr (Dimension == 2)
        {
          aRefPoles(anIndex) = Point(aX, 0.0);
          aPoles(anIndex)    = Point(aX + aHeight, aHeight);
        }
        else
        {
          aRefPoles(anIndex) = Point(aX, 5.0 * (anIndex % 2), 0.0);
          aPoles(anIndex)    = Point(aX + aHeight, 5.0 * (anIndex % 2) + aHeight, aHeight);
        }
      }
      for (const double aU : {0.0, 0.25, 0.5, 0.75, 1.0})
      {
        SCOPED_TRACE(isConstant);
        SCOPED_TRACE(aHeight);
        SCOPED_TRACE(aU);
        Point      aPoint, aRefPoint;
        Vector     aD1, aD2, aD3, aRefD1, aRefD2, aRefD3;
        const auto check = [&](const Vector& theActual, const Vector& theExpected) {
          for (int aCoord = 0; aCoord < Dimension; ++aCoord)
          {
            const double aRef = aCoordinate(theExpected, aCoord);
            EXPECT_NEAR(aCoordinate(theActual, aCoord),
                        aRef,
                        1.e-12 * std::max(1.0, std::abs(aRef)));
          }
        };
        BSplCLib::D3(aU,
                     1,
                     2,
                     false,
                     aRefPoles,
                     &aWeights,
                     aKnots,
                     &aMults,
                     aRefPoint,
                     aRefD1,
                     aRefD2,
                     aRefD3);
        const auto checkPoint = [&]() {
          for (int aCoord = 0; aCoord < Dimension; ++aCoord)
          {
            EXPECT_NEAR(aCoordinate(aPoint, aCoord),
                        aCoordinate(aRefPoint, aCoord) + aHeight,
                        Precision::Confusion());
          }
        };
        BSplCLib::D1(aU, 1, 2, false, aPoles, &aWeights, aKnots, &aMults, aPoint, aD1);
        checkPoint();
        check(aD1, aRefD1);
        BSplCLib::D2(aU, 1, 2, false, aPoles, &aWeights, aKnots, &aMults, aPoint, aD1, aD2);
        checkPoint();
        check(aD1, aRefD1);
        check(aD2, aRefD2);
        BSplCLib::D3(aU, 1, 2, false, aPoles, &aWeights, aKnots, &aMults, aPoint, aD1, aD2, aD3);
        checkPoint();
        check(aD1, aRefD1);
        check(aD2, aRefD2);
        check(aD3, aRefD3);
        for (int anOrder = 1; anOrder <= 4; ++anOrder)
        {
          Vector aDN, aRefDN;
          BSplCLib::DN(aU, anOrder, 1, 2, false, aPoles, &aWeights, aKnots, &aMults, aDN);
          BSplCLib::DN(aU, anOrder, 1, 2, false, aRefPoles, &aWeights, aKnots, &aMults, aRefDN);
          check(aDN, aRefDN);
        }
      }
    }
  }
}

//==================================================================================================

// Only flat spans 6 and 7 have positive length in the domain [3, 5].
NCollection_Array1<double> emptyEndSpanFlatKnots()
{
  const double               aValues[] = {0., 1., 2., 3., 3., 3., 4., 5., 5., 5., 6., 7., 8.};
  NCollection_Array1<double> aKnots(1, static_cast<int>(std::size(aValues)));
  for (size_t anIndex = 0; anIndex < aKnots.Size(); ++anIndex)
  {
    aKnots.ChangeAt(anIndex) = aValues[anIndex];
  }
  return aKnots;
}

int locateFlatKnotSpan(const NCollection_Array1<double>& theKnots,
                       const int                         theDegree,
                       const bool                        theIsPeriodic,
                       const double                      theParameter,
                       const int                         theHint,
                       double&                           theNewParameter)
{
  int aSpan = theHint;
  BSplCLib::LocateParameter(theDegree,
                            theKnots,
                            BSplCLib::NoMults(),
                            theParameter,
                            theIsPeriodic,
                            aSpan,
                            theNewParameter);
  return aSpan;
}

//==================================================================================================

// Basis functions and derivatives of the polynomial pieces of span theSpan (0-based,
// theKnots[theSpan] < theKnots[theSpan + 1]) evaluated at any theU: the triangular scheme of
// Piegl and Tiller (A2.3). Its denominators are knot differences only, so for theU outside
// the span it gives the analytic continuation of the span polynomials.
template <int THE_DEGREE, int THE_NB_DERIVATIVES>
std::array<std::array<double, THE_DEGREE + 1>, THE_NB_DERIVATIVES + 1> spanBasisDerivatives(
  const double* theKnots,
  const int     theSpan,
  const double  theU)
{
  constexpr int aDeg                     = THE_DEGREE;
  double        aNdu[aDeg + 1][aDeg + 1] = {};
  double        aLeft[aDeg + 1]          = {};
  double        aRight[aDeg + 1]         = {};
  aNdu[0][0]                             = 1.0;
  for (int j = 1; j <= aDeg; ++j)
  {
    aLeft[j]      = theU - theKnots[theSpan + 1 - j];
    aRight[j]     = theKnots[theSpan + j] - theU;
    double aSaved = 0.0;
    for (int r = 0; r < j; ++r)
    {
      aNdu[j][r]         = aRight[r + 1] + aLeft[j - r];
      const double aTemp = aNdu[r][j - 1] / aNdu[j][r];
      aNdu[r][j]         = aSaved + aRight[r + 1] * aTemp;
      aSaved             = aLeft[j - r] * aTemp;
    }
    aNdu[j][j] = aSaved;
  }

  std::array<std::array<double, aDeg + 1>, THE_NB_DERIVATIVES + 1> aDers{};
  for (int j = 0; j <= aDeg; ++j)
  {
    aDers[0][j] = aNdu[j][aDeg];
  }
  for (int r = 0; r <= aDeg; ++r)
  {
    double aCoeffs[2][aDeg + 1] = {};
    int    aS1 = 0, aS2 = 1;
    aCoeffs[0][0] = 1.0;
    for (int k = 1; k <= THE_NB_DERIVATIVES; ++k)
    {
      double    aDer = 0.0;
      const int aRk = r - k, aPk = aDeg - k;
      if (r >= k)
      {
        aCoeffs[aS2][0] = aCoeffs[aS1][0] / aNdu[aPk + 1][aRk];
        aDer            = aCoeffs[aS2][0] * aNdu[aRk][aPk];
      }
      const int aJ1 = aRk >= -1 ? 1 : -aRk;
      const int aJ2 = r - 1 <= aPk ? k - 1 : aDeg - r;
      for (int j = aJ1; j <= aJ2; ++j)
      {
        aCoeffs[aS2][j] = (aCoeffs[aS1][j] - aCoeffs[aS1][j - 1]) / aNdu[aPk + 1][aRk + j];
        aDer += aCoeffs[aS2][j] * aNdu[aRk + j][aPk];
      }
      if (r <= aPk)
      {
        aCoeffs[aS2][k] = -aCoeffs[aS1][k - 1] / aNdu[aPk + 1][r];
        aDer += aCoeffs[aS2][k] * aNdu[r][aPk];
      }
      aDers[k][r] = aDer;
      std::swap(aS1, aS2);
    }
  }
  double aFactor = aDeg;
  for (int k = 1; k <= THE_NB_DERIVATIVES; ++k)
  {
    for (int j = 0; j <= aDeg; ++j)
    {
      aDers[k][j] *= aFactor;
    }
    aFactor *= aDeg - k;
  }
  return aDers;
}
} // namespace

TEST(BSplCLibTest, UnitWeights_SmallSize_ReturnsNonOwning)
{
  const int                        aNbElems = 10;
  const NCollection_Array1<double> aWeights = BSplCLib::UnitWeights(aNbElems);

  EXPECT_EQ(aWeights.Lower(), 1);
  EXPECT_EQ(aWeights.Upper(), aNbElems);
  EXPECT_EQ(aWeights.Length(), aNbElems);
  EXPECT_FALSE(aWeights.IsDeletable());

  for (int i = 1; i <= aNbElems; ++i)
  {
    EXPECT_DOUBLE_EQ(aWeights(i), 1.0);
  }
}

TEST(BSplCLibTest, UnitWeights_MaxSize_ReturnsNonOwning)
{
  const int                        aNbElems = BSplCLib::MaxUnitWeightsSize();
  const NCollection_Array1<double> aWeights = BSplCLib::UnitWeights(aNbElems);

  EXPECT_EQ(aWeights.Length(), aNbElems);
  EXPECT_FALSE(aWeights.IsDeletable());

  EXPECT_DOUBLE_EQ(aWeights(1), 1.0);
  EXPECT_DOUBLE_EQ(aWeights(aNbElems), 1.0);
}

TEST(BSplCLibTest, UnitWeights_OverMaxSize_ReturnsOwning)
{
  const int                        aNbElems = BSplCLib::MaxUnitWeightsSize() + 1;
  const NCollection_Array1<double> aWeights = BSplCLib::UnitWeights(aNbElems);

  EXPECT_EQ(aWeights.Lower(), 1);
  EXPECT_EQ(aWeights.Upper(), aNbElems);
  EXPECT_EQ(aWeights.Length(), aNbElems);
  EXPECT_TRUE(aWeights.IsDeletable());

  for (int i = 1; i <= aNbElems; ++i)
  {
    EXPECT_DOUBLE_EQ(aWeights(i), 1.0);
  }
}

TEST(BSplCLibTest, UnitWeights_SingleElement)
{
  const NCollection_Array1<double> aWeights = BSplCLib::UnitWeights(1);

  EXPECT_EQ(aWeights.Length(), 1);
  EXPECT_FALSE(aWeights.IsDeletable());
  EXPECT_DOUBLE_EQ(aWeights(1), 1.0);
}

TEST(BSplCLibTest, MaxUnitWeightsSize_IsPositive)
{
  EXPECT_GT(BSplCLib::MaxUnitWeightsSize(), 0);
  EXPECT_EQ(BSplCLib::MaxUnitWeightsSize(), 2049);
}

TEST(BSplCLibTest, ScalarBuildEvalUsesSharedLayout)
{
  NCollection_Array1<double> aPoles(1, 3);
  aPoles(1) = 2.0;
  aPoles(2) = 3.0;
  aPoles(3) = 5.0;
  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 2.0;
  aWeights(3) = 4.0;

  double aPolynomial[3];
  BSplCLib::BuildEval(2, 0, aPoles, BSplCLib::NoWeights(), aPolynomial[0]);
  EXPECT_DOUBLE_EQ(aPolynomial[0], 2.0);
  EXPECT_DOUBLE_EQ(aPolynomial[1], 3.0);
  EXPECT_DOUBLE_EQ(aPolynomial[2], 5.0);

  double aRational[6];
  BSplCLib::BuildEval(2, 0, aPoles, &aWeights, aRational[0]);
  EXPECT_DOUBLE_EQ(aRational[0], 2.0);
  EXPECT_DOUBLE_EQ(aRational[1], 1.0);
  EXPECT_DOUBLE_EQ(aRational[2], 6.0);
  EXPECT_DOUBLE_EQ(aRational[3], 2.0);
  EXPECT_DOUBLE_EQ(aRational[4], 20.0);
  EXPECT_DOUBLE_EQ(aRational[5], 4.0);

  aPoles(1) = -0.0;
  double aSignedZero;
  BSplCLib::BuildEval(0, 0, aPoles, BSplCLib::NoWeights(), aSignedZero);
  EXPECT_TRUE(std::signbit(aSignedZero));

  NCollection_Array1<double> aShiftedPoles(-2, 0);
  aShiftedPoles.ChangeAt(0) = 2.0;
  aShiftedPoles.ChangeAt(1) = 3.0;
  aShiftedPoles.ChangeAt(2) = 5.0;
  double aWrapped[3];
  BSplCLib::BuildEval(2, 2, aShiftedPoles, BSplCLib::NoWeights(), aWrapped[0]);
  EXPECT_DOUBLE_EQ(aWrapped[0], 5.0);
  EXPECT_DOUBLE_EQ(aWrapped[1], 2.0);
  EXPECT_DOUBLE_EQ(aWrapped[2], 3.0);

  NCollection_Array1<double> aShiftedWeights(-2, 0);
  aShiftedWeights.ChangeAt(0) = 1.0;
  aShiftedWeights.ChangeAt(1) = 2.0;
  aShiftedWeights.ChangeAt(2) = 4.0;
  double aWrappedRational[6];
  BSplCLib::BuildEval(2, 2, aShiftedPoles, &aShiftedWeights, aWrappedRational[0]);
  EXPECT_DOUBLE_EQ(aWrappedRational[0], 20.0);
  EXPECT_DOUBLE_EQ(aWrappedRational[1], 4.0);
  EXPECT_DOUBLE_EQ(aWrappedRational[2], 2.0);
  EXPECT_DOUBLE_EQ(aWrappedRational[3], 1.0);
  EXPECT_DOUBLE_EQ(aWrappedRational[4], 6.0);
  EXPECT_DOUBLE_EQ(aWrappedRational[5], 2.0);
}

TEST(BSplCLibTest, ScalarEvaluationMatches2dSharedImplementation)
{
  constexpr int aDegree = 3;

  NCollection_Array1<double>   aScalarPoles(1, 7);
  NCollection_Array1<gp_Pnt2d> aPoles2d(1, 7);
  NCollection_Array1<double>   aWeights(1, 7);
  for (size_t anIndex = 0; anIndex < aScalarPoles.Size(); ++anIndex)
  {
    const double aValue            = std::sin(static_cast<double>(anIndex + 1));
    aScalarPoles.ChangeAt(anIndex) = aValue;
    aPoles2d.ChangeAt(anIndex)     = gp_Pnt2d(aValue, 0.0);
    aWeights.ChangeAt(anIndex)     = 1.0 + 0.1 * static_cast<double>(anIndex + 1);
  }

  NCollection_Array1<double> aKnots(1, 4);
  aKnots(1) = 0.0;
  aKnots(2) = 0.3;
  aKnots(3) = 0.7;
  aKnots(4) = 1.0;
  NCollection_Array1<int> aMults(1, 4);
  aMults(1) = 4;
  aMults(2) = 1;
  aMults(3) = 2;
  aMults(4) = 4;

  for (const NCollection_Array1<double>* aCurveWeights : {BSplCLib::NoWeights(), &aWeights})
  {
    for (const double aParameter :
         {0.0, std::nextafter(0.3, 0.0), 0.3, 0.5, std::nextafter(0.7, 0.0), 0.7, 1.0})
    {
      double aValue, aD1, aD2, aD3;
      BSplCLib::D3(aParameter,
                   0,
                   aDegree,
                   false,
                   aScalarPoles,
                   aCurveWeights,
                   aKnots,
                   &aMults,
                   aValue,
                   aD1,
                   aD2,
                   aD3);

      gp_Pnt2d aPoint;
      gp_Vec2d aVec1, aVec2, aVec3;
      BSplCLib::D3(aParameter,
                   0,
                   aDegree,
                   false,
                   aPoles2d,
                   aCurveWeights,
                   aKnots,
                   &aMults,
                   aPoint,
                   aVec1,
                   aVec2,
                   aVec3);

      EXPECT_NEAR(aValue, aPoint.X(), 1.0e-12);
      EXPECT_NEAR(aD1, aVec1.X(), 1.0e-12);
      EXPECT_NEAR(aD2, aVec2.X(), 1.0e-12);
      EXPECT_NEAR(aD3, aVec3.X(), 1.0e-12);
      EXPECT_NEAR(aPoint.Y(), 0.0, 1.0e-12);
      EXPECT_NEAR(aVec1.Y(), 0.0, 1.0e-12);
      EXPECT_NEAR(aVec2.Y(), 0.0, 1.0e-12);
      EXPECT_NEAR(aVec3.Y(), 0.0, 1.0e-12);

      for (int aDerivative = 1; aDerivative <= aDegree + 1; ++aDerivative)
      {
        double   aScalarDN;
        gp_Vec2d aVecDN;
        BSplCLib::DN(aParameter,
                     aDerivative,
                     0,
                     aDegree,
                     false,
                     aScalarPoles,
                     aCurveWeights,
                     aKnots,
                     &aMults,
                     aScalarDN);
        BSplCLib::DN(aParameter,
                     aDerivative,
                     0,
                     aDegree,
                     false,
                     aPoles2d,
                     aCurveWeights,
                     aKnots,
                     &aMults,
                     aVecDN);
        EXPECT_NEAR(aScalarDN, aVecDN.X(), 1.0e-12);
        EXPECT_NEAR(aVecDN.Y(), 0.0, 1.0e-12);
      }
    }
  }
}

TEST(BSplCLibTest, FlatKnotsNearRepeatedKnotUseActualSpan)
{
  constexpr int aDegree = 3;

  NCollection_Array1<double> aPoles(1, 10);
  for (size_t anIndex = 0; anIndex < aPoles.Size(); ++anIndex)
  {
    aPoles.ChangeAt(anIndex) = std::sin(static_cast<double>(anIndex + 1));
  }

  NCollection_Array1<double> aKnots(1, 5);
  aKnots(1) = 0.0;
  aKnots(2) = 0.2;
  aKnots(3) = 0.5;
  aKnots(4) = 0.75;
  aKnots(5) = 1.0;
  NCollection_Array1<int> aMults(1, 5);
  aMults(1) = 4;
  aMults(2) = 1;
  aMults(3) = 2;
  aMults(4) = 3;
  aMults(5) = 4;

  NCollection_Array1<double> aFlatKnots(1, BSplCLib::KnotSequenceLength(aMults, aDegree, false));
  BSplCLib::KnotSequence(aKnots, aMults, aDegree, false, aFlatKnots);

  for (const double aParameter : {std::nextafter(0.5, 0.0), std::nextafter(0.75, 0.0)})
  {
    double aFlatParam = aParameter;
    int    aFlatSpan  = 0;
    BSplCLib::LocateParameter(aDegree,
                              aFlatKnots,
                              BSplCLib::NoMults(),
                              aParameter,
                              false,
                              aFlatSpan,
                              aFlatParam);
    EXPECT_LE(aFlatKnots.Value(aFlatSpan), aFlatParam);
    EXPECT_GT(aFlatKnots.Value(aFlatSpan + 1), aFlatParam);

    double aBoundedParam = aParameter;
    int    aBoundedSpan  = 0;
    BSplCLib::LocateParameter(aDegree,
                              aFlatKnots,
                              aParameter,
                              false,
                              aFlatKnots.Lower() + aDegree,
                              aFlatKnots.Upper() - aDegree,
                              aBoundedSpan,
                              aBoundedParam);
    EXPECT_EQ(aBoundedSpan, aFlatSpan);

    double aLegacyParam = aParameter;
    int    aLegacySpan  = 0;
    BSplCLib::LocateParameter(aDegree,
                              aFlatKnots,
                              aMults,
                              aParameter,
                              false,
                              aFlatKnots.Lower() + aDegree,
                              aFlatKnots.Upper() - aDegree,
                              aLegacySpan,
                              aLegacyParam);
    EXPECT_EQ(aLegacySpan, aFlatSpan);

    int    aRefSpan  = 0;
    double aRefParam = aParameter;
    BSplCLib::LocateParameter(aDegree, aKnots, &aMults, aParameter, false, aRefSpan, aRefParam);
    if (aRefParam < aKnots.Value(aRefSpan))
    {
      --aRefSpan;
    }

    double aRefValue, aRefD1, aRefD2, aRefD3;
    BSplCLib::D3(aRefParam,
                 aRefSpan,
                 aDegree,
                 false,
                 aPoles,
                 BSplCLib::NoWeights(),
                 aKnots,
                 &aMults,
                 aRefValue,
                 aRefD1,
                 aRefD2,
                 aRefD3);

    double aValue, aD1, aD2, aD3;
    BSplCLib::D3(aParameter,
                 0,
                 aDegree,
                 false,
                 aPoles,
                 BSplCLib::NoWeights(),
                 aFlatKnots,
                 BSplCLib::NoMults(),
                 aValue,
                 aD1,
                 aD2,
                 aD3);

    EXPECT_NEAR(aValue, aRefValue, 1.0e-12);
    EXPECT_NEAR(aD1, aRefD1, 1.0e-12);
    EXPECT_NEAR(aD2, aRefD2, 1.0e-12);
    EXPECT_NEAR(aD3, aRefD3, 1.0e-12);

    for (int aDerivative = 1; aDerivative <= aDegree; ++aDerivative)
    {
      double aRefDN, aDN;
      BSplCLib::DN(aRefParam,
                   aDerivative,
                   aRefSpan,
                   aDegree,
                   false,
                   aPoles,
                   BSplCLib::NoWeights(),
                   aKnots,
                   &aMults,
                   aRefDN);
      BSplCLib::DN(aParameter,
                   aDerivative,
                   0,
                   aDegree,
                   false,
                   aPoles,
                   BSplCLib::NoWeights(),
                   aFlatKnots,
                   BSplCLib::NoMults(),
                   aDN);
      EXPECT_NEAR(aDN, aRefDN, 1.0e-12);
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, DerivativesRetainFiniteResultsOnTinySpan)
{
  const double aMinSpan = 0.25 * std::numeric_limits<double>::min();
  const double aPoles[] = {0.0, 2.0, -1.0, 1.e-300, 2.0, -1.0};
  for (const double aSpan : {std::nextafter(aMinSpan, 0.0),
                             aMinSpan,
                             std::nextafter(aMinSpan, 1.0),
                             std::numeric_limits<double>::min()})
  {
    SCOPED_TRACE(aSpan);
    double       aKnots[]    = {0.0, 0.0, aSpan, aSpan};
    const double aDerivative = aPoles[3] / aSpan;
    const double aParameter  = 0.5 * aSpan;
    for (const bool isBohm : {false, true})
    {
      SCOPED_TRACE(isBohm);
      double aResult[6];
      std::copy_n(aPoles, 6, aResult);
      if (isBohm)
      {
        BSplCLib::Bohm(aParameter, 1, 1, aKnots[1], 3, aResult[0]);
        EXPECT_DOUBLE_EQ(aResult[0], (aParameter / aSpan) * aPoles[3]);
        EXPECT_DOUBLE_EQ(aResult[1], 2.0);
        EXPECT_DOUBLE_EQ(aResult[2], -1.0);
      }
      else
      {
        BSplCLib::Derivative(1, aKnots[0], 3, 2, 1, aResult[0]);
      }
      const double* aD1 = aResult + (isBohm ? 3 : 0);
      EXPECT_DOUBLE_EQ(aD1[0], aDerivative);
      EXPECT_DOUBLE_EQ(aD1[1], 0.0);
      EXPECT_DOUBLE_EQ(aD1[2], 0.0);
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, AllDerivativesPreservePositionAtCoordinateLimits)
{
  double aKnots[] = {0.0, 1.0};
  double aPoles[] = {-1.e308, 1.e308};
  BSplCLib::Bohm(0.5, 1, 1, aKnots[0], 1, aPoles[0]);
  EXPECT_DOUBLE_EQ(aPoles[0], 0.0);
  EXPECT_EQ(aPoles[1], std::numeric_limits<double>::infinity());
}

//==================================================================================================

TEST(BSplCLibTest, DerivativesRetainClampedEndpointOnUnevenKnots)
{
  for (const int aDegree : {3, 8, 15, BSplCLib::MaxDegree()})
  {
    for (const int aDimension : {1, 2, 3, 4, 7})
    {
      SCOPED_TRACE(aDegree);
      SCOPED_TRACE(aDimension);
      NCollection_Array1<double> aKnots(0, 2 * aDegree - 1);
      for (int anIndex = 0; anIndex < aDegree; ++anIndex)
      {
        const double aRatio       = double(anIndex) / aDegree;
        aKnots(anIndex)           = aRatio * aRatio;
        aKnots(anIndex + aDegree) = 1.0;
      }
      aKnots(aDegree - 1) = 1.0 - 1.e-8;
      NCollection_Array1<double> aPoles(0, (aDegree + 1) * aDimension - 1);
      for (int aPole = 0; aPole <= aDegree; ++aPole)
      {
        for (int aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
        {
          aPoles(aPole * aDimension + aCoordinate) =
            std::sin(double((aPole + 1) * (aCoordinate + 1)));
        }
      }
      for (const int anOrder : {0, 1, 2, 3, aDegree})
      {
        SCOPED_TRACE(anOrder);
        NCollection_Array1<double> aResult = aPoles;
        BSplCLib::Bohm(1.0, aDegree, anOrder, aKnots.ChangeAt(0), aDimension, aResult.ChangeAt(0));
        NCollection_LocalArray<long double, 104> aDerivativePoles(aPoles.Size());
        for (size_t anIndex = 0; anIndex < aPoles.Size(); ++anIndex)
        {
          aDerivativePoles[anIndex] = aPoles.At(anIndex);
        }
        for (int aDerivative = 0; aDerivative <= anOrder; ++aDerivative)
        {
          for (int aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
          {
            const double anExpected =
              double(aDerivativePoles[(aDegree - aDerivative) * aDimension + aCoordinate]);
            const double aTolerance = aDerivative == 0 ? 1.e-14 : 2.e-13 * std::abs(anExpected);
            EXPECT_NEAR(aResult(aDerivative * aDimension + aCoordinate), anExpected, aTolerance);
          }
          for (int aPole = 0; aPole < aDegree - aDerivative; ++aPole)
          {
            const long double aScale =
              (aDegree - aDerivative)
              / (static_cast<long double>(aKnots(aPole + aDegree)) - aKnots(aPole + aDerivative));
            for (int aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
            {
              const size_t anIndex = aPole * aDimension + aCoordinate;
              aDerivativePoles[anIndex] =
                aScale * (aDerivativePoles[anIndex + aDimension] - aDerivativePoles[anIndex]);
            }
          }
        }
      }
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, InterpolationRetainsConstantCoordinates)
{
  for (const int aDegree : {1, 3, 8, BSplCLib::MaxDegree()})
  {
    for (const int aDimension : {1, 2, 3, 4, 7})
    {
      SCOPED_TRACE(aDegree);
      SCOPED_TRACE(aDimension);
      NCollection_Array1<double> aKnots(0, 2 * aDegree - 1);
      for (int anIndex = 0; anIndex < aDegree; ++anIndex)
      {
        aKnots(anIndex)           = 0;
        aKnots(anIndex + aDegree) = 1;
      }
      NCollection_Array1<double> aPoles(0, (aDegree + 1) * aDimension - 1);
      for (int aSample = -100; aSample <= 200; ++aSample)
      {
        const double aParameter = double(aSample) / 100;
        for (int aPole = 0; aPole <= aDegree; ++aPole)
        {
          for (int aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
          {
            aPoles(aPole * aDimension + aCoordinate) = 123456.789 * double(aCoordinate + 1);
          }
        }
        NCollection_Array1<double> aValue = aPoles;
        BSplCLib::Eval(aParameter, aDegree, aKnots.ChangeAt(0), aDimension, aValue.ChangeAt(0));
        BSplCLib::Bohm(aParameter,
                       aDegree,
                       aDegree,
                       aKnots.ChangeAt(0),
                       aDimension,
                       aPoles.ChangeAt(0));
        for (int aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
        {
          const double anExpected = 123456.789 * double(aCoordinate + 1);
          EXPECT_EQ(aValue(aCoordinate), anExpected);
          EXPECT_EQ(aPoles(aCoordinate), anExpected);
          for (int aDerivative = 1; aDerivative <= aDegree; ++aDerivative)
          {
            EXPECT_EQ(aPoles(aDerivative * aDimension + aCoordinate), 0);
          }
        }
      }
    }
  }
}

TEST(BSplCLibTest, InterpolationOppositeLargeCoordinates)
{
  double aKnots[] = {0.0, 1.0};
  for (const double aParameter : {0.0, 0.25, 0.5, 0.75, 1.0})
  {
    double aPoles[] = {-1.e308, 1.e308};
    BSplCLib::Eval(aParameter, 1, aKnots[0], 1, aPoles[0]);
    EXPECT_TRUE(std::isfinite(aPoles[0]));
    const double anExpected = (1.0 - aParameter) * -1.e308 + aParameter * 1.e308;
    EXPECT_DOUBLE_EQ(aPoles[0], anExpected);
    double aBohmPoles[] = {-1.e308, 1.e308};
    BSplCLib::Bohm(aParameter, 1, 0, aKnots[0], 1, aBohmPoles[0]);
    EXPECT_DOUBLE_EQ(aBohmPoles[0], anExpected);
  }
}

TEST(BSplCLibTest, InterpolationRetainsSmallControlPolygonVariation)
{
  // The exact cubic is origin + 6*u. Rounding every intermediate point
  // at the origin's magnitude erases increments smaller than its ulp.
  double aKnots[] = {0.0, 0.0, 0.0, 1.0, 1.0, 1.0};
  for (double anOrigin : {1.e16, -1.e16})
  {
    SCOPED_TRACE(anOrigin);
    double aPoles[] = {anOrigin, anOrigin + 2.0, anOrigin + 4.0, anOrigin + 6.0};
    BSplCLib::Eval(0.25, 3, aKnots[0], 1, aPoles[0]);
    EXPECT_EQ(aPoles[0], anOrigin + 2.0);
    double aDerivatives[] = {anOrigin, anOrigin + 2.0, anOrigin + 4.0, anOrigin + 6.0};
    BSplCLib::Bohm(0.25, 3, 3, aKnots[0], 1, aDerivatives[0]);
    EXPECT_EQ(aDerivatives[0], anOrigin + 2.0);
    EXPECT_EQ(aDerivatives[1], 6.0);
    EXPECT_EQ(aDerivatives[2], 0.0);
    EXPECT_EQ(aDerivatives[3], 0.0);
  }
}

TEST(BSplCLibTest, InterpolationRetainsEndpointsAtDifferentMagnitudes)
{
  double aKnots[] = {0.0, 0.0, 0.0, 1.0, 1.0, 1.0};
  for (double aFirst : {1.e16, -1.e16})
  {
    double aPoles[] = {aFirst, aFirst, 1.0, 1.0};
    BSplCLib::Eval(1.0, 3, aKnots[0], 1, aPoles[0]);
    EXPECT_EQ(aPoles[0], 1.0);
  }
}

TEST(BSplCLibTest, InterpolationPreservesSmallEndpointWeights)
{
  // A small parameter offset can give a finite coordinate contribution when
  // the other pole is large. Computing the weight as 1 - the opposite weight
  // loses that offset before interpolation.
  for (const int aDegree : {1, 2, 3})
  {
    for (const int aDimension : {1, 2, 3, 4, 7})
    {
      SCOPED_TRACE(aDegree);
      SCOPED_TRACE(aDimension);
      NCollection_Array1<double> aKnots(0, 2 * aDegree - 1);
      for (size_t aKnot = 0; aKnot < static_cast<size_t>(aDegree); ++aKnot)
      {
        aKnots.ChangeAt(aKnot)           = 0.0;
        aKnots.ChangeAt(aKnot + aDegree) = 1.0;
      }
      const double               aParameter = 1.0e-16;
      const double               aLastPole  = std::pow(1.0e16, aDegree);
      NCollection_Array1<double> aPoles(0, (aDegree + 1) * aDimension - 1);
      aPoles.Init(0.0);
      for (size_t aCoordinate = 0; aCoordinate < static_cast<size_t>(aDimension); ++aCoordinate)
      {
        aPoles.ChangeAt(aDegree * aDimension + aCoordinate) = aLastPole;
      }
      NCollection_Array1<double> aValue = aPoles;
      BSplCLib::Eval(aParameter, aDegree, aKnots.ChangeAt(0), aDimension, aValue.ChangeAt(0));
      BSplCLib::Bohm(aParameter, aDegree, 1, aKnots.ChangeAt(0), aDimension, aPoles.ChangeAt(0));
      const double anExpected  = aLastPole * std::pow(aParameter, aDegree);
      const double aDerivative = aDegree * aLastPole * std::pow(aParameter, aDegree - 1);
      for (size_t aCoordinate = 0; aCoordinate < static_cast<size_t>(aDimension); ++aCoordinate)
      {
        EXPECT_NEAR(aValue.At(aCoordinate), anExpected, 1.e-14 * anExpected);
        EXPECT_NEAR(aPoles.At(aCoordinate), anExpected, 1.e-14 * anExpected);
        EXPECT_NEAR(aPoles.At(aDimension + aCoordinate), aDerivative, 1.e-14 * aDerivative);
      }
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, ClampedEndpointDerivativesIgnoreUnusedPoles)
{
  constexpr int anOrder    = 2;
  constexpr int aDegree    = 2 * anOrder + 1;
  constexpr int aDimension = 3;
  for (const double aSpan : {1.0, std::numeric_limits<double>::min() / 2.0})
  {
    NCollection_Array1<double> aKnots(2 * aDegree);
    for (int aKnot = 0; aKnot < 2 * aDegree; ++aKnot)
    {
      aKnots.ChangeAt(aKnot) = aKnot < aDegree ? 0.0 : aSpan;
    }
    for (const bool isFirst : {false, true})
    {
      for (int aRequestedOrder = 0; aRequestedOrder <= anOrder; ++aRequestedOrder)
      {
        SCOPED_TRACE(testing::Message() << aSpan << ',' << isFirst << ',' << aRequestedOrder);
        NCollection_Array1<double> aPoles((aDegree + 1) * aDimension);
        aPoles.Init(0.0);
        const int aFirstPole = isFirst ? aDegree - anOrder : 0;
        for (int aPole = 0; aPole <= anOrder; ++aPole)
        {
          for (int aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
          {
            aPoles.ChangeAt((aFirstPole + aPole) * aDimension + aCoordinate) =
              (aPole - anOrder / 2) * (aCoordinate + 1.0);
          }
        }
        std::fenv_t aSavedEnvironment;
        ASSERT_EQ(std::fegetenv(&aSavedEnvironment), 0);
        std::feclearexcept(FE_ALL_EXCEPT);
        BSplCLib::Bohm(isFirst ? 0.0 : aSpan,
                       aDegree,
                       aRequestedOrder,
                       aKnots.ChangeAt(0),
                       aDimension,
                       aPoles.ChangeAt(0));
        const int anErrors = std::fetestexcept(FE_INVALID | FE_OVERFLOW | FE_DIVBYZERO);
        std::fesetenv(&aSavedEnvironment);

        EXPECT_EQ(anErrors, 0);
        for (int aDerivative = 0; aDerivative <= aRequestedOrder; ++aDerivative)
        {
          for (int aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
          {
            EXPECT_EQ(aPoles.At(aDerivative * aDimension + aCoordinate), 0.0);
          }
        }
      }
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, AllDerivativesRetainSmallEndpointWeights)
{
  for (const int aDegree : {2, 3, 8})
  {
    SCOPED_TRACE(aDegree);
    NCollection_Array1<double> aKnots(2 * aDegree);
    for (size_t aKnot = 0; aKnot < static_cast<size_t>(aDegree); ++aKnot)
    {
      aKnots.ChangeAt(aKnot)           = 0.0;
      aKnots.ChangeAt(aKnot + aDegree) = 1.0;
    }
    const double               aParameter = std::nextafter(1.0, 0.0);
    const double               aDistance  = 1.0 - aParameter;
    const double               aFirstPole = std::pow(1.e16, aDegree);
    NCollection_Array1<double> aPoles(aDegree + 1);
    aPoles.Init(0.0);
    aPoles.ChangeAt(0)                = aFirstPole;
    NCollection_Array1<double> aValue = aPoles;
    BSplCLib::Eval(aParameter, aDegree, aKnots.ChangeAt(0), 1, aValue.ChangeAt(0));
    const double anExpectedValue = aFirstPole * std::pow(aDistance, aDegree);
    EXPECT_NEAR(aValue.At(0), anExpectedValue, 2.e-14 * std::abs(anExpectedValue));
    BSplCLib::Bohm(aParameter, aDegree, aDegree, aKnots.ChangeAt(0), 1, aPoles.ChangeAt(0));
    double aFactor = aFirstPole;
    for (size_t aDerivative = 0; aDerivative <= static_cast<size_t>(aDegree); ++aDerivative)
    {
      const double anExpected =
        aFactor * std::pow(aDistance, aDegree - static_cast<int>(aDerivative));
      EXPECT_NEAR(aPoles.At(aDerivative), anExpected, 2.e-14 * std::abs(anExpected));
      aFactor *= -static_cast<double>(aDegree - aDerivative);
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, AllDerivativesRetainAffineCoordinates)
{
  for (const int aDegree : {8, 15, BSplCLib::MaxDegree()})
  {
    for (const double anOrigin : {1.e16, -1.e16})
    {
      SCOPED_TRACE(aDegree);
      SCOPED_TRACE(anOrigin);
      NCollection_Array1<double> aKnots(2 * aDegree);
      for (size_t aKnot = 0; aKnot < static_cast<size_t>(aDegree); ++aKnot)
      {
        aKnots.ChangeAt(aKnot)           = 0.0;
        aKnots.ChangeAt(aKnot + aDegree) = 1.0;
      }
      NCollection_Array1<double> aPoles(aDegree + 1);
      for (size_t aPole = 0; aPole < aPoles.Size(); ++aPole)
      {
        aPoles.ChangeAt(aPole) = anOrigin + 2.0 * static_cast<double>(aPole);
      }
      BSplCLib::Bohm(0.25, aDegree, aDegree, aKnots.ChangeAt(0), 1, aPoles.ChangeAt(0));
      EXPECT_EQ(aPoles.At(0), anOrigin + 0.5 * aDegree);
      EXPECT_EQ(aPoles.At(1), 2.0 * aDegree);
      for (size_t aDerivative = 2; aDerivative < aPoles.Size(); ++aDerivative)
      {
        EXPECT_EQ(aPoles.At(aDerivative), 0.0);
      }
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, AllDerivativesOfHighDegreePolynomial)
{
  constexpr size_t           aDegree    = 8;
  constexpr size_t           aDimension = 27;
  NCollection_Array1<double> aKnots(2 * aDegree);
  for (size_t aKnot = 0; aKnot < aDegree; ++aKnot)
  {
    aKnots.ChangeAt(aKnot)           = 0.0;
    aKnots.ChangeAt(aKnot + aDegree) = 1.0;
  }
  NCollection_Array1<double> aPoles((aDegree + 1) * aDimension);
  for (size_t aSample = 0; aSample <= 1000; ++aSample)
  {
    const double aParameter = static_cast<double>(aSample) / 1000.0;
    aPoles.Init(0.0);
    for (size_t aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
    {
      aPoles.ChangeAt(aDegree * aDimension + aCoordinate) = static_cast<double>(aCoordinate + 1);
    }
    NCollection_Array1<double> aValue = aPoles;
    BSplCLib::Eval(aParameter, aDegree, aKnots.ChangeAt(0), aDimension, aValue.ChangeAt(0));
    NCollection_Array1<double> aPosition = aPoles;
    BSplCLib::Bohm(aParameter, aDegree, 0, aKnots.ChangeAt(0), aDimension, aPosition.ChangeAt(0));
    for (size_t aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
    {
      const double anExpected =
        static_cast<double>(aCoordinate + 1) * std::pow(aParameter, aDegree);
      EXPECT_NEAR(aValue.At(aCoordinate), anExpected, 1.e-12 * std::max(1.0, std::abs(anExpected)));
      EXPECT_NEAR(aPosition.At(aCoordinate),
                  anExpected,
                  1.e-12 * std::max(1.0, std::abs(anExpected)));
    }
    BSplCLib::Bohm(aParameter,
                   aDegree,
                   aDegree,
                   aKnots.ChangeAt(0),
                   aDimension,
                   aPoles.ChangeAt(0));
    double aFactor = 1.0;
    for (size_t aDerivative = 0; aDerivative <= aDegree; ++aDerivative)
    {
      const double aPower = std::pow(aParameter, static_cast<int>(aDegree - aDerivative));
      for (size_t aCoordinate = 0; aCoordinate < aDimension; ++aCoordinate)
      {
        const double anExpected = static_cast<double>(aCoordinate + 1) * aFactor * aPower;
        EXPECT_NEAR(aPoles.At(aDerivative * aDimension + aCoordinate),
                    anExpected,
                    1.e-12 * std::max(1.0, std::abs(anExpected)));
      }
      aFactor *= static_cast<double>(aDegree - aDerivative);
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, AllDerivativesReconstructNonClampedSpan)
{
  constexpr double aCoordinateScale = 1.e6;
  for (const int aDegree : {3, 8, 15, BSplCLib::MaxDegree()})
  {
    NCollection_Array1<double> aKnots(2 * aDegree);
    for (size_t i = 0; i < aKnots.Size(); ++i)
    {
      const double aValue = static_cast<double>(i + 1) / (2 * aDegree);
      aKnots.ChangeAt(i)  = aValue * aValue;
    }
    const double aFirst = aKnots.At(aDegree - 1);
    const double aSpan  = aKnots.At(aDegree) - aFirst;
    for (const size_t aDimension : {size_t{1}, size_t{3}, size_t{4}, size_t{64}})
    {
      SCOPED_TRACE(aDegree);
      SCOPED_TRACE(aDimension);
      NCollection_Array1<double> aPoles(size_t(aDegree + 1) * aDimension);
      NCollection_Array1<double> aJet(aPoles.Size()), aReference(aPoles.Size());
      for (size_t i = 0; i < aPoles.Size(); ++i)
      {
        aPoles.ChangeAt(i) = aCoordinateScale * std::sin(static_cast<double>(i + 1));
      }
      for (const double anAnchor : {0.25, 0.75})
      {
        const double aCenter = aFirst + anAnchor * aSpan;
        std::copy(aPoles.cbegin(), aPoles.cend(), aJet.begin());
        BSplCLib::Bohm(aCenter,
                       aDegree,
                       aDegree,
                       aKnots.ChangeAt(0),
                       static_cast<int>(aDimension),
                       aJet.ChangeAt(0));
        double aFactorial = 1.0;
        for (int anOrder = 1; anOrder <= aDegree; ++anOrder)
        {
          aFactorial *= anOrder;
          for (size_t i = 0; i < aDimension; ++i)
          {
            aJet.ChangeAt(size_t(anOrder) * aDimension + i) /= aFactorial;
          }
        }
        for (const double aFraction : {0.0, 0.125, 0.5, 0.875, 1.0})
        {
          const double aParameter = aFirst + aFraction * aSpan;
          const double aDelta     = aParameter - aCenter;
          std::copy(aPoles.cbegin(), aPoles.cend(), aReference.begin());
          BSplCLib::Eval(aParameter,
                         aDegree,
                         aKnots.ChangeAt(0),
                         static_cast<int>(aDimension),
                         aReference.ChangeAt(0));
          for (size_t i = 0; i < aDimension; ++i)
          {
            double aValue = aJet.At(size_t(aDegree) * aDimension + i);
            for (int anOrder = aDegree; anOrder > 0; --anOrder)
            {
              aValue = aValue * aDelta + aJet.At(size_t(anOrder - 1) * aDimension + i);
            }
            EXPECT_NEAR(aValue, aReference.At(i), Precision::Confusion());
          }
        }
      }
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, BasisInitializesAllDerivativeRows)
{
  double                           aKnotData[] = {0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0};
  const NCollection_Array1<double> aKnots(aKnotData[0], 1, 8);
  MathUtils_Matrix                 aBasis(1, 4, 1, 4, std::nan(""));
  int                              aFirst = 0;
  ASSERT_EQ(BSplCLib::EvalBsplineBasis(3, 4, aKnots, 0.25, aFirst, aBasis.ChangeArray2()), 0);
  for (size_t aDerivative = 0; aDerivative < 4; ++aDerivative)
  {
    double aSum = 0.0;
    for (size_t aPole = 0; aPole < 4; ++aPole)
    {
      const double aValue = aBasis(static_cast<int>(aDerivative) + 1, static_cast<int>(aPole) + 1);
      ASSERT_TRUE(std::isfinite(aValue));
      aSum += aValue;
    }
    EXPECT_NEAR(aSum, aDerivative == 0 ? 1.0 : 0.0, 1.e-12);
  }
}

//==================================================================================================

TEST(BSplCLibTest, InterpolationRemainsFiniteNearMaximumCoordinates)
{
  for (const int aDegree : {1, 3, 8, BSplCLib::MaxDegree()})
  {
    NCollection_Array1<double> aKnots(2 * aDegree);
    for (size_t aKnot = 0; aKnot < static_cast<size_t>(aDegree); ++aKnot)
    {
      aKnots.ChangeAt(aKnot)           = 0.0;
      aKnots.ChangeAt(aKnot + aDegree) = 1.0;
    }
    for (size_t aSample = 0; aSample <= 1002; ++aSample)
    {
      const double               aParameter = aSample == 1001   ? 1.e-16
                                              : aSample == 1002 ? std::nextafter(1.0, 0.0)
                                                                : static_cast<double>(aSample) / 1000.0;
      NCollection_Array1<double> aPoles(aDegree + 1);
      aPoles.Init(RealLast());
      aPoles.ChangeAt(0) = 0.0;
      BSplCLib::Eval(aParameter, aDegree, aKnots.ChangeAt(0), 1, aPoles.ChangeAt(0));
      EXPECT_TRUE(std::isfinite(aPoles.At(0))) << aDegree << ": " << aParameter;
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, AllDerivativesRetainContributionsBelowBasisExponentRange)
{
  constexpr size_t           aDegree    = BSplCLib::MaxDegree();
  constexpr double           aParameter = 1.e-16;
  constexpr double           aLastPole  = 1.e280;
  NCollection_Array1<double> aKnots(2 * aDegree);
  for (size_t aKnot = 0; aKnot < aDegree; ++aKnot)
  {
    aKnots.ChangeAt(aKnot)           = 0.0;
    aKnots.ChangeAt(aKnot + aDegree) = 1.0;
  }
  NCollection_Array1<double> aPoles(aDegree + 1);
  aPoles.Init(0.0);
  aPoles.ChangeAt(aDegree)          = aLastPole;
  NCollection_Array1<double> aValue = aPoles;
  BSplCLib::Eval(aParameter, aDegree, aKnots.ChangeAt(0), 1, aValue.ChangeAt(0));
  BSplCLib::Bohm(aParameter, aDegree, aDegree, aKnots.ChangeAt(0), 1, aPoles.ChangeAt(0));
  // The basis weight underflows in double, but the coordinate and derivatives are finite.
  double aFactor = aLastPole;
  for (size_t aDerivative = 0; aDerivative <= aDegree; ++aDerivative)
  {
    // Scale the coordinate before its small parameter factors to keep finite contributions.
    double anExpected = aFactor;
    for (size_t aPower = aDerivative; aPower < aDegree; ++aPower)
    {
      anExpected *= aParameter;
    }
    EXPECT_NEAR(aPoles.At(aDerivative), anExpected, 1.e-13 * std::abs(anExpected));
    if (aDerivative == 0)
    {
      EXPECT_NEAR(aValue.At(0), anExpected, 1.e-13 * std::abs(anExpected));
    }
    aFactor *= static_cast<double>(aDegree - aDerivative);
  }
}

//==================================================================================================

TEST(BSplCLibTest, RationalScalarDerivativesAreTranslationInvariant)
{
  checkRationalDerivativeTranslation<double, double, 1>();
}

//==================================================================================================

TEST(BSplCLibTest, Rational2dDerivativesAreTranslationInvariant)
{
  checkRationalDerivativeTranslation<gp_Pnt2d, gp_Vec2d, 2>();
}

//==================================================================================================

TEST(BSplCLibTest, Rational3dDerivativesAreTranslationInvariant)
{
  checkRationalDerivativeTranslation<gp_Pnt, gp_Vec, 3>();
}

//==================================================================================================

TEST(BSplCLibTest, RationalEvaluationPreservesCommonWeightScale)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 2);
  aPoles.ChangeAt(0) = gp_Pnt(4.0, 3.0, 0.0);
  aPoles.ChangeAt(1) = gp_Pnt(8.0, 3.0, 0.0);
  NCollection_Array1<double> aWeights(1, 2), aKnots(1, 2);
  NCollection_Array1<int>    aMults(1, 2);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 1.0;
  aMults.Init(2);
  for (const double aScale :
       {1.0, 1.0e308, 1.0e-300, 2.0 * std::numeric_limits<double>::denorm_min()})
  {
    aWeights.ChangeAt(0) = aScale;
    aWeights.ChangeAt(1) = 0.5 * aScale;
    gp_Pnt aPoint;
    gp_Vec aD1;
    BSplCLib::D0(.5, 0, 1, false, aPoles, &aWeights, aKnots, &aMults, aPoint);
    EXPECT_NEAR(aPoint.X(), 16.0 / 3.0, 1.0e-14);
    EXPECT_EQ(aPoint.Y(), 3.0);
    BSplCLib::D1(.5, 0, 1, false, aPoles, &aWeights, aKnots, &aMults, aPoint, aD1);
    EXPECT_NEAR(aPoint.X(), 16.0 / 3.0, 1.0e-14);
    EXPECT_NEAR(aD1.X(), 32.0 / 9.0, 1.0e-14);
    EXPECT_EQ(aD1.Y(), 0.0);
  }
}

//==================================================================================================

TEST(BSplCLibTest, FlatKnotsEmptyEndSpansContinueNearestNonemptySpan)
{
  constexpr int                    aDegree    = 3;
  const NCollection_Array1<double> aFlatKnots = emptyEndSpanFlatKnots();

  for (const double aParameter :
       {1.0, 2.5, std::nextafter(3.0, 0.0), 3.0, 3.5, 4.0, 4.5, 5.0, std::nextafter(5.0, 6.0), 7.5})
  {
    const int anExpectedSpan = aParameter < 4.0 ? 6 : 7;
    double    aNewParameter  = 0.0;
    EXPECT_EQ(locateFlatKnotSpan(aFlatKnots, aDegree, false, aParameter, 0, aNewParameter),
              anExpectedSpan)
      << "U=" << aParameter;
    EXPECT_EQ(aNewParameter, aParameter);

    // An empty span hint must give the same result as a fresh search.
    for (const int aHint : {4, 5, 8, 9, anExpectedSpan})
    {
      EXPECT_EQ(locateFlatKnotSpan(aFlatKnots, aDegree, false, aParameter, aHint, aNewParameter),
                anExpectedSpan)
        << "U=" << aParameter << " hint=" << aHint;
    }
  }

  // The cache stays valid for further extrapolation on the same end span, at both ends.
  BSplCLib_CacheParams aCacheParams(aDegree, false, aFlatKnots);
  EXPECT_EQ(aCacheParams.SpanIndexMin, 6);
  EXPECT_EQ(aCacheParams.SpanIndexMax, 7);
  double aCacheParameter = 2.0;
  aCacheParams.LocateParameter(aCacheParameter, aFlatKnots);
  EXPECT_EQ(aCacheParams.SpanIndex, 6);
  EXPECT_EQ(aCacheParams.SpanStart, 3.0);
  EXPECT_EQ(aCacheParams.SpanLength, 1.0);
  EXPECT_TRUE(aCacheParams.IsCacheValid(1.0));
  EXPECT_FALSE(aCacheParams.IsCacheValid(4.5));
  aCacheParameter = 6.0;
  aCacheParams.LocateParameter(aCacheParameter, aFlatKnots);
  EXPECT_EQ(aCacheParams.SpanIndex, 7);
  EXPECT_EQ(aCacheParams.SpanStart, 4.0);
  EXPECT_EQ(aCacheParams.SpanLength, 1.0);
  EXPECT_TRUE(aCacheParams.IsCacheValid(7.5));
  EXPECT_FALSE(aCacheParams.IsCacheValid(3.5));
}

TEST(BSplCLibTest, FlatKnotsEmptyHintAtC0KnotMatchesFreshSearch)
{
  // Degree 3 Bezier pieces joined at the C0 knot 1: flat knots 0 0 0 0 1 1 1 2 2 2 2.
  constexpr int                    aDegree   = 3;
  const double                     aValues[] = {0., 0., 0., 0., 1., 1., 1., 2., 2., 2., 2.};
  const NCollection_Array1<double> aFlatKnots(aValues[0], 1, static_cast<int>(std::size(aValues)));

  for (const double aParameter : {0.0, 0.5, 1.0, 1.5, 2.0})
  {
    double    aNewParameter = 0.0;
    const int aFreshSpan =
      locateFlatKnotSpan(aFlatKnots, aDegree, false, aParameter, 0, aNewParameter);
    EXPECT_EQ(aFreshSpan, aParameter < 1.0 ? 4 : 7) << "U=" << aParameter;
    for (const int aHint : {5, 6})
    {
      EXPECT_EQ(locateFlatKnotSpan(aFlatKnots, aDegree, false, aParameter, aHint, aNewParameter),
                aFreshSpan)
        << "U=" << aParameter << " hint=" << aHint;
    }
  }

  // An explicit nonempty span on the left side of the knot is kept (left derivative).
  double aNewParameter = 0.0;
  EXPECT_EQ(locateFlatKnotSpan(aFlatKnots, aDegree, false, 1.0, 4, aNewParameter), 4);
}

TEST(BSplCLibTest, FlatKnotsPeriodicExplicitLastSpanKeepsSeamSide)
{
  // Degree 1 periodic curve with period 2: flat knots -1 0 1 2 3, domain [0, 2]
  // (flat indices 2 .. 4). X rises on [0, 1] and falls on [1, 2].
  constexpr int                    aDegree   = 1;
  const double                     aValues[] = {-1., 0., 1., 2., 3.};
  const NCollection_Array1<double> aFlatKnots(aValues[0], 1, static_cast<int>(std::size(aValues)));
  NCollection_Array1<gp_Pnt>       aPoles(1, 2);
  aPoles(1) = gp_Pnt(0., 0., 0.);
  aPoles(2) = gp_Pnt(1., 0., 0.);

  // The explicit last span selects the right side of the seam U = 2.
  gp_Pnt aPoint;
  gp_Vec aD1;
  BSplCLib::D1(2.0, 4, aDegree, true, aPoles, nullptr, aFlatKnots, nullptr, aPoint, aD1);
  EXPECT_NEAR(aPoint.X(), 0.0, 1.0e-12);
  EXPECT_NEAR(aD1.X(), 1.0, 1.0e-12);

  // A parameter after the period wraps into the domain.
  for (const double aParameter : {2.5, 4.5, -1.5})
  {
    double    aNewParameter = 0.0;
    const int aSpan = locateFlatKnotSpan(aFlatKnots, aDegree, true, aParameter, 0, aNewParameter);
    EXPECT_NEAR(aNewParameter, 0.5, 1.0e-12) << "U=" << aParameter;
    MathUtils_Matrix aBasis(1, 2, 1, 2);
    int              aFirst = 0;
    ASSERT_EQ(
      BSplCLib::EvalBsplineBasis(1, 2, aFlatKnots, aParameter, aFirst, aBasis.ChangeArray2(), true),
      0);
    EXPECT_DOUBLE_EQ(aBasis(1, 1), 0.5);
    EXPECT_DOUBLE_EQ(aBasis(1, 2), 0.5);
    EXPECT_EQ(aSpan, 2) << "U=" << aParameter;
    BSplCLib::D1(aParameter, 0, aDegree, true, aPoles, nullptr, aFlatKnots, nullptr, aPoint, aD1);
    EXPECT_NEAR(aPoint.X(), 0.5, 1.0e-12) << "U=" << aParameter;
    EXPECT_NEAR(aD1.X(), 1.0, 1.0e-12) << "U=" << aParameter;
  }
}

TEST(BSplCLibTest, EvalBsplineBasis_ArrayBounds_LargerArrayAndWrongLowerBound)
{
  const double                     aKnotData[] = {0.0, 0.0, 0.0, 1.0, 2.0, 2.0, 2.0};
  const NCollection_Array1<double> aKnots(aKnotData[0], 1, 7);
  NCollection_Array2<double>       anExact(1, 2, 1, 3);
  NCollection_Array2<double>       aLarge(1, 5, 1, 6);
  aLarge.Init(-7.0);
  int aFirst = 0, aFirstOfLarge = 0;
  ASSERT_EQ(BSplCLib::EvalBsplineBasis(1, 3, aKnots, 1.25, aFirst, anExact), 0);
  ASSERT_EQ(BSplCLib::EvalBsplineBasis(1, 3, aKnots, 1.25, aFirstOfLarge, aLarge), 0);
  EXPECT_EQ(aFirst, aFirstOfLarge);
  for (int aRow = 1; aRow <= 5; ++aRow)
  {
    for (int aCol = 1; aCol <= 6; ++aCol)
    {
      EXPECT_EQ(aLarge(aRow, aCol), aRow <= 2 && aCol <= 3 ? anExact(aRow, aCol) : -7.0);
    }
  }

  NCollection_Array2<double> aZeroBased(0, 1, 0, 2);
  NCollection_Array2<double> aRowsFromTwo(2, 3, 1, 3);
  NCollection_Array2<double> aNarrow(1, 2, 1, 2);
  EXPECT_EQ(BSplCLib::EvalBsplineBasis(1, 3, aKnots, 1.25, aFirst, aZeroBased), 1);
  EXPECT_EQ(BSplCLib::EvalBsplineBasis(1, 3, aKnots, 1.25, aFirst, aRowsFromTwo), 1);
  EXPECT_EQ(BSplCLib::EvalBsplineBasis(1, 3, aKnots, 1.25, aFirst, aNarrow), 1);
}

TEST(BSplCLibTest, BandedSystem_ArrayBounds_DimensionsAreExact)
{
  const double                     aKnotData[]  = {0.0, 0.0, 0.0, 1.0, 2.0, 2.0, 2.0};
  const double                     aParamData[] = {0.0, 0.5, 1.5, 2.0};
  const NCollection_Array1<double> aKnots(aKnotData[0], 1, 7);
  const NCollection_Array1<double> aParams(aParamData[0], 1, 4);
  NCollection_Array1<int>          anOrders(1, 4);
  anOrders.Init(0);
  NCollection_Array2<double> aMatrix(1, 4, 1, 5);
  int                        anUpper = 0, aLower = 0, aPivot = 0;
  ASSERT_EQ(BSplCLib::BuildBSpMatrix(aParams, anOrders, aKnots, 2, aMatrix, anUpper, aLower), 0);
  ASSERT_EQ(anUpper, 2);
  ASSERT_EQ(aLower, 2);

  NCollection_Array2<double> aWide(1, 4, 1, 6);
  NCollection_Array2<double> aHigh(1, 5, 1, 5);
  NCollection_Array2<double> aZeroBased(0, 3, 0, 4);
  EXPECT_EQ(BSplCLib::BuildBSpMatrix(aParams, anOrders, aKnots, 2, aWide, anUpper, aLower), 1);
  EXPECT_EQ(BSplCLib::BuildBSpMatrix(aParams, anOrders, aKnots, 2, aHigh, anUpper, aLower), 1);
  EXPECT_EQ(BSplCLib::BuildBSpMatrix(aParams, anOrders, aKnots, 2, aZeroBased, anUpper, aLower), 1);

  ASSERT_EQ(BSplCLib::FactorBandedMatrix(aMatrix, anUpper, aLower, aPivot), 0);
  // A pole of curve C(t) = t * t is product of two neighbouring inner knots.
  double aPoles[] = {0.0, 0.25, 2.25, 4.0};
  EXPECT_EQ(BSplCLib::SolveBandedSystem(aWide, anUpper, aLower, 1, aPoles[0]), 1);
  EXPECT_EQ(BSplCLib::SolveBandedSystem(aZeroBased, anUpper, aLower, 1, aPoles[0]), 1);
  ASSERT_EQ(BSplCLib::SolveBandedSystem(aMatrix, anUpper, aLower, 1, aPoles[0]), 0);
  const double anExpected[] = {0.0, 0.0, 2.0, 4.0};
  for (size_t aPole = 0; aPole < 4; ++aPole)
  {
    EXPECT_NEAR(aPoles[aPole], anExpected[aPole], 1.0e-14);
  }
}

TEST(BSplCLibTest, FlatKnotsReversedDomainKeepsPlainLocation)
{
  // A cubic with two poles: flat knots 0 0 0 1 1 1 give the reversed domain indices
  // first = 4 > last = 3. Location keeps the previous span and cache bounds.
  constexpr int                    aDegree   = 3;
  const double                     aValues[] = {0., 0., 0., 1., 1., 1.};
  const NCollection_Array1<double> aFlatKnots(aValues[0], 1, static_cast<int>(std::size(aValues)));
  for (const double aParameter : {-0.5, 0.0, 0.5, 1.0, 1.5})
  {
    double aNewParameter = 0.0;
    EXPECT_EQ(locateFlatKnotSpan(aFlatKnots, aDegree, false, aParameter, 0, aNewParameter), 3)
      << "U=" << aParameter;
  }
  const BSplCLib_CacheParams aCacheParams(aDegree, false, aFlatKnots);
  EXPECT_EQ(aCacheParams.SpanIndexMin, 4);
  EXPECT_EQ(aCacheParams.SpanIndexMax, 2);
}

TEST(BSplCLibTest, FlatKnotsNonperiodicLastHintUsesDomainSpan)
{
  // Degree 1, flat knots 0 1 2 3 4: domain [1, 3] (flat indices 2 .. 4). Span 4 = [3, 4]
  // lies after the domain, so the hint 4 is replaced and U = 3.5 continues span 3.
  constexpr int                    aDegree   = 1;
  const double                     aValues[] = {0., 1., 2., 3., 4.};
  const NCollection_Array1<double> aFlatKnots(aValues[0], 1, static_cast<int>(std::size(aValues)));
  NCollection_Array1<gp_Pnt>       aPoles(1, 3);
  aPoles(1) = gp_Pnt(0., 0., 0.);
  aPoles(2) = gp_Pnt(1., 0., 0.);
  aPoles(3) = gp_Pnt(3., 0., 0.);

  double aNewParameter = 0.0;
  EXPECT_EQ(locateFlatKnotSpan(aFlatKnots, aDegree, false, 3.5, 4, aNewParameter), 3);
  EXPECT_EQ(locateFlatKnotSpan(aFlatKnots, aDegree, false, 3.5, 3, aNewParameter), 3);

  gp_Pnt aPoint;
  BSplCLib::D0(3.5, 4, aDegree, false, aPoles, nullptr, aFlatKnots, nullptr, aPoint);
  EXPECT_NEAR(aPoint.X(), 4.0, 1.0e-12);
}

TEST(BSplCLibTest, EvalBsplineBasis_AutomaticSideExtrapolatesOverEmptyEndSpans)
{
  // Use the polynomial on the nearest nonempty span as the reference for extrapolation.
  // The reference uses zero-based span indices 4 and 5.
  constexpr int                    aDegree   = 3;
  constexpr int                    anOrder   = aDegree + 1;
  constexpr int                    aNbDers   = 2;
  const double                     aValues[] = {0., 1., 2., 3., 3., 4., 5., 5., 6., 7., 8.};
  const NCollection_Array1<double> aFlatKnots(aValues[0], 1, static_cast<int>(std::size(aValues)));
  for (const double aParameter : {2.5, 3.0, 3.5, 4.0, 5.0, 6.5})
  {
    const int                                                  aSpan = aParameter < 4.0 ? 4 : 5;
    const std::array<std::array<double, anOrder>, aNbDers + 1> aReference =
      spanBasisDerivatives<aDegree, aNbDers>(aValues, aSpan, aParameter);
    MathUtils_Matrix aBasis(1, aNbDers + 1, 1, anOrder);
    int              aFirst = 0;
    ASSERT_EQ(BSplCLib::EvalBsplineBasis(aNbDers,
                                         anOrder,
                                         aFlatKnots,
                                         aParameter,
                                         aFirst,
                                         aBasis.ChangeArray2(),
                                         false),
              0)
      << "U=" << aParameter;
    EXPECT_EQ(aFirst, aSpan - aDegree + 1) << "U=" << aParameter;
    for (int aRow = 0; aRow <= aNbDers; ++aRow)
    {
      for (int aCol = 0; aCol < anOrder; ++aCol)
      {
        EXPECT_NEAR(aBasis(aRow + 1, aCol + 1), aReference[aRow][aCol], 1.0e-12)
          << "U=" << aParameter << " derivative=" << aRow << " function=" << aCol;
      }
    }
  }
}

TEST(BSplCLibTest, ZeroToleranceIntervalsEndAtInteriorKnot)
{
  const double                     aValues[] = {0., 1., 2.};
  const int                        aCounts[] = {3, 2, 3};
  const NCollection_Array1<double> aKnots(aValues[0], 1, 3);
  const NCollection_Array1<int>    aMults(aCounts[0], 1, 3);
  NCollection_Array1<double>       anIntervals;
  EXPECT_EQ(BSplCLib::Intervals(aKnots, aMults, 2, false, 1, 0., 1., 0., &anIntervals), 1);
  ASSERT_EQ(anIntervals.Size(), 2u);
  EXPECT_EQ(anIntervals.At(0), 0.);
  EXPECT_EQ(anIntervals.At(1), 1.);
}

TEST(BSplCLibTest, ZeroTolerancePeriodicIntervalsEndAtUpperBound)
{
  const double                     aValues[] = {0.036827094413739998, 19.0, 38.054981240056001};
  const int                        aCounts[] = {10, 9, 10};
  const NCollection_Array1<double> aKnots(aValues[0], 1, 3);
  const NCollection_Array1<int>    aMults(aCounts[0], 1, 3);
  NCollection_Array1<double>       anIntervals;
  EXPECT_EQ(
    BSplCLib::Intervals(aKnots, aMults, 10, true, 1, aValues[0], aValues[2], 0.0, &anIntervals),
    1);
  ASSERT_EQ(anIntervals.Size(), 2u);
  EXPECT_EQ(anIntervals.At(0), aValues[0]);
  EXPECT_EQ(anIntervals.At(1), aValues[2]);
}

TEST(BSplCLibTest, PeriodicIntervals_EndUlpsFromSeam_NoDegenerateInterval)
{
  // Periodic quadratic with breaks at 0, 1, 2 and period 3.
  const double                     aValues[] = {0.0, 1.0, 2.0, 3.0};
  const int                        aCounts[] = {2, 2, 2, 2};
  const NCollection_Array1<double> aKnots(aValues[0], 1, 4);
  const NCollection_Array1<int>    aMults(aCounts[0], 1, 4);
  double                           aBefore = 0.0;
  double                           anAfter = 0.0;
  for (int anUlp = 0; anUlp < 4; ++anUlp)
  {
    aBefore = std::nextafter(aBefore, -1.0);
    anAfter = std::nextafter(anAfter, 1.0);
  }

  // The start is below the seam only by values that a period shift cannot represent.
  NCollection_Array1<double> anIntervals;
  ASSERT_EQ(BSplCLib::Intervals(aKnots, aMults, 2, true, 1, aBefore, 3.0, 0.0, &anIntervals), 3);
  EXPECT_EQ(anIntervals.At(0), aBefore);
  EXPECT_EQ(anIntervals.At(1), 1.0);
  EXPECT_EQ(anIntervals.At(2), 2.0);
  EXPECT_EQ(anIntervals.At(3), 3.0);

  // The end is above the seam only by values that a period shift cannot represent.
  NCollection_Array1<double> aTrailing;
  ASSERT_EQ(BSplCLib::Intervals(aKnots, aMults, 2, true, 1, -3.0, anAfter, 0.0, &aTrailing), 3);
  EXPECT_EQ(aTrailing.At(0), -3.0);
  EXPECT_EQ(aTrailing.At(1), -2.0);
  EXPECT_EQ(aTrailing.At(2), -1.0);
  EXPECT_EQ(aTrailing.At(3), anAfter);

  // A distinguishable offset keeps its own interval.
  EXPECT_EQ(BSplCLib::Intervals(aKnots, aMults, 2, true, 1, -0.5, 3.0, 0.0, nullptr), 4);
}

//==================================================================================================

TEST(BSplCLibTest, RequestedBohmDerivativesOfElevatedCubic)
{
  constexpr int                   aDegree = 12;
  std::array<double, 2 * aDegree> aKnots  = {};
  std::fill(aKnots.begin() + aDegree, aKnots.end(), 1.0);
  // These Bernstein coefficients represent n(n-1)(n-2) * u^3.
  constexpr double aScale = aDegree * (aDegree - 1) * (aDegree - 2);
  for (int anOrder : {0, 1, 2, 3, 7, aDegree})
  {
    std::array<double, aDegree + 1> aPoles;
    for (int i = 0; i <= aDegree; ++i)
    {
      aPoles[i] = i * (i - 1) * (i - 2);
    }
    BSplCLib::Bohm(0.25, aDegree, anOrder, aKnots[0], 1, aPoles[0]);
    const double anExpected[] = {aScale / 64.0, 3.0 * aScale / 16.0, 1.5 * aScale, 6.0 * aScale};
    for (int i = 0; i <= anOrder; ++i)
    {
      EXPECT_DOUBLE_EQ(aPoles[i], i < 4 ? anExpected[i] : 0.0) << "order=" << anOrder << " i=" << i;
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, IntervalsFilterOnlyInteriorBreaks)
{
  constexpr int              aDegree = 3;
  NCollection_Array1<double> aKnots(1, 7);
  NCollection_Array1<int>    aMults(1, 7);
  for (size_t i = 0; i < aKnots.Size(); ++i)
  {
    aKnots.ChangeAt(i) = static_cast<double>(i);
  }
  aMults.Init(1);
  aMults.ChangeAt(0) = aMults.ChangeAt(6) = aDegree + 1;
  aMults.ChangeAt(2)                      = 2;
  aMults.ChangeAt(3)                      = aDegree;

  NCollection_Array1<double> aResult(-2, 5);
  const auto                 aCheck = [&](int         theContinuity,
                          double      theFirst,
                          double      theLast,
                          double      theTolerance,
                          const auto& theExpected) {
    aResult.Init(-1);
    const int aCount = BSplCLib::Intervals(aKnots,
                                           aMults,
                                           aDegree,
                                           false,
                                           theContinuity,
                                           theFirst,
                                           theLast,
                                           theTolerance,
                                           nullptr);
    ASSERT_EQ(aCount + 1, theExpected.size());
    ASSERT_EQ(BSplCLib::Intervals(aKnots,
                                  aMults,
                                  aDegree,
                                  false,
                                  theContinuity,
                                  theFirst,
                                  theLast,
                                  theTolerance,
                                  &aResult),
              aCount);
    for (size_t i = 0; i < theExpected.size(); ++i)
    {
      EXPECT_EQ(aResult.At(i), theExpected[i]);
    }
    EXPECT_EQ(aResult.At(theExpected.size()), -1);
  };
  aCheck(0, 0, 6, 0, std::array{0., 6.});
  aCheck(1, 0, 6, 0, std::array{0., 3., 6.});
  aCheck(2, 1, 5, 0, std::array{1., 2., 3., 5.});
  aCheck(3, 2, 5, 0, std::array{2., 3., 4., 5.});
  aCheck(3, 1.75, 3.25, 0.25, std::array{1.75, 2., 3., 3.25});
  // A single break near both ends cannot consume the whole trim.
  aCheck(1, 2.875, 3.125, 0.25, std::array{2.875, 3.125});
  const double aBefore = std::nextafter(3.0, 2.0);
  const double anAfter = std::nextafter(3.0, 4.0);
  aCheck(1, aBefore, anAfter, 0, std::array{aBefore, 3., anAfter});
}

//==================================================================================================

TEST(BSplCLibTest, IntervalsPeriodicImagesKeepSeamsAndDeclaredBounds)
{
  constexpr int              aDegree = 2;
  NCollection_Array1<double> aKnots(-2, 2);
  NCollection_Array1<int>    aMults(3, 7);
  for (size_t i = 0; i < aKnots.Size(); ++i)
  {
    aKnots.ChangeAt(i) = static_cast<double>(i);
  }
  aMults.Init(1);
  aMults.ChangeAt(2) = aDegree;
  constexpr std::array       anExpected{-2., 0., 2., 4., 6., 8., 10., 12., 13.};
  NCollection_Array1<double> aResult(0, static_cast<int>(anExpected.size()) - 1);
  const int                  aCount = BSplCLib::Intervals(aKnots,
                                         aMults,
                                         aDegree,
                                         true,
                                         1,
                                         anExpected.front(),
                                         anExpected.back(),
                                         0,
                                         nullptr);
  ASSERT_EQ(aCount + 1, anExpected.size());
  ASSERT_EQ(BSplCLib::Intervals(aKnots,
                                aMults,
                                aDegree,
                                true,
                                1,
                                anExpected.front(),
                                anExpected.back(),
                                0,
                                &aResult),
            aCount);
  for (size_t i = 0; i < anExpected.size(); ++i)
  {
    EXPECT_EQ(aResult.At(i), anExpected[i]);
  }
  EXPECT_EQ(BSplCLib::Intervals(aKnots, aMults, aDegree, true, 1, 0, 4, 0, &aResult), 2);
  EXPECT_EQ(aResult.At(0), 0);
  EXPECT_EQ(aResult.At(1), 2);
  EXPECT_EQ(aResult.At(2), 4);
}

//==================================================================================================

TEST(BSplCLibTest, IntervalsPreserveNativePeriodicEndAfterRounding)
{
  NCollection_Array1<double> aKnots(1, 3);
  aKnots.ChangeAt(0) = -2.0;
  aKnots.ChangeAt(1) = 0.0;
  aKnots.ChangeAt(2) = 0.8;
  NCollection_Array1<int> aMults(1, 3);
  aMults.Init(1);
  // The reconstructed seam is below the stored upper knot.
  ASSERT_LT(aKnots.First() + (aKnots.Last() - aKnots.First()), aKnots.Last());
  NCollection_Array1<double> aResult(1, 3);
  ASSERT_EQ(
    BSplCLib::Intervals(aKnots, aMults, 1, true, 1, aKnots.First(), aKnots.Last(), 0.0, &aResult),
    2);
  EXPECT_EQ(aResult.First(), aKnots.First());
  EXPECT_EQ(aResult.At(1), 0.0);
  EXPECT_EQ(aResult.Last(), aKnots.Last());
}

//==================================================================================================

TEST(BSplCLibTest, IntervalsMergeCoincidentPeriodicImages)
{
  NCollection_Array1<double> aKnots(1, 3);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 1.e-12;
  aKnots.ChangeAt(2) = 1.0;
  NCollection_Array1<int> aMults(1, 3);
  aMults.Init(1);
  constexpr double aFirst = 1000000.0;
  ASSERT_EQ(aFirst + aKnots.At(1), aFirst);
  for (const int aTurns : {2, 4})
  {
    const double aLast = aFirst + aTurns;
    ASSERT_EQ(BSplCLib::Intervals(aKnots, aMults, 1, true, 1, aFirst, aLast, 0, nullptr), aTurns);
    NCollection_Array1<double> aResult(0, aTurns);
    ASSERT_EQ(BSplCLib::Intervals(aKnots, aMults, 1, true, 1, aFirst, aLast, 0, &aResult), aTurns);
    for (size_t i = 0; i < aResult.Size(); ++i)
    {
      EXPECT_EQ(aResult.At(i), aFirst + static_cast<double>(i));
    }
  }
}

//==================================================================================================

TEST(BSplCLibTest, PeriodicIntervalCountRejectsUnrepresentableBoundaryCount)
{
  const double                     aValues[] = {0.0, 0.5, 1.0};
  const int                        aCounts[] = {1, 1, 1};
  const NCollection_Array1<double> aKnots(aValues[0], 1, 3);
  const NCollection_Array1<int>    aMults(aCounts[0], 1, 3);
  EXPECT_EQ(BSplCLib::Intervals(aKnots, aMults, 1, true, 1, 0.0, 10.0, 0.0, nullptr), 20);
  // Two breaks per unit period give more boundaries than a signed int index can address.
  const double anEnd = static_cast<double>(std::numeric_limits<int>::max()) * 0.5;
  EXPECT_THROW(BSplCLib::Intervals(aKnots, aMults, 1, true, 1, 0.0, anEnd, 0.0, nullptr),
               Standard_OutOfRange);
}

//==================================================================================================

TEST(BSplCLibTest, IncreaseDegree_PeriodicUnequalEndExtensions_PreservesCurveAndWeights)
{
  for (const bool aReverse : {false, true})
  {
    for (const bool aRational : {false, true})
    {
      for (const double aScale : {1e-6, 1.0, 1e6})
      {
        SCOPED_TRACE(::testing::Message() << aReverse << ", " << aRational << ", " << aScale);
        NCollection_Array1<gp_Pnt2d> aPoles(4);
        aPoles.ChangeAt(0) = gp_Pnt2d(0.2, -1.0);
        aPoles.ChangeAt(1) = gp_Pnt2d(1.0, 0.3);
        aPoles.ChangeAt(2) = gp_Pnt2d(2.0, -0.7);
        aPoles.ChangeAt(3) = gp_Pnt2d(-0.6, 1.4);
        NCollection_Array1<double> aWeights(4);
        aWeights.ChangeAt(0) = 1.0;
        aWeights.ChangeAt(1) = 2.0;
        aWeights.ChangeAt(2) = 0.7;
        aWeights.ChangeAt(3) = 1.3;
        NCollection_Array1<double> aKnots(4);
        NCollection_Array1<int>    aMults(4);
        aMults.Init(1);
        aMults.ChangeAt(aReverse ? 1 : 2) = 2;
        for (size_t anIndex = 0; anIndex < aKnots.Size(); ++anIndex)
        {
          aKnots.ChangeAt(anIndex) = aScale * static_cast<double>(anIndex);
        }
        NCollection_Array1<gp_Pnt2d> aNewPoles(10);
        NCollection_Array1<double>   aNewWeights(10), aNewKnots(4);
        NCollection_Array1<int>      aNewMults(4);
        BSplCLib::IncreaseDegree(2,
                                 4,
                                 true,
                                 aPoles,
                                 aRational ? &aWeights : nullptr,
                                 aKnots,
                                 aMults,
                                 aNewPoles,
                                 aRational ? &aNewWeights : nullptr,
                                 aNewKnots,
                                 aNewMults);
        for (size_t anIndex = 0; anIndex < aKnots.Size(); ++anIndex)
        {
          EXPECT_EQ(aNewKnots.At(anIndex), aKnots.At(anIndex));
          EXPECT_EQ(aNewMults.At(anIndex), aMults.At(anIndex) + 2);
        }
        constexpr size_t aSampleCount = 32;
        for (size_t anIndex = 0; anIndex < aSampleCount + aKnots.Size(); ++anIndex)
        {
          const double aParameter =
            anIndex < aSampleCount
              ? aKnots.At(3) * static_cast<double>(anIndex) / static_cast<double>(aSampleCount - 1)
              : aKnots.At(anIndex - aSampleCount);
          gp_Pnt2d aSourcePoint, aResultPoint;
          // Hint outside declared knot bounds requests parameter localization.
          BSplCLib::D0(aParameter,
                       aKnots.Lower() - 1,
                       2,
                       true,
                       aPoles,
                       aRational ? &aWeights : nullptr,
                       aKnots,
                       &aMults,
                       aSourcePoint);
          BSplCLib::D0(aParameter,
                       aNewKnots.Lower() - 1,
                       4,
                       true,
                       aNewPoles,
                       aRational ? &aNewWeights : nullptr,
                       aNewKnots,
                       &aNewMults,
                       aResultPoint);
          for (const gp_Pnt2d* aPoint : {&aSourcePoint, &aResultPoint})
          {
            ASSERT_GE(aPoint->X(), -.6 - 1e-12);
            ASSERT_LE(aPoint->X(), 2. + 1e-12);
            ASSERT_GE(aPoint->Y(), -1. - 1e-12);
            ASSERT_LE(aPoint->Y(), 1.4 + 1e-12);
          }
          EXPECT_LE(aSourcePoint.Distance(aResultPoint), 1e-12);
        }
        EXPECT_EQ(aMults.At(0), 1);
        EXPECT_EQ(aMults.At(3), 1);
        EXPECT_EQ(aWeights.At(1), 2.0);
      }
    }
  }
}
