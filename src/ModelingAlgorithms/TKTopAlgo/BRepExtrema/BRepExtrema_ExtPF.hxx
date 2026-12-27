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

#ifndef _BRepExtrema_ExtPF_HeaderFile
#define _BRepExtrema_ExtPF_HeaderFile

#include <ExtremaPS_Solver.hxx>
#include <NCollection_LinearVector.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <Extrema_ExtFlag.hxx>
#include <Extrema_ExtAlgo.hxx>

class TopoDS_Vertex;
class TopoDS_Face;

class BRepExtrema_ExtPF
{
public:
  DEFINE_STANDARD_ALLOC

  BRepExtrema_ExtPF() = default;

  //! It calculates all the distances.
  Standard_EXPORT BRepExtrema_ExtPF(const TopoDS_Vertex&  TheVertex,
                                    const TopoDS_Face&    TheFace,
                                    const Extrema_ExtFlag TheFlag = Extrema_ExtFlag_MINMAX,
                                    const Extrema_ExtAlgo TheAlgo = Extrema_ExtAlgo_Grad);

  Standard_EXPORT void Initialize(const TopoDS_Face&    TheFace,
                                  const Extrema_ExtFlag TheFlag = Extrema_ExtFlag_MINMAX,
                                  const Extrema_ExtAlgo TheAlgo = Extrema_ExtAlgo_Grad);

  //! An exception is raised if the fields have not been initialized.
  //! Be careful: this method uses the Face only for classify not for the fields.
  Standard_EXPORT void Perform(const TopoDS_Vertex& TheVertex, const TopoDS_Face& TheFace);

  //! True if the distances are found.
  bool IsDone() const { return myIsDone; }

  //! Returns the number of extremum distances.
  int NbExt() const { return static_cast<int>(myPoints.Size()); }

  //! Returns the value of the <N>th extremum square distance.
  double SquareDistance(const int N) const { return myPoints.Value(N - 1).SquareDistance; }

  //! Returns the parameters on the Face of the <N>th extremum distance.
  void Parameter(const int N, double& U, double& V) const
  {
    U = myPoints.Value(N - 1).U;
    V = myPoints.Value(N - 1).V;
  }

  //! Returns the Point of the <N>th extremum distance.
  gp_Pnt Point(const int N) const { return myPoints.Value(N - 1).Point; }

  void SetFlag(const Extrema_ExtFlag F)
  {
    myMode = F == Extrema_ExtFlag_MINMAX ? ExtremaPS::SearchMode::MinMax
             : F == Extrema_ExtFlag_MAX  ? ExtremaPS::SearchMode::Max
                                         : ExtremaPS::SearchMode::Min;
  }

  void SetAlgo(const Extrema_ExtAlgo A)
  {
    myConfig.IsTreeSearch = A == Extrema_ExtAlgo_Tree;
    mySolver.SetConfig(myConfig);
  }

private:
  ExtremaPS_Solver      mySolver; //!< Search on the face
  ExtremaPS::Config     myConfig; //!< Tolerances and search of samples
  ExtremaPS::SearchMode myMode   = ExtremaPS::SearchMode::MinMax; //!< Kind of solutions
  bool                  myIsDone = false;                         //!< State of the last search
  NCollection_LinearVector<ExtremaPS::ExtremumResult> myPoints;   //!< Solutions inside of the face
  BRepAdaptor_Surface                                 mySurf;
};

#endif
