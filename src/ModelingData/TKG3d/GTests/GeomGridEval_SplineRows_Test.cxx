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

#include <gtest/gtest.h>

#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <GeomGridEval_BezierCurve.hxx>
#include <GeomGridEval_BezierSurface.hxx>
#include <GeomGridEval_BSplineCurve.hxx>
#include <GeomGridEval_BSplineSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>

#include <algorithm>
#include <cmath>

// Comparison of spline grids with evaluation of single points.
namespace
{

//! Knots of a test spline.
enum class KnotKind
{
  OneSpan,
  Uneven, //!< spans of different length, one knot of high multiplicity
  Periodic
};

//! Knot vector with number of its poles.
struct KnotVector
{
  NCollection_Array1<double> Knots;
  NCollection_Array1<int>    Mults;
  int                        NbPoles;
};

//==================================================================================================

KnotVector makeKnots(const int theDegree, const KnotKind theKind)
{
  KnotVector aResult;
  if (theKind == KnotKind::OneSpan)
  {
    aResult.Knots.Resize(1, 2, false);
    aResult.Knots(1) = 0.0;
    aResult.Knots(2) = 1.0;
  }
  else if (theKind == KnotKind::Uneven)
  {
    aResult.Knots.Resize(1, 5, false);
    aResult.Knots(1) = -1.0;
    aResult.Knots(2) = -0.25;
    aResult.Knots(3) = 0.0;
    aResult.Knots(4) = 2.0;
    aResult.Knots(5) = 3.0;
  }
  else
  {
    aResult.Knots.Resize(1, theDegree + 3, false);
    for (int i = 1; i <= theDegree + 3; ++i)
    {
      aResult.Knots(i) = 0.5 * i + (i % 2 == 0 ? 0.125 : 0.0);
    }
  }

  aResult.Mults.Resize(1, aResult.Knots.Length(), false);
  aResult.Mults.Init(1);
  if (theKind != KnotKind::Periodic)
  {
    aResult.Mults.ChangeFirst() = theDegree + 1;
    aResult.Mults.ChangeLast()  = theDegree + 1;
  }
  if (theKind == KnotKind::Uneven)
  {
    aResult.Mults(3) = theDegree;
  }

  int aSum = 0;
  for (const int aMult : aResult.Mults)
  {
    aSum += aMult;
  }
  aResult.NbPoles =
    theKind == KnotKind::Periodic ? aSum - aResult.Mults.Last() : aSum - theDegree - 1;
  return aResult;
}

//==================================================================================================

gp_Pnt makePole(const int theU, const int theV)
{
  return gp_Pnt(theU + 0.3 * std::sin(3.0 * theV),
                theV + 0.3 * std::cos(2.0 * theU),
                std::sin(1.7 * theU + 0.9 * theV));
}

//==================================================================================================

double makeWeight(const int theU, const int theV)
{
  return 1.0 + 0.4 * std::sin(2.3 * theU + 1.1 * theV);
}

//==================================================================================================

//! Creates parameters in span order, or shuffled ones which include knots.
NCollection_Array1<double> makeParams(const KnotVector& theKnots,
                                      const int         theNbParams,
                                      const bool        theIsShuffled)
{
  const double aFirst = theKnots.Knots.First();
  const double aLast  = theKnots.Knots.Last();

  NCollection_Array1<double> aParams(1, theNbParams);
  for (int i = 0; i < theNbParams; ++i)
  {
    const int aPosition = theIsShuffled ? (i * 7) % theNbParams : i;
    aParams(i + 1)      = theIsShuffled && i % 3 == 1
                            ? theKnots.Knots(1 + i % theKnots.Knots.Length())
                            : aFirst + (aLast - aFirst) * (aPosition + 0.5) / theNbParams;
  }
  return aParams;
}

//==================================================================================================

template <typename VectorT>
void expectNear(const VectorT& theExpected, const VectorT& theActual)
{
  const double aSize = std::max(
    {1.0, std::abs(theExpected.X()), std::abs(theExpected.Y()), std::abs(theExpected.Z())});
  EXPECT_NEAR(theExpected.X(), theActual.X(), 1.0e-10 * aSize);
  EXPECT_NEAR(theExpected.Y(), theActual.Y(), 1.0e-10 * aSize);
  EXPECT_NEAR(theExpected.Z(), theActual.Z(), 1.0e-10 * aSize);
}

//==================================================================================================

//! Compares all grids of a curve with its point evaluation.
template <typename EvaluatorT, typename CurveT>
void checkCurve(const occ::handle<CurveT>& theCurve, const NCollection_Array1<double>& theParams)
{
  const EvaluatorT                                anEvaluator(theCurve);
  const NCollection_Array1<gp_Pnt>                aGridD0 = anEvaluator.EvaluateGrid(theParams);
  const NCollection_Array1<GeomGridEval::CurveD1> aGridD1 = anEvaluator.EvaluateGridD1(theParams);
  const NCollection_Array1<GeomGridEval::CurveD2> aGridD2 = anEvaluator.EvaluateGridD2(theParams);
  const NCollection_Array1<GeomGridEval::CurveD3> aGridD3 = anEvaluator.EvaluateGridD3(theParams);
  for (int i = 1; i <= theParams.Length(); ++i)
  {
    SCOPED_TRACE(theParams(i));
    const Geom_Curve::ResD3 aPoint = theCurve->EvalD3(theParams(i));
    expectNear(aPoint.Point, aGridD0(i));
    expectNear(aPoint.Point, aGridD1(i).Point);
    expectNear(aPoint.D1, aGridD1(i).D1);
    expectNear(aPoint.Point, aGridD2(i).Point);
    expectNear(aPoint.D1, aGridD2(i).D1);
    expectNear(aPoint.D2, aGridD2(i).D2);
    expectNear(aPoint.Point, aGridD3(i).Point);
    expectNear(aPoint.D1, aGridD3(i).D1);
    expectNear(aPoint.D2, aGridD3(i).D2);
    expectNear(aPoint.D3, aGridD3(i).D3);
  }
}

//==================================================================================================

template <typename EvaluatorT, typename SurfaceT>
void checkSurface(const occ::handle<SurfaceT>&      theSurface,
                  const NCollection_Array1<double>& theU,
                  const NCollection_Array1<double>& theV)
{
  const EvaluatorT                               anEvaluator(theSurface);
  const NCollection_Array2<gp_Pnt>               aGridD0 = anEvaluator.EvaluateGrid(theU, theV);
  const NCollection_Array2<GeomGridEval::SurfD1> aGridD1 = anEvaluator.EvaluateGridD1(theU, theV);
  const NCollection_Array2<GeomGridEval::SurfD2> aGridD2 = anEvaluator.EvaluateGridD2(theU, theV);
  const NCollection_Array2<GeomGridEval::SurfD3> aGridD3 = anEvaluator.EvaluateGridD3(theU, theV);
  for (int i = 1; i <= theU.Length(); ++i)
  {
    for (int j = 1; j <= theV.Length(); ++j)
    {
      SCOPED_TRACE(testing::Message() << "U=" << theU(i) << " V=" << theV(j));
      const Geom_Surface::ResD2 aPoint = theSurface->EvalD2(theU(i), theV(j));
      expectNear(aPoint.Point, aGridD0(i, j));
      expectNear(aPoint.Point, aGridD1(i, j).Point);
      expectNear(aPoint.D1U, aGridD1(i, j).D1U);
      expectNear(aPoint.D1V, aGridD1(i, j).D1V);
      expectNear(aPoint.Point, aGridD2(i, j).Point);
      expectNear(aPoint.D1U, aGridD2(i, j).D1U);
      expectNear(aPoint.D1V, aGridD2(i, j).D1V);
      expectNear(aPoint.D2U, aGridD2(i, j).D2U);
      expectNear(aPoint.D2V, aGridD2(i, j).D2V);
      expectNear(aPoint.D2UV, aGridD2(i, j).D2UV);
      const Geom_Surface::ResD3 aThird = theSurface->EvalD3(theU(i), theV(j));
      expectNear(aThird.Point, aGridD3(i, j).Point);
      expectNear(aThird.D1U, aGridD3(i, j).D1U);
      expectNear(aThird.D1V, aGridD3(i, j).D1V);
      expectNear(aThird.D2U, aGridD3(i, j).D2U);
      expectNear(aThird.D2V, aGridD3(i, j).D2V);
      expectNear(aThird.D2UV, aGridD3(i, j).D2UV);
      expectNear(aThird.D3U, aGridD3(i, j).D3U);
      expectNear(aThird.D3V, aGridD3(i, j).D3V);
      expectNear(aThird.D3UUV, aGridD3(i, j).D3UUV);
      expectNear(aThird.D3UVV, aGridD3(i, j).D3UVV);
    }
  }
}

//==================================================================================================

//! Checks curves of one degree with all kinds of knots and parameters.
void checkCurves(const int theDegree, const bool theIsRational)
{
  for (const KnotKind aKind : {KnotKind::OneSpan, KnotKind::Uneven, KnotKind::Periodic})
  {
    const KnotVector           aKnots = makeKnots(theDegree, aKind);
    NCollection_Array1<gp_Pnt> aPoles(1, aKnots.NbPoles);
    NCollection_Array1<double> aWeights(1, aKnots.NbPoles);
    for (int i = 1; i <= aKnots.NbPoles; ++i)
    {
      aPoles(i)   = makePole(i, 1);
      aWeights(i) = theIsRational ? makeWeight(i, 1) : 1.0;
    }
    const occ::handle<Geom_BSplineCurve> aCurve =
      new Geom_BSplineCurve(aPoles,
                            aWeights,
                            aKnots.Knots,
                            aKnots.Mults,
                            theDegree,
                            aKind == KnotKind::Periodic);
    // Small numbers of points and numbers around block size of 32.
    for (const int aNbParams : {1, 2, 3, 32, 33, 170})
    {
      SCOPED_TRACE(testing::Message() << "degree " << theDegree << " kind "
                                      << static_cast<int>(aKind) << " points " << aNbParams);
      for (const bool isShuffled : {false, true})
      {
        const NCollection_Array1<double> aParams = makeParams(aKnots, aNbParams, isShuffled);
        checkCurve<GeomGridEval_BSplineCurve>(aCurve, aParams);
        if (aKind == KnotKind::OneSpan)
        {
          const occ::handle<Geom_BezierCurve> aBezier = new Geom_BezierCurve(aPoles, aWeights);
          checkCurve<GeomGridEval_BezierCurve>(aBezier, aParams);
        }
      }
    }
  }
}

//==================================================================================================

//! Checks surfaces of one pair of degrees with all kinds of knots and parameters.
void checkSurfaces(const int theUDegree, const int theVDegree, const bool theIsRational)
{
  constexpr int THE_SIZES[][2] =
    {{1, 1}, {1, 2}, {2, 1}, {1, 40}, {40, 1}, {3, 35}, {35, 3}, {9, 9}};
  for (const KnotKind aKind : {KnotKind::OneSpan, KnotKind::Uneven, KnotKind::Periodic})
  {
    const KnotVector           aUKnots = makeKnots(theUDegree, aKind);
    const KnotVector           aVKnots = makeKnots(theVDegree, aKind);
    NCollection_Array2<gp_Pnt> aPoles(1, aUKnots.NbPoles, 1, aVKnots.NbPoles);
    NCollection_Array2<double> aWeights(1, aUKnots.NbPoles, 1, aVKnots.NbPoles);
    for (int i = 1; i <= aUKnots.NbPoles; ++i)
    {
      for (int j = 1; j <= aVKnots.NbPoles; ++j)
      {
        aPoles(i, j)   = makePole(i, j);
        aWeights(i, j) = theIsRational ? makeWeight(i, j) : 1.0;
      }
    }
    const bool                             isPeriodic = aKind == KnotKind::Periodic;
    const occ::handle<Geom_BSplineSurface> aSurface   = new Geom_BSplineSurface(aPoles,
                                                                              aWeights,
                                                                              aUKnots.Knots,
                                                                              aVKnots.Knots,
                                                                              aUKnots.Mults,
                                                                              aVKnots.Mults,
                                                                              theUDegree,
                                                                              theVDegree,
                                                                              isPeriodic,
                                                                              isPeriodic);
    for (const auto& [aNbU, aNbV] : THE_SIZES)
    {
      SCOPED_TRACE(testing::Message()
                   << "degrees " << theUDegree << "x" << theVDegree << " kind "
                   << static_cast<int>(aKind) << " grid " << aNbU << "x" << aNbV);
      for (const bool isShuffled : {false, true})
      {
        const NCollection_Array1<double> aU = makeParams(aUKnots, aNbU, isShuffled);
        const NCollection_Array1<double> aV = makeParams(aVKnots, aNbV, isShuffled);
        checkSurface<GeomGridEval_BSplineSurface>(aSurface, aU, aV);
        if (aKind == KnotKind::OneSpan)
        {
          const occ::handle<Geom_BezierSurface> aBezier = new Geom_BezierSurface(aPoles, aWeights);
          checkSurface<GeomGridEval_BezierSurface>(aBezier, aU, aV);
        }
      }
    }
  }
}

} // namespace

//==================================================================================================

TEST(GeomGridEval_SplineRowsTest, PolynomialCurves_MatchPointEvaluation)
{
  for (const int aDegree : {1, 2, 3, 5, 8})
  {
    checkCurves(aDegree, false);
  }
}

//==================================================================================================

TEST(GeomGridEval_SplineRowsTest, RationalCurves_MatchPointEvaluation)
{
  for (const int aDegree : {1, 2, 3, 5, 8})
  {
    checkCurves(aDegree, true);
  }
}

//==================================================================================================

TEST(GeomGridEval_SplineRowsTest, PolynomialSurfaces_MatchPointEvaluation)
{
  checkSurfaces(1, 1, false);
  checkSurfaces(3, 3, false);
  checkSurfaces(5, 2, false);
  checkSurfaces(2, 5, false);
  checkSurfaces(14, 14, false);
}

//==================================================================================================

TEST(GeomGridEval_SplineRowsTest, RationalSurfaces_MatchPointEvaluation)
{
  checkSurfaces(1, 1, true);
  checkSurfaces(3, 3, true);
  checkSurfaces(5, 2, true);
  checkSurfaces(2, 5, true);
  checkSurfaces(14, 14, true);
}

//==================================================================================================

TEST(GeomGridEval_SplineRowsTest, SurfaceWithWeightsOfDifferentMagnitude_MatchesPointEvaluation)
{
  // Weights of the last spans are 1e-200 times smaller than weights of the first one.
  const KnotVector           aKnots = makeKnots(3, KnotKind::Uneven);
  NCollection_Array2<gp_Pnt> aPoles(1, aKnots.NbPoles, 1, aKnots.NbPoles);
  NCollection_Array2<double> aWeights(1, aKnots.NbPoles, 1, aKnots.NbPoles);
  for (int i = 1; i <= aKnots.NbPoles; ++i)
  {
    for (int j = 1; j <= aKnots.NbPoles; ++j)
    {
      aPoles(i, j)   = makePole(i, j);
      aWeights(i, j) = makeWeight(i, j) * (j > aKnots.NbPoles - 4 ? 1.0e-100 : 1.0e100);
    }
  }
  const occ::handle<Geom_BSplineSurface> aSurface = new Geom_BSplineSurface(aPoles,
                                                                            aWeights,
                                                                            aKnots.Knots,
                                                                            aKnots.Knots,
                                                                            aKnots.Mults,
                                                                            aKnots.Mults,
                                                                            3,
                                                                            3);
  const NCollection_Array1<double>       aFew     = makeParams(aKnots, 3, false);
  const NCollection_Array1<double>       aMany    = makeParams(aKnots, 20, false);
  const GeomGridEval_BSplineSurface      anEvaluator(aSurface);
  for (const auto& [aU, aV] : {std::pair(&aFew, &aMany), std::pair(&aMany, &aFew)})
  {
    const NCollection_Array2<gp_Pnt> aGrid = anEvaluator.EvaluateGrid(*aU, *aV);
    for (int i = 1; i <= aU->Length(); ++i)
    {
      for (int j = 1; j <= aV->Length(); ++j)
      {
        SCOPED_TRACE(testing::Message() << "U=" << (*aU)(i) << " V=" << (*aV)(j));
        expectNear(aSurface->EvalD0((*aU)(i), (*aV)(j)), aGrid(i, j));
      }
    }
  }
}

//==================================================================================================

TEST(GeomGridEval_SplineRowsTest, FewPointsInDistantSpans_MatchPointEvaluation)
{
  constexpr int              aNbSpans = 60;
  constexpr int              aDegree  = 3;
  constexpr int              aNbPoles = aNbSpans + aDegree;
  NCollection_Array1<double> aKnots(1, aNbSpans + 1);
  NCollection_Array1<int>    aMults(1, aNbSpans + 1);
  aMults.Init(1);
  aMults(1) = aMults(aNbSpans + 1) = aDegree + 1;
  for (int i = 1; i <= aNbSpans + 1; ++i)
  {
    aKnots(i) = i;
  }
  NCollection_Array2<gp_Pnt> aPoles(1, aNbPoles, 1, aNbPoles);
  NCollection_Array2<double> aWeights(1, aNbPoles, 1, aNbPoles);
  for (int i = 1; i <= aNbPoles; ++i)
  {
    for (int j = 1; j <= aNbPoles; ++j)
    {
      aPoles(i, j)   = makePole(i, j);
      aWeights(i, j) = makeWeight(i, j);
    }
  }
  const occ::handle<Geom_BSplineSurface> aPolynomial =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, aDegree, aDegree);
  const occ::handle<Geom_BSplineSurface> aRational =
    new Geom_BSplineSurface(aPoles, aWeights, aKnots, aKnots, aMults, aMults, aDegree, aDegree);

  // Parameters are not sorted: last and first spans change.
  NCollection_Array1<double> aU(1, 3);
  aU(1) = 60.5;
  aU(2) = 1.25;
  aU(3) = 30.0;
  NCollection_Array1<double> aV(1, 4);
  aV(1) = 1.0;
  aV(2) = 61.0;
  aV(3) = 2.5;
  aV(4) = 45.75;
  for (const occ::handle<Geom_BSplineSurface>& aSurface : {aPolynomial, aRational})
  {
    checkSurface<GeomGridEval_BSplineSurface>(aSurface, aU, aV);
    checkSurface<GeomGridEval_BSplineSurface>(aSurface, aV, aU);
  }
}
