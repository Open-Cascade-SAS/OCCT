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

#include <Adaptor3d_TopolTool.hxx>
#include <BRepBlend_Walking.hxx>
#include <Blend_Function.hxx>
#include <Blend_Point.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_Plane.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>
#include <gp.hxx>

#include <gtest/gtest.h>

#include <cmath>

namespace
{
constexpr double THE_TOLERANCE = 1.e-7;

//! Blend function with a minimum of residual which is not a root:
//! equations are u1 = u1*, v1 = 0.5, u2 = u2* and (v2 - 0.5)^2 + 1 = 0.
class MinimumFunction : public Blend_Function
{
public:
  MinimumFunction(const double theU1, const double theU2)
      : myU1(theU1),
        myU2(theU2)
  {
  }

  int NbEquations() const override { return 4; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) override;

  bool Values(const MathUtils_Vector& theX,
              MathUtils_Vector&       theF,
              MathUtils_Matrix&       theD) override;

  void Set(const double) override {}

  void Set(const double, const double) override {}

  void GetTolerance(MathUtils_Vector& theTolerance, const double) const override;

  void GetBounds(MathUtils_Vector& theInfBound, MathUtils_Vector& theSupBound) const override;

  bool IsSolution(const MathUtils_Vector& theSol, const double theTol) override;

  double GetMinimalDistance() const override { return 0.0; }

  bool IsRational() const override { return false; }

  double GetSectionSize() const override { return 0.0; }

  void GetMinimalWeight(NCollection_Array1<double>&) const override {}

  int NbIntervals(const GeomAbs_Shape) const override { return 1; }

  void Intervals(NCollection_Array1<double>&, const GeomAbs_Shape) const override {}

  void GetShape(int&, int&, int&, int&) override {}

  void GetTolerance(const double,
                    const double,
                    const double,
                    MathUtils_Vector&,
                    MathUtils_Vector&) const override
  {
  }

  void Knots(NCollection_Array1<double>&) override {}

  void Mults(NCollection_Array1<int>&) override {}

  using Blend_Function::Section;

  bool Section(const Blend_Point&,
               NCollection_Array1<gp_Pnt>&,
               NCollection_Array1<gp_Vec>&,
               NCollection_Array1<gp_Pnt2d>&,
               NCollection_Array1<gp_Vec2d>&,
               NCollection_Array1<double>&,
               NCollection_Array1<double>&) override
  {
    return false;
  }

  void Section(const Blend_Point&,
               NCollection_Array1<gp_Pnt>&,
               NCollection_Array1<gp_Pnt2d>&,
               NCollection_Array1<double>&) override
  {
  }

  void Resolution(const int, const double, double&, double&) const override {}

  const gp_Pnt& PointOnS1() const override { return myPoint; }

  const gp_Pnt& PointOnS2() const override { return myPoint; }

  bool IsTangencyPoint() const override { return true; }

  const gp_Vec& TangentOnS1() const override { return myTangent; }

  const gp_Vec2d& Tangent2dOnS1() const override { return myTangent2d; }

  const gp_Vec& TangentOnS2() const override { return myTangent; }

  const gp_Vec2d& Tangent2dOnS2() const override { return myTangent2d; }

  void Tangent(const double,
               const double,
               const double,
               const double,
               gp_Vec&,
               gp_Vec&,
               gp_Vec&,
               gp_Vec&) const override
  {
  }

private:
  double   myU1;        //!< prescribed first parameter on first surface
  double   myU2;        //!< prescribed first parameter on second surface
  gp_Pnt   myPoint;     //!< always origin, returned for both surfaces
  gp_Vec   myTangent;   //!< always zero, returned for both surfaces
  gp_Vec2d myTangent2d; //!< always zero, returned for both surfaces
};

//==================================================================================================

bool MinimumFunction::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
{
  theF.ChangeAt(0) = theX.At(0) - myU1;
  theF.ChangeAt(1) = theX.At(1) - 0.5;
  theF.ChangeAt(2) = theX.At(2) - myU2;
  theF.ChangeAt(3) = (theX.At(3) - 0.5) * (theX.At(3) - 0.5) + 1.0;
  return true;
}

//==================================================================================================

bool MinimumFunction::Values(const MathUtils_Vector& theX,
                             MathUtils_Vector&       theF,
                             MathUtils_Matrix&       theD)
{
  theD.Init(0.0);
  theD.ChangeAt(0, 0) = 1.0;
  theD.ChangeAt(1, 1) = 1.0;
  theD.ChangeAt(2, 2) = 1.0;
  theD.ChangeAt(3, 3) = 2.0 * (theX.At(3) - 0.5);
  return Value(theX, theF);
}

//==================================================================================================

void MinimumFunction::GetTolerance(MathUtils_Vector& theTolerance, const double) const
{
  theTolerance.Init(THE_TOLERANCE);
}

//==================================================================================================

void MinimumFunction::GetBounds(MathUtils_Vector& theInfBound, MathUtils_Vector& theSupBound) const
{
  theInfBound.Init(-1.e9);
  theSupBound.Init(1.e9);
}

//==================================================================================================

bool MinimumFunction::IsSolution(const MathUtils_Vector& theSol, const double theTol)
{
  MathUtils_Vector aResidual(1, 4);
  Value(theSol, aResidual);
  return aResidual.Norm() <= theTol;
}

//==================================================================================================

//! Runs first section of a walking on two unit squares.
struct FirstSection
{
  bool             IsDone = false;          //!< result of PerformFirstSection()
  TopAbs_State     State1 = TopAbs_UNKNOWN; //!< state of first point in its domain
  TopAbs_State     State2 = TopAbs_UNKNOWN; //!< state of second point in its domain
  MathUtils_Vector Parameters; //!< start (u1, v1, u2, v2), replaced by a found solution

  FirstSection(MinimumFunction& theFunction);
};

//==================================================================================================

FirstSection::FirstSection(MinimumFunction& theFunction)
    : Parameters(1, 4)
{
  const occ::handle<GeomAdaptor_Surface> aSurface =
    new GeomAdaptor_Surface(new Geom_Plane(gp::XOY()), 0.0, 1.0, 0.0, 1.0);
  const occ::handle<Adaptor3d_TopolTool> aDomain1 = new Adaptor3d_TopolTool(aSurface);
  const occ::handle<Adaptor3d_TopolTool> aDomain2 = new Adaptor3d_TopolTool(aSurface);
  BRepBlend_Walking                      aWalking(aSurface, aSurface, aDomain1, aDomain2, nullptr);
  Parameters.Init(0.25);
  Parameters.ChangeAt(3) = 2.0;
  IsDone                 = aWalking.PerformFirstSection(theFunction,
                                        0.0,
                                        Parameters.ChangeArray1(),
                                        THE_TOLERANCE,
                                        THE_TOLERANCE,
                                        State1,
                                        State2);
}
} // namespace

//==================================================================================================

TEST(BRepBlend_WalkingTest, FirstSection_MinimumInsideTheDomains_IsRejected)
{
  MinimumFunction    aFunction(0.5, 0.5);
  const FirstSection aSection(aFunction);

  EXPECT_FALSE(aSection.IsDone);
  EXPECT_EQ(aSection.State1, TopAbs_UNKNOWN);
  EXPECT_EQ(aSection.State2, TopAbs_UNKNOWN);
  EXPECT_EQ(aSection.Parameters.At(0), 0.25);
}

//==================================================================================================

TEST(BRepBlend_WalkingTest, FirstSection_MinimumOutsideADomain_ReportsWhereItIs)
{
  // Caller continues on next face with these states and parameters.
  MinimumFunction    aFunction(0.5, 2.0);
  const FirstSection aSection(aFunction);

  EXPECT_FALSE(aSection.IsDone);
  EXPECT_EQ(aSection.State1, TopAbs_IN);
  EXPECT_EQ(aSection.State2, TopAbs_OUT);
  EXPECT_NEAR(aSection.Parameters.At(2), 2.0, THE_TOLERANCE);
}
