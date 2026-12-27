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

#ifndef _BRepExtrema_ExtPC_HeaderFile
#define _BRepExtrema_ExtPC_HeaderFile

#include <ExtremaPC_Solver.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_OutOfRange.hxx>
#include <StdFail_NotDone.hxx>

class TopoDS_Vertex;
class TopoDS_Edge;

class BRepExtrema_ExtPC
{
public:
  DEFINE_STANDARD_ALLOC

  BRepExtrema_ExtPC() = default;

  //! It calculates all the distances.
  Standard_EXPORT BRepExtrema_ExtPC(const TopoDS_Vertex& V, const TopoDS_Edge& E);

  Standard_EXPORT void Initialize(const TopoDS_Edge& E);
  //! An exception is raised if the fields have not been initialized.
  Standard_EXPORT void Perform(const TopoDS_Vertex& V);

  //! True if the distances are found.
  bool IsDone() const
  {
    return myResult != nullptr && (myResult->IsDone() || myResult->IsInfinite());
  }

  //! Returns the number of extremum distances.
  //! Raises StdFail_NotDone if IsDone() is false.
  //! @return number of extrema
  int NbExt() const
  {
    if (!IsDone())
    {
      throw StdFail_NotDone("BRepExtrema_ExtPC: not done");
    }
    return static_cast<int>(myResult->NbExt());
  }

  //! Returns True if the <N>th extremum distance is a minimum.
  bool IsMin(const int N) const { return extremum(N).IsMinimum; }

  //! Returns the value of the <N>th extremum square distance.
  double SquareDistance(const int N) const { return extremum(N).SquareDistance; }

  //! Returns the parameter on the edge of the <N>th extremum distance.
  double Parameter(const int N) const { return extremum(N).Parameter; }

  //! Returns the Point of the <N>th extremum distance.
  gp_Pnt Point(const int N) const { return extremum(N).Point; }

  //! if the curve is a trimmed curve,
  //! dist1 is a square distance between <P> and the point
  //! of parameter FirstParameter <pnt1> and
  //! dist2 is a square distance between <P> and the point
  //! of parameter LastParameter <pnt2>.
  void TrimmedSquareDistances(double& dist1, double& dist2, gp_Pnt& pnt1, gp_Pnt& pnt2) const
  {
    dist1 = mySquareDistances[0];
    dist2 = mySquareDistances[1];
    pnt1  = myEnds[0];
    pnt2  = myEnds[1];
  }

private:
  //! Returns the <N>th solution, raises if there is no such solution.
  const ExtremaPC::ExtremumResult& extremum(const int N) const
  {
    if (N < 1 || N > NbExt())
    {
      throw Standard_OutOfRange("BRepExtrema_ExtPC: no solution with this index");
    }
    return (*myResult)[N - 1];
  }

private:
  ExtremaPC_Solver         mySolver;                          //!< Search on the edge
  const ExtremaPC::Result* myResult = nullptr;                //!< Result of the last search
  gp_Pnt                   myEnds[2];                         //!< Ends of the edge
  double                   mySquareDistances[2] = {0.0, 0.0}; //!< Distances from the vertex to ends
  occ::handle<BRepAdaptor_Curve> myHC;
};

#endif
