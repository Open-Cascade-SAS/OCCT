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

#include <GeomConvert_CanonicalFit.hxx>

#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
//! Points of a cone (semi angle 0: cylinder) on given part of turn.
NCollection_Array1<gp_XYZ> revolutionPoints(const gp_Ax3& thePosition,
                                            const double  theRadius,
                                            const double  theSemiAngle,
                                            const double  theHeight,
                                            const double  theTurn)
{
  constexpr int              THE_NB = 10;
  NCollection_Array1<gp_XYZ> aPoints(1, THE_NB * THE_NB);
  for (int i = 0; i < THE_NB; ++i)
  {
    for (int j = 0; j < THE_NB; ++j)
    {
      const double anU                 = theTurn * i / (THE_NB - 1);
      const double aZ                  = theHeight * j / (THE_NB - 1);
      const double aRho                = theRadius + aZ * std::tan(theSemiAngle);
      aPoints.ChangeAt(i * THE_NB + j) = thePosition.Location().XYZ()
                                         + thePosition.XDirection().XYZ() * (aRho * std::cos(anU))
                                         + thePosition.YDirection().XYZ() * (aRho * std::sin(anU))
                                         + thePosition.Direction().XYZ() * aZ;
    }
  }
  return aPoints;
}

//! Largest distance from points to a cone or a cylinder.
double gapRevolution(const NCollection_Array1<gp_XYZ>& thePoints,
                     const gp_Ax3&                     thePosition,
                     const double                      theRadius,
                     const double                      theSemiAngle)
{
  double aGap = 0.0;
  for (const gp_XYZ& aPoint : thePoints)
  {
    const gp_XYZ aP   = aPoint - thePosition.Location().XYZ();
    const double aZ   = aP.Dot(thePosition.Direction().XYZ());
    const double aRho = (aP - thePosition.Direction().XYZ() * aZ).Modulus();
    aGap =
      std::max(aGap,
               std::abs((aRho - theRadius) * std::cos(theSemiAngle) - aZ * std::sin(theSemiAngle)));
  }
  return aGap;
}

const gp_Ax3 THE_POSITION(gp_Pnt(3.0, -2.0, 5.0), gp_Dir(0.2, -0.3, 1.0));
} // namespace

TEST(GeomConvert_CanonicalFitTest, Perform_CylinderFromInexactEstimate_Recovered)
{
  const NCollection_Array1<gp_XYZ> aPoints   = revolutionPoints(THE_POSITION, 7.0, 0.0, 4.0, M_PI);
  gp_Ax3                           aPosition = THE_POSITION;
  aPosition.SetLocation(gp_Pnt(3.5, -2.4, 5.3));
  double aRadius = 8.0, anAngle = 0.0;
  ASSERT_TRUE(GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Cylinder,
                                                GeomConvert_CanonicalFit::Stage::FromEstimate,
                                                aPoints,
                                                aPosition,
                                                aRadius,
                                                anAngle));
  EXPECT_NEAR(aRadius, 7.0, 1.0e-8);
  EXPECT_LT(gapRevolution(aPoints, aPosition, aRadius, 0.0), 1.0e-8);
}

TEST(GeomConvert_CanonicalFitTest, Perform_CylinderWithInexactAxis_NeedsFreeAxis)
{
  const NCollection_Array1<gp_XYZ> aPoints = revolutionPoints(THE_POSITION, 7.0, 0.0, 4.0, M_PI);
  gp_Ax3                           aPosition(THE_POSITION.Location(), gp_Dir(0.23, -0.33, 1.0));
  double                           aRadius = 7.0, anAngle = 0.0;
  ASSERT_TRUE(GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Cylinder,
                                                GeomConvert_CanonicalFit::Stage::FreeAxis,
                                                aPoints,
                                                aPosition,
                                                aRadius,
                                                anAngle));
  EXPECT_LT(gapRevolution(aPoints, aPosition, aRadius, 0.0), 1.0e-8);
}

TEST(GeomConvert_CanonicalFitTest, Perform_ConeFromPointsWithBadEstimate_Recovered)
{
  const NCollection_Array1<gp_XYZ> aPoints   = revolutionPoints(THE_POSITION, 2.0, 0.5, 3.0, 0.5);
  gp_Ax3                           aPosition = THE_POSITION;
  aPosition.SetLocation(gp_Pnt(13.0, 8.0, -5.0));
  double aRadius = 50.0, anAngle = 1.2;
  ASSERT_TRUE(GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Cone,
                                                GeomConvert_CanonicalFit::Stage::FromPoints,
                                                aPoints,
                                                aPosition,
                                                aRadius,
                                                anAngle));
  EXPECT_NEAR(anAngle, 0.5, 1.0e-7);
  EXPECT_LT(gapRevolution(aPoints, aPosition, aRadius, anAngle), 1.0e-7);
}

TEST(GeomConvert_CanonicalFitTest, Perform_NearlyPlaneCone_Recovered)
{
  const double                     aTrueAngle = 89.0 * M_PI / 180.0;
  const NCollection_Array1<gp_XYZ> aPoints =
    revolutionPoints(THE_POSITION, 2.0, aTrueAngle, 0.1, 2.0 * M_PI);
  gp_Ax3 aPosition = THE_POSITION;
  double aRadius = 2.1, anAngle = aTrueAngle - 0.01;
  ASSERT_TRUE(GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Cone,
                                                GeomConvert_CanonicalFit::Stage::FromEstimate,
                                                aPoints,
                                                aPosition,
                                                aRadius,
                                                anAngle));
  EXPECT_LT(gapRevolution(aPoints, aPosition, aRadius, anAngle), 1.0e-7);
}

TEST(GeomConvert_CanonicalFitTest, Perform_LargeSphereSmallPatch_Recovered)
{
  const double               aTrueRadius = 3.0e4;
  NCollection_Array1<gp_XYZ> aPoints(1, 100);
  for (int i = 0; i < 100; ++i)
  {
    const double anU = 1.0e-3 * (i % 10) / 9.0;
    const double aV  = 1.0e-3 * (i / 10) / 9.0;
    aPoints.ChangeAt(i) =
      gp_XYZ(std::cos(aV) * std::cos(anU), std::cos(aV) * std::sin(anU), std::sin(aV))
      * aTrueRadius;
  }
  gp_Ax3 aPosition(gp_Pnt(1.0, 0.5, -0.5), gp_Dir(0.0, 0.0, 1.0));
  double aRadius = aTrueRadius + 2.0, anAngle = 0.0;
  ASSERT_TRUE(GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Sphere,
                                                GeomConvert_CanonicalFit::Stage::FromEstimate,
                                                aPoints,
                                                aPosition,
                                                aRadius,
                                                anAngle));
  for (const gp_XYZ& aPoint : aPoints)
  {
    EXPECT_NEAR((aPoint - aPosition.Location().XYZ()).Modulus(), aRadius, 1.0e-6);
  }
}

TEST(GeomConvert_CanonicalFitTest, Perform_MaxDistance_NotLargerThanLeastSquares)
{
  NCollection_Array1<gp_XYZ> aPoints = revolutionPoints(THE_POSITION, 7.0, 0.0, 4.0, M_PI);
  // One point off surface.
  aPoints.ChangeAt(0) += THE_POSITION.XDirection().XYZ() * 0.1;
  gp_Ax3 aPosition = THE_POSITION;
  double aRadius = 7.0, anAngle = 0.0;
  ASSERT_TRUE(GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Cylinder,
                                                GeomConvert_CanonicalFit::Stage::FreeAxis,
                                                aPoints,
                                                aPosition,
                                                aRadius,
                                                anAngle));
  const double aLeastSquaresGap = gapRevolution(aPoints, aPosition, aRadius, 0.0);
  ASSERT_TRUE(GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Cylinder,
                                                GeomConvert_CanonicalFit::Stage::MaxDistance,
                                                aPoints,
                                                aPosition,
                                                aRadius,
                                                anAngle));
  EXPECT_LT(gapRevolution(aPoints, aPosition, aRadius, 0.0), 0.9 * aLeastSquaresGap);
}

TEST(GeomConvert_CanonicalFitTest, Perform_TooFewPoints_ArgumentsNotChanged)
{
  NCollection_Array1<gp_XYZ> aPoints(1, 2);
  aPoints(1) = gp_XYZ(1.0, 0.0, 0.0);
  aPoints(2) = gp_XYZ(0.0, 1.0, 0.0);
  gp_Ax3 aPosition;
  double aRadius = 2.0, anAngle = 0.0;
  EXPECT_FALSE(GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Cylinder,
                                                 GeomConvert_CanonicalFit::Stage::FromEstimate,
                                                 aPoints,
                                                 aPosition,
                                                 aRadius,
                                                 anAngle));
  EXPECT_EQ(aRadius, 2.0);
}
