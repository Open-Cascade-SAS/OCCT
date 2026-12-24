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

#include <BlendFunc_ConstThroat.hxx>
#include <BlendFunc_ConstThroatInv.hxx>
#include <BlendFunc_ConstThroatWithPenetration.hxx>
#include <BlendFunc_ConstThroatWithPenetrationInv.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>

#include <gtest/gtest.h>

namespace
{
constexpr double THE_STEP      = 1.0e-4;
constexpr double THE_TOLERANCE = 1.0e-6;

//! Curved patch, theShift moves it along diagonal of Y and Z.
occ::handle<Adaptor3d_Surface> makePatch(const double theShift)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) =
        gp_Pnt(i - 1.0, j - 1.0 + theShift, theShift + 0.2 * ((i * 5 + j * 3) % 4) + 0.1 * i);
    }
  }
  return new GeomAdaptor_Surface(new Geom_BezierSurface(aPoles));
}

//! Curved guide line with a variable speed.
occ::handle<Adaptor3d_Curve> makeGuide()
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(0.0, 1.4, 0.3);
  aPoles(2) = gp_Pnt(0.5, 1.9, 0.7);
  aPoles(3) = gp_Pnt(1.6, 1.2, 0.2);
  aPoles(4) = gp_Pnt(2.0, 1.7, 0.6);
  return new GeomAdaptor_Curve(new Geom_BezierCurve(aPoles));
}

MathUtils_Vector makePoint()
{
  MathUtils_Vector aPoint(1, 4);
  aPoint(1) = 0.35;
  aPoint(2) = 0.55;
  aPoint(3) = 0.7;
  aPoint(4) = 0.25;
  return aPoint;
}

//! Compares derivatives with central differences.
template <class FunctionType>
void checkDerivatives(FunctionType& theFunction)
{
  const MathUtils_Vector aPoint = makePoint();
  MathUtils_Vector       aValues(1, 4), aPlain(1, 4);
  MathUtils_Matrix       aJacobian(1, 4, 1, 4);
  ASSERT_TRUE(theFunction.Values(aPoint, aValues, aJacobian));
  ASSERT_TRUE(theFunction.Value(aPoint, aPlain));
  for (int anEquation = 1; anEquation <= 4; ++anEquation)
  {
    EXPECT_NEAR(aValues(anEquation), aPlain(anEquation), THE_TOLERANCE);
  }
  for (int aVariable = 1; aVariable <= 4; ++aVariable)
  {
    MathUtils_Vector aBefore = aPoint, anAfter = aPoint;
    aBefore(aVariable) -= THE_STEP;
    anAfter(aVariable) += THE_STEP;
    MathUtils_Vector aFirst(1, 4), aLast(1, 4);
    ASSERT_TRUE(theFunction.Value(aBefore, aFirst));
    ASSERT_TRUE(theFunction.Value(anAfter, aLast));
    for (int anEquation = 1; anEquation <= 4; ++anEquation)
    {
      EXPECT_NEAR(aJacobian(anEquation, aVariable),
                  (aLast(anEquation) - aFirst(anEquation)) / (2.0 * THE_STEP),
                  THE_TOLERANCE)
        << "equation " << anEquation << " variable " << aVariable;
    }
  }
}

template <class FunctionType>
void checkInverseFunction()
{
  for (const bool isFirst : {true, false})
  {
    SCOPED_TRACE(isFirst);
    FunctionType aFunction(makePatch(0.0), makePatch(1.0), makeGuide());
    aFunction.Set(0.6, 0.0, 1);
    aFunction.Set(
      isFirst,
      new Geom2dAdaptor_Curve(new Geom2d_Line(gp_Pnt2d(0.1, 0.2), gp_Dir2d(3.0, 4.0)), 0.0, 0.9));
    checkDerivatives(aFunction);
  }
}

//! Checks derivatives and tangents: J * dX/dt = -dF/dt.
template <class FunctionType>
void checkFunction()
{
  constexpr double aParameter = 0.4;
  FunctionType     aFunction(makePatch(0.0), makePatch(1.0), makeGuide());
  aFunction.Set(0.6, 0.0, 1);
  aFunction.Set(aParameter);
  checkDerivatives(aFunction);

  const MathUtils_Vector aPoint = makePoint();
  MathUtils_Vector       aValues(1, 4);
  MathUtils_Matrix       aJacobian(1, 4, 1, 4);
  ASSERT_TRUE(aFunction.Values(aPoint, aValues, aJacobian));
  // Large tolerance accepts a point which is not a solution.
  ASSERT_TRUE(aFunction.IsSolution(aPoint, 1.0e6));
  ASSERT_FALSE(aFunction.IsTangencyPoint());
  const gp_Vec2d aTangent1 = aFunction.Tangent2dOnS1();
  const gp_Vec2d aTangent2 = aFunction.Tangent2dOnS2();

  MathUtils_Vector aFirst(1, 4), aLast(1, 4);
  aFunction.Set(aParameter - THE_STEP);
  ASSERT_TRUE(aFunction.Value(aPoint, aFirst));
  aFunction.Set(aParameter + THE_STEP);
  ASSERT_TRUE(aFunction.Value(aPoint, aLast));
  for (int anEquation = 1; anEquation <= 4; ++anEquation)
  {
    const double aProduct =
      aJacobian(anEquation, 1) * aTangent1.X() + aJacobian(anEquation, 2) * aTangent1.Y()
      + aJacobian(anEquation, 3) * aTangent2.X() + aJacobian(anEquation, 4) * aTangent2.Y();
    EXPECT_NEAR(aProduct,
                -(aLast(anEquation) - aFirst(anEquation)) / (2.0 * THE_STEP),
                THE_TOLERANCE)
      << "equation " << anEquation;
  }
}
} // namespace

TEST(BlendFunc_ConstThroatTest, Derivatives_CurvedFaces_MatchDifferences)
{
  checkFunction<BlendFunc_ConstThroat>();
}

TEST(BlendFunc_ConstThroatTest, Derivatives_WithPenetration_MatchDifferences)
{
  checkFunction<BlendFunc_ConstThroatWithPenetration>();
}

TEST(BlendFunc_ConstThroatTest, Derivatives_Inverse_MatchDifferences)
{
  checkInverseFunction<BlendFunc_ConstThroatInv>();
}

TEST(BlendFunc_ConstThroatTest, Derivatives_InverseWithPenetration_MatchDifferences)
{
  checkInverseFunction<BlendFunc_ConstThroatWithPenetrationInv>();
}
