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
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <Geom_SphericalSurface.hxx>
#include <HLRAlgo_Projector.hxx>
#include <HLRAlgo_PolyAlgo.hxx>
#include <HLRAlgo_PolyShellData.hxx>
#include <HLRAlgo_PolyData.hxx>
#include <HLRAlgo_PolyMask.hxx>
#include <HLRBRep_PolyAlgo.hxx>
#include <HLRBRep_PolyHLRToShape.hxx>
#include <Poly_PolygonOnTriangulation.hxx>
#include <Poly_Triangulation.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>
#include <Precision.hxx>
#include <TopLoc_Location.hxx>
#include <gp_Ax3.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Pnt.hxx>
#include <gp_Ax2.hxx>
#include <gp.hxx>
#include <Poly_Triangle.hxx>
#include <HLRAlgo_TriangleData.hxx>
#include <gp_Dir.hxx>
#include <gp_XYZ.hxx>
#include <Geom_BezierSurface.hxx>
#include <NCollection_Array2.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <Geom2d_Curve.hxx>

#include <gtest/gtest.h>
#include <array>
#include <cmath>

//==================================================================================================

TEST(HLRBRep_PolyAlgoTest, ThinSphericalFanKeepsVisibleBoundary)
{
  for (const double aScale : std::array<double, 3>{0.001, 1.0, 1000.0})
  {
    SCOPED_TRACE(aScale);
    for (const bool hasFold : std::array<bool, 2>{false, true})
    {
      SCOPED_TRACE(hasFold);
      const double anInnerU = hasFold ? .120830486676117 : .35;
      for (const bool isPerspective : std::array<bool, 2>{false, true})
      {
        for (const int aRotation : std::array<int, 6>{0, 1, 2, 6, 9, 11})
        {
          SCOPED_TRACE(isPerspective);
          SCOPED_TRACE(aRotation);
          const gp_Pnt                             aCenter(0.0, -62.5 * aScale, -529.6375 * aScale);
          const occ::handle<Geom_SphericalSurface> aSurface =
            new Geom_SphericalSurface(gp_Ax3(aCenter, gp_Dir(0, 0, -1), gp_Dir(0, 1, 0)),
                                      135.0 * aScale);
          const double                   aFirstV = 1.27409035395827;
          const double                   aLastV  = 1.42244334037659;
          const double                   aMidV   = (aFirstV + aLastV) / 2.0;
          const std::array<gp_Pnt2d, 10> aUV     = {gp_Pnt2d(0, aFirstV),
                                                    gp_Pnt2d(0, aLastV),
                                                    gp_Pnt2d(2 * M_PI, aFirstV),
                                                    gp_Pnt2d(2 * M_PI, aLastV),
                                                    gp_Pnt2d(anInnerU, aMidV),
                                                    gp_Pnt2d(.362491460029178, aMidV),
                                                    gp_Pnt2d(2 * M_PI - anInnerU, aMidV),
                                                    gp_Pnt2d(2 * M_PI - .362491460029178, aMidV),
                                                    gp_Pnt2d(M_PI, aFirstV),
                                                    gp_Pnt2d(M_PI, aLastV)};
          BRepBuilderAPI_MakeFace        aFaceMaker(aSurface,
                                             0,
                                             2 * M_PI,
                                             aFirstV,
                                             aLastV,
                                             Precision::Confusion());
          ASSERT_TRUE(aFaceMaker.IsDone());
          TopoDS_Face aFace = aFaceMaker.Face();
          ASSERT_TRUE(BRepCheck_Analyzer(aFace).IsValid());
          const occ::handle<Poly_Triangulation> aMesh = new Poly_Triangulation(10, 12, true);
          aMesh->Deflection(70.0 * aScale);
          for (int aNodeIndex = 0; aNodeIndex < 10; ++aNodeIndex)
          {
            aMesh->SetNode(aNodeIndex + 1,
                           aSurface->EvalD0(aUV[aNodeIndex].X(), aUV[aNodeIndex].Y()));
            aMesh->SetUVNode(aNodeIndex + 1, aUV[aNodeIndex]);
          }
          aMesh->SetNode(3, aMesh->Node(1));
          aMesh->SetNode(4, aMesh->Node(2));
          const std::array<Poly_Triangle, 12> aTriangles = {Poly_Triangle(5, 2, 1),
                                                            Poly_Triangle(6, 5, 1),
                                                            Poly_Triangle(6, 2, 5),
                                                            Poly_Triangle(6, 1, 9),
                                                            Poly_Triangle(6, 9, 10),
                                                            Poly_Triangle(6, 10, 2),
                                                            Poly_Triangle(7, 3, 4),
                                                            Poly_Triangle(8, 3, 7),
                                                            Poly_Triangle(8, 7, 4),
                                                            Poly_Triangle(8, 9, 3),
                                                            Poly_Triangle(8, 10, 9),
                                                            Poly_Triangle(8, 4, 10)};
          for (int aTriangleIndex = 0; aTriangleIndex < 12; ++aTriangleIndex)
            aMesh->SetTriangle(aTriangleIndex + 1, aTriangles[(aTriangleIndex + aRotation) % 12]);
          BRep_Builder aBuilder;
          aBuilder.UpdateFace(aFace, aMesh);
          occ::handle<Poly_PolygonOnTriangulation> aFirstSeam, aSecondSeam;
          TopoDS_Edge                              aSeam;
          for (TopExp_Explorer anExp(aFace, TopAbs_EDGE); anExp.More(); anExp.Next())
          {
            const TopoDS_Edge               anEdge = TopoDS::Edge(anExp.Current());
            double                          aFirst, aLast;
            const occ::handle<Geom2d_Curve> aCurve =
              BRep_Tool::CurveOnSurface(anEdge, aFace, aFirst, aLast);
            const gp_Pnt2d aStart = aCurve->EvalD0(aFirst), anEnd = aCurve->EvalD0(aLast);
            const bool     isSeam = std::abs(aStart.X() - anEnd.X()) < Precision::PConfusion();
            const occ::handle<Poly_PolygonOnTriangulation> aPolygon =
              new Poly_PolygonOnTriangulation(isSeam ? 2 : 3, true);
            if (isSeam)
            {
              const bool isFirst = aStart.X() < M_PI;
              aPolygon->SetNode(1, isFirst ? 1 : 3);
              aPolygon->SetNode(2, isFirst ? 2 : 4);
              aPolygon->SetParameter(1, aFirstV);
              aPolygon->SetParameter(2, aLastV);
              if (isFirst)
                aFirstSeam = aPolygon;
              else
                aSecondSeam = aPolygon;
              aSeam = anEdge;
            }
            else
            {
              const bool isLow = aStart.Y() < aMidV;
              aPolygon->SetNode(1, isLow ? 1 : 2);
              aPolygon->SetNode(2, isLow ? 9 : 10);
              aPolygon->SetNode(3, isLow ? 3 : 4);
              aPolygon->SetParameter(1, 0);
              aPolygon->SetParameter(2, M_PI);
              aPolygon->SetParameter(3, 2 * M_PI);
              aBuilder.UpdateEdge(anEdge, aPolygon, aMesh, TopLoc_Location());
            }
          }
          ASSERT_FALSE(aFirstSeam.IsNull());
          ASSERT_FALSE(aSecondSeam.IsNull());
          aBuilder.UpdateEdge(aSeam, aFirstSeam, aSecondSeam, aMesh, TopLoc_Location());
          gp_Ax2 anAxes(aCenter, gp::DX());
          anAxes.SetYDirection(gp::DZ());
          const double            aFocus = 10000.0 * aScale;
          const HLRAlgo_Projector aProjector =
            isPerspective ? HLRAlgo_Projector(anAxes, aFocus) : HLRAlgo_Projector(anAxes);
          const occ::handle<HLRBRep_PolyAlgo> anAlgorithm = new HLRBRep_PolyAlgo;
          anAlgorithm->Projector(aProjector);
          anAlgorithm->Load(aFace);
          ASSERT_NO_THROW(anAlgorithm->Update());
          for (const auto& aShell : anAlgorithm->Algo()->PolyShell())
          {
            ASSERT_FALSE(aShell.IsNull());
            for (const auto& aFaceData : aShell->PolyData())
            {
              ASSERT_FALSE(aFaceData.IsNull());
              for (const HLRAlgo_TriangleData& aTriangle : aFaceData->TData())
              {
                if (hasFold && !isPerspective)
                {
                  EXPECT_EQ(aTriangle.Flags & HLRAlgo_PolyMask_FMskFrBack, 0);
                }
              }
            }
          }
          HLRBRep_PolyHLRToShape aConverter;
          aConverter.Update(anAlgorithm);
          TopoDS_Compound aResult;
          aBuilder.MakeCompound(aResult);
          const TopoDS_Shape aSharp    = aConverter.VCompound();
          const TopoDS_Shape anOutline = aConverter.OutLineVCompound();
          if (!aSharp.IsNull())
            aBuilder.Add(aResult, aSharp);
          if (!anOutline.IsNull())
            aBuilder.Add(aResult, anOutline);
          const double aU =
            isPerspective ? std::asin(135.0 * aScale / (aFocus * std::cos(aMidV))) : 0.0;
          const gp_Pnt aSource = aSurface->EvalD0(aU, aMidV);
          gp_Pnt2d     aProjected;
          aProjector.Project(aSource, aProjected);
          BRepBuilderAPI_MakeVertex aPointMaker(gp_Pnt(aProjected.X(), aProjected.Y(), 0));
          ASSERT_TRUE(aPointMaker.IsDone());
          BRepExtrema_DistShapeShape aDistance(aPointMaker.Vertex(), aResult);
          ASSERT_TRUE(aDistance.IsDone());
          // The seam chord sag is below 0.372 * scale, within the 0.5 * scale bound.
          EXPECT_LT(aDistance.Value(), 0.5 * aScale);
        }
      }
    }
  }
}

//==================================================================================================

TEST(HLRBRep_PolyAlgoTest, CoupledBezierContourStaysWithinMeshError)
{
  // S(s,t) = (u, v^3-v+u*v, v), where u=2*s-1 and v=2*t-1.
  // This regular graph has a visible +Z silhouette at v=sqrt((1-u)/3).
  NCollection_Array2<gp_Pnt> aPoles(1, 4, 1, 4);
  for (int aPoleU = 0; aPoleU < 4; ++aPoleU)
  {
    const double                aParameterU = aPoleU / 3.0;
    const std::array<double, 4> aY          = {1 - 2 * aParameterU,
                                               5.0 / 3 - 2.0 * aParameterU / 3,
                                               -5.0 / 3 + 2.0 * aParameterU / 3,
                                               -1 + 2 * aParameterU};
    for (int aPoleV = 0; aPoleV < 4; ++aPoleV)
    {
      aPoles.ChangeAt(aPoleU, aPoleV) =
        gp_Pnt(2 * aParameterU - 1, aY[aPoleV], 2 * aPoleV / 3.0 - 1);
    }
  }
  const occ::handle<Geom_BezierSurface> aSurface = new Geom_BezierSurface(aPoles);
  for (const int aNbU : std::array<int, 2>{3, 5})
  {
    for (const int aNbV : std::array<int, 2>{5, 7})
    {
      for (const int aRotation : std::array<int, 3>{0, 1, 7})
      {
        SCOPED_TRACE(aNbU);
        SCOPED_TRACE(aNbV);
        SCOPED_TRACE(aRotation);
        BRepBuilderAPI_MakeFace aMaker(aSurface, 0, 1, 0, 1, Precision::Confusion());
        ASSERT_TRUE(aMaker.IsDone());
        TopoDS_Face aFace = aMaker.Face();
        ASSERT_TRUE(BRepCheck_Analyzer(aFace).IsValid());
        const double aStepU = 2.0 / (aNbU - 1);
        const double aStepV = 2.0 / (aNbV - 1);
        // |d2Y/dv2| <= 6 and |d2Y/dudv| = 1 bound the triangular interpolation error.
        // X=u is exact. The positive-v branch starts at its projected Y minimum.
        // The odd V grids include v=0, so a uniform Y error also bounds this minimum.
        const double anErrorBound = .75 * aStepV * aStepV + .25 * aStepU * aStepV;
        const int    aNbTriangles = 2 * (aNbU - 1) * (aNbV - 1);
        const occ::handle<Poly_Triangulation> aMesh =
          new Poly_Triangulation(aNbU * aNbV, aNbTriangles, true);
        aMesh->Deflection(anErrorBound);
        for (int aNodeU = 0; aNodeU < aNbU; ++aNodeU)
        {
          for (int aNodeV = 0; aNodeV < aNbV; ++aNodeV)
          {
            const gp_Pnt2d aUV(aNodeU / double(aNbU - 1), aNodeV / double(aNbV - 1));
            const int      aNode = aNodeU * aNbV + aNodeV + 1;
            aMesh->SetUVNode(aNode, aUV);
            aMesh->SetNode(aNode, aSurface->EvalD0(aUV.X(), aUV.Y()));
          }
        }
        int aTriangleIndex = 0;
        for (int aCellU = 0; aCellU < aNbU - 1; ++aCellU)
        {
          for (int aCellV = 0; aCellV < aNbV - 1; ++aCellV)
          {
            const int aFirst  = aCellU * aNbV + aCellV + 1;
            const int aSecond = (aCellU + 1) * aNbV + aCellV + 1;
            const int aThird  = aSecond + 1;
            const int aFourth = aFirst + 1;
            aMesh->SetTriangle((aTriangleIndex++ + aRotation) % aNbTriangles + 1,
                               Poly_Triangle(aFirst, aSecond, aThird));
            aMesh->SetTriangle((aTriangleIndex++ + aRotation) % aNbTriangles + 1,
                               Poly_Triangle(aFirst, aThird, aFourth));
          }
        }
        BRep_Builder aBuilder;
        aBuilder.UpdateFace(aFace, aMesh);
        for (TopExp_Explorer anEdgeIt(aFace, TopAbs_EDGE); anEdgeIt.More(); anEdgeIt.Next())
        {
          const TopoDS_Edge               anEdge = TopoDS::Edge(anEdgeIt.Current());
          double                          aFirst, aLast;
          const occ::handle<Geom2d_Curve> aCurve =
            BRep_Tool::CurveOnSurface(anEdge, aFace, aFirst, aLast);
          ASSERT_FALSE(aCurve.IsNull());
          const gp_Pnt2d                                 aStart      = aCurve->EvalD0(aFirst);
          const gp_Pnt2d                                 anEnd       = aCurve->EvalD0(aLast);
          const bool                                     isConstantU = aStart.X() == anEnd.X();
          const int                                      aNbNodes    = isConstantU ? aNbV : aNbU;
          const occ::handle<Poly_PolygonOnTriangulation> aPolygon =
            new Poly_PolygonOnTriangulation(aNbNodes, true);
          for (int aPointIndex = 0; aPointIndex < aNbNodes; ++aPointIndex)
          {
            const double aFraction = aPointIndex / double(aNbNodes - 1);
            const int    aNodeU =
              int(std::lround((aStart.X() + (anEnd.X() - aStart.X()) * aFraction) * (aNbU - 1)));
            const int aNodeV =
              int(std::lround((aStart.Y() + (anEnd.Y() - aStart.Y()) * aFraction) * (aNbV - 1)));
            aPolygon->SetNode(aPointIndex + 1, aNodeU * aNbV + aNodeV + 1);
            aPolygon->SetParameter(aPointIndex + 1, aFirst + (aLast - aFirst) * aFraction);
          }
          aBuilder.UpdateEdge(anEdge, aPolygon, aMesh, TopLoc_Location());
        }
        const occ::handle<HLRBRep_PolyAlgo> anAlgorithm = new HLRBRep_PolyAlgo;
        anAlgorithm->Projector(HLRAlgo_Projector(gp_Ax2(gp::Origin(), gp::DZ(), gp::DX())));
        anAlgorithm->Load(aFace);
        ASSERT_NO_THROW(anAlgorithm->Update());
        HLRBRep_PolyHLRToShape aConverter;
        aConverter.Update(anAlgorithm);
        TopoDS_Compound aResult;
        aBuilder.MakeCompound(aResult);
        const TopoDS_Shape aSharp    = aConverter.VCompound();
        const TopoDS_Shape anOutline = aConverter.OutLineVCompound();
        if (!aSharp.IsNull())
          aBuilder.Add(aResult, aSharp);
        if (!anOutline.IsNull())
          aBuilder.Add(aResult, anOutline);
        for (const double aParameter : std::array<double, 5>{.1, .25, .5, .75, .9})
        {
          SCOPED_TRACE(aParameter);
          const double              aV = std::sqrt(2 * (1 - aParameter) / 3);
          BRepBuilderAPI_MakeVertex aPointMaker(gp_Pnt(2 * aParameter - 1, -2 * aV * aV * aV, 0));
          ASSERT_TRUE(aPointMaker.IsDone());
          BRepExtrema_DistShapeShape aDistance(aPointMaker.Vertex(), aResult);
          ASSERT_TRUE(aDistance.IsDone());
          EXPECT_LT(aDistance.Value(), anErrorBound);
        }
      }
    }
  }
}
