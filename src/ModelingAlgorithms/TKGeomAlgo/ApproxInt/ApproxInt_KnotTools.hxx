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

#ifndef _ApproxInt_KnotTools_HeaderFile
#define _ApproxInt_KnotTools_HeaderFile

#include <Approx_ParametrizationType.hxx>
#include <NCollection_List.hxx>
#include <NCollection_LocalArray.hxx>
#include <NCollection_Sequence.hxx>
#include <NCollection_DynamicArray.hxx>
#include <Standard_Boolean.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Integer.hxx>
#include <Standard_Macro.hxx>
#include <Standard_Real.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

class IntPatch_WLine;

//! This class intended to build knots sequence on discrete set of points for further approximation
//! into bspline curve.
//!
//! Short description of algorithm:
//! 1) Build discrete curvature on points set.
//! 2) According to special rules build draft knots sequence.
//! 3) Filter draft sequence to build output sequence.
//!
//! For more details look at:
//! Anshuman Razdan - Knot Placement for B-Spline curve Approximation.
class ApproxInt_KnotTools
{
public:
  DEFINE_STANDARD_ALLOC

  //! Main function to build optimal knot sequence.
  //! At least one set from (thePntsXYZ, thePntsU1V1, thePntsU2V2) should exist.
  //! @param thePntsXYZ - Set of 3d points.
  //! @param thePntsU1V1 - Set of 2d points.
  //! @param thePntsU2V2 - Set of 2d points.
  //! @param thePars - Expected parameters associated with set. Its bounds are indices of points in
  //!                  sets which exist.
  //! @param theApproxXYZ - Flag, existence of 3d set.
  //! @param theApproxU1V1 - Flag existence of first 2d set.
  //! @param theApproxU2V2 - Flag existence of second 2d set.
  //! @param theMinNbPnts - Minimal number of points per knot interval.
  //! @param theKnots - output knots sequence.
  Standard_EXPORT static void BuildKnots(const NCollection_Array1<gp_Pnt>&   thePntsXYZ,
                                         const NCollection_Array1<gp_Pnt2d>& thePntsU1V1,
                                         const NCollection_Array1<gp_Pnt2d>& thePntsU2V2,
                                         const NCollection_Array1<double>&   thePars,
                                         const bool                          theApproxXYZ,
                                         const bool                          theApproxU1V1,
                                         const bool                          theApproxU2V2,
                                         const int                           theMinNbPnts,
                                         NCollection_DynamicArray<int>&      theKnots);

  //! Builds discrete curvature
  //! @param[in] theCoords coordinates of points, theDim values for each point
  //! @param[in] theDim number of coordinates of a point, at most 7
  //! @param[in] thePars parameter of each point, with bounds of theCurv
  //! @param[out] theCurv curvature at each point, with any bounds
  //! @param[out] theMaxCurv largest curvature
  Standard_EXPORT static void BuildCurvature(const NCollection_LocalArray<double>& theCoords,
                                             const int                             theDim,
                                             const NCollection_Array1<double>&     thePars,
                                             NCollection_Array1<double>&           theCurv,
                                             double&                               theMaxCurv);

  //! Defines preferable parametrization type for theWL
  Standard_EXPORT static Approx_ParametrizationType DefineParType(
    const occ::handle<IntPatch_WLine>& theWL,
    const int                          theFpar,
    const int                          theLpar,
    const bool                         theApproxXYZ,
    const bool                         theApproxU1V1,
    const bool                         theApproxU2V2);

private:
  //! Compute indices of knots:
  //!
  //! I: Build discrete curvature in points set,
  //! using outer product of two vectors.
  //!
  //! II: Put knots in points which has extremity on discrete curvature.
  //!
  //! III: Put knots in monotone intervals of curvature.
  //!
  //! IV: Put additional knots near extrema points.
  static void ComputeKnotInds(const NCollection_LocalArray<double>& theCoords,
                              const int                             theDim,
                              const NCollection_Array1<double>&     thePars,
                              NCollection_Sequence<int>&            theInds);

  //! Insert knots before index I.
  //!
  //! I: Check curvature change:
  //! if ( maxCurvature / minCurvature ) of current interval greater than
  //! threshold value, then stop and use upper index as knot.
  //!
  //! II: Check midpoint criteria:
  //! If exist point between two knot indices with angle greater than
  //! threshold value, then stop and put this index as knot.
  static bool InsKnotBefI(const int                             theI,
                          const NCollection_Array1<double>&     theCurv,
                          const NCollection_LocalArray<double>& theCoords,
                          const int                             theDim,
                          NCollection_Sequence<int>&            theInds,
                          const bool                            ChkCurv);

  //! Perform knots filtration.
  //!
  //! I: Filter too big number of points per knot interval.
  //!
  //! II: Filter points with too small amount of points per knot interval.
  //!
  //! III: Fill Last Knot.
  static void FilterKnots(NCollection_Sequence<int>&     theInds,
                          const int                      theMinNbPnts,
                          NCollection_DynamicArray<int>& theLKnots);
};

#endif
