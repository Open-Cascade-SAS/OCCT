// Created on: 2007-08-04
// Created by: Alexander GRIGORIEV
// Copyright (c) 2007-2014 OPEN CASCADE SAS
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

#ifndef VrmlData_ShapeConvert_HeaderFile
#define VrmlData_ShapeConvert_HeaderFile

#include <VrmlData_Geometry.hxx>
#include <VrmlData_Group.hxx>
#include <NCollection_List.hxx>
#include <NCollection_DataMap.hxx>
#include <NCollection_Array1.hxx>
#include <gp_Pnt.hxx>
#include <gp_Trsf.hxx>
#include <TopoDS_Shape.hxx>

class VrmlData_Scene;
class VrmlData_Coordinate;
class VrmlData_ShapeNode;
class TopoDS_Face;
class Poly_Triangulation;
class XCAFPrs_Style;
class TDocStd_Document;
class TDF_Label;

/**
 * Algorithm converting one shape or a set of shapes to VrmlData_Scene.
 */

class VrmlData_ShapeConvert
{
public:
  typedef struct
  {
    TCollection_AsciiString    Name;
    TopoDS_Shape               Shape;
    occ::handle<VrmlData_Node> Node;
  } ShapeData;

  // ---------- PUBLIC METHODS ----------

  /**
   * Constructor.
   * @param theScene
   *   Scene receiving all Vrml data.
   * @param theScale
   *   Scale factor, considering that VRML standard specifies coordinates in
   *   meters. So if your data are in mm, you should provide theScale=0.001
   */
  inline VrmlData_ShapeConvert(VrmlData_Scene& theScene, const double theScale = 1.)
      : myScene(theScene),
        myScale(theScale),
        myDeflection(0.0),
        myDeflAngle(0.0)
  {
  }

  /**
   * Add one shape to the internal list, may be called several times with
   * different shapes.
   */
  Standard_EXPORT void AddShape(const TopoDS_Shape& theShape, const char* theName = nullptr);

  /**
   * Convert all accumulated shapes and store them in myScene.
   * The internal data structures are cleared in the end of conversion.
   * @param theExtractFaces
   *   If True,  converter extracst faces from the shapes.
   * @param theExtractEdges
   *   If True,  converter extracts edges from the shapes.
   * @param theDeflection
   *   Deflection for tessellation of geometrical lines/surfaces. Existing mesh
   *   is used if its deflection is smaller than the one given by this
   *   parameter.
   * @param theDeflAngle
   *   Angular deflection for tessellation of geometrical lines.
   */
  Standard_EXPORT void Convert(const bool   theExtractFaces,
                               const bool   theExtractEdges,
                               const double theDeflection = 0.01,
                               const double theDeflAngle  = 20. * M_PI / 180.);
  // this value of theDeflAngle is used by default
  // for tessellation while shading (Drawer->HLRAngle())

  //! Adds selected document geometry with colors, names and assembly locations.
  //! By default, only shaded faces are exported.
  //! @param[in] theDoc source document
  //! @param[in] theExtractFaces true to export shaded faces
  //! @param[in] theExtractEdges true to export line sets, once per located edge
  //! @param[in] theDeflection deflection for edges without a stored polygon
  //! @param[in] theDeflAngle angular deflection for edges without a stored polygon
  Standard_EXPORT void ConvertDocument(const occ::handle<TDocStd_Document>& theDoc,
                                       bool                                 theExtractFaces = true,
                                       bool                                 theExtractEdges = false,
                                       double                               theDeflection   = 0.01,
                                       double theDeflAngle = 20. * M_PI / 180.);

protected:
  // ---------- PROTECTED METHODS ----------

  occ::handle<VrmlData_Geometry> triToIndexedFaceSet(const occ::handle<Poly_Triangulation>&,
                                                     const TopoDS_Face&,
                                                     const occ::handle<VrmlData_Coordinate>&);

  //! Converts polyline to indexed line set.
  //! @param[in] theNodes nodes of polyline
  //! @param[in] theLoc location of nodes
  //! @return line set geometry
  occ::handle<VrmlData_Geometry> polToIndexedLineSet(const NCollection_Array1<gp_Pnt>& theNodes,
                                                     const TopLoc_Location&            theLoc);

  occ::handle<VrmlData_Appearance> defaultMaterialFace() const;

  occ::handle<VrmlData_Appearance> defaultMaterialEdge() const;

  occ::handle<VrmlData_Geometry> makeTShapeNode(const TopoDS_Shape&    theShape,
                                                const TopAbs_ShapeEnum theShapeType,
                                                TopLoc_Location&       theLoc);

  //! Converts an assembly and passes the geometry selection to its children.
  void addAssembly(const occ::handle<VrmlData_Group>&   theParent,
                   const TDF_Label&                     theLabel,
                   const occ::handle<TDocStd_Document>& theDoc,
                   const bool                           theNeedCreateGroup,
                   const bool                           theExtractFaces,
                   const bool                           theExtractEdges);

  //! Converts a located document instance with the selected geometry.
  void addInstance(const occ::handle<VrmlData_Group>&   theParent,
                   const TDF_Label&                     theLabel,
                   const occ::handle<TDocStd_Document>& theDoc,
                   const bool                           theExtractFaces,
                   const bool                           theExtractEdges);

  //! Converts one document shape with the selected faces and edges.
  void addShape(const occ::handle<VrmlData_Group>&   theParent,
                const TDF_Label&                     theLabel,
                const occ::handle<TDocStd_Document>& theDoc,
                const bool                           theExtractFaces,
                const bool                           theExtractEdges);

  //! Returns transformation of location with translation scaled to scene units.
  //! @param[in] theLoc location
  //! @return transformation with scaled translation
  gp_Trsf scaledTrsf(const TopLoc_Location& theLoc) const;

  //! Adds one geometry node under its location, scaling the translation to scene units.
  //! A null parent adds the located node at the scene root.
  void addShapeNode(const occ::handle<VrmlData_Group>&     theParent,
                    const occ::handle<VrmlData_ShapeNode>& theNode,
                    const TopLoc_Location&                 theLocation);

  //! Adds edge line sets with the default material under the parent, or at the scene root.
  void addEdges(const occ::handle<VrmlData_Group>& theParent, const TopoDS_Shape& theShape);

  occ::handle<VrmlData_Appearance> makeMaterialFromStyle(const XCAFPrs_Style& theStyle,
                                                         const TDF_Label&     theAttribLab) const;

private:
  // ---------- PRIVATE FIELDS ----------

  VrmlData_Scene&             myScene;
  double                      myScale;
  NCollection_List<ShapeData> myShapes;

  double                                                            myDeflection;
  double                                                            myDeflAngle;
  NCollection_DataMap<TopoDS_Shape, occ::handle<VrmlData_Geometry>> myRelMap;

  // ---------- PRIVATE METHODS ----------
  void operator=(const VrmlData_ShapeConvert&) = delete;
};

#endif
