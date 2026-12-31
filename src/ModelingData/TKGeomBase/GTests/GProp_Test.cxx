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

#include <ElCLib.hxx>
#include <ElSLib.hxx>
#include <GProp_CelGProps.hxx>
#include <GProp_SelGProps.hxx>
#include <GProp_VelGProps.hxx>
#include <gp_Ax3.hxx>
#include <gp_Circ.hxx>
#include <gp_Cone.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Lin.hxx>
#include <gp_Mat.hxx>
#include <gp_Sphere.hxx>
#include <gp_Torus.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace
{
//! A point of body for parameters in unit cube.
using Map = std::function<gp_XYZ(double, double, double)>;

//! Mass, centre and central matrix of inertia by numeric integration.
struct Reference
{
  double Mass = 0.0;
  gp_XYZ Centre;
  gp_Mat Inertia;
};

//! Composite 5 point Gauss rule; measure is from central differences of map.
Reference integrate(const Map& theMap, const int theDimension)
{
  const double  aNodes[5]        = {-0.9061798459386640,
                                    -0.5384693101056831,
                                    0.0,
                                    0.5384693101056831,
                                    0.9061798459386640};
  const double  aWeights[5]      = {0.2369268850561891,
                                    0.4786286704993665,
                                    0.5688888888888889,
                                    0.4786286704993665,
                                    0.2369268850561891};
  constexpr int THE_NB_INTERVALS = 4;
  constexpr int THE_NB_POINTS    = 5 * THE_NB_INTERVALS;
  const auto    aParameter       = [&](const int theIndex) {
    return (theIndex / 5 + 0.5 + 0.5 * aNodes[theIndex % 5]) / THE_NB_INTERVALS;
  };
  const auto aWeight = [&](const int theIndex) {
    return 0.5 * aWeights[theIndex % 5] / THE_NB_INTERVALS;
  };

  double aMass = 0.0;
  gp_XYZ aFirst;
  double aSecond[3][3] = {};
  for (int i = 0; i < THE_NB_POINTS; ++i)
  {
    for (int j = 0; j < (theDimension > 1 ? THE_NB_POINTS : 1); ++j)
    {
      for (int k = 0; k < (theDimension > 2 ? THE_NB_POINTS : 1); ++k)
      {
        const double          aT[3] = {aParameter(i), aParameter(j), aParameter(k)};
        std::array<gp_XYZ, 3> aDerivatives;
        for (int d = 0; d < theDimension; ++d)
        {
          constexpr double THE_STEP   = 1.0e-5;
          double           aLower[3]  = {aT[0], aT[1], aT[2]};
          double           anUpper[3] = {aT[0], aT[1], aT[2]};
          aLower[d] -= THE_STEP;
          anUpper[d] += THE_STEP;
          aDerivatives[d] =
            (theMap(anUpper[0], anUpper[1], anUpper[2]) - theMap(aLower[0], aLower[1], aLower[2]))
            / (2.0 * THE_STEP);
        }
        double aMeasure = aWeight(i);
        if (theDimension == 1)
        {
          aMeasure *= aDerivatives[0].Modulus();
        }
        else if (theDimension == 2)
        {
          aMeasure *= aWeight(j) * aDerivatives[0].Crossed(aDerivatives[1]).Modulus();
        }
        else
        {
          aMeasure *= aWeight(j) * aWeight(k)
                      * std::abs(aDerivatives[0].DotCross(aDerivatives[1], aDerivatives[2]));
        }
        const gp_XYZ aPoint = theMap(aT[0], aT[1], aT[2]);
        aMass += aMeasure;
        aFirst += aPoint * aMeasure;
        for (int r = 0; r < 3; ++r)
        {
          for (int c = 0; c < 3; ++c)
          {
            aSecond[r][c] += aPoint.Coord(r + 1) * aPoint.Coord(c + 1) * aMeasure;
          }
        }
      }
    }
  }

  Reference aReference;
  aReference.Mass   = aMass;
  aReference.Centre = aFirst / aMass;
  double aTrace     = 0.0;
  for (int r = 0; r < 3; ++r)
  {
    for (int c = 0; c < 3; ++c)
    {
      aSecond[r][c] -= aMass * aReference.Centre.Coord(r + 1) * aReference.Centre.Coord(c + 1);
    }
    aTrace += aSecond[r][r];
  }
  for (int r = 0; r < 3; ++r)
  {
    for (int c = 0; c < 3; ++c)
    {
      aReference.Inertia.SetValue(r + 1, c + 1, (r == c ? aTrace : 0.0) - aSecond[r][c]);
    }
  }
  return aReference;
}

void expectEqual(const GProp_GProps& theProps, const Reference& theReference)
{
  constexpr double THE_RELATIVE_TOLERANCE = 1.0e-7;
  EXPECT_NEAR(theProps.Mass(), theReference.Mass, THE_RELATIVE_TOLERANCE * theReference.Mass);
  EXPECT_LT((theProps.CentreOfMass().XYZ() - theReference.Centre).Modulus(), 1.0e-6);
  double aScale = 0.0;
  for (int r = 1; r <= 3; ++r)
  {
    aScale = std::max(aScale, theReference.Inertia.Value(r, r));
  }
  const gp_Mat anInertia = theProps.MatrixOfInertia();
  for (int r = 1; r <= 3; ++r)
  {
    for (int c = 1; c <= 3; ++c)
    {
      EXPECT_NEAR(anInertia.Value(r, c),
                  theReference.Inertia.Value(r, c),
                  THE_RELATIVE_TOLERANCE * aScale)
        << "element " << r << " " << c;
    }
  }
}

double lerp(const double theFirst, const double theLast, const double theT)
{
  return theFirst + (theLast - theFirst) * theT;
}

//! A frame which is not aligned with global axes.
gp_Ax3 tiltedFrame()
{
  return gp_Ax3(gp_Pnt(1.0, -2.0, 3.0), gp_Dir(1.0, 2.0, 2.0), gp_Dir(2.0, 1.0, -2.0));
}

constexpr double THE_ANGLE1 = 0.3, THE_ANGLE2 = 2.3;
constexpr double THE_V1 = 0.5, THE_V2 = 3.0;
constexpr double THE_LAT1 = -0.4, THE_LAT2 = 1.1;

const gp_Pnt THE_REFERENCE(4.0, 5.0, -6.0);
} // namespace

//==================================================================================================

TEST(GPropTest, CircularArc)
{
  const gp_Circ   aCircle(tiltedFrame().Ax2(), 2.0);
  const Reference aReference = integrate(
    [&](double theT, double, double) {
      return ElCLib::Value(lerp(THE_ANGLE1, THE_ANGLE2, theT), aCircle).XYZ();
    },
    1);
  expectEqual(GProp_CelGProps(aCircle, THE_ANGLE1, THE_ANGLE2, THE_REFERENCE), aReference);
  expectEqual(GProp_CelGProps(aCircle, THE_ANGLE1, THE_ANGLE2, gp::Origin()), aReference);
}

//==================================================================================================

TEST(GPropTest, LineSegment)
{
  const gp_Lin    aLine(gp_Pnt(1.0, -2.0, 3.0), gp_Dir(1.0, 2.0, 2.0));
  const Reference aReference = integrate(
    [&](double theT, double, double) { return ElCLib::Value(lerp(-1.0, 4.0, theT), aLine).XYZ(); },
    1);
  expectEqual(GProp_CelGProps(aLine, -1.0, 4.0, THE_REFERENCE), aReference);
  expectEqual(GProp_CelGProps(aLine, -1.0, 4.0, gp::Origin()), aReference);
}

//==================================================================================================

TEST(GPropTest, CylinderSurfaceAndSolid)
{
  const gp_Cylinder aCylinder(tiltedFrame(), 2.0);
  const Map         aMap = [&](double theA, double theV, double theRho) {
    const gp_XYZ anAxisPoint =
      aCylinder.Location().XYZ()
      + aCylinder.Position().Direction().XYZ() * lerp(THE_V1, THE_V2, theV);
    const gp_XYZ aPoint =
      ElSLib::Value(lerp(THE_ANGLE1, THE_ANGLE2, theA), lerp(THE_V1, THE_V2, theV), aCylinder)
        .XYZ();
    return anAxisPoint + (aPoint - anAxisPoint) * theRho;
  };
  expectEqual(GProp_SelGProps(aCylinder, THE_ANGLE1, THE_ANGLE2, THE_V1, THE_V2, THE_REFERENCE),
              integrate([&](double a, double v, double) { return aMap(a, v, 1.0); }, 2));
  expectEqual(GProp_VelGProps(aCylinder, THE_ANGLE1, THE_ANGLE2, THE_V1, THE_V2, THE_REFERENCE),
              integrate(aMap, 3));
}

//==================================================================================================

TEST(GPropTest, ConeSurfaceAndSolid)
{
  const gp_Cone aCone(tiltedFrame(), 0.5, 2.0);
  const Map     aMap = [&](double theA, double theV, double theRho) {
    const double aV = lerp(THE_V1, THE_V2, theV);
    const gp_XYZ anAxisPoint =
      aCone.Location().XYZ() + aCone.Position().Direction().XYZ() * (aV * std::cos(0.5));
    const gp_XYZ aPoint = ElSLib::Value(lerp(THE_ANGLE1, THE_ANGLE2, theA), aV, aCone).XYZ();
    return anAxisPoint + (aPoint - anAxisPoint) * theRho;
  };
  expectEqual(GProp_SelGProps(aCone, THE_ANGLE1, THE_ANGLE2, THE_V1, THE_V2, THE_REFERENCE),
              integrate([&](double a, double v, double) { return aMap(a, v, 1.0); }, 2));
  expectEqual(GProp_VelGProps(aCone, THE_ANGLE1, THE_ANGLE2, THE_V1, THE_V2, THE_REFERENCE),
              integrate(aMap, 3));
}

//==================================================================================================

TEST(GPropTest, ConeSurfaceAcrossTheApex)
{
  const gp_Cone aCone(tiltedFrame(), 0.5, 2.0);
  const double  anApex = -2.0 / std::sin(0.5);
  // Two ranges, one on each side of apex.
  GProp_GProps aSum(THE_REFERENCE);
  aSum.Add(GProp_SelGProps(aCone, THE_ANGLE1, THE_ANGLE2, anApex - 1.0, anApex, THE_REFERENCE));
  aSum.Add(GProp_SelGProps(aCone, THE_ANGLE1, THE_ANGLE2, anApex, 1.0, THE_REFERENCE));
  const GProp_SelGProps aWhole(aCone, THE_ANGLE1, THE_ANGLE2, anApex - 1.0, 1.0, THE_REFERENCE);
  EXPECT_NEAR(aWhole.Mass(), aSum.Mass(), 1.0e-10 * aSum.Mass());
  EXPECT_LT(aWhole.CentreOfMass().Distance(aSum.CentreOfMass()), 1.0e-9);
}

//==================================================================================================

TEST(GPropTest, SphereSurfaceAndSolid)
{
  const gp_Sphere aSphere(tiltedFrame(), 2.0);
  const Map       aMap = [&](double theA, double theB, double theRho) {
    const gp_XYZ aCentre = aSphere.Location().XYZ();
    const gp_XYZ aPoint =
      ElSLib::Value(lerp(THE_ANGLE1, THE_ANGLE2, theA), lerp(THE_LAT1, THE_LAT2, theB), aSphere)
        .XYZ();
    return aCentre + (aPoint - aCentre) * theRho;
  };
  expectEqual(GProp_SelGProps(aSphere, THE_ANGLE1, THE_ANGLE2, THE_LAT1, THE_LAT2, THE_REFERENCE),
              integrate([&](double a, double b, double) { return aMap(a, b, 1.0); }, 2));
  expectEqual(GProp_VelGProps(aSphere, THE_ANGLE1, THE_ANGLE2, THE_LAT1, THE_LAT2, THE_REFERENCE),
              integrate(aMap, 3));
}

//==================================================================================================

TEST(GPropTest, TorusSurfaceAndSolid)
{
  const gp_Torus aTorus(tiltedFrame(), 3.0, 1.0);
  const Map      aMap = [&](double theA, double theB, double theRho) {
    const double anAngle = lerp(THE_ANGLE1, THE_ANGLE2, theA);
    const gp_XYZ aCentre = aTorus.Location().XYZ()
                           + (aTorus.Position().XDirection().XYZ() * std::cos(anAngle)
                              + aTorus.Position().YDirection().XYZ() * std::sin(anAngle))
                               * 3.0;
    const gp_XYZ aPoint = ElSLib::Value(anAngle, lerp(THE_LAT1, THE_LAT2, theB), aTorus).XYZ();
    return aCentre + (aPoint - aCentre) * theRho;
  };
  expectEqual(GProp_SelGProps(aTorus, THE_ANGLE1, THE_ANGLE2, THE_LAT1, THE_LAT2, THE_REFERENCE),
              integrate([&](double a, double b, double) { return aMap(a, b, 1.0); }, 2));
  expectEqual(GProp_VelGProps(aTorus, THE_ANGLE1, THE_ANGLE2, THE_LAT1, THE_LAT2, THE_REFERENCE),
              integrate(aMap, 3));
}
