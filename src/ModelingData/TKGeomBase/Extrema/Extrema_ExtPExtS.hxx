// Created on: 1999-09-16
// Created by: Edward AGAPOV
// Copyright (c) 1999 Matra Datavision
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

#ifndef _Extrema_ExtPExtS_HeaderFile
#define _Extrema_ExtPExtS_HeaderFile

#include <Extrema_ExtPC.hxx>
#include <Extrema_GenExtPS.hxx>
#include <NCollection_LocalArray.hxx>
#include <Extrema_FuncPSNorm.hxx>
#include <Extrema_POnSurf.hxx>
#include <GeomAdaptor_SurfaceOfLinearExtrusion.hxx>
#include <gp_Ax2.hxx>
#include <gp_Vec.hxx>

//! Computes stationary distance extrema between a point and a linear extrusion surface.
class Extrema_ExtPExtS : public Standard_Transient
{

public:
  Standard_EXPORT Extrema_ExtPExtS();

  //! It calculates all the distances between a point
  //! from gp and a Surface.
  Standard_EXPORT Extrema_ExtPExtS(const gp_Pnt&                                            P,
                                   const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion>& S,
                                   const double                                             Umin,
                                   const double                                             Usup,
                                   const double                                             Vmin,
                                   const double                                             Vsup,
                                   const double                                             TolU,
                                   const double                                             TolV);

  //! It calculates all the distances between a point
  //! from gp and a Surface.
  Standard_EXPORT Extrema_ExtPExtS(const gp_Pnt&                                            P,
                                   const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion>& S,
                                   const double                                             TolU,
                                   const double                                             TolV);

  //! Initializes the fields of the algorithm.
  Standard_EXPORT void Initialize(const occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion>& S,
                                  const double                                             Uinf,
                                  const double                                             Usup,
                                  const double                                             Vinf,
                                  const double                                             Vsup,
                                  const double                                             TolU,
                                  const double                                             TolV);

  //! Computes the extrema for P, replacing previous results.
  Standard_EXPORT void Perform(const gp_Pnt& P);

  //! Returns True if the distances are found.
  Standard_EXPORT bool IsDone() const;

  //! Returns the number of extremum distances.
  Standard_EXPORT int NbExt() const;

  //! Returns the value of the Nth resulting square distance.
  Standard_EXPORT double SquareDistance(const int N) const;

  //! Returns the Nth point. The reference is valid until Initialize or Perform.
  Standard_EXPORT const Extrema_POnSurf& Point(const int N) const;

  DEFINE_STANDARD_RTTIEXT(Extrema_ExtPExtS, Standard_Transient)

private:
  //! One stationary surface point and its squared distance to the query.
  struct Result
  {
    Extrema_POnSurf Point;                //!< Surface parameters and evaluated point.
    double          SquareDistance = 0.0; //!< Squared distance to the query point.
  };

  //! Returns true if the point differs from all results already accepted.
  bool isOriginalPoint(const gp_Pnt& thePoint) const;

  Standard_EXPORT void MakePreciser(double&       U,
                                    const gp_Pnt& P,
                                    const bool    isMin,
                                    const gp_Ax2& OrtogSection) const;

  double                                            myuinf;
  double                                            myusup;
  double                                            mytolu;
  double                                            myvinf;
  double                                            myvsup;
  double                                            mytolv;
  Extrema_FuncPSNorm                                myF;
  occ::handle<Adaptor3d_Curve>                      myC;
  occ::handle<GeomAdaptor_SurfaceOfLinearExtrusion> myS;
  gp_Vec                                            myDirection;
  gp_Ax2                                            myPosition;
  Extrema_GenExtPS                                  myExtPS;
  NCollection_LocalArray<Result, 4> myResults{4}; //!< Results with inline storage for conics.
  Extrema_ExtPC myExtPC;          //!< Extrema on a section normal to the extrusion direction.
  bool myIsPlanarSection = false; //!< Section poles lie in a plane normal to the direction.
  bool myIsAnalyticallyComputable;
  bool myDone;
  int  myNbExt;
};

#endif // _Extrema_ExtPExtS_HeaderFile
