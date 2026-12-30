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

#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_Plane.hxx>
#include <IntCurveSurface_HInter.hxx>
#include <IntCurveSurface_IntersectionPoint.hxx>
#include <IntCurveSurface_IntersectionSegment.hxx>
#include <IntCurveSurface_Intersection.hxx>
#include <NCollection_Array1.hxx>
#include <gp.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
// Gives access to result state of an unfinished calculation.
struct IntCurveSurface_TestResult : IntCurveSurface_Intersection
{
  using IntCurveSurface_Intersection::Append;
  using IntCurveSurface_Intersection::done;
  using IntCurveSurface_Intersection::ResetFields;
};
} // namespace

TEST(IntCurveSurface_HInterTest, FlatTouchOfPlane_PointIsReported)
{
  // z = -(2t - 0.9)^12: several samples lie within tolerance of plane around t = 0.45.
  constexpr int              THE_DEGREE = 12;
  NCollection_Array1<gp_Pnt> aPoles(1, THE_DEGREE + 1);
  for (int i = 0; i <= THE_DEGREE; ++i)
  {
    const double aZ = -std::pow(-0.9, THE_DEGREE - i) * std::pow(1.1, i);
    aPoles(i + 1)   = gp_Pnt(10.0 * i / THE_DEGREE, 0.0, aZ);
  }

  IntCurveSurface_HInter anIntersection;
  anIntersection.Perform(new GeomAdaptor_Curve(new Geom_BezierCurve(aPoles)),
                         new GeomAdaptor_Surface(new Geom_Plane(gp::XOY())));

  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbPoints(), 1);
  EXPECT_NEAR(anIntersection.Point(1).W(), 0.45, 0.1);
  EXPECT_NEAR(anIntersection.Point(1).Pnt().Z(), 0.0, 1.0e-8);
}

//==================================================================================================

TEST(IntCurveSurface_IntersectionLifecycle, ResetClearsUnfinishedResults)
{
  IntCurveSurface_TestResult              aResult;
  const IntCurveSurface_IntersectionPoint aFirst(gp_Pnt(0.0, 0.0, 0.0),
                                                 0.0,
                                                 0.0,
                                                 0.0,
                                                 IntCurveSurface_Tangent);
  const IntCurveSurface_IntersectionPoint aLast(gp_Pnt(1.0, 0.0, 0.0),
                                                1.0,
                                                0.0,
                                                1.0,
                                                IntCurveSurface_Tangent);
  aResult.Append(aFirst, 0.0);
  aResult.Append(IntCurveSurface_IntersectionSegment(aFirst, aLast));
  ASSERT_FALSE(aResult.IsDone());
  aResult.ResetFields();
  EXPECT_FALSE(aResult.IsDone());
  aResult.done = true;
  EXPECT_EQ(aResult.NbPoints(), 0);
  EXPECT_EQ(aResult.NbSegments(), 0);
}
