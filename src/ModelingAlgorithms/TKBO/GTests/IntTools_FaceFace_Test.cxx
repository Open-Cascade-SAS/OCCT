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

#include <BRepAlgoAPI_Section.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRep_Tool.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_Curve.hxx>
#include <Geom_SurfaceOfRevolution.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Ax1.hxx>
#include <algorithm>
#include <cmath>
#include <BRepAdaptor_Curve.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <gtest/gtest.h>

#include <vector>

#include <BRep_Builder.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <Geom_BezierCurve.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepBuilderAPI_NurbsConvert.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepTools.hxx>
#include <Geom_Circle.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Circ.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Pln.hxx>
#include <IntTools_Curve.hxx>
#include <IntTools_FaceFace.hxx>
#include <NCollection_Sequence.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Wire.hxx>

//==================================================================================================
// IntTools_FaceFace Tests - Tests for face-face intersection
//==================================================================================================

class IntTools_FaceFaceTest : public ::testing::Test
{
protected:
  //! Create a half-cylinder face.
  //! @param theCenter center point on the cylinder axis
  //! @param theAxis direction of the cylinder axis
  //! @param theRadius radius of the cylinder
  //! @param theVMin minimum V parameter (height along axis)
  //! @param theVMax maximum V parameter (height along axis)
  //! @param theUMin minimum U parameter (angle, default 0)
  //! @param theUMax maximum U parameter (angle, default PI for half-cylinder)
  //! @return the half-cylinder face
  static TopoDS_Face CreateHalfCylinderFace(const gp_Pnt& theCenter,
                                            const gp_Dir& theAxis,
                                            double        theRadius,
                                            double        theVMin,
                                            double        theVMax,
                                            double        theUMin = 0.0,
                                            double        theUMax = M_PI)
  {
    // Create cylinder surface
    gp_Ax3                          anAx3(theCenter, theAxis);
    Handle(Geom_CylindricalSurface) aCylSurf = new Geom_CylindricalSurface(anAx3, theRadius);

    // Create face with parameter bounds
    BRepBuilderAPI_MakeFace aFaceMaker(aCylSurf, theUMin, theUMax, theVMin, theVMax, 1e-7);
    return aFaceMaker.Face();
  }

  //! Create a full cylinder face with finite V range.
  //! @param theCenter center point on the cylinder axis
  //! @param theAxis direction of the cylinder axis
  //! @param theRadius radius of the cylinder
  //! @param theVMin minimum V parameter (height along axis)
  //! @param theVMax maximum V parameter (height along axis)
  //! @return the cylinder face
  static TopoDS_Face CreateCylinderFace(const gp_Pnt& theCenter,
                                        const gp_Dir& theAxis,
                                        double        theRadius,
                                        double        theVMin,
                                        double        theVMax)
  {
    return CreateHalfCylinderFace(theCenter, theAxis, theRadius, theVMin, theVMax, 0.0, 2.0 * M_PI);
  }

  //! Create a circular planar face.
  //! @param theCenter center of the circle on the plane
  //! @param theNormal normal direction of the plane
  //! @param theRadius radius of the circular boundary
  //! @return the circular planar face
  static TopoDS_Face CreateCircularPlaneFace(const gp_Pnt& theCenter,
                                             const gp_Dir& theNormal,
                                             double        theRadius)
  {
    // Create plane
    gp_Pln             aPln(theCenter, theNormal);
    Handle(Geom_Plane) aPlane = new Geom_Plane(aPln);

    // Create circular edge on the plane
    gp_Ax2  aCircAx(theCenter, theNormal);
    gp_Circ aCirc(aCircAx, theRadius);

    BRepBuilderAPI_MakeEdge anEdgeMaker(aCirc);
    TopoDS_Edge             aCircEdge = anEdgeMaker.Edge();

    // Create wire from circular edge
    BRepBuilderAPI_MakeWire aWireMaker(aCircEdge);
    TopoDS_Wire             aWire = aWireMaker.Wire();

    // Create face from plane with circular wire
    BRepBuilderAPI_MakeFace aFaceMaker(aPlane, aWire, true);
    return aFaceMaker.Face();
  }
};

//! Regression: cylinder-cylinder analytical gating must not depend on argument order.
//! Geometry is configured so that only one cylinder contributes a touching V-boundary.
TEST_F(IntTools_FaceFaceTest, PerpendicularCylinderBoundaryTouch_OrderIndependent)
{
  // Cylinder 1: axis along Z, long finite segment.
  const gp_Pnt aCyl1Center(0.0, 0.0, 0.0);
  const gp_Dir aCyl1Axis(0.0, 0.0, 1.0);
  const double aCyl1Radius = 2.0;
  const double aCyl1VMin   = -5.0;
  const double aCyl1VMax   = 5.0;

  // Cylinder 2: axis along X, one V-boundary at X=0 touches cylinder 1.
  // Endpoint (0, 2, 0) lies on cylinder 1 surface, while cylinder 1 V-boundaries
  // stay far from cylinder 2 surface.
  const gp_Pnt aCyl2Center(0.0, 2.0, 0.0);
  const gp_Dir aCyl2Axis(1.0, 0.0, 0.0);
  const double aCyl2Radius = 0.5;
  const double aCyl2VMin   = 0.0;
  const double aCyl2VMax   = 4.0;

  TopoDS_Face aFace1 =
    CreateCylinderFace(aCyl1Center, aCyl1Axis, aCyl1Radius, aCyl1VMin, aCyl1VMax);
  TopoDS_Face aFace2 =
    CreateCylinderFace(aCyl2Center, aCyl2Axis, aCyl2Radius, aCyl2VMin, aCyl2VMax);

  ASSERT_FALSE(aFace1.IsNull()) << "Failed to create first cylinder face";
  ASSERT_FALSE(aFace2.IsNull()) << "Failed to create second cylinder face";

  IntTools_FaceFace aFF12;
  aFF12.SetParameters(true, true, true, 1.0e-7);
  aFF12.Perform(aFace1, aFace2);
  ASSERT_TRUE(aFF12.IsDone()) << "Intersection failed for (face1, face2)";

  IntTools_FaceFace aFF21;
  aFF21.SetParameters(true, true, true, 1.0e-7);
  aFF21.Perform(aFace2, aFace1);
  ASSERT_TRUE(aFF21.IsDone()) << "Intersection failed for (face2, face1)";

  const int aNbCurves12 = aFF12.Lines().Length();
  const int aNbPoints12 = aFF12.Points().Length();
  const int aNbCurves21 = aFF21.Lines().Length();
  const int aNbPoints21 = aFF21.Points().Length();

  EXPECT_EQ(aNbCurves12, aNbCurves21)
    << "Intersection curve count should not depend on argument order";
  EXPECT_EQ(aNbPoints12, aNbPoints21)
    << "Intersection point count should not depend on argument order";
}

//! Test that a half-cylinder face and a circular plane face that don't actually
//! intersect (cylinder is outside the circle) correctly return no intersection.
//! This tests the fix for wire-based boundary validation in IntTools_FaceFace.
TEST_F(IntTools_FaceFaceTest, HalfCylinderOutsideCircularPlane_NoIntersection)
{
  // Create geometry similar to the reported bug:
  // - Half cylinder at position where it would intersect the infinite plane
  // - But the circular boundary of the plane doesn't reach the cylinder

  // Plane at Y = 0, with circular boundary of radius 10, centered at origin
  const gp_Pnt aPlaneCenter(0.0, 0.0, 0.0);
  const gp_Dir aPlaneNormal(0.0, 1.0, 0.0);
  const double aPlaneRadius = 10.0;

  // Half cylinder with axis along Y, positioned far from plane center
  // The cylinder is at X=20, which is outside the plane's circular boundary (radius 10)
  const gp_Pnt aCylCenter(20.0, 0.0, 0.0);
  const gp_Dir aCylAxis(0.0, 1.0, 0.0);
  const double aCylRadius = 2.0;
  const double aVMin      = -1.0;
  const double aVMax      = 1.0;

  // Create faces
  TopoDS_Face aCircularPlane = CreateCircularPlaneFace(aPlaneCenter, aPlaneNormal, aPlaneRadius);
  TopoDS_Face aHalfCylinder =
    CreateHalfCylinderFace(aCylCenter, aCylAxis, aCylRadius, aVMin, aVMax);

  ASSERT_FALSE(aCircularPlane.IsNull()) << "Failed to create circular plane face";
  ASSERT_FALSE(aHalfCylinder.IsNull()) << "Failed to create half-cylinder face";

  // Perform face-face intersection
  IntTools_FaceFace aFF;
  aFF.SetParameters(true, true, true, 1.0e-7);
  aFF.Perform(aCircularPlane, aHalfCylinder);

  ASSERT_TRUE(aFF.IsDone()) << "IntTools_FaceFace::Perform() failed";

  // The intersection should be empty because the cylinder is outside the circular boundary
  const int aNbCurves = aFF.Lines().Length();
  const int aNbPoints = aFF.Points().Length();

  EXPECT_EQ(aNbCurves, 0) << "Expected no intersection curves, but found " << aNbCurves
                          << ". The cylinder at X=20 is outside the circular plane (radius 10).";
  EXPECT_EQ(aNbPoints, 0) << "Expected no intersection points, but found " << aNbPoints;
}

//! Test that a half-cylinder face and a circular plane face that do intersect
//! correctly return intersection curves.
TEST_F(IntTools_FaceFaceTest, HalfCylinderInsideCircularPlane_HasIntersection)
{
  // Create geometry where intersection should exist:
  // - Half cylinder positioned inside the circular plane boundary

  // Plane at Y = 0, with circular boundary of radius 20, centered at origin
  const gp_Pnt aPlaneCenter(0.0, 0.0, 0.0);
  const gp_Dir aPlaneNormal(0.0, 1.0, 0.0);
  const double aPlaneRadius = 20.0;

  // Half cylinder with axis along Y, positioned at origin (inside plane circle)
  const gp_Pnt aCylCenter(0.0, 0.0, 0.0);
  const gp_Dir aCylAxis(0.0, 1.0, 0.0);
  const double aCylRadius = 5.0;
  const double aVMin      = -1.0;
  const double aVMax      = 1.0;

  // Create faces
  TopoDS_Face aCircularPlane = CreateCircularPlaneFace(aPlaneCenter, aPlaneNormal, aPlaneRadius);
  TopoDS_Face aHalfCylinder =
    CreateHalfCylinderFace(aCylCenter, aCylAxis, aCylRadius, aVMin, aVMax);

  ASSERT_FALSE(aCircularPlane.IsNull()) << "Failed to create circular plane face";
  ASSERT_FALSE(aHalfCylinder.IsNull()) << "Failed to create half-cylinder face";

  // Perform face-face intersection
  IntTools_FaceFace aFF;
  aFF.SetParameters(true, true, true, 1.0e-7);
  aFF.Perform(aCircularPlane, aHalfCylinder);

  ASSERT_TRUE(aFF.IsDone()) << "IntTools_FaceFace::Perform() failed";

  // The intersection should exist - a semicircular arc
  const int aNbCurves = aFF.Lines().Length();

  EXPECT_GE(aNbCurves, 1)
    << "Expected at least one intersection curve (semicircular arc), but found " << aNbCurves;
}

//! Test geometry where the opposite half of the cylinder IS inside the circle.
//! Position the cylinder closer so that the half bulging toward the plane is inside the circle.
TEST_F(IntTools_FaceFaceTest, OppositeHalfInsideCircle_HasIntersection)
{
  // Plane circle centered at origin with radius 15
  const gp_Pnt aPlaneCenter(0.0, 0.0, 0.0);
  const gp_Dir aPlaneNormal(0.0, 1.0, 0.0);
  const double aPlaneRadius = 15.0;

  // Cylinder at X=10, Z=-5
  // The half with U in [PI, 2*PI] bulges toward +Z (toward origin)
  // At U=3*PI/2, the point is at (10, Y, -5 + 3) = (10, Y, -2)
  // Distance from (10, -2) to origin = sqrt(100 + 4) ~ 10.2 < 15 (inside!)
  const gp_Pnt aCylCenter(10.0, 0.0, -5.0);
  const gp_Dir aCylAxis(0.0, 1.0, 0.0);
  const double aCylRadius = 3.0;
  const double aVMin      = -1.0;
  const double aVMax      = 1.0;

  // Create the opposite half: U in [PI, 2*PI] (bulges toward +Z, toward plane center)
  TopoDS_Face aCircularPlane = CreateCircularPlaneFace(aPlaneCenter, aPlaneNormal, aPlaneRadius);
  TopoDS_Face aHalfCylinder =
    CreateHalfCylinderFace(aCylCenter, aCylAxis, aCylRadius, aVMin, aVMax, M_PI, 2.0 * M_PI);

  ASSERT_FALSE(aCircularPlane.IsNull()) << "Failed to create circular plane face";
  ASSERT_FALSE(aHalfCylinder.IsNull()) << "Failed to create half-cylinder face";

  // Perform face-face intersection
  IntTools_FaceFace aFF;
  aFF.SetParameters(true, true, true, 1.0e-7);
  aFF.Perform(aCircularPlane, aHalfCylinder);

  ASSERT_TRUE(aFF.IsDone()) << "IntTools_FaceFace::Perform() failed";

  // This intersection SHOULD exist - the semicircle is partially inside the plane circle
  const int aNbCurves = aFF.Lines().Length();

  EXPECT_GE(aNbCurves, 1)
    << "Expected intersection for opposite half that bulges toward plane center.";
}

//! Test geometry where the cylinder arc partially crosses the circle boundary.
//! With wire-aware BRepTopAdaptor_TopolTool, the intersection curve is properly
//! trimmed to the portion that lies within both face wire boundaries.
TEST_F(IntTools_FaceFaceTest, PartialCrossing_ProperlyTrimmed)
{
  const gp_Pnt aPlaneCenter(0.0, 0.0, 0.0);
  const gp_Dir aPlaneNormal(0.0, 1.0, 0.0);
  const double aPlaneRadius = 15.0;

  // Position cylinder so the arc partially crosses the boundary.
  // First half: U in [0, PI], bulges toward -Z
  // At U=PI/2: (12, Y, -11), distance = sqrt(144 + 121) ~ 16.3 > 15 (outside!)
  // At U=0: (15, Y, -8), distance = sqrt(225 + 64) ~ 17.0 > 15 (outside!)
  // At U=PI: (9, Y, -8), distance = sqrt(81 + 64) ~ 12.0 < 15 (inside!)
  // The arc crosses from outside to inside the circle.
  const gp_Pnt aCylCenter(12.0, 0.0, -8.0);
  const gp_Dir aCylAxis(0.0, 1.0, 0.0);
  const double aCylRadius = 3.0;
  const double aVMin      = -1.0;
  const double aVMax      = 1.0;

  TopoDS_Face aCircularPlane = CreateCircularPlaneFace(aPlaneCenter, aPlaneNormal, aPlaneRadius);
  TopoDS_Face aHalfCylinder =
    CreateHalfCylinderFace(aCylCenter, aCylAxis, aCylRadius, aVMin, aVMax, 0.0, M_PI);

  ASSERT_FALSE(aCircularPlane.IsNull()) << "Failed to create circular plane face";
  ASSERT_FALSE(aHalfCylinder.IsNull()) << "Failed to create half-cylinder face";

  IntTools_FaceFace aFF;
  aFF.SetParameters(true, true, true, 1.0e-7);
  aFF.Perform(aCircularPlane, aHalfCylinder);

  ASSERT_TRUE(aFF.IsDone()) << "IntTools_FaceFace::Perform() failed";

  const int aNbCurves = aFF.Lines().Length();

  // With wire-aware BRepTopAdaptor_TopolTool, partial intersections are properly
  // trimmed to the valid region within both face boundaries, not rejected entirely.
  // The portion of the cylinder that's inside the circular plane produces a valid
  // intersection curve segment.
  EXPECT_GE(aNbCurves, 1)
    << "Wire-aware classification should produce trimmed intersection curve for partial overlap";
}

//! Test with cylinder positioned such that both halves are completely outside the circle.
//! This verifies the algorithm correctly handles cases where no part of the cylinder
//! is inside the circular boundary.
TEST_F(IntTools_FaceFaceTest, BothHalvesCompletelyOutside_NoIntersection)
{
  // Plane circle with small radius
  const gp_Pnt aPlaneCenter(0.0, 0.0, 0.0);
  const gp_Dir aPlaneNormal(0.0, 1.0, 0.0);
  const double aPlaneRadius = 5.0;

  // Cylinder far from the plane center
  // Both halves will be completely outside the circle
  const gp_Pnt aCylCenter(20.0, 0.0, 20.0);
  const gp_Dir aCylAxis(0.0, 1.0, 0.0);
  const double aCylRadius = 2.0;
  const double aVMin      = -1.0;
  const double aVMax      = 1.0;

  // Test first half
  TopoDS_Face aCircularPlane = CreateCircularPlaneFace(aPlaneCenter, aPlaneNormal, aPlaneRadius);
  TopoDS_Face aHalfCylinder1 =
    CreateHalfCylinderFace(aCylCenter, aCylAxis, aCylRadius, aVMin, aVMax, 0.0, M_PI);

  ASSERT_FALSE(aCircularPlane.IsNull());
  ASSERT_FALSE(aHalfCylinder1.IsNull());

  IntTools_FaceFace aFF1;
  aFF1.SetParameters(true, true, true, 1.0e-7);
  aFF1.Perform(aCircularPlane, aHalfCylinder1);

  ASSERT_TRUE(aFF1.IsDone());
  EXPECT_EQ(aFF1.Lines().Length(), 0) << "First half should have no intersection";
  EXPECT_EQ(aFF1.Points().Length(), 0);

  // Test opposite half
  TopoDS_Face aHalfCylinder2 =
    CreateHalfCylinderFace(aCylCenter, aCylAxis, aCylRadius, aVMin, aVMax, M_PI, 2.0 * M_PI);

  ASSERT_FALSE(aHalfCylinder2.IsNull());

  IntTools_FaceFace aFF2;
  aFF2.SetParameters(true, true, true, 1.0e-7);
  aFF2.Perform(aCircularPlane, aHalfCylinder2);

  ASSERT_TRUE(aFF2.IsDone());
  EXPECT_EQ(aFF2.Lines().Length(), 0) << "Opposite half should also have no intersection";
  EXPECT_EQ(aFF2.Points().Length(), 0);
}

// Test OCC24005: IntTools_FaceFace should complete quickly and correctly when
// intersecting a slightly off-angle plane with a cylinder. Previously took 7+ seconds.
TEST_F(IntTools_FaceFaceTest, OCC24005_PlaneCylinderIntersection)
{
  // Hardcoded geometry from the original regression test
  Handle(Geom_Plane) aPlane = new Geom_Plane(
    gp_Ax3(gp_Pnt(-72.948737453424499, 754.30437716359393, 259.52151854671678),
           gp_Dir(6.2471473085930200e-007, -0.99999999999980493, 0.00000000000000000),
           gp_Dir(0.99999999999980493, 6.2471473085930200e-007, 0.00000000000000000)));

  Handle(Geom_CylindricalSurface) aCylinder = new Geom_CylindricalSurface(
    gp_Ax3(gp_Pnt(-6.4812490053250649, 753.39408794522092, 279.16400974257465),
           gp_Dir(1.0000000000000000, 0.0, 0.00000000000000000),
           gp_Dir(0.0, 1.0000000000000000, 0.00000000000000000)),
    19.712534607908712);

  BRep_Builder aBuilder;
  TopoDS_Face  aFace1, aFace2;
  aBuilder.MakeFace(aFace1, aPlane, Precision::Confusion());
  aBuilder.MakeFace(aFace2, aCylinder, Precision::Confusion());

  IntTools_FaceFace anInters;
  anInters.SetParameters(false, true, true, Precision::Confusion());
  anInters.Perform(aFace1, aFace2);

  ASSERT_TRUE(anInters.IsDone()) << "IntTools_FaceFace::Perform did not complete";

  // The original test verified that intersection completes without hanging.
  // Check that we get at least one intersection curve.
  const NCollection_Sequence<IntTools_Curve>& aCurves = anInters.Lines();
  EXPECT_GE(aCurves.Length() + anInters.Points().Length(), 1)
    << "Expected at least one intersection result (curve or point)";
}

//! Migrated from tests/lowalgos/intss/bug32850.  Keep the original
//! IntTools_FaceFace path used by DRAW's bopcurves command: four intersection
//! curves must be prepared with a reached tolerance no greater than 1.e-12.
TEST_F(IntTools_FaceFaceTest, OCC32850_TrimmedCylindersKeepFourCurves)
{
  const gp_Ax3 anAxes1(gp_Pnt(25.8071575178163, 0.0, -373.974517822281),
                       gp_Dir(0.0, 1.0, 0.0),
                       gp_Dir(-1.73024882663956e-06, 0.0, 0.999999999998503));
  const gp_Ax3 anAxes2(gp_Pnt(0.0, 1974.19284248218, -373.974517822281),
                       gp_Dir(1.0, 0.0, 0.0),
                       gp_Dir(0.0, 1.73024882663956e-06, 0.999999999998503));
  const occ::handle<Geom_CylindricalSurface> aCylinder1 =
    new Geom_CylindricalSurface(anAxes1, 408.974517822893);
  const occ::handle<Geom_CylindricalSurface> aCylinder2 =
    new Geom_CylindricalSurface(anAxes2, 408.974517822893);

  BRepBuilderAPI_MakeFace aFaceBuilder1(aCylinder1,
                                        0.0,
                                        0.0225015452057227,
                                        -146.010003766057,
                                        2146.01000376606,
                                        1.e-7);
  BRepBuilderAPI_MakeFace aFaceBuilder2(aCylinder2,
                                        0.0,
                                        0.0225015452057227,
                                        -146.010003766057,
                                        946.010003766057,
                                        1.e-7);
  ASSERT_TRUE(aFaceBuilder1.IsDone());
  ASSERT_TRUE(aFaceBuilder2.IsDone());

  IntTools_FaceFace anInters;
  anInters.SetParameters(true, false, false, 1.e-7);
  anInters.Perform(aFaceBuilder1.Face(), aFaceBuilder2.Face());
  ASSERT_TRUE(anInters.IsDone());

  anInters.PrepareLines3D(false);
  const NCollection_Sequence<IntTools_Curve>& aCurves = anInters.Lines();
  ASSERT_EQ(aCurves.Length(), 4);

  double aMaximumTolerance = 0.0;
  for (int anIndex = 1; anIndex <= aCurves.Length(); ++anIndex)
  {
    const IntTools_Curve& aCurve = aCurves(anIndex);
    ASSERT_FALSE(aCurve.Curve().IsNull());
    aMaximumTolerance = std::max(aMaximumTolerance, aCurve.Tolerance());
  }
  EXPECT_LE(aMaximumTolerance, 1.e-12);
}

//! Migrated from tests/lowalgos/intss/bug24313.  A face based on a linear
//! extrusion of a circle must be accepted by the face-face intersector when
//! paired with a plane face.
TEST_F(IntTools_FaceFaceTest, OCC24313_ExtrusionAndPlaneIntersection)
{
  const occ::handle<Geom_Circle> aCircle =
    new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0), gp_Dir(1.0, 0.0, 0.0)),
                    100.0);
  const occ::handle<Geom_SurfaceOfLinearExtrusion> anExtrusion =
    new Geom_SurfaceOfLinearExtrusion(aCircle, gp_Dir(0.0, 0.0, 1.0));
  const occ::handle<Geom_Plane> aPlane =
    new Geom_Plane(gp_Pln(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)));

  BRep_Builder aBuilder;
  TopoDS_Face  anExtrusionFace;
  TopoDS_Face  aPlaneFace;
  aBuilder.MakeFace(anExtrusionFace, anExtrusion, Precision::Confusion());
  aBuilder.MakeFace(aPlaneFace, aPlane, Precision::Confusion());
  ASSERT_FALSE(anExtrusionFace.IsNull());
  ASSERT_FALSE(aPlaneFace.IsNull());

  IntTools_FaceFace anInters;
  anInters.SetParameters(true, false, false, Precision::Confusion());
  ASSERT_NO_THROW(anInters.Perform(anExtrusionFace, aPlaneFace));
  ASSERT_TRUE(anInters.IsDone());
  anInters.PrepareLines3D(false);
  EXPECT_GT(anInters.Lines().Length() + anInters.Points().Length(), 0);
}

//! Migrated from tests/lowalgos/intss/bug23644.  Coaxial conical lateral
//! faces have no regular 3D intersection curve; the face-face algorithm must
//! complete without escaping an exception.
TEST_F(IntTools_FaceFaceTest, OCC23644_CoaxialConesNoRegularCurve)
{
  BRepPrimAPI_MakeCone aConeMaker1(10.0, 0.0, 20.0);
  BRepPrimAPI_MakeCone aConeMaker2(20.0, 0.0, 20.0);
  const TopoDS_Shape&  aSolid1 = aConeMaker1.Shape();
  const TopoDS_Shape&  aSolid2 = aConeMaker2.Shape();
  ASSERT_FALSE(aSolid1.IsNull());
  ASSERT_FALSE(aSolid2.IsNull());

  TopExp_Explorer anFaceExplorer1(aSolid1, TopAbs_FACE);
  TopExp_Explorer anFaceExplorer2(aSolid2, TopAbs_FACE);
  ASSERT_TRUE(anFaceExplorer1.More());
  ASSERT_TRUE(anFaceExplorer2.More());
  const TopoDS_Face aFace1 = TopoDS::Face(anFaceExplorer1.Current());
  const TopoDS_Face aFace2 = TopoDS::Face(anFaceExplorer2.Current());
  ASSERT_FALSE(aFace1.IsNull());
  ASSERT_FALSE(aFace2.IsNull());

  IntTools_FaceFace anInters;
  anInters.SetParameters(true, false, false, 1.e-7);
  ASSERT_NO_THROW(anInters.Perform(aFace1, aFace2));
  ASSERT_TRUE(anInters.IsDone());
  anInters.PrepareLines3D(false);
  EXPECT_EQ(anInters.Lines().Length(), 0);
  ASSERT_EQ(anInters.Points().Length(), 1);
  EXPECT_TRUE(anInters.Points()(1).P1().Pnt().IsEqual(gp_Pnt(0.0, 0.0, 20.0), 1.e-7));
}

//==================================================================================================

TEST(IntTools_FaceFaceCylinderApproxTest, CrossingCylinders_SectionCurvesLieOnBothSurfaces)
{
  const TopoDS_Shape aFirst =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(0.0, 0.0, -10.0), gp::DZ()), 5.0, 20.0).Shape();
  const TopoDS_Shape aSecond =
    BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(-10.0, 1.0, 0.0), gp::DX()), 3.0, 20.0).Shape();

  BRepAlgoAPI_Section aSection(aFirst, aSecond, false);
  aSection.Approximation(true);
  aSection.Build();
  ASSERT_TRUE(aSection.IsDone());

  int    aNbEdges   = 0;
  double aMaxError  = 0.0;
  double aLength    = 0.0;
  double aTolerance = 0.0;
  for (TopExp_Explorer anExp(aSection.Shape(), TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    double                        aF = 0.0, aL = 0.0;
    const TopoDS_Edge&            anEdge = TopoDS::Edge(anExp.Current());
    const occ::handle<Geom_Curve> aCurve = BRep_Tool::Curve(anEdge, aF, aL);
    ASSERT_FALSE(aCurve.IsNull());
    ++aNbEdges;
    aTolerance       = std::max(aTolerance, BRep_Tool::Tolerance(anEdge));
    gp_Pnt aPrevious = aCurve->Value(aF);
    for (int anIndex = 0; anIndex <= 200; ++anIndex)
    {
      const gp_Pnt aPoint  = aCurve->Value(aF + (aL - aF) * anIndex / 200.0);
      const double aError1 = std::abs(std::hypot(aPoint.X(), aPoint.Y()) - 5.0);
      const double aError2 = std::abs(std::hypot(aPoint.Y() - 1.0, aPoint.Z()) - 3.0);
      aMaxError            = std::max({aMaxError, aError1, aError2});
      aLength += aPoint.Distance(aPrevious);
      aPrevious = aPoint;
    }
  }
  EXPECT_EQ(aNbEdges, 4);
  // A lost or repeated part of a curve changes total length.
  EXPECT_NEAR(aLength, 39.479224, 1.e-3);
  EXPECT_LE(aMaxError, 1.e-5);
  EXPECT_LE(aTolerance, 1.e-5);
}

//==================================================================================================

// Section of a flat revolved surface with a zigzag meridian, whose curve is approximated.
TEST(IntTools_FaceFaceSectionTest, RevolvedPolyline_ApproximatedSection_HasSmallTolerance)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMults(1, 5);
  for (int i = 1; i <= 5; ++i)
  {
    aPoles(i) = gp_Pnt(i - 1, (i - 1) % 2, 0.0);
    aKnots(i) = i - 1;
    aMults(i) = i == 1 || i == 5 ? 2 : 1;
  }
  const occ::handle<Geom_SurfaceOfRevolution> aSurface =
    new Geom_SurfaceOfRevolution(new Geom_BSplineCurve(aPoles, aKnots, aMults, 1),
                                 gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const TopoDS_Face aDisc = BRepBuilderAPI_MakeFace(aSurface, 0.0, 13.0, 0.0, 6.0, 1.0e-7);
  const TopoDS_Face aPlane =
    BRepBuilderAPI_MakeFace(gp_Pln(gp_Pnt(0.75, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                            -10.0,
                            10.0,
                            -10.0,
                            10.0);

  BRepAlgoAPI_Section aSection(aDisc, aPlane, false);
  aSection.Approximation(true);
  aSection.Build();
  ASSERT_TRUE(aSection.IsDone());

  int aNbEdges = 0;
  for (TopExp_Explorer anExp(aSection.Shape(), TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    ++aNbEdges;
    EXPECT_LE(BRep_Tool::Tolerance(TopoDS::Edge(anExp.Current())), 1.0e-4);
  }
  EXPECT_EQ(aNbEdges, 1);
}

//==================================================================================================

// Sphere cuts plane in a circle which touches four sides of square face.
TEST_F(IntTools_FaceFaceTest, Section_CircleTouchingFaceSides_FourEdges)
{
  const gp_Ax3      anAxes(gp_Pnt(-25.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0), gp_Dir(0.0, 1.0, 0.0));
  const TopoDS_Face aPlane = BRepBuilderAPI_MakeFace(gp_Pln(anAxes), -25.0, 25.0, -25.0, 25.0);
  BRep_Builder().UpdateFace(aPlane, 3.0e-3);
  const TopoDS_Shape aSphere = BRepPrimAPI_MakeSphere(35.35533905029).Shape();

  BRepAlgoAPI_Section aSection(aPlane, aSphere);
  ASSERT_TRUE(aSection.IsDone());
  // Section is a circle of radius 25, split where it touches sides of face.
  int    aNbEdges = 0;
  double aLength  = 0.0;
  for (TopExp_Explorer anExp(aSection.Shape(), TopAbs_EDGE); anExp.More(); anExp.Next())
  {
    ++aNbEdges;
    const BRepAdaptor_Curve aCurve(TopoDS::Edge(anExp.Current()));
    aLength += GCPnts_AbscissaPoint::Length(aCurve);
    const double aStep = (aCurve.LastParameter() - aCurve.FirstParameter()) / 8.0;
    for (int i = 0; i <= 8; ++i)
    {
      const gp_Pnt aPoint = aCurve.EvalD0(aCurve.FirstParameter() + i * aStep);
      EXPECT_NEAR(aPoint.X(), -25.0, 1.0e-6);
      EXPECT_NEAR(std::hypot(aPoint.Y(), aPoint.Z()), 25.0, 1.0e-6);
    }
  }
  EXPECT_EQ(aNbEdges, 4);
  EXPECT_NEAR(aLength, 50.0 * M_PI, 1.0e-5);
}

//==================================================================================================

// Walking line crosses seam of sphere far from poles, so it must not get a point at a pole.
TEST_F(IntTools_FaceFaceTest, Perform_SphereVsNurbsSphere_NoJumpToPole)
{
  const gp_Ax2 anAxes1(gp_Pnt(-1.0, -2.0, -1.0), gp_Dir(0.0, 1.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const gp_Ax2 anAxes2(gp_Pnt(0.0, 0.0, 1.0), gp_Dir(0.0, 1.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
  const TopoDS_Shape aSphere1 = BRepPrimAPI_MakeSphere(anAxes1, 4.0).Shape();
  const TopoDS_Shape aSphere2 =
    BRepBuilderAPI_NurbsConvert(BRepPrimAPI_MakeSphere(anAxes2, 3.0).Shape()).Shape();
  const TopoDS_Face aFace1 = TopoDS::Face(TopExp_Explorer(aSphere1, TopAbs_FACE).Current());
  const TopoDS_Face aFace2 = TopoDS::Face(TopExp_Explorer(aSphere2, TopAbs_FACE).Current());

  IntTools_FaceFace anIntersector;
  anIntersector.SetParameters(true, true, true, 1.0e-7);
  anIntersector.Perform(aFace1, aFace2);
  ASSERT_TRUE(anIntersector.IsDone());
  ASSERT_GT(anIntersector.Lines().Length(), 0);
  for (const IntTools_Curve& aCurve : anIntersector.Lines())
  {
    const occ::handle<Geom_Curve>& aCurve3d = aCurve.Curve();
    ASSERT_FALSE(aCurve3d.IsNull());
    const double aFirst = aCurve3d->FirstParameter();
    const double aStep  = (aCurve3d->LastParameter() - aFirst) / 100.0;
    for (int i = 0; i <= 100; ++i)
    {
      const gp_Pnt aPoint = aCurve3d->EvalD0(aFirst + i * aStep);
      EXPECT_NEAR(aPoint.Distance(anAxes1.Location()), 4.0, 1.0e-3);
      EXPECT_NEAR(aPoint.Distance(anAxes2.Location()), 3.0, 1.0e-3);
    }
  }
}

//==================================================================================================

// Section line follows boundary of extrusion surface and must not end too early.
TEST_F(IntTools_FaceFaceTest, Perform_LineAlongExtrusionBoundary_IsComplete)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0.100691272315885, 2.80448161170226, -8.6830538986193);
  aPoles(2) = gp_Pnt(-3.47375917203473, 3.41381748085258, -7.77068715598137);
  aPoles(3) = gp_Pnt(-4.62013589263631, 0.281753709317955, -8.5145486613002);
  aPoles(4) = gp_Pnt(-7.87927899308148, 0.405234980374918, -7.81725814334875);
  const occ::handle<Geom_SurfaceOfLinearExtrusion> anExtrusion = new Geom_SurfaceOfLinearExtrusion(
    new Geom_BezierCurve(aPoles),
    gp_Dir(0.510334890056205, -0.786371004969796, -0.348107659401678));
  const gp_Ax3 aTorusAxes(gp_Pnt(-1.44176832846834, 3.57375955180749, -3.0113809207976),
                          gp_Dir(-0.838836393897686, -0.54438360029737, 0.0),
                          gp_Dir(0.54438360029737, -0.838836393897685, 0.0));
  const occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(aTorusAxes, 4.81403038120775, 0.875088933556739);
  TopoDS_Face aFace1 =
    BRepBuilderAPI_MakeFace(anExtrusion, 0.0, 1.0, -4.1427712241127317, 0.0, 1.0e-7);
  aFace1.Reverse();
  const TopoDS_Face aFace2 = BRepBuilderAPI_MakeFace(aTorus, 1.0e-7);

  IntTools_FaceFace anIntersector;
  anIntersector.SetParameters(true, true, true, 1.0e-7);
  anIntersector.Perform(aFace1, aFace2);
  ASSERT_TRUE(anIntersector.IsDone());
  double aLength = 0.0;
  for (const IntTools_Curve& aCurve : anIntersector.Lines())
  {
    const occ::handle<Geom_Curve>& aCurve3d = aCurve.Curve();
    ASSERT_FALSE(aCurve3d.IsNull());
    const double aFirst = aCurve3d->FirstParameter();
    const double aStep  = (aCurve3d->LastParameter() - aFirst) / 1000.0;
    for (int i = 1; i <= 1000; ++i)
    {
      aLength +=
        aCurve3d->EvalD0(aFirst + i * aStep).Distance(aCurve3d->EvalD0(aFirst + (i - 1) * aStep));
    }
  }
  EXPECT_NEAR(aLength, 8.006, 0.02);
}
