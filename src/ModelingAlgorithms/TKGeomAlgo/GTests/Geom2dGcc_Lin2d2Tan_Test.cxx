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

#include <gp_Dir2d.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Vec2d.hxx>
#include <GccEnt.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dGcc_FunctionTanCuCu.hxx>
#include <Geom2dGcc_Lin2d2Tan.hxx>
#include <Geom2dGcc_QualifiedCurve.hxx>
#include <Geom2d_Ellipse.hxx>
#include <GeomAPI.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_Plane.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Dir.hxx>
#include <gp_Elips2d.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

// Test OCC813: Geom2dGcc_Lin2d2Tan - tangent line between a 2D ellipse and a point.
// Migrated from QABugs_17.cxx OCC813
TEST(Geom2dGcc_Lin2d2TanTest, OCC813_EllipseAndPoint)
{
  // Construct 3D ellipse and projection plane
  const gp_Ax2 anAx2(gp_Pnt(1262.224429, 425.040878, 363.609716),
                     gp_Dir(0.173648, 0.984808, 0.000000),
                     gp_Dir(-0.932169, 0.164367, -0.322560));

  Handle(Geom_Ellipse) anEll  = new Geom_Ellipse(anAx2, 150, 100);
  Handle(Geom_Plane)   aPlane = new Geom_Plane(gp_Ax3(anAx2));
  const gp_Pln         aPln   = aPlane->Pln();

  // Project ellipse onto the plane and build 2D qualified curve
  Handle(Geom2d_Curve)     aCurve2d = GeomAPI::To2d(anEll, aPln);
  Geom2dAdaptor_Curve      anAdapt(aCurve2d);
  Geom2dGcc_QualifiedCurve aQCurve(anAdapt, GccEnt_outside);

  // Query tangent line from 2D point to the projected ellipse
  const gp_Pnt2d      aPnt2d(200.0, 200.0);
  Geom2dGcc_Lin2d2Tan aLinTan(aQCurve, aPnt2d, 0.1);

  EXPECT_GT(aLinTan.NbSolutions(), 0) << "Expected at least one tangent line solution";
}

// Test OCC814: Geom2dGcc_Lin2d2Tan - tangent line between a 2D circle and a 2D ellipse.
// Migrated from QABugs_17.cxx OCC814
TEST(Geom2dGcc_Lin2d2TanTest, OCC814_CircleAndEllipse)
{
  const gp_Ax2 anAx2(gp_Pnt(1262.224429, 425.040878, 363.609716),
                     gp_Dir(0.173648, 0.984808, 0.000000),
                     gp_Dir(-0.932169, 0.164367, -0.322560));

  Handle(Geom_Circle)  aCir   = new Geom_Circle(gp_Ax2(gp_Pnt(823.687192, 502.366825, 478.960440),
                                                    gp_Dir(0.173648, 0.984808, 0.000000),
                                                    gp_Dir(-0.932169, 0.164367, -0.322560)),
                                             50);
  Handle(Geom_Ellipse) anEll  = new Geom_Ellipse(anAx2, 150, 100);
  Handle(Geom_Plane)   aPlane = new Geom_Plane(gp_Ax3(anAx2));
  const gp_Pln         aPln   = aPlane->Pln();

  // Project both curves onto the plane and build qualified curves
  Handle(Geom2d_Curve)     aCurve2d     = GeomAPI::To2d(anEll, aPln);
  Handle(Geom2d_Curve)     aFromCurve2d = GeomAPI::To2d(aCir, aPln);
  Geom2dAdaptor_Curve      anAdaptEll(aCurve2d);
  Geom2dAdaptor_Curve      anAdaptCir(aFromCurve2d);
  Geom2dGcc_QualifiedCurve aQEll(anAdaptEll, GccEnt_outside);
  Geom2dGcc_QualifiedCurve aQCir(anAdaptCir, GccEnt_outside);

  Geom2dGcc_Lin2d2Tan aLinTan(aQEll, aQCir, 0.1);

  EXPECT_GT(aLinTan.NbSolutions(), 0) << "Expected at least one tangent line solution";
}

//==================================================================================================

TEST(Geom2dGcc_FunctionTanCuCuTest, Derivatives_NonUnitTangents_MatchFiniteDifferences)
{
  const occ::handle<Geom2d_Ellipse> aFirst =
    new Geom2d_Ellipse(gp_Elips2d(gp_Ax2d(gp_Pnt2d(1.0, 4.0), gp_Dir2d(1.0, 0.0)), 3.0, 2.0));
  const occ::handle<Geom2d_Ellipse> aSecond =
    new Geom2d_Ellipse(gp_Elips2d(gp_Ax2d(gp_Pnt2d(-4.0, -3.0), gp_Dir2d(1.0, 1.0)), 2.5, 0.7));
  const gp_Circ2d           aCircle(gp_Ax2d(gp_Pnt2d(2.0, 3.0), gp_Dir2d(1.0, 0.0)), 1.5);
  Geom2dGcc_FunctionTanCuCu aFunctions[] = {
    Geom2dGcc_FunctionTanCuCu(Geom2dAdaptor_Curve(aFirst), Geom2dAdaptor_Curve(aSecond)),
    Geom2dGcc_FunctionTanCuCu(aCircle, Geom2dAdaptor_Curve(aSecond))};

  const double aStep = 1.e-5;
  for (Geom2dGcc_FunctionTanCuCu& aFunction : aFunctions)
  {
    for (const double aU1 : {0.3, 1.0, 2.0, 3.5, 5.0})
    {
      for (const double aU2 : {0.1, 1.5, 4.0})
      {
        SCOPED_TRACE(testing::Message() << "parameters " << aU1 << " " << aU2);
        MathUtils_Vector aPoint(1, 2), aValue(1, 2), aBefore(1, 2), anAfter(1, 2);
        MathUtils_Matrix aDerivatives(1, 2, 1, 2);
        aPoint(1) = aU1;
        aPoint(2) = aU2;
        ASSERT_TRUE(aFunction.Values(aPoint, aValue, aDerivatives));
        for (int aColumn = 1; aColumn <= 2; ++aColumn)
        {
          MathUtils_Vector aShifted = aPoint;
          aShifted(aColumn)         = aPoint(aColumn) - aStep;
          ASSERT_TRUE(aFunction.Value(aShifted, aBefore));
          aShifted(aColumn) = aPoint(aColumn) + aStep;
          ASSERT_TRUE(aFunction.Value(aShifted, anAfter));
          for (int aRow = 1; aRow <= 2; ++aRow)
          {
            const double aDifference = (anAfter(aRow) - aBefore(aRow)) / (2.0 * aStep);
            EXPECT_NEAR(aDerivatives(aRow, aColumn), aDifference, 1.e-8);
          }
        }
      }
    }
  }
}

//==================================================================================================

// Number of solutions and their accuracy do not depend on unit of length.
TEST(Geom2dGcc_Lin2d2TanTest, CurvesWithStartPoints_AnySize_SameSolutions)
{
  const double aTolerance = 1.0e-6;
  int          aReference = -1;
  for (const double aSize : {1.0, 1.0e-3, 1.0e2, 1.0e3, 1.0e4})
  {
    int aNbSolutions = 0;
    for (int anIndex = 0; anIndex < 60; ++anIndex)
    {
      SCOPED_TRACE(testing::Message() << "size " << aSize << " case " << anIndex);
      const occ::handle<Geom2d_Curve> aFirst = new Geom2d_Ellipse(gp_Elips2d(
        gp_Ax2d(gp_Pnt2d(0.0, 0.5 * aSize), gp_Dir2d(std::cos(anIndex), std::sin(anIndex))),
        1.6 * aSize,
        0.7 * aSize));
      const occ::handle<Geom2d_Curve> aSecond =
        new Geom2d_Ellipse(gp_Elips2d(gp_Ax2d(gp_Pnt2d(6.0 * aSize, 0.0), gp_Dir2d(1.0, 0.3)),
                                      1.3 * aSize,
                                      0.8 * aSize));

      const Geom2dGcc_Lin2d2Tan aSolver(
        Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aFirst), GccEnt_unqualified),
        Geom2dGcc_QualifiedCurve(Geom2dAdaptor_Curve(aSecond), GccEnt_unqualified),
        aTolerance,
        std::fmod(1.3 * anIndex, 2.0 * M_PI),
        std::fmod(2.9 * anIndex, 2.0 * M_PI));
      if (!aSolver.IsDone())
      {
        continue;
      }
      ++aNbSolutions;
      double   aParSol = 0.0, aParFirst = 0.0, aParSecond = 0.0;
      gp_Pnt2d aPoint1, aPoint2;
      aSolver.Tangency1(1, aParSol, aParFirst, aPoint1);
      aSolver.Tangency2(1, aParSol, aParSecond, aPoint2);
      const gp_Vec2d aLine = gp_Vec2d(aPoint1, aPoint2).Normalized();
      EXPECT_NEAR(aFirst->EvalD1(aParFirst).D1.Normalized() ^ aLine, 0.0, aTolerance);
      EXPECT_NEAR(aSecond->EvalD1(aParSecond).D1.Normalized() ^ aLine, 0.0, aTolerance);
    }
    if (aReference < 0)
    {
      aReference = aNbSolutions;
      EXPECT_GT(aReference, 30);
    }
    EXPECT_EQ(aNbSolutions, aReference) << "size " << aSize;
  }
}
