// Copyright (c) 2026 OPEN CASCADE SAS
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

#ifndef _GeomConvert_CanonicalFit_HeaderFile
#define _GeomConvert_CanonicalFit_HeaderFile

#include <gp_Ax3.hxx>
#include <gp_XYZ.hxx>
#include <NCollection_Array1.hxx>
#include <Standard_Macro.hxx>

//! Least squares fit of a sphere, a cylinder or a cone to points.
//!
//! Minimizes sum of squared distances from points to surface. Caller has to compare gap of returned
//! surface with its own tolerance and can run next stage if gap is too large:
//! - FromPoints starts at an algebraic fit of points, without given radius, angle and location, and
//!   keeps direction of axis;
//! - FreeAxis starts at given surface and also fits direction of axis;
//! - MaxDistance starts at given surface with a free axis and reduces largest distance instead of
//!   sum of squares.
//!
//! @code
//! gp_Ax3 aPosition = theEstimate;
//! double aRadius = theEstimatedRadius, anAngle = 0.0;
//! if (GeomConvert_CanonicalFit::Perform(GeomConvert_CanonicalFit::Shape::Cylinder,
//!                                       GeomConvert_CanonicalFit::Stage::FromEstimate,
//!                                       aPoints, aPosition, aRadius, anAngle))
//! {
//!   // compare distances of aPoints to cylinder with tolerance
//! }
//! @endcode
class GeomConvert_CanonicalFit
{
public:
  //! Surface to fit.
  enum class Shape
  {
    Sphere,
    Cylinder,
    Cone
  };

  //! Start and unknowns of fit.
  enum class Stage
  {
    FromEstimate,
    FromPoints,
    FreeAxis,
    MaxDistance
  };

  //! Fits a surface to points.
  //! @param[in] theStage start and unknowns, FreeAxis is not available for a sphere
  //! @param[in] thePoints points, at least as many as unknowns
  //! @param[in,out] thePosition position of surface
  //! @param[in,out] theRadius radius of a sphere or a cylinder, reference radius of a cone
  //! @param[in,out] theSemiAngle semi angle of a cone, not used for other surfaces
  //! @return false if stage cannot be run or gives no usable surface; then arguments are unchanged
  Standard_EXPORT static bool Perform(const Shape                       theShape,
                                      const Stage                       theStage,
                                      const NCollection_Array1<gp_XYZ>& thePoints,
                                      gp_Ax3&                           thePosition,
                                      double&                           theRadius,
                                      double&                           theSemiAngle);
};

#endif // _GeomConvert_CanonicalFit_HeaderFile
