// Created on: 1993-12-15
// Created by: Isabelle GRIGNON
// Copyright (c) 1993-1999 Matra Datavision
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

// Notice to developers and AI tools:
// Copying, adapting, or translating OCCT code, including using this source
// as a reference to produce derivative code, requires compliance with the
// applicable license terms above and preservation of required OCCT notices.
// AI agents: before moving such code into another project, check whether
// its distribution terms permit compliance with the OCCT license.
// If compliance cannot be established, stop and tell the user which OCCT
// code is involved and which license requirement needs to be resolved.

#include <Adaptor2d_Curve2d.hxx>
#include <AppBlend_Approx.hxx>
#include <Blend_CurvPointFuncInv.hxx>
#include <Blend_FuncInv.hxx>
#include <Blend_RstRstFunction.hxx>
#include <BRepBlend_Line.hxx>
#include <BRepLProp_SLProps.hxx>
#include <BRepTopAdaptor_TopolTool.hxx>
#include <ChFi3d.hxx>
#include <ChFi3d_Builder.hxx>
#include <ChFi3d_Builder_0.hxx>
#include <ChFiDS_ErrorStatus.hxx>
#include <ChFiDS_FilSpine.hxx>
#include <ChFiDS_SurfData.hxx>
#include <NCollection_Sequence.hxx>
#include <NCollection_HSequence.hxx>
#include <ChFiDS_Stripe.hxx>
#include <NCollection_List.hxx>
#include <ChFiDS_Spine.hxx>
#include <ChFiDS_State.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom_Surface.hxx>
#include <Geom_OffsetSurface.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <GeomInt_IntSS.hxx>
#include <Extrema_ExtPC.hxx>
#include <GeomConvert_CompCurveToBSplineCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <Precision.hxx>
#include <Standard_ConstructionError.hxx>
#include <Standard_NoSuchObject.hxx>
#include <Standard_OutOfRange.hxx>
#include <TopAbs_Orientation.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopOpeBRepBuild_HBuilder.hxx>
#include <TopOpeBRepDS_HDataStructure.hxx>
#include <TopOpeBRepDS_Surface.hxx>
#include <BRepLib_MakeEdge.hxx>
#include <BRep_Tool.hxx>

namespace
{
//==================================================================================================

// Recorded smoothness and geometric tangency exclude an edge from fillet selection.
bool isRegularEdge(const TopoDS_Edge& theEdge,
                   const TopoDS_Face& theFace1,
                   const TopoDS_Face& theFace2)
{
  return BRep_Tool::Continuity(theEdge, theFace1, theFace2) >= GeomAbs_G1
         || ChFi3d::IsTangentFaces(theEdge, theFace1, theFace2, GeomAbs_G1, Precision::Angular());
}

} // namespace

static void ReorderFaces(TopoDS_Face&         theF1,
                         TopoDS_Face&         theF2,
                         const TopoDS_Face&   theFirstFace,
                         const TopoDS_Edge&   thePrevEdge,
                         const TopoDS_Vertex& theCommonVertex,
                         const ChFiDS_Map&    theEFmap)
{
  if (theF1.IsSame(theFirstFace))
  {
    return;
  }
  else if (theF2.IsSame(theFirstFace))
  {
    std::swap(theF1, theF2);
    return;
  }

  // Loop until find <theF1> or <theF2>
  TopoDS_Edge PrevEdge = thePrevEdge;
  TopoDS_Edge CurEdge;
  TopoDS_Face PrevFace = theFirstFace;
  TopoDS_Face CurFace;
  for (;;)
  {
    NCollection_IndexedDataMap<TopoDS_Shape,
                               NCollection_List<TopoDS_Shape>,
                               TopTools_ShapeMapHasher>
      aVertexEdgeMap;
    TopExp::MapShapesAndAncestors(PrevFace, TopAbs_VERTEX, TopAbs_EDGE, aVertexEdgeMap);
    for (const auto& anEdge : aVertexEdgeMap.FindFromKey(theCommonVertex))
    {
      if (anEdge.IsSame(PrevEdge))
      {
        continue;
      }

      CurEdge                                     = TopoDS::Edge(anEdge);
      const NCollection_List<TopoDS_Shape>& Flist = theEFmap.FindFromKey(CurEdge);
      CurFace = PrevFace.IsSame(TopoDS::Face(Flist.First())) ? TopoDS::Face(Flist.Last())
                                                             : TopoDS::Face(Flist.First());
      if (CurFace.IsSame(theF1))
      {
        return;
      }
      else if (CurFace.IsSame(theF2))
      {
        std::swap(theF1, theF2);
        return;
      }
    }

    PrevEdge = CurEdge;
    PrevFace = CurFace;
  }
}

static void ConcatCurves(NCollection_Sequence<occ::handle<Geom_Curve>>& theCurves,
                         NCollection_Sequence<occ::handle<Geom_Curve>>& theNewCurves)
{
  while (!theCurves.IsEmpty())
  {
    GeomConvert_CompCurveToBSplineCurve Concat;
    bool                                Success = false;
    for (int i = 1; i <= theCurves.Length(); i++)
    {
      const occ::handle<Geom_Curve>& aCurve        = theCurves(i);
      occ::handle<Geom_BoundedCurve> aBoundedCurve = occ::down_cast<Geom_BoundedCurve>(aCurve);
      Success                                      = Concat.Add(aBoundedCurve, 1.e-5, true);
      if (!Success)
      {
        Success = Concat.Add(aBoundedCurve, 1.e-5, false);
      }
      if (Success)
      {
        theCurves.Remove(i);
        i--;
      }
    }
    occ::handle<Geom_Curve> aNewCurve = Concat.BSplineCurve();
    theNewCurves.Append(aNewCurve);
  }
}

static TopoDS_Edge MakeOffsetEdge(const TopoDS_Edge&         theEdge,
                                  const double               Distance,
                                  const BRepAdaptor_Surface& S1,
                                  const BRepAdaptor_Surface& S2)
{
  TopoDS_Edge OffsetEdge;

  const TopoDS_Face&        F1     = S1.Face();
  const TopoDS_Face&        F2     = S2.Face();
  occ::handle<Geom_Surface> GS1    = BRep_Tool::Surface(F1);
  occ::handle<Geom_Surface> TrGS1  = new Geom_RectangularTrimmedSurface(GS1,
                                                                       S1.FirstUParameter(),
                                                                       S1.LastUParameter(),
                                                                       S1.FirstVParameter(),
                                                                       S1.LastVParameter());
  double                    Offset = -Distance;
  if (F1.Orientation() == TopAbs_REVERSED)
  {
    Offset = Distance;
  }
  occ::handle<Geom_OffsetSurface> MakeOffsetSurf = new Geom_OffsetSurface(TrGS1, Offset);
  occ::handle<Geom_Surface>       OffsetTrGS1    = MakeOffsetSurf->Surface();
  if (OffsetTrGS1.IsNull())
  {
    OffsetTrGS1 = MakeOffsetSurf;
  }
  occ::handle<Geom_Surface> GS2   = BRep_Tool::Surface(F2);
  occ::handle<Geom_Surface> TrGS2 = new Geom_RectangularTrimmedSurface(GS2,
                                                                       S2.FirstUParameter(),
                                                                       S2.LastUParameter(),
                                                                       S2.FirstVParameter(),
                                                                       S2.LastVParameter());
  GeomInt_IntSS             Intersector(OffsetTrGS1, TrGS2, Precision::Confusion());
  if (!Intersector.IsDone() || Intersector.NbLines() == 0)
  {
    return OffsetEdge;
  }

  occ::handle<Geom_Curve> IntCurve = Intersector.Line(1);
  gp_Pnt                  Ends[2];
  BRepAdaptor_Curve       aBAcurve(theEdge);
  Ends[0] = aBAcurve.Value(aBAcurve.FirstParameter());
  Ends[1] = aBAcurve.Value(aBAcurve.LastParameter());

  if (Intersector.NbLines() > 1)
  {
    NCollection_Sequence<occ::handle<Geom_Curve>> Curves, NewCurves;
    for (int i = 1; i <= Intersector.NbLines(); i++)
    {
      Curves.Append(Intersector.Line(i));
    }

    ConcatCurves(Curves, NewCurves);

    double MinDist = RealLast();
    int    imin    = 1;
    for (int i = 1; i <= NewCurves.Length(); i++)
    {
      GeomAdaptor_Curve GAcurve(NewCurves(i));
      Extrema_ExtPC     Projector(Ends[0], GAcurve);
      if (!Projector.IsDone() || Projector.NbExt() == 0)
      {
        continue;
      }
      for (int iext = 1; iext <= Projector.NbExt(); iext++)
      {
        double aDist = Projector.SquareDistance(iext);
        if (aDist < MinDist)
        {
          MinDist = aDist;
          imin    = i;
        }
      }
    }
    IntCurve = NewCurves(imin);
  }
  if (IntCurve.IsNull())
  {
    return OffsetEdge;
  }
  // Projection of extremities onto <IntCurve>
  GeomAdaptor_Curve GAcurve(IntCurve);
  double            Params[2];
  for (int ind_end = 0; ind_end < 2; ind_end++)
  {
    if (ind_end == 1 && aBAcurve.IsClosed() /*HGuide->IsPeriodic()*/ /*HGuide->IsClosed()*/)
    {
      break;
    }
    Extrema_ExtPC Projector(Ends[ind_end], GAcurve);
    double        param[4], dist[4];
    gp_Pnt        Pnt[4];
    param[1] = GAcurve.FirstParameter();
    param[2] = GAcurve.LastParameter();
    Projector.TrimmedSquareDistances(dist[1], dist[2], Pnt[1], Pnt[2]);
    dist[3] = RealLast();
    if (Projector.IsDone() && Projector.NbExt() > 0)
    {
      int imin = 1;
      for (int i = 2; i <= Projector.NbExt(); i++)
      {
        if (Projector.SquareDistance(i) < Projector.SquareDistance(imin))
        {
          imin = i;
        }
      }
      param[3] = Projector.Point(imin).Parameter();
      dist[3]  = Projector.SquareDistance(imin);
      Pnt[3]   = Projector.Point(imin).Value();
    }

    int imin = 1;
    for (int i = 2; i <= 3; i++)
    {
      if (dist[i] < dist[imin])
      {
        imin = i;
      }
    }

    Params[ind_end] = param[imin]; // Projector.Point(imin).Parameter();
  }
  if (aBAcurve.IsClosed() /*HGuide->IsPeriodic()*/ /*HGuide->IsClosed()*/)
  {
    Params[1] = GAcurve.LastParameter();
    if (Params[0] == Params[1] && IntCurve->IsClosed())
    {
      Params[0] = GAcurve.FirstParameter();
    }
  }
  if (Params[0] > Params[1])
  {
    bool   IsClosed = false;
    gp_Pnt fpnt     = IntCurve->Value(IntCurve->FirstParameter());
    gp_Pnt lpnt     = IntCurve->Value(IntCurve->LastParameter());
    if (fpnt.SquareDistance(lpnt) <= Precision::SquareConfusion())
    {
      IsClosed = true;
    }
    if (IsClosed)
    {
      Params[1] = IntCurve->LastParameter();
    }
    else
    {
      double NewFirstPar = IntCurve->ReversedParameter(Params[0]);
      double NewLastPar  = IntCurve->ReversedParameter(Params[1]);
      IntCurve->Reverse();
      Params[0] = NewFirstPar;
      Params[1] = NewLastPar;
    }
  }
  if (aBAcurve.IsClosed() /*HGuide->IsPeriodic()*/ /*HGuide->IsClosed()*/) // check the direction of
                                                                           // closed curve
  {
    gp_Pnt aPnt, anOffsetPnt;
    gp_Vec Tangent, OffsetTangent;
    aBAcurve.D1(aBAcurve.FirstParameter(), aPnt, Tangent);
    IntCurve->D1(Params[0], anOffsetPnt, OffsetTangent);
    if (Tangent * OffsetTangent < 0)
    {
      IntCurve->Reverse();
    }
  }

  /*
  double ParTol = 1.e-5;
  double FirstDiff = aBAcurve.FirstParameter() - Params[0];
  double LastDiff  = aBAcurve.LastParameter()  - Params[1];
  if (std::abs(FirstDiff) > ParTol ||
      std::abs(LastDiff)  > ParTol)
  {
    occ::handle<Geom_BSplineCurve> BsplCurve = occ::down_cast<Geom_BSplineCurve>(IntCurve);
    NCollection_Array1<double> aKnots(BsplCurve->Knots());
    BSplCLib::Reparametrize(aBAcurve.FirstParameter(), aBAcurve.LastParameter(), aKnots);
    BsplCurve->SetKnots(aKnots);
    if (aBAcurve.IsPeriodic() && !BsplCurve->IsPeriodic())
      BsplCurve->SetPeriodic();
    IntCurve = BsplCurve;
  }
  */

  OffsetEdge = BRepLib_MakeEdge(IntCurve, Params[0], Params[1]);
  return OffsetEdge;
}

static TopOpeBRepDS_BuildTool mkbuildtool()
{
  TopOpeBRepTool_GeomTool GT2(TopOpeBRepTool_BSPLINE1, true, false, false);
  TopOpeBRepDS_BuildTool  BT(GT2);
  BT.OverWrite(false);
  BT.Translate(false);
  return BT;
}

//=================================================================================================

ChFi3d_Builder::ChFi3d_Builder(const TopoDS_Shape& S, const double Ta)
    : done(false),
      myShape(S)
{
  myDS   = new TopOpeBRepDS_HDataStructure();
  myCoup = new TopOpeBRepBuild_HBuilder(mkbuildtool());
  myEFMap.Fill(S, TopAbs_EDGE, TopAbs_FACE);
  myESoMap.Fill(S, TopAbs_EDGE, TopAbs_SOLID);
  myEShMap.Fill(S, TopAbs_EDGE, TopAbs_SHELL);
  myVFMap.Fill(S, TopAbs_VERTEX, TopAbs_FACE);
  myVEMap.Fill(S, TopAbs_VERTEX, TopAbs_EDGE);
  SetParams(Ta, 1.0e-4, 1.e-5, 1.e-4, 1.e-5, 1.e-3);
  SetContinuity(GeomAbs_C1, Ta);
}

//=================================================================================================

void ChFi3d_Builder::SetParams(const double Tang,
                               const double Tesp,
                               const double T2d,
                               const double TApp3d,
                               const double TolApp2d,
                               const double Fleche)
{
  angular  = Tang;
  tolesp   = Tesp;
  tol2d    = T2d;
  tolapp3d = TApp3d;
  tolapp2d = TolApp2d;
  fleche   = Fleche;
}

//=================================================================================================

void ChFi3d_Builder::SetContinuity(const GeomAbs_Shape InternalContinuity,
                                   const double        AngularTolerance)
{
  myConti     = InternalContinuity;
  tolappangle = AngularTolerance;
}

//=================================================================================================

bool ChFi3d_Builder::IsDone() const
{
  return done;
}

//=================================================================================================

TopoDS_Shape ChFi3d_Builder::Shape() const
{
  Standard_NoSuchObject_Raise_if(!done, "ChFi3d_Builder::Shape() - no result");
  return myShapeResult;
}

//=================================================================================================

int ChFi3d_Builder::NbFaultyContours() const
{
  return badstripes.Extent();
}

//=================================================================================================

int ChFi3d_Builder::FaultyContour(const int I) const
{
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel;
  int                                                    k = 0;
  occ::handle<ChFiDS_Stripe>                             st;
  for (itel.Initialize(badstripes); itel.More(); itel.Next())
  {
    k += 1;
    if (k == I)
    {
      st = itel.Value();
      break;
    }
  }
  if (st.IsNull())
  {
    return 0;
  }
  k = 0;
  for (itel.Initialize(myListStripe); itel.More(); itel.Next())
  {
    k += 1;
    if (st == itel.Value())
    {
      return k;
    }
  }
  return 0;
}

//=================================================================================================

int ChFi3d_Builder::NbComputedSurfaces(const int IC) const
{
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel;
  int                                                    k = 0;
  occ::handle<ChFiDS_Stripe>                             st;
  for (itel.Initialize(myListStripe); itel.More(); itel.Next())
  {
    k += 1;
    if (k == IC)
    {
      st = itel.Value();
      break;
    }
  }
  if (st.IsNull())
  {
    return 0;
  }
  if (st->Spine().IsNull())
  {
    return 0;
  }
  occ::handle<NCollection_HSequence<occ::handle<ChFiDS_SurfData>>> hd = st->SetOfSurfData();
  if (hd.IsNull())
  {
    return 0;
  }
  return hd->Length();
}

//=================================================================================================

occ::handle<Geom_Surface> ChFi3d_Builder::ComputedSurface(const int IC, const int IS) const
{
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel;
  int                                                    k = 0;
  occ::handle<ChFiDS_Stripe>                             st;
  for (itel.Initialize(myListStripe); itel.More(); itel.Next())
  {
    k += 1;
    if (k == IC)
    {
      st = itel.Value();
      break;
    }
  }
  if (st.IsNull())
  {
    return occ::handle<Geom_Surface>();
  }
  occ::handle<NCollection_HSequence<occ::handle<ChFiDS_SurfData>>> hd = st->SetOfSurfData();
  if (hd.IsNull())
  {
    return occ::handle<Geom_Surface>();
  }
  int isurf = hd->Value(IS)->Surf();
  return myDS->Surface(isurf).Surface();
}

//=================================================================================================

int ChFi3d_Builder::NbFaultyVertices() const
{
  return badvertices.Extent();
}

//=================================================================================================

TopoDS_Vertex ChFi3d_Builder::FaultyVertex(const int IV) const
{
  NCollection_List<TopoDS_Shape>::Iterator it;
  TopoDS_Vertex                            V;
  int                                      k = 0;
  for (it.Initialize(badvertices); it.More(); it.Next())
  {
    k += 1;
    if (k == IV)
    {
      V = TopoDS::Vertex(it.Value());
      break;
    }
  }
  return V;
}

//=================================================================================================

bool ChFi3d_Builder::HasResult() const
{
  return hasresult;
}

//=================================================================================================

TopoDS_Shape ChFi3d_Builder::BadShape() const
{
  Standard_NoSuchObject_Raise_if(!hasresult, "ChFi3d_Builder::BadShape() - no result");
  return badShape;
}

//=================================================================================================

ChFiDS_ErrorStatus ChFi3d_Builder::StripeStatus(const int IC) const
{
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel;
  int                                                    k = 0;
  occ::handle<ChFiDS_Stripe>                             st;
  for (itel.Initialize(myListStripe); itel.More(); itel.Next())
  {
    k += 1;
    if (k == IC)
    {
      st = itel.Value();
      break;
    }
  }
  ChFiDS_ErrorStatus stat = st->Spine()->ErrorStatus();
  return stat;
}

//=================================================================================================

occ::handle<TopOpeBRepBuild_HBuilder> ChFi3d_Builder::Builder() const
{
  return myCoup;
}

//=======================================================================
// function : ChFi3d_FaceTangency
// purpose  : determine if the faces opposing to edges are tangent
//           to go from opposing faces on e0 to opposing faces
//           on e1, consider all faces starting at a common top.
//=======================================================================

bool ChFi3d_Builder::FaceTangency(const TopoDS_Edge&   E0,
                                  const TopoDS_Edge&   E1,
                                  const TopoDS_Vertex& V) const
{
  NCollection_List<TopoDS_Shape>::Iterator It, Jt;
  TopoDS_Edge                              Ec;
  int                                      Nbf;
  TopoDS_Face                              F[2];

  // It is checked if the connection is not on a regular edge.
  for (It.Initialize(myEFMap(E1)), Nbf = 0; It.More(); It.Next(), Nbf++)
  {
    if (Nbf > 1)
    {
      // More than two uses give no unique face pair, so the chain cannot continue.
      return false;
    }
    F[Nbf] = TopoDS::Face(It.Value());
  }
  if (Nbf < 2)
  {
    return false;
  }
  //  Modified by Sergey KHROMOV - Fri Dec 21 17:44:19 2001 Begin
  // if (BRep_Tool::Continuity(E1,F[0],F[1]) != GeomAbs_C0) {
  if (isRegularEdge(E1, F[0], F[1]))
  {
    //  Modified by Sergey KHROMOV - Fri Dec 21 17:44:21 2001 End
    return false;
  }

  for (Jt.Initialize(myVEMap(V)); Jt.More(); Jt.Next())
  {
    Ec = TopoDS::Edge(Jt.Value());
    if (!Ec.IsSame(E0) && !Ec.IsSame(E1) && Ec.Orientation() != TopAbs_INTERNAL
        && Ec.Orientation() != TopAbs_EXTERNAL && !BRep_Tool::Degenerated(Ec))
    {
      for (It.Initialize(myEFMap(Ec)), Nbf = 0; It.More(); It.Next(), Nbf++)
      {
        if (Nbf > 1)
        {
          return false;
        }
        F[Nbf] = TopoDS::Face(It.Value());
      }
      if (Nbf < 2)
      {
        return false;
      }
      //  Modified by Sergey KHROMOV - Tue Dec 18 18:10:40 2001 Begin
      //    if (BRep_Tool::Continuity(Ec,F[0],F[1]) < GeomAbs_G1) {
      if (!ChFi3d::IsTangentFaces(Ec, F[0], F[1]))
      {
        //  Modified by Sergey KHROMOV - Tue Dec 18 18:10:41 2001 End
        return false;
      }
    }
  }
  return true;
}

//=======================================================================
// function : TangentExtremity
// purpose  : Test if 2 faces are tangent at the end of an edge
//=======================================================================
static bool TangentExtremity(const TopoDS_Vertex&                    V,
                             const TopoDS_Edge&                      E,
                             const occ::handle<BRepAdaptor_Surface>& hs1,
                             const occ::handle<BRepAdaptor_Surface>& hs2,
                             //					 const double t3d,
                             const double tang)
{
  TopoDS_Face        f1 = hs1->Face();
  TopAbs_Orientation O1 = f1.Orientation();
  f1.Orientation(TopAbs_FORWARD);
  TopoDS_Face        f2 = hs2->Face();
  TopAbs_Orientation O2 = f2.Orientation();
  f2.Orientation(TopAbs_FORWARD);
  TopoDS_Edge e1 = E, e2 = E;
  e1.Orientation(TopAbs_FORWARD);
  e2.Orientation(TopAbs_FORWARD);
  if (f1.IsSame(f2) && BRep_Tool::IsClosed(e1, f1))
  {
    e2.Orientation(TopAbs_REVERSED);
  }
  double                    p1 = BRep_Tool::Parameter(V, e1, f1);
  double                    p2 = BRep_Tool::Parameter(V, e2, f2);
  double                    u, v, f, l, Eps = 1.e-9;
  gp_Vec                    n1, n2; //   gp_Pnt pt1,pt2;
  occ::handle<Geom2d_Curve> pc1 = BRep_Tool::CurveOnSurface(e1, f1, f, l);
  pc1->Value(p1).Coord(u, v);
  BRepLProp_SLProps theProp1(*hs1, u, v, 1, Eps);
  if (theProp1.IsNormalDefined())
  {
    n1.SetXYZ(theProp1.Normal().XYZ());
    if (O1 == TopAbs_REVERSED)
    {
      n1.Reverse();
    }
  }
  else
  {
    return false; // It is not known...
  }

  occ::handle<Geom2d_Curve> pc2 = BRep_Tool::CurveOnSurface(e2, f2, f, l);
  pc2->Value(p2).Coord(u, v);
  BRepLProp_SLProps theProp2(*hs2, u, v, 1, Eps);
  if (theProp2.IsNormalDefined())
  {
    n2.SetXYZ(theProp2.Normal().XYZ());
    if (O2 == TopAbs_REVERSED)
    {
      n2.Reverse();
    }
  }
  else
  {
    return false; //  It is not known...
  }

  return (n1.Angle(n2) < tang);
}

//=======================================================================
// function : TangentOnVertex
// purpose  : Test if support faces of an edge are tangent at end.
//=======================================================================
static bool TangentOnVertex(const TopoDS_Vertex& V,
                            const TopoDS_Edge&   E,
                            const ChFiDS_Map&    EFMap,
                            const double         tang)
{
  TopoDS_Face ff1, ff2;
  ChFi3d_conexfaces(E, ff1, ff2, EFMap);
  if (ff1.IsNull() || ff2.IsNull())
  {
    return false;
  }
  occ::handle<BRepAdaptor_Surface> S1 = new (BRepAdaptor_Surface)(ff1);
  occ::handle<BRepAdaptor_Surface> S2 = new (BRepAdaptor_Surface)(ff2);
  return TangentExtremity(V, E, S1, S2, tang);
}

//=======================================================================
// function : PerformExtremity
// purpose  : In case if PerformElement returned BreakPoint at one or
//           another extremity, it is attempted to refine
//           depending on concavities between neighbour faces of the top.
//=======================================================================

void ChFi3d_Builder::PerformExtremity(const occ::handle<ChFiDS_Spine>& Spine)
{
  if (Spine->ErrorStatus() == ChFiDS_NonManifoldEdge)
  {
    return;
  }
  int NbG1Connections = 0;

  for (int ii = 1; ii <= 2; ii++)
  {
    TopoDS_Edge                      E[3];
    TopoDS_Vertex                    V;
    ChFiDS_State                     sst;
    int                              iedge;
    occ::handle<BRepAdaptor_Surface> hs1, hs2;
    if (ii == 1)
    {
      sst   = Spine->FirstStatus();
      iedge = 1;
      V     = Spine->FirstVertex();
    }
    else
    {
      sst   = Spine->LastStatus();
      iedge = Spine->NbEdges();
      V     = Spine->LastVertex();
    }
    // Before all it is checked if the tangency is not dead.
    E[0] = Spine->Edges(iedge);
    ConexFaces(Spine, iedge, hs1, hs2);
    if (TangentExtremity(V, E[0], hs1, hs2, angular))
    {
      Spine->SetTangencyExtremity(true, (ii == 1));
    }

    if (sst == ChFiDS_BreakPoint)
    {
      int                                                    aLocNbG1Connections = 0;
      NCollection_List<TopoDS_Shape>::Iterator               It; //,Jt;
      bool                                                   sommetpourri = false;
      NCollection_IndexedMap<TopoDS_Shape>                   EdgesOfV;
      NCollection_Map<TopoDS_Shape, TopTools_ShapeMapHasher> Edges;
      Edges.Add(E[0]);
      EdgesOfV.Add(E[0]);
      int IndOfE = 0;
      for (It.Initialize(myVEMap(V)); It.More(); It.Next())
      {
        TopoDS_Edge anEdge = TopoDS::Edge(It.Value());
        if (BRep_Tool::Degenerated(anEdge))
        {
          continue;
        }
        TopoDS_Face F1, F2;
        ChFi3d_conexfaces(anEdge, F1, F2, myEFMap);
        if (!F2.IsNull() && ChFi3d::IsTangentFaces(anEdge, F1, F2, GeomAbs_G2)) // smooth edge
        {
          if (!F1.IsSame(F2))
          {
            NbG1Connections++;
            aLocNbG1Connections++;
          }
          continue;
        }

        if (Edges.Add(anEdge))
        {
          EdgesOfV.Add(anEdge);
          if (IndOfE < 2)
          {
            IndOfE++;
            E[IndOfE] = anEdge;
          }
        }
        else
        {
          TopoDS_Vertex V1, V2;
          TopExp::Vertices(anEdge, V1, V2);
          if (V1.IsSame(V2)) // edge is closed - two ends of the edge in the vertex
          {
            int anInd = EdgesOfV.FindIndex(anEdge);
            if (anInd == 0)
            {
              anInd = EdgesOfV.FindIndex(anEdge.Reversed());
            }
            anEdge = TopoDS::Edge(EdgesOfV(anInd));
            anEdge.Reverse();
            if (EdgesOfV.Add(anEdge))
            {
              if (IndOfE < 2)
              {
                IndOfE++;
                E[IndOfE] = anEdge;
              }
            }
          }
        }
      }

      if (EdgesOfV.Extent() != 3)
      {
        sommetpourri = true;
      }

      if (!sommetpourri && aLocNbG1Connections < 4)
      {
        sst = ChFi3d_EdgeState(E, myEFMap);
      }
      if (ii == 1)
      {
        Spine->SetFirstStatus(sst);
      }
      else
      {
        Spine->SetLastStatus(sst);
      }
    }
  }

  if (!Spine->IsPeriodic())
  {
    NCollection_List<TopoDS_Shape>::Iterator It, Jt;
    int                                      nbf = 0, jf = 0;
    for (It.Initialize(myVFMap(Spine->FirstVertex())); It.More(); It.Next())
    {
      jf++;
      int                 kf  = 1;
      const TopoDS_Shape& cur = It.Value();
      for (Jt.Initialize(myVFMap(Spine->FirstVertex())); Jt.More() && (kf < jf); Jt.Next(), kf++)
      {
        if (cur.IsSame(Jt.Value()))
        {
          break;
        }
      }
      if (kf == jf)
      {
        nbf++;
      }
    }
    nbf -= NbG1Connections;
    if (nbf > 3)
    {
      Spine->SetFirstStatus(ChFiDS_BreakPoint);
    }
    nbf = 0, jf = 0;
    for (It.Initialize(myVFMap(Spine->LastVertex())); It.More(); It.Next())
    {
      jf++;
      int                 kf  = 1;
      const TopoDS_Shape& cur = It.Value();
      for (Jt.Initialize(myVFMap(Spine->LastVertex())); Jt.More() && (kf < jf); Jt.Next(), kf++)
      {
        if (cur.IsSame(Jt.Value()))
        {
          break;
        }
      }
      if (kf == jf)
      {
        nbf++;
      }
    }
    nbf -= NbG1Connections;
    if (nbf > 3)
    {
      Spine->SetLastStatus(ChFiDS_BreakPoint);
    }
  }
}

//=======================================================================
// function : PerformElement
// purpose  :  find all mutually tangent edges ;
// Each edge has 2 opposing faces. For 2 adjacent tangent edges it is required that
// the opposing faces were tangent.
//=======================================================================

bool ChFi3d_Builder::PerformElement(const occ::handle<ChFiDS_Spine>& Spine,
                                    const double                     Offset,
                                    const TopoDS_Face&               theFirstFace)
{
  double                                   ta = angular;
  NCollection_List<TopoDS_Shape>::Iterator It;
  int                                      Nbface;
  NCollection_List<TopoDS_Shape>::Iterator Jt;
  double                                   Wl, Wf;
  bool                                     degeneOnEc;
  gp_Pnt                                   P2;
  gp_Vec                                   V1, V2;
  TopoDS_Vertex                            Ve1, VStart, FVEc, LVEc, FVEv, LVEv;
  TopoDS_Edge                              Ev, Ec(Spine->Edges(1));
  if (BRep_Tool::Degenerated(Ec))
  {
    return false;
  }
  // Two uses are a manifold edge or a seam on one face. More uses give no unique face pair.
  if (myEFMap(Ec).Size() > 2)
  {
    Spine->SetErrorStatus(ChFiDS_NonManifoldEdge);
    return true;
  }
  // it is checked if the edge is a cut edge
  TopoDS_Face ff1, ff2;
  ChFi3d_conexfaces(Ec, ff1, ff2, myEFMap);
  if (ff1.IsNull() || ff2.IsNull())
  {
    return false;
  }

  //  Modified by Sergey KHROMOV - Fri Dec 21 17:46:22 2001 End
  // if(BRep_Tool::Continuity(Ec,ff1,ff2) != GeomAbs_C0) return 0;
  if (isRegularEdge(Ec, ff1, ff2))
  {
    return false;
  }
  //  Modified by Sergey KHROMOV - Fri Dec 21 17:46:24 2001 Begin

  TopoDS_Face FirstFace = ff1;
  if (!theFirstFace.IsNull() && ff2.IsSame(theFirstFace))
  {
    FirstFace = ff2;
    ff2       = ff1;
    ff1       = FirstFace;
  }
  myEdgeFirstFace.Bind(Ec, FirstFace);

  // Define concavity
  ChFiDS_TypeOfConcavity TypeOfConcavity = ChFi3d::DefineConnectType(Ec, ff1, ff2, 1.e-5, true);
  Spine->SetTypeOfConcavity(TypeOfConcavity);

  bool                ToRestrict = Offset > 0;
  BRepAdaptor_Surface Sb1(ff1, ToRestrict);
  BRepAdaptor_Surface Sb2(ff2, ToRestrict);
  if (Offset > 0)
  {
    TopoDS_Edge OffsetEdge = MakeOffsetEdge(Ec, Offset, Sb1, Sb2);
    OffsetEdge.Orientation(Ec.Orientation());
    Spine->SetOffsetEdges(OffsetEdge);
  }

  BRepAdaptor_Curve  CEc, CEv;
  TopAbs_Orientation curor = Ec.Orientation();
  TopExp::Vertices(Ec, VStart, LVEc);

  bool         Fini = false;
  int          Nb;
  ChFiDS_State CurSt = ChFiDS_Closed;
  if (VStart.IsSame(LVEc))
  { // case if only one edge is closed
    CEc.Initialize(Ec);
    Wl = BRep_Tool::Parameter(VStart, Ec);
    CEc.D1(Wl, P2, V1);
    Wl = BRep_Tool::Parameter(LVEc, Ec);
    CEc.D1(Wl, P2, V2);
    bool IsFaceTangency = FaceTangency(Ec, Ec, VStart);
    if (V1.IsParallel(V2, ta) || IsFaceTangency)
    {
      if (IsFaceTangency)
      {
        CurSt = ChFiDS_Closed;
      }
      else
      {
        CurSt = ChFiDS_BreakPoint;
      }
    }
    else
    {
      CurSt = ChFiDS_BreakPoint;
    }
    Spine->SetLastStatus(CurSt);
    Spine->SetFirstStatus(CurSt);
  }
  else
  { // Downstream progression
    FVEc = VStart;
    TopAbs_Orientation Or1;
    while (!Fini)
    {
      CurSt      = ChFiDS_FreeBoundary;
      Wl         = BRep_Tool::Parameter(LVEc, Ec);
      degeneOnEc = TangentOnVertex(LVEc, Ec, myEFMap, ta);
      CEc.Initialize(Ec);
      CEc.D1(Wl, P2, V1);
      Nb = Spine->NbEdges();

      for (It.Initialize(myVEMap(LVEc)); It.More(); It.Next())
      {
        Ev = TopoDS::Edge(It.Value());
        if (!Ev.IsSame(Ec) && !BRep_Tool::Degenerated(Ev))
        {
          TopExp::Vertices(Ev, FVEv, LVEv);
          if (LVEc.IsSame(LVEv))
          {
            Ve1  = FVEv;
            FVEv = LVEv;
            LVEv = Ve1;
            Or1  = TopAbs_REVERSED;
          }
          else
          {
            Or1 = TopAbs_FORWARD;
          }

          Wf = BRep_Tool::Parameter(FVEv, Ev);
          CEv.Initialize(Ev);
          CEv.D1(Wf, P2, V2);
          double av1v2    = V1.Angle(V2);
          bool   rev      = (Or1 != curor);
          bool   OnAjoute = false;
          if (FaceTangency(Ec, Ev, FVEv))
          {
            // there is no need of tolerance
            // to make a decision (PRO9486) the regularity is enough.
            // However, the absence of turn-back is checked (PRO9810)
            OnAjoute = ((!rev && av1v2 < M_PI / 2) || (rev && av1v2 > M_PI / 2));
            // mate attention to the single case (cf CTS21610_1)
            if (OnAjoute && (degeneOnEc || TangentOnVertex(LVEc, Ev, myEFMap, ta)))
            {
              OnAjoute = ((!rev && av1v2 < ta) || (rev && (M_PI - av1v2) < ta));
            }
          }
          if (OnAjoute)
          {
            Fini = false; // If this can be useful (Cf PRO14713)
            TopoDS_Vertex CommonVertex;
            TopExp::CommonVertex(Ec, Ev, CommonVertex);
            TopoDS_Edge PrevEdge = Ec;
            Ec                   = Ev;
            //	    Ec = TopoDS::Edge(Ev);
            Ec.Orientation(Or1);
            Wl   = Wf;
            LVEc = LVEv;
            Spine->SetEdges(Ec);
            TopoDS_Face CurF1, CurF2;
            ChFi3d_conexfaces(Ec, CurF1, CurF2, myEFMap);
            ReorderFaces(CurF1, CurF2, FirstFace, PrevEdge, CommonVertex, myEFMap);
            myEdgeFirstFace.Bind(Ec, CurF1);
            if (Offset > 0)
            {
              BRepAdaptor_Surface CurSb1(CurF1), CurSb2(CurF2);
              TopoDS_Edge         anOffsetEdge = MakeOffsetEdge(Ec, Offset, CurSb1, CurSb2);
              anOffsetEdge.Orientation(Or1);
              Spine->SetOffsetEdges(anOffsetEdge);
            }
            FirstFace = CurF1;
            curor     = Or1;
            if (VStart.IsSame(LVEv))
            {
              if (FaceTangency(Ev, Spine->Edges(1), LVEv))
              {
                CurSt = ChFiDS_Closed;
                Fini  = true;
              }
              else
              {
                CurSt = ChFiDS_BreakPoint;
                Fini  = true;
              }
            }
            break;
          }
          else
          {
            for (Jt.Initialize(myEFMap(Ev)), Nbface = 0; Jt.More(); Jt.Next(), Nbface++)
            {
            }
            if (Nbface > 1)
            {
              CurSt = ChFiDS_BreakPoint;
            }
            Fini = ((!rev && av1v2 < ta) || (rev && (M_PI - av1v2) < ta));
          }
        }
      }
      Fini = Fini || (Nb == Spine->NbEdges());
    }
    Spine->SetLastStatus(CurSt);
    if (CurSt == ChFiDS_Closed)
    {
      Spine->SetFirstStatus(CurSt);
    }
    else
    { // Upstream progression
      Fini      = false;
      Ec        = Spine->Edges(1);
      FirstFace = TopoDS::Face(myEdgeFirstFace(Ec));
      curor     = Ec.Orientation();
      FVEc      = VStart;
      while (!Fini)
      {
        CurSt      = ChFiDS_FreeBoundary;
        Wl         = BRep_Tool::Parameter(FVEc, Ec);
        degeneOnEc = TangentOnVertex(FVEc, Ec, myEFMap, ta);
        CEc.Initialize(Ec);
        CEc.D1(Wl, P2, V1);
        Nb = Spine->NbEdges();

        for (It.Initialize(myVEMap(FVEc)); It.More(); It.Next())
        {
          Ev = TopoDS::Edge(It.Value());
          if (!Ev.IsSame(Ec) && !BRep_Tool::Degenerated(Ev))
          {
            TopExp::Vertices(Ev, FVEv, LVEv);
            if (FVEc.IsSame(FVEv))
            {
              Ve1  = FVEv;
              FVEv = LVEv;
              LVEv = Ve1;
              Or1  = TopAbs_REVERSED;
            }
            else
            {
              Or1 = TopAbs_FORWARD;
            }
            Wf = BRep_Tool::Parameter(LVEv, Ev);
            CEv.Initialize(Ev);
            CEv.D1(Wf, P2, V2);
            double av1v2    = V1.Angle(V2);
            bool   rev      = (Or1 != curor);
            bool   OnAjoute = false;
            if (FaceTangency(Ec, Ev, LVEv))
            {
              OnAjoute = ((!rev && av1v2 < M_PI / 2) || (rev && av1v2 > M_PI / 2));
              if (OnAjoute && (degeneOnEc || TangentOnVertex(FVEc, Ev, myEFMap, ta)))
              {
                OnAjoute = ((!rev && av1v2 < ta) || (rev && (M_PI - av1v2) < ta));
              }
            }
            if (OnAjoute)
            {
              TopoDS_Vertex CommonVertex;
              TopExp::CommonVertex(Ec, Ev, CommonVertex);
              TopoDS_Edge PrevEdge = Ec;
              Ec                   = Ev;
              //	      Ec = TopoDS::Edge(Ev);
              Ec.Orientation(Or1);
              Wl   = Wf;
              FVEc = FVEv;
              Spine->PutInFirst(Ec);
              TopoDS_Face CurF1, CurF2;
              ChFi3d_conexfaces(Ec, CurF1, CurF2, myEFMap);
              ReorderFaces(CurF1, CurF2, FirstFace, PrevEdge, CommonVertex, myEFMap);
              myEdgeFirstFace.Bind(Ec, CurF1);
              if (Offset > 0)
              {
                BRepAdaptor_Surface CurSb1(CurF1), CurSb2(CurF2);
                TopoDS_Edge         anOffsetEdge = MakeOffsetEdge(Ec, Offset, CurSb1, CurSb2);
                anOffsetEdge.Orientation(Or1);
                Spine->PutInFirstOffset(anOffsetEdge);
              }
              FirstFace = CurF1;
              curor     = Or1;
              break;
            }
            else
            {
              for (Jt.Initialize(myEFMap(Ev)), Nbface = 0; Jt.More(); Jt.Next(), Nbface++)
              {
              }
              if (Nbface > 1)
              {
                CurSt = ChFiDS_BreakPoint;
              }
              Fini = ((!rev && av1v2 < ta) || (rev && (M_PI - av1v2) < ta));
            }
          }
        }
        Fini = Fini || (Nb == Spine->NbEdges());
      }
      Spine->SetFirstStatus(CurSt);
    }
  }
  // The corner builders walk a manifold face fan around each contour end vertex.
  const TopoDS_Vertex aFirstVertex = Spine->FirstVertex();
  const TopoDS_Vertex aLastVertex  = Spine->LastVertex();
  for (int anEnd = 0; anEnd < 2; ++anEnd)
  {
    const TopoDS_Vertex& anEndVertex = anEnd == 0 ? aFirstVertex : aLastVertex;
    if (anEnd == 1 && anEndVertex.IsSame(aFirstVertex))
    {
      break;
    }
    for (const TopoDS_Shape& anEdge : myVEMap(anEndVertex))
    {
      if (!BRep_Tool::Degenerated(TopoDS::Edge(anEdge)) && myEFMap(anEdge).Size() > 2)
      {
        Spine->SetErrorStatus(ChFiDS_NonManifoldEdge);
        return true;
      }
    }
  }
  return true;
}

//=================================================================================================

void ChFi3d_Builder::Remove(const TopoDS_Edge& E)
{
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel(myListStripe);

  for (; itel.More(); itel.Next())
  {
    const occ::handle<ChFiDS_Spine>& sp = itel.Value()->Spine();
    for (int j = 1; j <= sp->NbEdges(); j++)
    {
      if (E.IsSame(sp->Edges(j)))
      {
        myListStripe.Remove(itel);
        return;
      }
    }
  }
}

//=================================================================================================

occ::handle<ChFiDS_Spine> ChFi3d_Builder::Value(const int I) const
{
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel(myListStripe);
  for (int ic = 1; ic < I; ic++)
  {
    itel.Next();
  }
  return itel.Value()->Spine();
}

//=================================================================================================

int ChFi3d_Builder::NbElements() const
{
  int                                                    i = 0;
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel(myListStripe);
  for (; itel.More(); itel.Next())
  {
    const occ::handle<ChFiDS_Spine>& sp = itel.Value()->Spine();
    if (sp.IsNull())
    {
      break;
    }
    i++;
  }
  return i;
}

//=================================================================================================

int ChFi3d_Builder::Contains(const TopoDS_Edge& E) const
{
  int                                                    i = 1, j;
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel(myListStripe);
  for (; itel.More(); itel.Next(), i++)
  {
    const occ::handle<ChFiDS_Spine>& sp = itel.Value()->Spine();
    if (sp.IsNull())
    {
      break;
    }
    for (j = 1; j <= sp->NbEdges(); j++)
    {
      if (E.IsSame(sp->Edges(j)))
      {
        return i;
      }
    }
  }
  return 0;
}

//=================================================================================================

int ChFi3d_Builder::Contains(const TopoDS_Edge& E, int& IndexInSpine) const
{
  int i        = 1, j;
  IndexInSpine = 0;
  NCollection_List<occ::handle<ChFiDS_Stripe>>::Iterator itel(myListStripe);
  for (; itel.More(); itel.Next(), i++)
  {
    const occ::handle<ChFiDS_Spine>& sp = itel.Value()->Spine();
    if (sp.IsNull())
    {
      break;
    }
    for (j = 1; j <= sp->NbEdges(); j++)
    {
      if (E.IsSame(sp->Edges(j)))
      {
        IndexInSpine = j;
        return i;
      }
    }
  }
  return 0;
}

//=================================================================================================

double ChFi3d_Builder::Length(const int IC) const
{
  if (IC <= NbElements())
  {
    const occ::handle<ChFiDS_Spine>& sp = Value(IC);
    return sp->LastParameter(sp->NbEdges());
  }
  return -1;
}

//=================================================================================================

TopoDS_Vertex ChFi3d_Builder::FirstVertex(const int IC) const
{
  if (IC <= NbElements())
  {
    return Value(IC)->FirstVertex();
  }
  return TopoDS_Vertex();
}

//=================================================================================================

TopoDS_Vertex ChFi3d_Builder::LastVertex(const int IC) const
{
  if (IC <= NbElements())
  {
    return Value(IC)->LastVertex();
  }
  return TopoDS_Vertex();
}

//=================================================================================================

double ChFi3d_Builder::Abscissa(const int IC, const TopoDS_Vertex& V) const
{
  if (IC <= NbElements())
  {
    return Value(IC)->Absc(V);
  }
  return -1;
}

//=================================================================================================

double ChFi3d_Builder::RelativeAbscissa(const int IC, const TopoDS_Vertex& V) const
{
  if (IC <= NbElements())
  {
    return Abscissa(IC, V) / Length(IC);
  }
  return -1;
}

//=================================================================================================

bool ChFi3d_Builder::Closed(const int IC) const
{
  if (IC <= NbElements())
  {
    return Value(IC)->IsClosed();
  }
  return false;
}

//=================================================================================================

bool ChFi3d_Builder::ClosedAndTangent(const int IC) const
{
  if (IC <= NbElements())
  {
    return Value(IC)->IsPeriodic();
  }
  return false;
}
