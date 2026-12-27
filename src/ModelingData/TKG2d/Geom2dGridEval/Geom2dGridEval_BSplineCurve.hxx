// Copyright (c) 2025 OPEN CASCADE SAS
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

#ifndef _Geom2dGridEval_BSplineCurve_HeaderFile
#define _Geom2dGridEval_BSplineCurve_HeaderFile

#include <BSplCLib_Cache.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2dGridEval.hxx>
#include <NCollection_Array1.hxx>
#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>

#include <array>
#include <optional>

//! @brief Efficient batch evaluator for 2D B-spline curve grid points.
//!
//! Processes parameters in input order and reuses the spline cache for consecutive samples in
//! the same knot span. Clamped endpoints return their poles exactly.
//! With trim bounds, derivatives at bounds use knot span inside trim interval.
//!
//! If the geometry has an active evaluation representation, the grid uses scalar evaluation.
//!
//! Usage:
//! @code
//!   Geom2dGridEval_BSplineCurve anEvaluator(myBSplineCurve2d);
//!   NCollection_Array1<gp_Pnt2d> aGrid = anEvaluator.EvaluateGrid(myParams);
//! @endcode
class Geom2dGridEval_BSplineCurve
{
public:
  DEFINE_STANDARD_ALLOC

  //! Constructor with geometry.
  //! @param theCurve the 2D B-spline curve to evaluate
  Geom2dGridEval_BSplineCurve(const occ::handle<Geom2d_BSplineCurve>& theCurve)
      : myGeom(theCurve)
  {
  }

  //! Constructs with trim interval. Derivatives at its bounds use knot span inside it.
  //! @param[in] theCurve curve to evaluate
  //! @param[in] theFirst first trim parameter
  //! @param[in] theLast last trim parameter
  Geom2dGridEval_BSplineCurve(const occ::handle<Geom2d_BSplineCurve>& theCurve,
                              const double                            theFirst,
                              const double                            theLast)
      : myGeom(theCurve),
        myTrim(std::array<double, 2>{theFirst, theLast})
  {
  }

  //! Non-copyable and non-movable.
  Geom2dGridEval_BSplineCurve(const Geom2dGridEval_BSplineCurve&)            = delete;
  Geom2dGridEval_BSplineCurve& operator=(const Geom2dGridEval_BSplineCurve&) = delete;
  Geom2dGridEval_BSplineCurve(Geom2dGridEval_BSplineCurve&&)                 = delete;
  Geom2dGridEval_BSplineCurve& operator=(Geom2dGridEval_BSplineCurve&&)      = delete;

  //! Returns the geometry handle.
  const occ::handle<Geom2d_BSplineCurve>& Geometry() const { return myGeom; }

  //! Evaluate all grid points.
  //! @param theParams array of parameter values
  //! @return array of evaluated points (1-based indexing),
  //!         or empty array if geometry is null or no parameters
  Standard_EXPORT NCollection_Array1<gp_Pnt2d> EvaluateGrid(
    const NCollection_Array1<double>& theParams) const;

  //! Evaluate all grid points with first derivative.
  //! @param theParams array of parameter values
  //! @return array of CurveD1 (1-based indexing),
  //!         or empty array if geometry is null or no parameters
  Standard_EXPORT NCollection_Array1<Geom2dGridEval::CurveD1> EvaluateGridD1(
    const NCollection_Array1<double>& theParams) const;

  //! Evaluate all grid points with first and second derivatives.
  //! @param theParams array of parameter values
  //! @return array of CurveD2 (1-based indexing),
  //!         or empty array if geometry is null or no parameters
  Standard_EXPORT NCollection_Array1<Geom2dGridEval::CurveD2> EvaluateGridD2(
    const NCollection_Array1<double>& theParams) const;

  //! Evaluate all grid points with first, second, and third derivatives.
  //! @param theParams array of parameter values
  //! @return array of CurveD3 (1-based indexing),
  //!         or empty array if geometry is null or no parameters
  Standard_EXPORT NCollection_Array1<Geom2dGridEval::CurveD3> EvaluateGridD3(
    const NCollection_Array1<double>& theParams) const;

  //! Evaluate Nth derivative at all grid points.
  //! @param theParams array of parameter values
  //! @param theN derivative order (N >= 1)
  //! @return array of derivative vectors (1-based indexing), or empty array if geometry is null,
  //!         there are no parameters, or the derivative order is less than one
  Standard_EXPORT NCollection_Array1<gp_Vec2d> EvaluateGridDN(
    const NCollection_Array1<double>& theParams,
    int                               theN) const;

private:
  occ::handle<Geom2d_BSplineCurve>     myGeom; //!< Curve evaluated by this grid.
  std::optional<std::array<double, 2>> myTrim; //!< First and last trim parameters.
};

#endif // _Geom2dGridEval_BSplineCurve_HeaderFile
