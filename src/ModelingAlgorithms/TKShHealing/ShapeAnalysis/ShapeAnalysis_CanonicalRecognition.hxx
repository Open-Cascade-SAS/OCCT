// Copyright (c) 2022 OPEN CASCADE SAS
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

#ifndef _ShapeAnalysis_CanonicalRecognition_HeaderFile
#define _ShapeAnalysis_CanonicalRecognition_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>

#include <Standard_Boolean.hxx>
#include <Standard_Integer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Edge.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <GeomAbs_CurveType.hxx>
#include <GeomConvert_ConvType.hxx>
#include <NCollection_Array1.hxx>

class gp_Pln;
class gp_Cone;
class gp_Cylinder;
class gp_Sphere;
class gp_Lin;
class gp_Circ;
class gp_Elips;
class Geom_Curve;
class Geom_Surface;

//! This class provides operators for analysis surfaces and curves of shapes
//! in order to find out more simple geometry entities, which could replace
//! existing complex (for example, BSpline) geometry objects with given tolerance.
class ShapeAnalysis_CanonicalRecognition
{
public:
  DEFINE_STANDARD_ALLOC

  //! Empty constructor
  Standard_EXPORT ShapeAnalysis_CanonicalRecognition();

  //! Constructor with shape initialisation, see SetShape().
  Standard_EXPORT ShapeAnalysis_CanonicalRecognition(const TopoDS_Shape& theShape);

  //! Sets shape and forgets results of previous one. Status is 0 for a shell, face, wire or edge,
  //! -1 for a null shape and 1 for any other shape, which is not stored.
  Standard_EXPORT void SetShape(const TopoDS_Shape& theShape);

  //! Returns accepted input shape or a null shape.
  const TopoDS_Shape& GetShape() const { return myShape; }

  //! Returns deviation between input geometry entity and analytical entity,
  //! -1 if last query has not reached any.
  double GetGap() const { return myGap; }

  //! Returns status of operation.
  //! Current meaning of possible values of status:
  //! -1 - algorithm is not initalazed by shape
  //!  0 - no errors
  //!  1 - error during any operation (usually - because of wrong input data)
  //! Any operation (calling any methods like IsPlane(...), ...) can be performed
  //! when current staue is equal 0.
  //! If after any operation status != 0, it is necessary to set it 0 by method ClearStatus()
  //! before calling other operation.
  //! Without it queries return false, except fits of a surface to an edge or a wire.
  int GetStatus() const { return myStatus; }

  //! Returns status to be equal 0.
  void ClearStatus() { myStatus = 0; }

  //! Returns true if the underlined surface can be represent by plane with tolerance theTol
  //! and sets in thePln the result plane.
  Standard_EXPORT bool IsPlane(const double theTol, gp_Pln& thePln);

  //! Returns true if the underlined surface can be represent by cylindrical one with tolerance
  //! theTol and sets in theCyl the result cylinrical surface.
  Standard_EXPORT bool IsCylinder(const double theTol, gp_Cylinder& theCyl);

  //! Returns true if the underlined surface can be represent by conical one with tolerance theTol
  //! and sets in theCone the result conical surface.
  Standard_EXPORT bool IsCone(const double theTol, gp_Cone& theCone);

  //! Returns true if the underlined surface can be represent by spherical one with tolerance theTol
  //! and sets in theSphere the result spherical surface.
  Standard_EXPORT bool IsSphere(const double theTol, gp_Sphere& theSphere);

  //! Returns true if the underlined curve can be represent by line with tolerance theTol
  //! and sets in theLin the result line.
  Standard_EXPORT bool IsLine(const double theTol, gp_Lin& theLin);

  //! Returns true if the underlined curve can be represent by circle with tolerance theTol
  //! and sets in theCirc the result circle.
  Standard_EXPORT bool IsCircle(const double theTol, gp_Circ& theCirc);

  //! Returns true if the underlined curve can be represent by ellipse with tolerance theTol
  //! and sets in theCirc the result ellipse.
  Standard_EXPORT bool IsEllipse(const double theTol, gp_Elips& theElips);

private:
  bool IsElementarySurf(const GeomAbs_SurfaceType   theTarget,
                        const double                theTol,
                        gp_Ax3&                     thePos,
                        NCollection_Array1<double>& theParams);

  bool IsConic(const GeomAbs_CurveType     theTarget,
               const double                theTol,
               gp_Ax2&                     thePos,
               NCollection_Array1<double>& theParams);

  static occ::handle<Geom_Surface> GetSurface(const TopoDS_Face&         theFace,
                                              const double               theTol,
                                              const GeomConvert_ConvType theType,
                                              const GeomAbs_SurfaceType  theTarget,
                                              double&                    theGap,
                                              int&                       theStatus);

  static occ::handle<Geom_Surface> GetSurface(const TopoDS_Shell&        theShell,
                                              const double               theTol,
                                              const GeomConvert_ConvType theType,
                                              const GeomAbs_SurfaceType  theTarget,
                                              double&                    theGap,
                                              int&                       theStatus);

  static occ::handle<Geom_Surface> GetSurface(const TopoDS_Edge&          theEdge,
                                              const double                theTol,
                                              const GeomConvert_ConvType  theType,
                                              const GeomAbs_SurfaceType   theTarget,
                                              gp_Ax3&                     thePos,
                                              NCollection_Array1<double>& theParams,
                                              double&                     theGap,
                                              int&                        theStatus);

  static occ::handle<Geom_Surface> GetSurface(const TopoDS_Wire&          theWire,
                                              const double                theTol,
                                              const GeomConvert_ConvType  theType,
                                              const GeomAbs_SurfaceType   theTarget,
                                              gp_Ax3&                     thePos,
                                              NCollection_Array1<double>& theParams,
                                              double&                     theGap,
                                              int&                        theStatus);

  static occ::handle<Geom_Curve> GetCurve(const TopoDS_Edge&         theEdge,
                                          const double               theTol,
                                          const GeomConvert_ConvType theType,
                                          const GeomAbs_CurveType    theTarget,
                                          double&                    theGap,
                                          int&                       theStatus);

  static bool GetSurfaceByLS(const TopoDS_Wire&          theWire,
                             const double                theTol,
                             const GeomAbs_SurfaceType   theTarget,
                             gp_Ax3&                     thePos,
                             NCollection_Array1<double>& theParams,
                             double&                     theGap,
                             int&                        theStatus);

  void Init(const TopoDS_Shape& theShape);

private:
  TopoDS_Shape     myShape;
  TopAbs_ShapeEnum mySType;
  double           myGap;
  int              myStatus;
};

#endif // _ShapeAnalysis_CanonicalRecognition_HeaderFile
