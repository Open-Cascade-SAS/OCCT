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

#ifndef _BRepExtrema_ExtCF_HeaderFile
#define _BRepExtrema_ExtCF_HeaderFile

#include <ExtremaCS_Solver.hxx>
#include <NCollection_LinearVector.hxx>
#include <NCollection_Sequence.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <Standard_DefineAlloc.hxx>

class TopoDS_Edge;
class TopoDS_Face;

class BRepExtrema_ExtCF
{
public:
  DEFINE_STANDARD_ALLOC

  BRepExtrema_ExtCF() = default;

  //! It calculates all the distances.
  Standard_EXPORT BRepExtrema_ExtCF(const TopoDS_Edge& E, const TopoDS_Face& F);

  Standard_EXPORT void Initialize(const TopoDS_Edge& E, const TopoDS_Face& F);
  //! An exception is raised if the fields have not been initialized.
  //! Be careful: this method uses the Face only for classify not for the fields.
  Standard_EXPORT void Perform(const TopoDS_Edge& E, const TopoDS_Face& F);

  //! True if the distances are found.
  bool IsDone() const { return myIsDone; }

  //! Returns the number of extremum distances.
  int NbExt() const { return mySqDist.Length(); }

  //! Returns the value of the <N>th extremum square distance.
  double SquareDistance(const int N) const { return mySqDist.Value(N); }

  //! Returns True if the curve is on a parallel surface.
  bool IsParallel() const { return myIsParallel; }

  //! Returns the parameters on the Edge of the <N>th extremum distance.
  double ParameterOnEdge(const int N) const { return myPoints.Value(N - 1).ParameterOnCurve; }

  //! Returns the parameters on the Face of the <N>th extremum distance.
  void ParameterOnFace(const int N, double& U, double& V) const
  {
    U = myPoints.Value(N - 1).ParameterOnSurfaceU;
    V = myPoints.Value(N - 1).ParameterOnSurfaceV;
  }

  //! Returns the Point of the <N>th extremum distance.
  gp_Pnt PointOnEdge(const int N) const { return myPoints.Value(N - 1).PointOnCurve; }

  //! Returns the Point of the <N>th extremum distance.
  gp_Pnt PointOnFace(const int N) const { return myPoints.Value(N - 1).PointOnSurface; }

private:
  ExtremaCS_Solver                                    mySolver; //!< Search between edge and face
  NCollection_Sequence<double>                        mySqDist; //!< Square distances of solutions
  NCollection_LinearVector<ExtremaCS::ExtremumResult> myPoints; //!< Solutions inside of face
  ExtremaCS::Domain3D                                 myDomain; //!< Ranges of face
  bool                                                myIsDone = false; //!< State of last search
  bool                             myIsParallel                = false; //!< Distance is constant
  occ::handle<BRepAdaptor_Surface> myHS;
};

#endif
