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

#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepBuilderAPI_MakeShapeOnMesh.hxx>
#include <gp_XYZ.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_DataMap.hxx>
#include <NCollection_IndexedMap.hxx>
#include <Poly_MergeNodesTool.hxx>
#include <ShapeAnalysis_Shell.hxx>
#include <ShapeBuild_ReShape.hxx>
#include <ShapeFix_Shell.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <TopTools_ShapeMapHasher.hxx>

#include <gtest/gtest.h>

#include <array>
#include <random>

namespace
{
// Builds a triangulated shell on integer grid points. Coincident nodes are merged whatever the
// normals, so that BRepBuilderAPI_MakeShapeOnMesh shares the edges between triangles
class TriangleShellBuilder
{
public:
  // Adds the surface of a cube of side theSize at (theX, theY, theZ), each side split in
  // theSize x theSize squares of two triangles
  void AddCube(const int theX, const int theY, const int theZ, const int theSize)
  {
    for (int aSide = 0; aSide < 6; ++aSide)
    {
      const int aLevel = (aSide & 1) ? theSize : 0;
      auto      aPoint = [&](const int theU, const int theV) {
        switch (aSide / 2)
        {
          case 0:
            return gp_XYZ(theX + aLevel, theY + theU, theZ + theV);
          case 1:
            return gp_XYZ(theX + theU, theY + aLevel, theZ + theV);
          default:
            return gp_XYZ(theX + theU, theY + theV, theZ + aLevel);
        }
      };
      for (int i = 0; i < theSize; ++i)
      {
        for (int j = 0; j < theSize; ++j)
        {
          const gp_XYZ aQuad[4] = {aPoint(i, j),
                                   aPoint(i + 1, j),
                                   aPoint(i + 1, j + 1),
                                   aPoint(i, j + 1)};
          myMerger.AddQuad(aQuad);
        }
      }
    }
  }

  void AddTriangle(const gp_XYZ& theA, const gp_XYZ& theB, const gp_XYZ& theC)
  {
    const gp_XYZ aTriangle[3] = {theA, theB, theC};
    myMerger.AddTriangle(aTriangle);
  }

  // Builds a shell of one face per triangle. About half of the faces, picked by a fixed
  // pseudo-random sequence, are reversed so that orientation fixing has work to do
  TopoDS_Shell Shell()
  {
    BRepBuilderAPI_MakeShapeOnMesh aMaker(myMerger.Result());
    aMaker.Build();

    BRep_Builder aBuilder;
    TopoDS_Shell aShell;
    aBuilder.MakeShell(aShell);
    std::minstd_rand aRandom;
    for (TopExp_Explorer anExp(aMaker.Shape(), TopAbs_FACE); anExp.More(); anExp.Next())
    {
      aBuilder.Add(aShell, (aRandom() & 1) ? anExp.Current().Reversed() : anExp.Current());
    }
    return aShell;
  }

private:
  Poly_MergeNodesTool myMerger{M_PI};
};

int countFaces(const TopoDS_Shape& theShape)
{
  int aNb = 0;
  for (TopExp_Explorer anExp(theShape, TopAbs_FACE); anExp.More(); anExp.Next())
  {
    ++aNb;
  }
  return aNb;
}

// A shell whose faces are consistently oriented and leave no free edge
void expectClosedAndOriented(const TopoDS_Shape& theShell)
{
  EXPECT_TRUE(theShell.Closed());
  EXPECT_TRUE(BRep_Tool::IsClosed(theShell));
  ShapeAnalysis_Shell anAnalysis;
  anAnalysis.LoadShells(theShell);
  EXPECT_FALSE(anAnalysis.CheckOrientedShells(theShell, true));
  EXPECT_FALSE(anAnalysis.HasFreeEdges());
}
} // namespace

TEST(ShapeFix_ShellTest, OrientationConflictPreservesDisconnectedFaces)
{
  BRep_Builder aBuilder;
  TopoDS_Edge  aFirst, aSecond, aThird;
  aBuilder.MakeEdge(aFirst);
  aBuilder.MakeEdge(aSecond);
  aBuilder.MakeEdge(aThird);
  TopoDS_Shell aShell;
  aBuilder.MakeShell(aShell);
  for (int i = 0; i < 3; ++i)
  {
    TopoDS_Wire aWire;
    aBuilder.MakeWire(aWire);
    if (i < 2)
    {
      // The shared edges require opposite choices for the second face.
      aBuilder.Add(aWire, aFirst);
      aBuilder.Add(aWire, i == 0 ? aSecond : aSecond.Reversed());
    }
    else
    {
      aBuilder.Add(aWire, aThird);
    }
    TopoDS_Face aFace;
    aBuilder.MakeFace(aFace);
    aBuilder.Add(aFace, aWire);
    aBuilder.Add(aShell, aFace);
  }

  ShapeFix_Shell                        aFix(aShell);
  const occ::handle<ShapeBuild_ReShape> aContext = new ShapeBuild_ReShape;
  aFix.SetContext(aContext);
  ASSERT_TRUE(aFix.FixFaceOrientation(aShell));
  EXPECT_TRUE(aFix.Status(ShapeExtend_FAIL));
  EXPECT_TRUE(aFix.Status(ShapeExtend_DONE2));
  EXPECT_EQ(aFix.ErrorFaces().NbChildren(), 1);
  EXPECT_EQ(aFix.NbShells(), 3);
  EXPECT_TRUE(aContext->Apply(aShell).IsSame(aFix.Shape()));
  NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> aFaces;
  TopExp::MapShapes(aShell, TopAbs_FACE, aFaces);
  for (TopExp_Explorer anExp(aFix.Shape(), TopAbs_SHELL); anExp.More(); anExp.Next())
  {
    EXPECT_EQ(anExp.Current().NbChildren(), 1);
    TopExp_Explorer aFace(anExp.Current(), TopAbs_FACE);
    ASSERT_TRUE(aFace.More());
    EXPECT_TRUE(aFaces.RemoveKey(aFace.Current()));
  }
  EXPECT_TRUE(aFaces.IsEmpty());

  aFix.Init(aShell);
  EXPECT_FALSE(aFix.Status(ShapeExtend_FAIL));
  EXPECT_TRUE(aFix.ErrorFaces().IsNull());
}

// One extra triangle on an edge of a closed triangulated cube makes that edge shared by three
// faces, which switches GetShells to multi-connexity mode. The cube must still come out as one
// closed, consistently oriented shell, and the extra triangle as a shell of its own
TEST(ShapeFix_ShellTest, FixFaceOrientation_OverSharedEdge_SplitsFin)
{
  const int            aSize = 12;
  TriangleShellBuilder aBuilder;
  aBuilder.AddCube(0, 0, 0, aSize);
  const int aNbCubeFaces = 12 * aSize * aSize;
  aBuilder.AddTriangle(gp_XYZ(0, 0, 0), gp_XYZ(1, 1, 0), gp_XYZ(0.5, 0.5, -1.0));

  ShapeFix_Shell aFix;
  aFix.FixFaceOrientation(aBuilder.Shell(), true, false);

  ASSERT_EQ(aFix.NbShells(), 2);
  const TopoDS_Shape aResult = aFix.Shape();
  EXPECT_EQ(aResult.ShapeType(), TopAbs_COMPOUND);
  EXPECT_EQ(countFaces(aResult), aNbCubeFaces + 1);

  int aNbClosed = 0;
  for (TopExp_Explorer anExp(aResult, TopAbs_SHELL); anExp.More(); anExp.Next())
  {
    const TopoDS_Shape& aShell = anExp.Current();
    if (countFaces(aShell) == aNbCubeFaces)
    {
      expectClosedAndOriented(aShell);
      ++aNbClosed;
    }
    else
    {
      EXPECT_EQ(countFaces(aShell), 1);
      EXPECT_FALSE(BRep_Tool::IsClosed(aShell));
    }
  }
  EXPECT_EQ(aNbClosed, 1);
}

// Two triangulated cubes touching along a line of grid edges, each of which has four faces. Both
// cubes must be closed off as separate shells, so the shell under construction has to restart
// cleanly after the first one closes
TEST(ShapeFix_ShellTest, FixFaceOrientation_CubesSharingEdge_TwoClosedShells)
{
  const int            aSize = 6;
  TriangleShellBuilder aBuilder;
  aBuilder.AddCube(0, 0, 0, aSize);
  const int aNbCubeFaces = 12 * aSize * aSize;
  aBuilder.AddCube(aSize, aSize, 0, aSize);

  ShapeFix_Shell aFix;
  aFix.FixFaceOrientation(aBuilder.Shell(), true, false);

  ASSERT_EQ(aFix.NbShells(), 2);
  const TopoDS_Shape aResult = aFix.Shape();
  EXPECT_EQ(countFaces(aResult), 2 * aNbCubeFaces);
  for (TopExp_Explorer anExp(aResult, TopAbs_SHELL); anExp.More(); anExp.Next())
  {
    EXPECT_EQ(countFaces(anExp.Current()), aNbCubeFaces);
    expectClosedAndOriented(anExp.Current());
  }
}

// 6,913 faces with an edge shared by three of them. Checking the whole shell under construction
// for closedness after each added face makes this quadratic in the face count
TEST(ShapeFix_ShellTest, FixFaceOrientation_OverSharedEdge_ManyFaces)
{
  const int            aSize = 24;
  TriangleShellBuilder aBuilder;
  aBuilder.AddCube(0, 0, 0, aSize);
  const int aNbCubeFaces = 12 * aSize * aSize;
  aBuilder.AddTriangle(gp_XYZ(0, 0, 0), gp_XYZ(1, 1, 0), gp_XYZ(0.5, 0.5, -1.0));

  ShapeFix_Shell aFix;
  aFix.FixFaceOrientation(aBuilder.Shell(), true, false);

  ASSERT_EQ(aFix.NbShells(), 2);
  int aNbClosed = 0;
  for (TopExp_Explorer anExp(aFix.Shape(), TopAbs_SHELL); anExp.More(); anExp.Next())
  {
    if (countFaces(anExp.Current()) == aNbCubeFaces)
    {
      expectClosedAndOriented(anExp.Current());
      ++aNbClosed;
    }
  }
  EXPECT_EQ(aNbClosed, 1);
}

//==================================================================================================

// Edge without common vertices with its wire has arbitrary direction there.
// Other edges define face orientation.
TEST(ShapeFix_ShellTest, FixFaceOrientation_EdgeUnlinkedInWires_OneClosedShell)
{
  BRep_Builder                 aBuilder;
  std::array<TopoDS_Vertex, 6> aVertices;
  for (size_t anIdx = 0; anIdx < aVertices.size(); ++anIdx)
  {
    aBuilder.MakeVertex(aVertices[anIdx]);
  }
  const auto aMakeEdge = [&](const int theFirst, const int theLast) {
    TopoDS_Edge anEdge;
    aBuilder.MakeEdge(anEdge);
    aBuilder.Add(anEdge, aVertices[theFirst].Oriented(TopAbs_FORWARD));
    aBuilder.Add(anEdge, aVertices[theLast].Oriented(TopAbs_REVERSED));
    return anEdge;
  };

  // Tetrahedron with outward faces. Last two faces have same extra edge 4-5.
  const int                       aTriangles[4][3] = {{0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {0, 3, 2}};
  const TopoDS_Edge               anUnlinkedEdge   = aMakeEdge(4, 5);
  NCollection_Array2<TopoDS_Edge> anEdges(0, 3, 0, 3);
  for (int aFirst = 0; aFirst < 4; ++aFirst)
  {
    for (int aLast = aFirst + 1; aLast < 4; ++aLast)
    {
      anEdges.SetValue(aFirst, aLast, aMakeEdge(aFirst, aLast));
      anEdges.SetValue(aLast, aFirst, TopoDS::Edge(anEdges.Value(aFirst, aLast).Reversed()));
    }
  }

  for (int aReversedFace = 0; aReversedFace <= 4; ++aReversedFace)
  {
    TopoDS_Shell aShell;
    aBuilder.MakeShell(aShell);
    for (int aFaceIdx = 0; aFaceIdx < 4; ++aFaceIdx)
    {
      const int (&aNodes)[3] = aTriangles[aFaceIdx];
      TopoDS_Wire aWire;
      aBuilder.MakeWire(aWire);
      for (int aCorner = 0; aCorner < 3; ++aCorner)
      {
        aBuilder.Add(aWire, anEdges.Value(aNodes[aCorner], aNodes[(aCorner + 1) % 3]));
      }
      if (aFaceIdx >= 2)
      {
        aBuilder.Add(aWire, anUnlinkedEdge);
      }
      TopoDS_Face aFace;
      aBuilder.MakeFace(aFace);
      aBuilder.Add(aFace, aWire);
      aBuilder.Add(aShell, aFaceIdx == aReversedFace ? aFace.Reversed() : aFace);
    }

    ShapeFix_Shell aFix;
    aFix.FixFaceOrientation(aShell);
    EXPECT_EQ(aFix.NbShells(), 1) << "reversed face " << aReversedFace;
    EXPECT_TRUE(aFix.ErrorFaces().IsNull()) << "reversed face " << aReversedFace;

    NCollection_DataMap<TopoDS_Shape, int, TopTools_ShapeMapHasher> aBalance;
    int                                                             aNbFaces = 0;
    for (TopExp_Explorer aFaceExp(aFix.Shape(), TopAbs_FACE); aFaceExp.More(); aFaceExp.Next())
    {
      ++aNbFaces;
      for (TopExp_Explorer anExp(aFaceExp.Current(), TopAbs_EDGE); anExp.More(); anExp.Next())
      {
        aBalance.TryBound(anExp.Current(), 0) +=
          anExp.Current().Orientation() == TopAbs_FORWARD ? 1 : -1;
      }
    }
    EXPECT_EQ(aNbFaces, 4);
    for (const auto& [anEdge, aSum] : aBalance.Items())
    {
      if (!anEdge.IsSame(anUnlinkedEdge))
      {
        EXPECT_EQ(aSum, 0) << "reversed face " << aReversedFace;
      }
    }
  }
}
