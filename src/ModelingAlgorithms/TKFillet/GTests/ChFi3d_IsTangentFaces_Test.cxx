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

#include <ChFi3d.hxx>
#include <BRep_Builder.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRep_Tool.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <Geom_Plane.hxx>
#include <Geom_Surface.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <TopLoc_Location.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <Geom2d_Line.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <NCollection_Array2.hxx>
#include <Precision.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax3.hxx>
#include <gp_Pln.hxx>
#include <gtest/gtest.h>
#include <cmath>
#include <limits>

namespace
{
struct ChFi3d_TestFaces
{
  TopoDS_Edge Edge;
  TopoDS_Face First;
  TopoDS_Face Second;

  ChFi3d_TestFaces(double theCurvature = 0.0);
};

//==================================================================================================

ChFi3d_TestFaces::ChFi3d_TestFaces(double theCurvature)
{
  First = BRepBuilderAPI_MakeFace(gp_Pln(gp::XOY()), 0.0, 1.0, -1.0, 0.0).Face();
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 3);
  for (int i = 1; i <= 2; ++i)
  {
    aPoles(i, 1) = gp_Pnt(i - 1.0, 0.0, 0.0);
    aPoles(i, 2) = gp_Pnt(i - 1.0, 0.5, 0.0);
    aPoles(i, 3) = gp_Pnt(i - 1.0, 1.0, 0.5 * theCurvature);
  }
  occ::handle<Geom_Surface> aSurface = new Geom_BezierSurface(aPoles);
  Second = BRepBuilderAPI_MakeFace(aSurface, Precision::Confusion()).Face();
  Edge   = BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(1, 0, 0)).Edge();
  occ::handle<Geom2d_Curve> aPCurve = new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0));
  BRep_Builder              aBuilder;
  aBuilder.UpdateEdge(Edge, aPCurve, First, Precision::Confusion());
  aBuilder.UpdateEdge(Edge, aPCurve, Second, Precision::Confusion());
  aBuilder.Range(Edge, 0.0, 1.0);
}
} // namespace

TEST(ChFi3d_IsTangentFacesTest, PlanesAndCurvatureMismatch)
{
  ChFi3d_TestFaces aFlat;
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFlat.Edge,
                                     aFlat.First,
                                     aFlat.Second,
                                     GeomAbs_G1,
                                     Precision::Angular()));
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFlat.Edge,
                                     aFlat.First,
                                     aFlat.Second,
                                     GeomAbs_G2,
                                     Precision::Angular()));
  ChFi3d_TestFaces aCurved(1.0);
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aCurved.Edge,
                                     aCurved.First,
                                     aCurved.Second,
                                     GeomAbs_G1,
                                     Precision::Angular()));
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aCurved.Edge,
                                      aCurved.First,
                                      aCurved.Second,
                                      GeomAbs_G2,
                                      Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, MissingFaceIsNotTangent)
{
  const ChFi3d_TestFaces aFaces;
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge, aFaces.First, TopoDS_Face()));
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge, TopoDS_Face(), aFaces.Second));
  EXPECT_FALSE(ChFi3d::IsTangentFaces(TopoDS_Edge(), aFaces.First, aFaces.Second));
}

TEST(ChFi3d_IsTangentFacesTest, FilletEndsWhereFaceMeetsItself)
{
  // One corner of the slot's end is on the cone's rim, (12, 16) on a radius of 20, the other inside
  // it: the bottom face goes round the slot's end and meets itself at the first.
  const TopoDS_Shape aCone = BRepPrimAPI_MakeCone(20.0, 25.0, 10.0).Shape();
  const TopoDS_Shape aSlot = BRepPrimAPI_MakeBox(gp_Pnt(4, 0, -1), gp_Pnt(12, 16, 4)).Shape();
  const TopoDS_Shape aPart = BRepAlgoAPI_Cut(aCone, aSlot).Shape();
  ASSERT_TRUE(BRepCheck_Analyzer(aPart).IsValid());

  // The slot's edge that runs to that corner.
  TopoDS_Edge anEdge;
  for (TopExp_Explorer anExp(aPart, TopAbs_EDGE); anExp.More() && anEdge.IsNull(); anExp.Next())
  {
    const TopoDS_Edge&      aCandidate = TopoDS::Edge(anExp.Current());
    const BRepAdaptor_Curve aCurve(aCandidate);
    const gp_Pnt aMiddle = aCurve.Value((aCurve.FirstParameter() + aCurve.LastParameter()) / 2.0);
    if (aMiddle.IsEqual(gp_Pnt(12, 8, 0), Precision::Confusion()))
    {
      anEdge = aCandidate;
    }
  }
  ASSERT_FALSE(anEdge.IsNull());

  BRepFilletAPI_MakeFillet aFillet(aPart);
  aFillet.Add(1.0, anEdge);
  aFillet.Build();
  ASSERT_TRUE(aFillet.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
}

TEST(ChFi3d_IsTangentFacesTest, StoredRegularityDoesNotOverrideOrientation)
{
  ChFi3d_TestFaces aFaces;
  BRep_Builder().Continuity(aFaces.Edge, aFaces.First, aFaces.Second, GeomAbs_G1);
  aFaces.Second.Reverse();
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
  aFaces.First.Reverse();
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                     aFaces.First,
                                     aFaces.Second,
                                     GeomAbs_G1,
                                     Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, RejectInvalidRepresentations)
{
  ChFi3d_TestFaces aFaces;
  EXPECT_FALSE(ChFi3d::IsTangentFaces(TopoDS_Edge(),
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      TopoDS_Face(),
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_C2,
                                      Precision::Angular()));
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.First,
                                      GeomAbs_G1,
                                      Precision::Angular()));
  BRep_Builder aBuilder;
  aBuilder.Range(aFaces.Edge, aFaces.Second, 0.0, 0.5);
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, UnsetRepresentationFlags)
{
  ChFi3d_TestFaces aFaces;
  BRep_Builder     aBuilder;
  for (const bool isSameParameter : {false, true})
  {
    for (const bool isSameRange : {false, true})
    {
      aBuilder.SameParameter(aFaces.Edge, isSameParameter);
      aBuilder.SameRange(aFaces.Edge, isSameRange);
      EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                         aFaces.First,
                                         aFaces.Second,
                                         GeomAbs_G1,
                                         Precision::Angular()));
      EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                         aFaces.First,
                                         aFaces.Second,
                                         GeomAbs_G2,
                                         Precision::Angular()));
      aFaces.Second.Reverse();
      EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                          aFaces.First,
                                          aFaces.Second,
                                          GeomAbs_G1,
                                          Precision::Angular()));
      aFaces.Second.Reverse();
    }
  }
}

TEST(ChFi3d_IsTangentFacesTest, DegenerateEdgeWithDefinedNormals)
{
  ChFi3d_TestFaces aFaces;
  BRep_Builder     aBuilder;
  aBuilder.MakeEdge(aFaces.Edge);
  NCollection_Array1<gp_Pnt2d> aPoles(1, 2);
  aPoles.Init(gp_Pnt2d(0.0, 0.0));
  occ::handle<Geom2d_Curve> aPCurve = new Geom2d_BezierCurve(aPoles);
  aBuilder.UpdateEdge(aFaces.Edge, aPCurve, aFaces.First, Precision::Confusion());
  aBuilder.UpdateEdge(aFaces.Edge, aPCurve, aFaces.Second, Precision::Confusion());
  aBuilder.Range(aFaces.Edge, 0.0, 1.0);
  aBuilder.Degenerated(aFaces.Edge, true);
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                     aFaces.First,
                                     aFaces.Second,
                                     GeomAbs_G1,
                                     Precision::Angular()));
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                     aFaces.First,
                                     aFaces.Second,
                                     GeomAbs_G2,
                                     Precision::Angular()));
  aFaces.Second.Reverse();
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, CylinderSeam)
{
  const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(1.0, 2.0).Shape();
  bool               hasSeam   = false;
  for (TopExp_Explorer aFaces(aCylinder, TopAbs_FACE); aFaces.More(); aFaces.Next())
  {
    const TopoDS_Face aFace = TopoDS::Face(aFaces.Current());
    for (TopExp_Explorer anEdges(aFace, TopAbs_EDGE); anEdges.More(); anEdges.Next())
    {
      TopoDS_Edge anEdge = TopoDS::Edge(anEdges.Current());
      if (!BRep_Tool::IsClosed(anEdge, aFace))
      {
        continue;
      }
      hasSeam = true;
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace, aFace, GeomAbs_G1, Precision::Angular()));
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace, aFace, GeomAbs_G2, Precision::Angular()));
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace, aFace, GeomAbs_G2));
      anEdge.Reverse();
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace, aFace, GeomAbs_G1, Precision::Angular()));
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace, aFace, GeomAbs_G2));
    }
  }
  EXPECT_TRUE(hasSeam);
}

TEST(ChFi3d_IsTangentFacesTest, NarrowSplineSpan)
{
  ChFi3d_TestFaces           aFaces;
  NCollection_Array2<gp_Pnt> aPoles(1, 5, 1, 2);
  const double               aKnotsData[] = {0.0, 0.501, 0.502, 0.503, 1.0};
  NCollection_Array1<double> aUKnots(1, 5), aVKnots(1, 2);
  NCollection_Array1<int>    aUMults(1, 5), aVMults(1, 2);
  for (int i = 1; i <= 5; ++i)
  {
    aUKnots(i)   = aKnotsData[i - 1];
    aUMults(i)   = i == 1 || i == 5 ? 2 : 1;
    aPoles(i, 1) = gp_Pnt(aUKnots(i), 0.0, 0.0);
    aPoles(i, 2) = gp_Pnt(aUKnots(i), 1.0, i == 3 ? 1.0 : 0.0);
  }
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  aVMults.Init(2);
  occ::handle<Geom_Surface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1);
  aFaces.Second = BRepBuilderAPI_MakeFace(aSurface, Precision::Confusion()).Face();
  BRep_Builder aBuilder;
  aBuilder.UpdateEdge(aFaces.Edge,
                      new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)),
                      aFaces.Second,
                      Precision::Confusion());
  aBuilder.Range(aFaces.Edge, aFaces.Second, 0.0, 1.0);
  // The common edge is straight. Curve deflection sampling cannot see the
  // transverse normal variation confined to [0.501, 0.503].
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, InteriorSingularityIsNotSkipped)
{
  ChFi3d_TestFaces           aFaces;
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  const double               aWidths[] = {1.0, -1.0, 1.0};
  for (int i = 1; i <= 3; ++i)
  {
    aPoles(i, 1) = gp_Pnt(0.5 * (i - 1), 0.0, 0.0);
    aPoles(i, 2) = gp_Pnt(0.5 * (i - 1), aWidths[i - 1], 0.0);
  }
  occ::handle<Geom_Surface> aSurface = new Geom_BezierSurface(aPoles);
  aFaces.Second = BRepBuilderAPI_MakeFace(aSurface, Precision::Confusion()).Face();
  BRep_Builder aBuilder;
  aBuilder.UpdateEdge(aFaces.Edge,
                      new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)),
                      aFaces.Second,
                      Precision::Confusion());
  aBuilder.Range(aFaces.Edge, aFaces.Second, 0.0, 1.0);
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, LocatedFaces)
{
  ChFi3d_TestFaces aFaces;
  gp_Trsf          aTransform;
  aTransform.SetRotation(gp_Ax1(gp::Origin(), gp_Dir(1, 2, 3)), 0.87);
  aTransform.SetTranslationPart(gp_Vec(12, -34, 56));
  const TopLoc_Location aLocation(aTransform);
  aFaces.Edge.Move(aLocation);
  aFaces.First.Move(aLocation);
  aFaces.Second.Move(aLocation);
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge, aFaces.First, aFaces.Second, GeomAbs_G2));
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                     aFaces.First,
                                     aFaces.Second,
                                     GeomAbs_G2,
                                     Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, SphereSeamAllowsSingularEndpoints)
{
  const TopoDS_Shape aSphere = BRepPrimAPI_MakeSphere(1.0).Shape();
  bool               hasSeam = false;
  for (TopExp_Explorer aFaces(aSphere, TopAbs_FACE); aFaces.More(); aFaces.Next())
  {
    const TopoDS_Face aFace = TopoDS::Face(aFaces.Current());
    for (TopExp_Explorer anEdges(aFace, TopAbs_EDGE); anEdges.More(); anEdges.Next())
    {
      const TopoDS_Edge anEdge = TopoDS::Edge(anEdges.Current());
      if (BRep_Tool::Degenerated(anEdge))
      {
        EXPECT_FALSE(
          ChFi3d::IsTangentFaces(anEdge, aFace, aFace, GeomAbs_G1, Precision::Angular()));
      }
      else if (BRep_Tool::IsClosed(anEdge, aFace))
      {
        hasSeam = true;
        EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace, aFace, GeomAbs_G1, Precision::Angular()));
        EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace, aFace, GeomAbs_G2, Precision::Angular()));
      }
    }
  }
  EXPECT_TRUE(hasSeam);
}

TEST(ChFi3d_IsTangentFacesTest, StoredRegularityDoesNotHideGeometryMismatch)
{
  ChFi3d_TestFaces aFaces;
  BRep_Builder().Continuity(aFaces.Edge, aFaces.First, aFaces.Second, GeomAbs_G1);
  occ::handle<Geom_Surface> aSurface = BRep_Tool::Surface(aFaces.Second);
  aSurface->Rotate(gp_Ax1(gp::Origin(), gp::DX()), 0.2);
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
  aSurface->Rotate(gp_Ax1(gp::Origin(), gp::DX()), -0.2);
  aSurface->Translate(gp_Vec(0, 0, 0.01));
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, MissingPCurve)
{
  ChFi3d_TestFaces aFaces;
  BRep_Builder().UpdateEdge(aFaces.Edge,
                            occ::handle<Geom2d_Curve>(),
                            aFaces.Second,
                            Precision::Confusion());
  EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                      aFaces.First,
                                      aFaces.Second,
                                      GeomAbs_G1,
                                      Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, SeamOnDistinctFaces)
{
  const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(1.0, 2.0).Shape();
  bool               hasSeam   = false;
  for (TopExp_Explorer aFaces(aCylinder, TopAbs_FACE); aFaces.More(); aFaces.Next())
  {
    TopoDS_Face aFace1 = TopoDS::Face(aFaces.Current());
    for (TopExp_Explorer anEdges(aFace1, TopAbs_EDGE); anEdges.More(); anEdges.Next())
    {
      TopoDS_Edge anEdge = TopoDS::Edge(anEdges.Current());
      if (!BRep_Tool::IsClosed(anEdge, aFace1))
      {
        continue;
      }
      hasSeam            = true;
      TopoDS_Face aFace2 = TopoDS::Face(aFace1.EmptyCopied());
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace1, aFace2, GeomAbs_G2, Precision::Angular()));
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace1, aFace2, GeomAbs_G2));
      // The special branch requires an edge occurrence in the first face.
      EXPECT_FALSE(
        ChFi3d::IsTangentFaces(anEdge, aFace2, aFace1, GeomAbs_G1, Precision::Angular()));
      EXPECT_FALSE(ChFi3d::IsTangentFaces(anEdge, aFace2, aFace1, GeomAbs_G2));
      anEdge.Reverse();
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace1, aFace2, GeomAbs_G1, Precision::Angular()));
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace1, aFace2, GeomAbs_G2));
      aFace1.Reverse();
      aFace2.Reverse();
      EXPECT_TRUE(ChFi3d::IsTangentFaces(anEdge, aFace1, aFace2, GeomAbs_G1, Precision::Angular()));
      aFace1.Reverse();
    }
  }
  EXPECT_TRUE(hasSeam);
}

TEST(ChFi3d_IsTangentFacesTest, DifferentSurfaceLocations)
{
  ChFi3d_TestFaces aFaces;
  const gp_Vec     aShift(12, -34, 56);
  BRep_Tool::Surface(aFaces.Second)->Translate(-aShift);
  gp_Trsf aPlacement;
  aPlacement.SetTranslation(aShift);
  aFaces.Second.Move(TopLoc_Location(aPlacement));
  BRep_Builder aBuilder;
  aBuilder.UpdateEdge(aFaces.Edge,
                      new Geom2d_Line(gp_Pnt2d(0, 0), gp_Dir2d(1, 0)),
                      aFaces.Second,
                      Precision::Confusion());
  aBuilder.Range(aFaces.Edge, aFaces.Second, 0.0, 1.0);
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge, aFaces.First, aFaces.Second, GeomAbs_G2));
  EXPECT_TRUE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                     aFaces.First,
                                     aFaces.Second,
                                     GeomAbs_G2,
                                     Precision::Angular()));
}

TEST(ChFi3d_IsTangentFacesTest, AngularToleranceBoundary)
{
  for (double aTolerance : {Precision::Angular(), 1.e-8, 0.025})
  {
    for (double aFactor : {0.9, 1.1})
    {
      ChFi3d_TestFaces aFaces;
      const double     anAngle = aFactor * aTolerance;
      BRep_Tool::Surface(aFaces.Second)->Rotate(gp_Ax1(gp::Origin(), gp::DX()), anAngle);
      for (GeomAbs_Shape anOrder : {GeomAbs_G1, GeomAbs_G2})
      {
        EXPECT_EQ(
          ChFi3d::IsTangentFaces(aFaces.Edge, aFaces.First, aFaces.Second, anOrder, aTolerance),
          aFactor < 1.0);
      }
    }
  }
}

TEST(ChFi3d_IsTangentFacesTest, ShallowCreasesAreNotTangentByDefault)
{
  for (double anAngle : {1.e-9, 1.e-5, 0.001, 0.05})
  {
    ChFi3d_TestFaces aFaces;
    BRep_Tool::Surface(aFaces.Second)->Rotate(gp_Ax1(gp::Origin(), gp::DX()), anAngle);
    EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                        aFaces.First,
                                        aFaces.Second,
                                        GeomAbs_G1,
                                        Precision::Angular()));
    EXPECT_FALSE(ChFi3d::IsTangentFaces(aFaces.Edge,
                                        aFaces.First,
                                        aFaces.Second,
                                        GeomAbs_G2,
                                        Precision::Angular()));
    EXPECT_TRUE(
      ChFi3d::IsTangentFaces(aFaces.Edge, aFaces.First, aFaces.Second, GeomAbs_G1, 0.075));
  }
}

TEST(ChFi3d_IsTangentFacesTest, InvalidAngularTolerance)
{
  ChFi3d_TestFaces aFaces;
  for (double aTolerance : {-1.0,
                            M_PI / 2.0,
                            std::numeric_limits<double>::quiet_NaN(),
                            std::numeric_limits<double>::infinity()})
  {
    EXPECT_FALSE(
      ChFi3d::IsTangentFaces(aFaces.Edge, aFaces.First, aFaces.Second, GeomAbs_G1, aTolerance));
  }
}

TEST(ChFi3d_IsTangentFacesTest, ShallowCreaseFilletAndChamfer)
{
  for (double anAngle : {0.001, 0.005, 0.02, 0.05})
  {
    SCOPED_TRACE(anAngle);
    BRepBuilderAPI_MakePolygon aPolygon;
    aPolygon.Add(gp_Pnt(-10, 0, 0));
    aPolygon.Add(gp_Pnt(0, 0, 0));
    aPolygon.Add(gp_Pnt(10, -10 * std::tan(anAngle), 0));
    aPolygon.Add(gp_Pnt(10, -10, 0));
    aPolygon.Add(gp_Pnt(-10, -10, 0));
    aPolygon.Close();
    const TopoDS_Shape aShape =
      BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(aPolygon.Wire()).Face(), gp_Vec(0, 0, 10))
        .Shape();
    ASSERT_TRUE(BRepCheck_Analyzer(aShape).IsValid());
    TopoDS_Edge aCrease;
    for (TopExp_Explorer anEdges(aShape, TopAbs_EDGE); anEdges.More(); anEdges.Next())
    {
      const TopoDS_Edge anEdge = TopoDS::Edge(anEdges.Current());
      BRepAdaptor_Curve aCurve(anEdge);
      const gp_Pnt      aStart = aCurve.EvalD0(aCurve.FirstParameter());
      const gp_Pnt      anEnd  = aCurve.EvalD0(aCurve.LastParameter());
      if (std::abs(aStart.X()) < Precision::Confusion()
          && std::abs(aStart.Y()) < Precision::Confusion()
          && std::abs(anEnd.X()) < Precision::Confusion()
          && std::abs(anEnd.Y()) < Precision::Confusion())
      {
        aCrease = anEdge;
        break;
      }
    }
    ASSERT_FALSE(aCrease.IsNull());
    for (double aPropagationAngle : {1.e-4, 0.2})
    {
      BRepFilletAPI_MakeFillet aFillet(aShape);
      aFillet.SetParams(aPropagationAngle, 1.e-4, 1.e-5, 1.e-4, 1.e-5, 1.e-3);
      aFillet.Add(0.5, aCrease);
      ASSERT_EQ(aFillet.NbContours(), 1);
      aFillet.Build();
      ASSERT_TRUE(aFillet.IsDone());
      EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
    }
    BRepFilletAPI_MakeChamfer aChamfer(aShape);
    aChamfer.Add(0.5, aCrease);
    ASSERT_EQ(aChamfer.NbContours(), 1);
    aChamfer.Build();
    ASSERT_TRUE(aChamfer.IsDone());
    EXPECT_TRUE(BRepCheck_Analyzer(aChamfer.Shape()).IsValid());
  }
}

//==================================================================================================

TEST(ChFi3d_IsTangentFacesTest, ConstructionContinuityAndGeometricTangency)
{
  for (const double anAngle : {0.0, 0.03, 0.2})
  {
    ChFi3d_TestFaces aFaces;
    BRep_Tool::Surface(aFaces.Second)->Rotate(gp_Ax1(gp::Origin(), gp::DX()), anAngle);
    for (const GeomAbs_Shape anOrder : {GeomAbs_G1, GeomAbs_G2})
    {
      EXPECT_EQ(ChFi3d::IsTangentFaces(aFaces.Edge, aFaces.First, aFaces.Second, anOrder),
                anAngle != 0.2);
      EXPECT_EQ(ChFi3d::IsTangentFaces(aFaces.Edge,
                                       aFaces.First,
                                       aFaces.Second,
                                       anOrder,
                                       Precision::Angular()),
                anAngle == 0.0);
    }
  }
}

//==================================================================================================

TEST(ChFi3d_IsTangentFacesTest, ConstructionContinuityDoesNotUseGuideTolerance)
{
  BRepOffsetAPI_ThruSections aLoft(true, true);
  for (int aSectionIndex = 0; aSectionIndex < 3; ++aSectionIndex)
  {
    const double               anAngle = aSectionIndex == 2 ? 0.03 : 0.0;
    const double               aCos = std::cos(anAngle), aSin = std::sin(anAngle);
    const double               aZ = 5.0 * aSectionIndex;
    BRepBuilderAPI_MakePolygon aPolygon;
    aPolygon.Add(gp_Pnt(0, 0, aZ));
    aPolygon.Add(gp_Pnt(10 * aCos, 10 * aSin, aZ));
    aPolygon.Add(gp_Pnt(10 * (aCos - aSin), 10 * (aSin + aCos), aZ));
    aPolygon.Add(gp_Pnt(-10 * aSin, 10 * aCos, aZ));
    aPolygon.Close();
    aLoft.AddWire(aPolygon.Wire());
  }
  aLoft.Build();
  ASSERT_TRUE(aLoft.IsDone());
  ASSERT_TRUE(BRepCheck_Analyzer(aLoft.Shape()).IsValid());
  TopoDS_Edge aGuide;
  for (TopExp_Explorer anEdges(aLoft.Shape(), TopAbs_EDGE); anEdges.More(); anEdges.Next())
  {
    const TopoDS_Edge anEdge = TopoDS::Edge(anEdges.Current());
    BRepAdaptor_Curve aCurve(anEdge);
    const gp_Pnt      aFirst = aCurve.EvalD0(aCurve.FirstParameter());
    const gp_Pnt      aLast  = aCurve.EvalD0(aCurve.LastParameter());
    if (aFirst.Distance(gp_Pnt(0, 0, 0)) < Precision::Confusion()
        && aLast.Distance(gp_Pnt(0, 0, 5)) < Precision::Confusion())
    {
      aGuide = anEdge;
      break;
    }
  }
  ASSERT_FALSE(aGuide.IsNull());
  for (const double aGuideTolerance : {1.e-4, 0.01})
  {
    BRepFilletAPI_MakeFillet aFillet(aLoft.Shape());
    aFillet.SetParams(aGuideTolerance, 1.e-4, 1.e-5, 1.e-4, 1.e-5, 1.e-3);
    aFillet.Add(0.5, aGuide);
    ASSERT_EQ(aFillet.NbContours(), 1);
    EXPECT_EQ(aFillet.NbEdges(1), 2);
    aFillet.Build();
    ASSERT_TRUE(aFillet.IsDone());
    EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
  }
}

//==================================================================================================

TEST(ChFi3d_IsTangentFacesTest, PositionalGapUsesEdgeTolerance)
{
  const double aGapLimit = 2.0 * Precision::Confusion();
  for (const double aGap : {0.5 * aGapLimit,
                            aGapLimit,
                            std::nextafter(aGapLimit, std::numeric_limits<double>::infinity())})
  {
    ChFi3d_TestFaces aFaces;
    BRep_Tool::Surface(aFaces.First)->Translate(gp_Vec(0.0, 0.0, -0.5 * aGap));
    BRep_Tool::Surface(aFaces.Second)->Translate(gp_Vec(0.0, 0.0, 0.5 * aGap));
    for (const GeomAbs_Shape anOrder : {GeomAbs_G1, GeomAbs_G2})
    {
      EXPECT_EQ(ChFi3d::IsTangentFaces(aFaces.Edge,
                                       aFaces.First,
                                       aFaces.Second,
                                       anOrder,
                                       Precision::Angular()),
                aGap <= aGapLimit);
    }
  }
}

//==================================================================================================

TEST(ChFi3d_IsTangentFacesTest, ShallowCreaseContinuesAcrossTangentGuideEdges)
{
  for (const double anAngle : {0.005, 0.02})
  {
    BRepOffsetAPI_ThruSections aLoft(true, true);
    const double               aSideHeight = -10.0 * std::tan(0.5 * anAngle);
    for (int aSection = 0; aSection < 3; ++aSection)
    {
      const double               aZ = 5.0 * aSection;
      BRepBuilderAPI_MakePolygon aPolygon;
      aPolygon.Add(gp_Pnt(-10.0, -5.0, aZ));
      aPolygon.Add(gp_Pnt(10.0, -5.0, aZ));
      aPolygon.Add(gp_Pnt(10.0, aSideHeight, aZ));
      aPolygon.Add(gp_Pnt(0.0, 0.0, aZ));
      aPolygon.Add(gp_Pnt(-10.0, aSideHeight, aZ));
      aPolygon.Close();
      ASSERT_TRUE(aPolygon.IsDone());
      aLoft.AddWire(aPolygon.Wire());
    }
    aLoft.Build();
    ASSERT_TRUE(aLoft.IsDone());
    ASSERT_TRUE(BRepCheck_Analyzer(aLoft.Shape()).IsValid());
    TopoDS_Edge aGuide;
    for (TopExp_Explorer anEdges(aLoft.Shape(), TopAbs_EDGE); anEdges.More(); anEdges.Next())
    {
      const TopoDS_Edge anEdge = TopoDS::Edge(anEdges.Current());
      BRepAdaptor_Curve aCurve(anEdge);
      if (aCurve.EvalD0(aCurve.FirstParameter()).Distance(gp_Pnt(0, 0, 0)) < Precision::Confusion()
          && aCurve.EvalD0(aCurve.LastParameter()).Distance(gp_Pnt(0, 0, 5))
               < Precision::Confusion())
      {
        aGuide = anEdge;
        break;
      }
    }
    ASSERT_FALSE(aGuide.IsNull());
    BRepFilletAPI_MakeFillet aFillet(aLoft.Shape());
    aFillet.Add(0.5, aGuide);
    ASSERT_EQ(aFillet.NbContours(), 1);
    EXPECT_EQ(aFillet.NbEdges(1), 2);
    aFillet.Build();
    ASSERT_TRUE(aFillet.IsDone());
    size_t aNbSolids = 0;
    for (TopExp_Explorer aSolids(aFillet.Shape(), TopAbs_SOLID); aSolids.More(); aSolids.Next())
    {
      ++aNbSolids;
    }
    EXPECT_EQ(aNbSolids, 1u);
    EXPECT_TRUE(BRepCheck_Analyzer(aFillet.Shape()).IsValid());
  }
}
