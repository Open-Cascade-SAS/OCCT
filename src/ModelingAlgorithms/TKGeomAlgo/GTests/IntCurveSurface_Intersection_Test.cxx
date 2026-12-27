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

#include <IntCurveSurface_Intersection.hxx>
#include <IntCurveSurface_IntersectionPoint.hxx>
#include <IntCurveSurface_TransitionOnCurve.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

namespace
{
//! Result container with public point storage.
class PointStore : public IntCurveSurface_Intersection
{
public:
  //! Stores point with given parameters and marks result as done.
  void Add(const double                            theU,
           const double                            theV,
           const double                            theW,
           const IntCurveSurface_TransitionOnCurve theTransition,
           const double                            theParamResolution);
};

//==================================================================================================

void PointStore::Add(const double                            theU,
                     const double                            theV,
                     const double                            theW,
                     const IntCurveSurface_TransitionOnCurve theTransition,
                     const double                            theParamResolution)
{
  Append(IntCurveSurface_IntersectionPoint(gp_Pnt(theU, theV, theW),
                                           theU,
                                           theV,
                                           theW,
                                           theTransition),
         theParamResolution);
  done = true;
}
} // namespace

TEST(IntCurveSurface_IntersectionTest, Append_WithinResolution_MergesPoints)
{
  PointStore aStore;
  aStore.Add(0.5, 0.25, 1.0, IntCurveSurface_In, 1.e-8);
  aStore.Add(0.5 + 4.e-9, 0.25 - 4.e-9, 1.0 + 4.e-9, IntCurveSurface_In, 1.e-8);
  EXPECT_EQ(aStore.NbPoints(), 1);
}

TEST(IntCurveSurface_IntersectionTest, Append_OneParameterOutsideResolution_KeepsBoth)
{
  PointStore aStore;
  aStore.Add(0.5, 0.25, 1.0, IntCurveSurface_In, 1.e-8);
  aStore.Add(0.5, 0.25, 1.0 + 4.e-8, IntCurveSurface_In, 1.e-8);
  EXPECT_EQ(aStore.NbPoints(), 2);
}

TEST(IntCurveSurface_IntersectionTest, Append_DifferentTransition_KeepsBoth)
{
  PointStore aStore;
  aStore.Add(0.5, 0.25, 1.0, IntCurveSurface_In, 1.e-8);
  aStore.Add(0.5, 0.25, 1.0, IntCurveSurface_Out, 1.e-8);
  EXPECT_EQ(aStore.NbPoints(), 2);
}

TEST(IntCurveSurface_IntersectionTest, Append_ZeroResolution_MergesOnlyEqualPoints)
{
  PointStore aStore;
  aStore.Add(0.5, 0.25, 1.0, IntCurveSurface_In, 0.0);
  aStore.Add(0.5, 0.25, 1.0 + 4.e-9, IntCurveSurface_In, 0.0);
  aStore.Add(0.5, 0.25, 1.0, IntCurveSurface_In, 0.0);
  ASSERT_EQ(aStore.NbPoints(), 2);
  EXPECT_EQ(aStore.Point(1).W(), 1.0);
  EXPECT_EQ(aStore.Point(2).W(), 1.0 + 4.e-9);
}
