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

#include <Geom_BezierSurface.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_Circle.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_Curve.hxx>
#include <NCollection_Array1.hxx>

#include <array>
#include <utility>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_OffsetSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_GTrsf2d.hxx>
#include <gp_Vec.hxx>
#include <NCollection_Array2.hxx>
#include <Precision.hxx>

#include <gtest/gtest.h>

#include <array>
#include <cmath>

namespace
{
//! Compares vectors with tolerance.
bool VectorsEqual(const gp_Vec& theV1, const gp_Vec& theV2, double theTol)
{
  return (theV1 - theV2).Magnitude() < theTol;
}

//==================================================================================================

gp_Pnt offsetDefinition(const Geom_Surface& theBasis,
                        const double        theU,
                        const double        theV,
                        const double        theDistance)
{
  gp_Pnt aPoint;
  gp_Vec aDU, aDV;
  theBasis.D1(theU, theV, aPoint, aDU, aDV);
  return aPoint.Translated(aDU.Crossed(aDV).Normalized() * theDistance);
}
} // namespace

class Geom_OffsetSurface_Test : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Create a plane as basis surface
    gp_Pln                  aPlane(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(gp_Dir::D::Z)));
    occ::handle<Geom_Plane> aBasisSurface = new Geom_Plane(aPlane);

    // Create offset surface
    double anOffsetValue = 3.0;

    myOriginalSurface = new Geom_OffsetSurface(aBasisSurface, anOffsetValue);
  }

  occ::handle<Geom_OffsetSurface> myOriginalSurface;
};

TEST_F(Geom_OffsetSurface_Test, CopyConstructorBasicProperties)
{
  // Test copy constructor
  occ::handle<Geom_OffsetSurface> aCopiedSurface = new Geom_OffsetSurface(*myOriginalSurface);

  // Verify basic properties are identical
  EXPECT_DOUBLE_EQ(myOriginalSurface->Offset(), aCopiedSurface->Offset());
  EXPECT_EQ(myOriginalSurface->IsUPeriodic(), aCopiedSurface->IsUPeriodic());
  EXPECT_EQ(myOriginalSurface->IsVPeriodic(), aCopiedSurface->IsVPeriodic());
  EXPECT_EQ(myOriginalSurface->IsUClosed(), aCopiedSurface->IsUClosed());
  EXPECT_EQ(myOriginalSurface->IsVClosed(), aCopiedSurface->IsVClosed());
}

TEST_F(Geom_OffsetSurface_Test, CopyConstructorBasisSurface)
{
  occ::handle<Geom_OffsetSurface> aCopiedSurface = new Geom_OffsetSurface(*myOriginalSurface);

  // Verify basis surfaces are equivalent but independent
  occ::handle<Geom_Surface> anOrigBasis = myOriginalSurface->BasisSurface();
  occ::handle<Geom_Surface> aCopyBasis  = aCopiedSurface->BasisSurface();

  // They should be different objects
  EXPECT_NE(anOrigBasis.get(), aCopyBasis.get());

  // But functionally equivalent
  double anUFirst, anULast, aVFirst, aVLast;
  anOrigBasis->Bounds(anUFirst, anULast, aVFirst, aVLast);

  double anUFirstCopy, anULastCopy, aVFirstCopy, aVLastCopy;
  aCopyBasis->Bounds(anUFirstCopy, anULastCopy, aVFirstCopy, aVLastCopy);

  EXPECT_DOUBLE_EQ(anUFirst, anUFirstCopy);
  EXPECT_DOUBLE_EQ(anULast, anULastCopy);
  EXPECT_DOUBLE_EQ(aVFirst, aVFirstCopy);
  EXPECT_DOUBLE_EQ(aVLast, aVLastCopy);
}

TEST_F(Geom_OffsetSurface_Test, CopyMethodUsesOptimizedConstructor)
{
  // Test that Copy() method uses the optimized copy constructor
  occ::handle<Geom_Geometry>      aCopiedGeom    = myOriginalSurface->Copy();
  occ::handle<Geom_OffsetSurface> aCopiedSurface = occ::down_cast<Geom_OffsetSurface>(aCopiedGeom);

  EXPECT_FALSE(aCopiedSurface.IsNull());

  // Verify the copy is functionally identical
  EXPECT_DOUBLE_EQ(myOriginalSurface->Offset(), aCopiedSurface->Offset());

  // Test evaluation at several points
  for (double u = -5.0; u <= 5.0; u += 2.5)
  {
    for (double v = -5.0; v <= 5.0; v += 2.5)
    {
      gp_Pnt anOrigPnt = myOriginalSurface->Value(u, v);
      gp_Pnt aCopyPnt  = aCopiedSurface->Value(u, v);
      EXPECT_TRUE(anOrigPnt.IsEqual(aCopyPnt, 1e-10));
    }
  }
}

TEST_F(Geom_OffsetSurface_Test, CopyIndependence)
{
  occ::handle<Geom_OffsetSurface> aCopiedSurface = new Geom_OffsetSurface(*myOriginalSurface);

  // Store original offset value
  double anOrigOffset = aCopiedSurface->Offset();

  // Modify the original surface
  myOriginalSurface->SetOffsetValue(15.0);

  // Verify the copied surface is not affected
  EXPECT_DOUBLE_EQ(aCopiedSurface->Offset(), anOrigOffset);
  EXPECT_NE(aCopiedSurface->Offset(), myOriginalSurface->Offset());
}

// Tests for Surface() method - equivalent surface computation for canonical surfaces.

TEST(Geom_OffsetSurface_EquivalentSurface, Plane_ReturnsTranslatedPlane)
{
  // Create a plane at origin with Z-normal.
  gp_Ax3                  anAxis(gp_Pnt(1.0, 2.0, 3.0), gp_Dir(0, 0, 1));
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(anAxis);

  const double                    anOffset     = 5.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aPlane, anOffset);

  // Get equivalent surface.
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  // Should be a plane.
  occ::handle<Geom_Plane> anEquivPlane = occ::down_cast<Geom_Plane>(anEquiv);
  ASSERT_FALSE(anEquivPlane.IsNull());

  // Verify the plane is translated by offset along normal.
  gp_Pnt anOrigLoc  = aPlane->Location();
  gp_Pnt anEquivLoc = anEquivPlane->Location();
  EXPECT_NEAR(anEquivLoc.Z() - anOrigLoc.Z(), anOffset, Precision::Confusion());
  EXPECT_NEAR(anEquivLoc.X(), anOrigLoc.X(), Precision::Confusion());
  EXPECT_NEAR(anEquivLoc.Y(), anOrigLoc.Y(), Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, Cylinder_PositiveOffset_ReturnsLargerCylinder)
{
  // Create a cylinder with radius 10.
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = 3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  occ::handle<Geom_CylindricalSurface> anEquivCyl =
    occ::down_cast<Geom_CylindricalSurface>(anEquiv);
  ASSERT_FALSE(anEquivCyl.IsNull());

  // Radius should increase by offset.
  EXPECT_NEAR(anEquivCyl->Radius(), 13.0, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, Cylinder_NegativeOffset_ReturnsSmallerCylinder)
{
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = -3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  occ::handle<Geom_CylindricalSurface> anEquivCyl =
    occ::down_cast<Geom_CylindricalSurface>(anEquiv);
  ASSERT_FALSE(anEquivCyl.IsNull());

  EXPECT_NEAR(anEquivCyl->Radius(), 7.0, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, Cylinder_NegativeRadiusFlip_ReturnsFlippedCylinder)
{
  // Offset that makes radius negative should flip the surface.
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 5.0);

  const double                    anOffset     = -8.0; // Results in radius = -3
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  occ::handle<Geom_CylindricalSurface> anEquivCyl =
    occ::down_cast<Geom_CylindricalSurface>(anEquiv);
  ASSERT_FALSE(anEquivCyl.IsNull());

  // Radius should be absolute value.
  EXPECT_NEAR(anEquivCyl->Radius(), 3.0, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, Sphere_PositiveOffset_ReturnsLargerSphere)
{
  gp_Ax3                             anAxis(gp_Pnt(1, 2, 3), gp_Dir(0, 0, 1));
  occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(anAxis, 10.0);

  const double                    anOffset     = 5.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aSphere, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  occ::handle<Geom_SphericalSurface> anEquivSphere = occ::down_cast<Geom_SphericalSurface>(anEquiv);
  ASSERT_FALSE(anEquivSphere.IsNull());

  EXPECT_NEAR(anEquivSphere->Radius(), 15.0, Precision::Confusion());
  // Center should remain the same.
  EXPECT_TRUE(anEquivSphere->Location().IsEqual(aSphere->Location(), Precision::Confusion()));
}

TEST(Geom_OffsetSurface_EquivalentSurface, Sphere_NegativeRadiusFlip_ReturnsFlippedSphere)
{
  gp_Ax3                             anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(anAxis, 5.0);

  const double                    anOffset     = -8.0; // Results in radius = -3
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aSphere, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  occ::handle<Geom_SphericalSurface> anEquivSphere = occ::down_cast<Geom_SphericalSurface>(anEquiv);
  ASSERT_FALSE(anEquivSphere.IsNull());

  EXPECT_NEAR(anEquivSphere->Radius(), 3.0, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, Cone_PositiveOffset_ReturnsOffsetCone)
{
  gp_Ax3                           anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const double                     aSemiAngle = M_PI / 6.0; // 30 degrees
  const double                     aRefRadius = 10.0;
  occ::handle<Geom_ConicalSurface> aCone = new Geom_ConicalSurface(anAxis, aSemiAngle, aRefRadius);

  const double                    anOffset = 2.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf =
    new Geom_OffsetSurface(new Geom_RectangularTrimmedSurface(aCone, 0., 2 * M_PI, 0., 11.),
                           anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  occ::handle<Geom_ConicalSurface> anEquivCone = occ::down_cast<Geom_ConicalSurface>(
    occ::down_cast<Geom_RectangularTrimmedSurface>(anEquiv)->BasisSurface());
  ASSERT_FALSE(anEquivCone.IsNull());

  // Semi-angle should remain the same.
  EXPECT_NEAR(anEquivCone->SemiAngle(), aSemiAngle, Precision::Confusion());

  // Reference radius should change by offset * cos(alpha).
  const double anExpectedRadius = aRefRadius + anOffset * std::cos(aSemiAngle);
  EXPECT_NEAR(anEquivCone->RefRadius(), anExpectedRadius, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, Torus_PositiveOffset_ReturnsLargerTorus)
{
  gp_Ax3                            anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const double                      aMajorRadius = 20.0;
  const double                      aMinorRadius = 5.0;
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(anAxis, aMajorRadius, aMinorRadius);

  const double                    anOffset     = 2.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aTorus, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  occ::handle<Geom_ToroidalSurface> anEquivTorus = occ::down_cast<Geom_ToroidalSurface>(anEquiv);
  ASSERT_FALSE(anEquivTorus.IsNull());

  // Major radius should remain the same.
  EXPECT_NEAR(anEquivTorus->MajorRadius(), aMajorRadius, Precision::Confusion());
  // Minor radius should increase by offset.
  EXPECT_NEAR(anEquivTorus->MinorRadius(), aMinorRadius + anOffset, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, Torus_NegativeOffset_ReturnsSmallerTorus)
{
  gp_Ax3                            anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const double                      aMajorRadius = 20.0;
  const double                      aMinorRadius = 5.0;
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(anAxis, aMajorRadius, aMinorRadius);

  const double                    anOffset     = -2.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aTorus, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  occ::handle<Geom_ToroidalSurface> anEquivTorus = occ::down_cast<Geom_ToroidalSurface>(anEquiv);
  ASSERT_FALSE(anEquivTorus.IsNull());

  EXPECT_NEAR(anEquivTorus->MajorRadius(), aMajorRadius, Precision::Confusion());
  EXPECT_NEAR(anEquivTorus->MinorRadius(), aMinorRadius - 2.0, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, Torus_NegativeMinorRadius_ReturnsNull)
{
  gp_Ax3                            anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const double                      aMajorRadius = 20.0;
  const double                      aMinorRadius = 3.0;
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(anAxis, aMajorRadius, aMinorRadius);

  const double                    anOffset     = -5.0; // Results in minor radius = -2
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aTorus, anOffset);

  // Torus with opposite minor radius has V shifted by PI.
  EXPECT_TRUE(anOffsetSurf->Surface().IsNull());
}

TEST(Geom_OffsetSurface_EquivalentSurface, ZeroOffset_ReturnsBasisSurface)
{
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, 0.0);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  // Should return the internal basis surface (which is a copy of the original).
  EXPECT_EQ(anEquiv.get(), anOffsetSurf->BasisSurface().get());

  // The equivalent should be geometrically identical to the original.
  occ::handle<Geom_CylindricalSurface> anEquivCyl =
    occ::down_cast<Geom_CylindricalSurface>(anEquiv);
  ASSERT_FALSE(anEquivCyl.IsNull());
  EXPECT_NEAR(anEquivCyl->Radius(), 10.0, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, TrimmedPlane_ReturnsTrimmedTranslatedPlane)
{
  gp_Ax3                  anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(anAxis);

  // Create trimmed surface.
  occ::handle<Geom_RectangularTrimmedSurface> aTrimmed =
    new Geom_RectangularTrimmedSurface(aPlane, 0.0, 10.0, 0.0, 5.0);

  const double                    anOffset     = 3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aTrimmed, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  // Should be a trimmed surface.
  occ::handle<Geom_RectangularTrimmedSurface> anEquivTrimmed =
    occ::down_cast<Geom_RectangularTrimmedSurface>(anEquiv);
  ASSERT_FALSE(anEquivTrimmed.IsNull());

  // Verify bounds are preserved.
  double U1, U2, V1, V2;
  anEquivTrimmed->Bounds(U1, U2, V1, V2);
  EXPECT_NEAR(U1, 0.0, Precision::Confusion());
  EXPECT_NEAR(U2, 10.0, Precision::Confusion());
  EXPECT_NEAR(V1, 0.0, Precision::Confusion());
  EXPECT_NEAR(V2, 5.0, Precision::Confusion());
}

TEST(Geom_OffsetSurface_EquivalentSurface, DegenerateCylinder_ReturnsNull)
{
  // Offset that makes radius too small (degenerate case).
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 1.0);

  // Offset close to -1 should result in degenerate surface.
  const double                    anOffset     = -1.0 + 0.5 * Precision::Confusion();
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  // Degenerate surface should return null.
  EXPECT_TRUE(anEquiv.IsNull());
}

TEST(Geom_OffsetSurface_EquivalentSurface, EquivalentSurface_EvaluationConsistency)
{
  // Verify that evaluation on offset surface matches evaluation on equivalent surface.
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = 3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());

  // Test evaluation at several points.
  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = -5.0; v <= 5.0; v += 2.5)
    {
      gp_Pnt anOffsetPnt = anOffsetSurf->Value(u, v);
      gp_Pnt anEquivPnt  = anEquiv->Value(u, v);
      EXPECT_TRUE(anOffsetPnt.IsEqual(anEquivPnt, Precision::Confusion()))
        << "Mismatch at u=" << u << ", v=" << v;
    }
  }
}

// Tests for D0, D1, D2, D3 consistency between offset surface and equivalent surface via adaptor.

TEST(Geom_OffsetSurface_Derivatives, Plane_D0D1D2D3_Consistency)
{
  gp_Ax3                  anAxis(gp_Pnt(1.0, 2.0, 3.0), gp_Dir(0, 0, 1));
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(anAxis);

  const double                    anOffset     = 5.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aPlane, anOffset);

  // Create adaptors for offset surface and equivalent surface.
  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  // Test at several points.
  for (double u = -5.0; u <= 5.0; u += 2.5)
  {
    for (double v = -5.0; v <= 5.0; v += 2.5)
    {
      // D0
      gp_Pnt aP1, aP2;
      anOffsetAdaptor.D0(u, v, aP1);
      anEquivAdaptor.D0(u, v, aP2);
      EXPECT_TRUE(aP1.IsEqual(aP2, aTol)) << "D0 mismatch at u=" << u << ", v=" << v;

      // D1
      gp_Pnt aP1D1, aP2D1;
      gp_Vec aD1U1, aD1V1, aD1U2, aD1V2;
      anOffsetAdaptor.D1(u, v, aP1D1, aD1U1, aD1V1);
      anEquivAdaptor.D1(u, v, aP2D1, aD1U2, aD1V2);
      EXPECT_TRUE(aP1D1.IsEqual(aP2D1, aTol)) << "D1 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1U1, aD1U2, aTol)) << "D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1V1, aD1V2, aTol)) << "D1V mismatch at u=" << u << ", v=" << v;

      // D2
      gp_Pnt aP1D2, aP2D2;
      gp_Vec aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1;
      gp_Vec aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2;
      anOffsetAdaptor.D2(u, v, aP1D2, aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1);
      anEquivAdaptor.D2(u, v, aP2D2, aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2);
      EXPECT_TRUE(aP1D2.IsEqual(aP2D2, aTol)) << "D2 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2U1, aD2U2, aTol)) << "D2U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2V1, aD2V2, aTol)) << "D2V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2UV1, aD2UV2, aTol)) << "D2UV mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_Derivatives, Cylinder_D0D1D2D3_Consistency)
{
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = 3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = -5.0; v <= 5.0; v += 2.5)
    {
      // D0
      gp_Pnt aP1, aP2;
      anOffsetAdaptor.D0(u, v, aP1);
      anEquivAdaptor.D0(u, v, aP2);
      EXPECT_TRUE(aP1.IsEqual(aP2, aTol)) << "D0 mismatch at u=" << u << ", v=" << v;

      // D1
      gp_Pnt aP1D1, aP2D1;
      gp_Vec aD1U1, aD1V1, aD1U2, aD1V2;
      anOffsetAdaptor.D1(u, v, aP1D1, aD1U1, aD1V1);
      anEquivAdaptor.D1(u, v, aP2D1, aD1U2, aD1V2);
      EXPECT_TRUE(aP1D1.IsEqual(aP2D1, aTol)) << "D1 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1U1, aD1U2, aTol)) << "D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1V1, aD1V2, aTol)) << "D1V mismatch at u=" << u << ", v=" << v;

      // D2
      gp_Pnt aP1D2, aP2D2;
      gp_Vec aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1;
      gp_Vec aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2;
      anOffsetAdaptor.D2(u, v, aP1D2, aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1);
      anEquivAdaptor.D2(u, v, aP2D2, aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2);
      EXPECT_TRUE(aP1D2.IsEqual(aP2D2, aTol)) << "D2 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2U1, aD2U2, aTol)) << "D2U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2V1, aD2V2, aTol)) << "D2V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2UV1, aD2UV2, aTol)) << "D2UV mismatch at u=" << u << ", v=" << v;

      // D3
      gp_Pnt aP1D3, aP2D3;
      gp_Vec aD1U1D3, aD1V1D3, aD2U1D3, aD2V1D3, aD2UV1D3, aD3U1, aD3V1, aD3UUV1, aD3UVV1;
      gp_Vec aD1U2D3, aD1V2D3, aD2U2D3, aD2V2D3, aD2UV2D3, aD3U2, aD3V2, aD3UUV2, aD3UVV2;
      anOffsetAdaptor.D3(u,
                         v,
                         aP1D3,
                         aD1U1D3,
                         aD1V1D3,
                         aD2U1D3,
                         aD2V1D3,
                         aD2UV1D3,
                         aD3U1,
                         aD3V1,
                         aD3UUV1,
                         aD3UVV1);
      anEquivAdaptor.D3(u,
                        v,
                        aP2D3,
                        aD1U2D3,
                        aD1V2D3,
                        aD2U2D3,
                        aD2V2D3,
                        aD2UV2D3,
                        aD3U2,
                        aD3V2,
                        aD3UUV2,
                        aD3UVV2);
      EXPECT_TRUE(aP1D3.IsEqual(aP2D3, aTol)) << "D3 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD3U1, aD3U2, aTol)) << "D3U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD3V1, aD3V2, aTol)) << "D3V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD3UUV1, aD3UUV2, aTol))
        << "D3UUV mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD3UVV1, aD3UVV2, aTol))
        << "D3UVV mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_Derivatives, Sphere_D0D1D2D3_Consistency)
{
  gp_Ax3                             anAxis(gp_Pnt(1, 2, 3), gp_Dir(0, 0, 1));
  occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(anAxis, 10.0);

  const double                    anOffset     = 5.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aSphere, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  // Avoid poles at v = +/- PI/2.
  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = -M_PI / 3.0; v <= M_PI / 3.0; v += M_PI / 6.0)
    {
      // D0
      gp_Pnt aP1, aP2;
      anOffsetAdaptor.D0(u, v, aP1);
      anEquivAdaptor.D0(u, v, aP2);
      EXPECT_TRUE(aP1.IsEqual(aP2, aTol)) << "D0 mismatch at u=" << u << ", v=" << v;

      // D1
      gp_Pnt aP1D1, aP2D1;
      gp_Vec aD1U1, aD1V1, aD1U2, aD1V2;
      anOffsetAdaptor.D1(u, v, aP1D1, aD1U1, aD1V1);
      anEquivAdaptor.D1(u, v, aP2D1, aD1U2, aD1V2);
      EXPECT_TRUE(aP1D1.IsEqual(aP2D1, aTol)) << "D1 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1U1, aD1U2, aTol)) << "D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1V1, aD1V2, aTol)) << "D1V mismatch at u=" << u << ", v=" << v;

      // D2
      gp_Pnt aP1D2, aP2D2;
      gp_Vec aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1;
      gp_Vec aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2;
      anOffsetAdaptor.D2(u, v, aP1D2, aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1);
      anEquivAdaptor.D2(u, v, aP2D2, aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2);
      EXPECT_TRUE(aP1D2.IsEqual(aP2D2, aTol)) << "D2 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2U1, aD2U2, aTol)) << "D2U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2V1, aD2V2, aTol)) << "D2V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2UV1, aD2UV2, aTol)) << "D2UV mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_Derivatives, Cone_D0D1D2_Consistency)
{
  gp_Ax3                           anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const double                     aSemiAngle = M_PI / 6.0;
  const double                     aRefRadius = 10.0;
  occ::handle<Geom_ConicalSurface> aCone = new Geom_ConicalSurface(anAxis, aSemiAngle, aRefRadius);

  const double                    anOffset = 2.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf =
    new Geom_OffsetSurface(new Geom_RectangularTrimmedSurface(aCone, 0., 2 * M_PI, 0., 11.),
                           anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = 1.0; v <= 10.0; v += 3.0) // Avoid apex at v=0.
    {
      // D0
      gp_Pnt aP1, aP2;
      anOffsetAdaptor.D0(u, v, aP1);
      anEquivAdaptor.D0(u, v, aP2);
      EXPECT_TRUE(aP1.IsEqual(aP2, aTol)) << "D0 mismatch at u=" << u << ", v=" << v;

      // D1
      gp_Pnt aP1D1, aP2D1;
      gp_Vec aD1U1, aD1V1, aD1U2, aD1V2;
      anOffsetAdaptor.D1(u, v, aP1D1, aD1U1, aD1V1);
      anEquivAdaptor.D1(u, v, aP2D1, aD1U2, aD1V2);
      EXPECT_TRUE(aP1D1.IsEqual(aP2D1, aTol)) << "D1 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1U1, aD1U2, aTol)) << "D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1V1, aD1V2, aTol)) << "D1V mismatch at u=" << u << ", v=" << v;

      // D2
      gp_Pnt aP1D2, aP2D2;
      gp_Vec aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1;
      gp_Vec aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2;
      anOffsetAdaptor.D2(u, v, aP1D2, aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1);
      anEquivAdaptor.D2(u, v, aP2D2, aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2);
      EXPECT_TRUE(aP1D2.IsEqual(aP2D2, aTol)) << "D2 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2U1, aD2U2, aTol)) << "D2U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2V1, aD2V2, aTol)) << "D2V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2UV1, aD2UV2, aTol)) << "D2UV mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_Derivatives, Torus_D0D1D2D3_Consistency)
{
  gp_Ax3                            anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const double                      aMajorRadius = 20.0;
  const double                      aMinorRadius = 5.0;
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(anAxis, aMajorRadius, aMinorRadius);

  const double                    anOffset     = 2.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aTorus, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = 0.0; v < 2.0 * M_PI; v += M_PI / 4.0)
    {
      // D0
      gp_Pnt aP1, aP2;
      anOffsetAdaptor.D0(u, v, aP1);
      anEquivAdaptor.D0(u, v, aP2);
      EXPECT_TRUE(aP1.IsEqual(aP2, aTol)) << "D0 mismatch at u=" << u << ", v=" << v;

      // D1
      gp_Pnt aP1D1, aP2D1;
      gp_Vec aD1U1, aD1V1, aD1U2, aD1V2;
      anOffsetAdaptor.D1(u, v, aP1D1, aD1U1, aD1V1);
      anEquivAdaptor.D1(u, v, aP2D1, aD1U2, aD1V2);
      EXPECT_TRUE(aP1D1.IsEqual(aP2D1, aTol)) << "D1 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1U1, aD1U2, aTol)) << "D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1V1, aD1V2, aTol)) << "D1V mismatch at u=" << u << ", v=" << v;

      // D2
      gp_Pnt aP1D2, aP2D2;
      gp_Vec aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1;
      gp_Vec aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2;
      anOffsetAdaptor.D2(u, v, aP1D2, aD1U1D2, aD1V1D2, aD2U1, aD2V1, aD2UV1);
      anEquivAdaptor.D2(u, v, aP2D2, aD1U2D2, aD1V2D2, aD2U2, aD2V2, aD2UV2);
      EXPECT_TRUE(aP1D2.IsEqual(aP2D2, aTol)) << "D2 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2U1, aD2U2, aTol)) << "D2U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2V1, aD2V2, aTol)) << "D2V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD2UV1, aD2UV2, aTol)) << "D2UV mismatch at u=" << u << ", v=" << v;

      // D3
      gp_Pnt aP1D3, aP2D3;
      gp_Vec aD1U1D3, aD1V1D3, aD2U1D3, aD2V1D3, aD2UV1D3, aD3U1, aD3V1, aD3UUV1, aD3UVV1;
      gp_Vec aD1U2D3, aD1V2D3, aD2U2D3, aD2V2D3, aD2UV2D3, aD3U2, aD3V2, aD3UUV2, aD3UVV2;
      anOffsetAdaptor.D3(u,
                         v,
                         aP1D3,
                         aD1U1D3,
                         aD1V1D3,
                         aD2U1D3,
                         aD2V1D3,
                         aD2UV1D3,
                         aD3U1,
                         aD3V1,
                         aD3UUV1,
                         aD3UVV1);
      anEquivAdaptor.D3(u,
                        v,
                        aP2D3,
                        aD1U2D3,
                        aD1V2D3,
                        aD2U2D3,
                        aD2V2D3,
                        aD2UV2D3,
                        aD3U2,
                        aD3V2,
                        aD3UUV2,
                        aD3UVV2);
      EXPECT_TRUE(aP1D3.IsEqual(aP2D3, aTol)) << "D3 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD3U1, aD3U2, aTol)) << "D3U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD3V1, aD3V2, aTol)) << "D3V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD3UUV1, aD3UUV2, aTol))
        << "D3UUV mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD3UVV1, aD3UVV2, aTol))
        << "D3UVV mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_Derivatives, Cylinder_DN_Consistency)
{
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = 3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;
  const double u    = M_PI / 3.0;
  const double v    = 2.5;

  // Test various derivative orders.
  for (int Nu = 0; Nu <= 3; ++Nu)
  {
    for (int Nv = 0; Nv <= 3; ++Nv)
    {
      if (Nu + Nv == 0 || Nu + Nv > 3)
      {
        continue;
      }
      gp_Vec aDN1 = anOffsetAdaptor.DN(u, v, Nu, Nv);
      gp_Vec aDN2 = anEquivAdaptor.DN(u, v, Nu, Nv);
      EXPECT_TRUE(VectorsEqual(aDN1, aDN2, aTol))
        << "DN(" << Nu << "," << Nv << ") mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_Derivatives, NegativeOffset_Cylinder_D0D1D2_Consistency)
{
  // Test with negative offset (smaller cylinder).
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = -3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 3.0)
  {
    for (double v = -3.0; v <= 3.0; v += 2.0)
    {
      gp_Pnt aP1, aP2;
      gp_Vec aD1U1, aD1V1, aD1U2, aD1V2;
      anOffsetAdaptor.D1(u, v, aP1, aD1U1, aD1V1);
      anEquivAdaptor.D1(u, v, aP2, aD1U2, aD1V2);
      EXPECT_TRUE(aP1.IsEqual(aP2, aTol)) << "D1 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1U1, aD1U2, aTol)) << "D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1V1, aD1V2, aTol)) << "D1V mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_Derivatives, FlippedCylinder_D0D1_Consistency)
{
  // Test with offset that causes cylinder flip (negative radius).
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 5.0);

  const double                    anOffset     = -8.0; // Results in flipped cylinder with radius 3.
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 3.0)
  {
    for (double v = -3.0; v <= 3.0; v += 2.0)
    {
      gp_Pnt aP1, aP2;
      gp_Vec aD1U1, aD1V1, aD1U2, aD1V2;
      anOffsetAdaptor.D1(u, v, aP1, aD1U1, aD1V1);
      anEquivAdaptor.D1(u, v, aP2, aD1U2, aD1V2);
      EXPECT_TRUE(aP1.IsEqual(aP2, aTol)) << "D1 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1U1, aD1U2, aTol)) << "D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aD1V1, aD1V2, aTol)) << "D1V mismatch at u=" << u << ", v=" << v;
    }
  }
}

// Three-way consistency tests: Direct Geom_OffsetSurface vs OffsetAdaptor vs EquivalentAdaptor.

TEST(Geom_OffsetSurface_ThreeWay, Cylinder_D0_ThreeWayConsistency)
{
  // Verify that direct Geom_OffsetSurface, adaptor from offset surface, and adaptor
  // from equivalent surface all return the same values.
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = 3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  // Create adaptors.
  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = -5.0; v <= 5.0; v += 2.5)
    {
      // 1. Direct evaluation on Geom_OffsetSurface.
      gp_Pnt aDirectPnt = anOffsetSurf->Value(u, v);

      // 2. Evaluation via adaptor from offset surface.
      gp_Pnt aOffsetAdaptorPnt;
      anOffsetAdaptor.D0(u, v, aOffsetAdaptorPnt);

      // 3. Evaluation via adaptor from equivalent surface.
      gp_Pnt aEquivAdaptorPnt;
      anEquivAdaptor.D0(u, v, aEquivAdaptorPnt);

      EXPECT_TRUE(aDirectPnt.IsEqual(aOffsetAdaptorPnt, aTol))
        << "Direct vs OffsetAdaptor D0 mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(aDirectPnt.IsEqual(aEquivAdaptorPnt, aTol))
        << "Direct vs EquivAdaptor D0 mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(aOffsetAdaptorPnt.IsEqual(aEquivAdaptorPnt, aTol))
        << "OffsetAdaptor vs EquivAdaptor D0 mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_ThreeWay, Cylinder_D1_ThreeWayConsistency)
{
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = 3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = -5.0; v <= 5.0; v += 2.5)
    {
      // 1. Direct evaluation on Geom_OffsetSurface.
      gp_Pnt aDirectPnt;
      gp_Vec aDirectD1U, aDirectD1V;
      anOffsetSurf->D1(u, v, aDirectPnt, aDirectD1U, aDirectD1V);

      // 2. Evaluation via adaptor from offset surface.
      gp_Pnt aOffsetAdaptorPnt;
      gp_Vec aOffsetAdaptorD1U, aOffsetAdaptorD1V;
      anOffsetAdaptor.D1(u, v, aOffsetAdaptorPnt, aOffsetAdaptorD1U, aOffsetAdaptorD1V);

      // 3. Evaluation via adaptor from equivalent surface.
      gp_Pnt aEquivAdaptorPnt;
      gp_Vec aEquivAdaptorD1U, aEquivAdaptorD1V;
      anEquivAdaptor.D1(u, v, aEquivAdaptorPnt, aEquivAdaptorD1U, aEquivAdaptorD1V);

      // Point consistency.
      EXPECT_TRUE(aDirectPnt.IsEqual(aOffsetAdaptorPnt, aTol))
        << "Direct vs OffsetAdaptor D1 point mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(aDirectPnt.IsEqual(aEquivAdaptorPnt, aTol))
        << "Direct vs EquivAdaptor D1 point mismatch at u=" << u << ", v=" << v;

      // D1U consistency.
      EXPECT_TRUE(VectorsEqual(aDirectD1U, aOffsetAdaptorD1U, aTol))
        << "Direct vs OffsetAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1U, aEquivAdaptorD1U, aTol))
        << "Direct vs EquivAdaptor D1U mismatch at u=" << u << ", v=" << v;

      // D1V consistency.
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aOffsetAdaptorD1V, aTol))
        << "Direct vs OffsetAdaptor D1V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aEquivAdaptorD1V, aTol))
        << "Direct vs EquivAdaptor D1V mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_ThreeWay, Cylinder_D2_ThreeWayConsistency)
{
  gp_Ax3                               anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  occ::handle<Geom_CylindricalSurface> aCyl = new Geom_CylindricalSurface(anAxis, 10.0);

  const double                    anOffset     = 3.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aCyl, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = -5.0; v <= 5.0; v += 2.5)
    {
      // 1. Direct evaluation on Geom_OffsetSurface.
      gp_Pnt aDirectPnt;
      gp_Vec aDirectD1U, aDirectD1V, aDirectD2U, aDirectD2V, aDirectD2UV;
      anOffsetSurf
        ->D2(u, v, aDirectPnt, aDirectD1U, aDirectD1V, aDirectD2U, aDirectD2V, aDirectD2UV);

      // 2. Evaluation via adaptor from offset surface.
      gp_Pnt aOffsetAdaptorPnt;
      gp_Vec aOffsetAdaptorD1U, aOffsetAdaptorD1V, aOffsetAdaptorD2U, aOffsetAdaptorD2V,
        aOffsetAdaptorD2UV;
      anOffsetAdaptor.D2(u,
                         v,
                         aOffsetAdaptorPnt,
                         aOffsetAdaptorD1U,
                         aOffsetAdaptorD1V,
                         aOffsetAdaptorD2U,
                         aOffsetAdaptorD2V,
                         aOffsetAdaptorD2UV);

      // 3. Evaluation via adaptor from equivalent surface.
      gp_Pnt aEquivAdaptorPnt;
      gp_Vec aEquivAdaptorD1U, aEquivAdaptorD1V, aEquivAdaptorD2U, aEquivAdaptorD2V,
        aEquivAdaptorD2UV;
      anEquivAdaptor.D2(u,
                        v,
                        aEquivAdaptorPnt,
                        aEquivAdaptorD1U,
                        aEquivAdaptorD1V,
                        aEquivAdaptorD2U,
                        aEquivAdaptorD2V,
                        aEquivAdaptorD2UV);

      // D2U consistency.
      EXPECT_TRUE(VectorsEqual(aDirectD2U, aOffsetAdaptorD2U, aTol))
        << "Direct vs OffsetAdaptor D2U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD2U, aEquivAdaptorD2U, aTol))
        << "Direct vs EquivAdaptor D2U mismatch at u=" << u << ", v=" << v;

      // D2V consistency.
      EXPECT_TRUE(VectorsEqual(aDirectD2V, aOffsetAdaptorD2V, aTol))
        << "Direct vs OffsetAdaptor D2V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD2V, aEquivAdaptorD2V, aTol))
        << "Direct vs EquivAdaptor D2V mismatch at u=" << u << ", v=" << v;

      // D2UV consistency.
      EXPECT_TRUE(VectorsEqual(aDirectD2UV, aOffsetAdaptorD2UV, aTol))
        << "Direct vs OffsetAdaptor D2UV mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD2UV, aEquivAdaptorD2UV, aTol))
        << "Direct vs EquivAdaptor D2UV mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_ThreeWay, Sphere_D0D1D2_ThreeWayConsistency)
{
  gp_Ax3                             anAxis(gp_Pnt(1, 2, 3), gp_Dir(0, 0, 1));
  occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(anAxis, 10.0);

  const double                    anOffset     = 5.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aSphere, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  // Avoid poles at v = +/- PI/2.
  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = -M_PI / 3.0; v <= M_PI / 3.0; v += M_PI / 6.0)
    {
      // D0.
      gp_Pnt aDirectPnt = anOffsetSurf->Value(u, v);
      gp_Pnt aOffsetAdaptorPnt, aEquivAdaptorPnt;
      anOffsetAdaptor.D0(u, v, aOffsetAdaptorPnt);
      anEquivAdaptor.D0(u, v, aEquivAdaptorPnt);

      EXPECT_TRUE(aDirectPnt.IsEqual(aOffsetAdaptorPnt, aTol))
        << "Sphere Direct vs OffsetAdaptor D0 mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(aDirectPnt.IsEqual(aEquivAdaptorPnt, aTol))
        << "Sphere Direct vs EquivAdaptor D0 mismatch at u=" << u << ", v=" << v;

      // D1.
      gp_Pnt aDirectD1Pnt;
      gp_Vec aDirectD1U, aDirectD1V;
      anOffsetSurf->D1(u, v, aDirectD1Pnt, aDirectD1U, aDirectD1V);

      gp_Pnt aOffsetD1Pnt, aEquivD1Pnt;
      gp_Vec aOffsetD1U, aOffsetD1V, aEquivD1U, aEquivD1V;
      anOffsetAdaptor.D1(u, v, aOffsetD1Pnt, aOffsetD1U, aOffsetD1V);
      anEquivAdaptor.D1(u, v, aEquivD1Pnt, aEquivD1U, aEquivD1V);

      EXPECT_TRUE(VectorsEqual(aDirectD1U, aOffsetD1U, aTol))
        << "Sphere Direct vs OffsetAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1U, aEquivD1U, aTol))
        << "Sphere Direct vs EquivAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aOffsetD1V, aTol))
        << "Sphere Direct vs OffsetAdaptor D1V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aEquivD1V, aTol))
        << "Sphere Direct vs EquivAdaptor D1V mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_ThreeWay, Plane_D0D1D2_ThreeWayConsistency)
{
  gp_Ax3                  anAxis(gp_Pnt(1.0, 2.0, 3.0), gp_Dir(0, 0, 1));
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(anAxis);

  const double                    anOffset     = 5.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aPlane, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = -5.0; u <= 5.0; u += 2.5)
  {
    for (double v = -5.0; v <= 5.0; v += 2.5)
    {
      // D0.
      gp_Pnt aDirectPnt = anOffsetSurf->Value(u, v);
      gp_Pnt aOffsetAdaptorPnt, aEquivAdaptorPnt;
      anOffsetAdaptor.D0(u, v, aOffsetAdaptorPnt);
      anEquivAdaptor.D0(u, v, aEquivAdaptorPnt);

      EXPECT_TRUE(aDirectPnt.IsEqual(aOffsetAdaptorPnt, aTol))
        << "Plane Direct vs OffsetAdaptor D0 mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(aDirectPnt.IsEqual(aEquivAdaptorPnt, aTol))
        << "Plane Direct vs EquivAdaptor D0 mismatch at u=" << u << ", v=" << v;

      // D1.
      gp_Pnt aDirectD1Pnt;
      gp_Vec aDirectD1U, aDirectD1V;
      anOffsetSurf->D1(u, v, aDirectD1Pnt, aDirectD1U, aDirectD1V);

      gp_Pnt aOffsetD1Pnt, aEquivD1Pnt;
      gp_Vec aOffsetD1U, aOffsetD1V, aEquivD1U, aEquivD1V;
      anOffsetAdaptor.D1(u, v, aOffsetD1Pnt, aOffsetD1U, aOffsetD1V);
      anEquivAdaptor.D1(u, v, aEquivD1Pnt, aEquivD1U, aEquivD1V);

      EXPECT_TRUE(VectorsEqual(aDirectD1U, aOffsetD1U, aTol))
        << "Plane Direct vs OffsetAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1U, aEquivD1U, aTol))
        << "Plane Direct vs EquivAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aOffsetD1V, aTol))
        << "Plane Direct vs OffsetAdaptor D1V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aEquivD1V, aTol))
        << "Plane Direct vs EquivAdaptor D1V mismatch at u=" << u << ", v=" << v;

      // D2.
      gp_Pnt aDirectD2Pnt;
      gp_Vec aDirectD2D1U, aDirectD2D1V, aDirectD2U, aDirectD2V, aDirectD2UV;
      anOffsetSurf
        ->D2(u, v, aDirectD2Pnt, aDirectD2D1U, aDirectD2D1V, aDirectD2U, aDirectD2V, aDirectD2UV);

      gp_Pnt aOffsetD2Pnt, aEquivD2Pnt;
      gp_Vec aOffsetD2D1U, aOffsetD2D1V, aOffsetD2U, aOffsetD2V, aOffsetD2UV;
      gp_Vec aEquivD2D1U, aEquivD2D1V, aEquivD2U, aEquivD2V, aEquivD2UV;
      anOffsetAdaptor
        .D2(u, v, aOffsetD2Pnt, aOffsetD2D1U, aOffsetD2D1V, aOffsetD2U, aOffsetD2V, aOffsetD2UV);
      anEquivAdaptor
        .D2(u, v, aEquivD2Pnt, aEquivD2D1U, aEquivD2D1V, aEquivD2U, aEquivD2V, aEquivD2UV);

      EXPECT_TRUE(VectorsEqual(aDirectD2U, aOffsetD2U, aTol))
        << "Plane Direct vs OffsetAdaptor D2U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD2U, aEquivD2U, aTol))
        << "Plane Direct vs EquivAdaptor D2U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD2V, aOffsetD2V, aTol))
        << "Plane Direct vs OffsetAdaptor D2V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD2V, aEquivD2V, aTol))
        << "Plane Direct vs EquivAdaptor D2V mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_ThreeWay, Torus_D0D1D2_ThreeWayConsistency)
{
  gp_Ax3                            anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const double                      aMajorRadius = 20.0;
  const double                      aMinorRadius = 5.0;
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(anAxis, aMajorRadius, aMinorRadius);

  const double                    anOffset     = 2.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf = new Geom_OffsetSurface(aTorus, anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = 0.0; v < 2.0 * M_PI; v += M_PI / 4.0)
    {
      // D0.
      gp_Pnt aDirectPnt = anOffsetSurf->Value(u, v);
      gp_Pnt aOffsetAdaptorPnt, aEquivAdaptorPnt;
      anOffsetAdaptor.D0(u, v, aOffsetAdaptorPnt);
      anEquivAdaptor.D0(u, v, aEquivAdaptorPnt);

      EXPECT_TRUE(aDirectPnt.IsEqual(aOffsetAdaptorPnt, aTol))
        << "Torus Direct vs OffsetAdaptor D0 mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(aDirectPnt.IsEqual(aEquivAdaptorPnt, aTol))
        << "Torus Direct vs EquivAdaptor D0 mismatch at u=" << u << ", v=" << v;

      // D1.
      gp_Pnt aDirectD1Pnt;
      gp_Vec aDirectD1U, aDirectD1V;
      anOffsetSurf->D1(u, v, aDirectD1Pnt, aDirectD1U, aDirectD1V);

      gp_Pnt aOffsetD1Pnt, aEquivD1Pnt;
      gp_Vec aOffsetD1U, aOffsetD1V, aEquivD1U, aEquivD1V;
      anOffsetAdaptor.D1(u, v, aOffsetD1Pnt, aOffsetD1U, aOffsetD1V);
      anEquivAdaptor.D1(u, v, aEquivD1Pnt, aEquivD1U, aEquivD1V);

      EXPECT_TRUE(VectorsEqual(aDirectD1U, aOffsetD1U, aTol))
        << "Torus Direct vs OffsetAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1U, aEquivD1U, aTol))
        << "Torus Direct vs EquivAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aOffsetD1V, aTol))
        << "Torus Direct vs OffsetAdaptor D1V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aEquivD1V, aTol))
        << "Torus Direct vs EquivAdaptor D1V mismatch at u=" << u << ", v=" << v;
    }
  }
}

TEST(Geom_OffsetSurface_ThreeWay, Cone_D0D1_ThreeWayConsistency)
{
  gp_Ax3                           anAxis(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  const double                     aSemiAngle = M_PI / 6.0;
  const double                     aRefRadius = 10.0;
  occ::handle<Geom_ConicalSurface> aCone = new Geom_ConicalSurface(anAxis, aSemiAngle, aRefRadius);

  const double                    anOffset = 2.0;
  occ::handle<Geom_OffsetSurface> anOffsetSurf =
    new Geom_OffsetSurface(new Geom_RectangularTrimmedSurface(aCone, 0., 2 * M_PI, 0., 11.),
                           anOffset);

  GeomAdaptor_Surface       anOffsetAdaptor(anOffsetSurf);
  occ::handle<Geom_Surface> anEquiv = anOffsetSurf->Surface();
  ASSERT_FALSE(anEquiv.IsNull());
  GeomAdaptor_Surface anEquivAdaptor(anEquiv);

  const double aTol = 1e-10;

  for (double u = 0.0; u < 2.0 * M_PI; u += M_PI / 4.0)
  {
    for (double v = 1.0; v <= 10.0; v += 3.0) // Avoid apex at v=0.
    {
      // D0.
      gp_Pnt aDirectPnt = anOffsetSurf->Value(u, v);
      gp_Pnt aOffsetAdaptorPnt, aEquivAdaptorPnt;
      anOffsetAdaptor.D0(u, v, aOffsetAdaptorPnt);
      anEquivAdaptor.D0(u, v, aEquivAdaptorPnt);

      EXPECT_TRUE(aDirectPnt.IsEqual(aOffsetAdaptorPnt, aTol))
        << "Cone Direct vs OffsetAdaptor D0 mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(aDirectPnt.IsEqual(aEquivAdaptorPnt, aTol))
        << "Cone Direct vs EquivAdaptor D0 mismatch at u=" << u << ", v=" << v;

      // D1.
      gp_Pnt aDirectD1Pnt;
      gp_Vec aDirectD1U, aDirectD1V;
      anOffsetSurf->D1(u, v, aDirectD1Pnt, aDirectD1U, aDirectD1V);

      gp_Pnt aOffsetD1Pnt, aEquivD1Pnt;
      gp_Vec aOffsetD1U, aOffsetD1V, aEquivD1U, aEquivD1V;
      anOffsetAdaptor.D1(u, v, aOffsetD1Pnt, aOffsetD1U, aOffsetD1V);
      anEquivAdaptor.D1(u, v, aEquivD1Pnt, aEquivD1U, aEquivD1V);

      EXPECT_TRUE(VectorsEqual(aDirectD1U, aOffsetD1U, aTol))
        << "Cone Direct vs OffsetAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1U, aEquivD1U, aTol))
        << "Cone Direct vs EquivAdaptor D1U mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aOffsetD1V, aTol))
        << "Cone Direct vs OffsetAdaptor D1V mismatch at u=" << u << ", v=" << v;
      EXPECT_TRUE(VectorsEqual(aDirectD1V, aEquivD1V, aTol))
        << "Cone Direct vs EquivAdaptor D1V mismatch at u=" << u << ", v=" << v;
    }
  }
}

//==================================================================================================

TEST_F(Geom_OffsetSurface_Test, PlaneOffsetUsesOriginalDirectedUVNormal)
{
  for (const bool isUReversed : {false, true})
  {
    for (const bool isVReversed : {false, true})
    {
      for (const double aDistance : {-.25, .25})
      {
        const occ::handle<Geom_Plane> aPlane =
          new Geom_Plane(gp_Ax3(gp_Pnt(1, 2, 3), gp_Dir(1, 2, 3)));
        if (isUReversed)
        {
          aPlane->UReverse();
        }
        if (isVReversed)
        {
          aPlane->VReverse();
        }
        const auto [aPoint, aDU, aDV]              = aPlane->EvalD1(.375, -.625);
        const gp_Vec                    aNormal    = aDU.Crossed(aDV).Normalized();
        const gp_Pnt                    anExpected = aPoint.Translated(aDistance * aNormal);
        const Geom_OffsetSurface        anOffset(aPlane, aDistance);
        const occ::handle<Geom_Surface> anEquivalent = anOffset.Surface();
        ASSERT_FALSE(anEquivalent.IsNull());
        EXPECT_LE(anEquivalent->EvalD0(.375, -.625).Distance(anExpected), 1e-12);
        EXPECT_LE(anOffset.EvalD0(.375, -.625).Distance(anExpected), 1e-12);
      }
    }
  }
}

TEST(Geom_OffsetSurface_Parameters, NegativeCylinderPreservesBasisParametersAndDerivatives)
{
  for (const bool isIndirect : {false, true})
  {
    gp_Ax3 anAxis;
    if (isIndirect)
    {
      anAxis.XReverse();
    }
    const occ::handle<Geom_Surface> aBase     = new Geom_CylindricalSurface(anAxis, 2.);
    const double                    aDistance = isIndirect ? 3. : -3.;
    const Geom_OffsetSurface        anOffset(aBase, aDistance);
    const GeomAdaptor_Surface       anAdaptor(
      occ::handle<Geom_Surface>(new Geom_OffsetSurface(aBase, aDistance)));
    for (const double aU : {0., .7, 2.1})
    {
      gp_Pnt aPoint;
      gp_Vec aDU, aDV, aDUU, aDVV, aDUV;
      anOffset.D2(aU, .4, aPoint, aDU, aDV, aDUU, aDVV, aDUV);
      const gp_Vec aRadial(anAxis.XDirection().XYZ() * std::cos(aU)
                           + anAxis.YDirection().XYZ() * std::sin(aU));
      const gp_Vec aTangent(anAxis.XDirection().XYZ() * -std::sin(aU)
                            + anAxis.YDirection().XYZ() * std::cos(aU));
      EXPECT_NEAR(aPoint.Distance(offsetDefinition(*aBase, aU, .4, aDistance)), 0., 1.e-12);
      EXPECT_NEAR(anAdaptor.Value(aU, .4).Distance(aPoint), 0., 1.e-12);
      EXPECT_NEAR((aDU + aTangent).Magnitude(), 0., 1.e-12);
      EXPECT_NEAR((aDV - gp_Vec(anAxis.Direction())).Magnitude(), 0., 1.e-12);
      EXPECT_NEAR((aDUU - aRadial).Magnitude(), 0., 1.e-12);
      EXPECT_NEAR(aDVV.Magnitude(), 0., 1.e-12);
      EXPECT_NEAR(aDUV.Magnitude(), 0., 1.e-12);
      EXPECT_NEAR((anOffset.DN(aU, .4, 3, 0) - aTangent).Magnitude(), 0., 1.e-12);
    }
  }
}

TEST(Geom_OffsetSurface_Parameters, NegativeSpherePreservesBasisParameters)
{
  for (const bool isIndirect : {false, true})
  {
    gp_Ax3 anAxis;
    if (isIndirect)
    {
      anAxis.YReverse();
    }
    const occ::handle<Geom_Surface> aBase     = new Geom_SphericalSurface(anAxis, 2.);
    const double                    aDistance = isIndirect ? 3. : -3.;
    const Geom_OffsetSurface        anOffset(aBase, aDistance);
    for (const double aU : {.3, .7, 2.1})
    {
      for (const double aV : {-.4, .2, .6})
      {
        gp_Pnt aPoint;
        gp_Vec aDU, aDV;
        anOffset.D1(aU, aV, aPoint, aDU, aDV);
        EXPECT_NEAR(aPoint.Distance(offsetDefinition(*aBase, aU, aV, aDistance)), 0., 1.e-12);
        const gp_Vec aRadial(anAxis.XDirection().XYZ() * std::cos(aU)
                             + anAxis.YDirection().XYZ() * std::sin(aU));
        const gp_Vec aTangent(anAxis.XDirection().XYZ() * -std::sin(aU)
                              + anAxis.YDirection().XYZ() * std::cos(aU));
        EXPECT_NEAR((aDU + aTangent * std::cos(aV)).Magnitude(), 0., 1.e-12);
        EXPECT_NEAR(
          (aDV - (aRadial * std::sin(aV) - gp_Vec(anAxis.Direction()) * std::cos(aV))).Magnitude(),
          0.,
          1.e-12);
      }
    }
  }
}

TEST(Geom_OffsetSurface_Parameters, NegativeTorusMinorRadiusPreservesBothParameters)
{
  for (const bool isIndirect : {false, true})
  {
    gp_Ax3 anAxis;
    if (isIndirect)
    {
      anAxis.XReverse();
    }
    const occ::handle<Geom_Surface> aBase     = new Geom_ToroidalSurface(anAxis, 5., 1.);
    const double                    aDistance = isIndirect ? 2. : -2.;
    const Geom_OffsetSurface        anOffset(aBase, aDistance);
    for (const double aU : {.3, 1.1})
    {
      for (const double aV : {-.4, .7, 2.1})
      {
        gp_Pnt aPoint;
        gp_Vec aDU, aDV;
        anOffset.D1(aU, aV, aPoint, aDU, aDV);
        const gp_Vec aRadial(anAxis.XDirection().XYZ() * std::cos(aU)
                             + anAxis.YDirection().XYZ() * std::sin(aU));
        const gp_Vec aTangent(anAxis.XDirection().XYZ() * -std::sin(aU)
                              + anAxis.YDirection().XYZ() * std::cos(aU));
        EXPECT_NEAR(aPoint.Distance(offsetDefinition(*aBase, aU, aV, aDistance)), 0., 1.e-12);
        EXPECT_NEAR((aDU - aTangent * (5. - std::cos(aV))).Magnitude(), 0., 1.e-12);
        EXPECT_NEAR(
          (aDV - (aRadial * std::sin(aV) - gp_Vec(anAxis.Direction()) * std::cos(aV))).Magnitude(),
          0.,
          1.e-12);
      }
    }
  }
}

TEST(Geom_OffsetSurface_Parameters, SpindleTorusUsesTheLocalBasisNormal)
{
  const occ::handle<Geom_Surface> aBase = new Geom_ToroidalSurface(gp_Ax3(), 2., 3.);
  const Geom_OffsetSurface        anOffset(aBase, -2.5);
  EXPECT_TRUE(anOffset.Surface().IsNull());
  for (const double aV : {.2, 2.7})
  {
    EXPECT_NEAR(anOffset.Value(.7, aV).Distance(offsetDefinition(*aBase, .7, aV, -2.5)),
                0.,
                1.e-12);
  }
}

TEST(Geom_OffsetSurface_Parameters, FullConeUsesTheNormalOfEachNappe)
{
  const occ::handle<Geom_Surface> aBase = new Geom_ConicalSurface(gp_Ax3(), .4, 2.);
  const Geom_OffsetSurface        anOffset(aBase, .7);
  EXPECT_TRUE(anOffset.Surface().IsNull());
  for (const double aV : {-8., 8.})
  {
    EXPECT_NEAR(anOffset.Value(.7, aV).Distance(offsetDefinition(*aBase, .7, aV, .7)), 0., 1.e-12);
  }
}

TEST(Geom_OffsetSurface_Parameters, TrimmedNegativeConeNappeKeepsCanonicalParameters)
{
  const occ::handle<Geom_Surface> aCone = new Geom_ConicalSurface(gp_Ax3(), .4, 2.);
  const occ::handle<Geom_Surface> aBase =
    new Geom_RectangularTrimmedSurface(aCone, 0., 6., -10., -6.);
  const Geom_OffsetSurface        anOffset(aBase, -1.);
  const occ::handle<Geom_Surface> anEquivalent = anOffset.Surface();
  ASSERT_FALSE(anEquivalent.IsNull());
  for (const double aV : {-9., -7.})
  {
    const gp_Pnt anExpected = offsetDefinition(*aBase, .7, aV, -1.);
    EXPECT_NEAR(anOffset.Value(.7, aV).Distance(anExpected), 0., 1.e-12);
    EXPECT_NEAR(anEquivalent->Value(.7, aV).Distance(anExpected), 0., 1.e-12);
  }
}

TEST(Geom_OffsetSurface_Parameters, NestedOffsetsRespectChangedNormalOrientation)
{
  for (const bool useExtrusion : {false, true})
  {
    const occ::handle<Geom_Surface> aBase =
      useExtrusion
        ? occ::handle<Geom_Surface>(
            new Geom_SurfaceOfLinearExtrusion(new Geom_Circle(gp_Ax2(), 2.), gp_Dir(0., 0., 1.)))
        : occ::handle<Geom_Surface>(new Geom_CylindricalSurface(gp_Ax3(), 2.));
    const occ::handle<Geom_OffsetSurface> anInner = new Geom_OffsetSurface(aBase, -3.);
    const Geom_OffsetSurface              anOuter(anInner, 1.);
    for (const double aU : {.3, .7, 2.1})
    {
      EXPECT_NEAR(anOuter.Value(aU, .4).Distance(gp_Pnt(-2 * std::cos(aU), -2 * std::sin(aU), .4)),
                  0.,
                  1.e-12);
    }
  }
  const occ::handle<Geom_Surface>       aTorus  = new Geom_ToroidalSurface(gp_Ax3(), 5., 1.);
  const occ::handle<Geom_OffsetSurface> anInner = new Geom_OffsetSurface(aTorus, -2.);
  const Geom_OffsetSurface              anOuter(anInner, .25);
  const double                          aU = .7, aV = .4;
  EXPECT_NEAR(anOuter.Value(aU, aV).Distance(gp_Pnt((5. - 1.25 * std::cos(aV)) * std::cos(aU),
                                                    (5. - 1.25 * std::cos(aV)) * std::sin(aU),
                                                    -1.25 * std::sin(aV))),
              0.,
              1.e-12);
}

TEST(Geom_OffsetSurface_Parameters, NestedCone_NormalReversedOnOneNappe_AddsDistances)
{
  // Inner offset has reversed normal on one side of its apex only.
  const occ::handle<Geom_Surface>       aBase   = new Geom_ConicalSurface(gp_Ax3(), .4, 2.);
  const occ::handle<Geom_OffsetSurface> anInner = new Geom_OffsetSurface(aBase, -4.);
  const Geom_OffsetSurface              anOuter(anInner, .5);
  EXPECT_TRUE(occ::down_cast<Geom_OffsetSurface>(anOuter.BasisSurface()).IsNull());
  EXPECT_NEAR(anOuter.Offset(), -3.5, Precision::Confusion());
  EXPECT_NEAR(anOuter.Value(.7, 0.).Distance(offsetDefinition(*aBase, .7, 0., -3.5)), 0., 1.e-12);
  EXPECT_NEAR(anOuter.Value(.7, 20.).Distance(offsetDefinition(*aBase, .7, 20., -3.5)), 0., 1.e-12);
}

TEST(Geom_OffsetSurface_TransformTest, ParameterMethodsAgreeAndKeepPhysicalPoints)
{
  const gp_Ax3                                   anAxes;
  const std::array<occ::handle<Geom_Surface>, 5> aBases = {
    new Geom_Plane(anAxes),
    new Geom_CylindricalSurface(anAxes, 2.),
    new Geom_ConicalSurface(anAxes, .4, 2.),
    new Geom_SphericalSurface(anAxes, 2.),
    new Geom_ToroidalSurface(anAxes, 3., 1.)};
  for (size_t anIndex = 0; anIndex < aBases.size(); ++anIndex)
  {
    SCOPED_TRACE(anIndex);
    for (const bool isReflected : {false, true})
    {
      gp_Trsf aTransform;
      aTransform.SetScale(gp_Pnt(), isReflected ? -2. : 2.);
      aTransform.SetTranslationPart(gp_Vec(1., 2., 3.));
      const Geom_OffsetSurface        anOffset(aBases[anIndex], anIndex == 1 ? -3. : .25);
      const occ::handle<Geom_Surface> aCopy =
        occ::down_cast<Geom_Surface>(anOffset.Transformed(aTransform));
      double aU = .3, aV = .7;
      anOffset.TransformParameters(aU, aV, aTransform);
      gp_Pnt2d aMapped(.3, .7);
      anOffset.ParametricTransformation(aTransform).Transforms(aMapped.ChangeCoord());
      EXPECT_NEAR(aU, aMapped.X(), 1.e-12);
      EXPECT_NEAR(aV, aMapped.Y(), 1.e-12);
      const gp_Pnt anExpected = anOffset.Value(.3, .7).Transformed(aTransform);
      EXPECT_NEAR(aCopy->Value(aU, aV).Distance(anExpected), 0., 1.e-12);
    }
  }
}

//==================================================================================================

TEST(Geom_OffsetSurface_Derivatives, BezierBasis_D2D3_MatchFiniteDifferences)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 4, 1, 4);
  for (int aRow = 1; aRow <= 4; ++aRow)
  {
    for (int aColumn = 1; aColumn <= 4; ++aColumn)
    {
      const double aHeight = 0.7 * aRow * aColumn - 0.4 * aRow * aRow + 0.2 * aColumn;
      aPoles.SetValue(aRow, aColumn, gp_Pnt(3. * aRow, 3. * aColumn + 0.5 * aRow, aHeight));
    }
  }
  const occ::handle<Geom_BezierSurface> aBasis = new Geom_BezierSurface(aPoles);
  const Geom_OffsetSurface              anOffset(aBasis, 0.35);
  const GeomAdaptor_Surface             anAdaptor(new Geom_OffsetSurface(aBasis, 0.35));

  // Central difference error is about 1e3 * aStep^2, below aTolerance.
  const double aStep      = 1.e-5;
  const double aTolerance = 1.e-6;
  for (const double aU : {0.15, 0.5, 0.85})
  {
    for (const double aV : {0.2, 0.6, 0.9})
    {
      const Geom_Surface::ResD3 aD3      = anOffset.EvalD3(aU, aV);
      const Geom_Surface::ResD2 aD2      = anOffset.EvalD2(aU, aV);
      const Geom_Surface::ResD2 aD2Adapt = anAdaptor.EvalD2(aU, aV);
      const Geom_Surface::ResD1 aUp      = anOffset.EvalD1(aU + aStep, aV);
      const Geom_Surface::ResD1 aUm      = anOffset.EvalD1(aU - aStep, aV);
      const Geom_Surface::ResD1 aVp      = anOffset.EvalD1(aU, aV + aStep);
      const Geom_Surface::ResD1 aVm      = anOffset.EvalD1(aU, aV - aStep);
      EXPECT_LT((aD2.D2U - (aUp.D1U - aUm.D1U) / (2. * aStep)).Magnitude(), aTolerance);
      EXPECT_LT((aD2.D2V - (aVp.D1V - aVm.D1V) / (2. * aStep)).Magnitude(), aTolerance);
      EXPECT_LT((aD2.D2UV - (aVp.D1U - aVm.D1U) / (2. * aStep)).Magnitude(), aTolerance);
      EXPECT_LT((aD2.D2U - aD3.D2U).Magnitude(), Precision::Confusion());
      EXPECT_LT((aD2.D2UV - aD3.D2UV).Magnitude(), Precision::Confusion());
      EXPECT_LT((aD2.D2U - aD2Adapt.D2U).Magnitude(), Precision::Confusion());
      EXPECT_LT((aD2.D2V - aD2Adapt.D2V).Magnitude(), Precision::Confusion());
      EXPECT_LT((aD2.D2UV - aD2Adapt.D2UV).Magnitude(), Precision::Confusion());

      const Geom_Surface::ResD2 aUp2 = anOffset.EvalD2(aU + aStep, aV);
      const Geom_Surface::ResD2 aUm2 = anOffset.EvalD2(aU - aStep, aV);
      const Geom_Surface::ResD2 aVp2 = anOffset.EvalD2(aU, aV + aStep);
      const Geom_Surface::ResD2 aVm2 = anOffset.EvalD2(aU, aV - aStep);
      EXPECT_LT((aD3.D3U - (aUp2.D2U - aUm2.D2U) / (2. * aStep)).Magnitude(), aTolerance);
      EXPECT_LT((aD3.D3V - (aVp2.D2V - aVm2.D2V) / (2. * aStep)).Magnitude(), aTolerance);
      EXPECT_LT((aD3.D3UUV - (aVp2.D2U - aVm2.D2U) / (2. * aStep)).Magnitude(), aTolerance);
      EXPECT_LT((aD3.D3UVV - (aUp2.D2V - aUm2.D2V) / (2. * aStep)).Magnitude(), aTolerance);

      // General order evaluation agrees with fixed order one.
      EXPECT_LT((aBasis->EvalDN(aU, aV, 2, 0) - aBasis->EvalD2(aU, aV).D2U).Magnitude(),
                Precision::Confusion());
      EXPECT_LT((aBasis->EvalDN(aU, aV, 3, 0) - aBasis->EvalD3(aU, aV).D3U).Magnitude(),
                Precision::Confusion());
      EXPECT_LT((aBasis->EvalDN(aU, aV, 2, 1) - aBasis->EvalD3(aU, aV).D3UUV).Magnitude(),
                Precision::Confusion());
      EXPECT_LT((anOffset.EvalDN(aU, aV, 0, 2) - aD2.D2V).Magnitude(), Precision::Confusion());
      EXPECT_LT((anOffset.EvalDN(aU, aV, 1, 0) - aD2.D1U).Magnitude(), Precision::Confusion());
      EXPECT_LT((anOffset.EvalDN(aU, aV, 2, 1) - aD3.D3UUV).Magnitude(), Precision::Confusion());
      EXPECT_LT((anOffset.EvalDN(aU, aV, 2, 0) - aD2.D2U).Magnitude(), Precision::Confusion());
      EXPECT_LT((anOffset.EvalDN(aU, aV, 1, 1) - aD2.D2UV).Magnitude(), Precision::Confusion());
      EXPECT_LT((anOffset.EvalDN(aU, aV, 1, 2) - aD3.D3UVV).Magnitude(), Precision::Confusion());
    }
  }
}

//==================================================================================================

TEST(Geom_OffsetSurface_Parameters, NestedOffsetOfCylinder_SameNormalSide_MergesDistances)
{
  const occ::handle<Geom_Surface> aCylinder = new Geom_CylindricalSurface(gp_Ax3(), 5.0);
  const occ::handle<Geom_Surface> anInner   = new Geom_OffsetSurface(aCylinder, 1.0);
  const Geom_OffsetSurface        anOuter(anInner, 2.0);

  ASSERT_FALSE(anOuter.BasisSurface().IsNull());
  EXPECT_TRUE(anOuter.BasisSurface()->IsKind(STANDARD_TYPE(Geom_CylindricalSurface)));
  EXPECT_NEAR(anOuter.Offset(), 3.0, Precision::Confusion());
  const gp_Pnt aPoint = anOuter.EvalD0(0.3, 1.2);
  EXPECT_NEAR(std::hypot(aPoint.X(), aPoint.Y()), 8.0, Precision::Confusion());
  EXPECT_NEAR(aPoint.Z(), 1.2, Precision::Confusion());
}

//==================================================================================================

TEST(Geom_OffsetSurface_Parameters, NestedOffsetOfBezier_SameNormalSide_MergesDistances)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) = gp_Pnt(i - 2.0, j - 2.0, i == 2 && j == 2 ? 1.0 : 0.0);
    }
  }
  const occ::handle<Geom_Surface> aBezier = new Geom_BezierSurface(aPoles);
  const occ::handle<Geom_Surface> anInner = new Geom_OffsetSurface(aBezier, 0.1);
  const Geom_OffsetSurface        anOuter(anInner, 0.2);

  ASSERT_FALSE(anOuter.BasisSurface().IsNull());
  EXPECT_TRUE(anOuter.BasisSurface()->IsKind(STANDARD_TYPE(Geom_BezierSurface)));
  EXPECT_NEAR(anOuter.Offset(), 0.3, Precision::Confusion());
  // Outer point lies at outer distance from inner point, along inner surface normal.
  const double aU = 0.4, aV = 0.6;
  const auto [anInnerPoint, anInnerD1U, anInnerD1V] = anInner->EvalD1(aU, aV);
  const gp_Pnt anOuterPoint                         = anOuter.EvalD0(aU, aV);
  EXPECT_NEAR(anOuterPoint.Distance(anInnerPoint), 0.2, 1.0e-9);
  const gp_Vec aStep(anInnerPoint, anOuterPoint);
  EXPECT_NEAR(aStep.Dot(anInnerD1U), 0.0, 1.0e-9);
  EXPECT_NEAR(aStep.Dot(anInnerD1V), 0.0, 1.0e-9);
  EXPECT_GT(aStep.Dot(anInnerD1U.Crossed(anInnerD1V)), 0.0);
}

//==================================================================================================

TEST(Geom_OffsetSurface_Parameters, NestedOffsetOfExtrusion_BehindCurvatureCenter_MergesBySide)
{
  // Curvature radius of parabola arc is 1 at its middle and 2.83 at its ends.
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1)                             = gp_Pnt(-1.0, 0.0, 0.0);
  aPoles(2)                             = gp_Pnt(0.0, 1.0, 0.0);
  aPoles(3)                             = gp_Pnt(1.0, 0.0, 0.0);
  const occ::handle<Geom_Curve>   anArc = new Geom_BezierCurve(aPoles);
  const occ::handle<Geom_Surface> anExtrusion =
    new Geom_SurfaceOfLinearExtrusion(anArc, gp_Dir(0.0, 0.0, 1.0));
  // Sign of distance which moves middle of arc to its concave side.
  const auto [aMiddle, aMiddleD1U, aMiddleD1V] = anExtrusion->EvalD1(0.5, 0.0);
  const double aConcave = aMiddleD1U.Crossed(aMiddleD1V).Y() < 0.0 ? 1.0 : -1.0;

  // Inner offset 1.5: normal is reversed near middle only, distances add.
  // Inner offset 5: normal is reversed on whole arc, distances subtract.
  const std::array<std::pair<double, double>, 2> aCases = {{{1.5, 2.5}, {5.0, 4.0}}};
  for (const auto& [anInnerDistance, aTotalDistance] : aCases)
  {
    SCOPED_TRACE(anInnerDistance);
    const occ::handle<Geom_Surface> anInner =
      new Geom_OffsetSurface(anExtrusion, anInnerDistance * aConcave);
    const Geom_OffsetSurface anOuter(anInner, aConcave);
    const double             aTotal = aTotalDistance * aConcave;

    ASSERT_FALSE(anOuter.BasisSurface().IsNull());
    EXPECT_TRUE(anOuter.BasisSurface()->IsKind(STANDARD_TYPE(Geom_SurfaceOfLinearExtrusion)));
    EXPECT_NEAR(anOuter.Offset(), aTotal, Precision::Confusion());
    for (const double aU : {0.05, 0.5, 0.95})
    {
      const auto [aPoint, aD1U, aD1V] = anExtrusion->EvalD1(aU, 0.3);
      const gp_Pnt anExpected         = aPoint.Translated(aD1U.Crossed(aD1V).Normalized() * aTotal);
      EXPECT_NEAR(anOuter.EvalD0(aU, 0.3).Distance(anExpected), 0.0, 1.0e-9);
    }
  }
}
