// Created on: 1998-06-03
// Created by: data exchange team
// Copyright (c) 1998-1999 Matra Datavision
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

#ifndef _ShapeAnalysis_Surface_HeaderFile
#define _ShapeAnalysis_Surface_HeaderFile

#include <ExtremaPS_Solver.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <Bnd_Box.hxx>
#include <NCollection_Array1.hxx>

class Geom_Surface;
class Geom_Curve;

//! Complements standard tool Geom_Surface by providing additional
//! functionality for detection surface singularities, checking
//! spatial surface closure and computing projections of 3D points
//! onto a surface.
//!
//! * The singularities
//! Each singularity stores the precision with which corresponding
//! surface iso-line is considered as degenerated.
//! The number of singularities is determined by specifying precision
//! and always not greater than 4.
//!
//! * The spatial closure
//! The check for spatial closure is performed with given precision
//! (default value is Precision::Confusion).
//! If Geom_Surface says that the surface is closed, this class
//! also says this. Otherwise additional analysis is performed.
//!
//! * The parameters of 3D point on the surface
//! The projection of the point is performed with given precision.
//! This class tries to find a solution taking into account possible
//! singularities.
//! Additional method for searching the solution from already built
//! one is also provided.
//!
//! This tool is optimised: computes most information only once
class ShapeAnalysis_Surface : public Standard_Transient
{

public:
  //! Creates an analyzer object on the basis of existing surface
  Standard_EXPORT ShapeAnalysis_Surface(const occ::handle<Geom_Surface>& S);

  //! Loads existing surface
  Standard_EXPORT void Init(const occ::handle<Geom_Surface>& S);

  //! Reads all the data from another Surface, without recomputing
  Standard_EXPORT void Init(const occ::handle<ShapeAnalysis_Surface>& other);

  Standard_EXPORT void SetDomain(const double U1,
                                 const double U2,
                                 const double V1,
                                 const double V2);

  //! Returns a surface being analyzed
  const occ::handle<Geom_Surface>& Surface() const;

  //! Returns the Adaptor.
  //! Creates it if not yet done.
  Standard_EXPORT const occ::handle<GeomAdaptor_Surface>& Adaptor3d();

  //! Returns the Adaptor (may be Null if method Adaptor() was not called)
  const occ::handle<GeomAdaptor_Surface>& TrueAdaptor3d() const;

  //! Returns 3D distance found by one of the following methods.
  //! IsDegenerated, DegeneratedValues, ProjectDegenerated
  //! (distance between 3D point and found or last (if not found)
  //! singularity),
  //! IsUClosed, IsVClosed (minimum value of precision to consider
  //! the surface to be closed),
  //! ValueOfUV (distance between 3D point and found solution).
  double Gap() const;

  //! Returns a 3D point specified by parameters in surface
  //! parametrical space
  gp_Pnt Value(const double u, const double v);

  //! Returns a 3d point specified by a point in surface
  //! parametrical space
  gp_Pnt Value(const gp_Pnt2d& p2d);

  //! Returns True if the surface has singularities for the given
  //! precision (i.e. if there are surface singularities with sizes
  //! not greater than precision).
  Standard_EXPORT bool HasSingularities(const double preci);

  //! Returns the number of singularities for the given precision
  //! (i.e. number of surface singularities with sizes not greater
  //! than precision).
  Standard_EXPORT int NbSingularities(const double preci);

  //! Returns the characteristics of the singularity specified by
  //! its rank number <num>.
  //! That means, that it is not necessary for <num> to be in the
  //! range [1, NbSingularities] but must be not greater than
  //! possible (see ComputeSingularities).
  //! The returned characteristics are:
  //! preci: the smallest precision with which the iso-line is
  //! considered as degenerated,
  //! P3d: 3D point of singularity (middle point of the surface
  //! iso-line),
  //! firstP2d and lastP2d: first and last 2D points of the
  //! iso-line in parametrical surface,
  //! firstpar and lastpar: first and last parameters of the
  //! iso-line in parametrical surface,
  //! uisodeg: if the degenerated iso-line is U-iso (True) or
  //! V-iso (False).
  //! Returns False if <num> is out of range, else returns True.
  Standard_EXPORT bool Singularity(const int num,
                                   double&   preci,
                                   gp_Pnt&   P3d,
                                   gp_Pnt2d& firstP2d,
                                   gp_Pnt2d& lastP2d,
                                   double&   firstpar,
                                   double&   lastpar,
                                   bool&     uisodeg);

  //! Returns True if there is at least one surface boundary which
  //! is considered as degenerated with <preci> and distance
  //! between P3d and corresponding singular point is less than
  //! <preci>
  Standard_EXPORT bool IsDegenerated(const gp_Pnt& P3d, const double preci);

  //! Returns True if there is at least one surface iso-line which
  //! is considered as degenerated with <preci> and distance
  //! between P3d and corresponding singular point is less than
  //! <preci> (like IsDegenerated).
  //! Returns characteristics of the first found boundary matching
  //! those criteria.
  Standard_EXPORT bool DegeneratedValues(const gp_Pnt& P3d,
                                         const double  preci,
                                         gp_Pnt2d&     firstP2d,
                                         gp_Pnt2d&     lastP2d,
                                         double&       firstpar,
                                         double&       lastpar,
                                         const bool    forward = true);

  //! Projects a point <P3d> on a singularity by computing
  //! one of the coordinates of preliminary computed <result>.
  //!
  //! Finds the iso-line which is considered as degenerated with
  //! <preci> and
  //! a. distance between P3d and corresponding singular point is
  //! less than <preci> (like IsDegenerated) or
  //! b. difference between already computed <result>'s coordinate
  //! and iso-coordinate of the boundary is less than 2D
  //! resolution (computed from <preci> by Geom_Adaptor).
  //! Then sets not yet computed <result>'s coordinate taking it
  //! from <neighbour> and returns True.
  Standard_EXPORT bool ProjectDegenerated(const gp_Pnt&   P3d,
                                          const double    preci,
                                          const gp_Pnt2d& neighbour,
                                          gp_Pnt2d&       result);

  //! Adjust the undetermined UV coordinate at one singular end of a sampled curve.
  //! Use the nearest regular sample, or interpolate between the end coordinates
  //! when all samples lie at the singularity.
  //! @param[in] thePoints spatial samples in curve order
  //! @param[in,out] theUV corresponding surface parameters, with the same number of samples
  //! @param[in] thePrecision maximum distance to a singularity in 3D
  //! @param[in] theDirect true to start at the first sample, false to start at the last
  //! @return true if the end was adjusted, false for a regular end or fewer than two samples
  //! @throws Standard_DimensionMismatch if the sample counts differ
  Standard_EXPORT bool ProjectDegenerated(const NCollection_Array1<gp_Pnt>& thePoints,
                                          NCollection_Array1<gp_Pnt2d>&     theUV,
                                          const double                      thePrecision,
                                          const bool                        theDirect);

  //! Returns True if straight pcurve going from point p2d1 to p2d2
  //! is degenerate, i.e. lies in the singularity of the surface.
  //! NOTE: it uses another method of detecting singularity than
  //! used by ComputeSingularities() et al.!
  //! For that, maximums of distances between points p2d1, p2d2
  //! and 0.5*(p2d1+p2d2) and between corresponding 3d points are
  //! computed.
  //! The pcurve (p2d1, p2d2) is considered as degenerate if:
  //! - max distance in 3d is less than <tol>
  //! - max distance in 2d is at least <ratio> times greater than
  //! the Resolution computed from max distance in 3d
  //! (max3d < tol && max2d > ratio * Resolution(max3d))
  //! NOTE: <ratio> should be >1 (e.g. 10)
  Standard_EXPORT bool IsDegenerated(const gp_Pnt2d& p2d1,
                                     const gp_Pnt2d& p2d2,
                                     const double    tol,
                                     const double    ratio);

  //! Returns the bounds of the surface
  //! (from Bounds from Surface, but buffered)
  void Bounds(double& ufirst, double& ulast, double& vfirst, double& vlast) const;

  //! Computes bound isos (protected against exceptions)
  Standard_EXPORT void ComputeBoundIsos();

  //! Returns a U-Iso. Null if not possible or failed
  //! Remark : bound isos are buffered
  Standard_EXPORT occ::handle<Geom_Curve> UIso(const double U);

  //! Returns a V-Iso. Null if not possible or failed
  //! Remark : bound isos are buffered
  Standard_EXPORT occ::handle<Geom_Curve> VIso(const double V);

  //! Tells if the Surface is spatially closed in U with given
  //! precision. If <preci> < 0 then Precision::Confusion is used.
  //! If Geom_Surface says that the surface is U-closed, this method
  //! also says this. Otherwise additional analysis is performed,
  //! comparing given precision with the following distances:
  //! - periodic B-Splines are closed,
  //! - polynomial B-Spline with boundary multiplicities degree+1
  //! and Bezier - maximum distance between poles,
  //! - rational B-Spline or one with boundary multiplicities not
  //! degree+1 - maximum distance computed at knots and their
  //! middles,
  //! - surface of extrusion - distance between ends of basis
  //! curve,
  //! - other (RectangularTrimmed and Offset) - maximum distance
  //! computed at 100 equi-distanted points.
  Standard_EXPORT bool IsUClosed(const double preci = -1);

  //! Tells if the Surface is spatially closed in V with given
  //! precision. If <preci> < 0 then Precision::Confusion is used.
  //! If Geom_Surface says that the surface is V-closed, this method
  //! also says this. Otherwise additional analysis is performed,
  //! comparing given precision with the following distances:
  //! - periodic B-Splines are closed,
  //! - polynomial B-Spline with boundary multiplicities degree+1
  //! and Bezier - maximum distance between poles,
  //! - rational B-Spline or one with boundary multiplicities not
  //! degree+1 - maximum distance computed at knots and their
  //! middles,
  //! - surface of revolution - distance between ends of basis
  //! curve,
  //! - other (RectangularTrimmed and Offset) - maximum distance
  //! computed at 100 equi-distanted points.
  Standard_EXPORT bool IsVClosed(const double preci = -1);

  //! Computes the parameters in the surface parametrical space of
  //! 3D point.
  //! The result is parameters of the point projected onto the
  //! surface.
  //! This method enhances functionality provided by the standard
  //! tool GeomAPI_ProjectPointOnSurface by treatment of cases when
  //! the projected point is near to the surface boundaries and
  //! when this standard tool fails.
  Standard_EXPORT gp_Pnt2d ValueOfUV(const gp_Pnt& P3D, const double preci);

  //! Projects a point P3D on the surface.
  //! Does the same thing as ValueOfUV but tries to optimize
  //! computations by taking into account previous point <p2dPrev>:
  //! makes a step by UV and tries Newton algorithm.
  //! If <maxpreci> >0. and distance between solution and
  //! P3D is greater than <maxpreci>, that solution is considered
  //! as bad, and ValueOfUV() is used.
  //! If not succeeded, calls ValueOfUV()
  Standard_EXPORT gp_Pnt2d NextValueOfUV(const gp_Pnt2d& p2dPrev,
                                         const gp_Pnt&   P3D,
                                         const double    preci,
                                         const double    maxpreci = -1.0);

  //! Tries a refinement of an already computed couple (U,V) by
  //! using projecting 3D point on iso-lines:
  //! 1. boundaries of the surface,
  //! 2. iso-lines passing through (U,V)
  //! 3. iteratively received iso-lines passing through new U and
  //! new V (number of iterations is limited by 5 in each
  //! direction)
  //! Returns the best resulting distance between P3D and Value(U,V)
  //! in the case of success. Else, returns a very great value
  Standard_EXPORT double UVFromIso(const gp_Pnt& P3D, const double preci, double& U, double& V);

  //! Returns minimum value to consider the surface as U-closed
  double UCloseVal() const;

  //! Returns minimum value to consider the surface as V-closed
  double VCloseVal() const;

  Standard_EXPORT const Bnd_Box& GetBoxUF();

  Standard_EXPORT const Bnd_Box& GetBoxUL();

  Standard_EXPORT const Bnd_Box& GetBoxVF();

  Standard_EXPORT const Bnd_Box& GetBoxVL();

  DEFINE_STANDARD_RTTIEXT(ShapeAnalysis_Surface, Standard_Transient)

protected:
  occ::handle<Geom_Surface>        mySurf;
  occ::handle<GeomAdaptor_Surface> myAdSur;
  ExtremaPS_Solver                 myExtPS;
  bool                             myExtOK;
  int                              myNbDeg;
  double                           myPreci[4];
  gp_Pnt                           myP3d[4];
  gp_Pnt2d                         myFirstP2d[4];
  gp_Pnt2d                         myLastP2d[4];
  double                           myFirstPar[4];
  double                           myLastPar[4];
  bool                             myUIsoDeg[4];
  bool                             myIsos;
  double                           myUF;
  double                           myUL;
  double                           myVF;
  double                           myVL;
  occ::handle<Geom_Curve>          myIsoUF;
  occ::handle<Geom_Curve>          myIsoUL;
  occ::handle<Geom_Curve>          myIsoVF;
  occ::handle<Geom_Curve>          myIsoVL;
  bool                             myIsoBoxes;
  Bnd_Box                          myBndUF;
  Bnd_Box                          myBndUL;
  Bnd_Box                          myBndVF;
  Bnd_Box                          myBndVL;
  double                           myGap;
  double                           myUDelt;
  double                           myVDelt;
  double                           myUCloseVal;
  double                           myVCloseVal;
  occ::handle<Standard_Transient>  mySpanBvh;
  bool                             mySpanBvhBuilt;

private:
  //! Computes singularities on the surface.
  //! Computes the sizes of boundaries or singular ares of the
  //! surface. Then each boundary or area is considered as
  //! degenerated with precision not less than its size.
  //!
  //! The singularities and corresponding precisions are the
  //! following:
  //! - ConicalSurface - one degenerated point (apex of the cone),
  //! precision is 0.,
  //! - ToroidalSurface - two degenerated points, precision is
  //! Max (0, majorR-minorR),
  //! - SphericalSurface - two degenerated points (poles),
  //! precision is 0.
  //! - Bounded, Surface Of Revolution, Offset - four degenerated
  //! points, precisions are maximum distance between corners
  //! and middle point on the boundary
  Standard_EXPORT void ComputeSingularities();

  Standard_EXPORT void ComputeBoxes();

  //! @return 0, 1 or 2.
  Standard_EXPORT int SurfaceNewton(const gp_Pnt2d& p2dPrev,
                                    const gp_Pnt&   P3D,
                                    const double    preci,
                                    gp_Pnt2d&       sol);

  Standard_EXPORT void SortSingularities();
};

#include <ShapeAnalysis_Surface.lxx>

#endif // _ShapeAnalysis_Surface_HeaderFile
