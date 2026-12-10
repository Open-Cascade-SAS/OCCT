// Created on: 1994-03-23
// Created by: Jean Marc LACHAUME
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

#ifndef _Geom2dHatch_Intersector_HeaderFile
#define _Geom2dHatch_Intersector_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>

#include <Geom2dInt_GInter.hxx>
class Geom2dAdaptor_Curve;
class gp_Lin2d;
class gp_Dir2d;

class Geom2dHatch_Intersector : public Geom2dInt_GInter
{
public:
  DEFINE_STANDARD_ALLOC

  //! Creates an intersector.
  Geom2dHatch_Intersector(const double Confusion, const double Tangency);

  //! Returns the confusion tolerance of the
  //! intersector.
  double ConfusionTolerance() const;

  //! Sets the confusion tolerance of the intersector.
  void SetConfusionTolerance(const double Confusion);

  //! Returns the tangency tolerance of the
  //! intersector.
  double TangencyTolerance() const;

  //! Sets the tangency tolerance of the intersector.
  void SetTangencyTolerance(const double Tangency);

  //! Intersects the two curves over their adaptor ranges.
  //! Check IsDone() before reading the points or segments.
  Standard_EXPORT void Intersect(const Geom2dAdaptor_Curve& theFirst,
                                 const Geom2dAdaptor_Curve& theSecond);

  Standard_EXPORT Geom2dHatch_Intersector();

  //! Performs the intersection between the 2d line
  //! segment (<L>, <P>) and the Curve <E>. The line
  //! segment is the part of the 2d line <L> of
  //! parameter range [0, <P>] (P is positive and can be
  //! RealLast()). Tol is the Tolerance on the segment.
  //! The order is relevant, the first argument is the
  //! segment, the second the Edge.
  Standard_EXPORT void Perform(const gp_Lin2d&            L,
                               const double               P,
                               const double               Tol,
                               const Geom2dAdaptor_Curve& E);

  //! Returns in <T>, <N> and <C> the tangent, normal
  //! and curvature of the edge <E> at parameter value
  //! <U>.
  Standard_EXPORT void LocalGeometry(const Geom2dAdaptor_Curve& E,
                                     const double               U,
                                     gp_Dir2d&                  T,
                                     gp_Dir2d&                  N,
                                     double&                    C) const;

private:
  double myConfusionTolerance;
  double myTangencyTolerance;
};

#include <Geom2dHatch_Intersector.lxx>

#endif // _Geom2dHatch_Intersector_HeaderFile
