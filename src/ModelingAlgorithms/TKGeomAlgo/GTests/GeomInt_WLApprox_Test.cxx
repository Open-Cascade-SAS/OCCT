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

#include <Geom2dAPI_ProjectPointOnCurve.hxx>
#include <AppParCurves_MultiBSpCurve.hxx>
#include <GeomInt_WLApprox.hxx>
#include <IntPatch_WLine.hxx>
#include <IntSurf_LineOn2S.hxx>
#include <IntSurf_PntOn2S.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <GeomAPI_ProjectPointOnCurve.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>

namespace
{
//==================================================================================================

occ::handle<IntPatch_WLine> makeLine(const NCollection_Array1<gp_Pnt>&   thePoints,
                                     const NCollection_Array1<gp_Pnt2d>& theUVPoints)
{
  occ::handle<IntSurf_LineOn2S> aPoints = new IntSurf_LineOn2S();
  for (int anIndex = thePoints.Lower(); anIndex <= thePoints.Upper(); ++anIndex)
  {
    IntSurf_PntOn2S aPoint;
    aPoint.SetValue(thePoints(anIndex),
                    theUVPoints(anIndex).X(),
                    theUVPoints(anIndex).Y(),
                    0.0,
                    0.0);
    aPoints->Add(aPoint);
  }
  return new IntPatch_WLine(aPoints, false);
}

//==================================================================================================

void checkClusteredApproximation(const int  theNbPoints,
                                 const bool theRequireTolerance,
                                 const bool theNearSample = false,
                                 const bool theClosed     = false)
{
  constexpr double             THE_SCALE     = 0.01;
  constexpr double             THE_TOLERANCE = 1.0e-7;
  NCollection_Array1<gp_Pnt>   aPoints(1, theNbPoints);
  NCollection_Array1<gp_Pnt2d> aUVPoints(1, theNbPoints);
  NCollection_Array1<double>   aKnots(1, theNbPoints);
  NCollection_Array1<int>      aMultiplicities(1, theNbPoints);
  aMultiplicities.Init(1);
  aMultiplicities(1) = aMultiplicities(theNbPoints) = 2;
  for (int anIndex = 1; anIndex <= theNbPoints; ++anIndex)
  {
    double aX = anIndex == theNbPoints ? 1.0 : (anIndex - 1) * THE_SCALE;
    double aY = anIndex == theNbPoints ? 0.1 : THE_SCALE * std::sin(double(anIndex - 1));
    if (theNearSample && anIndex == 5)
    {
      aX = 3 * THE_SCALE + 0.5 * Precision::Confusion();
      aY = THE_SCALE * std::sin(3.0) + 0.2 * Precision::Confusion();
    }
    if (theClosed)
    {
      const double anAngle = 2 * std::acos(-1.0) * (anIndex - 1) / (theNbPoints - 1);
      aX                   = std::cos(anAngle);
      aY                   = std::sin(anAngle);
    }
    aPoints(anIndex)   = gp_Pnt(aX, aY, 0.0);
    aUVPoints(anIndex) = gp_Pnt2d(aX, aY);
    aKnots(anIndex)    = double(anIndex);
  }
  const occ::handle<IntPatch_WLine> aLine = makeLine(aPoints, aUVPoints);
  GeomInt_WLApprox                  anApproximation;
  anApproximation.SetParameters(THE_TOLERANCE, THE_TOLERANCE, 4, 8, 0, 30, false);
  anApproximation.Perform(aLine, true, true, false, 1, theNbPoints);
  ASSERT_TRUE(anApproximation.IsDone());
  const AppParCurves_MultiBSpCurve& aResult = anApproximation.Value(1);
  NCollection_Array1<gp_Pnt>        aPoles(1, aResult.NbPoles());
  NCollection_Array1<gp_Pnt2d>      aUVPoles(1, aResult.NbPoles());
  aResult.Curve(1, aPoles);
  aResult.Curve(2, aUVPoles);
  const occ::handle<Geom_BSplineCurve> aFit =
    new Geom_BSplineCurve(aPoles, aResult.Knots(), aResult.Multiplicities(), aResult.Degree());
  const occ::handle<Geom2d_BSplineCurve> aUVFit =
    new Geom2d_BSplineCurve(aUVPoles, aResult.Knots(), aResult.Multiplicities(), aResult.Degree());
  const double aReportedError = std::max(Precision::Confusion(), anApproximation.TolReached3d());
  if (theRequireTolerance)
  {
    EXPECT_LE(anApproximation.TolReached3d(), THE_TOLERANCE);
    EXPECT_LE(anApproximation.TolReached2d(), THE_TOLERANCE);
  }
  EXPECT_LE(aFit->EvalD0(aFit->FirstParameter()).Distance(aPoints.First()), THE_TOLERANCE);
  EXPECT_LE(aFit->EvalD0(aFit->LastParameter()).Distance(aPoints.Last()), THE_TOLERANCE);
  for (int anIndex = 1; anIndex <= theNbPoints; ++anIndex)
  {
    GeomAPI_ProjectPointOnCurve aProject(aPoints(anIndex), aFit);
    ASSERT_GT(aProject.NbPoints(), 0);
    EXPECT_LE(aProject.LowerDistance(), aReportedError);
  }
  double aWinding       = 0.0;
  gp_Pnt aPreviousPoint = aFit->EvalD0(aFit->FirstParameter());
  // Detect spurious loops between the input points.
  for (int anIndex = 0; anIndex <= 1000; ++anIndex)
  {
    const double aParameter =
      aFit->FirstParameter() + (aFit->LastParameter() - aFit->FirstParameter()) * anIndex / 1000.0;
    const gp_Pnt   aPoint   = aFit->EvalD0(aParameter);
    const gp_Pnt2d aUVPoint = aUVFit->EvalD0(aParameter);
    if (theClosed && anIndex > 0)
    {
      aWinding += std::atan2(aPreviousPoint.X() * aPoint.Y() - aPreviousPoint.Y() * aPoint.X(),
                             aPreviousPoint.X() * aPoint.X() + aPreviousPoint.Y() * aPoint.Y());
    }
    aPreviousPoint = aPoint;
    EXPECT_LE(aPoint.Distance(gp_Pnt(0.0, 0.0, 0.0)), 2.0);
    EXPECT_NEAR(aPoint.X(), aUVPoint.X(), THE_TOLERANCE);
    EXPECT_NEAR(aPoint.Y(), aUVPoint.Y(), THE_TOLERANCE);
    EXPECT_NEAR(aPoint.Z(), 0.0, THE_TOLERANCE);
  }
  if (theClosed)
  {
    EXPECT_GT(aWinding, 6.0);
    EXPECT_LT(aWinding, 6.5);
  }
}
} // namespace

//==================================================================================================

TEST(GeomInt_WLApproxTest, ClusteredInterpolationDoesNotCreateLoop)
{
  checkClusteredApproximation(7, true);
}

//==================================================================================================

TEST(GeomInt_WLApproxTest, InterpolatedSubrangesRetainInteriorPoints)
{
  checkClusteredApproximation(13, true);
}

//==================================================================================================

TEST(GeomInt_WLApproxTest, BestFitSubrangeRetainsTail)
{
  checkClusteredApproximation(17, false);
}

//==================================================================================================

TEST(GeomInt_WLApproxTest, AdjacentNearSamplesDoNotConfirmLoop)
{
  checkClusteredApproximation(7, true, true);
}

//==================================================================================================

TEST(GeomInt_WLApproxTest, ClosedInterpolationKeepsGenuineLoop)
{
  checkClusteredApproximation(7, true, false, true);
}

//==================================================================================================

TEST(GeomInt_WLApproxTest, ParameterOptimization_WalkingLine_MeetsTolerance)
{
  constexpr int                aNbPoints  = 60;
  constexpr double             aTolerance = 1.e-4;
  NCollection_Array1<gp_Pnt>   aPoints(1, aNbPoints);
  NCollection_Array1<gp_Pnt2d> aUVPoints(1, aNbPoints);
  NCollection_Array1<double>   aKnots(1, aNbPoints);
  NCollection_Array1<int>      aMults(1, aNbPoints);
  aMults.Init(1);
  aMults(1) = aMults(aNbPoints) = 2;
  for (int anIndex = 1; anIndex <= aNbPoints; ++anIndex)
  {
    const double aRatio = double(anIndex - 1) / (aNbPoints - 1);
    const double aT     = 6.0 * aRatio * (0.6 + 0.4 * aRatio);
    aPoints(anIndex)    = gp_Pnt(aT, std::sin(aT), 0.0);
    aUVPoints(anIndex)  = gp_Pnt2d(aT, std::sin(aT));
    aKnots(anIndex)     = double(anIndex);
  }
  const occ::handle<IntPatch_WLine> aLine = makeLine(aPoints, aUVPoints);

  GeomInt_WLApprox anApproximation;
  anApproximation.SetParameters(aTolerance, aTolerance, 4, 8, 5, 30, false);
  anApproximation.Perform(aLine, true, true, false, 1, aNbPoints);
  ASSERT_TRUE(anApproximation.IsDone());
  EXPECT_LE(anApproximation.TolReached3d(), aTolerance);
  EXPECT_LE(anApproximation.TolReached2d(), aTolerance);

  const AppParCurves_MultiBSpCurve& aResult = anApproximation.Value(1);
  NCollection_Array1<gp_Pnt>        aPoles(1, aResult.NbPoles());
  NCollection_Array1<gp_Pnt2d>      aUVPoles(1, aResult.NbPoles());
  aResult.Curve(1, aPoles);
  aResult.Curve(2, aUVPoles);
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aResult.Knots(), aResult.Multiplicities(), aResult.Degree());
  const occ::handle<Geom2d_BSplineCurve> aUVCurve =
    new Geom2d_BSplineCurve(aUVPoles, aResult.Knots(), aResult.Multiplicities(), aResult.Degree());

  double aMaxDistance = 0.0, aMaxDistance2d = 0.0;
  for (int anIndex = 2; anIndex < aNbPoints; ++anIndex)
  {
    GeomAPI_ProjectPointOnCurve aProjector(aPoints(anIndex), aCurve);
    ASSERT_GT(aProjector.NbPoints(), 0);
    aMaxDistance = std::max(aMaxDistance, aProjector.LowerDistance());
    Geom2dAPI_ProjectPointOnCurve aProjector2d(aUVPoints(anIndex), aUVCurve);
    ASSERT_GT(aProjector2d.NbPoints(), 0);
    aMaxDistance2d = std::max(aMaxDistance2d, aProjector2d.LowerDistance());
  }
  EXPECT_LE(aMaxDistance, aTolerance);
  EXPECT_LE(aMaxDistance2d, aTolerance);
  EXPECT_LE(aCurve->Value(aCurve->FirstParameter()).Distance(aPoints.First()), aTolerance);
  EXPECT_LE(aCurve->Value(aCurve->LastParameter()).Distance(aPoints.Last()), aTolerance);

  EXPECT_LE(aCurve->NbPoles(), 17);
}
