// Created on: 1992-10-14
// Created by: Christophe MARION
// Copyright (c) 1992-1999 Matra Datavision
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

#ifndef _HLRBRep_TheExactInterCSurf_HeaderFile
#define _HLRBRep_TheExactInterCSurf_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>

#include <Standard_Boolean.hxx>
#include <HLRBRep_TheCSFunctionOfInterCSurf.hxx>
class StdFail_NotDone;
class Standard_DomainError;
class HLRBRep_SurfaceTool;
class gp_Lin;
class HLRBRep_LineTool;
class HLRBRep_TheCSFunctionOfInterCSurf;
class gp_Pnt;

class HLRBRep_TheExactInterCSurf
{
public:
  DEFINE_STANDARD_ALLOC

  //! compute the solution point with the close point
  //! MarginCoef is the coefficient for extension of UV bounds.
  //! Ex., UFirst -= MarginCoef*(ULast-UFirst)
  Standard_EXPORT HLRBRep_TheExactInterCSurf(const double                             U,
                                             const double                             V,
                                             const double                             W,
                                             const HLRBRep_TheCSFunctionOfInterCSurf& F,
                                             const double                             TolTangency,
                                             const double MarginCoef = 0.0);

  //! initialize the parameters to compute the solution
  Standard_EXPORT HLRBRep_TheExactInterCSurf(const HLRBRep_TheCSFunctionOfInterCSurf& F,
                                             const double                             TolTangency);

  //! compute the solution
  //! Same object can be used for several starting points:
  //! @code
  //!   HLRBRep_TheExactInterCSurf anInter(aFunction, aTolTangency);
  //!   anInter.Perform(u, v, w, u0, u1, v0, v1, w0, w1);
  //! @endcode
  Standard_EXPORT void Perform(const double U,
                               const double V,
                               const double W,
                               const double u0,
                               const double u1,
                               const double v0,
                               const double v1,
                               const double w0,
                               const double w1);

  //! Returns TRUE if the creation completed without failure.
  Standard_EXPORT bool IsDone() const;

  Standard_EXPORT bool IsEmpty() const;

  //! returns the intersection point
  //! The exception NotDone is raised if IsDone is false.
  //! The exception DomainError is raised if IsEmpty is true.
  Standard_EXPORT const gp_Pnt& Point() const;

  Standard_EXPORT double ParameterOnCurve() const;

  Standard_EXPORT void ParameterOnSurface(double& U, double& V) const;

  //! return the math function which
  //! is used to compute the intersection
  Standard_EXPORT HLRBRep_TheCSFunctionOfInterCSurf& Function();

private:
  bool                              done;
  bool                              empty;
  HLRBRep_TheCSFunctionOfInterCSurf myFunction;
  double                            w;
  double                            u;
  double                            v;
  double                            tol;
};

#endif // _HLRBRep_TheExactInterCSurf_HeaderFile
