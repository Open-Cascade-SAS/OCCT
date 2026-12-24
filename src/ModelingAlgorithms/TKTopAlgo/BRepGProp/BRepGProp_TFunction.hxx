// Created on: 2005-12-21
// Created by: Sergey KHROMOV
// Copyright (c) 2005-2014 OPEN CASCADE SAS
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

#ifndef _BRepGProp_TFunction_HeaderFile
#define _BRepGProp_TFunction_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>

#include <BRepGProp_Face.hxx>
#include <BRepGProp_UFunction.hxx>
#include <GProp_ValueType.hxx>
#include <Standard_Boolean.hxx>
class gp_Pnt;

//! This class represents the integrand function for the outer
//! integral computation. The returned value represents the
//! integral of UFunction. It depends on the value type and the
//! flag IsByPoint.
class BRepGProp_TFunction
{
public:
  DEFINE_STANDARD_ALLOC

  //! Constructor. Initializes the function with the face, the
  //! location point, the flag IsByPoint, the coefficients
  //! theCoeff that have different meaning depending on the value
  //! of IsByPoint. The last two parameters are theUMin - the
  //! lower bound of the inner integral. This value is fixed for
  //! any integral. And the value of tolerance of inner integral
  //! computation.
  //! If IsByPoint is equal to true, the number of the
  //! coefficients is equal to 3 and they represent X, Y and Z
  //! coordinates (theCoeff[0], theCoeff[1] and theCoeff[2]
  //! correspondingly) of the shift if the inertia is computed
  //! with respect to the point different then the location.
  //! If IsByPoint is equal to false, the number of the
  //! coefficients is 4 and they represent the combination of
  //! plane parameters and shift values.
  Standard_EXPORT BRepGProp_TFunction(const BRepGProp_Face& theSurface,
                                      const gp_Pnt&         theVertex,
                                      const bool            IsByPoint,
                                      const double*         theCoeffs,
                                      const double          theUMin,
                                      const double          theTolerance);

  Standard_EXPORT void Init();

  //! Setting the expected number of Kronrod points for the outer
  //! integral computation. An even number is increased by one.
  void SetNbKronrodPoints(const int theNbPoints);

  //! Setting the type of the value to be returned. This
  //! parameter is directly passed to the UFunction.
  void SetValueType(const GProp_ValueType aType);

  //! Setting the tolerance for inner integration
  void SetTolerance(const double aTol);

  //! Returns the relative reached error of all values computation since
  //! last call of Init().
  double ErrorReached() const;

  //! Returns the absolut reached error of all values computation since
  //! last call of Init().
  double AbsolutError() const;

  //! Returns a value of the function. The value represents an
  //! integral of UFunction. It is computed with the predefined
  //! tolerance using the adaptive Gauss-Kronrod method.
  Standard_EXPORT bool Value(const double X, double& F);

private:
  BRepGProp_Face      mySurface;
  BRepGProp_UFunction myUFunction;
  double              myUMin;
  double              myTolerance;
  double              myTolReached;
  double              myErrReached;
  double              myAbsError;
  GProp_ValueType     myValueType;
  bool                myIsByPoint;
  int                 myNbPntOuter;
};

#include <BRepGProp_TFunction.lxx>

#endif // _BRepGProp_TFunction_HeaderFile
