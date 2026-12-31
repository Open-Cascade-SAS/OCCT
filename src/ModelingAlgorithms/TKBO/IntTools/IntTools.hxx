// Created on: 2000-05-18
// Created by: Peter KURNEV
// Copyright (c) 2000-2014 OPEN CASCADE SAS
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

#ifndef _IntTools_HeaderFile
#define _IntTools_HeaderFile

#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>
#include <Standard_Macro.hxx>

class TopoDS_Edge;
class gp_Pnt;
class Geom_Curve;

//! Contains classes for intersection and classification purposes and accompanying classes.
class IntTools
{
public:
  DEFINE_STANDARD_ALLOC

  //! returns the length of the edge;
  Standard_EXPORT static double Length(const TopoDS_Edge& E);

  Standard_EXPORT static int Parameter(const gp_Pnt&                  P,
                                       const occ::handle<Geom_Curve>& Curve,
                                       double&                        aParm);
};

#endif // _IntTools_HeaderFile
