// Copyright (c) 1994-1999 Matra Datavision
// Copyright (c) 1999-2016 OPEN CASCADE SAS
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

#ifndef _BRepClass3d_BndBoxTree_HeaderFile
#define _BRepClass3d_BndBoxTree_HeaderFile

#include <NCollection_LinearVector.hxx>
#include <Standard.hxx>
#include <NCollection_UBTreeFiller.hxx>
#include <NCollection_UBTree.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <NCollection_IndexedMap.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>
#include <Geom_Line.hxx>
#include <Bnd_Box.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <Precision.hxx>

#include <utility>

// Typedef to reduce code complexity.

// Class representing tree selector for point object.
class BRepClass3d_BndBoxTreeSelectorPoint : public NCollection_UBTree<int, Bnd_Box>::Selector
{
public:
  BRepClass3d_BndBoxTreeSelectorPoint(
    const NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>& theMapOfShape)
      : myMapOfShape(theMapOfShape)
  {
  }

  bool Reject(const Bnd_Box& theBox) const override { return (theBox.IsOut(myP)); }

  bool Accept(const int& theObj) override;

  // Sets current point for boxes-point collisions.
  void SetCurrentPoint(const gp_Pnt& theP) { myP = theP; }

private:
  BRepClass3d_BndBoxTreeSelectorPoint(const BRepClass3d_BndBoxTreeSelectorPoint&) = delete;
  BRepClass3d_BndBoxTreeSelectorPoint& operator=(const BRepClass3d_BndBoxTreeSelectorPoint&) =
    delete;

private:
  const NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>&
         myMapOfShape; // shapes (vertices + edges)
  gp_Pnt myP;
};

//! Collects edge and vertex parameters along a classification line.
//! Results keep traversal order and are read after selection.
class BRepClass3d_BndBoxTreeSelectorLine : public NCollection_UBTree<int, Bnd_Box>::Selector
{
public:
  struct EdgeParam
  {
    TopoDS_Edge Edge;          //!< Edge that meets the line within its tolerance.
    double      Parameter;     //!< Parameter on Edge.
    double      LineParameter; //!< Parameter on the classification line.
  };

  struct VertParam
  {
    TopoDS_Vertex Vertex;        //!< Vertex within its tolerance of the line.
    double        LineParameter; //!< Parameter of the vertex projection on the line.
  };

public:
  BRepClass3d_BndBoxTreeSelectorLine(
    const NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>& theMapOfShape)
      : myMapOfShape(theMapOfShape),
        myIsValid(true)
  {
  }

  bool Reject(const Bnd_Box& theBox) const override { return (theBox.IsOut(myL)); }

  Standard_EXPORT bool Accept(const int& theObj) override;

  // Sets current line for boxes-line collisions
  void SetCurrentLine(const gp_Lin& theL, const double theMaxParam)
  {
    myL = theL;
    myLC.Load(new Geom_Line(theL), -Precision::PConfusion(), theMaxParam);
  }

  //! Returns borrowed edge results in traversal order.
  //! Element references remain valid until Accept or ClearResults.
  const NCollection_LinearVector<EdgeParam>& EdgeParameters() const { return myEdgeParams; }

  //! Returns borrowed vertex results in traversal order.
  //! Element references remain valid until Accept or ClearResults.
  const NCollection_LinearVector<VertParam>& VertexParameters() const { return myVertexParams; }

  //! Clears results and resets validity, retaining capacity.
  void ClearResults()
  {
    myEdgeParams.Clear(false);
    myVertexParams.Clear(false);
    myIsValid = true;
  }

  //! Returns TRUE if correct classification is possible
  bool IsCorrect() const { return myIsValid; }

private:
  BRepClass3d_BndBoxTreeSelectorLine(const BRepClass3d_BndBoxTreeSelectorLine&)            = delete;
  BRepClass3d_BndBoxTreeSelectorLine& operator=(const BRepClass3d_BndBoxTreeSelectorLine&) = delete;

private:
  const NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>&
                                      myMapOfShape; // shapes (vertices + edges)
  gp_Lin                              myL;
  NCollection_LinearVector<EdgeParam> myEdgeParams;   //!< Edge results in traversal order.
  NCollection_LinearVector<VertParam> myVertexParams; //!< Vertex results in traversal order.
  GeomAdaptor_Curve                   myLC;
  NCollection_LinearVector<std::pair<double, double>>
       myRanges; // scratch: edge ranges near the line
  bool myIsValid;
};

#endif
