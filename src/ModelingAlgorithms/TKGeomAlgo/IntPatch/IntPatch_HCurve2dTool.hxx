// Created on: 1995-07-17
// Created by: Laurent BUCHARD
// Copyright (c) 1995-1999 Matra Datavision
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

#ifndef _IntPatch_HCurve2dTool_HeaderFile
#define _IntPatch_HCurve2dTool_HeaderFile

#include <Adaptor2d_Curve2d.hxx>
#include <Standard_DefineAlloc.hxx>

//! Access to 2d curve adaptor for template of curve and surface intersection.
class IntPatch_HCurve2dTool
{
public:
  DEFINE_STANDARD_ALLOC

  static double FirstParameter(const occ::handle<Adaptor2d_Curve2d>& theCurve)
  {
    return theCurve->FirstParameter();
  }

  static double LastParameter(const occ::handle<Adaptor2d_Curve2d>& theCurve)
  {
    return theCurve->LastParameter();
  }

  //! Returns parametric resolution for given space resolution.
  static double Resolution(const occ::handle<Adaptor2d_Curve2d>& theCurve, const double theR3d)
  {
    return theCurve->Resolution(theR3d);
  }
};

#endif // _IntPatch_HCurve2dTool_HeaderFile
