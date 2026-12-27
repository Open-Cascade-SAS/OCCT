// Created on: 1994-03-18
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

#ifndef _GeomAPI_ExtremaCurveCurve_HeaderFile
#define _GeomAPI_ExtremaCurveCurve_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>

#include <Standard_Integer.hxx>
#include <ExtremaCC_Solver.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <gp_Pnt.hxx>
class Geom_Curve;

//! Describes functions for computing all the extrema
//! between two 3D curves.
//! An ExtremaCurveCurve algorithm minimizes or
//! maximizes the distance between a point on the first
//! curve and a point on the second curve. Thus, it
//! computes start and end points of perpendiculars
//! common to the two curves (an intersection point is
//! not an extremum unless the two curves are tangential at this point).
//! Solutions consist of pairs of points, and an extremum
//! is considered to be a segment joining the two points of a solution.
//! An ExtremaCurveCurve object provides a framework for:
//! -   defining the construction of the extrema,
//! -   implementing the construction algorithm, and
//! -   consulting the results.
//! Warning
//! In some cases, the nearest points between two
//! curves do not correspond to one of the computed
//! extrema. Instead, they may be given by:
//! -   a limit point of one curve and one of the following:
//! -   its orthogonal projection on the other curve,
//! -   a limit point of the other curve; or
//! -   an intersection point between the two curves.
class GeomAPI_ExtremaCurveCurve
{
public:
  DEFINE_STANDARD_ALLOC

  //! Constructs an empty algorithm for computing
  //! extrema between two curves. Use an Init function
  //! to define the curves on which it is going to work.
  Standard_EXPORT GeomAPI_ExtremaCurveCurve();

  //! Computes the extrema between the curves C1 and C2.
  Standard_EXPORT GeomAPI_ExtremaCurveCurve(const occ::handle<Geom_Curve>& C1,
                                            const occ::handle<Geom_Curve>& C2);

  //! Computes the portion of the curve C1 limited by the two
  //! points of parameter (U1min,U1max), and
  //! -   the portion of the curve C2 limited by the two
  //! points of parameter (U2min,U2max).
  //! Warning
  //! Use the function NbExtrema to obtain the number
  //! of solutions. If this algorithm fails, NbExtrema returns 0.
  Standard_EXPORT GeomAPI_ExtremaCurveCurve(const occ::handle<Geom_Curve>& C1,
                                            const occ::handle<Geom_Curve>& C2,
                                            const double                   U1min,
                                            const double                   U1max,
                                            const double                   U2min,
                                            const double                   U2max);

  //! Initializes this algorithm with the given arguments
  //! and computes the extrema between the curves C1 and C2
  Standard_EXPORT void Init(const occ::handle<Geom_Curve>& C1, const occ::handle<Geom_Curve>& C2);

  //! Initializes this algorithm with the given arguments
  //! and computes the extrema between :
  //! -   the portion of the curve C1 limited by the two
  //! points of parameter (U1min,U1max), and
  //! -   the portion of the curve C2 limited by the two
  //! points of parameter (U2min,U2max).
  //! Warning
  //! Use the function NbExtrema to obtain the number
  //! of solutions. If this algorithm fails, NbExtrema returns 0.
  Standard_EXPORT void Init(const occ::handle<Geom_Curve>& C1,
                            const occ::handle<Geom_Curve>& C2,
                            const double                   U1min,
                            const double                   U1max,
                            const double                   U2min,
                            const double                   U2max);

  //! Returns the number of extrema computed by this algorithm.
  //! Note: if this algorithm fails, NbExtrema returns 0.
  //! For parallel curves (see IsParallel()) each extremum is one representative pair of points.
  Standard_EXPORT int NbExtrema() const;
  Standard_EXPORT     operator int() const;

  //! Returns the points P1 on the first curve and P2 on
  //! the second curve, which are the ends of the
  //! extremum of index Index computed by this algorithm.
  //! Exceptions
  //! Standard_OutOfRange if Index is not in the range [
  //! 1,NbExtrema ], where NbExtrema is the
  //! number of extrema computed by this algorithm.
  Standard_EXPORT void Points(const int Index, gp_Pnt& P1, gp_Pnt& P2) const;

  //! Returns the parameters U1 of the point on the first
  //! curve and U2 of the point on the second curve, which
  //! are the ends of the extremum of index Index computed by this algorithm.
  //! Exceptions
  //! Standard_OutOfRange if Index is not in the range [
  //! 1,NbExtrema ], where NbExtrema is the
  //! number of extrema computed by this algorithm.
  Standard_EXPORT void Parameters(const int Index, double& U1, double& U2) const;

  //! Computes the distance between the end points of the
  //! extremum of index Index computed by this algorithm.
  //! Exceptions
  //! Standard_OutOfRange if Index is not in the range [
  //! 1,NbExtrema ], where NbExtrema is the
  //! number of extrema computed by this algorithm.
  Standard_EXPORT double Distance(const int Index) const;

  //! Returns True if the two curves are parallel.
  bool IsParallel() const { return myResult != nullptr && myResult->IsInfinite(); }

  //! Returns the points P1 on the first curve and P2 on
  //! the second curve, which are the ends of the shortest
  //! extremum computed by this algorithm.
  //! Exceptions StdFail_NotDone if this algorithm fails.
  Standard_EXPORT void NearestPoints(gp_Pnt& P1, gp_Pnt& P2) const;

  //! Returns the parameters U1 of the point on the first
  //! curve and U2 of the point on the second curve, which
  //! are the ends of the shortest extremum computed by this algorithm.
  //! Exceptions StdFail_NotDone if this algorithm fails.
  Standard_EXPORT void LowerDistanceParameters(double& U1, double& U2) const;

  //! Computes the distance between the end points of the
  //! shortest extremum computed by this algorithm.
  //! Exceptions StdFail_NotDone if this algorithm fails.
  Standard_EXPORT double LowerDistance() const;
  Standard_EXPORT        operator double() const;

  //! return the algorithmic object from Extrema
  //! @return result of last search, empty when there is none
  const ExtremaCC::Result& Extrema() const;

  //! set in <P1> and <P2> the couple solution points
  //! such a the distance [P1,P2] is the minimum. taking in account
  //! extremity points of curves.
  Standard_EXPORT bool TotalNearestPoints(gp_Pnt& P1, gp_Pnt& P2);

  //! set in <U1> and <U2> the parameters of the couple
  //! solution points which represents the total nearest
  //! solution.
  Standard_EXPORT bool TotalLowerDistanceParameters(double& U1, double& U2);

  //! return the distance of the total nearest couple solution
  //! point.
  //! if <myExtCC> is not done
  Standard_EXPORT double TotalLowerDistance();

private:
  //! Returns a solution with points.
  const ExtremaCC::ExtremumResult& solution(const int theIndex) const;

  //! Returns square distance of a solution.
  double squareDistance(const int theIndex) const;

  //! Searches extrema between the loaded curves.
  void prepare(const ExtremaCC::Domain2D& theDomain);

  //! Selects the nearest of the found solutions.
  void setSolutions(const ExtremaCC::Result& theResult);

  Standard_EXPORT void TotalPerform();

  bool                     myIsDone;
  int                      myIndex;
  ExtremaCC_Solver         mySolver;           //!< Search, owns its result
  const ExtremaCC::Result* myResult = nullptr; //!< Result of the last search
  int                      myNbExt  = 0; //!< Number of solutions, 1 for a distance without points
  ExtremaCC::Domain2D      myDomain;     //!< Searched ranges of the curves
  GeomAdaptor_Curve        myC1;
  GeomAdaptor_Curve        myC2;
  bool                     myTotalExt;
  bool                     myIsInfinite;
  double                   myTotalDist;
  gp_Pnt                   myTotalPoints[2];
  double                   myTotalPars[2];
};

#include <GeomAPI_ExtremaCurveCurve.lxx>

#endif // _GeomAPI_ExtremaCurveCurve_HeaderFile
