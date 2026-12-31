// Created on: 1996-01-09
// Created by: Laurent PAINNOT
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

#include <Adaptor3d_Surface.hxx>
#include <Extrema_FuncExtCS.hxx>
#include <gp_Vec.hxx>
#include <MathUtils_Matrix.hxx>
#include <Standard_TypeMismatch.hxx>

/*-----------------------------------------------------------------------------
 Fonction permettant de rechercher une distance extremale entre une courbe C
et une surface S.
 Cette classe est utilisee par les algorithmes de recherche de zeros.
{ F1(t,u,v) = (C(t)-S(u,v)).Dtc(t) }
{ F2(t,u,v) = (C(t)-S(u,v)).Dus(u,v) }
{ F3(t,u,v) = (C(t)-S(u,v)).Dvs(u,v) }
{ Dtf1(t,u,v) = Dtc(t).Dtc(t)+(C(t)-S(u,v)).Dttc(t)
              = ||Dtc(t)||**2+(C(t)-S(u,v)).Dttc(t) }
{ Duf1(t,u,v) = -Dus(u,v).Dtc(t) }
{ Dvf1(t,u,v) = -Dvs(u,v).Dtc(t) }
{ Dtf2(t,u,v) = Dtc(t).Dus(u,v) }
{ Duf2(t,u,v) = -Dus(u,v).Dus(u,v)+(C(t)-S(u,v)).Duus(u,v)
              = -||Dus(u,v)||**2+(C(t)-S(u,v)).Duus(u,v) }
{ Dvf2(t,u,v) = -Dvs(u,v).Dus(u,v)+(C(t)-S(u,v)).Duvs(u,v) }
{ Dtf3(t,u,v) = Dtc(t).Dvs(u,v) }
{ Duf3(t,u,v) = -Dus(u,v).Dvs(u,v)+(C(t)-S(u,v)).Duvs(u,v) }
{ Dvf3(t,u,v) = -Dvs(u,v).Dvs(u,v)+(C(t)-S(u,v)).Dvvs(u,v) }
----------------------------------------------------------------------------*/
//=================================================================================================

Extrema_FuncExtCS::Extrema_FuncExtCS()
    : myC(nullptr),
      myS(nullptr),
      myt(0.0),
      myU(0.0),
      myV(0.0)
{
  myCinit = false;
  mySinit = false;
}

//=================================================================================================

Extrema_FuncExtCS::Extrema_FuncExtCS(const Adaptor3d_Curve& C, const Adaptor3d_Surface& S)
{
  Initialize(C, S);
}

//=================================================================================================

void Extrema_FuncExtCS::Initialize(const Adaptor3d_Curve& C, const Adaptor3d_Surface& S)
{
  myC     = &C;
  myS     = &S;
  myCinit = true;
  mySinit = true;
}

//=================================================================================================

int Extrema_FuncExtCS::NbVariables() const
{
  return (3);
}

//=================================================================================================

int Extrema_FuncExtCS::NbEquations() const
{
  return (3);
}

//=================================================================================================

bool Extrema_FuncExtCS::Value(const MathUtils_Vector& UV, MathUtils_Vector& F)
{
  if (!myCinit || !mySinit)
  {
    throw Standard_TypeMismatch();
  }

  myt = UV.At(0);
  myU = UV.At(1);
  myV = UV.At(2);

  //  gp_Vec Dtc, Dttc;
  gp_Vec Dtc;
  ///  gp_Vec Dus, Dvs, Duvs, Duus, Dvvs;
  gp_Vec Dus, Dvs;
  myC->D1(myt, myP1, Dtc);
  myS->D1(myU, myV, myP2, Dus, Dvs);

  gp_Vec P1P2(myP2, myP1);

  F.ChangeAt(0) = P1P2.Dot(Dtc);
  F.ChangeAt(1) = P1P2.Dot(Dus);
  F.ChangeAt(2) = P1P2.Dot(Dvs);

  return true;
}

//=================================================================================================

bool Extrema_FuncExtCS::Values(const MathUtils_Vector& UV,
                               MathUtils_Vector&       F,
                               MathUtils_Matrix&       Df)
{
  if (!myCinit || !mySinit)
  {
    throw Standard_TypeMismatch();
  }

  myt = UV.At(0);
  myU = UV.At(1);
  myV = UV.At(2);

  gp_Vec Dtc, Dttc;
  gp_Vec Dus, Dvs, Duvs, Duus, Dvvs;
  myC->D2(myt, myP1, Dtc, Dttc);
  myS->D2(myU, myV, myP2, Dus, Dvs, Duus, Dvvs, Duvs);

  gp_Vec P1P2(myP2, myP1);

  F.ChangeAt(0) = P1P2.Dot(Dtc);
  F.ChangeAt(1) = P1P2.Dot(Dus);
  F.ChangeAt(2) = P1P2.Dot(Dvs);

  Df.ChangeAt(0, 0) = Dtc.SquareMagnitude() + P1P2.Dot(Dttc);
  Df.ChangeAt(0, 1) = -Dus.Dot(Dtc);
  Df.ChangeAt(0, 2) = -Dvs.Dot(Dtc);

  Df.ChangeAt(1, 0) = -Df.At(0, 1); // Dtc.Dot(Dus);
  Df.ChangeAt(1, 1) = -Dus.SquareMagnitude() + P1P2.Dot(Duus);
  Df.ChangeAt(1, 2) = -Dvs.Dot(Dus) + P1P2.Dot(Duvs);

  Df.ChangeAt(2, 0) = -Df.At(0, 2); // Dtc.Dot(Dvs);
  Df.ChangeAt(2, 1) = Df.At(1, 2);  // -Dus.Dot(Dvs)+P1P2.Dot(Duvs);
  Df.ChangeAt(2, 2) = -Dvs.SquareMagnitude() + P1P2.Dot(Dvvs);

  return true;
}
