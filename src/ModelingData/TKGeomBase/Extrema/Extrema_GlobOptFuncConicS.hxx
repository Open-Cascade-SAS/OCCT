
// Copyright (c) 2020 OPEN CASCADE SAS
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
// commercial license or contractual agreement

#ifndef _Extrema_GlobOptFuncConicS_HeaderFile
#define _Extrema_GlobOptFuncConicS_HeaderFile

#include <Standard_DefineAlloc.hxx>
#include <MathUtils_Vector.hxx>
#include <Adaptor3d_Surface.hxx>
#include <GeomAbs_CurveType.hxx>
#include <gp_Lin.hxx>
#include <gp_Circ.hxx>
#include <gp_Elips.hxx>
#include <gp_Hypr.hxx>
#include <gp_Parab.hxx>
#include <gp_Pnt.hxx>

#include <optional>

//! This class implements function which calculate square Eucluidean distance
//! between point on surface and nearest point on Conic.
class Extrema_GlobOptFuncConicS
{
public:
  DEFINE_STANDARD_ALLOC

  //! Curve and surface should exist during all the lifetime of Extrema_GlobOptFuncConicS.
  Standard_EXPORT Extrema_GlobOptFuncConicS(const Adaptor3d_Curve* C, const Adaptor3d_Surface* S);

  Standard_EXPORT Extrema_GlobOptFuncConicS(const Adaptor3d_Surface* S);

  Standard_EXPORT Extrema_GlobOptFuncConicS(const Adaptor3d_Surface* S,
                                            const double             theUf,
                                            const double             theUl,
                                            const double             theVf,
                                            const double             theVl);

  Standard_EXPORT void LoadConic(const Adaptor3d_Curve* S, const double theTf, const double theTl);

  Standard_EXPORT bool Value(const MathUtils_Vector& theX, double& theF);

  //! Returns square distance to bounded conic, or Precision::Infinite() for another curve type.
  Standard_EXPORT double SquareDistance(const gp_Pnt& thePoint) const;

  //! Returns true for a line and a circle, for which Values() is available.
  bool HasGradient() const { return myCType == GeomAbs_Line || myCType == GeomAbs_Circle; }

  //! Computes square distance and its gradient, see HasGradient().
  //! @param[in] theX U and V parameters of surface
  //! @return false if there is no gradient or theX is out of bounds
  Standard_EXPORT bool Values(const MathUtils_Vector& theX, double& theF, MathUtils_Vector& theG);

  //! Gradient of square distance, see Values().
  Standard_EXPORT bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG);

  //! Estimates diagonal of inverse Hessian at point of last Values(), used by MathOpt::BFGS.
  //! @return false for a degenerated point of surface
  Standard_EXPORT bool InitialInverseHessian(const MathUtils_Vector& theX,
                                             MathUtils_Vector&       theDiagonal) const;

  //! Parameter of conic for point on surface defined by theUV
  Standard_EXPORT double ConicParameter(const MathUtils_Vector& theUV) const;

private:
  bool checkInputData(const MathUtils_Vector& X, double& su, double& sv);

  //! Nearest point of conic.
  struct NearestPoint
  {
    gp_Pnt Point;          //!< Point of conic.
    double SquareDistance; //!< Square distance from given point.
  };

  //! Returns nearest point of conic between its bounds, no value for another type of curve.
  std::optional<NearestPoint> nearestPoint(const gp_Pnt& thePoint) const;

  const Adaptor3d_Curve*   myC;
  const Adaptor3d_Surface* myS;
  GeomAbs_CurveType        myCType;
  gp_Lin                   myLin;
  gp_Circ                  myCirc;
  gp_Elips                 myElips;
  gp_Hypr                  myHypr;
  gp_Parab                 myParab;
  gp_Pnt                   myCPf;
  gp_Pnt                   myCPl;
  // Boundaries
  double myTf;
  double myTl;
  double myUf;
  double myUl;
  double myVf;
  double myVl;
  double mySqDU = 0.0; //!< Square length of U derivative at last call of Values().
  double mySqDV = 0.0; //!< Square length of V derivative at last call of Values().
};

#endif
