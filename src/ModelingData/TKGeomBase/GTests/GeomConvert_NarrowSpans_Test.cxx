// Copyright (c) 2026 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in
// OCCT distribution for complete text of the license and disclaimer of any
// warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

#include <Geom2dConvert_BSplineCurveToBezierCurve.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomBndLib_BSplineCurve2d.hxx>
#include <GeomConvert_BSplineCurveToBezierCurve.hxx>
#include <GeomConvert_BSplineSurfaceToBezierSurface.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <Precision.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

#include <array>

namespace
{
//==================================================================================================

void checkCurveDecomposition(const double theWidth)
{
  NCollection_Array1<gp_Pnt2d> aPoles(size_t{4});
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(1, 3);
  aPoles.ChangeAt(2) = gp_Pnt2d(2, -2);
  aPoles.ChangeAt(3) = gp_Pnt2d(3, 0);
  NCollection_Array1<double> aKnots(size_t{4});
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = theWidth;
  aKnots.ChangeAt(2) = 1 - theWidth;
  aKnots.ChangeAt(3) = 1;
  NCollection_Array1<int> aMults(size_t{4});
  aMults.Init(1);
  aMults.ChangeAt(0) = aMults.ChangeAt(3) = 2;
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1);
  const occ::handle<Geom2d_BSplineCurve> anExact =
    occ::down_cast<Geom2d_BSplineCurve>(aCurve->Copy());
  anExact->Segment(0, 1, 0);
  EXPECT_EQ(anExact->NbKnots(), 4);
  Geom2dConvert_BSplineCurveToBezierCurve aConverter(aCurve);
  ASSERT_EQ(aConverter.NbArcs(), 3);
  EXPECT_EQ(Geom2dConvert_BSplineCurveToBezierCurve(aCurve, 0., 1., 0.).NbArcs(), 3);
  NCollection_Array1<double> aResultKnots(size_t{4});
  aConverter.Knots(aResultKnots);
  for (int anIndex = 1; anIndex <= 3; ++anIndex)
  {
    EXPECT_NEAR(aConverter.Arc(anIndex)->EvalD0(0).Distance(aPoles.At(anIndex - 1)), 0, 1.e-12);
    EXPECT_NEAR(aConverter.Arc(anIndex)->EvalD0(1).Distance(aPoles.At(anIndex)), 0, 1.e-12);
  }
  for (size_t anIndex = 0; anIndex < 4; ++anIndex)
  {
    EXPECT_EQ(aResultKnots.At(anIndex), aKnots.At(anIndex));
  }
}

//==================================================================================================

void checkSurfaceDecomposition(const double theWidth)
{
  NCollection_Array2<gp_Pnt> aPoles(size_t{3}, size_t{3});
  for (size_t aRow = 0; aRow < 3; ++aRow)
  {
    for (size_t aCol = 0; aCol < 3; ++aCol)
    {
      aPoles.ChangeAt(aRow, aCol) = gp_Pnt(static_cast<double>(aRow),
                                           static_cast<double>(aCol),
                                           static_cast<double>(aRow * aCol));
    }
  }
  NCollection_Array1<double> aKnots(size_t{3});
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = theWidth;
  aKnots.ChangeAt(2) = 1;
  NCollection_Array1<int> aMults(size_t{3});
  aMults.Init(2);
  aMults.ChangeAt(1) = 1;
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 1, 1);
  const occ::handle<Geom_BSplineSurface> anExact =
    occ::down_cast<Geom_BSplineSurface>(aSurface->Copy());
  anExact->Segment(0, 1, 0, 1, 0, 0);
  EXPECT_EQ(anExact->NbUKnots(), 3);
  EXPECT_EQ(anExact->NbVKnots(), 3);
  GeomConvert_BSplineSurfaceToBezierSurface       aConverter(aSurface);
  const GeomConvert_BSplineSurfaceToBezierSurface aRange(aSurface, 0., 1., 0., 1., 0.);
  EXPECT_EQ(aRange.NbUPatches(), 2);
  EXPECT_EQ(aRange.NbVPatches(), 2);
  EXPECT_EQ(aConverter.NbUPatches(), 2);
  EXPECT_EQ(aConverter.NbVPatches(), 2);
}

//==================================================================================================

void checkBounds(const double theWidth)
{
  NCollection_Array1<gp_Pnt2d> aPoles(size_t{4});
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(2, 5);
  aPoles.ChangeAt(2) = gp_Pnt2d(8, 5);
  aPoles.ChangeAt(3) = gp_Pnt2d(10, 0);
  NCollection_Array1<double> aKnots(size_t{3});
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = .5;
  aKnots.ChangeAt(2) = 1;
  NCollection_Array1<int> aMults(size_t{3});
  aMults.Init(3);
  aMults.ChangeAt(1) = 1;
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 2);
  GeomBndLib_BSplineCurve2d aBounder(aCurve);
  for (const double aCenter : std::array<double, 2>{{.1, .5}})
  {
    const double aFirst = aCenter - theWidth;
    const double aLast  = aCenter + theWidth;
    Bnd_Box2d    aBox;
    ASSERT_NO_THROW(aBox = aBounder.Box(aFirst, aLast, 0));
    ASSERT_FALSE(aBox.IsVoid());
    // Compare independent evaluations at the standard geometric precision.
    Bnd_Box2d aCheckBox = aBox;
    aCheckBox.Enlarge(Precision::Confusion());
    for (const double aParameter : std::array<double, 3>{{aFirst, aCenter, aLast}})
    {
      EXPECT_FALSE(aCheckBox.IsOut(aCurve->EvalD0(aParameter)));
    }
  }
}

//==================================================================================================

template <typename AdaptorType, typename CurveType>
void checkTrimIntervals(const occ::handle<CurveType>& theCurve)
{
  const double aRanges[][2] =
    {{0, .5 - 1.e-12}, {0, .5}, {0, .5 + 1.e-12}, {.5 - 1.e-12, 1}, {.5, 1}, {.5 + 1.e-12, 1}};
  for (const auto& aRange : aRanges)
  {
    const AdaptorType anAdaptor(theCurve, aRange[0], aRange[1]);
    const int         aCount = aRange[0] < .5 && aRange[1] > .5 ? 2 : 1;
    EXPECT_EQ(anAdaptor.Continuity(), aCount == 2 ? GeomAbs_C0 : GeomAbs_CN);
    ASSERT_EQ(anAdaptor.NbIntervals(GeomAbs_C1), aCount);
    NCollection_Array1<double> aLimits(-3, aCount - 3);
    anAdaptor.Intervals(aLimits, GeomAbs_C1);
    EXPECT_EQ(aLimits.At(0), aRange[0]);
    EXPECT_EQ(aLimits.At(aLimits.Size() - 1), aRange[1]);
    for (size_t anIndex = 1; anIndex < aLimits.Size(); ++anIndex)
    {
      EXPECT_GT(aLimits.At(anIndex), aLimits.At(anIndex - 1));
    }
  }
}

//==================================================================================================

void checkContinuity(const double theWidth)
{
  NCollection_Array1<gp_Pnt> aPoles(size_t{3});
  aPoles.ChangeAt(0) = gp_Pnt(0, 0, 0);
  aPoles.ChangeAt(1) = gp_Pnt(1, 0, 0);
  aPoles.ChangeAt(2) = gp_Pnt(1, 1, 0);
  NCollection_Array1<double> aKnots(size_t{3});
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = .5;
  aKnots.ChangeAt(2) = 1;
  NCollection_Array1<int> aMults(size_t{3});
  aMults.Init(2);
  aMults.ChangeAt(1)                          = 1;
  const occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 1);
  checkTrimIntervals<GeomAdaptor_Curve>(aCurve);
  const GeomAdaptor_Curve anAdaptor(aCurve, .5 - theWidth, 1);
  EXPECT_EQ(anAdaptor.Continuity(), GeomAbs_C0);
  ASSERT_EQ(anAdaptor.NbIntervals(GeomAbs_C1), 2);
  NCollection_Array1<double> anIntervals(size_t{3});
  anAdaptor.Intervals(anIntervals, GeomAbs_C1);
  EXPECT_EQ(anIntervals.At(0), .5 - theWidth);
  EXPECT_EQ(anIntervals.At(1), .5);
  EXPECT_EQ(anIntervals.At(2), 1.);
}

//==================================================================================================

void checkContinuity2d(const double theWidth)
{
  NCollection_Array1<gp_Pnt2d> aPoles(size_t{3});
  aPoles.ChangeAt(0) = gp_Pnt2d(0, 0);
  aPoles.ChangeAt(1) = gp_Pnt2d(1, 0);
  aPoles.ChangeAt(2) = gp_Pnt2d(1, 1);
  NCollection_Array1<double> aKnots(size_t{3});
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = .5;
  aKnots.ChangeAt(2) = 1;
  NCollection_Array1<int> aMults(size_t{3});
  aMults.Init(2);
  aMults.ChangeAt(1) = 1;
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 1);
  checkTrimIntervals<Geom2dAdaptor_Curve>(aCurve);
  const Geom2dAdaptor_Curve anAdaptor(aCurve, .5 - theWidth, 1);
  EXPECT_EQ(anAdaptor.Continuity(), GeomAbs_C0);
  ASSERT_EQ(anAdaptor.NbIntervals(GeomAbs_C1), 2);
  NCollection_Array1<double> anIntervals(size_t{3});
  anAdaptor.Intervals(anIntervals, GeomAbs_C1);
  EXPECT_EQ(anIntervals.At(0), .5 - theWidth);
  EXPECT_EQ(anIntervals.At(1), .5);
  EXPECT_EQ(anIntervals.At(2), 1.);
}

//==================================================================================================

void checkCurve3dDecomposition(const double theWidth)
{
  NCollection_Array1<gp_Pnt> aPoles(size_t{4});
  for (size_t anIndex = 0; anIndex < 4; ++anIndex)
  {
    aPoles.ChangeAt(anIndex) = gp_Pnt(static_cast<double>(anIndex), 0, 0);
  }
  NCollection_Array1<double> aKnots(size_t{4});
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = theWidth;
  aKnots.ChangeAt(2) = 1 - theWidth;
  aKnots.ChangeAt(3) = 1;
  NCollection_Array1<int> aMults(size_t{4});
  aMults.Init(1);
  aMults.ChangeAt(0) = aMults.ChangeAt(3)      = 2;
  const occ::handle<Geom_BSplineCurve> aCurve  = new Geom_BSplineCurve(aPoles, aKnots, aMults, 1);
  const occ::handle<Geom_BSplineCurve> anExact = occ::down_cast<Geom_BSplineCurve>(aCurve->Copy());
  anExact->Segment(0, 1, 0);
  EXPECT_EQ(anExact->NbKnots(), 4);
  EXPECT_EQ(GeomConvert_BSplineCurveToBezierCurve(aCurve, 0., 1., 0.).NbArcs(), 3);
  const GeomConvert_BSplineCurveToBezierCurve aConverter(aCurve);
  EXPECT_EQ(aConverter.NbArcs(), 3);
}
} // namespace

//==================================================================================================

TEST(GeomConvert_NarrowSpansTest, Curve3dDecompositionRegular)
{
  checkCurve3dDecomposition(.01);
}

//==================================================================================================

TEST(GeomConvert_NarrowSpansTest, Curve3dDecompositionNarrow)
{
  checkCurve3dDecomposition(1.e-10);
}

TEST(GeomConvert_NarrowSpansTest, CurveDecompositionRegular)
{
  checkCurveDecomposition(.01);
}

TEST(GeomConvert_NarrowSpansTest, CurveDecompositionNarrow)
{
  checkCurveDecomposition(1.e-10);
}

TEST(GeomConvert_NarrowSpansTest, SurfaceDecompositionRegular)
{
  checkSurfaceDecomposition(.01);
}

TEST(GeomConvert_NarrowSpansTest, SurfaceDecompositionNarrow)
{
  checkSurfaceDecomposition(1.e-10);
}

TEST(GeomConvert_NarrowSpansTest, BoundsRegular)
{
  checkBounds(.01);
}

TEST(GeomConvert_NarrowSpansTest, BoundsNarrow)
{
  checkBounds(Precision::PConfusion() / 4);
}

TEST(GeomConvert_NarrowSpansTest, ContinuityRegular)
{
  checkContinuity(.01);
}

TEST(GeomConvert_NarrowSpansTest, ContinuityNarrow)
{
  checkContinuity(1.e-12);
}

//==================================================================================================

TEST(GeomConvert_NarrowSpansTest, Continuity2dRegular)
{
  checkContinuity2d(.01);
}

//==================================================================================================

TEST(GeomConvert_NarrowSpansTest, Continuity2dNarrow)
{
  checkContinuity2d(1.e-12);
}
