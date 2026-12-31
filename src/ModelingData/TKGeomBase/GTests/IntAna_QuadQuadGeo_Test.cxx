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

#include <gp_Ax3.hxx>
#include <gp_Circ.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Lin.hxx>
#include <gp_Sphere.hxx>
#include <IntAna_QuadQuadGeo.hxx>
#include <Precision.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
const gp_Ax3 THE_CYLINDER_AXES(gp_Pnt(2536.817, -462.5, 0.0),
                               gp_Dir(-0.734099439586408, 0.679041981617427, 0.0));

// Sphere with center on cylinder axis, moved across axis by theShift.
gp_Sphere sphereOnAxis(const double theAlong, const double theShift, const double theRadius)
{
  const gp_XYZ aCenter = THE_CYLINDER_AXES.Location().XYZ()
                         + THE_CYLINDER_AXES.Direction().XYZ() * theAlong
                         + gp_XYZ(0.0, 0.0, theShift);
  return gp_Sphere(gp_Ax3(gp_Pnt(aCenter), gp_Dir(gp_Dir::D::Z)), theRadius);
}
} // namespace

//==================================================================================================

TEST(IntAna_QuadQuadGeoTest, CylinderSphere_EqualRadiiWithRounding_OneTangentCircle)
{
  for (const double aRadius : {std::nextafter(20.0, 0.0), 20.0, std::nextafter(20.0, 21.0)})
  {
    const gp_Cylinder  aCylinder(THE_CYLINDER_AXES, aRadius);
    const gp_Sphere    aSphere = sphereOnAxis(0.0, 3.5e-13, 20.0);
    IntAna_QuadQuadGeo anInter(aCylinder, aSphere, Precision::Confusion());
    ASSERT_TRUE(anInter.IsDone());
    ASSERT_EQ(anInter.TypeInter(), IntAna_Circle);
    ASSERT_EQ(anInter.NbSolutions(), 1);
    EXPECT_NEAR(anInter.Circle(1).Radius(), 20.0, 1.0e-12);
    EXPECT_NEAR(anInter.Circle(1).Location().Distance(aSphere.Location()), 0.0, 1.0e-12);
  }
}

//==================================================================================================

TEST(IntAna_QuadQuadGeoTest, CylinderSphere_CenterOnAxisWithRounding_TwoCircles)
{
  const gp_Cylinder  aCylinder(THE_CYLINDER_AXES, 12.0);
  const gp_Sphere    aSphere = sphereOnAxis(7.3, 0.0, 20.0);
  IntAna_QuadQuadGeo anInter(aCylinder, aSphere, Precision::Confusion());
  ASSERT_TRUE(anInter.IsDone());
  ASSERT_EQ(anInter.TypeInter(), IntAna_Circle);
  ASSERT_EQ(anInter.NbSolutions(), 2);
  for (int i = 1; i <= 2; ++i)
  {
    EXPECT_NEAR(anInter.Circle(i).Radius(), 12.0, 1.0e-12);
    EXPECT_NEAR(anInter.Circle(i).Location().Distance(aSphere.Location()), 16.0, 1.0e-11);
  }
}

//==================================================================================================

TEST(IntAna_QuadQuadGeoTest, CylinderSphere_CenterOutOfAxis_NoGeometricSolution)
{
  const gp_Cylinder  aCylinder(THE_CYLINDER_AXES, 12.0);
  IntAna_QuadQuadGeo anInter(aCylinder, sphereOnAxis(0.0, 1.0e-9, 20.0), Precision::Confusion());
  ASSERT_TRUE(anInter.IsDone());
  EXPECT_EQ(anInter.TypeInter(), IntAna_NoGeometricSolution);
}

//==================================================================================================

TEST(IntAna_QuadQuadGeoTest, CylinderSphere_SmallerSphereOnAxis_Empty)
{
  const gp_Cylinder  aCylinder(THE_CYLINDER_AXES, 20.0);
  IntAna_QuadQuadGeo anInter(aCylinder,
                             sphereOnAxis(0.0, 0.0, 20.0 - 1.0e-6),
                             Precision::Confusion());
  ASSERT_TRUE(anInter.IsDone());
  EXPECT_EQ(anInter.TypeInter(), IntAna_Empty);
}
