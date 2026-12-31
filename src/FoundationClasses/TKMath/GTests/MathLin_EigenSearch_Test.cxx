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

#include <gtest/gtest.h>

#include <MathLin_EigenSearch.hxx>
#include <MathLin_Jacobi.hxx>

#include <MathUtils_Matrix.hxx>
#include <Precision.hxx>
#include <MathUtils_Vector.hxx>
#include <NCollection_LinearVector.hxx>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <random>

namespace
{
constexpr double THE_EIGEN_TOL       = 1.0e-10;
constexpr double THE_RESIDUAL_TOL    = 1.0e-10;
constexpr double THE_ORTHOGONAL_TOL  = 1.0e-10;
constexpr double THE_NORMALIZED_TOL  = 1.0e-10;
constexpr int    THE_RANDOM_NB_CASES = 120;

MathUtils_Matrix BuildSymmetricTridiagonal(const MathUtils_Vector& theDiag,
                                           const MathUtils_Vector& theSubdiag)
{
  const size_t     aN = theDiag.Size();
  MathUtils_Matrix aM(aN, aN, 0.0);
  for (size_t i = 0; i < aN; ++i)
  {
    aM.ChangeAt(i, i) = theDiag.At(i);
  }
  for (size_t i = 1; i < aN; ++i)
  {
    const double aE       = theSubdiag.At(i - 1);
    aM.ChangeAt(i, i - 1) = aE;
    aM.ChangeAt(i - 1, i) = aE;
  }
  return aM;
}

NCollection_LinearVector<double> SortedValues(const MathUtils_Vector& theValues)
{
  NCollection_LinearVector<double> aValues(theValues.Size());
  for (size_t i = 0; i < theValues.Size(); ++i)
  {
    aValues.Append(theValues.At(i));
  }
  std::sort(aValues.begin(), aValues.end());
  return aValues;
}

NCollection_LinearVector<double> SortedEigenValues(const MathUtils::EigenResult& theResult)
{
  return theResult.EigenValues.has_value() ? SortedValues(*theResult.EigenValues)
                                           : NCollection_LinearVector<double>();
}

double VectorNorm2(const MathUtils_Vector& theVec)
{
  double aNorm2 = 0.0;
  for (size_t i = 0; i < theVec.Size(); ++i)
  {
    aNorm2 += theVec.At(i) * theVec.At(i);
  }
  return std::sqrt(aNorm2);
}

double PairResidualInfinity(const MathUtils_Matrix& theMatrix,
                            double                  theLambda,
                            const MathUtils_Vector& theVector)
{
  const size_t aN   = theMatrix.RowSize();
  double       aMax = 0.0;
  for (size_t i = 0; i < aN; ++i)
  {
    double aAx = 0.0;
    for (size_t j = 0; j < aN; ++j)
    {
      aAx += theMatrix.At(i, j) * theVector.At(j);
    }
    const double aRes = std::abs(aAx - theLambda * theVector.At(i));
    if (aRes > aMax)
    {
      aMax = aRes;
    }
  }
  return aMax;
}

double DotProduct(const MathUtils_Vector& theV1, const MathUtils_Vector& theV2)
{
  const size_t aN   = theV1.Size();
  double       aDot = 0.0;
  for (size_t i = 0; i < aN; ++i)
  {
    aDot += theV1.At(i) * theV2.At(i);
  }
  return aDot;
}

MathUtils_Vector MakeVector(std::initializer_list<double> theValues)
{
  MathUtils_Vector aVec(theValues.size());
  size_t           anIndex = 0;
  for (const double aValue : theValues)
  {
    aVec.ChangeAt(anIndex++) = aValue;
  }
  return aVec;
}

//! Checks max|T*v - lambda*v| <= tolerance for every computed eigenpair.
void ExpectEigenPairs(const MathUtils::EigenResult& theResult,
                      const MathUtils_Vector&       theDiag,
                      const MathUtils_Vector&       theSubdiag,
                      double                        theTolerance)
{
  ASSERT_TRUE(theResult.EigenValues.has_value());
  ASSERT_TRUE(theResult.EigenVectors.has_value());
  ASSERT_EQ(theResult.EigenValues->Size(), theDiag.Size());
  const MathUtils_Matrix aMatrix = BuildSymmetricTridiagonal(theDiag, theSubdiag);
  for (size_t i = 0; i < theResult.EigenValues->Size(); ++i)
  {
    const MathUtils_Vector aVec = MathLin::GetEigenVector(theResult, i).value();
    EXPECT_LE(PairResidualInfinity(aMatrix, theResult.EigenValues->At(i), aVec), theTolerance)
      << "pair=" << i;
  }
}

void ExpectUnitVectors(const MathUtils::EigenResult& theResult, double theTolerance)
{
  for (size_t i = 0; i < theResult.EigenValues->Size(); ++i)
  {
    EXPECT_NEAR(VectorNorm2(MathLin::GetEigenVector(theResult, i).value()), 1.0, theTolerance)
      << "pair=" << i;
  }
}

void ExpectOrthogonalVectors(const MathUtils::EigenResult& theResult, double theTolerance)
{
  for (size_t i = 0; i < theResult.EigenValues->Size(); ++i)
  {
    const MathUtils_Vector aVecI = MathLin::GetEigenVector(theResult, i).value();
    for (size_t j = i + 1; j < theResult.EigenValues->Size(); ++j)
    {
      EXPECT_NEAR(DotProduct(aVecI, MathLin::GetEigenVector(theResult, j).value()),
                  0.0,
                  theTolerance)
        << "pairs=" << i << "," << j;
    }
  }
}

//! Compares sorted eigenvalues with those of Jacobi method on dense matrix.
void ExpectSameAsJacobi(const MathUtils::EigenResult& theResult,
                        const MathUtils_Vector&       theDiag,
                        const MathUtils_Vector&       theSubdiag,
                        double                        theTolerance)
{
  const MathUtils::EigenResult aJacobi =
    MathLin::Jacobi(BuildSymmetricTridiagonal(theDiag, theSubdiag), false);
  ASSERT_TRUE(aJacobi.IsDone());

  const NCollection_LinearVector<double> aReference = SortedValues(*aJacobi.EigenValues);
  const NCollection_LinearVector<double> aValues    = SortedEigenValues(theResult);
  ASSERT_EQ(aValues.Size(), aReference.Size());
  for (size_t i = 0; i < aValues.Size(); ++i)
  {
    EXPECT_NEAR(aValues[i], aReference[i], theTolerance) << "value=" << i;
  }
}

} // namespace

TEST(MathLin_EigenSearch_Test, CoexistsWithJacobiInDangerousIncludeOrder)
{
  MathUtils_Vector aDiag(size_t{2}, 0.0);
  MathUtils_Vector aSubdiag(size_t{1}, 0.5);
  aDiag[0] = 1.0;
  aDiag[1] = 2.0;

  const MathUtils::EigenResult aTridiagonal = MathLin::EigenTridiagonal(aDiag, aSubdiag);

  MathUtils_Matrix aSymmetric(2, 2, 0.0);
  aSymmetric.ChangeAt(0, 0)            = 1.0;
  aSymmetric.ChangeAt(0, 1)            = 0.5;
  aSymmetric.ChangeAt(1, 0)            = 0.5;
  aSymmetric.ChangeAt(1, 1)            = 2.0;
  const MathUtils::EigenResult aJacobi = MathLin::Jacobi(aSymmetric);

  EXPECT_TRUE(aTridiagonal.IsDone());
  EXPECT_TRUE(aJacobi.IsDone());
}

TEST(MathLin_EigenSearch_Test, AcceptsDocumentedSubdiagonalShape)
{
  MathUtils_Vector             aDiag(size_t{3}, 2.0);
  MathUtils_Vector             aSubdiag(size_t{2}, 1.0);
  const MathUtils::EigenResult aResult = MathLin::EigenTridiagonal(aDiag, aSubdiag);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.EigenValues->Size(), 3u);
  EXPECT_EQ(aResult.EigenValues->Size(), 3u);
  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  EXPECT_NEAR(aValues[0], 2.0 - std::sqrt(2.0), THE_EIGEN_TOL);
  EXPECT_NEAR(aValues[1], 2.0, THE_EIGEN_TOL);
  EXPECT_NEAR(aValues[2], 2.0 + std::sqrt(2.0), THE_EIGEN_TOL);
}

TEST(MathLin_EigenSearch_Test, LargeFiniteDiagonalDoesNotDeflateCoupling)
{
  constexpr double aMagnitude = std::numeric_limits<double>::max() / 2.0;
  MathUtils_Vector aDiag(size_t{2}, aMagnitude);
  MathUtils_Vector aSubdiag(size_t{1}, aMagnitude / 4.0);

  const MathUtils::EigenResult aResult = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 2u);
  EXPECT_NEAR(aValues[0] / aMagnitude, 0.75, 1.0e-12);
  EXPECT_NEAR(aValues[1] / aMagnitude, 1.25, 1.0e-12);
}

TEST(MathLin_EigenSearch_Test, InputAndIterationStatuses)
{
  MathUtils_Vector             aOne(size_t{1}, 7.0);
  MathUtils_Vector             anEmpty(size_t{0});
  const MathUtils::EigenResult aSingle = MathLin::EigenTridiagonal(aOne, anEmpty);
  ASSERT_TRUE(aSingle.IsDone());
  EXPECT_DOUBLE_EQ(aSingle.EigenValues->At(0), 7.0);

  MathUtils_Vector aWrong(size_t{2}, 0.0);
  EXPECT_EQ(MathLin::EigenTridiagonal(aOne, aWrong).Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(MathLin::EigenTridiagonal(aOne, aOne).Status, MathUtils::Status::InvalidInput);
  EXPECT_EQ(MathLin::EigenTridiagonal(aOne, anEmpty, 0).Status, MathUtils::Status::InvalidInput);

  MathUtils_Vector aDiag(size_t{4}, 2.0);
  MathUtils_Vector aSubdiag(size_t{3}, 1.0);
  EXPECT_EQ(MathLin::EigenTridiagonal(aDiag, aSubdiag, 1).Status, MathUtils::Status::MaxIterations);
}

TEST(MathLin_EigenSearch_Test, EigenPairs_3x3)
{
  const MathUtils_Vector       aDiag    = MakeVector({4.0, 4.0, 4.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0, 1.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 3u);
  EXPECT_NEAR(aValues[0], 4.0 - std::sqrt(2.0), THE_EIGEN_TOL);
  EXPECT_NEAR(aValues[1], 4.0, THE_EIGEN_TOL);
  EXPECT_NEAR(aValues[2], 4.0 + std::sqrt(2.0), THE_EIGEN_TOL);

  ExpectEigenPairs(aResult, aDiag, aSubdiag, THE_RESIDUAL_TOL);
  ExpectUnitVectors(aResult, THE_NORMALIZED_TOL);
  ExpectOrthogonalVectors(aResult, THE_ORTHOGONAL_TOL);
}

TEST(MathLin_EigenSearch_Test, HandlesNonOneLowerBounds)
{
  MathUtils_Vector aDiag(-2, 2);
  MathUtils_Vector aSubdiag(-2, 1);
  aDiag(-2)    = 1.0;
  aDiag(-1)    = 3.0;
  aDiag(0)     = -2.0;
  aDiag(1)     = 5.0;
  aDiag(2)     = 4.0;
  aSubdiag(-2) = 0.3;
  aSubdiag(-1) = -0.2;
  aSubdiag(0)  = 0.7;
  aSubdiag(1)  = -1.1;

  const MathUtils::EigenResult aResult = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectSameAsJacobi(aResult, aDiag, aSubdiag, THE_EIGEN_TOL);
}

TEST(MathLin_EigenSearch_Test, RandomAgreesWithJacobiAndOrthogonality)
{
  std::mt19937                           aGen(123456u);
  std::uniform_int_distribution<int>     aDimDist(2, 32);
  std::uniform_real_distribution<double> aValDist(-100.0, 100.0);

  for (int aCase = 0; aCase < THE_RANDOM_NB_CASES; ++aCase)
  {
    SCOPED_TRACE(aCase);
    const int aN = aDimDist(aGen);

    MathUtils_Vector aDiag(static_cast<size_t>(aN));
    MathUtils_Vector aSubdiag(static_cast<size_t>(aN - 1));
    for (size_t i = 0; i < aDiag.Size(); ++i)
    {
      aDiag.ChangeAt(i) = aValDist(aGen);
      if (i > 0)
      {
        aSubdiag.ChangeAt(i - 1) = aValDist(aGen);
      }
    }

    const MathUtils::EigenResult aResult = MathLin::EigenTridiagonal(aDiag, aSubdiag);
    ASSERT_TRUE(aResult.IsDone());

    ExpectSameAsJacobi(aResult, aDiag, aSubdiag, THE_EIGEN_TOL);
    ExpectEigenPairs(aResult, aDiag, aSubdiag, THE_RESIDUAL_TOL);
    ExpectUnitVectors(aResult, THE_NORMALIZED_TOL);
    ExpectOrthogonalVectors(aResult, THE_ORTHOGONAL_TOL);
  }
}

TEST(MathLin_EigenSearch_Test, SingleElementEigenVector)
{
  const MathUtils_Vector       aDiag    = MakeVector({5.0});
  const MathUtils_Vector       aSubdiag = MakeVector({});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.EigenValues->Size(), 1u);
  EXPECT_NEAR(aResult.EigenValues->At(0), 5.0, Precision::Confusion());

  const std::optional<MathUtils_Vector> aVec = MathLin::GetEigenVector(aResult, 0);
  ASSERT_TRUE(aVec.has_value());
  ASSERT_EQ(aVec->Size(), 1u);
  EXPECT_NEAR(aVec->At(0), 1.0, Precision::Confusion());
}

TEST(MathLin_EigenSearch_Test, GetEigenVector_MissingVectorHasNoValue)
{
  const MathUtils::EigenResult aFailed =
    MathLin::EigenTridiagonal(MakeVector({1.0, 2.0}), MakeVector({0.0, 0.0, 0.0, 0.0}));
  ASSERT_FALSE(aFailed.IsDone());
  EXPECT_FALSE(MathLin::GetEigenVector(aFailed, 0).has_value());

  const MathUtils::EigenResult aResult =
    MathLin::EigenTridiagonal(MakeVector({1.0, 2.0}), MakeVector({0.5}));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_TRUE(MathLin::GetEigenVector(aResult, 1).has_value());
  EXPECT_FALSE(MathLin::GetEigenVector(aResult, 2).has_value());
}

TEST(MathLin_EigenSearch_Test, EigenPairs_2x2)
{
  const MathUtils_Vector       aDiag    = MakeVector({2.0, 3.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 2u);
  EXPECT_NEAR(aValues[0], 2.5 - 0.5 * std::sqrt(5.0), 1.0e-10);
  EXPECT_NEAR(aValues[1], 2.5 + 0.5 * std::sqrt(5.0), 1.0e-10);

  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-10);
  ExpectUnitVectors(aResult, 1.0e-10);
  ExpectOrthogonalVectors(aResult, 1.0e-10);
}

TEST(MathLin_EigenSearch_Test, Diagonal_4x4)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, 2.0, 3.0, 4.0});
  const MathUtils_Vector       aSubdiag = MakeVector({0.0, 0.0, 0.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 4u);
  EXPECT_NEAR(aValues[0], 1.0, Precision::Confusion());
  EXPECT_NEAR(aValues[1], 2.0, Precision::Confusion());
  EXPECT_NEAR(aValues[2], 3.0, Precision::Confusion());
  EXPECT_NEAR(aValues[3], 4.0, Precision::Confusion());
}

TEST(MathLin_EigenSearch_Test, Identity_3x3)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, 1.0, 1.0});
  const MathUtils_Vector       aSubdiag = MakeVector({0.0, 0.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 3u);
  EXPECT_NEAR(aValues[0], 1.0, Precision::Confusion());
  EXPECT_NEAR(aValues[1], 1.0, Precision::Confusion());
  EXPECT_NEAR(aValues[2], 1.0, Precision::Confusion());
}

TEST(MathLin_EigenSearch_Test, NegativeEigenvalue)
{
  const MathUtils_Vector       aDiag    = MakeVector({-1.0, -1.0});
  const MathUtils_Vector       aSubdiag = MakeVector({2.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 2u);
  EXPECT_NEAR(aValues[0], -3.0, 1.0e-10);
  EXPECT_NEAR(aValues[1], 1.0, 1.0e-10);

  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-10);
}

TEST(MathLin_EigenSearch_Test, SecondDifference_5x5)
{
  const MathUtils_Vector       aDiag    = MakeVector({2.0, 2.0, 2.0, 2.0, 2.0});
  const MathUtils_Vector       aSubdiag = MakeVector({-1.0, -1.0, -1.0, -1.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);
  ExpectUnitVectors(aResult, 1.0e-9);

  for (size_t i = 0; i < 5; ++i)
  {
    EXPECT_GE(aResult.EigenValues->At(i), 0.0);
    EXPECT_LE(aResult.EigenValues->At(i), 4.0);
  }
}

TEST(MathLin_EigenSearch_Test, SmallSubdiagonalElements)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, 2.0, 3.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0e-14, 1.0e-14});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 3u);
  EXPECT_NEAR(aValues[0], 1.0, 1.0e-10);
  EXPECT_NEAR(aValues[1], 2.0, 1.0e-10);
  EXPECT_NEAR(aValues[2], 3.0, 1.0e-10);
}

TEST(MathLin_EigenSearch_Test, ZeroDiagonalElements)
{
  const MathUtils_Vector       aDiag    = MakeVector({0.0, 0.0, 0.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0, 1.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 3u);
  EXPECT_NEAR(aValues[0], -std::sqrt(2.0), 1.0e-10);
  EXPECT_NEAR(aValues[1], 0.0, 1.0e-10);
  EXPECT_NEAR(aValues[2], std::sqrt(2.0), 1.0e-10);
}

TEST(MathLin_EigenSearch_Test, LargeDiagonalElements)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0e6, 2.0e6, 3.0e6});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0e3, 2.0e3});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-6);
  ExpectUnitVectors(aResult, 1.0e-10);
}

TEST(MathLin_EigenSearch_Test, AlternatingDiagonal)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, -1.0, 1.0, -1.0});
  const MathUtils_Vector       aSubdiag = MakeVector({0.5, -0.5, 0.5});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-10);
}

TEST(MathLin_EigenSearch_Test, RepeatedEigenvalues)
{
  const MathUtils_Vector       aDiag    = MakeVector({2.0, 2.0, 2.0, 2.0});
  const MathUtils_Vector       aSubdiag = MakeVector({0.0, 0.0, 0.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 4u);
  EXPECT_NEAR(aValues[0], 2.0, Precision::Confusion());
  EXPECT_NEAR(aValues[1], 2.0, Precision::Confusion());
  EXPECT_NEAR(aValues[2], 2.0, Precision::Confusion());
  EXPECT_NEAR(aValues[3], 2.0, Precision::Confusion());
}

TEST(MathLin_EigenSearch_Test, VerySmallElements)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0e-10, 2.0e-10, 3.0e-10});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0e-11, 2.0e-11});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-18);
  ExpectUnitVectors(aResult, 1.0e-12);
}

TEST(MathLin_EigenSearch_Test, AlternatingSignSubdiagonal)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, 2.0, 3.0, 4.0, 5.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0, -2.0, 1.0, -2.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);
  ExpectOrthogonalVectors(aResult, 1.0e-9);
}

TEST(MathLin_EigenSearch_Test, WilkinsonMatrix)
{
  const MathUtils_Vector       aDiag    = MakeVector({2.0, 1.0, 0.0, 1.0, 2.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0, 1.0, 1.0, 1.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);
  ExpectUnitVectors(aResult, 1.0e-9);
}

TEST(MathLin_EigenSearch_Test, MixedSignDiagonal)
{
  const MathUtils_Vector       aDiag    = MakeVector({-2.0, 1.0, -1.0, 3.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.5, 0.8, -0.6});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);

  double anEigenSum = 0.0;
  for (size_t i = 0; i < 4; ++i)
  {
    anEigenSum += aResult.EigenValues->At(i);
  }
  EXPECT_NEAR(anEigenSum, -2.0 + 1.0 - 1.0 + 3.0, 1.0e-9);
}

TEST(MathLin_EigenSearch_Test, GradedDiagonal_8x8)
{
  MathUtils_Vector aDiag(size_t{8});
  MathUtils_Vector aSubdiag(size_t{7});
  for (int i = 1; i <= 8; ++i)
  {
    aDiag(i - 1) = static_cast<double>(i * i);
    if (i > 1)
    {
      aSubdiag(i - 2) = (i % 3 == 0 ? -1.0 : 1.0) * std::sqrt(static_cast<double>(i));
    }
  }

  const MathUtils::EigenResult aResult = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-8);
  ExpectUnitVectors(aResult, 1.0e-8);
  ExpectOrthogonalVectors(aResult, 1.0e-8);
}

TEST(MathLin_EigenSearch_Test, RationalEntries)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0 / 3.0, 2.0 / 3.0, 1.0, 4.0 / 3.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0 / 6.0, 1.0 / 4.0, 1.0 / 5.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-12);
  ExpectUnitVectors(aResult, 1.0e-12);
}

TEST(MathLin_EigenSearch_Test, NearDegenerateEigenvalues)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, 1.0 + 1.0e-8, 1.0 + 2.0e-8});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0e-10, 1.0e-10});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 3u);
  EXPECT_NEAR(aValues[0], 1.0, 1.0e-11);
  EXPECT_NEAR(aValues[1], 1.0 + 1.0e-8, 1.0e-11);
  EXPECT_NEAR(aValues[2], 1.0 + 2.0e-8, 1.0e-11);

  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);
}

TEST(MathLin_EigenSearch_Test, NegligibleCouplingsOfLargeDiagonal)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0e6, 2.0e6, 3.0e6, 4.0e6});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0e-15, 2.0e-15, 3.0e-15});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 4u);
  EXPECT_NEAR(aValues[0], 1.0e6, 1.0e-8);
  EXPECT_NEAR(aValues[1], 2.0e6, 1.0e-8);
  EXPECT_NEAR(aValues[2], 3.0e6, 1.0e-8);
  EXPECT_NEAR(aValues[3], 4.0e6, 1.0e-8);
}

TEST(MathLin_EigenSearch_Test, ZeroCouplingsSplitMatrix)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, 4.0, 9.0, 16.0, 25.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0, 0.0, 2.0, 0.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-12);
}

TEST(MathLin_EigenSearch_Test, StrongCouplings_6x6)
{
  const MathUtils_Vector aDiag = MakeVector({1 * 0.1, 2 * 0.1, 3 * 0.1, 4 * 0.1, 5 * 0.1, 6 * 0.1});
  const MathUtils_Vector aSubdiag      = MakeVector({0.99, 0.99, 0.99, 0.99, 0.99});
  const MathUtils::EigenResult aResult = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);
}

TEST(MathLin_EigenSearch_Test, ExtremeMagnitudesStayFinite)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0e-100, 1.0e100, 1.0e-50});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0e-75, 1.0e75});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());

  for (size_t i = 0; i < 3; ++i)
  {
    EXPECT_TRUE(std::isfinite(aResult.EigenValues->At(i)));
    for (size_t j = 0; j < 3; ++j)
    {
      EXPECT_TRUE(std::isfinite(aResult.EigenVectors->At(i, j)));
    }
  }
}

TEST(MathLin_EigenSearch_Test, CloseDiagonalWithSmallCoupling)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, 2.0, 1.0000001});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0, 0.0000001});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-10);
}

TEST(MathLin_EigenSearch_Test, TinyCouplingsWithZeroDiagonal)
{
  const MathUtils_Vector       aDiag    = MakeVector({0.0, 0.0, 1.0, 1.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1.0e-16, 1.0e-16, 0.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-12);
}

TEST(MathLin_EigenSearch_Test, AllEntriesEqual_5x5)
{
  const MathUtils_Vector       aDiag    = MakeVector({42.0, 42.0, 42.0, 42.0, 42.0});
  const MathUtils_Vector       aSubdiag = MakeVector({42.0, 42.0, 42.0, 42.0});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);
}

TEST(MathLin_EigenSearch_Test, IncreasingSubdiagonal)
{
  const MathUtils_Vector       aDiag    = MakeVector({1.0, 1.0, 1.0, 1.0, 1.0, 1.0});
  const MathUtils_Vector       aSubdiag = MakeVector({1 * 0.1, 2 * 0.1, 3 * 0.1, 4 * 0.1, 5 * 0.1});
  const MathUtils::EigenResult aResult  = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-10);
  ExpectUnitVectors(aResult, 1.0e-10);
  ExpectOrthogonalVectors(aResult, 1.0e-10);
}

TEST(MathLin_EigenSearch_Test, CouplingsAtMachinePrecisionDeflate)
{
  constexpr double       anEpsilon = std::numeric_limits<double>::epsilon();
  constexpr double       aCoupling = 1.0e8 * anEpsilon;
  const MathUtils_Vector aDiag     = MakeVector({1.0e8, 2.0e8, 3.0e8});
  const MathUtils_Vector aSubdiag  = MakeVector({aCoupling, aCoupling * 0.5});

  // Both couplings are below epsilon times larger adjacent diagonal element.
  const MathUtils::EigenResult aResult = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-6);

  const NCollection_LinearVector<double> aValues = SortedEigenValues(aResult);
  ASSERT_EQ(aValues.Size(), 3u);
  EXPECT_NEAR(aValues[0], 1.0e8, 2.5e-7);
  EXPECT_NEAR(aValues[1], 2.0e8, 2.5e-7);
  EXPECT_NEAR(aValues[2], 3.0e8, 2.5e-7);
}

TEST(MathLin_EigenSearch_Test, DeflationBoundaryAtMixedScales)
{
  // Every coupling is one tenth of epsilon times sum of adjacent diagonal elements.
  constexpr double       anEpsilon = std::numeric_limits<double>::epsilon();
  const MathUtils_Vector aDiag     = MakeVector({1.0, 1000.0, 1.0e-6, 1.0e6});
  const MathUtils_Vector aSubdiag  = MakeVector({(1.0 + 1000.0) * anEpsilon * 0.1,
                                                 (1000.0 + 1.0e-6) * anEpsilon * 0.1,
                                                 (1.0e-6 + 1.0e6) * anEpsilon * 0.1});

  const MathUtils::EigenResult aResult = MathLin::EigenTridiagonal(aDiag, aSubdiag);
  ASSERT_TRUE(aResult.IsDone());
  ExpectEigenPairs(aResult, aDiag, aSubdiag, 1.0e-9);
  for (size_t i = 0; i < 4; ++i)
  {
    EXPECT_TRUE(std::isfinite(aResult.EigenValues->At(i)));
  }
}
