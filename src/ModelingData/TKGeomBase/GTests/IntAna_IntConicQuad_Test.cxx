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

#include <gp_Cone.hxx>
#include <gp_Ax2.hxx>
#include <IntAna_IntLinTorus.hxx>
#include <gp_Torus.hxx>
#include <gp_Sphere.hxx>
#include <gp_Lin.hxx>
#include <gp_Ax3.hxx>
#include <gp_Circ.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Dir.hxx>
#include <gp_Elips.hxx>
#include <gp_Elips2d.hxx>
#include <gp_Hypr.hxx>
#include <gp_Parab.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <IntAna2d_AnaIntersection.hxx>
#include <IntAna2d_Conic.hxx>
#include <IntAna_IntConicQuad.hxx>
#include <IntAna_Quadric.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
//! Plane of a conic in a general position.
gp_Ax2 conicFrame(const int theIndex)
{
  const gp_Dir aNormal(std::sin(0.7 * theIndex), std::cos(1.3 * theIndex), 0.4);
  const gp_Dir aX = aNormal.Crossed(gp_Dir(0.3, 0.2, std::sin(0.9 * theIndex) + 1.5));
  return gp_Ax2(gp_Pnt(1.0, -2.0, 0.5), aNormal, aX);
}
} // namespace

//==================================================================================================

// Axis of cylinder is parallel to axis of parabola: equation is of degree 2.
TEST(IntAna_IntConicQuadTest, ParabolaCylinder_ParallelAxes_TwoPoints)
{
  for (int anIndex = 0; anIndex < 200; ++anIndex)
  {
    const gp_Ax2      aFrame = conicFrame(anIndex);
    const gp_Cylinder aCylinder(gp_Ax3(aFrame.Location(), aFrame.XDirection(), aFrame.YDirection()),
                                3.0);

    const IntAna_IntConicQuad anIntersection(gp_Parab(aFrame, 1.0), IntAna_Quadric(aCylinder));

    ASSERT_TRUE(anIntersection.IsDone()) << anIndex;
    ASSERT_EQ(anIntersection.NbPoints(), 2) << anIndex;
    EXPECT_NEAR(std::abs(anIntersection.ParamOnConic(1)), 3.0, 1.0e-9) << anIndex;
    EXPECT_NEAR(std::abs(anIntersection.ParamOnConic(2)), 3.0, 1.0e-9) << anIndex;
  }
}

//==================================================================================================

// Axis of cylinder is parallel to an asymptote: one point remains.
TEST(IntAna_IntConicQuadTest, HyperbolaCylinder_AxisAlongAsymptote_OnePoint)
{
  const double aMajor     = 3.0;
  const double aMinor     = 2.0;
  const double aRadius    = 0.5;
  const double aParameter = -std::log(aRadius * std::hypot(aMajor, aMinor) / (aMajor * aMinor));
  for (int anIndex = 0; anIndex < 200; ++anIndex)
  {
    const gp_Ax2      aFrame = conicFrame(anIndex);
    const gp_Dir      anAsymptote(gp_Vec(aFrame.XDirection()) * aMajor
                             + gp_Vec(aFrame.YDirection()) * aMinor);
    const gp_Cylinder aCylinder(gp_Ax3(aFrame.Location(), anAsymptote, aFrame.Direction()),
                                aRadius);

    const IntAna_IntConicQuad anIntersection(gp_Hypr(aFrame, aMajor, aMinor),
                                             IntAna_Quadric(aCylinder));

    ASSERT_TRUE(anIntersection.IsDone()) << anIndex;
    ASSERT_EQ(anIntersection.NbPoints(), 1) << anIndex;
    EXPECT_NEAR(anIntersection.ParamOnConic(1), aParameter, 1.0e-9) << anIndex;
  }
}

//==================================================================================================

// Contact must also be found if rounding errors of coefficients remove common root.
TEST(IntAna_IntConicQuadTest, ParabolaCylinder_Tangent_FindsContact)
{
  for (int anIndex = 0; anIndex < 200; ++anIndex)
  {
    // Vertex of parabola touches cylinder from outside.
    const gp_Ax2      aFrame  = conicFrame(anIndex);
    const gp_Pnt      aCenter = aFrame.Location().Translated(gp_Vec(aFrame.XDirection()) * -3.0);
    const gp_Cylinder aCylinder(gp_Ax3(aCenter, aFrame.YDirection(), aFrame.XDirection()), 3.0);

    const IntAna_IntConicQuad anIntersection(gp_Parab(aFrame, 1.0), IntAna_Quadric(aCylinder));

    ASSERT_TRUE(anIntersection.IsDone()) << anIndex;
    ASSERT_GE(anIntersection.NbPoints(), 1) << anIndex;
    EXPECT_LT(anIntersection.Point(1).Distance(aFrame.Location()), 1.0e-5) << anIndex;
  }
}

//==================================================================================================

TEST(IntAna_IntConicQuadTest, LineSphere_Tangent_FindsContact)
{
  for (int anIndex = 0; anIndex < 200; ++anIndex)
  {
    const gp_Ax2    aFrame = conicFrame(anIndex);
    const gp_Sphere aSphere(gp_Ax3(aFrame.Location(), gp::DZ()), 3.0);
    const gp_Pnt    aContact = aFrame.Location().Translated(gp_Vec(aFrame.XDirection()) * 3.0);
    const gp_Lin    aLine(aContact.Translated(gp_Vec(aFrame.YDirection()) * -1.7),
                       aFrame.YDirection());

    const IntAna_IntConicQuad anIntersection(aLine, IntAna_Quadric(aSphere));

    ASSERT_TRUE(anIntersection.IsDone()) << anIndex;
    ASSERT_EQ(anIntersection.NbPoints(), 2) << anIndex;
    EXPECT_LT(anIntersection.Point(1).Distance(aContact), 1.0e-5) << anIndex;
    EXPECT_LT(anIntersection.Point(2).Distance(aContact), 1.0e-5) << anIndex;
  }
}

//==================================================================================================

TEST(IntAna_IntLinTorusTest, TangentToOuterEquator_FindsContact)
{
  for (int anIndex = 0; anIndex < 200; ++anIndex)
  {
    const gp_Ax2   aFrame = conicFrame(anIndex);
    const gp_Torus aTorus(gp_Ax3(aFrame), 5.0, 1.0);
    const gp_Pnt   aContact = aFrame.Location().Translated(gp_Vec(aFrame.XDirection()) * 6.0);
    const gp_Lin   aLine(aContact.Translated(gp_Vec(aFrame.YDirection()) * -1.7),
                       aFrame.YDirection());

    const IntAna_IntLinTorus anIntersection(aLine, aTorus);

    ASSERT_TRUE(anIntersection.IsDone()) << anIndex;
    ASSERT_GE(anIntersection.NbPoints(), 1) << anIndex;
    EXPECT_LT(anIntersection.Value(1).Distance(aContact), 1.0e-5) << anIndex;
  }
}

//==================================================================================================

TEST(IntAna_IntConicQuadTest, ConicInQuadric_IsReported)
{
  const gp_Ax2              aFrame(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0));
  const IntAna_Quadric      aSphere(gp_Sphere(gp_Ax3(aFrame), 2.0));
  const IntAna_IntConicQuad aCircle(gp_Circ(aFrame, 2.0), aSphere);
  ASSERT_TRUE(aCircle.IsDone());
  EXPECT_TRUE(aCircle.IsInQuadric());

  // Section of a cylinder of radius 1 by a plane at 45 degrees.
  const gp_Ax2 aTilted(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(-1.0, 0.0, 1.0), gp_Dir(1.0, 0.0, 1.0));
  const IntAna_Quadric      aCylinder(gp_Cylinder(gp_Ax3(aFrame), 1.0));
  const IntAna_IntConicQuad anEllipse(gp_Elips(aTilted, std::sqrt(2.0), 1.0), aCylinder);
  ASSERT_TRUE(anEllipse.IsDone());
  EXPECT_TRUE(anEllipse.IsInQuadric());

  const IntAna_IntConicQuad aSmallCircle(gp_Circ(aFrame, 1.0), aSphere);
  ASSERT_TRUE(aSmallCircle.IsDone());
  EXPECT_FALSE(aSmallCircle.IsInQuadric());
  EXPECT_EQ(aSmallCircle.NbPoints(), 0);
}

//==================================================================================================

TEST(IntAna2d_AnaIntersectionTest, EqualConics_AreIdentical)
{
  const gp_Ax22d                 anAxes;
  const gp_Circ2d                aCircle(anAxes, 2.0);
  const IntAna2d_AnaIntersection aCircles(aCircle, IntAna2d_Conic(aCircle));
  ASSERT_TRUE(aCircles.IsDone());
  EXPECT_TRUE(aCircles.IdenticalElements());

  const gp_Elips2d               anEllipse(anAxes, 2.0, 1.0);
  const IntAna2d_AnaIntersection anEllipses(anEllipse, IntAna2d_Conic(anEllipse));
  ASSERT_TRUE(anEllipses.IsDone());
  EXPECT_TRUE(anEllipses.IdenticalElements());
}

//==================================================================================================

// Conic lies on quadric: all coefficients of equation are rounding errors.
TEST(IntAna_IntConicQuadTest, ConicOnQuadric_AnySize_IsInQuadric)
{
  for (const double aSize : {1.0e-2, 1.0, 1.0e2, 1.0e4})
  {
    for (int anIndex = 0; anIndex < 100; ++anIndex)
    {
      SCOPED_TRACE(testing::Message() << "size " << aSize << " case " << anIndex);
      gp_Ax2 aFrame = conicFrame(anIndex);
      aFrame.SetLocation(gp_Pnt(aFrame.Location().XYZ() * aSize));
      const gp_Ax3 anAxes(aFrame);
      const auto   aShifted = [&](const double theHeight) {
        return aFrame.Translated(gp_Vec(aFrame.Direction()) * theHeight * aSize);
      };

      const gp_Circ aSphereCircle(aShifted(0.6), 0.8 * aSize);
      const gp_Circ aCylinderCircle(aShifted(0.7), 1.3 * aSize);
      const gp_Circ aConeCircle(aShifted(0.5), (1.1 + 0.5 * std::tan(0.4)) * aSize);
      EXPECT_TRUE(
        IntAna_IntConicQuad(aSphereCircle, IntAna_Quadric(gp_Sphere(anAxes, aSize))).IsInQuadric());
      EXPECT_TRUE(
        IntAna_IntConicQuad(aCylinderCircle, IntAna_Quadric(gp_Cylinder(anAxes, 1.3 * aSize)))
          .IsInQuadric());
      EXPECT_TRUE(
        IntAna_IntConicQuad(aConeCircle, IntAna_Quadric(gp_Cone(anAxes, 0.4, 1.1 * aSize)))
          .IsInQuadric());

      // Section of cylinder by a plane inclined by 0.5.
      const gp_Vec aNormal =
        gp_Vec(aFrame.Direction()) * std::cos(0.5) - gp_Vec(aFrame.XDirection()) * std::sin(0.5);
      const gp_Vec aMajor =
        gp_Vec(aFrame.XDirection()) * std::cos(0.5) + gp_Vec(aFrame.Direction()) * std::sin(0.5);
      const gp_Elips anEllipse(gp_Ax2(aFrame.Location(), gp_Dir(aNormal), gp_Dir(aMajor)),
                               1.3 * aSize / std::cos(0.5),
                               1.3 * aSize);
      EXPECT_TRUE(IntAna_IntConicQuad(anEllipse, IntAna_Quadric(gp_Cylinder(anAxes, 1.3 * aSize)))
                    .IsInQuadric());

      // A circle moved by a hundredth of its radius crosses cylinder at two points.
      gp_Circ aMoved = aCylinderCircle;
      aMoved.Translate(gp_Vec(aFrame.XDirection()) * 0.01 * aSize);
      const IntAna_IntConicQuad aCrossing(aMoved, IntAna_Quadric(gp_Cylinder(anAxes, 1.3 * aSize)));
      ASSERT_TRUE(aCrossing.IsDone());
      EXPECT_FALSE(aCrossing.IsInQuadric());
      EXPECT_EQ(aCrossing.NbPoints(), 2);
    }
  }
}
