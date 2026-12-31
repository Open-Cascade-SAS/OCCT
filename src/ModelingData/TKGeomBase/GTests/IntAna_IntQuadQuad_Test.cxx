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

#include <ElSLib.hxx>
#include <IntAna_Curve.hxx>
#include <IntAna_IntQuadQuad.hxx>
#include <IntAna2d_AnaIntersection.hxx>
#include <IntAna_QuadQuadGeo.hxx>
#include <IntAna_Quadric.hxx>
#include <gp_Sphere.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Cone.hxx>
#include <gp_Pln.hxx>
#include <gp_Ax3.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

class IntAna_IntQuadQuad_Test : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Set up common geometric objects for tests
    gp_Pnt anOrigin(0, 0, 0);
    gp_Dir aZDir(gp_Dir::D::Z);
    gp_Dir anXDir(gp_Dir::D::X);
    gp_Ax3 anAxis(anOrigin, aZDir, anXDir);

    // Create sphere at origin with radius 5
    mySphere1 = gp_Sphere(anAxis, 5.0);

    // Create cylinder with axis along Z, radius 3
    myCylinder1 = gp_Cylinder(anAxis, 3.0);

    // Create cone with semi-angle 30 degrees
    myCone1 = gp_Cone(anAxis, M_PI / 6, 2.0);

    // Create plane at Z = 2
    gp_Pnt aPlaneOrigin(0, 0, 2);
    myPlane1 = gp_Pln(aPlaneOrigin, aZDir);
  }

  gp_Sphere   mySphere1;
  gp_Cylinder myCylinder1;
  gp_Cone     myCone1;
  gp_Pln      myPlane1;
};

// Test basic intersection functionality - Cylinder vs Quadric (sphere)
TEST_F(IntAna_IntQuadQuad_Test, CylinderVsSphereIntersection)
{
  IntAna_Quadric aSphereQuad(mySphere1);

  IntAna_IntQuadQuad anIntersector(myCylinder1, aSphereQuad, 1e-7);

  // Should have intersection curves
  EXPECT_TRUE(anIntersector.IsDone());
  EXPECT_FALSE(anIntersector.IdenticalElements());

  // Should have intersection curves for cylinder-sphere case
  EXPECT_GT(anIntersector.NbCurve(), 0);

  // Test that we can access all curves without exceptions
  for (int i = 1; i <= anIntersector.NbCurve(); i++)
  {
    // This should not throw any exceptions - just verify we can access the curve
    EXPECT_NO_THROW(anIntersector.Curve(i));
  }
}

// Test NextCurve functionality - the main test for our bug fix
TEST_F(IntAna_IntQuadQuad_Test, NextCurveMethodCorrectness)
{
  IntAna_Quadric aSphereQuad(mySphere1);

  IntAna_IntQuadQuad anIntersector(myCylinder1, aSphereQuad, 1e-7);

  EXPECT_TRUE(anIntersector.IsDone());

  // Test HasNextCurve and NextCurve for valid indices
  for (int i = 1; i <= anIntersector.NbCurve(); i++)
  {
    // These methods should not crash and should return consistent results
    bool aHasNext = anIntersector.HasNextCurve(i);

    if (aHasNext) // Only test NextCurve when HasNextCurve is true
    {
      bool anOpposite;
      int  aNextIdx = anIntersector.NextCurve(i, anOpposite);

      // Next curve index should be valid
      EXPECT_GT(aNextIdx, 0);
      EXPECT_LE(aNextIdx, anIntersector.NbCurve());
      EXPECT_NE(aNextIdx, i); // Should not point to itself
    }
  }
}

// Test edge cases and boundary conditions
TEST_F(IntAna_IntQuadQuad_Test, NextCurveBoundaryConditions)
{
  IntAna_Quadric aSphereQuad(mySphere1);

  IntAna_IntQuadQuad anIntersector(myCylinder1, aSphereQuad, 1e-7);

  EXPECT_TRUE(anIntersector.IsDone());

  // Test with invalid indices (should throw exceptions)
  EXPECT_THROW(anIntersector.HasNextCurve(0), Standard_OutOfRange);
  EXPECT_THROW(anIntersector.HasNextCurve(anIntersector.NbCurve() + 1), Standard_OutOfRange);

  // Test NextCurve on curves that don't have next curves
  for (int i = 1; i <= anIntersector.NbCurve(); i++)
  {
    if (!anIntersector.HasNextCurve(i)) // Only test exception when HasNextCurve is false
    {
      bool anOpposite;
      EXPECT_THROW(anIntersector.NextCurve(i, anOpposite), Standard_DomainError);
    }
  }
}

// Test specific geometric configuration that creates connected curves
TEST_F(IntAna_IntQuadQuad_Test, ConnectedCurvesScenario)
{
  // Create two spheres that intersect in a circle
  gp_Pnt aCenter1(0, 0, 0);
  gp_Pnt aCenter2(3, 0, 0); // Overlapping spheres
  gp_Dir aZDir(gp_Dir::D::Z);
  gp_Dir anXDir(gp_Dir::D::X);
  gp_Ax3 anAxis1(aCenter1, aZDir, anXDir);
  gp_Ax3 anAxis2(aCenter2, aZDir, anXDir);

  gp_Sphere aSphere1(anAxis1, 2.0);
  gp_Sphere aSphere2(anAxis2, 2.0);

  IntAna_Quadric aSphere2Quad(aSphere2);

  IntAna_IntQuadQuad anIntersector;
  anIntersector.Perform(gp_Cylinder(anAxis1, 2.0), aSphere2Quad, 1e-7);

  EXPECT_TRUE(anIntersector.IsDone());

  EXPECT_FALSE(anIntersector.IdenticalElements());

  // Verify that NextCurve method works correctly for each curve
  for (int i = 1; i <= anIntersector.NbCurve(); i++)
  {
    if (anIntersector.HasNextCurve(i)) // Only test NextCurve when HasNextCurve is true
    {
      bool anOpposite;
      int  aNextIdx = anIntersector.NextCurve(i, anOpposite);

      // Validate the result
      EXPECT_GT(aNextIdx, 0);
      EXPECT_LE(aNextIdx, anIntersector.NbCurve());

      // Test consistency: if curve i connects to j, then j should connect back
      // (though possibly with different opposite flag)
      if (anIntersector.HasNextCurve(aNextIdx))
      {
        bool aReverseOpposite;
        int  aReverseNext = anIntersector.NextCurve(aNextIdx, aReverseOpposite);
        // This creates a circular reference which is geometrically possible
        EXPECT_GT(aReverseNext, 0);
        EXPECT_LE(aReverseNext, anIntersector.NbCurve());
      }
    }
  }
}

// Test the fix specifically - ensure we don't access out-of-bounds memory
TEST_F(IntAna_IntQuadQuad_Test, IndexingConsistencyTest)
{
  // This test specifically validates that HasNextCurve and NextCurve
  // use consistent indexing (both should use I-1 for 0-based arrays)

  IntAna_Quadric aSphereQuad(mySphere1); // Cylinder vs sphere intersection

  IntAna_IntQuadQuad anIntersector(myCylinder1, aSphereQuad, 1e-7);

  EXPECT_TRUE(anIntersector.IsDone());

  // Test all valid curve indices
  for (int i = 1; i <= anIntersector.NbCurve(); i++)
  {
    // These calls should be consistent and not crash
    bool aHasNext = anIntersector.HasNextCurve(i);

    if (aHasNext) // Only test NextCurve when HasNextCurve is true
    {
      bool anOpposite;
      // This should not crash or return invalid values
      int aNextIdx = anIntersector.NextCurve(i, anOpposite);

      EXPECT_GT(aNextIdx, 0);
      EXPECT_LE(aNextIdx, anIntersector.NbCurve());
    }
  }
}

// Regression test for near-tangent parallel cylinders.
// Very small chord between two theoretical lines must collapse to one line.
TEST_F(IntAna_IntQuadQuad_Test, CylinderCylinderNearTangent_CollapsesToSingleLine)
{
  gp_Pnt aCenter1(0.0, 0.0, 0.0);
  gp_Pnt aCenter2(2.0 - 1.0e-9, 0.0, 0.0);
  gp_Dir aZDir(gp_Dir::D::Z);
  gp_Dir anXDir(gp_Dir::D::X);
  gp_Ax3 anAxis1(aCenter1, aZDir, anXDir);
  gp_Ax3 anAxis2(aCenter2, aZDir, anXDir);

  gp_Cylinder aCyl1(anAxis1, 1.0);
  gp_Cylinder aCyl2(anAxis2, 1.0);

  IntAna_QuadQuadGeo anInter(aCyl1, aCyl2, 1.0e-4);

  EXPECT_TRUE(anInter.IsDone());
  EXPECT_EQ(anInter.TypeInter(), IntAna_Line);
  EXPECT_EQ(anInter.NbSolutions(), 1);
}

// Clear non-tangent case must keep two-line solution.
TEST_F(IntAna_IntQuadQuad_Test, CylinderCylinderNonTangent_HasTwoLines)
{
  gp_Pnt aCenter1(0.0, 0.0, 0.0);
  gp_Pnt aCenter2(1.8, 0.0, 0.0);
  gp_Dir aZDir(gp_Dir::D::Z);
  gp_Dir anXDir(gp_Dir::D::X);
  gp_Ax3 anAxis1(aCenter1, aZDir, anXDir);
  gp_Ax3 anAxis2(aCenter2, aZDir, anXDir);

  gp_Cylinder aCyl1(anAxis1, 1.0);
  gp_Cylinder aCyl2(anAxis2, 1.0);

  IntAna_QuadQuadGeo anInter(aCyl1, aCyl2, 1.0e-7);

  EXPECT_TRUE(anInter.IsDone());
  EXPECT_EQ(anInter.TypeInter(), IntAna_Line);
  EXPECT_EQ(anInter.NbSolutions(), 2);
}

// Sanity regression for the pre-existing skew external-tangent branch.
TEST_F(IntAna_IntQuadQuad_Test, CylinderCylinderSkewExternallyTangent_HasPoint)
{
  const double aR1   = 3.0;
  const double aR2   = 2.0;
  const double aDist = aR1 + aR2;

  gp_Ax3 anAxis1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir::D::Z, gp_Dir::D::X);
  gp_Ax3 anAxis2(gp_Pnt(0.0, aDist, 0.0), gp_Dir::D::X, gp_Dir::D::Y);

  gp_Cylinder aCyl1(anAxis1, aR1);
  gp_Cylinder aCyl2(anAxis2, aR2);

  IntAna_QuadQuadGeo anInter(aCyl1, aCyl2, 1.0e-7);

  ASSERT_TRUE(anInter.IsDone());
  ASSERT_EQ(anInter.TypeInter(), IntAna_Point);
  ASSERT_EQ(anInter.NbSolutions(), 1);

  const gp_Pnt aP = anInter.Point(1);
  EXPECT_NEAR(gp_Lin(aCyl1.Axis()).Distance(aP), aR1, 1.0e-7);
  EXPECT_NEAR(gp_Lin(aCyl2.Axis()).Distance(aP), aR2, 1.0e-7);
}

//==================================================================================================

// Double roots with a zero leading coefficient must not give an arc of zero length.
TEST(IntAna_IntQuadQuadArcTest, ConeCylinder_EveryCurveLiesOnBothSurfaces)
{
  const gp_Ax3      aConeAxes(gp_Pnt(1.0, 2.0, -1.0), gp_Dir(1.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0));
  const gp_Ax3      aCylinderAxes(gp_Pnt(-3.0, 2.0, -1.0),
                             gp_Dir(1.0, 0.0, 1.0),
                             gp_Dir(1.0, 0.0, -1.0));
  const gp_Cone     aCone(aConeAxes, M_PI / 4.0, 2.0);
  const gp_Cylinder aCylinder(aCylinderAxes, 1.0);

  IntAna_IntQuadQuad anIntersection(aCone, IntAna_Quadric(aCylinder), 1.0e-7);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_GT(anIntersection.NbCurve(), 0);

  for (int i = 1; i <= anIntersection.NbCurve(); ++i)
  {
    IntAna_Curve aCurve = anIntersection.Curve(i);
    double       aFirst = 0.0;
    double       aLast  = 0.0;
    aCurve.Domain(aFirst, aLast);
    EXPECT_GT(aLast - aFirst, 1.0e-6) << "curve " << i;
    const gp_Pnt aPoint = aCurve.Value(0.5 * (aFirst + aLast));
    EXPECT_NEAR(gp_Lin(aCylinder.Axis()).Distance(aPoint), aCylinder.Radius(), 1.0e-6)
      << "curve " << i;
    double aU = 0.0, aV = 0.0;
    ElSLib::Parameters(aCone, aPoint, aU, aV);
    EXPECT_LE(aPoint.Distance(ElSLib::Value(aU, aV, aCone)), 1.0e-6) << "curve " << i;
  }
}

// Internally tangent circles
// intersect at the X-axis point and both analytical parameters must be zero.
TEST(IntAna2d_AnaIntersectionTest, ModDataBug_23939_TangentCircleParameters)
{
  const gp_Ax2d   anXAxis(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
  const gp_Circ2d aCircle1(anXAxis, 10.0);
  const gp_Circ2d aCircle2(gp_Ax2d(gp_Pnt2d(7.0, 0.0), gp_Dir2d(1.0, 0.0)), 3.0);

  IntAna2d_AnaIntersection anIntersection(aCircle1, aCircle2);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbPoints(), 1);
  const IntAna2d_IntPoint& anIntersectionPoint = anIntersection.Point(1);
  EXPECT_NEAR(anIntersectionPoint.ParamOnFirst(), 0.0, 1.0e-15);
  EXPECT_NEAR(anIntersectionPoint.ParamOnSecond(), 0.0, 1.0e-15);
  EXPECT_NEAR(anIntersectionPoint.Value().X(), 10.0, 1.0e-12);
  EXPECT_NEAR(anIntersectionPoint.Value().Y(), 0.0, 1.0e-12);

  IntAna2d_AnaIntersection aReversedIntersection(aCircle2, aCircle1);
  ASSERT_TRUE(aReversedIntersection.IsDone());
  ASSERT_EQ(aReversedIntersection.NbPoints(), 1);
  const IntAna2d_IntPoint& aReversedPoint = aReversedIntersection.Point(1);
  EXPECT_NEAR(aReversedPoint.ParamOnFirst(), 0.0, 1.0e-15);
  EXPECT_NEAR(aReversedPoint.ParamOnSecond(), 0.0, 1.0e-15);
}

// Migrated from tests/bugs/moddata_3/bug24375. Nearly coincident equal circles
// must retain the two diametrically opposite analytical intersection points.
TEST(IntAna2d_AnaIntersectionTest, ModDataBug_24375_NearlyCoincidentCircleParameters)
{
  const gp_Circ2d aCircle1(gp_Ax2d(gp_Pnt2d(10.0, 0.0), gp_Dir2d(1.0, 0.0)), 100.0);
  const gp_Circ2d aCircle2(gp_Ax2d(gp_Pnt2d(10.00000000000001, 0.0), gp_Dir2d(1.0, 0.0)), 100.0);

  IntAna2d_AnaIntersection anIntersection(aCircle1, aCircle2);
  ASSERT_TRUE(anIntersection.IsDone());
  ASSERT_EQ(anIntersection.NbPoints(), 2);

  const double anExpectedParameters[2] = {M_PI / 2.0, 3.0 * M_PI / 2.0};
  for (int anIndex = 1; anIndex <= 2; ++anIndex)
  {
    const IntAna2d_IntPoint& anIntersectionPoint = anIntersection.Point(anIndex);
    EXPECT_NEAR(anIntersectionPoint.ParamOnFirst(), anExpectedParameters[anIndex - 1], 1.0e-7);
    EXPECT_NEAR(anIntersectionPoint.ParamOnSecond(), anExpectedParameters[anIndex - 1], 1.0e-7);
  }
}

//==================================================================================================

// Discriminant of this cone and cylinder pair has a double root at PI.
TEST(IntAna_IntQuadQuadTest, ConeCylinder_DoubleRootOfDiscriminantAtPi_IsDone)
{
  const gp_Cone     aCone(gp_Ax3(gp_Pnt(3.0, 3.0, -3.0), gp_Dir(1.0, -1.0, 0.0)), M_PI / 4.0, 3.0);
  const gp_Cylinder aCylinder(gp_Ax3(gp_Pnt(3.0, -3.0, 2.0), gp_Dir(1.0, 0.0, 0.0)), 3.0);

  const IntAna_IntQuadQuad anInter(aCone, IntAna_Quadric(aCylinder), 1.e-7);

  ASSERT_TRUE(anInter.IsDone());
  ASSERT_GT(anInter.NbCurve(), 0);
  for (int aCurveIndex = 1; aCurveIndex <= anInter.NbCurve(); ++aCurveIndex)
  {
    IntAna_Curve aCurve = anInter.Curve(aCurveIndex);
    double       aFirst = 0.0, aLast = 0.0;
    aCurve.Domain(aFirst, aLast);
    for (int i = 1; i < 10; ++i)
    {
      const gp_Pnt aPoint          = aCurve.Value(aFirst + (aLast - aFirst) * i / 10.0);
      const double aDistanceToAxis = gp_Lin(aCylinder.Axis()).Distance(aPoint);
      EXPECT_NEAR(aDistanceToAxis, aCylinder.Radius(), 1.e-6);
    }
  }
}

namespace
{
//! Cylinder and cone of semi-angle 45 degrees, and points where they touch without crossing.
struct TouchingPair
{
  gp_Cone     Cone;
  gp_Cylinder Cylinder;
  int         NbPoints;  //!< number of used entries in Points
  gp_Pnt      Points[2]; //!< expected points of contact
};

TouchingPair oneContact()
{
  const double aHalf = std::sqrt(0.5);
  return {
    gp_Cone(gp_Ax3(gp_Pnt(0, -1, 3), gp_Dir(-aHalf, 0, aHalf), gp_Dir(aHalf, 0, aHalf)),
            M_PI / 4,
            2.0),
    gp_Cylinder(gp_Ax3(gp_Pnt(0, -3, 1), gp_Dir(aHalf, 0, aHalf), gp_Dir(aHalf, 0, -aHalf)), 1.0),
    1,
    {gp_Pnt(0.5, -3.0 + aHalf, 2.5), gp_Pnt()}};
}

TouchingPair twoContacts()
{
  const double aHalf = std::sqrt(0.5);
  const double aRoot = std::sqrt(2.0);
  return {
    gp_Cone(gp_Ax3(gp_Pnt(-2, -2, 2), gp_Dir(-1, 0, 0), gp_Dir(0, 0, -1)), M_PI / 4, 2.0),
    gp_Cylinder(gp_Ax3(gp_Pnt(0, 3, 1), gp_Dir(0, aHalf, -aHalf), gp_Dir(0, -aHalf, -aHalf)), 2.0),
    2,
    {gp_Pnt(-aRoot, -1, 3), gp_Pnt(aRoot, -1, 3)}};
}

//! Checks that intersection is done and returns points of contact, in any order.
void checkContacts(const IntAna_IntQuadQuad& theInter, const TouchingPair& thePair)
{
  ASSERT_TRUE(theInter.IsDone());
  EXPECT_EQ(theInter.NbCurve(), 0);
  ASSERT_EQ(theInter.NbPnt(), thePair.NbPoints);
  for (int i = 0; i < thePair.NbPoints; ++i)
  {
    double aDistance = RealLast();
    for (int j = 1; j <= theInter.NbPnt(); ++j)
    {
      aDistance = std::min(aDistance, theInter.Point(j).Distance(thePair.Points[i]));
    }
    EXPECT_NEAR(aDistance, 0.0, 1.e-6);
  }
}
} // namespace

TEST(IntAna_IntQuadQuadTouchTest, IsolatedContacts_AreReturnedAsPoints)
{
  for (const TouchingPair& aPair : {oneContact(), twoContacts()})
  {
    checkContacts(IntAna_IntQuadQuad(aPair.Cone, IntAna_Quadric(aPair.Cylinder), 1.e-7), aPair);
    checkContacts(IntAna_IntQuadQuad(aPair.Cylinder, IntAna_Quadric(aPair.Cone), 1.e-7), aPair);
  }
}

// Touching cylinders give a point, separated ones nothing, overlapping ones a curve.
TEST(IntAna_IntQuadQuadTouchTest, SkewCylinders_SmallShiftToBothSides)
{
  for (const double aSize : {0.01, 1.0, 100.0, 1.0e4})
  {
    SCOPED_TRACE(aSize);
    const gp_Cylinder aFirst(gp_Ax3(gp::Origin(), gp::DZ()), aSize);
    const auto        anIntersect = [&](const double theGap) {
      const gp_Cylinder aSecond(
        gp_Ax3(gp_Pnt(3.0 * aSize + theGap, 0.0, 0.5 * aSize), gp_Dir(0.0, 1.0, 0.5)),
        2.0 * aSize);
      return IntAna_IntQuadQuad(aFirst, IntAna_Quadric(aSecond), 1.0e-7);
    };

    const IntAna_IntQuadQuad aContact = anIntersect(0.0);
    ASSERT_TRUE(aContact.IsDone());
    EXPECT_EQ(aContact.NbCurve(), 0);
    ASSERT_EQ(aContact.NbPnt(), 1);
    EXPECT_NEAR(aContact.Point(1).Distance(gp_Pnt(aSize, 0.0, 0.5 * aSize)), 0.0, 1.0e-7);

    for (const double aShift : {1.0e-6, 1.0e-4})
    {
      SCOPED_TRACE(aShift);
      const IntAna_IntQuadQuad aSeparated = anIntersect(aShift);
      ASSERT_TRUE(aSeparated.IsDone());
      EXPECT_EQ(aSeparated.NbCurve(), 0);
      EXPECT_EQ(aSeparated.NbPnt(), 0);

      const IntAna_IntQuadQuad anOverlap = anIntersect(-aShift);
      ASSERT_TRUE(anOverlap.IsDone());
      EXPECT_GT(anOverlap.NbCurve(), 0);
      EXPECT_EQ(anOverlap.NbPnt(), 0);
    }
  }
}

// A cylinder moved away from contact by more than tolerance has no point of contact.
TEST(IntAna_IntQuadQuadTouchTest, SeparatedSurfaces_HaveNoPoint)
{
  const TouchingPair aPair     = oneContact();
  const gp_XYZ       aAxis     = aPair.Cylinder.Axis().Direction().XYZ();
  const gp_XYZ       aFromAxis = aPair.Points[0].XYZ() - aPair.Cylinder.Location().XYZ();
  const gp_Dir       aNormal(aFromAxis - aAxis * aFromAxis.Dot(aAxis));
  for (const double aShift : {1.e-3, 1.e-6, -1.e-6, -1.e-3})
  {
    const gp_Cylinder aMoved = aPair.Cylinder.Translated(gp_Vec(aNormal) * aShift);
    for (const IntAna_IntQuadQuad& anInter :
         {IntAna_IntQuadQuad(aPair.Cone, IntAna_Quadric(aMoved), 1.e-7),
          IntAna_IntQuadQuad(aMoved, IntAna_Quadric(aPair.Cone), 1.e-7)})
    {
      SCOPED_TRACE(aShift);
      ASSERT_TRUE(anInter.IsDone());
      EXPECT_EQ(anInter.NbPnt(), 0);
    }
  }
}

//==================================================================================================

// Coefficients near 1.e7: rounding error at a root exceeds 1.e-8.
TEST(IntAna_IntQuadQuadLargeTest, CylinderSphere_LargeCoefficients_IsDone)
{
  for (int anIndex = 0; anIndex < 200; ++anIndex)
  {
    const gp_Cylinder aCylinder(gp_Ax3(gp::Origin(), gp::DZ()), 4000.0);
    const gp_Sphere   aSphere(gp_Ax3(gp_Pnt(3000.0 + 7.3 * anIndex, 11.0 * anIndex, 0.0), gp::DZ()),
                            5000.0);
    const IntAna_IntQuadQuad anIntersection(aCylinder, IntAna_Quadric(aSphere), 1.0e-7);
    ASSERT_TRUE(anIntersection.IsDone()) << anIndex;
    ASSERT_GT(anIntersection.NbCurve(), 0) << anIndex;
    for (int i = 1; i <= anIntersection.NbCurve(); ++i)
    {
      IntAna_Curve aCurve = anIntersection.Curve(i);
      double       aFirst = 0.0;
      double       aLast  = 0.0;
      aCurve.Domain(aFirst, aLast);
      for (int j = 0; j <= 10; ++j)
      {
        const gp_Pnt aPoint = aCurve.Value(aFirst + (aLast - aFirst) * j / 10.0);
        EXPECT_NEAR(gp_Lin(aCylinder.Axis()).Distance(aPoint), aCylinder.Radius(), 1.0e-6)
          << anIndex;
        EXPECT_NEAR(aPoint.Distance(aSphere.Location()), aSphere.Radius(), 1.0e-6) << anIndex;
      }
    }
  }
}

//==================================================================================================

// Sphere touches cylinder along a circle, and each sheet of solution gives this circle.
TEST_F(IntAna_IntQuadQuad_Test, CylinderVsInscribedSphere_AnySize_TwoClosedCurves)
{
  for (const double aSize : {1.0, 1.0e2, 1.0e4})
  {
    for (int anIndex = 0; anIndex < 60; ++anIndex)
    {
      SCOPED_TRACE(testing::Message() << "size " << aSize << " case " << anIndex);
      const gp_Ax3 anAxes(
        gp_Pnt(aSize * std::sin(1.0 * anIndex), aSize * std::cos(1.7 * anIndex), 0.3 * aSize),
        gp_Dir(std::sin(0.7 * anIndex), std::cos(1.3 * anIndex), 0.4));
      const double aRadius = aSize * (1.0 + 0.013 * anIndex);

      const IntAna_IntQuadQuad anIntersector(gp_Cylinder(anAxes, aRadius),
                                             IntAna_Quadric(gp_Sphere(anAxes, aRadius)),
                                             1.0e-7);
      ASSERT_TRUE(anIntersector.IsDone());
      EXPECT_EQ(anIntersector.NbCurve(), 2);
      EXPECT_EQ(anIntersector.NbPnt(), 0);
    }
  }
}

//==================================================================================================

// Quadric coefficients of a nearly flat cone differ by many orders of magnitude.
TEST_F(IntAna_IntQuadQuad_Test, ConeVsCone_NearlyFlatCones_NotIdentical)
{
  const gp_Dir  aXDirection(-0.999999999998321, -1.83242377858551e-06, 0.0);
  gp_Ax3        anAxes1(gp_Pnt(2.150002479553, 5.824993610382, -25.09998893738),
                 gp_Dir(0.0, 0.0, -1.0),
                 aXDirection);
  gp_Ax3        anAxes2(gp_Pnt(2.150002002716, 3.074993848801, -25.09998893738),
                 gp_Dir(0.0, 0.0, -1.0),
                 gp_Dir(-0.999999999998321, -1.8324240835276e-06, 0.0));
  const gp_Cone aCone1(anAxes1, -1.5707943277893, 2.86244320869901);
  const gp_Cone aCone2(anAxes2, -1.57079432778897, 2.86244273186201);

  const IntAna_IntQuadQuad anIntersector(aCone1, IntAna_Quadric(aCone2), 1.0e-7);
  ASSERT_TRUE(anIntersector.IsDone());
  EXPECT_FALSE(anIntersector.IdenticalElements());
  EXPECT_GT(anIntersector.NbCurve(), 0);
}

namespace
{
//! Gives test access to coefficients and root of curve equation.
class IntAna_CurveForTest : public IntAna_Curve
{
public:
  using IntAna_Curve::InternalUVValue;
};
} // namespace

TEST(IntAna_CurveTest, InternalUVValue_NearDoubleRoot_DiscriminantIsNotDropped)
{
  // A = 101 + 100 sin(2t), B = 2, C = 1 / 101: discriminant is zero at t = 0.
  const gp_Cone       aCone(gp::XOY(), M_PI_4, 0.0);
  IntAna_CurveForTest aCurve;
  aCurve.SetConeQuadValues(aCone,
                           0.0,
                           0.0,
                           101.0,
                           100.0,
                           0.0,
                           0.0,
                           0.0,
                           0.0,
                           1.0,
                           1.0 / 101.0,
                           1.0e-7,
                           -1.0,
                           1.0,
                           false,
                           false);

  const auto aDiscriminant = [&aCurve](const double theT) {
    double aU = 0.0, aV = 0.0, aA = 0.0, aB = 0.0, aC = 0.0, aCos = 0.0, aSin = 0.0, aRoot = 0.0;
    aCurve.InternalUVValue(theT, aU, aV, aA, aB, aC, aCos, aSin, aRoot);
    return aB * aB - 4.0 * aA * aC;
  };
  constexpr double THE_STEP = 1.0e-6;
  const double     aSlope = (aDiscriminant(THE_STEP) - aDiscriminant(-THE_STEP)) / (2.0 * THE_STEP);

  // Five smallest parameter steps of curve before double root.
  const double aT = -5.0 * 100.0 * Epsilon(3.0);
  double       aU = 0.0, aV = 0.0, aA = 0.0, aB = 0.0, aC = 0.0, aCos = 0.0, aSin = 0.0;
  double       aRoot = 0.0;
  aCurve.InternalUVValue(aT, aU, aV, aA, aB, aC, aCos, aSin, aRoot);

  EXPECT_NEAR(aRoot * aRoot, aSlope * aT, 0.05 * std::abs(aSlope * aT));
}
