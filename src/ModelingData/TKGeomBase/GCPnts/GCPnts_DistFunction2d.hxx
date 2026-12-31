// Copyright (c) 2014-2014 OPEN CASCADE SAS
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

#ifndef _GCPnts_DistFunction2d_HeaderFile
#define _GCPnts_DistFunction2d_HeaderFile

#include <gp_Lin2d.hxx>
#include <Adaptor2d_Curve2d.hxx>

//! Class to define function, which calculates square distance between point on curve
//! C(u), U1 <= u <= U2 and line passing through points C(U1) and C(U2)
//! This function is used in any minimisation algorithm to define maximal deviation between curve
//! and line, which required one variable function without derivative (for ex. MathOpt::Brent)
class GCPnts_DistFunction2d
{
public:
  Standard_EXPORT GCPnts_DistFunction2d(const Adaptor2d_Curve2d& theCurve,
                                        const double             U1,
                                        const double             U2);

  Standard_EXPORT bool Value(const double X, double& F);

private:
  GCPnts_DistFunction2d& operator=(const GCPnts_DistFunction2d& theOther);

  const Adaptor2d_Curve2d& myCurve;
  gp_Lin2d                 myLin;
  double                   myU1;
  double                   myU2;
};

#endif // _GCPnts_DistFunction2d_HeaderFile
