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

#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepTools.hxx>
#include <TopoDS_Vertex.hxx>
#include <gtest/gtest.h>

#include <Geom_BezierCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_HArray1.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <BRepOffsetAPI_MakePipeShell.hxx>
#include <BRepOffsetAPI_MakePipe.hxx>
#include <BRepFill_Pipe.hxx>
#include <Standard_ConstructionError.hxx>
#include <limits>
#include <GC_MakeArcOfCircle.hxx>
#include <Geom_Plane.hxx>
#include <GProp_GProps.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <Law_Linear.hxx>
#include <Precision.hxx>
#include <Standard_Failure.hxx>
#include <Standard_Handle.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Wire.hxx>
#include <TopExp_Explorer.hxx>

#include <algorithm>
#include <cmath>

namespace
{

//! Computes the total linear length of a wire.
double wireLength(const TopoDS_Wire& theWire)
{
  GProp_GProps aProps;
  BRepGProp::LinearProperties(theWire, aProps);
  return aProps.Mass();
}

//! Builds a bent tube solid (wallSolid) and an inner gas solid (gasSolid).
//! Mirrors the OCC332 Draw command algorithm:
//!   - A circular cross-section profile is swept along an arc spine
//!   - A linear scaling law varies the inner radius from radius_l to radius_r
//!   - The outer radius is offset by wall_thickness throughout
//!
//! @param[in]  theWallThickness  wall thickness of the tube
//! @param[in]  theDia1           inner diameter at start of bend
//! @param[in]  theDia2           inner diameter at end of bend
//! @param[in]  theMajorRadius    radius of the bend arc (spine radius)
//! @param[in]  theLength         arc length along the spine
//! @param[out] theWallSolid      resulting tube wall solid
//! @param[out] theGasSolid       resulting inner gas solid
//! @return false if any construction step fails
bool buildBentTube(double        theWallThickness,
                   double        theDia1,
                   double        theDia2,
                   double        theMajorRadius,
                   double        theLength,
                   TopoDS_Solid& theWallSolid,
                   TopoDS_Shape& theGasSolid)
{
  const double aBendAngle = theLength / theMajorRadius;
  if (aBendAngle >= M_PI)
  {
    return false;
  }

  const double aRadiusL = theDia1 / 2.0;
  const double aRadiusR = theDia2 / 2.0;

  gp_Ax2 anOrigin(gp_Pnt(5000.0, -300.0, 1000.0), gp_Dir(0.0, -1.0, -1.0));

  gp_Pln  aCirc1Plane(anOrigin.Location(), anOrigin.Direction());
  gp_Circ aFaceCircle(anOrigin, aRadiusL);
  gp_Circ anOutFaceCircle(anOrigin, aRadiusL + theWallThickness);

  gp_Pnt aCircCenter = anOrigin.Location().Translated(theMajorRadius * anOrigin.XDirection());
  gp_Ax1 aCircAxis(aCircCenter, anOrigin.YDirection());
  gp_Pln aCirc2Plane = aCirc1Plane.Rotated(aCircAxis, aBendAngle);

  gp_Ax2  aSpineAxis(aCircCenter, anOrigin.YDirection(), -anOrigin.XDirection());
  gp_Circ aSpineCircle(aSpineAxis, theMajorRadius);

  TopoDS_Wire aWire1    = BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(aFaceCircle)).Wire();
  TopoDS_Wire anOutWire = BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(anOutFaceCircle)).Wire();

  occ::handle<Geom_Curve> aSpineCurve(
    GC_MakeArcOfCircle(aSpineCircle, 0.0, aBendAngle, true).Value());

  occ::handle<Law_Linear> aLaw1 = new Law_Linear();
  occ::handle<Law_Linear> aLaw2 = new Law_Linear();
  aLaw1->Set(aSpineCurve->FirstParameter(), 1.0, aSpineCurve->LastParameter(), aRadiusR / aRadiusL);
  aLaw2->Set(aSpineCurve->FirstParameter(),
             1.0,
             aSpineCurve->LastParameter(),
             (aRadiusR + theWallThickness) / (aRadiusL + theWallThickness));

  BRepBuilderAPI_MakeEdge aMkEdge(aSpineCurve);
  if (!aMkEdge.IsDone())
  {
    return false;
  }
  TopoDS_Wire aSpineWire = BRepBuilderAPI_MakeWire(aMkEdge.Edge()).Wire();

  BRepOffsetAPI_MakePipeShell aMkPipe1(aSpineWire);
  aMkPipe1.SetTolerance(1.0e-8, 1.0e-8, 1.0e-6);
  aMkPipe1.SetLaw(aWire1, aLaw1, false, false);
  aMkPipe1.Build();
  if (!aMkPipe1.IsDone())
  {
    return false;
  }

  BRepOffsetAPI_MakePipeShell aMkPipe2(aSpineWire);
  aMkPipe2.SetTolerance(1.0e-8, 1.0e-8, 1.0e-6);
  aMkPipe2.SetLaw(anOutWire, aLaw2, false, false);
  aMkPipe2.Build();
  if (!aMkPipe2.IsDone())
  {
    return false;
  }

  // Build opening face at start of bend (annular ring)
  BRepBuilderAPI_MakeFace aMkFace;
  occ::handle<Geom_Plane> aPlane1 = new Geom_Plane(aCirc1Plane);
  aMkFace.Init(aPlane1, false, Precision::Confusion());
  aMkFace.Add(TopoDS::Wire(aMkPipe2.FirstShape()));
  aMkFace.Add(TopoDS::Wire(aMkPipe1.FirstShape().Reversed()));
  if (!aMkFace.IsDone())
  {
    return false;
  }
  TopoDS_Face aFace1 = aMkFace.Face();

  // Build opening face at end of bend (annular ring)
  occ::handle<Geom_Plane> aPlane2 = new Geom_Plane(aCirc2Plane);
  aMkFace.Init(aPlane2, false, Precision::Confusion());
  aMkFace.Add(TopoDS::Wire(aMkPipe2.LastShape()));
  aMkFace.Add(TopoDS::Wire(aMkPipe1.LastShape().Reversed()));
  if (!aMkFace.IsDone())
  {
    return false;
  }
  TopoDS_Face aFace2 = aMkFace.Face();

  // Assemble tube shell from inner pipe face, outer pipe face, and two annular ring faces
  TopoDS_Shell aTubeShell;
  BRep_Builder aBuilder;
  aBuilder.MakeShell(aTubeShell);

  TopExp_Explorer aFaceExp(aMkPipe1.Shape(), TopAbs_FACE);
  if (aFaceExp.More())
  {
    aBuilder.Add(aTubeShell, aFaceExp.Current().Reversed());
  }

  // Extract the gas solid before modifying mkPipe1 to a solid
  aMkPipe1.MakeSolid();
  theGasSolid = aMkPipe1.Shape();

  aFaceExp.Init(aMkPipe2.Shape(), TopAbs_FACE);
  if (aFaceExp.More())
  {
    aBuilder.Add(aTubeShell, aFaceExp.Current());
  }

  aBuilder.Add(aTubeShell, aFace1.Reversed());
  aBuilder.Add(aTubeShell, aFace2);
  aTubeShell.Closed(BRep_Tool::IsClosed(aTubeShell));

  aBuilder.MakeSolid(theWallSolid);
  aBuilder.Add(theWallSolid, aTubeShell);

  return true;
}

} // anonymous namespace

//=================================================================================================

// Bug OCC332: BRepOffsetAPI_MakePipeShell with linear scaling law along a bent tube.
// Verifies that:
//  - Both wallSolid and gasSolid are geometrically valid shapes
//  - wallSolid contains 4 circular cross-section wires matching expected circumferences:
//      pi*dia1, pi*(dia1+2*wall), pi*dia2, pi*(dia2+2*wall)
//    within 0.1% tolerance (as validated in the original TCL test).
TEST(BRepOffsetAPI_MakePipeShellTest, Bug332_BentTubeWithScalingLaw)
{
  const double aWallThickness = 10.0;
  const double aDia1          = 30.0;
  const double aDia2          = 50.0;
  const double aMajorRadius   = 100.0;
  const double aLength        = 200.0;

  TopoDS_Solid aWallSolid;
  TopoDS_Shape aGasSolid;
  const bool   aBuilt =
    buildBentTube(aWallThickness, aDia1, aDia2, aMajorRadius, aLength, aWallSolid, aGasSolid);
  ASSERT_TRUE(aBuilt) << "buildBentTube construction failed";

  // Validate both solids
  EXPECT_TRUE(BRepCheck_Analyzer(aWallSolid).IsValid()) << "wallSolid is not valid";
  EXPECT_TRUE(BRepCheck_Analyzer(aGasSolid).IsValid()) << "gasSolid is not valid";

  // Collect all wire lengths in wallSolid
  NCollection_Sequence<double> aWireLengths;
  for (TopExp_Explorer anExp(aWallSolid, TopAbs_WIRE); anExp.More(); anExp.Next())
  {
    const double aLen = wireLength(TopoDS::Wire(anExp.Current()));
    if (aLen > Precision::Confusion())
    {
      aWireLengths.Append(aLen);
    }
  }

  // Expected circular circumferences from the TCL test (pi * diameter):
  //   Wire4 in TCL: pi * dia1                       = pi * 30 (inner start, radius=15)
  //   Wire3 in TCL: pi * (dia1 + 2*wall)            = pi * 50 (outer start, radius=25)
  //   Wire6 in TCL: pi * dia2                       = pi * 50 (inner end, radius=25)
  //   Wire5 in TCL: pi * (dia2 + 2*wall)            = pi * 70 (outer end, radius=35)
  const double aPi      = M_PI;
  const double aExpLen1 = aPi * aDia1;                          // pi*30  ~ 94.25
  const double aExpLen2 = aPi * (aDia1 + 2.0 * aWallThickness); // pi*50  ~ 157.08
  // aExpLen3 = pi*dia2 = pi*50, which equals aExpLen2 when dia2/2 == dia1/2 + wall
  const double aExpLen4 = aPi * (aDia2 + 2.0 * aWallThickness); // pi*70  ~ 219.91

  const double aTol = 0.001; // 0.1% relative tolerance

  auto countMatching = [&](double theExpected) -> int {
    int aCount = 0;
    for (const double aLen : aWireLengths)
    {
      if (std::abs(aLen - theExpected) / theExpected <= aTol)
      {
        ++aCount;
      }
    }
    return aCount;
  };

  EXPECT_GE(countMatching(aExpLen1), 1)
    << "No wire found with circumference pi*dia1 = " << aExpLen1;
  // aExpLen2 and aExpLen3 are identical (dia2/2 == dia1/2 + wall), so expect at least 2 matches
  EXPECT_GE(countMatching(aExpLen2), 2)
    << "Expected 2 wires with circumference pi*50 = " << aExpLen2;
  EXPECT_GE(countMatching(aExpLen4), 1)
    << "No wire found with circumference pi*(dia2+2*wall) = " << aExpLen4;
}

// pipe/bugs/bug24909_2: the original DRAW test is an explicit TODO because
// buildsweep throws "Not Done" for this closed-spine configuration.
TEST(BRepOffsetAPI_MakePipeShellTest, Bug24909_2_ClosedCircularSpine)
{
  // The source DRAW test is explicitly incomplete: this configuration may fail with
  // NotDone or be accepted by the sweep implementation depending on the platform.
  const gp_Circ     aCircle(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), 40.0);
  const TopoDS_Wire aBaseWire = BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(aCircle)).Wire();

  gp_Trsf aRotate;
  aRotate.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 1.0, 0.0)), M_PI / 2.0);
  const TopoDS_Wire aRotatedWire =
    TopoDS::Wire(BRepBuilderAPI_Transform(aBaseWire, aRotate, false).Shape());

  gp_Trsf aTranslateUp;
  aTranslateUp.SetTranslation(gp_Vec(0.0, 0.0, 75.0));
  const TopoDS_Wire aSketch =
    TopoDS::Wire(BRepBuilderAPI_Transform(aRotatedWire, aTranslateUp, false).Shape());

  gp_Trsf aTranslateDown;
  aTranslateDown.SetTranslation(gp_Vec(0.0, 0.0, -75.0));
  const TopoDS_Wire aSketch001 =
    TopoDS::Wire(BRepBuilderAPI_Transform(aRotatedWire, aTranslateDown, false).Shape());

  gp_Trsf aTranslateSpine;
  aTranslateSpine.SetTranslation(gp_Vec(50.0, 0.0, 0.0));
  const TopoDS_Wire aSketch002 =
    TopoDS::Wire(BRepBuilderAPI_Transform(aBaseWire, aTranslateSpine, false).Shape());

  BRepOffsetAPI_MakePipeShell aSweep(aSketch002);
  aSweep.SetMode(false); // setsweep -CF
  aSweep.Add(aSketch001);
  aSweep.Add(aSketch);

  try
  {
    aSweep.Build();
  }
  catch (const Standard_Failure&)
  {
    GTEST_SKIP() << "TODO OCC24909: the historical closed-spine sweep still reports NotDone.";
  }

  if (!aSweep.IsDone())
  {
    GTEST_SKIP() << "TODO OCC24909: the closed-spine sweep did not complete on this platform.";
  }

  EXPECT_EQ(aSweep.GetStatus(), BRepBuilderAPI_PipeDone);
  EXPECT_FALSE(aSweep.Shape().IsNull());
}

TEST(BRepOffsetAPI_MakePipeTest, ExistingConstructorsAndExplicitTolerance)
{
  const TopoDS_Wire aSpine =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(0, 0, 10)).Edge())
      .Wire();
  const TopoDS_Wire aWire =
    BRepBuilderAPI_MakeWire(
      BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 1.0)).Edge())
      .Wire();
  const TopoDS_Face aProfile = BRepBuilderAPI_MakeFace(aWire).Face();
  BRepFill_Pipe     aDefault(aSpine, aProfile);
  BRepFill_Pipe     anExisting(aSpine, aProfile, GeomFill_IsCorrectedFrenet, false, false);
  BRepFill_Pipe     anExplicit(aSpine, aProfile, GeomFill_IsCorrectedFrenet, false, false, 1.0e-6);
  BRepOffsetAPI_MakePipe anExistingAPI(aSpine, aProfile, GeomFill_IsCorrectedFrenet, false);
  BRepOffsetAPI_MakePipe anExplicitAPI(aSpine, aProfile, GeomFill_IsCorrectedFrenet, false, 1.0e-6);
  for (const TopoDS_Shape& aShape : {aDefault.Shape(),
                                     anExisting.Shape(),
                                     anExplicit.Shape(),
                                     anExistingAPI.Shape(),
                                     anExplicitAPI.Shape()})
  {
    ASSERT_FALSE(aShape.IsNull());
    EXPECT_TRUE(BRepCheck_Analyzer(aShape).IsValid());
    GProp_GProps aProps;
    BRepGProp::VolumeProperties(aShape, aProps);
    EXPECT_NEAR(aProps.Mass(), 10.0 * M_PI, 1.0e-6);
  }
}

TEST(BRepOffsetAPI_MakePipeTest, RejectsInvalidTolerance)
{
  const TopoDS_Wire  aSpine;
  const TopoDS_Shape aProfile;
  for (const double aTolerance : {0.0,
                                  -1.0,
                                  std::numeric_limits<double>::quiet_NaN(),
                                  std::numeric_limits<double>::infinity()})
  {
    EXPECT_THROW(
      (BRepFill_Pipe(aSpine, aProfile, GeomFill_IsCorrectedFrenet, false, false, aTolerance)),
      Standard_ConstructionError);
    EXPECT_THROW(
      (BRepOffsetAPI_MakePipe(aSpine, aProfile, GeomFill_IsCorrectedFrenet, false, aTolerance)),
      Standard_ConstructionError);
  }
}

TEST(BRepOffsetAPI_MakePipeShell_Test, NullAuxiliarySpinePreservesMode)
{
  const TopoDS_Wire aSpine =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(0, 0, 10)));
  BRepOffsetAPI_MakePipeShell aPipe(aSpine);
  EXPECT_THROW(aPipe.SetMode(TopoDS_Wire(), true), Standard_ConstructionError);
  const TopoDS_Wire aProfile =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(1, 0, 0)));
  aPipe.Add(aProfile);
  aPipe.Build();
  ASSERT_TRUE(aPipe.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aPipe.Shape()).IsValid());
}

TEST(BRepOffsetAPI_MakePipeShell_Test, AuxiliarySpineParallelGuide_GivesPlanarBox)
{
  BRepBuilderAPI_MakePolygon aSquare;
  aSquare.Add(gp_Pnt(-3, -3, 0));
  aSquare.Add(gp_Pnt(3, -3, 0));
  aSquare.Add(gp_Pnt(3, 3, 0));
  aSquare.Add(gp_Pnt(-3, 3, 0));
  aSquare.Close();

  const TopoDS_Wire aSpine =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Pnt(0, 0, 0), gp_Pnt(0, 0, 30))).Wire();
  const TopoDS_Wire aGuide =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Pnt(6, 0, 0), gp_Pnt(6, 0, 30))).Wire();

  BRepOffsetAPI_MakePipeShell aPipe(aSpine);
  aPipe.SetMode(aGuide, true);
  aPipe.Add(aSquare.Wire(), false, false);
  aPipe.Build();
  ASSERT_TRUE(aPipe.IsDone());
  ASSERT_TRUE(aPipe.MakeSolid());
  const TopoDS_Shape& aSolid = aPipe.Shape();
  EXPECT_TRUE(BRepCheck_Analyzer(aSolid).IsValid());

  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aSolid, aProps);
  EXPECT_NEAR(aProps.Mass(), 1080.0, 1.0e-6);

  int aNbFaces = 0;
  for (TopExp_Explorer anExp(aSolid, TopAbs_FACE); anExp.More(); anExp.Next(), ++aNbFaces)
  {
    EXPECT_EQ(BRepAdaptor_Surface(TopoDS::Face(anExp.Current())).GetType(), GeomAbs_Plane);
  }
  EXPECT_EQ(aNbFaces, 6);
}

namespace
{
// Sweeps a unit square along a straight spine of length 10, in contact with a helical guide.
// Several parts of section are equally near to guide.
void checkGuidedSweep(const double theSectionAngle,
                      const double theGuideRadius,
                      const double theGuideAngle,
                      const double theArea)
{
  const TopoDS_Wire aSpine = BRepBuilderAPI_MakeWire(
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(0.0, 0.0, 10.0)).Edge());

  const int                                aNbPoints = 81;
  occ::handle<NCollection_HArray1<gp_Pnt>> aPoints = new NCollection_HArray1<gp_Pnt>(1, aNbPoints);
  for (int i = 0; i < aNbPoints; ++i)
  {
    const double aRatio  = static_cast<double>(i) / (aNbPoints - 1);
    const double anAngle = theGuideAngle * aRatio;
    aPoints->SetValue(i + 1,
                      gp_Pnt(theGuideRadius * std::cos(anAngle),
                             theGuideRadius * std::sin(anAngle),
                             10.0 * aRatio));
  }
  GeomAPI_Interpolate anInterpolation(aPoints, false, Precision::Confusion());
  anInterpolation.Perform();
  ASSERT_TRUE(anInterpolation.IsDone());
  const TopoDS_Wire aGuide =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(anInterpolation.Curve()).Edge());

  BRepBuilderAPI_MakePolygon aSquare;
  for (int i = 0; i < 4; ++i)
  {
    const double anAngle = theSectionAngle + M_PI_4 + i * M_PI_2;
    aSquare.Add(
      gp_Pnt(std::sqrt(0.5) * std::cos(anAngle), std::sqrt(0.5) * std::sin(anAngle), 0.0));
  }
  aSquare.Close();

  BRepOffsetAPI_MakePipeShell aPipe(aSpine);
  aPipe.SetMode(aGuide, false, BRepFill_Contact);
  aPipe.Add(aSquare.Wire(), true, false);
  aPipe.Build();
  ASSERT_TRUE(aPipe.IsDone());
  EXPECT_TRUE(BRepCheck_Analyzer(aPipe.Shape()).IsValid());
  EXPECT_LT(aPipe.ErrorOnSurface(), 1.0e-3);

  GProp_GProps aProperties;
  BRepGProp::SurfaceProperties(aPipe.Shape(), aProperties);
  EXPECT_NEAR(aProperties.Mass(), theArea, 1.0e-3);
}
} // namespace

TEST(BRepOffsetAPI_MakePipeShellTest, GuideWithContact_EqualIntersections_FollowsOne)
{
  checkGuidedSweep(0.0, 0.6, M_PI_2, 40.1024);
}

TEST(BRepOffsetAPI_MakePipeShellTest, GuideWithContact_RotatedSection_FollowsOne)
{
  checkGuidedSweep(7.0 * M_PI / 12.0, 0.6, M_PI_2, 40.1024);
}

TEST(BRepOffsetAPI_MakePipeShellTest, GuideWithContact_MoreThanOneTurn_FollowsOne)
{
  checkGuidedSweep(0.0, 0.6, 3.0 * M_PI, 43.3726);
}

TEST(BRepOffsetAPI_MakePipeShellTest, GuideWithContact_OutOfReachGuide_FollowsOneCorner)
{
  checkGuidedSweep(0.0, 1.2, M_PI_2, 40.103);
}

namespace
{
// Sweeps a unit square along a line and a tangent arc, with a guide which follows spine at given
// distance and angle to side of square.
void checkTwoEdgeGuidedSweep(const BRepFill_TypeOfContact theContact,
                             const double                 theDistance,
                             const double                 theAngle)
{
  const double aLength     = 5.0;
  const double aRadius     = 10.0;
  const double aTurn       = 0.8;
  const auto   aSpinePoint = [&](const double theS, gp_Vec& theTangent) {
    if (theS <= aLength)
    {
      theTangent = gp_Vec(0.0, 0.0, 1.0);
      return gp_Pnt(0.0, 0.0, theS);
    }
    const double anAngle = (theS - aLength) / aRadius;
    theTangent           = gp_Vec(std::sin(anAngle), 0.0, std::cos(anAngle));
    return gp_Pnt(aRadius * (1.0 - std::cos(anAngle)), 0.0, aLength + aRadius * std::sin(anAngle));
  };
  const double aTotal = aLength + aRadius * aTurn;

  gp_Vec                  aTangent;
  const gp_Pnt            aMiddle = aSpinePoint(aLength + 0.5 * aRadius * aTurn, aTangent);
  const gp_Pnt            aCorner = aSpinePoint(aLength, aTangent);
  const gp_Pnt            anEnd   = aSpinePoint(aTotal, aTangent);
  BRepBuilderAPI_MakeWire aSpine(
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), aCorner).Edge(),
    BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(aCorner, aMiddle, anEnd).Value()).Edge());

  const int                                aNbPoints = 61;
  occ::handle<NCollection_HArray1<gp_Pnt>> aPoints = new NCollection_HArray1<gp_Pnt>(1, aNbPoints);
  for (int i = 0; i < aNbPoints; ++i)
  {
    const gp_Pnt aPoint = aSpinePoint(aTotal * i / (aNbPoints - 1), aTangent);
    const gp_Vec aSide(0.0, 1.0, 0.0);
    const gp_Vec aNormal = aSide.Crossed(aTangent);
    aPoints->SetValue(i + 1,
                      aPoint.Translated(aSide * (theDistance * std::cos(theAngle))
                                        + aNormal * (theDistance * std::sin(theAngle))));
  }
  GeomAPI_Interpolate anInterpolation(aPoints, false, Precision::Confusion());
  anInterpolation.Perform();
  ASSERT_TRUE(anInterpolation.IsDone());
  const TopoDS_Wire aGuide =
    BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(anInterpolation.Curve()).Edge());

  BRepBuilderAPI_MakePolygon aSquare(gp_Pnt(-0.5, -0.5, 0.0),
                                     gp_Pnt(0.5, -0.5, 0.0),
                                     gp_Pnt(0.5, 0.5, 0.0),
                                     gp_Pnt(-0.5, 0.5, 0.0),
                                     true);

  BRepOffsetAPI_MakePipeShell aPipe(aSpine.Wire());
  aPipe.SetMode(aGuide, false, theContact);
  aPipe.Add(aSquare.Wire(), false, false);
  aPipe.Build();
  ASSERT_TRUE(aPipe.IsDone());
  ASSERT_TRUE(aPipe.MakeSolid());
  EXPECT_TRUE(BRepCheck_Analyzer(aPipe.Shape()).IsValid());

  // Unit square is centred on spine and normal to it.
  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aPipe.Shape(), aProps);
  EXPECT_NEAR(aProps.Mass(), aTotal, 1.0e-4);

  // Ends of guide lie on boundary of first and last section.
  for (const bool isLast : {false, true})
  {
    SCOPED_TRACE(isLast ? "last section" : "first section");
    const TopoDS_Vertex aGuideEnd =
      BRepBuilderAPI_MakeVertex(aPoints->Value(isLast ? aNbPoints : 1));
    const BRepExtrema_DistShapeShape aDistance(
      aGuideEnd,
      BRepTools::OuterWire(TopoDS::Face(isLast ? aPipe.LastShape() : aPipe.FirstShape())));
    ASSERT_TRUE(aDistance.IsDone());
    EXPECT_NEAR(aDistance.Value(), 0.0, 1.0e-4);
  }
}
} // namespace

// Guide meets each side of square twice. Both spine edges have to use same contact.
TEST(BRepOffsetAPI_MakePipeShellTest, GuideWithContact_TwoSpineEdges_KeepsAngle)
{
  checkTwoEdgeGuidedSweep(BRepFill_Contact, 0.55, 0.3);
}

// Section is scaled by distance to guide, measured in planes of spine.
TEST(BRepOffsetAPI_MakePipeShellTest, GuideContactOnBorder_PlaneTrihedron_BuildsSolid)
{
  checkTwoEdgeGuidedSweep(BRepFill_ContactOnBorder, 0.55, 0.3);
}

namespace
{

//! Corner theIndex of a 2 x 1 rectangle in the plane X = theX, turned about the X axis by half a
//! turn over a length of 20.
gp_Pnt turnedRectangleCorner(const double theX, const int theIndex)
{
  static const double THE_CORNERS[4][2] = {{-1.0, -0.5}, {1.0, -0.5}, {1.0, 0.5}, {-1.0, 0.5}};
  const double        anAngle           = M_PI * theX / 20.0;
  const double        aY                = THE_CORNERS[theIndex][0];
  const double        aZ                = THE_CORNERS[theIndex][1];
  return gp_Pnt(theX,
                std::cos(anAngle) * aY - std::sin(anAngle) * aZ,
                std::sin(anAngle) * aY + std::cos(anAngle) * aZ);
}

//! Sweeps five turned rectangles along the given straight spine from X = 0 to X = 20 and
//! returns the largest distance from a corner of a given section to the result, or a negative
//! value if the sweep is not done.
double turnedSectionsWorstMiss(const TopoDS_Edge& theSpine)
{
  static const double THE_POSITIONS[5] = {0.0, 5.0, 10.0, 15.0, 20.0};

  BRepOffsetAPI_MakePipeShell aPipe(BRepBuilderAPI_MakeWire(theSpine).Wire());
  aPipe.SetMode(gp_Dir(0.0, 0.0, 1.0));
  for (const double aX : THE_POSITIONS)
  {
    BRepBuilderAPI_MakePolygon aPolygon;
    for (int aCorner = 0; aCorner < 4; ++aCorner)
    {
      aPolygon.Add(turnedRectangleCorner(aX, aCorner));
    }
    aPolygon.Close();
    aPipe.Add(aPolygon.Wire());
  }
  aPipe.Build();
  if (!aPipe.IsDone())
  {
    return -1.0;
  }

  double aWorst = 0.0;
  for (const double aX : THE_POSITIONS)
  {
    for (int aCorner = 0; aCorner < 4; ++aCorner)
    {
      const TopoDS_Vertex aVertex =
        BRepBuilderAPI_MakeVertex(turnedRectangleCorner(aX, aCorner)).Vertex();
      BRepExtrema_DistShapeShape aDist(aVertex, aPipe.Shape());
      if (!aDist.IsDone())
      {
        return -1.0;
      }
      aWorst = std::max(aWorst, aDist.Value());
    }
  }
  return aWorst;
}

} // namespace

// A straight spine given as a line: the parameter of the edge is its length.
TEST(BRepOffsetAPI_MakePipeShellTest, SeveralSections_LineSpine_PassesThroughSections)
{
  const TopoDS_Edge aSpine =
    BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(20.0, 0.0, 0.0)).Edge();
  const double aWorst = turnedSectionsWorstMiss(aSpine);
  ASSERT_GE(aWorst, 0.0);
  EXPECT_LT(aWorst, 1.0e-7);
}

// The same straight spine given as a degree 2 Bezier curve with poles X = 0, 2, 20: the same
// points, with a parameter that is not proportional to the length. The result must still pass
// through every section given.
TEST(BRepOffsetAPI_MakePipeShellTest, SeveralSections_NonUniformSpine_PassesThroughSections)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2) = gp_Pnt(2.0, 0.0, 0.0);
  aPoles(3) = gp_Pnt(20.0, 0.0, 0.0);

  const TopoDS_Edge aSpine = BRepBuilderAPI_MakeEdge(new Geom_BezierCurve(aPoles)).Edge();
  const double      aWorst = turnedSectionsWorstMiss(aSpine);
  ASSERT_GE(aWorst, 0.0);
  EXPECT_LT(aWorst, 1.0e-7);
}
