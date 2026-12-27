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

#include <GeomAdaptor.hxx>
#include <GeomAbs_Shape.hxx>
#include <Adaptor3d_CurveOnSurface.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_OffsetCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_OffsetCurve.hxx>
#include <Precision.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Pnt2d.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_Line.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <utility>

namespace
{

//==================================================================================================

Adaptor3d_CurveOnSurface intervalSurfaceCurve()
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  for (int aColumn = 1; aColumn <= 2; ++aColumn)
  {
    aPoles(1, aColumn) = gp_Pnt(0, aColumn - 1, 0);
    aPoles(2, aColumn) = gp_Pnt(0.5, aColumn - 1, 0);
    aPoles(3, aColumn) = gp_Pnt(1, aColumn - 1, 0.5);
  }
  NCollection_Array1<double> aU(1, 3), aV(1, 2);
  aU(1) = 0;
  aU(2) = 0.5;
  aU(3) = 1;
  aV(1) = 0;
  aV(2) = 1;
  NCollection_Array1<int> aUMultiplicities(1, 3), aVMultiplicities(1, 2);
  aUMultiplicities.Init(2);
  aUMultiplicities(2) = 1;
  aVMultiplicities.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aU, aV, aUMultiplicities, aVMultiplicities, 1, 1);
  const occ::handle<Geom2d_Line> aLine = new Geom2d_Line(gp_Pnt2d(0, 0.5), gp_Dir2d(1, 0));
  return Adaptor3d_CurveOnSurface(new Geom2dAdaptor_Curve(aLine, 0, 1),
                                  new GeomAdaptor_Surface(aSurface));
}

//==================================================================================================

occ::handle<Geom_BSplineCurve> intervalSpline()
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(1, 0, 0);
  aPoles(3) = gp_Pnt(1, 1, 0);
  aPoles(4) = gp_Pnt(2, 1, 0);
  NCollection_Array1<double> aKnots(1, 3);
  aKnots(1) = 0;
  aKnots(2) = 0.5;
  aKnots(3) = 1;
  NCollection_Array1<int> aMultiplicities(1, 3);
  aMultiplicities.Init(3);
  aMultiplicities(2) = 1;
  return new Geom_BSplineCurve(aPoles, aKnots, aMultiplicities, 2);
}

//==================================================================================================

occ::handle<Geom2d_BSplineCurve> intervalSpline2d()
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles(1) = gp_Pnt2d(0, 0);
  aPoles(2) = gp_Pnt2d(1, 0);
  aPoles(3) = gp_Pnt2d(1, 1);
  aPoles(4) = gp_Pnt2d(2, 1);
  NCollection_Array1<double> aKnots(1, 3);
  aKnots(1) = 0;
  aKnots(2) = 0.5;
  aKnots(3) = 1;
  NCollection_Array1<int> aMultiplicities(1, 3);
  aMultiplicities.Init(3);
  aMultiplicities(2) = 1;
  return new Geom2d_BSplineCurve(aPoles, aKnots, aMultiplicities, 2);
}

//==================================================================================================

template <typename TheCurve, size_t TheNbParameters>
void checkIntervalStorage(const TheCurve&                            theCurve,
                          const int                                  theLower,
                          const std::array<double, TheNbParameters>& theExpected,
                          const int                                  theExtraCapacity      = 0,
                          const double                               theParameterTolerance = 0)
{
  ASSERT_EQ(theCurve.NbIntervals(GeomAbs_CN), static_cast<int>(TheNbParameters - 1));
  std::array<double, TheNbParameters + 4> aStorage;
  aStorage.fill(Precision::Infinite());
  NCollection_Array1<double> anIntervals(aStorage[1],
                                         theLower,
                                         theLower + static_cast<int>(TheNbParameters)
                                           + theExtraCapacity - 1);
  ASSERT_NO_THROW(theCurve.Intervals(anIntervals, GeomAbs_CN));
  EXPECT_EQ(anIntervals.Lower(), theLower);
  EXPECT_EQ(anIntervals.Size(), TheNbParameters + theExtraCapacity);
  EXPECT_EQ(&anIntervals.At(0), &aStorage[1]);
  EXPECT_EQ(anIntervals.At(0), theExpected.front());
  EXPECT_EQ(anIntervals.At(TheNbParameters - 1), theExpected.back());
  for (size_t anIndex = 1; anIndex + 1 < TheNbParameters; ++anIndex)
  {
    EXPECT_NEAR(anIntervals.At(anIndex), theExpected[anIndex], theParameterTolerance);
  }
  EXPECT_EQ(aStorage[0], Precision::Infinite());
  for (size_t anIndex = TheNbParameters + 1; anIndex < aStorage.size(); ++anIndex)
  {
    EXPECT_EQ(aStorage[anIndex], Precision::Infinite());
  }
}
} // namespace

//==================================================================================================

TEST(GeomAdaptorTest, MakeCurve_PeriodicIntervals_PreserveParameterChart)
{
  const gp_Ax2                                   anAxis(gp_Pnt(2, -3, 1), gp_Dir(1, 1, 1));
  const std::array<occ::handle<Geom_Curve>, 2>   aCurves{new Geom_Circle(anAxis, 4),
                                                       new Geom_Ellipse(anAxis, 5, 2)};
  const double                                   aPeriod = 2 * std::acos(-1.0);
  const std::array<std::pair<double, double>, 6> aRanges{std::pair{-8.0, -3.0},
                                                         {5.0, 8.0},
                                                         {7.0, 11.0},
                                                         {0.0, aPeriod},
                                                         {7.0, 7.0 + aPeriod},
                                                         {7.0, 21.0}};
  for (const auto& aCurve : aCurves)
  {
    for (const auto& [aFirst, aLast] : aRanges)
    {
      const occ::handle<Geom_Curve> aTrim =
        new Geom_TrimmedCurve(aCurve, aFirst, aLast, true, false);
      const GeomAdaptor_Curve       anAdaptor(aTrim);
      const occ::handle<Geom_Curve> aResult = GeomAdaptor::MakeCurve(anAdaptor);
      ASSERT_FALSE(aResult.IsNull());
      EXPECT_DOUBLE_EQ(aResult->FirstParameter(), aFirst);
      EXPECT_DOUBLE_EQ(aResult->LastParameter(), aLast);
      for (const double aParameter : {aFirst, (aFirst + aLast) / 2, aLast})
      {
        EXPECT_LT(aResult->EvalD0(aParameter).Distance(aTrim->EvalD0(aParameter)), 1.e-12);
        EXPECT_LT((aResult->EvalD1(aParameter).D1 - aTrim->EvalD1(aParameter).D1).Magnitude(),
                  1.e-12);
      }
    }
  }
}

//==================================================================================================

TEST(GeomAdaptorTest, MakeCurve_BoundedLine_PreservesInterval)
{
  const occ::handle<Geom_Curve> aLine = new Geom_Line(gp_Pnt(2, -3, 1), gp_Dir(1, 2, 3));
  const GeomAdaptor_Curve       anAdaptor(aLine, -5, 7);
  const occ::handle<Geom_Curve> aResult = GeomAdaptor::MakeCurve(anAdaptor);
  ASSERT_FALSE(aResult.IsNull());
  EXPECT_DOUBLE_EQ(aResult->FirstParameter(), -5);
  EXPECT_DOUBLE_EQ(aResult->LastParameter(), 7);
  EXPECT_LT(aResult->EvalD0(-5).Distance(aLine->EvalD0(-5)), 1.e-12);
  EXPECT_LT(aResult->EvalD0(7).Distance(aLine->EvalD0(7)), 1.e-12);
}

TEST(Adaptor3d_CurveOnSurfaceTest, Intervals_ZeroBasedStorage)
{
  const Adaptor3d_CurveOnSurface aCurve = intervalSurfaceCurve();
  checkIntervalStorage(aCurve, 0, std::array{0.0, 0.5, 1.0}, 0, Precision::PConfusion() / 10);
}

//==================================================================================================

TEST(Adaptor3d_CurveOnSurfaceTest, Intervals_DeclaredBounds)
{
  const Adaptor3d_CurveOnSurface aCurve = intervalSurfaceCurve();
  for (const int aLower : {1, -3, 5})
  {
    SCOPED_TRACE(aLower);
    checkIntervalStorage(aCurve,
                         aLower,
                         std::array{0.0, 0.5, 1.0},
                         0,
                         Precision::PConfusion() / 10);
  }
}

//==================================================================================================

TEST(Adaptor3d_CurveOnSurfaceTest, Intervals_ExtraCapacity)
{
  const Adaptor3d_CurveOnSurface aCurve = intervalSurfaceCurve();
  checkIntervalStorage(aCurve, 1, std::array{0.0, 0.5, 1.0}, 2, Precision::PConfusion() / 10);
}

//==================================================================================================

TEST(GeomAdaptor_CurveTest, OffsetIntervals_ZeroBasedStorage)
{
  const GeomAdaptor_Curve aCurve(new Geom_OffsetCurve(intervalSpline(), 0.25, gp_Dir(0, 0, 1)),
                                 0,
                                 1);
  checkIntervalStorage(aCurve, 0, std::array{0.0, 0.5, 1.0});
}

//==================================================================================================

TEST(GeomAdaptor_CurveTest, OffsetIntervals_DeclaredBounds)
{
  const GeomAdaptor_Curve aCurve(new Geom_OffsetCurve(intervalSpline(), 0.25, gp_Dir(0, 0, 1)),
                                 0,
                                 1);
  for (const int aLower : {1, -3, 5})
  {
    SCOPED_TRACE(aLower);
    checkIntervalStorage(aCurve, aLower, std::array{0.0, 0.5, 1.0});
  }
}

//==================================================================================================

TEST(GeomAdaptor_CurveTest, OffsetIntervals_ExtraCapacity)
{
  const GeomAdaptor_Curve aCurve(new Geom_OffsetCurve(intervalSpline(), 0.25, gp_Dir(0, 0, 1)),
                                 0,
                                 1);
  checkIntervalStorage(aCurve, 1, std::array{0.0, 0.5, 1.0}, 2);
}

//==================================================================================================

TEST(GeomAdaptor_CurveTest, SplineIntervals_ZeroBasedStorage)
{
  const GeomAdaptor_Curve aCurve(intervalSpline(), 0, 1);
  checkIntervalStorage(aCurve, 0, std::array{0.0, 0.5, 1.0});
}

//==================================================================================================

TEST(GeomAdaptor_CurveTest, SplineIntervals_DeclaredBounds)
{
  const GeomAdaptor_Curve aCurve(intervalSpline(), 0, 1);
  for (const int aLower : {1, -3, 5})
  {
    SCOPED_TRACE(aLower);
    checkIntervalStorage(aCurve, aLower, std::array{0.0, 0.5, 1.0});
  }
}

//==================================================================================================

TEST(GeomAdaptor_CurveTest, SplineIntervals_ExtraCapacity)
{
  const GeomAdaptor_Curve aCurve(intervalSpline(), 0, 1);
  checkIntervalStorage(aCurve, 1, std::array{0.0, 0.5, 1.0}, 2);
}

//==================================================================================================

TEST(GeomAdaptor_CurveTest, OffsetIntervals_TrimmedRanges)
{
  const occ::handle<Geom_OffsetCurve> anOffset =
    new Geom_OffsetCurve(intervalSpline(), 0.25, gp_Dir(0, 0, 1));
  GeomAdaptor_Curve aCurve(anOffset, 0.125, 0.375);
  checkIntervalStorage(aCurve, -2, std::array{0.125, 0.375});
  aCurve.Load(anOffset, 0.25, 0.75);
  checkIntervalStorage(aCurve, -2, std::array{0.25, 0.5, 0.75});
  aCurve.Load(anOffset, 0.5, 1);
  checkIntervalStorage(aCurve, -2, std::array{0.5, 1.0});
}

//==================================================================================================

TEST(GeomAdaptor_CurveTest, OffsetIntervals_PeriodicTurns)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(3, 0, 0);
  aPoles(3) = gp_Pnt(3, 4, 0);
  aPoles(4) = gp_Pnt(0, 4, 0);
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMultiplicities(1, 5);
  aMultiplicities.Init(1);
  for (size_t anIndex = 0; anIndex < aKnots.Size(); ++anIndex)
  {
    aKnots.ChangeAt(anIndex) = static_cast<double>(anIndex);
  }
  const occ::handle<Geom_BSplineCurve> aBasis =
    new Geom_BSplineCurve(aPoles, aKnots, aMultiplicities, 2, true);
  const GeomAdaptor_Curve aCurve(new Geom_OffsetCurve(aBasis, 0.25, gp_Dir(0, 0, 1)), 1.25, 5.25);
  checkIntervalStorage(aCurve, -2, std::array{1.25, 2.0, 3.0, 4.0, 5.0, 5.25}, 2);
}

//==================================================================================================

TEST(Geom2dAdaptor_CurveTest, SplineIntervals_ZeroBasedStorage)
{
  const Geom2dAdaptor_Curve aCurve(intervalSpline2d(), 0, 1);
  checkIntervalStorage(aCurve, 0, std::array{0.0, 0.5, 1.0});
}

//==================================================================================================

TEST(Geom2dAdaptor_CurveTest, SplineIntervals_DeclaredBoundsAndCapacity)
{
  const Geom2dAdaptor_Curve aCurve(intervalSpline2d(), 0, 1);
  for (const int aLower : {1, -3, 5})
  {
    SCOPED_TRACE(aLower);
    checkIntervalStorage(aCurve, aLower, std::array{0.0, 0.5, 1.0}, 2);
  }
}

//==================================================================================================

TEST(Geom2dAdaptor_CurveTest, OffsetIntervals_ZeroBasedStorage)
{
  const Geom2dAdaptor_Curve aCurve(new Geom2d_OffsetCurve(intervalSpline2d(), 0.25), 0, 1);
  checkIntervalStorage(aCurve, 0, std::array{0.0, 0.5, 1.0});
}

//==================================================================================================

TEST(Geom2dAdaptor_CurveTest, OffsetIntervals_DeclaredBoundsAndCapacity)
{
  const Geom2dAdaptor_Curve aCurve(new Geom2d_OffsetCurve(intervalSpline2d(), 0.25), 0, 1);
  for (const int aLower : {1, -3, 5})
  {
    SCOPED_TRACE(aLower);
    checkIntervalStorage(aCurve, aLower, std::array{0.0, 0.5, 1.0}, 2);
  }
}
