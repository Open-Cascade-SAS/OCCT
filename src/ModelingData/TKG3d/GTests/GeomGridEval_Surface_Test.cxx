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

#include <GeomEval_RepSurfaceDesc.hxx>
#include <GeomAdaptor_TransformedSurface.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Line.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_SurfaceOfRevolution.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <GeomGridEval_BezierSurface.hxx>
#include <GeomGridEval_BSplineSurface.hxx>
#include <GeomGridEval_Cone.hxx>
#include <GeomGridEval_Cylinder.hxx>
#include <GeomGridEval_OtherSurface.hxx>
#include <GeomGridEval_Plane.hxx>
#include <GeomGridEval_Sphere.hxx>
#include <GeomGridEval_Surface.hxx>
#include <GeomGridEval_Torus.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax3.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Sphere.hxx>
#include <gp_Trsf.hxx>
#include <NCollection_Array2.hxx>
#include <Precision.hxx>
#include <Standard_Integer.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
const double THE_TOLERANCE = 1e-10;

//! Helper function to create uniform parameters
NCollection_Array1<double> CreateUniformParams(double theFirst, double theLast, int theNbPoints)
{
  NCollection_Array1<double> aParams(1, theNbPoints);
  const double               aStep = (theLast - theFirst) / (theNbPoints - 1);
  for (int i = 1; i <= theNbPoints; ++i)
  {
    aParams.SetValue(i, theFirst + (i - 1) * aStep);
  }
  return aParams;
}

//! Helper function to create a simple B-spline surface (bilinear patch)
occ::handle<Geom_BSplineSurface> CreateSimpleBSplineSurface()
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  aPoles.SetValue(1, 1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, 1, gp_Pnt(1, 0, 0));
  aPoles.SetValue(1, 2, gp_Pnt(0, 1, 0));
  aPoles.SetValue(2, 2, gp_Pnt(1, 1, 1)); // Non-planar corner

  NCollection_Array1<double> aUKnots(1, 2);
  NCollection_Array1<double> aVKnots(1, 2);
  NCollection_Array1<int>    aUMults(1, 2);
  NCollection_Array1<int>    aVMults(1, 2);

  aUKnots.SetValue(1, 0.0);
  aUKnots.SetValue(2, 1.0);
  aVKnots.SetValue(1, 0.0);
  aVKnots.SetValue(2, 1.0);
  aUMults.SetValue(1, 2);
  aUMults.SetValue(2, 2);
  aVMults.SetValue(1, 2);
  aVMults.SetValue(2, 2);

  return new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1);
}
} // namespace

//=================================================================================================
// Tests for GeomGridEval_Plane
//=================================================================================================

TEST(GeomGridEval_PlaneTest, BasicEvaluation)
{
  // XY plane at origin
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));

  GeomGridEval_Plane anEval(aPlane);
  EXPECT_FALSE(anEval.Geometry().IsNull());

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 5.0, 6);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 3.0, 4);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);
  EXPECT_EQ(aGrid.RowLength(), 4);
  EXPECT_EQ(aGrid.ColLength(), 6);

  // Verify that all points are in Z=0 plane
  for (int iU = 1; iU <= 6; ++iU)
  {
    for (int iV = 1; iV <= 4; ++iV)
    {
      const gp_Pnt& aPnt = aGrid.Value(iU, iV);
      EXPECT_NEAR(aPnt.Z(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aPnt.X(), aUParams.Value(iU), THE_TOLERANCE);
      EXPECT_NEAR(aPnt.Y(), aVParams.Value(iV), THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_PlaneTest, NonOriginPlane)
{
  // Plane at (1, 2, 3) with normal (0, 0, 1)
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(1, 2, 3), gp_Dir(0, 0, 1));

  GeomGridEval_Plane anEval(aPlane);

  NCollection_Array1<double> aUParams = CreateUniformParams(-1.0, 1.0, 3);
  NCollection_Array1<double> aVParams = CreateUniformParams(-1.0, 1.0, 3);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // All points should be at Z=3
  for (int iU = 1; iU <= 3; ++iU)
  {
    for (int iV = 1; iV <= 3; ++iV)
    {
      EXPECT_NEAR(aGrid.Value(iU, iV).Z(), 3.0, THE_TOLERANCE);
    }
  }

  // Center point (u=0, v=0) should be at (1, 2, 3)
  EXPECT_NEAR(aGrid.Value(2, 2).X(), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aGrid.Value(2, 2).Y(), 2.0, THE_TOLERANCE);
}

//=================================================================================================
// Tests for GeomGridEval_Sphere
//=================================================================================================

TEST(GeomGridEval_SphereTest, BasicEvaluation)
{
  // Unit sphere at origin
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 1.0);

  GeomGridEval_Sphere anEval(aSphere);
  EXPECT_FALSE(anEval.Geometry().IsNull());

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);       // Longitude
  NCollection_Array1<double> aVParams = CreateUniformParams(-M_PI / 2, M_PI / 2, 5); // Latitude

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // All points should be at distance 1 from origin
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 5; ++iV)
    {
      double aDist = aGrid.Value(iU, iV).Distance(gp_Pnt(0, 0, 0));
      EXPECT_NEAR(aDist, 1.0, THE_TOLERANCE);
    }
  }

  // North pole (v = PI/2) should be at (0, 0, 1)
  for (int iU = 1; iU <= 9; ++iU)
  {
    EXPECT_NEAR(aGrid.Value(iU, 5).X(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aGrid.Value(iU, 5).Y(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aGrid.Value(iU, 5).Z(), 1.0, THE_TOLERANCE);
  }

  // South pole (v = -PI/2) should be at (0, 0, -1)
  for (int iU = 1; iU <= 9; ++iU)
  {
    EXPECT_NEAR(aGrid.Value(iU, 1).X(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aGrid.Value(iU, 1).Y(), 0.0, THE_TOLERANCE);
    EXPECT_NEAR(aGrid.Value(iU, 1).Z(), -1.0, THE_TOLERANCE);
  }
}

TEST(GeomGridEval_SphereTest, NonUnitSphere)
{
  // Sphere with radius 3 at center (1, 2, 3)
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(1, 2, 3), gp_Dir(0, 0, 1)), 3.0);

  GeomGridEval_Sphere anEval(aSphere);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 17);
  NCollection_Array1<double> aVParams = CreateUniformParams(-M_PI / 2, M_PI / 2, 9);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // All points should be at distance 3 from center
  const gp_Pnt aCenter(1, 2, 3);
  for (int iU = 1; iU <= 17; ++iU)
  {
    for (int iV = 1; iV <= 9; ++iV)
    {
      double aDist = aGrid.Value(iU, iV).Distance(aCenter);
      EXPECT_NEAR(aDist, 3.0, THE_TOLERANCE);
    }
  }
}

//=================================================================================================
// Tests for GeomGridEval_OtherSurface (fallback)
//=================================================================================================

TEST(GeomGridEval_OtherSurfaceTest, CylinderFallback)
{
  // Cylinder is not directly supported, should use fallback
  occ::handle<Geom_CylindricalSurface> aCyl =
    new Geom_CylindricalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 2.0);
  GeomAdaptor_Surface anAdaptor(aCyl);

  GeomGridEval_OtherSurface anEval(&anAdaptor);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 6; ++iV)
    {
      gp_Pnt aExpected = aCyl->Value(aUParams.Value(iU), aVParams.Value(iV));
      EXPECT_NEAR(aGrid.Value(iU, iV).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

//=================================================================================================
// Tests for GeomGridEval_Surface (unified dispatcher)
//=================================================================================================

TEST(GeomGridEval_SurfaceTest, PlaneDispatch)
{
  occ::handle<Geom_Plane> aGeomPlane = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  GeomAdaptor_Surface     anAdaptor(aGeomPlane);

  GeomGridEval_Surface anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Plane);

  NCollection_Array1<double> aUParams = CreateUniformParams(-5.0, 5.0, 11);
  NCollection_Array1<double> aVParams = CreateUniformParams(-3.0, 3.0, 7);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 11; ++iU)
  {
    for (int iV = 1; iV <= 7; ++iV)
    {
      gp_Pnt aExpected = aGeomPlane->Value(aUParams.Value(iU), aVParams.Value(iV));
      EXPECT_NEAR(aGrid.Value(iU, iV).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, SphereDispatch)
{
  occ::handle<Geom_SphericalSurface> aGeomSphere =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 2.0);
  GeomAdaptor_Surface anAdaptor(aGeomSphere);

  GeomGridEval_Surface anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Sphere);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 13);
  NCollection_Array1<double> aVParams = CreateUniformParams(-M_PI / 2, M_PI / 2, 7);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 13; ++iU)
  {
    for (int iV = 1; iV <= 7; ++iV)
    {
      gp_Pnt aExpected = aGeomSphere->Value(aUParams.Value(iU), aVParams.Value(iV));
      EXPECT_NEAR(aGrid.Value(iU, iV).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, BSplineDispatch)
{
  occ::handle<Geom_BSplineSurface> aSurf = CreateSimpleBSplineSurface();
  GeomAdaptor_Surface              anAdaptor(aSurf);

  GeomGridEval_Surface anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_BSplineSurface);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 1.0, 11);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 1.0, 11);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 11; ++iU)
  {
    for (int iV = 1; iV <= 11; ++iV)
    {
      gp_Pnt aExpected = aSurf->Value(aUParams.Value(iU), aVParams.Value(iV));
      EXPECT_NEAR(aGrid.Value(iU, iV).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, BezierSurfaceDispatch)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  aPoles.SetValue(1, 1, gp_Pnt(0, 0, 0));
  aPoles.SetValue(2, 1, gp_Pnt(1, 0, 0));
  aPoles.SetValue(1, 2, gp_Pnt(0, 1, 0));
  aPoles.SetValue(2, 2, gp_Pnt(1, 1, 0));
  occ::handle<Geom_BezierSurface> aBezier = new Geom_BezierSurface(aPoles);
  GeomAdaptor_Surface             anAdaptor(aBezier);

  GeomGridEval_Surface anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_BezierSurface);

  NCollection_Array1<double> aParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aParams, aParams);

  for (int i = 1; i <= 5; ++i)
  {
    for (int j = 1; j <= 5; ++j)
    {
      gp_Pnt aExpected = aBezier->Value(aParams.Value(i), aParams.Value(j));
      EXPECT_NEAR(aGrid.Value(i, j).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, CylinderDispatch)
{
  occ::handle<Geom_CylindricalSurface> aCyl =
    new Geom_CylindricalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 2.0);
  GeomAdaptor_Surface anAdaptor(aCyl);

  GeomGridEval_Surface anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Cylinder);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 6; ++iV)
    {
      gp_Pnt aExpected = aCyl->Value(aUParams.Value(iU), aVParams.Value(iV));
      EXPECT_NEAR(aGrid.Value(iU, iV).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, TorusDispatch)
{
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 4.0, 1.0);
  GeomAdaptor_Surface anAdaptor(aTorus);

  GeomGridEval_Surface anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Torus);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 2 * M_PI, 9);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 9; ++iV)
    {
      gp_Pnt aExpected = aTorus->Value(aUParams.Value(iU), aVParams.Value(iV));
      EXPECT_NEAR(aGrid.Value(iU, iV).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, ConeDispatch)
{
  occ::handle<Geom_ConicalSurface> aCone =
    new Geom_ConicalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), M_PI / 4, 1.0);
  GeomAdaptor_Surface anAdaptor(aCone);

  GeomGridEval_Surface anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Cone);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 6; ++iV)
    {
      gp_Pnt aExpected = aCone->Value(aUParams.Value(iU), aVParams.Value(iV));
      EXPECT_NEAR(aGrid.Value(iU, iV).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, SurfaceOfRevolutionFallbackDispatch)
{
  // Surface of Revolution is not optimized, should use fallback
  occ::handle<Geom_Line> aLine =
    new Geom_Line(gp_Pnt(1, 0, 0), gp_Dir(0, 0, 1)); // Line at x=1 parallel to Z
  occ::handle<Geom_SurfaceOfRevolution> aRevSurf =
    new Geom_SurfaceOfRevolution(aLine, gp::OZ()); // Revolving around Z -> Cylinder-like

  GeomAdaptor_Surface anAdaptor(aRevSurf);

  GeomGridEval_Surface anEval(anAdaptor);
  EXPECT_EQ(anEval.GetType(), GeomAbs_SurfaceOfRevolution);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 6; ++iV)
    {
      gp_Pnt aExpected = aRevSurf->Value(aUParams.Value(iU), aVParams.Value(iV));
      EXPECT_NEAR(aGrid.Value(iU, iV).Distance(aExpected), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, DirectHandleInit)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));

  // Initialize directly from occ::handle<Geom_Surface>
  GeomGridEval_Surface anEval(aPlane);
  EXPECT_EQ(anEval.GetType(), GeomAbs_Plane);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 1.0, 5);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aUParams, aVParams);
  EXPECT_FALSE(aGrid.IsEmpty());

  // Verify value
  EXPECT_NEAR(aGrid.Value(1, 1).Z(), 0.0, THE_TOLERANCE);
}

TEST(GeomGridEval_SurfaceTest, EmptyParams)
{
  occ::handle<Geom_Plane> aGeomPlane = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  GeomAdaptor_Surface     anAdaptor(aGeomPlane);

  GeomGridEval_Surface anEval(anAdaptor);

  // EvaluateGrid with empty params should return empty
  NCollection_Array1<double> aEmptyParams;
  NCollection_Array2<gp_Pnt> aGrid = anEval.EvaluateGrid(aEmptyParams, aEmptyParams);
  EXPECT_TRUE(aGrid.IsEmpty());
}

//=================================================================================================
// Tests for Surface Derivative Evaluation (D1, D2)
//=================================================================================================

TEST(GeomGridEval_PlaneTest, DerivativeD1)
{
  // XY plane at origin
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  GeomGridEval_Plane      anEval(aPlane);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 5.0, 6);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 3.0, 4);

  NCollection_Array2<GeomGridEval::SurfD1> aGrid = anEval.EvaluateGridD1(aUParams, aVParams);

  // For a plane, D1U and D1V are constant (the X and Y directions of the plane)
  gp_Pnt aPnt;
  gp_Vec aD1URef, aD1VRef;
  aPlane->D1(0.0, 0.0, aPnt, aD1URef, aD1VRef);

  for (int iU = 1; iU <= 6; ++iU)
  {
    for (int iV = 1; iV <= 4; ++iV)
    {
      EXPECT_NEAR((aGrid.Value(iU, iV).D1U - aD1URef).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1V - aD1VRef).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_PlaneTest, DerivativeD2)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  GeomGridEval_Plane      anEval(aPlane);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 5.0, 6);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 3.0, 4);

  NCollection_Array2<GeomGridEval::SurfD2> aGrid = anEval.EvaluateGridD2(aUParams, aVParams);

  // For a plane, all second derivatives are zero
  for (int iU = 1; iU <= 6; ++iU)
  {
    for (int iV = 1; iV <= 4; ++iV)
    {
      EXPECT_NEAR(aGrid.Value(iU, iV).D2U.Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aGrid.Value(iU, iV).D2V.Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aGrid.Value(iU, iV).D2UV.Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SphereTest, DerivativeD1)
{
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 2.0);
  GeomGridEval_Sphere anEval(aSphere);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(-M_PI / 2, M_PI / 2, 5);

  NCollection_Array2<GeomGridEval::SurfD1> aGrid = anEval.EvaluateGridD1(aUParams, aVParams);

  // Verify D1 against direct evaluation
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 5; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V;
      aSphere->D1(aUParams.Value(iU), aVParams.Value(iV), aPnt, aD1U, aD1V);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1U - aD1U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1V - aD1V).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SphereTest, DerivativeD2)
{
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 2.0);
  GeomGridEval_Sphere anEval(aSphere);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(-M_PI / 2, M_PI / 2, 5);

  NCollection_Array2<GeomGridEval::SurfD2> aGrid = anEval.EvaluateGridD2(aUParams, aVParams);

  // Verify D2 against direct evaluation
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 5; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV;
      aSphere->D2(aUParams.Value(iU), aVParams.Value(iV), aPnt, aD1U, aD1V, aD2U, aD2V, aD2UV);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1U - aD1U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1V - aD1V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2U - aD2U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2V - aD2V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2UV - aD2UV).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, UnifiedDerivativeD1)
{
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 2.0);
  GeomAdaptor_Surface anAdaptor(aSphere);

  GeomGridEval_Surface anEval(anAdaptor);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(-M_PI / 2, M_PI / 2, 5);

  NCollection_Array2<GeomGridEval::SurfD1> aGrid = anEval.EvaluateGridD1(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 5; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V;
      aSphere->D1(aUParams.Value(iU), aVParams.Value(iV), aPnt, aD1U, aD1V);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1U - aD1U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1V - aD1V).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, UnifiedDerivativeD2)
{
  occ::handle<Geom_BSplineSurface> aSurf = CreateSimpleBSplineSurface();
  GeomAdaptor_Surface              anAdaptor(aSurf);

  GeomGridEval_Surface anEval(anAdaptor);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 1.0, 5);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 1.0, 5);

  NCollection_Array2<GeomGridEval::SurfD2> aGrid = anEval.EvaluateGridD2(aUParams, aVParams);

  // Verify against direct evaluation
  for (int iU = 1; iU <= 5; ++iU)
  {
    for (int iV = 1; iV <= 5; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV;
      aSurf->D2(aUParams.Value(iU), aVParams.Value(iV), aPnt, aD1U, aD1V, aD2U, aD2V, aD2UV);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1U - aD1U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1V - aD1V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2U - aD2U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2V - aD2V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2UV - aD2UV).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

//=================================================================================================
// Tests for Surface Third Derivative Evaluation (D3)
//=================================================================================================

TEST(GeomGridEval_PlaneTest, DerivativeD3)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  GeomGridEval_Plane      anEval(aPlane);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 5.0, 6);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 3.0, 4);

  NCollection_Array2<GeomGridEval::SurfD3> aGrid = anEval.EvaluateGridD3(aUParams, aVParams);

  // For a plane, all derivatives >= 2 are zero
  for (int iU = 1; iU <= 6; ++iU)
  {
    for (int iV = 1; iV <= 4; ++iV)
    {
      EXPECT_NEAR(aGrid.Value(iU, iV).D2U.Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aGrid.Value(iU, iV).D2V.Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aGrid.Value(iU, iV).D2UV.Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aGrid.Value(iU, iV).D3U.Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aGrid.Value(iU, iV).D3V.Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aGrid.Value(iU, iV).D3UUV.Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR(aGrid.Value(iU, iV).D3UVV.Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SphereTest, DerivativeD3)
{
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 2.0);
  GeomGridEval_Sphere anEval(aSphere);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams =
    CreateUniformParams(-M_PI / 2 + 0.1, M_PI / 2 - 0.1, 5); // Avoid poles

  NCollection_Array2<GeomGridEval::SurfD3> aGrid = anEval.EvaluateGridD3(aUParams, aVParams);

  // Verify D3 against direct evaluation using GeomAdaptor
  GeomAdaptor_Surface anAdaptor(aSphere);
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 5; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV, aD3U, aD3V, aD3UUV, aD3UVV;
      anAdaptor.D3(aUParams.Value(iU),
                   aVParams.Value(iV),
                   aPnt,
                   aD1U,
                   aD1V,
                   aD2U,
                   aD2V,
                   aD2UV,
                   aD3U,
                   aD3V,
                   aD3UUV,
                   aD3UVV);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1U - aD1U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D1V - aD1V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2U - aD2U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2V - aD2V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D2UV - aD2UV).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3U - aD3U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3V - aD3V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UUV - aD3UUV).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UVV - aD3UVV).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_CylinderTest, DerivativeD3)
{
  occ::handle<Geom_CylindricalSurface> aCyl =
    new Geom_CylindricalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 2.0);
  GeomGridEval_Cylinder anEval(aCyl);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array2<GeomGridEval::SurfD3> aGrid = anEval.EvaluateGridD3(aUParams, aVParams);

  GeomAdaptor_Surface anAdaptor(aCyl);
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 6; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV, aD3U, aD3V, aD3UUV, aD3UVV;
      anAdaptor.D3(aUParams.Value(iU),
                   aVParams.Value(iV),
                   aPnt,
                   aD1U,
                   aD1V,
                   aD2U,
                   aD2V,
                   aD2UV,
                   aD3U,
                   aD3V,
                   aD3UUV,
                   aD3UVV);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3U - aD3U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3V - aD3V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UUV - aD3UUV).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UVV - aD3UVV).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_ConeTest, DerivativeD3)
{
  occ::handle<Geom_ConicalSurface> aCone =
    new Geom_ConicalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), M_PI / 4, 1.0);
  GeomGridEval_Cone anEval(aCone);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 5.0, 6);

  NCollection_Array2<GeomGridEval::SurfD3> aGrid = anEval.EvaluateGridD3(aUParams, aVParams);

  GeomAdaptor_Surface anAdaptor(aCone);
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 6; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV, aD3U, aD3V, aD3UUV, aD3UVV;
      anAdaptor.D3(aUParams.Value(iU),
                   aVParams.Value(iV),
                   aPnt,
                   aD1U,
                   aD1V,
                   aD2U,
                   aD2V,
                   aD2UV,
                   aD3U,
                   aD3V,
                   aD3UUV,
                   aD3UVV);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3U - aD3U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3V - aD3V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UUV - aD3UUV).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UVV - aD3UVV).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_TorusTest, DerivativeD3)
{
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 4.0, 1.0);
  GeomGridEval_Torus anEval(aTorus);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 2 * M_PI, 9);

  NCollection_Array2<GeomGridEval::SurfD3> aGrid = anEval.EvaluateGridD3(aUParams, aVParams);

  GeomAdaptor_Surface anAdaptor(aTorus);
  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 9; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV, aD3U, aD3V, aD3UUV, aD3UVV;
      anAdaptor.D3(aUParams.Value(iU),
                   aVParams.Value(iV),
                   aPnt,
                   aD1U,
                   aD1V,
                   aD2U,
                   aD2V,
                   aD2UV,
                   aD3U,
                   aD3V,
                   aD3UUV,
                   aD3UVV);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3U - aD3U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3V - aD3V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UUV - aD3UUV).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UVV - aD3UVV).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

TEST(GeomGridEval_SurfaceTest, UnifiedDerivativeD3)
{
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(gp_Ax3(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 4.0, 1.0);
  GeomAdaptor_Surface anAdaptor(aTorus);

  GeomGridEval_Surface anEval(anAdaptor);

  NCollection_Array1<double> aUParams = CreateUniformParams(0.0, 2 * M_PI, 9);
  NCollection_Array1<double> aVParams = CreateUniformParams(0.0, 2 * M_PI, 9);

  NCollection_Array2<GeomGridEval::SurfD3> aGrid = anEval.EvaluateGridD3(aUParams, aVParams);

  for (int iU = 1; iU <= 9; ++iU)
  {
    for (int iV = 1; iV <= 9; ++iV)
    {
      gp_Pnt aPnt;
      gp_Vec aD1U, aD1V, aD2U, aD2V, aD2UV, aD3U, aD3V, aD3UUV, aD3UVV;
      aTorus->D3(aUParams.Value(iU),
                 aVParams.Value(iV),
                 aPnt,
                 aD1U,
                 aD1V,
                 aD2U,
                 aD2V,
                 aD2UV,
                 aD3U,
                 aD3V,
                 aD3UUV,
                 aD3UVV);
      EXPECT_NEAR(aGrid.Value(iU, iV).Point.Distance(aPnt), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3U - aD3U).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3V - aD3V).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UUV - aD3UUV).Magnitude(), 0.0, THE_TOLERANCE);
      EXPECT_NEAR((aGrid.Value(iU, iV).D3UVV - aD3UVV).Magnitude(), 0.0, THE_TOLERANCE);
    }
  }
}

//==================================================================================================

TEST(GeomGridEval_TorusTest, NearHornPreservesSectionRadiusAtEveryDerivativeOrder)
{
  const double aRadius        = 1.1;
  const double aV             = M_PI - 2.0e-8;
  const double aSectionRadius = std::fma(aRadius, std::cos(aV), aRadius);
  ASSERT_GT(aSectionRadius, 0.0);
  const occ::handle<Geom_ToroidalSurface> aSurface =
    new Geom_ToroidalSurface(gp_Ax3(), aRadius, aRadius);
  const GeomGridEval_Torus   anEvaluator(aSurface);
  NCollection_Array1<double> aUParameters(-2, -2);
  NCollection_Array1<double> aVParameters(3, 3);
  aUParameters.ChangeAt(0) = 0.0;
  aVParameters.ChangeAt(0) = aV;

  const NCollection_Array2<gp_Pnt> aD0 = anEvaluator.EvaluateGrid(aUParameters, aVParameters);
  const NCollection_Array2<GeomGridEval::SurfD1> aD1 =
    anEvaluator.EvaluateGridD1(aUParameters, aVParameters);
  const NCollection_Array2<GeomGridEval::SurfD2> aD2 =
    anEvaluator.EvaluateGridD2(aUParameters, aVParameters);
  const NCollection_Array2<GeomGridEval::SurfD3> aD3 =
    anEvaluator.EvaluateGridD3(aUParameters, aVParameters);
  const NCollection_Array2<gp_Vec> aDN =
    anEvaluator.EvaluateGridDN(aUParameters, aVParameters, 1, 0);

  EXPECT_DOUBLE_EQ(aD0.At(0).X(), aSectionRadius);
  for (const auto* aPoint : {&aD1.At(0).Point, &aD2.At(0).Point, &aD3.At(0).Point})
  {
    EXPECT_DOUBLE_EQ(aPoint->X(), aSectionRadius);
  }
  for (const auto* aDU : {&aD1.At(0).D1U, &aD2.At(0).D1U, &aD3.At(0).D1U, &aDN.At(0)})
  {
    EXPECT_DOUBLE_EQ(aDU->Y(), aSectionRadius);
  }
  EXPECT_DOUBLE_EQ(aD2.At(0).D2U.X(), -aSectionRadius);
  EXPECT_DOUBLE_EQ(aD3.At(0).D3U.Y(), -aSectionRadius);
}

//==================================================================================================

TEST(GeomGridEval_SurfaceTest, AlternateSplineEvaluationMatchesNativeEvaluation)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  for (int u = 1; u <= 2; ++u)
  {
    for (int v = 1; v <= 2; ++v)
    {
      aPoles.SetValue(u, v, gp_Pnt(u - 1, v - 1, 0));
    }
  }
  NCollection_Array1<double> aKnots(1, 2);
  aKnots.SetValue(1, 0);
  aKnots.SetValue(2, 1);
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(2);
  NCollection_Array1<double> anU(3, 4), aV(-2, -1);
  anU.SetValue(3, .2);
  anU.SetValue(4, .8);
  aV.SetValue(-2, .3);
  aV.SetValue(-1, .7);
  for (const bool isSpline : {false, true})
  {
    const occ::handle<GeomEval_RepSurfaceDesc::Full> aDescriptor =
      new GeomEval_RepSurfaceDesc::Full();
    aDescriptor->Representation = new Geom_Plane(gp_Pln(gp_Pnt(100, 20, 5), gp::DZ()));
    occ::handle<Geom_Surface> aGeometry;
    if (isSpline)
    {
      const occ::handle<Geom_BSplineSurface> aSpline =
        new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 1, 1);
      aSpline->SetEvalRepresentation(aDescriptor);
      aGeometry = aSpline;
    }
    else
    {
      const occ::handle<Geom_BezierSurface> aBezier = new Geom_BezierSurface(aPoles);
      aBezier->SetEvalRepresentation(aDescriptor);
      aGeometry = aBezier;
    }
    const GeomAdaptor_Surface anAdaptor(aGeometry, 0, 1, 0, 1, 1.e-8, 2.e-8);
    GeomGridEval_Surface      aFromGeometry(aGeometry), aFromAdaptor(anAdaptor);
    for (const GeomGridEval_Surface* anEvaluator : {&aFromGeometry, &aFromAdaptor})
    {
      const NCollection_Array2<gp_Pnt>               aPoints = anEvaluator->EvaluateGrid(anU, aV);
      const NCollection_Array2<GeomGridEval::SurfD1> aDerivatives =
        anEvaluator->EvaluateGridD1(anU, aV);
      for (size_t u = 0; u < 2; ++u)
      {
        for (size_t v = 0; v < 2; ++v)
        {
          const Geom_Surface::ResD1 aExpected = anAdaptor.EvalD1(anU.At(u), aV.At(v));
          EXPECT_LE(aPoints.At(u, v).Distance(aExpected.Point), 1.e-12);
          EXPECT_LE(aDerivatives.At(u, v).Point.Distance(aExpected.Point), 1.e-12);
          EXPECT_LE((aDerivatives.At(u, v).D1U - aExpected.D1U).Magnitude(), 1.e-12);
          EXPECT_LE((aDerivatives.At(u, v).D1V - aExpected.D1V).Magnitude(), 1.e-12);
        }
      }
    }
    gp_Trsf aPlacement;
    aPlacement.SetTranslation(gp_Vec(7, 11, 13));
    const GeomAdaptor_TransformedSurface aPlaced(aGeometry, 0, 1, 0, 1, aPlacement, 1.e-8, 2.e-8);
    GeomGridEval_Surface                 aFromPlaced(aPlaced);
    const NCollection_Array2<GeomGridEval::SurfD1> aPlacedValues =
      aFromPlaced.EvaluateGridD1(anU, aV);
    for (size_t u = 0; u < 2; ++u)
    {
      for (size_t v = 0; v < 2; ++v)
      {
        const Geom_Surface::ResD1 aExpected = aPlaced.EvalD1(anU.At(u), aV.At(v));
        EXPECT_LE(aPlacedValues.At(u, v).Point.Distance(aExpected.Point), 1.e-12);
        EXPECT_LE((aPlacedValues.At(u, v).D1U - aExpected.D1U).Magnitude(), 1.e-12);
        EXPECT_LE((aPlacedValues.At(u, v).D1V - aExpected.D1V).Magnitude(), 1.e-12);
      }
    }
  }
}

//==================================================================================================

TEST(GeomGridEval_SurfaceTest, TransformedTrimmedSplineKeepsScalarGridValues)
{
  const occ::handle<Geom_BSplineSurface> aSpline = CreateSimpleBSplineSurface();
  aSpline->InsertVKnot(0.25, 1, Precision::PConfusion());
  aSpline->InsertVKnot(0.75, 1, Precision::PConfusion());
  aSpline->SetPole(1, 2, gp_Pnt(0.5, 0.25, -0.5));
  aSpline->SetPole(2, 3, gp_Pnt(1.0, 0.75, 2.0));

  const occ::handle<Geom_BSplineSurface> anAlternate = CreateSimpleBSplineSurface();
  anAlternate->InsertVKnot(0.625, 1, Precision::PConfusion());
  anAlternate->SetPole(1, 2, gp_Pnt(-1.0, 2.0, 3.0));
  const occ::handle<GeomEval_RepSurfaceDesc::Full> aDescriptor =
    new GeomEval_RepSurfaceDesc::Full();
  aDescriptor->Representation = anAlternate;

  gp_Trsf aPlacement;
  aPlacement.SetRotation(gp_Ax1(gp_Pnt(3.0, -2.0, 7.0), gp_Dir(1.0, 2.0, 3.0)), 0.4);
  const double aUValues[] = {0.1, 0.4, 0.9};
  const double aVValues[] = {0.125,
                             std::nextafter(0.25, 0.0),
                             0.25,
                             0.25,
                             std::nextafter(0.25, 1.0),
                             0.625,
                             0.75,
                             0.875};
  const NCollection_Array1<double> aU(aUValues[0], -2, 0);
  NCollection_Array1<double>       aV(3, 10);

  for (const bool hasAlternate : {false, true})
  {
    SCOPED_TRACE(hasAlternate);
    if (hasAlternate)
    {
      aSpline->SetEvalRepresentation(aDescriptor);
    }
    for (const bool isDecreasing : {false, true})
    {
      SCOPED_TRACE(isDecreasing);
      for (size_t i = 0; i < aV.Size(); ++i)
      {
        aV.ChangeAt(i) = aVValues[isDecreasing ? aV.Size() - 1 - i : i];
      }
      const GeomAdaptor_TransformedSurface aGridAdaptor(
        aSpline, 0.1, 0.9, 0.125, 0.875, aPlacement, 1.e-8, 2.e-8);
      const GeomAdaptor_TransformedSurface aScalarAdaptor(
        aSpline, 0.1, 0.9, 0.125, 0.875, aPlacement, 1.e-8, 2.e-8);
      GeomGridEval_Surface              anEvaluator(aGridAdaptor);
      const NCollection_Array2<gp_Pnt> aPoints = anEvaluator.EvaluateGrid(aU, aV);
      ASSERT_EQ(aPoints.NbRows(), aU.Size());
      ASSERT_EQ(aPoints.NbColumns(), aV.Size());
      for (size_t u = 0; u < aU.Size(); ++u)
      {
        for (size_t v = 0; v < aV.Size(); ++v)
        {
          const gp_Pnt  anExpected = aScalarAdaptor.EvalD0(aU.At(u), aV.At(v));
          const gp_Pnt& aPoint     = aPoints.At(u, v);
          EXPECT_EQ(aPoint.X(), anExpected.X());
          EXPECT_EQ(aPoint.Y(), anExpected.Y());
          EXPECT_EQ(aPoint.Z(), anExpected.Z());
        }
      }
    }
  }
}
