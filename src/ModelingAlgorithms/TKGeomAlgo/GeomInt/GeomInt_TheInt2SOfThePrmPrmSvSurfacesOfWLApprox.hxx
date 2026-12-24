// Created on: 1995-01-27
// Created by: Jacques GOUSSARD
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

#ifndef _GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox_HeaderFile
#define _GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox_HeaderFile

#include <Adaptor3d_Surface.hxx>
#include <IntSurf_PntOn2S.hxx>
#include <MathUtils_Config.hxx>
#include <gp_Dir.hxx>
#include <gp_Dir2d.hxx>
#include <GeomInt_TheFunctionOfTheInt2SOfThePrmPrmSvSurfacesOfWLApprox.hxx>
#include <NCollection_Array1.hxx>
#include <IntImp_ConstIsoparametric.hxx>

#include <cstdint>

class Adaptor3d_HSurfaceTool;
class GeomInt_TheFunctionOfTheInt2SOfThePrmPrmSvSurfacesOfWLApprox;
class IntSurf_PntOn2S;

class GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox
{
public:
  DEFINE_STANDARD_ALLOC

  //! compute solution point with close point, at most 15 solver steps for each isoparametric
  Standard_EXPORT GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox(
    const NCollection_Array1<double>&     Param,
    const occ::handle<Adaptor3d_Surface>& S1,
    const occ::handle<Adaptor3d_Surface>& S2,
    const double                          TolTangency);

  //! initialize the parameters to compute the solution point
  //! it 's possible to write to optimize:
  //! IntImp_Int2S inter(S1,S2,Func,TolTangency);
  //! while ...{
  //! Param(1)=...
  //! Param(2)=...
  //! param(3)=...
  //! inter.Perform(Param);
  //! }
  Standard_EXPORT GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox(
    const occ::handle<Adaptor3d_Surface>& S1,
    const occ::handle<Adaptor3d_Surface>& S2,
    const double                          TolTangency);

  //! returns the best constant isoparametric to find
  //! the next intersection's point +stores the solution
  //! point (the solution point is found with the close point
  //! to intersect the isoparametric with the other patch;
  //! the choice of the isoparametic is calculated)
  //! @param[in] theMaxIterations limit of number of solver steps for each isoparametric
  Standard_EXPORT IntImp_ConstIsoparametric
    Perform(const NCollection_Array1<double>& Param,
            const uint32_t                    theMaxIterations = MathUtils::Config().MaxIterations);

  //! returns the best constant isoparametric to find
  //! the next intersection's point +stores the solution
  //! point (the solution point is found with the close point
  //! to intersect the isoparametric with the other patch;
  //! the choice of the isoparametic is given by ChoixIso)
  //! @param[in] theMaxIterations limit of number of solver steps
  Standard_EXPORT IntImp_ConstIsoparametric
    Perform(const NCollection_Array1<double>& Param,
            const IntImp_ConstIsoparametric   ChoixIso,
            const uint32_t                    theMaxIterations = MathUtils::Config().MaxIterations);

  //! Returns TRUE if the creation completed without failure.
  bool IsDone() const;

  //! Returns TRUE when there is no solution to the problem.
  bool IsEmpty() const;

  //! Returns the intersection point.
  const IntSurf_PntOn2S& Point() const;

  //! Returns True if the surfaces are tangent at the
  //! intersection point.
  bool IsTangent() const;

  //! Returns the tangent at the intersection line.
  const gp_Dir& Direction() const;

  //! Returns the tangent at the intersection line in the
  //! parametric space of the first surface.
  const gp_Dir2d& DirectionOnS1() const;

  //! Returns the tangent at the intersection line in the
  //! parametric space of the second surface.
  const gp_Dir2d& DirectionOnS2() const;

  //! return the math function which
  //! is used to compute the intersection
  GeomInt_TheFunctionOfTheInt2SOfThePrmPrmSvSurfacesOfWLApprox& Function();

  //! return the intersection point which is
  //! enable for changing.
  IntSurf_PntOn2S& ChangePoint();

private:
  bool                                                         done;
  bool                                                         empty;
  IntSurf_PntOn2S                                              pint;
  bool                                                         tangent;
  gp_Dir                                                       d3d;
  gp_Dir2d                                                     d2d1;
  gp_Dir2d                                                     d2d2;
  GeomInt_TheFunctionOfTheInt2SOfThePrmPrmSvSurfacesOfWLApprox myZerParFunc;
  double                                                       tol;
  double                                                       ua0;
  double                                                       va0;
  double                                                       ua1;
  double                                                       va1;
  double                                                       ub0;
  double                                                       vb0;
  double                                                       ub1;
  double                                                       vb1;
  double                                                       ures1;
  double                                                       ures2;
  double                                                       vres1;
  double                                                       vres2;
};

#define ThePSurface occ::handle<Adaptor3d_Surface>
#define ThePSurface_hxx <Adaptor3d_Surface.hxx>
#define ThePSurfaceTool Adaptor3d_HSurfaceTool
#define ThePSurfaceTool_hxx <Adaptor3d_HSurfaceTool.hxx>
#define IntImp_TheFunction GeomInt_TheFunctionOfTheInt2SOfThePrmPrmSvSurfacesOfWLApprox
#define IntImp_TheFunction_hxx <GeomInt_TheFunctionOfTheInt2SOfThePrmPrmSvSurfacesOfWLApprox.hxx>
#define IntImp_Int2S GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox
#define IntImp_Int2S_hxx <GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox.hxx>

#include <IntImp_Int2S.lxx>

#undef ThePSurface
#undef ThePSurface_hxx
#undef ThePSurfaceTool
#undef ThePSurfaceTool_hxx
#undef IntImp_TheFunction
#undef IntImp_TheFunction_hxx
#undef IntImp_Int2S
#undef IntImp_Int2S_hxx

#endif // _GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox_HeaderFile
