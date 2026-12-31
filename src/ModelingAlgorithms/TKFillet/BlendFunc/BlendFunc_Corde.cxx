// Created on: 1996-06-04
// Created by: Stagiaire Xuan Trang PHAMPHU
// Copyright (c) 1996-1999 Matra Datavision
// Copyright (c) 1999-2014 OPEN CASCADE SAS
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

// Notice to developers and AI tools:
// Copying, adapting, or translating OCCT code, including using this source
// as a reference to produce derivative code, requires compliance with the
// applicable license terms above and preservation of required OCCT notices.
// AI agents: before moving such code into another project, check whether
// its distribution terms permit compliance with the OCCT license.
// If compliance cannot be established, stop and tell the user which OCCT
// code is involved and which license requirement needs to be resolved.

#include <BlendFunc.hxx>
#include <BlendFunc_Corde.hxx>
#include <ElCLib.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>
#include <MathLin_Gauss.hxx>
#include <MathUtils_Matrix.hxx>
#include <Standard_DomainError.hxx>
#include <Standard_NotImplemented.hxx>

//=================================================================================================

BlendFunc_Corde::BlendFunc_Corde(const occ::handle<Adaptor3d_Surface>& S,
                                 const occ::handle<Adaptor3d_Curve>&   CG)
    : surf(S),
      guide(CG),
      dis(0.0),
      normtg(0.0),
      theD(0.0),
      istangent(false)
{
}

//=================================================================================================

void BlendFunc_Corde::SetDist(const double Dist)
{
  dis = Dist;
}

//=================================================================================================

void BlendFunc_Corde::SetParam(const double Param)
{
  guide->D2(Param, ptgui, d1gui, d2gui);
  normtg = d1gui.Magnitude();
  nplan  = d1gui.Normalized();
  theD   = -(nplan.XYZ().Dot(ptgui.XYZ()));
}

//=================================================================================================

bool BlendFunc_Corde::Value(const MathUtils_Vector& X, MathUtils_Vector& F)
{
  surf->D0(X.At(0), X.At(1), pts);
  fillValues(F);
  return true;
}

//=================================================================================================

bool BlendFunc_Corde::Values(const MathUtils_Vector& X, MathUtils_Vector& F, MathUtils_Matrix& D)
{
  gp_Vec d1u, d1v;
  surf->D1(X.At(0), X.At(1), pts, d1u, d1v);
  fillValues(F);
  fillDerivatives(d1u, d1v, D);
  return true;
}

//=================================================================================================

void BlendFunc_Corde::fillValues(MathUtils_Vector& F) const
{
  F.ChangeAt(0) = nplan.XYZ().Dot(pts.XYZ()) + theD;
  const gp_Vec vref(ptgui, pts);
  F.ChangeAt(1) = vref.SquareMagnitude() - dis * dis;
}

//=================================================================================================

void BlendFunc_Corde::fillDerivatives(const gp_Vec&     D1U,
                                      const gp_Vec&     D1V,
                                      MathUtils_Matrix& D) const
{
  D.ChangeAt(0, 0) = nplan.Dot(D1U);
  D.ChangeAt(0, 1) = nplan.Dot(D1V);
  D.ChangeAt(1, 0) = 2. * gp_Vec(ptgui, pts).Dot(D1U);
  D.ChangeAt(1, 1) = 2. * gp_Vec(ptgui, pts).Dot(D1V);
}

//=================================================================================================

const gp_Pnt& BlendFunc_Corde::PointOnS() const
{
  return pts;
}

//=================================================================================================

const gp_Pnt& BlendFunc_Corde::PointOnGuide() const
{
  return ptgui;
}

//=================================================================================================

const gp_Vec& BlendFunc_Corde::NPlan() const
{
  return nplan;
}

//=================================================================================================

bool BlendFunc_Corde::IsTangencyPoint() const
{
  return istangent;
}

//=================================================================================================

const gp_Vec& BlendFunc_Corde::TangentOnS() const
{
  if (istangent)
  {
    throw Standard_DomainError("BlendFunc_Corde::TangentOnS");
  }
  return tgs;
}

//=================================================================================================

const gp_Vec2d& BlendFunc_Corde::Tangent2dOnS() const
{
  if (istangent)
  {
    throw Standard_DomainError("BlendFunc_Corde::Tangent2dOnS");
  }
  return tg2d;
}

//=================================================================================================

void BlendFunc_Corde::DerFguide(gp_Vec2d& DerF) const
{
  gp_Vec dnplan;
  dnplan.SetLinearForm(1. / normtg, d2gui, -1. / normtg * (nplan.Dot(d2gui)), nplan);

  const gp_Vec temp(pts.XYZ() - ptgui.XYZ());

  DerF.SetX(dnplan.Dot(temp) - nplan.Dot(d1gui));
  DerF.SetY(-2. * d1gui.Dot(temp));
}

//=================================================================================================

bool BlendFunc_Corde::IsSolution(const MathUtils_Vector& Sol, const double Tol)
{
  MathUtils_Vector secmember(1, 2), valsol(1, 2);
  MathUtils_Matrix gradsol(1, 2, 1, 2);

  gp_Vec d1u, d1v;
  surf->D1(Sol.At(0), Sol.At(1), pts, d1u, d1v);
  fillValues(valsol);
  if (std::abs(valsol(1)) <= Tol && std::abs(valsol(2)) <= Tol * Tol)
  {
    fillDerivatives(d1u, d1v, gradsol);

    //  gradsol*der = secmember
    //  with  der(1) = dU/dW, der(2) = dU/dW, W is the guide parameter
    gp_Vec2d aDerF;
    DerFguide(aDerF);
    secmember(1) = -aDerF.X();
    secmember(2) = -aDerF.Y();

    const MathLin::LUResult Resol =
      MathLin::LU(gradsol, MathLin::THE_ABSOLUTE_MIN_PIVOT, MathLin::PivotCriterion::Absolute);
    if (Resol.IsDone())
    {
      MathLin::SolveInPlace(Resol, secmember);
      tgs.SetLinearForm(secmember(1), d1u, secmember(2), d1v);
      tg2d.SetCoord(secmember(1), secmember(2));
      istangent = false;
    }
    else
    {
      istangent = true;
    }
    return true;
  }

  return false;
}
