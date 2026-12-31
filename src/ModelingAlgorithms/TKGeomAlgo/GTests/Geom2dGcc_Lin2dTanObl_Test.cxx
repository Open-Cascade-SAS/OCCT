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

#include <Geom2dGcc_Lin2dTanObl.hxx>

#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2dGcc.hxx>
#include <Geom2dGcc_FunctionTanObl.hxx>
#include <Geom2dGcc_QualifiedCurve.hxx>
#include <Geom2d_Ellipse.hxx>
#include <gp_Elips2d.hxx>
#include <gp_Lin2d.hxx>

#include <gtest/gtest.h>

#include <cmath>

//==================================================================================================

// Every reported line is tangent to ellipse and makes requested angle with reference line.
TEST(Geom2dGcc_Lin2dTanOblTest, Ellipse_FromStartParameter_ReportsOnlyTangentLines)
{
  const gp_Lin2d                    aReference(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0));
  const occ::handle<Geom2d_Ellipse> anEllipse =
    new Geom2d_Ellipse(gp_Elips2d(gp_Ax2d(gp_Pnt2d(1.0, 4.0), gp_Dir2d(1.0, 0.0)), 3.0, 2.0));
  const Geom2dAdaptor_Curve      anAdaptor(anEllipse);
  const Geom2dGcc_QualifiedCurve aQualified = Geom2dGcc::Unqualified(anAdaptor);

  int aNbDone = 0;
  for (const double aStart : {0.05, 0.3, 1.0, 2.0, 3.5, 5.0})
  {
    for (const double anAngle : {M_PI / 6.0, M_PI / 3.0, 2.0})
    {
      SCOPED_TRACE(testing::Message() << "start " << aStart << " angle " << anAngle);
      const Geom2dGcc_Lin2dTanObl aSolver(aQualified, aReference, 1.e-8, aStart, anAngle);
      ASSERT_TRUE(aSolver.IsDone() || aSolver.NbSolutions() == 0);
      if (!aSolver.IsDone())
      {
        continue;
      }
      ++aNbDone;
      ASSERT_EQ(aSolver.NbSolutions(), 1);

      const gp_Lin2d aLine = aSolver.ThisSolution(1);
      EXPECT_NEAR(std::abs(std::sin(aReference.Direction().Angle(aLine.Direction()) - anAngle)),
                  0.0,
                  1.e-6);

      double   aParSol = 0.0, aParArg = 0.0;
      gp_Pnt2d aPoint;
      aSolver.Tangency1(1, aParSol, aParArg, aPoint);
      gp_Pnt2d aCurvePoint;
      gp_Vec2d aTangent;
      anEllipse->D1(aParArg, aCurvePoint, aTangent);
      EXPECT_NEAR(aCurvePoint.Distance(aPoint), 0.0, 1.e-6);
      EXPECT_NEAR(aLine.Distance(aPoint), 0.0, 1.e-6);
      EXPECT_NEAR(aTangent.Normalized().Crossed(gp_Vec2d(aLine.Direction())), 0.0, 1.e-6);
    }
  }
  EXPECT_GE(aNbDone, 9);
}

//==================================================================================================

TEST(Geom2dGcc_FunctionTanOblTest, Derivative_NonUnitTangent_MatchesFiniteDifference)
{
  const occ::handle<Geom2d_Ellipse> anEllipse =
    new Geom2d_Ellipse(gp_Elips2d(gp_Ax2d(gp_Pnt2d(1.0, 4.0), gp_Dir2d(1.0, 0.0)), 3.0, 2.0));
  Geom2dGcc_FunctionTanObl aFunction(Geom2dAdaptor_Curve(anEllipse), gp_Dir2d(1.0, 1.0));

  const double aStep = 1.e-6;
  for (const double aParam : {0.05, 0.3, 1.0, 2.0, 3.5, 5.0})
  {
    SCOPED_TRACE(testing::Message() << "parameter " << aParam);
    double aBefore = 0.0, anAfter = 0.0, aDerivative = 0.0, aValue = 0.0, aPairDerivative = 0.0;
    ASSERT_TRUE(aFunction.Value(aParam - aStep, aBefore));
    ASSERT_TRUE(aFunction.Value(aParam + aStep, anAfter));
    ASSERT_TRUE(aFunction.Derivative(aParam, aDerivative));
    ASSERT_TRUE(aFunction.Values(aParam, aValue, aPairDerivative));

    const double aDifference = (anAfter - aBefore) / (2.0 * aStep);
    EXPECT_NEAR(aDerivative, aDifference, 1.e-8);
    EXPECT_NEAR(aPairDerivative, aDifference, 1.e-8);
  }
}
