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

#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>
#include <TopAbs_State.hxx>
#include <TopoDS_Shape.hxx>

#include <gtest/gtest.h>

TEST(BRepClass3d_SolidClassifierTest, PointInside_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(5.0, 5.0, 5.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_IN) << "Point (5,5,5) should be inside the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointOutside_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(20.0, 20.0, 20.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_OUT) << "Point (20,20,20) should be outside the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointOnFace_Box)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.Perform(gp_Pnt(5.0, 5.0, 0.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_ON)
    << "Point (5,5,0) should be on the bottom face of the box";
}

TEST(BRepClass3d_SolidClassifierTest, PointInside_Sphere)
{
  BRepPrimAPI_MakeSphere aMakeSphere(10.0);
  const TopoDS_Shape&    aSphere = aMakeSphere.Shape();
  ASSERT_TRUE(aMakeSphere.IsDone()) << "Sphere creation failed";

  BRepClass3d_SolidClassifier aClassifier(aSphere);
  aClassifier.Perform(gp_Pnt(0.0, 0.0, 0.0), Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_IN) << "Origin should be inside the sphere";
}

TEST(BRepClass3d_SolidClassifierTest, PerformInfinitePoint)
{
  BRepPrimAPI_MakeBox aMakeBox(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aBox = aMakeBox.Shape();
  ASSERT_TRUE(aMakeBox.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier aClassifier(aBox);
  aClassifier.PerformInfinitePoint(Precision::Confusion());

  EXPECT_EQ(aClassifier.State(), TopAbs_OUT) << "Infinite point should be outside the box";
}

namespace
{
// Points on a grid that covers the shape and its surroundings, including points on faces,
// edges and vertices of axis-aligned shapes
void classifyGrid(BRepClass3d_SolidClassifier&            theClassifier,
                  const double                            theMin,
                  const double                            theMax,
                  const double                            theStep,
                  NCollection_LinearVector<TopAbs_State>& theStates)
{
  for (double aX = theMin; aX <= theMax; aX += theStep)
  {
    for (double aY = theMin; aY <= theMax; aY += theStep)
    {
      for (double aZ = theMin; aZ <= theMax; aZ += theStep)
      {
        theClassifier.Perform(gp_Pnt(aX, aY, aZ), Precision::Confusion());
        theStates.Append(theClassifier.State());
      }
    }
  }
}

void classifyGridFresh(const TopoDS_Shape&                     theShape,
                       const double                            theMin,
                       const double                            theMax,
                       const double                            theStep,
                       NCollection_LinearVector<TopAbs_State>& theStates)
{
  for (double aX = theMin; aX <= theMax; aX += theStep)
  {
    for (double aY = theMin; aY <= theMax; aY += theStep)
    {
      for (double aZ = theMin; aZ <= theMax; aZ += theStep)
      {
        BRepClass3d_SolidClassifier aClassifier(theShape);
        aClassifier.Perform(gp_Pnt(aX, aY, aZ), Precision::Confusion());
        theStates.Append(aClassifier.State());
      }
    }
  }
}

void expectSameStates(const NCollection_LinearVector<TopAbs_State>& theReused,
                      const NCollection_LinearVector<TopAbs_State>& theFresh)
{
  ASSERT_EQ(theReused.Size(), theFresh.Size());
  for (size_t anIndex = 0; anIndex < theReused.Size(); ++anIndex)
  {
    EXPECT_EQ(theReused[anIndex], theFresh[anIndex]) << "Point " << anIndex;
  }
}
} // namespace

// A classifier reused for many points must give the same states as a new classifier per point
TEST(BRepClass3d_SolidClassifierTest, ReusedClassifierMatchesFresh_Cylinder)
{
  BRepPrimAPI_MakeCylinder aMakeCylinder(gp_Ax2(gp_Pnt(5.0, 5.0, 0.0), gp::DZ()), 5.0, 10.0);
  const TopoDS_Shape&      aCylinder = aMakeCylinder.Shape();
  ASSERT_TRUE(aMakeCylinder.IsDone()) << "Cylinder creation failed";

  NCollection_LinearVector<TopAbs_State> aReused, aFresh;
  BRepClass3d_SolidClassifier            aClassifier(aCylinder);
  classifyGrid(aClassifier, -2.5, 12.5, 2.5, aReused);
  classifyGridFresh(aCylinder, -2.5, 12.5, 2.5, aFresh);
  expectSameStates(aReused, aFresh);
}

// Loading another shape must drop everything kept for the previous one
TEST(BRepClass3d_SolidClassifierTest, ReloadedClassifierMatchesFresh_Box)
{
  BRepPrimAPI_MakeBox aMakeFirst(gp_Pnt(0.0, 0.0, 0.0), 10.0, 10.0, 10.0);
  BRepPrimAPI_MakeBox aMakeSecond(gp_Pnt(5.0, 5.0, 5.0), 10.0, 10.0, 10.0);
  const TopoDS_Shape& aFirst  = aMakeFirst.Shape();
  const TopoDS_Shape& aSecond = aMakeSecond.Shape();
  ASSERT_TRUE(aMakeFirst.IsDone() && aMakeSecond.IsDone()) << "Box creation failed";

  BRepClass3d_SolidClassifier            aClassifier(aFirst);
  NCollection_LinearVector<TopAbs_State> aFirstStates;
  classifyGrid(aClassifier, -5.0, 20.0, 5.0, aFirstStates);

  aClassifier.Load(aSecond);
  NCollection_LinearVector<TopAbs_State> aReused, aFresh;
  classifyGrid(aClassifier, -5.0, 20.0, 5.0, aReused);
  classifyGridFresh(aSecond, -5.0, 20.0, 5.0, aFresh);
  expectSameStates(aReused, aFresh);
}
