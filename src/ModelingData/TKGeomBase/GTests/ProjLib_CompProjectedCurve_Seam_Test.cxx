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

#include <GeomAbs_Shape.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Surface.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_Circle.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <Geom_Plane.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <ProjLib_CompProjectedCurve.hxx>
#include <Standard_DomainError.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>
#include <cmath>

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, PeriodicSeamPreservesEveryBoundaryParameter)
{
  for (const bool isV : {false, true})
  {
    SCOPED_TRACE(isV);
    const occ::handle<Geom_Surface> aSurface =
      isV ? static_cast<Geom_Surface*>(new Geom_ToroidalSurface(gp_Ax3(), 3.0, 1.0))
          : static_cast<Geom_Surface*>(new Geom_CylindricalSurface(gp_Ax3(), 1.0));
    for (const bool isReversed : {false, true})
    {
      SCOPED_TRACE(isReversed);
      const occ::handle<Geom_Curve> aCurve = new Geom_Circle(
        isV ? gp_Ax2(gp_Pnt(3.0, 0.0, 0.0), gp_Dir(0.0, -1.0, 0.0), gp_Dir(1.0, 0.0, 0.0))
            : gp_Ax2(),
        2.0);
      if (isReversed)
      {
        aCurve->Reverse();
      }
      const double               aFirst = .1, aLast = 2.0 * M_PI + .1;
      ProjLib_CompProjectedCurve aProjection(new GeomAdaptor_Surface(aSurface),
                                             new GeomAdaptor_Curve(aCurve, aFirst, aLast),
                                             Precision::PConfusion(),
                                             Precision::PConfusion());
      ASSERT_EQ(aProjection.NbCurves(), 2);
      double aFirst1, aLast1, aFirst2, aLast2;
      aProjection.Bounds(1, aFirst1, aLast1);
      aProjection.Bounds(2, aFirst2, aLast2);
      EXPECT_EQ(aFirst1, aFirst);
      EXPECT_EQ(aLast2, aLast);
      // Adjacent doubles leave no representable parameter between the parts.
      EXPECT_GE(aFirst2, aLast1);
      EXPECT_LE(aFirst2, std::nextafter(aLast1, aLast2));
      ASSERT_GT(aLast1, aFirst1);
      ASSERT_GT(aLast2, aFirst2);
      const double aStop = std::nextafter(aLast1 + 1.e-12, aLast2);
      for (double aParameter = std::nextafter(aLast1, aFirst1); aParameter <= aStop;
           aParameter        = std::nextafter(aParameter, aLast2))
      {
        SCOPED_TRACE(aParameter);
        Geom2d_Curve::ResD1 aResult;
        ASSERT_NO_THROW(aResult = aProjection.EvalD1(aParameter));
        const gp_Pnt anExpected =
          isV ? gp_Pnt(3.0 + std::cos(aParameter),
                       0.0,
                       (isReversed ? -1.0 : 1.0) * std::sin(aParameter))
              : gp_Pnt(std::cos(aParameter), (isReversed ? -1.0 : 1.0) * std::sin(aParameter), 0.0);
        EXPECT_LE(aSurface->EvalD0(aResult.Point.X(), aResult.Point.Y()).Distance(anExpected),
                  1.e-10);
        EXPECT_NEAR(isV ? aResult.D1.Y() : aResult.D1.X(), isReversed ? -1.0 : 1.0, 1.e-9);
        EXPECT_NEAR(isV ? aResult.D1.X() : aResult.D1.Y(), 0.0, 1.e-9);
      }
      const int aNbIntervals = aProjection.NbIntervals(GeomAbs_C1);
      if (!isReversed)
      {
        EXPECT_EQ(aNbIntervals, 2);
      }
      NCollection_Array1<double> anIntervals(1, aNbIntervals + 1);
      aProjection.Intervals(anIntervals, GeomAbs_C1);
      EXPECT_EQ(anIntervals.First(), aFirst);
      EXPECT_EQ(anIntervals.Last(), aLast);
      for (size_t anIndex = 1; anIndex < anIntervals.Size(); ++anIndex)
      {
        EXPECT_GT(anIntervals.At(anIndex), anIntervals.At(anIndex - 1));
      }
    }
  }
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, PeriodicSeamAtDomainEndDoesNotCreateEmptyParts)
{
  const occ::handle<Geom_Surface> aSurface = new Geom_CylindricalSurface(gp_Ax3(), 1.0);
  const occ::handle<Geom_Curve>   aCurve   = new Geom_Circle(gp_Ax2(), 2.0);
  for (const bool startsAtSeam : {false, true})
  {
    const double               aFirst = startsAtSeam ? 2.0 * M_PI : .1;
    const double               aLast  = startsAtSeam ? 2.0 * M_PI + .1 : 2.0 * M_PI;
    ProjLib_CompProjectedCurve aProjection(new GeomAdaptor_Surface(aSurface),
                                           new GeomAdaptor_Curve(aCurve, aFirst, aLast),
                                           Precision::PConfusion(),
                                           Precision::PConfusion());
    ASSERT_EQ(aProjection.NbCurves(), 1);
    double aStart, anEnd;
    aProjection.Bounds(1, aStart, anEnd);
    EXPECT_EQ(aStart, aFirst);
    EXPECT_EQ(anEnd, aLast);
    EXPECT_GT(anEnd, aStart);
    EXPECT_NO_THROW(static_cast<void>(aProjection.EvalD1(aFirst)));
    EXPECT_NO_THROW(static_cast<void>(aProjection.EvalD1(aLast)));
  }
}

//==================================================================================================

TEST(ProjLib_CompProjectedCurveTest, UncoveredBoundedSurfaceIntervalRemainsUncovered)
{
  const occ::handle<Geom_Surface> aSurface = new Geom_Plane(gp_Ax3());
  const occ::handle<Geom_Curve>   aCurve =
    new Geom_Circle(gp_Ax2(gp_Pnt(0.0, 0.0, 1.0), gp_Dir(0.0, 0.0, 1.0)), 2.0);
  ProjLib_CompProjectedCurve aProjection(new GeomAdaptor_Surface(aSurface, -1.0, 1.0, -3.0, 3.0),
                                         new GeomAdaptor_Curve(aCurve, .1, 2.0 * M_PI + .1),
                                         Precision::PConfusion(),
                                         Precision::PConfusion());
  ASSERT_EQ(aProjection.NbCurves(), 2);
  double aFirst1, aLast1, aFirst2, aLast2;
  aProjection.Bounds(1, aFirst1, aLast1);
  aProjection.Bounds(2, aFirst2, aLast2);
  EXPECT_NEAR(aFirst1, M_PI / 3.0, 1.e-8);
  EXPECT_NEAR(aLast1, 2.0 * M_PI / 3.0, 1.e-8);
  EXPECT_NEAR(aFirst2, 4.0 * M_PI / 3.0, 1.e-8);
  EXPECT_NEAR(aLast2, 5.0 * M_PI / 3.0, 1.e-8);
  EXPECT_GT(aFirst2, aLast1);
  EXPECT_THROW(static_cast<void>(aProjection.EvalD0(M_PI)), Standard_DomainError);
  EXPECT_THROW(static_cast<void>(aProjection.EvalD1(M_PI)), Standard_DomainError);
}
