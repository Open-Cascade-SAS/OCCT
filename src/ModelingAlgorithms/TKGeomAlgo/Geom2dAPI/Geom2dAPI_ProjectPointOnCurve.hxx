// Created on: 1994-03-23
// Created by: Bruno DUMORTIER
// Copyright (c) 1994-1999 Matra Datavision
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

#ifndef _Geom2dAPI_ProjectPointOnCurve_HeaderFile
#define _Geom2dAPI_ProjectPointOnCurve_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>

#include <Standard_Integer.hxx>
#include <ExtremaPC2d_Solver.hxx>
#include <Geom2dAdaptor_Curve.hxx>
class gp_Pnt2d;
class Geom2d_Curve;

//! This class implements methods for computing all the orthogonal
//! projections of a 2D point onto a 2D curve.
class Geom2dAPI_ProjectPointOnCurve
{
public:
  DEFINE_STANDARD_ALLOC

  //! Constructs an empty projector algorithm. Use an Init
  //! function to define the point and the curve on which it is going to work.
  Standard_EXPORT Geom2dAPI_ProjectPointOnCurve();

  //! Create the projection of a point <P> on a curve
  //! <Curve>
  Standard_EXPORT Geom2dAPI_ProjectPointOnCurve(const gp_Pnt2d&                  P,
                                                const occ::handle<Geom2d_Curve>& Curve);

  //! Create the projection of a point <P> on a curve
  //! <Curve> limited by the two points of parameter Umin and Usup.
  //! Warning
  //! Use the function NbPoints to obtain the number of solutions. If
  //! projection fails, NbPoints returns 0.
  Standard_EXPORT Geom2dAPI_ProjectPointOnCurve(const gp_Pnt2d&                  P,
                                                const occ::handle<Geom2d_Curve>& Curve,
                                                const double                     Umin,
                                                const double                     Usup);

  //! Initializes this algorithm with the given arguments, and
  //! computes the orthogonal projections of a point <P> on a curve <Curve>
  Standard_EXPORT void Init(const gp_Pnt2d& P, const occ::handle<Geom2d_Curve>& Curve);

  //! Initializes this algorithm with the given arguments, and
  //! computes the orthogonal projections of the point P onto the portion
  //! of the curve Curve limited by the two points of parameter Umin and Usup.
  Standard_EXPORT void Init(const gp_Pnt2d&                  P,
                            const occ::handle<Geom2d_Curve>& Curve,
                            const double                     Umin,
                            const double                     Usup);

  //! return the number of of computed
  //! orthogonal projectionn points.
  Standard_EXPORT int NbPoints() const;
  Standard_EXPORT     operator int() const;

  //! Returns the orthogonal projection
  //! on the curve. Index is a number of a computed point.
  //! Exceptions
  //! Standard_OutOfRange if Index is not in the range [ 1,NbPoints ], where
  //! NbPoints is the number of solution points.
  Standard_EXPORT gp_Pnt2d Point(const int Index) const;

  //! Returns the parameter on the curve
  //! of a point which is the orthogonal projection. Index is a number of a
  //! computed projected point.
  //! Exceptions
  //! Standard_OutOfRange if Index is not in the range [ 1,NbPoints ], where
  //! NbPoints is the number of solution points.
  Standard_EXPORT double Parameter(const int Index) const;

  //! Returns the parameter on the curve
  //! of a point which is the orthogonal projection. Index is a number of a
  //! computed projected point.
  //! Exceptions
  //! Standard_OutOfRange if Index is not in the range [ 1,NbPoints ], where
  //! NbPoints is the number of solution points
  Standard_EXPORT void Parameter(const int Index, double& U) const;

  //! Computes the distance between the
  //! point and its computed orthogonal projection on the curve. Index is a
  //! number of computed projected point.
  //! Exceptions
  //! Standard_OutOfRange if Index is not in the range [ 1,NbPoints ], where
  //! NbPoints is the number of solution points.
  Standard_EXPORT double Distance(const int Index) const;

  //! Returns the nearest orthogonal projection of the point on the curve.
  //! Exceptions
  //! StdFail_NotDone if this algorithm fails.
  Standard_EXPORT gp_Pnt2d NearestPoint() const;
  Standard_EXPORT          operator gp_Pnt2d() const;

  //! Returns the parameter on the curve
  //! of the nearest orthogonal projection of the point.
  //! Exceptions
  //! StdFail_NotDone if this algorithm fails.
  Standard_EXPORT double LowerDistanceParameter() const;

  //! Computes the distance between the
  //! point and its nearest orthogonal projection on the curve.
  //! Exceptions
  //! StdFail_NotDone if this algorithm fails.
  Standard_EXPORT double LowerDistance() const;
  Standard_EXPORT        operator double() const;

  //! return the algorithmic object from Extrema
  //! @return result of last search, empty when there is none
  const ExtremaPC2d::Result& Extrema() const;

private:
  //! Returns a solution with points.
  const ExtremaPC2d::ExtremumResult& solution(const int theIndex) const;

  //! Selects the nearest of the found solutions.
  void setNearest();

  bool                       myIsDone;
  int                        myIndex;
  ExtremaPC2d_Solver         mySolver;           //!< Search, owns its result
  const ExtremaPC2d::Result* myResult = nullptr; //!< Result of the last search
  Geom2dAdaptor_Curve        myC;
};

#include <Geom2dAPI_ProjectPointOnCurve.lxx>

#endif // _Geom2dAPI_ProjectPointOnCurve_HeaderFile
