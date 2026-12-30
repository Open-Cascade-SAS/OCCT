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
#include <BSplCLib_Cache.hxx>
#include <BSplCLib_CacheParams.hxx>

#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>

#include <NCollection_Array1.hxx>
#include <Standard_Integer.hxx>
#include <Standard_Real.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
constexpr double THE_TOLERANCE = 1e-10;
}

//==================================================================================================

TEST(BSplCLib_CacheParamsTest, InteriorParameterRemainsInLocatedSpan)
{
  for (const double aStart : {-1.0, -1.e16})
  {
    SCOPED_TRACE(aStart);
    const double                     aKnotData[] = {aStart, aStart, 1.0, 2.0, 2.0};
    const NCollection_Array1<double> aKnots(aKnotData[0], 1, 5);
    BSplCLib_CacheParams             aParams(1, false, aKnots);
    const double                     aBeforeKnot = std::nextafter(1.0, 0.0);
    double                           aParameter  = aBeforeKnot;
    aParams.LocateParameter(aParameter, aKnots);

    ASSERT_EQ(aParams.SpanIndex, aParams.SpanIndexMin);
    EXPECT_TRUE(aParams.IsCacheValid(aBeforeKnot));
    EXPECT_FALSE(aParams.IsCacheValid(1.0));

    aParameter = 1.0;
    aParams.LocateParameter(aParameter, aKnots);
    ASSERT_EQ(aParams.SpanIndex, aParams.SpanIndexMax);
    EXPECT_TRUE(aParams.IsCacheValid(1.0));
    EXPECT_FALSE(aParams.IsCacheValid(aBeforeKnot));
  }
}

//=================================================================================================
// Test fixture for BSplCLib_Cache tests
//=================================================================================================

class BSplCLib_CacheTest : public ::testing::Test
{
protected:
  void SetUp() override {}

  //! Creates flat knots array from knots and multiplicities
  void createFlatKnots(const NCollection_Array1<double>& theKnots,
                       const NCollection_Array1<int>&    theMults,
                       NCollection_Array1<double>&       theFlatKnots) const
  {
    int aFlatIndex = theFlatKnots.Lower();
    for (int i = theKnots.Lower(); i <= theKnots.Upper(); ++i)
    {
      for (int j = 0; j < theMults(i); ++j)
      {
        theFlatKnots(aFlatIndex++) = theKnots(i);
      }
    }
  }
};

//=================================================================================================
// Non-rational 3D curve tests
//=================================================================================================

TEST_F(BSplCLib_CacheTest, D0_NonRationalCurve3D)
{
  // Create a cubic Bezier curve
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 2, 0);
  aPoles(3) = gp_Pnt(2, 2, 0);
  aPoles(4) = gp_Pnt(3, 0, 0);

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 4;
  aMults(2) = 4;

  NCollection_Array1<double> aFlatKnots(1, 8);
  createFlatKnots(aKnots, aMults, aFlatKnots);

  const int aDegree = 3;

  // Create cache
  occ::handle<BSplCLib_Cache> aCache =
    new BSplCLib_Cache(aDegree, false, aFlatKnots, aPoles, nullptr);
  aCache->BuildCache(0.5, aFlatKnots, aPoles, nullptr);

  // Test at several parameter values
  for (double u = 0.0; u <= 1.0; u += 0.1)
  {
    gp_Pnt aCachePnt, aDirectPnt;

    // Cached evaluation
    if (!aCache->IsCacheValid(u))
    {
      aCache->BuildCache(u, aFlatKnots, aPoles, nullptr);
    }
    aCache->D0(u, aCachePnt);

    // Direct evaluation using BSplCLib::D0
    BSplCLib::D0(u, 0, aDegree, false, aPoles, nullptr, aKnots, &aMults, aDirectPnt);

    // Compare
    EXPECT_NEAR(aCachePnt.X(), aDirectPnt.X(), THE_TOLERANCE) << "D0 X mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Y(), aDirectPnt.Y(), THE_TOLERANCE) << "D0 Y mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Z(), aDirectPnt.Z(), THE_TOLERANCE) << "D0 Z mismatch at u=" << u;
  }
}

TEST_F(BSplCLib_CacheTest, D1_NonRationalCurve3D)
{
  // Create a cubic Bezier curve
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 2, 1);
  aPoles(3) = gp_Pnt(2, 2, 1);
  aPoles(4) = gp_Pnt(3, 0, 0);

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 4;
  aMults(2) = 4;

  NCollection_Array1<double> aFlatKnots(1, 8);
  createFlatKnots(aKnots, aMults, aFlatKnots);

  const int aDegree = 3;

  // Create cache
  occ::handle<BSplCLib_Cache> aCache =
    new BSplCLib_Cache(aDegree, false, aFlatKnots, aPoles, nullptr);
  aCache->BuildCache(0.5, aFlatKnots, aPoles, nullptr);

  // Test at several parameter values
  for (double u = 0.0; u <= 1.0; u += 0.1)
  {
    gp_Pnt aCachePnt, aDirectPnt;
    gp_Vec aCacheTan, aDirectTan;

    // Cached evaluation
    if (!aCache->IsCacheValid(u))
    {
      aCache->BuildCache(u, aFlatKnots, aPoles, nullptr);
    }
    aCache->D1(u, aCachePnt, aCacheTan);

    // Direct evaluation using BSplCLib::D1
    BSplCLib::D1(u, 0, aDegree, false, aPoles, nullptr, aKnots, &aMults, aDirectPnt, aDirectTan);

    // Compare point
    EXPECT_NEAR(aCachePnt.X(), aDirectPnt.X(), THE_TOLERANCE) << "D1 point X mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Y(), aDirectPnt.Y(), THE_TOLERANCE) << "D1 point Y mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Z(), aDirectPnt.Z(), THE_TOLERANCE) << "D1 point Z mismatch at u=" << u;

    // Compare tangent
    EXPECT_NEAR(aCacheTan.X(), aDirectTan.X(), THE_TOLERANCE) << "D1 tangent X mismatch at u=" << u;
    EXPECT_NEAR(aCacheTan.Y(), aDirectTan.Y(), THE_TOLERANCE) << "D1 tangent Y mismatch at u=" << u;
    EXPECT_NEAR(aCacheTan.Z(), aDirectTan.Z(), THE_TOLERANCE) << "D1 tangent Z mismatch at u=" << u;
  }
}

TEST_F(BSplCLib_CacheTest, D2_NonRationalCurve3D)
{
  // Create a cubic Bezier curve
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 2, 1);
  aPoles(3) = gp_Pnt(2, 2, 1);
  aPoles(4) = gp_Pnt(3, 0, 0);

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 4;
  aMults(2) = 4;

  NCollection_Array1<double> aFlatKnots(1, 8);
  createFlatKnots(aKnots, aMults, aFlatKnots);

  const int aDegree = 3;

  // Create cache
  occ::handle<BSplCLib_Cache> aCache =
    new BSplCLib_Cache(aDegree, false, aFlatKnots, aPoles, nullptr);
  aCache->BuildCache(0.5, aFlatKnots, aPoles, nullptr);

  // Test at several parameter values
  for (double u = 0.0; u <= 1.0; u += 0.1)
  {
    gp_Pnt aCachePnt, aDirectPnt;
    gp_Vec aCacheTan, aDirectTan;
    gp_Vec aCacheCurv, aDirectCurv;

    // Cached evaluation
    if (!aCache->IsCacheValid(u))
    {
      aCache->BuildCache(u, aFlatKnots, aPoles, nullptr);
    }
    aCache->D2(u, aCachePnt, aCacheTan, aCacheCurv);

    // Direct evaluation using BSplCLib::D2
    BSplCLib::D2(u,
                 0,
                 aDegree,
                 false,
                 aPoles,
                 nullptr,
                 aKnots,
                 &aMults,
                 aDirectPnt,
                 aDirectTan,
                 aDirectCurv);

    // Compare point
    EXPECT_NEAR(aCachePnt.X(), aDirectPnt.X(), THE_TOLERANCE) << "D2 point X mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Y(), aDirectPnt.Y(), THE_TOLERANCE) << "D2 point Y mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Z(), aDirectPnt.Z(), THE_TOLERANCE) << "D2 point Z mismatch at u=" << u;

    // Compare tangent
    EXPECT_NEAR(aCacheTan.X(), aDirectTan.X(), THE_TOLERANCE) << "D2 tangent X mismatch at u=" << u;
    EXPECT_NEAR(aCacheTan.Y(), aDirectTan.Y(), THE_TOLERANCE) << "D2 tangent Y mismatch at u=" << u;
    EXPECT_NEAR(aCacheTan.Z(), aDirectTan.Z(), THE_TOLERANCE) << "D2 tangent Z mismatch at u=" << u;

    // Compare curvature
    EXPECT_NEAR(aCacheCurv.X(), aDirectCurv.X(), THE_TOLERANCE)
      << "D2 curvature X mismatch at u=" << u;
    EXPECT_NEAR(aCacheCurv.Y(), aDirectCurv.Y(), THE_TOLERANCE)
      << "D2 curvature Y mismatch at u=" << u;
    EXPECT_NEAR(aCacheCurv.Z(), aDirectCurv.Z(), THE_TOLERANCE)
      << "D2 curvature Z mismatch at u=" << u;
  }
}

//=================================================================================================
// Rational 3D curve tests
//=================================================================================================

TEST_F(BSplCLib_CacheTest, D0_RationalCurve3D)
{
  // Create a rational quadratic Bezier curve (can represent a circle arc)
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(1, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(0, 1, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 0.707106781186548; // sqrt(2)/2
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  NCollection_Array1<double> aFlatKnots(1, 6);
  createFlatKnots(aKnots, aMults, aFlatKnots);

  const int aDegree = 2;

  // Create cache
  occ::handle<BSplCLib_Cache> aCache =
    new BSplCLib_Cache(aDegree, false, aFlatKnots, aPoles, &aWeights);
  aCache->BuildCache(0.5, aFlatKnots, aPoles, &aWeights);

  // Test at several parameter values
  for (double u = 0.0; u <= 1.0; u += 0.1)
  {
    gp_Pnt aCachePnt, aDirectPnt;

    // Cached evaluation
    if (!aCache->IsCacheValid(u))
    {
      aCache->BuildCache(u, aFlatKnots, aPoles, &aWeights);
    }
    aCache->D0(u, aCachePnt);

    // Direct evaluation using BSplCLib::D0
    BSplCLib::D0(u, 0, aDegree, false, aPoles, &aWeights, aKnots, &aMults, aDirectPnt);

    // Compare
    EXPECT_NEAR(aCachePnt.X(), aDirectPnt.X(), THE_TOLERANCE)
      << "Rational D0 X mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Y(), aDirectPnt.Y(), THE_TOLERANCE)
      << "Rational D0 Y mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Z(), aDirectPnt.Z(), THE_TOLERANCE)
      << "Rational D0 Z mismatch at u=" << u;
  }
}

TEST_F(BSplCLib_CacheTest, D1_RationalCurve3D)
{
  // Create a rational quadratic Bezier curve
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(1, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(0, 1, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 0.707106781186548; // sqrt(2)/2
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  NCollection_Array1<double> aFlatKnots(1, 6);
  createFlatKnots(aKnots, aMults, aFlatKnots);

  const int aDegree = 2;

  // Create cache
  occ::handle<BSplCLib_Cache> aCache =
    new BSplCLib_Cache(aDegree, false, aFlatKnots, aPoles, &aWeights);
  aCache->BuildCache(0.5, aFlatKnots, aPoles, &aWeights);

  // Test at several parameter values
  for (double u = 0.0; u <= 1.0; u += 0.1)
  {
    gp_Pnt aCachePnt, aDirectPnt;
    gp_Vec aCacheTan, aDirectTan;

    // Cached evaluation
    if (!aCache->IsCacheValid(u))
    {
      aCache->BuildCache(u, aFlatKnots, aPoles, &aWeights);
    }
    aCache->D1(u, aCachePnt, aCacheTan);

    // Direct evaluation using BSplCLib::D1
    BSplCLib::D1(u, 0, aDegree, false, aPoles, &aWeights, aKnots, &aMults, aDirectPnt, aDirectTan);

    // Compare point
    EXPECT_NEAR(aCachePnt.X(), aDirectPnt.X(), THE_TOLERANCE)
      << "Rational D1 point X mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Y(), aDirectPnt.Y(), THE_TOLERANCE)
      << "Rational D1 point Y mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Z(), aDirectPnt.Z(), THE_TOLERANCE)
      << "Rational D1 point Z mismatch at u=" << u;

    // Compare tangent
    EXPECT_NEAR(aCacheTan.X(), aDirectTan.X(), THE_TOLERANCE)
      << "Rational D1 tangent X mismatch at u=" << u;
    EXPECT_NEAR(aCacheTan.Y(), aDirectTan.Y(), THE_TOLERANCE)
      << "Rational D1 tangent Y mismatch at u=" << u;
    EXPECT_NEAR(aCacheTan.Z(), aDirectTan.Z(), THE_TOLERANCE)
      << "Rational D1 tangent Z mismatch at u=" << u;
  }
}

TEST_F(BSplCLib_CacheTest, D2_RationalCurve3D)
{
  // Create a rational quadratic Bezier curve
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(1, 0, 0);
  aPoles(2) = gp_Pnt(1, 1, 0);
  aPoles(3) = gp_Pnt(0, 1, 0);

  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = 1.0;
  aWeights(2) = 0.707106781186548; // sqrt(2)/2
  aWeights(3) = 1.0;

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 3;
  aMults(2) = 3;

  NCollection_Array1<double> aFlatKnots(1, 6);
  createFlatKnots(aKnots, aMults, aFlatKnots);

  const int aDegree = 2;

  // Create cache
  occ::handle<BSplCLib_Cache> aCache =
    new BSplCLib_Cache(aDegree, false, aFlatKnots, aPoles, &aWeights);
  aCache->BuildCache(0.5, aFlatKnots, aPoles, &aWeights);

  // Test at several parameter values
  for (double u = 0.0; u <= 1.0; u += 0.1)
  {
    gp_Pnt aCachePnt, aDirectPnt;
    gp_Vec aCacheTan, aDirectTan;
    gp_Vec aCacheCurv, aDirectCurv;

    // Cached evaluation
    if (!aCache->IsCacheValid(u))
    {
      aCache->BuildCache(u, aFlatKnots, aPoles, &aWeights);
    }
    aCache->D2(u, aCachePnt, aCacheTan, aCacheCurv);

    // Direct evaluation using BSplCLib::D2
    BSplCLib::D2(u,
                 0,
                 aDegree,
                 false,
                 aPoles,
                 &aWeights,
                 aKnots,
                 &aMults,
                 aDirectPnt,
                 aDirectTan,
                 aDirectCurv);

    // Compare point
    EXPECT_NEAR(aCachePnt.X(), aDirectPnt.X(), THE_TOLERANCE)
      << "Rational D2 point X mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Y(), aDirectPnt.Y(), THE_TOLERANCE)
      << "Rational D2 point Y mismatch at u=" << u;
    EXPECT_NEAR(aCachePnt.Z(), aDirectPnt.Z(), THE_TOLERANCE)
      << "Rational D2 point Z mismatch at u=" << u;

    // Compare tangent
    EXPECT_NEAR(aCacheTan.X(), aDirectTan.X(), THE_TOLERANCE)
      << "Rational D2 tangent X mismatch at u=" << u;
    EXPECT_NEAR(aCacheTan.Y(), aDirectTan.Y(), THE_TOLERANCE)
      << "Rational D2 tangent Y mismatch at u=" << u;
    EXPECT_NEAR(aCacheTan.Z(), aDirectTan.Z(), THE_TOLERANCE)
      << "Rational D2 tangent Z mismatch at u=" << u;

    // Compare curvature
    EXPECT_NEAR(aCacheCurv.X(), aDirectCurv.X(), THE_TOLERANCE)
      << "Rational D2 curvature X mismatch at u=" << u;
    EXPECT_NEAR(aCacheCurv.Y(), aDirectCurv.Y(), THE_TOLERANCE)
      << "Rational D2 curvature Y mismatch at u=" << u;
    EXPECT_NEAR(aCacheCurv.Z(), aDirectCurv.Z(), THE_TOLERANCE)
      << "Rational D2 curvature Z mismatch at u=" << u;
  }
}

//=================================================================================================
// Test D3 for completeness
//=================================================================================================

TEST_F(BSplCLib_CacheTest, D3_NonRationalCurve3D)
{
  // Create a cubic Bezier curve
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 2, 1);
  aPoles(3) = gp_Pnt(2, 2, 1);
  aPoles(4) = gp_Pnt(3, 0, 0);

  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(1, 2);
  aMults(1) = 4;
  aMults(2) = 4;

  NCollection_Array1<double> aFlatKnots(1, 8);
  createFlatKnots(aKnots, aMults, aFlatKnots);

  const int aDegree = 3;

  // Create cache
  occ::handle<BSplCLib_Cache> aCache =
    new BSplCLib_Cache(aDegree, false, aFlatKnots, aPoles, nullptr);
  aCache->BuildCache(0.5, aFlatKnots, aPoles, nullptr);

  // Test at several parameter values
  for (double u = 0.0; u <= 1.0; u += 0.1)
  {
    gp_Pnt aCachePnt, aDirectPnt;
    gp_Vec aCacheTan, aDirectTan;
    gp_Vec aCacheCurv, aDirectCurv;
    gp_Vec aCacheTors, aDirectTors;

    // Cached evaluation
    if (!aCache->IsCacheValid(u))
    {
      aCache->BuildCache(u, aFlatKnots, aPoles, nullptr);
    }
    aCache->D3(u, aCachePnt, aCacheTan, aCacheCurv, aCacheTors);

    // Direct evaluation using BSplCLib::D3
    BSplCLib::D3(u,
                 0,
                 aDegree,
                 false,
                 aPoles,
                 nullptr,
                 aKnots,
                 &aMults,
                 aDirectPnt,
                 aDirectTan,
                 aDirectCurv,
                 aDirectTors);

    // Compare point
    EXPECT_NEAR(aCachePnt.X(), aDirectPnt.X(), THE_TOLERANCE) << "D3 point X mismatch at u=" << u;

    // Compare tangent
    EXPECT_NEAR(aCacheTan.X(), aDirectTan.X(), THE_TOLERANCE) << "D3 tangent X mismatch at u=" << u;

    // Compare curvature
    EXPECT_NEAR(aCacheCurv.X(), aDirectCurv.X(), THE_TOLERANCE)
      << "D3 curvature X mismatch at u=" << u;

    // Compare torsion
    EXPECT_NEAR(aCacheTors.X(), aDirectTors.X(), THE_TOLERANCE)
      << "D3 torsion X mismatch at u=" << u;
  }
}

TEST_F(BSplCLib_CacheTest, NearRepeatedKnotUsesActualSpan)
{
  constexpr int aDegree = 3;

  NCollection_Array1<gp_Pnt> aPoles(1, 10);
  for (int anIndex = aPoles.Lower(); anIndex <= aPoles.Upper(); ++anIndex)
  {
    const double aValue = static_cast<double>(anIndex);
    aPoles(anIndex)     = gp_Pnt(aValue, std::sin(aValue), aValue * aValue);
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

  occ::handle<BSplCLib_Cache> aCache =
    new BSplCLib_Cache(aDegree, false, aFlatKnots, aPoles, nullptr);
  for (const double aParameter : {std::nextafter(0.5, 0.0), std::nextafter(0.75, 0.0)})
  {
    aCache->BuildCache(aParameter, aFlatKnots, aPoles, nullptr);
    EXPECT_TRUE(aCache->IsCacheValid(aParameter));

    gp_Pnt aPoint, aRefPoint;
    gp_Vec aD1, aD2, aD3, aRefD1, aRefD2, aRefD3;
    aCache->D3(aParameter, aPoint, aD1, aD2, aD3);

    int    aRefSpan  = 0;
    double aRefParam = aParameter;
    BSplCLib::LocateParameter(aDegree, aKnots, &aMults, aParameter, false, aRefSpan, aRefParam);
    if (aRefParam < aKnots.Value(aRefSpan))
    {
      --aRefSpan;
    }
    BSplCLib::D3(aRefParam,
                 aRefSpan,
                 aDegree,
                 false,
                 aPoles,
                 nullptr,
                 aKnots,
                 &aMults,
                 aRefPoint,
                 aRefD1,
                 aRefD2,
                 aRefD3);

    EXPECT_TRUE(aPoint.IsEqual(aRefPoint, THE_TOLERANCE));
    EXPECT_TRUE(aD1.IsEqual(aRefD1, THE_TOLERANCE, THE_TOLERANCE));
    EXPECT_TRUE(aD2.IsEqual(aRefD2, THE_TOLERANCE, THE_TOLERANCE));
    EXPECT_TRUE(aD3.IsEqual(aRefD3, THE_TOLERANCE, THE_TOLERANCE));
  }
}

//=================================================================================================

TEST(BSplCLib_CacheParamsTest, PeriodicNormalizationMatchesLocatedSpan)
{
  constexpr int THE_DEGREE       = 1;
  constexpr int THE_IMAGE_EXTENT = 12;
  const double  aPeriod          = 2.0 * M_PI;
  const double  aKnotValues[]    = {-.5 * aPeriod, 0., .5 * aPeriod, aPeriod, 1.5 * aPeriod};
  const NCollection_Array1<double> aKnots(aKnotValues[0], size_t{5}, true);
  BSplCLib_CacheParams             aPeriodic(THE_DEGREE, true, aKnots);
  BSplCLib_CacheParams             aNonperiodic(THE_DEGREE, false, aKnots);
  ASSERT_NE(aPeriodic.SpanIndexMin, aPeriodic.SpanIndexMax);
  for (int anImage = -THE_IMAGE_EXTENT; anImage <= THE_IMAGE_EXTENT; ++anImage)
  {
    const double anEndpoint = double(anImage) * aPeriod;
    for (const double aParameter : {std::nextafter(anEndpoint, anEndpoint - aPeriod),
                                    anEndpoint,
                                    std::nextafter(anEndpoint, anEndpoint + aPeriod)})
    {
      SCOPED_TRACE(aParameter);
      const double aNormalized = aPeriodic.PeriodicNormalization(aParameter);
      EXPECT_GE(aNormalized, aPeriodic.FirstParameter);
      EXPECT_LE(aNormalized, aPeriodic.LastParameter);
      EXPECT_DOUBLE_EQ(aPeriodic.PeriodicNormalization(aNormalized), aNormalized);
      if (aParameter >= aPeriodic.FirstParameter && aParameter <= aPeriodic.LastParameter)
      {
        EXPECT_DOUBLE_EQ(aNormalized, aParameter);
      }
      double aLocated = aParameter;
      aPeriodic.LocateParameter(aLocated, aKnots);
      EXPECT_DOUBLE_EQ(aNormalized, aLocated);
      EXPECT_DOUBLE_EQ(aNonperiodic.PeriodicNormalization(aParameter), aParameter);
    }
  }
  double aFirst = aPeriodic.FirstParameter;
  aPeriodic.LocateParameter(aFirst, aKnots);
  EXPECT_EQ(aPeriodic.SpanIndex, aPeriodic.SpanIndexMin);
  double aLast = aPeriodic.LastParameter;
  aPeriodic.LocateParameter(aLast, aKnots);
  EXPECT_EQ(aPeriodic.SpanIndex, aPeriodic.SpanIndexMax);
}

//==================================================================================================

TEST(BSplCLib_CacheLocalTest, BezierSpanMatchesGeneralEvaluationOutsideSpan)
{
  const double                     aKnotValues[]   = {0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0};
  const double                     aWeightValues[] = {1.0, 0.8, 1.2, 1.0};
  const gp_Pnt                     aPoleValues[]   = {gp_Pnt(0, 0, 1),
                                                      gp_Pnt(1, 2, 0),
                                                      gp_Pnt(3, 2, -1),
                                                      gp_Pnt(4, 0, 1)};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 8);
  const NCollection_Array1<double> aWeights(aWeightValues[0], 1, 4);
  const NCollection_Array1<gp_Pnt> aPoles(aPoleValues[0], 1, 4);
  for (const bool isRational : {false, true})
  {
    const NCollection_Array1<double>* aWeightsPtr = isRational ? &aWeights : nullptr;
    BSplCLib_Cache                    aCache(3, false, aKnots, aPoles, aWeightsPtr);
    aCache.BuildCache(0.5, aKnots, aPoles, aWeightsPtr);
    for (const double aU : {-0.5, -0.01, 0.0, 0.25, 0.75, 1.0, 1.01, 1.5})
    {
      SCOPED_TRACE(::testing::Message() << "rational=" << isRational << " U=" << aU);
      gp_Pnt aLocal, aGeneral;
      gp_Vec aLocalD1, aLocalD2, aLocalD3, aGeneralD1, aGeneralD2, aGeneralD3;
      aCache.D3Local(aU, aLocal, aLocalD1, aLocalD2, aLocalD3);
      aCache.D3(aU, aGeneral, aGeneralD1, aGeneralD2, aGeneralD3);
      EXPECT_EQ(aLocal.Distance(aGeneral), 0.0);
      EXPECT_EQ((aLocalD1 - aGeneralD1).SquareMagnitude(), 0.0);
      EXPECT_EQ((aLocalD2 - aGeneralD2).SquareMagnitude(), 0.0);
      EXPECT_EQ((aLocalD3 - aGeneralD3).SquareMagnitude(), 0.0);
    }
  }
}

//==================================================================================================

TEST(BSplCLib_CacheLocalTest, HighDegreeRationalSpanFarFromOrigin_KeepsCoordinateRounding)
{
  // Degree 14 amplifies rounding of far weighted poles about 1e9 times.
  constexpr int              aDegree = 14;
  NCollection_Array1<double> aKnots(1, 2 * (aDegree + 1));
  NCollection_Array1<gp_Pnt> aPoles(1, aDegree + 1), aFarPoles(1, aDegree + 1);
  NCollection_Array1<double> aWeights(1, aDegree + 1);
  const double               aTranslation = std::ldexp(1.0, 20);
  for (int i = 0; i <= aDegree; ++i)
  {
    aKnots(i + 1)           = 0.0;
    aKnots(i + aDegree + 2) = 1.0;
    const double aFraction  = static_cast<double>(i) / aDegree;
    aPoles(i + 1) =
      gp_Pnt(10.0 * aFraction, 4.0 * std::sin(6.0 * aFraction), std::cos(9.0 * aFraction));
    aFarPoles(i + 1) = aPoles(i + 1).Translated(gp_Vec(aTranslation, aTranslation, aTranslation));
    aWeights(i + 1)  = 1.0 + i % 3;
  }
  // Bound from rounding of far pole and result.
  const double aPointTolerance = 4.0 * Epsilon(aTranslation);
  // First derivative sums up to aDegree coefficient errors.
  const double aTangentTolerance = aDegree * aPointTolerance;
  for (const bool isRational : {false, true})
  {
    const NCollection_Array1<double>* aWeightsPtr = isRational ? &aWeights : nullptr;
    BSplCLib_Cache                    aCache(aDegree, false, aKnots, aPoles, aWeightsPtr);
    BSplCLib_Cache                    aFarCache(aDegree, false, aKnots, aFarPoles, aWeightsPtr);
    aCache.BuildCache(0.5, aKnots, aPoles, aWeightsPtr);
    aFarCache.BuildCache(0.5, aKnots, aFarPoles, aWeightsPtr);
    for (const double aU : {0.0, 0.125, 0.5, 0.875, 1.0})
    {
      SCOPED_TRACE(::testing::Message() << "rational=" << isRational << " U=" << aU);
      gp_Pnt aPoint, aFarPoint, aFarValue;
      gp_Vec aTangent, aFarTangent;
      aCache.D1(aU, aPoint, aTangent);
      aFarCache.D1(aU, aFarPoint, aFarTangent);
      aFarCache.D0(aU, aFarValue);
      EXPECT_NEAR(aFarPoint.X() - aTranslation, aPoint.X(), aPointTolerance);
      EXPECT_NEAR(aFarPoint.Y() - aTranslation, aPoint.Y(), aPointTolerance);
      EXPECT_NEAR(aFarPoint.Z() - aTranslation, aPoint.Z(), aPointTolerance);
      EXPECT_LE((aFarTangent - aTangent).Magnitude(), aTangentTolerance);
      EXPECT_LE(aFarValue.Distance(aFarPoint), aPointTolerance);
    }
  }
}
