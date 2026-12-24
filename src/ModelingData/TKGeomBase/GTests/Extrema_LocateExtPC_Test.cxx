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

#include <Extrema_LocateExtPC.hxx>
#include <Extrema_POnCurv.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Pnt.hxx>

#include <cmath>

//=================================================================================================

TEST(Extrema_LocateExtPCTest, CoarseTolerance_FindsTheFootInTheSpanOfTheStart)
{
  // A bend with three spans of degree 2. Distance has a maximum on its far side.
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  aPoles.ChangeAt(0) = gp_Pnt(200.0, 0.0, 0.0);
  aPoles.ChangeAt(1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles.ChangeAt(2) = gp_Pnt(-190.0, 170.0, 0.0);
  aPoles.ChangeAt(3) = gp_Pnt(0.0, 340.0, 0.0);
  aPoles.ChangeAt(4) = gp_Pnt(200.0, 340.0, 0.0);
  NCollection_Array1<double> aKnots(1, 4);
  NCollection_Array1<int>    aMults(1, 4);
  for (size_t aKnot = 0; aKnot < 4; ++aKnot)
  {
    aKnots.ChangeAt(aKnot) = static_cast<double>(aKnot);
    aMults.ChangeAt(aKnot) = aKnot == 0 || aKnot == 3 ? 3 : 1;
  }
  const GeomAdaptor_Curve aCurve(new Geom_BSplineCurve(aPoles, aKnots, aMults, 2));

  Extrema_LocateExtPC aProjector;
  aProjector.Initialize(aCurve, aCurve.FirstParameter(), aCurve.LastParameter(), 1.0e-4);
  for (int aFoot = 1; aFoot <= 4; ++aFoot)
  {
    const double aParam = 0.15 * aFoot;
    const gp_Pnt aPoint = aCurve.EvalD0(aParam);
    for (int aStart = 0; aStart < 90; ++aStart)
    {
      SCOPED_TRACE(testing::Message() << "foot " << aParam << " start " << 0.01 * aStart);
      aProjector.Perform(aPoint, 0.01 * aStart);
      ASSERT_TRUE(aProjector.IsDone());
      EXPECT_NEAR(aProjector.Point().Parameter(), aParam, 1.0e-9);
      EXPECT_LE(std::sqrt(aProjector.SquareDistance()), 1.0e-7);
      EXPECT_TRUE(aProjector.IsMin());
    }
  }
}

//=================================================================================================

TEST(Extrema_LocateExtPCTest, StartAtRoundedFoot_IsDone)
{
  // Fast short span makes parametric resolution finer than rounding of points.
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  aPoles.ChangeAt(0) = gp_Pnt(10000.1, 20000.3, 30000.7);
  aPoles.ChangeAt(1) = gp_Pnt(10001.4, 20001.6, 30001.1);
  aPoles.ChangeAt(2) = gp_Pnt(10002.0, 20003.0, 30002.0);
  aPoles.ChangeAt(3) = gp_Pnt(11000.0, 20500.0, 30000.0);
  aPoles.ChangeAt(4) = gp_Pnt(11001.0, 20501.0, 30000.0);
  NCollection_Array1<double> aKnots(1, 4);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 1.0;
  aKnots.ChangeAt(2) = 1.0 + 1.0e-9;
  aKnots.ChangeAt(3) = 1.0 + 2.0e-9;
  NCollection_Array1<int> aMults(1, 4);
  aMults.Init(1);
  aMults.ChangeAt(0) = 3;
  aMults.ChangeAt(3) = 3;
  const GeomAdaptor_Curve aCurve(new Geom_BSplineCurve(aPoles, aKnots, aMults, 2));

  const gp_Pnt              aPoint(std::nextafter(10000.1, 0.0), 20000.3, 30000.7);
  const Extrema_LocateExtPC aProjector(aPoint, aCurve, 0.0, 1.0e-7);
  ASSERT_TRUE(aProjector.IsDone());
  EXPECT_NEAR(aProjector.Point().Parameter(), 0.0, 1.0e-7);
  EXPECT_LE(std::sqrt(aProjector.SquareDistance()), 1.0e-7);
}
