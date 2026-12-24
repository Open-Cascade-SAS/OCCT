// Created by: Julia GERASIMOVA
// Copyright (c) 2015 OPEN CASCADE SAS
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

#ifndef _BlendFunc_ConstThroatWithPenetrationInv_HeaderFile
#define _BlendFunc_ConstThroatWithPenetrationInv_HeaderFile

#include <Adaptor3d_Surface.hxx>
#include <BlendFunc_ConstThroatInv.hxx>
#include <MathUtils_Vector.hxx>

class MathUtils_Matrix;

//! Class for a function used to compute a ConstThroatWithPenetration chamfer
//! on a surface's boundary
class BlendFunc_ConstThroatWithPenetrationInv : public BlendFunc_ConstThroatInv
{
public:
  DEFINE_STANDARD_ALLOC

  Standard_EXPORT BlendFunc_ConstThroatWithPenetrationInv(const occ::handle<Adaptor3d_Surface>& S1,
                                                          const occ::handle<Adaptor3d_Surface>& S2,
                                                          const occ::handle<Adaptor3d_Curve>&   C);

  Standard_EXPORT bool IsSolution(const MathUtils_Vector& Sol, const double Tol) override;

protected:
  //! Fills values from current points on surfaces.
  Standard_EXPORT void fillValues(MathUtils_Vector& F) const override;

  //! Fills derivatives from current points on surfaces and their tangents.
  Standard_EXPORT void fillDerivatives(const gp_Vec2d&   theTangent2d,
                                       const gp_Vec&     theDNPlan,
                                       MathUtils_Matrix& D) const override;
};

#endif // _BlendFunc_ConstThroatWithPenetrationInv_HeaderFile
