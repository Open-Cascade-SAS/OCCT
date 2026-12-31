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

#include <GeomConvert.hxx>
#include <GeomConvert_SurfToAnaSurf.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <gp_Ax3.hxx>
#include <gp_Pln.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace
{
//==================================================================================================

gp_Ax3 anaSurfPosition()
{
  return gp_Ax3(gp_Pnt(1.0, 2.0, 3.0), gp_Dir(1.0, 2.0, 2.0), gp_Dir(2.0, -2.0, 1.0));
}

//==================================================================================================

occ::handle<Geom_BSplineSurface> anaSurfPatch(const occ::handle<Geom_Surface>& theSurface,
                                              const double                     theU1,
                                              const double                     theU2,
                                              const double                     theV1,
                                              const double                     theV2)
{
  return GeomConvert::SurfaceToBSplineSurface(
    new Geom_RectangularTrimmedSurface(theSurface, theU1, theU2, theV1, theV2));
}

//==================================================================================================

// Cylinder cut by inclined planes: every V isoline is an ellipse.
occ::handle<Geom_BSplineSurface> anaSurfShearedCylinder(const double theRadius,
                                                        const double theScaleX,
                                                        const double theShear)
{
  occ::handle<Geom_BSplineSurface> aSurface =
    anaSurfPatch(new Geom_CylindricalSurface(gp_Ax3(), theRadius), 0.0, 4.0, 0.0, 6.0);
  for (int aU = 1; aU <= aSurface->NbUPoles(); ++aU)
  {
    for (int aV = 1; aV <= aSurface->NbVPoles(); ++aV)
    {
      gp_Pnt aPole = aSurface->Pole(aU, aV);
      aPole.SetZ(aPole.Z() + theShear * aPole.X());
      aPole.SetX(theScaleX * aPole.X());
      aSurface->SetPole(aU, aV, aPole);
    }
  }
  return aSurface;
}

//==================================================================================================

// Largest distance from a grid of points of theSource to theSurface, computed analytically.
double anaSurfDeviation(const occ::handle<Geom_BSplineSurface>& theSource,
                        const occ::handle<Geom_Surface>&        theSurface)
{
  double aU1 = 0.0, aU2 = 0.0, aV1 = 0.0, aV2 = 0.0;
  theSource->Bounds(aU1, aU2, aV1, aV2);
  double                    aMaxDistance = 0.0;
  const GeomAdaptor_Surface aSource(theSource);
  for (int aUIndex = 0; aUIndex <= 20; ++aUIndex)
  {
    for (int aVIndex = 0; aVIndex <= 20; ++aVIndex)
    {
      const gp_Pnt aPoint =
        aSource.EvalD0(aU1 + (aU2 - aU1) * aUIndex / 20.0, aV1 + (aV2 - aV1) * aVIndex / 20.0);
      double aDistance = 1.e100;
      if (const auto aPlane = occ::down_cast<Geom_Plane>(theSurface); !aPlane.IsNull())
      {
        aDistance = aPlane->Pln().Distance(aPoint);
      }
      else if (const auto aSphere = occ::down_cast<Geom_SphericalSurface>(theSurface);
               !aSphere.IsNull())
      {
        aDistance = std::abs(aPoint.Distance(aSphere->Location()) - aSphere->Radius());
      }
      else
      {
        const occ::handle<Geom_ElementarySurface> anElementary =
          occ::down_cast<Geom_ElementarySurface>(theSurface);
        const gp_Ax3 aPosition = anElementary->Position();
        const gp_Vec aDelta(aPosition.Location(), aPoint);
        const double aHeight = aDelta.Dot(aPosition.Direction());
        const double aRadial = aDelta.Crossed(aPosition.Direction()).Magnitude();
        if (const auto aCylinder = occ::down_cast<Geom_CylindricalSurface>(theSurface);
            !aCylinder.IsNull())
        {
          aDistance = std::abs(aRadial - aCylinder->Radius());
        }
        else if (const auto aCone = occ::down_cast<Geom_ConicalSurface>(theSurface);
                 !aCone.IsNull())
        {
          aDistance = std::abs((aRadial - aCone->RefRadius()) * std::cos(aCone->SemiAngle())
                               - aHeight * std::sin(aCone->SemiAngle()));
        }
        else if (const auto aTorus = occ::down_cast<Geom_ToroidalSurface>(theSurface);
                 !aTorus.IsNull())
        {
          aDistance =
            std::abs(std::hypot(aRadial - aTorus->MajorRadius(), aHeight) - aTorus->MinorRadius());
        }
      }
      aMaxDistance = std::max(aMaxDistance, aDistance);
    }
  }
  return aMaxDistance;
}

//==================================================================================================

double anaSurfAxisDistance(const gp_Ax1& theAxis, const gp_Pnt& thePoint)
{
  return gp_Vec(theAxis.Location(), thePoint).Crossed(theAxis.Direction()).Magnitude();
}
} // namespace

//==================================================================================================

TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_PlaneBSpline_ReturnsPlane)
{
  const occ::handle<Geom_BSplineSurface> aSource =
    anaSurfPatch(new Geom_Plane(anaSurfPosition()), -2.0, 3.0, -1.0, 4.0);
  GeomConvert_SurfToAnaSurf     aConverter(aSource);
  const occ::handle<Geom_Plane> aPlane =
    occ::down_cast<Geom_Plane>(aConverter.ConvertToAnalytical(1.e-6));
  ASSERT_FALSE(aPlane.IsNull());
  EXPECT_LE(anaSurfDeviation(aSource, aPlane), 1.e-6);
  EXPECT_TRUE(aPlane->Position().Direction().IsParallel(anaSurfPosition().Direction(), 1.e-7));
}

//==================================================================================================

TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_CylinderBSpline_ReturnsCylinder)
{
  const occ::handle<Geom_BSplineSurface> aSource =
    anaSurfPatch(new Geom_CylindricalSurface(anaSurfPosition(), 4.0), 0.3, 4.3, -1.0, 5.0);
  GeomConvert_SurfToAnaSurf                  aConverter(aSource);
  const occ::handle<Geom_CylindricalSurface> aCylinder =
    occ::down_cast<Geom_CylindricalSurface>(aConverter.ConvertToAnalytical(1.e-6));
  ASSERT_FALSE(aCylinder.IsNull());
  EXPECT_NEAR(aCylinder->Radius(), 4.0, 1.e-6);
  EXPECT_TRUE(aCylinder->Axis().Direction().IsParallel(anaSurfPosition().Direction(), 1.e-6));
  EXPECT_LE(anaSurfAxisDistance(aCylinder->Axis(), anaSurfPosition().Location()), 1.e-6);
  EXPECT_LE(anaSurfDeviation(aSource, aCylinder), 1.e-6);
}

//==================================================================================================

TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_ConeBSpline_ReturnsCone)
{
  const occ::handle<Geom_BSplineSurface> aSource =
    anaSurfPatch(new Geom_ConicalSurface(anaSurfPosition(), 0.4, 2.0), 0.0, 4.0, 0.0, 5.0);
  GeomConvert_SurfToAnaSurf              aConverter(aSource);
  const occ::handle<Geom_ConicalSurface> aCone =
    occ::down_cast<Geom_ConicalSurface>(aConverter.ConvertToAnalytical(1.e-6));
  ASSERT_FALSE(aCone.IsNull());
  EXPECT_NEAR(std::abs(aCone->SemiAngle()), 0.4, 1.e-6);
  EXPECT_TRUE(aCone->Axis().Direction().IsParallel(anaSurfPosition().Direction(), 1.e-6));
  EXPECT_LE(anaSurfDeviation(aSource, aCone), 1.e-6);
}

//==================================================================================================

TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_SphereBSpline_ReturnsSphere)
{
  const occ::handle<Geom_BSplineSurface> aSource =
    anaSurfPatch(new Geom_SphericalSurface(anaSurfPosition(), 3.0), 0.2, 3.0, -0.7, 0.9);
  GeomConvert_SurfToAnaSurf                aConverter(aSource);
  const occ::handle<Geom_SphericalSurface> aSphere =
    occ::down_cast<Geom_SphericalSurface>(aConverter.ConvertToAnalytical(1.e-6));
  ASSERT_FALSE(aSphere.IsNull());
  EXPECT_NEAR(aSphere->Radius(), 3.0, 1.e-6);
  EXPECT_LE(aSphere->Location().Distance(anaSurfPosition().Location()), 1.e-6);
  EXPECT_LE(anaSurfDeviation(aSource, aSphere), 1.e-6);
}

//==================================================================================================

TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_TorusBSpline_ReturnsTorus)
{
  const occ::handle<Geom_BSplineSurface> aSource =
    anaSurfPatch(new Geom_ToroidalSurface(anaSurfPosition(), 6.0, 1.5), 0.1, 3.5, 0.4, 3.9);
  GeomConvert_SurfToAnaSurf               aConverter(aSource);
  const occ::handle<Geom_ToroidalSurface> aTorus =
    occ::down_cast<Geom_ToroidalSurface>(aConverter.ConvertToAnalytical(1.e-6));
  ASSERT_FALSE(aTorus.IsNull());
  EXPECT_NEAR(aTorus->MajorRadius(), 6.0, 1.e-6);
  EXPECT_NEAR(aTorus->MinorRadius(), 1.5, 1.e-6);
  EXPECT_LE(aTorus->Location().Distance(anaSurfPosition().Location()), 1.e-6);
  EXPECT_LE(anaSurfDeviation(aSource, aTorus), 1.e-6);
}

//==================================================================================================

TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_ShearedCylinder_ReturnsCylinder)
{
  const occ::handle<Geom_BSplineSurface>     aSource = anaSurfShearedCylinder(5.0, 1.0, 0.5);
  GeomConvert_SurfToAnaSurf                  aConverter(aSource);
  const occ::handle<Geom_CylindricalSurface> aCylinder =
    occ::down_cast<Geom_CylindricalSurface>(aConverter.ConvertToAnalytical(1.e-3));
  ASSERT_FALSE(aCylinder.IsNull());
  EXPECT_NEAR(aCylinder->Radius(), 5.0, 1.e-3);
  EXPECT_TRUE(aCylinder->Axis().Direction().IsParallel(gp::DZ(), 1.e-3));
  EXPECT_LE(anaSurfAxisDistance(aCylinder->Axis(), gp::Origin()), 1.e-3);
  EXPECT_LE(anaSurfDeviation(aSource, aCylinder), 1.e-3);
}

//==================================================================================================

// A slightly non-circular section, so first cylinder estimate has to be refined.
TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_ImperfectShearedCylinder_IsFitted)
{
  for (const double aScale : {1.00002, 1.0002})
  {
    SCOPED_TRACE(aScale);
    const occ::handle<Geom_BSplineSurface>     aSource = anaSurfShearedCylinder(5.0, aScale, 0.5);
    GeomConvert_SurfToAnaSurf                  aConverter(aSource);
    const occ::handle<Geom_CylindricalSurface> aCylinder =
      occ::down_cast<Geom_CylindricalSurface>(aConverter.ConvertToAnalytical(2.e-3));
    ASSERT_FALSE(aCylinder.IsNull());
    // Best cylinder for this cross section has a radius between two semi axes.
    EXPECT_GE(aCylinder->Radius(), 5.0 - 1.e-4);
    EXPECT_LE(aCylinder->Radius(), 5.0 * aScale + 1.e-4);
    EXPECT_TRUE(aCylinder->Axis().Direction().IsParallel(gp::DZ(), 1.e-3));
    EXPECT_LE(anaSurfAxisDistance(aCylinder->Axis(), gp::Origin()), 2.e-3);
    EXPECT_LE(anaSurfDeviation(aSource, aCylinder), 2.e-3);
  }
}

//==================================================================================================

TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_NearMissShearedCylinder_IsRejected)
{
  // Semi axes 5.01 and 5 cannot be a cylinder within 1.e-4.
  GeomConvert_SurfToAnaSurf aConverter(anaSurfShearedCylinder(5.0, 1.002, 0.5));
  EXPECT_TRUE(aConverter.ConvertToAnalytical(1.e-4).IsNull());
}

//==================================================================================================

TEST(GeomConvert_SurfToAnaSurfTest, ConvertToAnalytical_Ellipsoid_IsRejected)
{
  occ::handle<Geom_BSplineSurface> aSource =
    anaSurfPatch(new Geom_SphericalSurface(gp_Ax3(), 3.0), 0.2, 3.0, -0.7, 0.9);
  for (int aU = 1; aU <= aSource->NbUPoles(); ++aU)
  {
    for (int aV = 1; aV <= aSource->NbVPoles(); ++aV)
    {
      gp_Pnt aPole = aSource->Pole(aU, aV);
      aPole.SetX(1.01 * aPole.X());
      aSource->SetPole(aU, aV, aPole);
    }
  }
  GeomConvert_SurfToAnaSurf aConverter(aSource);
  EXPECT_TRUE(aConverter.ConvertToAnalytical(1.e-4).IsNull());
}
