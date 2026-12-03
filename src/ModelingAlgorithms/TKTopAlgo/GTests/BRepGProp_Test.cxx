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

#include <BRepAlgoAPI_Cut.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <BRepGProp_Domain.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepGProp_Sinert.hxx>
#include <BRepGProp_Vinert.hxx>
#include <BRepGProp_VinertGK.hxx>
#include <BRepLib.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRep_Builder.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Line.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_Surface.hxx>
#include <Geom_SurfaceOfLinearExtrusion.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Mat.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_XYZ.hxx>
#include <GProp_GProps.hxx>
#include <GProp_PrincipalProps.hxx>
#include <MathUtils_Gauss.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>
#include <Standard_Handle.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>

#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <Geom_Circle.hxx>
#include <gp_Ax1.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <MathUtils_Vector.hxx>
#include <limits>
#include <gtest/gtest.h>

#include <array>
#include <cmath>

namespace
{
void expectGPropsNear(const GProp_GProps& theActual,
                      const GProp_GProps& theExpected,
                      const double        theTolerance)
{
  EXPECT_NEAR(theActual.Mass(), theExpected.Mass(), theTolerance);
  EXPECT_NEAR(theActual.CentreOfMass().X(), theExpected.CentreOfMass().X(), theTolerance);
  EXPECT_NEAR(theActual.CentreOfMass().Y(), theExpected.CentreOfMass().Y(), theTolerance);
  EXPECT_NEAR(theActual.CentreOfMass().Z(), theExpected.CentreOfMass().Z(), theTolerance);

  const gp_Mat anActualInertia   = theActual.MatrixOfInertia();
  const gp_Mat anExpectedInertia = theExpected.MatrixOfInertia();
  for (int aRow = 1; aRow <= 3; ++aRow)
  {
    for (int aColumn = 1; aColumn <= 3; ++aColumn)
    {
      EXPECT_NEAR(anActualInertia.Value(aRow, aColumn),
                  anExpectedInertia.Value(aRow, aColumn),
                  theTolerance);
    }
  }
}

//! Extrusion height along +Z, mm.
constexpr double THE_PRISM_HEIGHT = 10.0;

// Relative tolerance for adaptive integration and non-polynomial references.
constexpr double THE_ADAPTIVE_EPS = 1.0e-9;

// Rounding bound for about 1e3 products in polynomial profile integrals.
constexpr double THE_ROUNDOFF_TOL = 4096.0 * std::numeric_limits<double>::epsilon();

//! Star profile r = THE_STAR_RADIUS + THE_STAR_AMPLITUDE * cos(3 angle).
constexpr double THE_STAR_RADIUS    = 5.0;
constexpr double THE_STAR_AMPLITUDE = 1.0;

//! Largest |x|, |y| of the test profiles; sizes the coordinate tolerances.
constexpr double THE_PROFILE_EXTENT = THE_STAR_RADIUS + THE_STAR_AMPLITUDE;

// Applies theFunc(point, derivative, weight) on each span using the highest Gauss order.
template <typename Func>
void integrateSpans(const occ::handle<Geom_BSplineCurve>&   theCurve,
                    const NCollection_LinearVector<double>& theBreaks,
                    Func                                    theFunc)
{
  MathUtils_Vector aNodes(1, MathUtils::THE_GAUSS_TABLE_MAX_ORDER);
  MathUtils_Vector aWeights(1, MathUtils::THE_GAUSS_TABLE_MAX_ORDER);
  MathUtils::GetGaussPointsAndWeights(MathUtils::THE_GAUSS_TABLE_MAX_ORDER, aNodes, aWeights);
  for (size_t aSpan = 0; aSpan + 1 < theBreaks.Size(); ++aSpan)
  {
    const double aHalf = 0.5 * (theBreaks[aSpan + 1] - theBreaks[aSpan]);
    const double aMid  = theBreaks[aSpan] + aHalf;
    for (int aGauss = aNodes.Lower(); aGauss <= aNodes.Upper(); ++aGauss)
    {
      const auto [aPnt, aD1] = theCurve->EvalD1(aMid + aHalf * aNodes(aGauss));
      theFunc(aPnt, aD1, aWeights(aGauss) * aHalf);
    }
  }
}

//! Integrals over a closed planar profile in the XY plane.
struct SectionIntegrals
{
  double Area    = 0.0; //!< mm^2, 1/2 * closed integral of (x dy - y dx)
  double MomentX = 0.0; //!< mm^3, integral of x over the section = 1/2 * integral of x^2 dy
  double MomentY = 0.0; //!< mm^3, integral of y over the section = -1/2 * integral of y^2 dx
  double Length  = 0.0; //!< mm, perimeter
};

//! Expected results for the extrusion solid.
struct ExtrusionExpected
{
  double Volume = 0.0;        //!< mm^3, negative for a reversed solid
  double Area   = 0.0;        //!< mm^2, whole boundary
  gp_Pnt Centroid;            //!< center of mass of the volume
  double ShiftLength = 0.0;   //!< mm, distance of the geometry from the origin
  double RelTol      = 0.0;   //!< relative tolerance for the exact references
  bool   CheckFixed  = false; //!< also check the default (non-adaptive) overloads
};

// Collects range bounds and interior knots in increasing order.
void collectBreaks(const occ::handle<Geom_BSplineCurve>& theCurve,
                   const double                          theFirst,
                   const double                          theLast,
                   NCollection_LinearVector<double>&     theBreaks)
{
  theBreaks.Clear();
  theBreaks.Append(theFirst);
  const double aFirstKnot = theCurve->FirstParameter();
  double       aPeriod    = 0.0;
  int          aLastIndex = theCurve->NbKnots();
  int          aCycleMin  = 0;
  int          aCycleMax  = 0;
  if (theCurve->IsPeriodic())
  {
    // The last knot repeats the first one of the next cycle.
    aPeriod    = theCurve->LastParameter() - aFirstKnot;
    aLastIndex = theCurve->NbKnots() - 1;
    aCycleMin  = static_cast<int>(std::floor((theFirst - aFirstKnot) / aPeriod));
    aCycleMax  = static_cast<int>(std::floor((theLast - aFirstKnot) / aPeriod));
  }
  for (int aCycle = aCycleMin; aCycle <= aCycleMax; ++aCycle)
  {
    for (int aKnotIdx = 1; aKnotIdx <= aLastIndex; ++aKnotIdx)
    {
      const double aKnot = theCurve->Knot(aKnotIdx) + aCycle * aPeriod;
      if (aKnot > theFirst && aKnot < theLast)
      {
        theBreaks.Append(aKnot);
      }
    }
  }
  theBreaks.Append(theLast);
}

// Integrates by Green's theorem, optionally closing the curve with an exact chord integral.
SectionIntegrals integrateSection(const occ::handle<Geom_BSplineCurve>& theCurve,
                                  const double                          theFirst,
                                  const double                          theLast,
                                  const bool                            theWithChord)
{
  NCollection_LinearVector<double> aBreaks;
  collectBreaks(theCurve, theFirst, theLast, aBreaks);

  SectionIntegrals aSum;
  integrateSpans(theCurve,
                 aBreaks,
                 [&aSum](const gp_Pnt& thePnt, const gp_Vec& theD1, double theW) {
                   aSum.Area += theW * 0.5 * (thePnt.X() * theD1.Y() - thePnt.Y() * theD1.X());
                   aSum.MomentX += theW * 0.5 * thePnt.X() * thePnt.X() * theD1.Y();
                   aSum.MomentY -= theW * 0.5 * thePnt.Y() * thePnt.Y() * theD1.X();
                   aSum.Length += theW * std::sqrt(theD1.X() * theD1.X() + theD1.Y() * theD1.Y());
                 });

  if (theWithChord)
  {
    const gp_Pnt aStart = theCurve->EvalD0(theLast);
    const gp_Pnt anEnd  = theCurve->EvalD0(theFirst);
    const double aDx    = anEnd.X() - aStart.X();
    const double aDy    = anEnd.Y() - aStart.Y();
    aSum.Area += 0.5 * (aStart.X() * anEnd.Y() - anEnd.X() * aStart.Y());
    aSum.MomentX +=
      0.5 * aDy * (aStart.X() * aStart.X() + aStart.X() * anEnd.X() + anEnd.X() * anEnd.X()) / 3.0;
    aSum.MomentY -=
      0.5 * aDx * (aStart.Y() * aStart.Y() + aStart.Y() * anEnd.Y() + anEnd.Y() * anEnd.Y()) / 3.0;
    aSum.Length += std::sqrt(aDx * aDx + aDy * aDy);
  }
  return aSum;
}

// Periodic star in the XY plane, with optional weights 1 + 0.5 sin(2 angle).
occ::handle<Geom_BSplineCurve> makeProfile(const int                         theDegree,
                                           const NCollection_Array1<double>& theKnots,
                                           const NCollection_Array1<int>&    theMults,
                                           const bool                        theIsRational)
{
  int aNbPoles = 0;
  for (int anIdx = theMults.Lower(); anIdx < theMults.Upper(); ++anIdx)
  {
    aNbPoles += theMults.Value(anIdx);
  }
  NCollection_Array1<gp_Pnt> aPoles(1, aNbPoles);
  NCollection_Array1<double> aWeights(1, aNbPoles);
  for (int anIdx = 1; anIdx <= aNbPoles; ++anIdx)
  {
    const double anAngle = 2.0 * M_PI * (anIdx - 1) / aNbPoles;
    const double aRadius = THE_STAR_RADIUS + THE_STAR_AMPLITUDE * std::cos(3.0 * anAngle);
    aPoles.SetValue(anIdx, gp_Pnt(aRadius * std::cos(anAngle), aRadius * std::sin(anAngle), 0.0));
    aWeights.SetValue(anIdx, 1.0 + 0.5 * std::sin(2.0 * anAngle));
  }
  if (theIsRational)
  {
    return new Geom_BSplineCurve(aPoles, aWeights, theKnots, theMults, theDegree, true);
  }
  return new Geom_BSplineCurve(aPoles, theKnots, theMults, theDegree, true);
}

//! Uniform knots 0..theNbPoles, all multiplicities 1.
occ::handle<Geom_BSplineCurve> makeUniformProfile(const int  theDegree,
                                                  const int  theNbPoles,
                                                  const bool theIsRational = false)
{
  NCollection_Array1<double> aKnots(1, theNbPoles + 1);
  NCollection_Array1<int>    aMults(1, theNbPoles + 1);
  aMults.Init(1);
  for (int anIdx = 1; anIdx <= theNbPoles + 1; ++anIdx)
  {
    aKnots.SetValue(anIdx, anIdx - 1);
  }
  return makeProfile(theDegree, aKnots, aMults, theIsRational);
}

// Extrudes a full period or a chord-closed arc along +Z.
TopoDS_Shape makeExtrusion(const occ::handle<Geom_BSplineCurve>& theCurve,
                           const double                          theFirst,
                           const double                          theLast,
                           const bool                            theWithChord)
{
  TopoDS_Wire aWire;
  if (theWithChord)
  {
    const TopoDS_Vertex     aStart = BRepBuilderAPI_MakeVertex(theCurve->EvalD0(theFirst));
    const TopoDS_Vertex     anEnd  = BRepBuilderAPI_MakeVertex(theCurve->EvalD0(theLast));
    BRepBuilderAPI_MakeEdge anArc(theCurve, aStart, anEnd, theFirst, theLast);
    BRepBuilderAPI_MakeEdge aChord(anEnd, aStart);
    if (!anArc.IsDone() || !aChord.IsDone())
    {
      return TopoDS_Shape();
    }
    BRepBuilderAPI_MakeWire aMakeWire;
    aMakeWire.Add(anArc.Edge());
    aMakeWire.Add(aChord.Edge());
    if (!aMakeWire.IsDone())
    {
      return TopoDS_Shape();
    }
    aWire = aMakeWire.Wire();
  }
  else
  {
    BRepBuilderAPI_MakeEdge anEdge(theCurve, theFirst, theLast);
    if (!anEdge.IsDone())
    {
      return TopoDS_Shape();
    }
    BRepBuilderAPI_MakeWire aMakeWire(anEdge.Edge());
    if (!aMakeWire.IsDone())
    {
      return TopoDS_Shape();
    }
    aWire = aMakeWire.Wire();
  }
  BRepBuilderAPI_MakeFace aMakeFace(aWire, true);
  if (!aMakeFace.IsDone())
  {
    return TopoDS_Shape();
  }
  BRepPrimAPI_MakePrism aPrism(aMakeFace.Face(), gp_Vec(0.0, 0.0, THE_PRISM_HEIGHT));
  return aPrism.IsDone() ? aPrism.Shape() : TopoDS_Shape();
}

//! Expected values for the extrusion of a profile with the given integrals.
ExtrusionExpected makeExpected(const SectionIntegrals& theSection,
                               const gp_Vec&           theShift,
                               const double            theRelTol)
{
  ExtrusionExpected anExpected;
  anExpected.Volume      = THE_PRISM_HEIGHT * theSection.Area;
  anExpected.Area        = 2.0 * theSection.Area + THE_PRISM_HEIGHT * theSection.Length;
  anExpected.Centroid    = gp_Pnt(theSection.MomentX / theSection.Area + theShift.X(),
                               theSection.MomentY / theSection.Area + theShift.Y(),
                               0.5 * THE_PRISM_HEIGHT + theShift.Z());
  anExpected.ShiftLength = theShift.Magnitude();
  anExpected.RelTol      = theRelTol;
  return anExpected;
}

// Checks default and adaptive integration. Tolerances include shift * area
// for cancellation in face contributions measured from the origin.
void expectExtrusionProperties(const TopoDS_Shape& theShape, const ExtrusionExpected& theExpected)
{
  const double aVolumeScale =
    std::abs(theExpected.Volume) + theExpected.ShiftLength * theExpected.Area;
  const double aVolumeTol  = theExpected.RelTol * aVolumeScale;
  const double anAreaTol   = theExpected.RelTol * theExpected.Area;
  const double aCoordScale = theExpected.ShiftLength + THE_PRISM_HEIGHT + THE_PROFILE_EXTENT;
  const double aCoordTol   = theExpected.RelTol * aCoordScale;

  if (theExpected.CheckFixed)
  {
    GProp_GProps aFixedVolume;
    BRepGProp::VolumeProperties(theShape, aFixedVolume);
    EXPECT_NEAR(aFixedVolume.Mass(), theExpected.Volume, aVolumeTol);
    EXPECT_NEAR(aFixedVolume.CentreOfMass().X(), theExpected.Centroid.X(), aCoordTol);
    EXPECT_NEAR(aFixedVolume.CentreOfMass().Y(), theExpected.Centroid.Y(), aCoordTol);
    EXPECT_NEAR(aFixedVolume.CentreOfMass().Z(), theExpected.Centroid.Z(), aCoordTol);
  }

  GProp_GProps anAdaptiveVolume;
  const double aVolumeEstimate =
    BRepGProp::VolumeProperties(theShape, anAdaptiveVolume, THE_ADAPTIVE_EPS);
  EXPECT_LE(std::abs(anAdaptiveVolume.Mass() - theExpected.Volume),
            aVolumeEstimate * aVolumeScale + aVolumeTol);
  EXPECT_NEAR(anAdaptiveVolume.Mass(),
              theExpected.Volume,
              THE_ADAPTIVE_EPS * aVolumeScale + aVolumeTol);

  if (theExpected.CheckFixed)
  {
    GProp_GProps aFixedArea;
    BRepGProp::SurfaceProperties(theShape, aFixedArea);
    EXPECT_NEAR(aFixedArea.Mass(), theExpected.Area, anAreaTol);
  }

  GProp_GProps anAdaptiveArea;
  const double anAreaEstimate =
    BRepGProp::SurfaceProperties(theShape, anAdaptiveArea, THE_ADAPTIVE_EPS);
  EXPECT_LE(std::abs(anAdaptiveArea.Mass() - theExpected.Area),
            anAreaEstimate * theExpected.Area + anAreaTol);
  EXPECT_NEAR(anAdaptiveArea.Mass(),
              theExpected.Area,
              THE_ADAPTIVE_EPS * theExpected.Area + anAreaTol);
}

// Checks a translated extrusion against integrals of the unshifted curve.
void checkProfileExtrusion(const occ::handle<Geom_BSplineCurve>& theCurve,
                           const double                          theFirst,
                           const double                          theLast,
                           const bool                            theWithChord,
                           const gp_Vec&                         theShift,
                           const bool                            theReversed,
                           const double                          theRelTol)
{
  const SectionIntegrals aSection = integrateSection(theCurve, theFirst, theLast, theWithChord);
  ASSERT_GT(aSection.Area, 0.0);

  theCurve->Translate(theShift);
  TopoDS_Shape aShape = makeExtrusion(theCurve, theFirst, theLast, theWithChord);
  ASSERT_FALSE(aShape.IsNull());
  ASSERT_TRUE(BRepCheck_Analyzer(aShape).IsValid());

  ExtrusionExpected anExpected = makeExpected(aSection, theShift, theRelTol);
  if (theReversed)
  {
    aShape.Reverse();
    anExpected.Volume = -anExpected.Volume;
  }
  expectExtrusionProperties(aShape, anExpected);
}

constexpr int THE_DEGREES[] = {1, 2, 3};
} // namespace

TEST(BRepGPropTest, LinearProperties_EdgeLength)
{
  gp_Pnt aP1(0.0, 0.0, 0.0);
  gp_Pnt aP2(3.0, 4.0, 0.0);

  BRepBuilderAPI_MakeEdge aMakeEdge(aP1, aP2);
  ASSERT_TRUE(aMakeEdge.IsDone());

  GProp_GProps aProps;
  BRepGProp::LinearProperties(aMakeEdge.Edge(), aProps);
  EXPECT_NEAR(aProps.Mass(), 5.0, Precision::Confusion()) << "Edge length should be 5";
}

TEST(BRepGPropTest, SurfaceProperties_BoxFaceArea)
{
  BRepPrimAPI_MakeBox aBox(10.0, 20.0, 30.0);
  TopoDS_Shape        aShape = aBox.Shape();
  ASSERT_TRUE(aBox.IsDone());

  // Total surface area = 2*(10*20 + 10*30 + 20*30) = 2*(200+300+600) = 2200
  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aShape, aProps);
  EXPECT_NEAR(aProps.Mass(), 2200.0, Precision::Confusion());
}

TEST(BRepGPropTest, VolumeProperties_UnitBox)
{
  BRepPrimAPI_MakeBox aBox(1.0, 1.0, 1.0);
  TopoDS_Shape        aShape = aBox.Shape();
  ASSERT_TRUE(aBox.IsDone());

  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aShape, aProps);
  EXPECT_NEAR(aProps.Mass(), 1.0, Precision::Confusion()) << "Unit box volume should be 1";
}

TEST(BRepGPropTest, VolumeProperties_Sphere)
{
  const double           aRadius = 5.0;
  BRepPrimAPI_MakeSphere aSphere(aRadius);
  TopoDS_Shape           aShape = aSphere.Shape();
  ASSERT_TRUE(aSphere.IsDone());

  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aShape, aProps);
  double anExpectedVolume = (4.0 / 3.0) * M_PI * aRadius * aRadius * aRadius;
  EXPECT_NEAR(aProps.Mass(), anExpectedVolume, 0.01) << "Sphere volume mismatch";
}

TEST(BRepGPropTest, VolumeProperties_BoxCenterOfMass)
{
  // Box from (0,0,0) to (10,10,10)
  BRepPrimAPI_MakeBox aBox(10.0, 10.0, 10.0);
  TopoDS_Shape        aShape = aBox.Shape();
  ASSERT_TRUE(aBox.IsDone());

  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aShape, aProps);
  gp_Pnt aCOM = aProps.CentreOfMass();

  // Center of mass should be at (5, 5, 5)
  EXPECT_NEAR(aCOM.X(), 5.0, Precision::Confusion());
  EXPECT_NEAR(aCOM.Y(), 5.0, Precision::Confusion());
  EXPECT_NEAR(aCOM.Z(), 5.0, Precision::Confusion());
}

TEST(BRepGPropTest, AdaptiveSurfaceProperties_Box)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape();

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aBox, aProps, 1.0e-6);

  EXPECT_NEAR(aProps.Mass(), 2200.0, 1.0e-9);
}

TEST(BRepGPropTest, AdaptiveVolumeProperties_Box)
{
  const TopoDS_Shape aBox = BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape();

  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aBox, aProps, 1.0e-6);

  EXPECT_NEAR(aProps.Mass(), 6000.0, 1.0e-9);
}

TEST(BRepGPropTest, AdaptiveNaturalBSplineSurface_ResizesIntervalArrays)
{
  const int                  aNbUIntervals = MathUtils::THE_GAUSS_TABLE_MAX_ORDER + 1;
  const int                  aNbUPoles     = aNbUIntervals + 1;
  NCollection_Array2<gp_Pnt> aPoles(1, aNbUPoles, 1, 2);
  for (int aUIndex = 1; aUIndex <= aNbUPoles; ++aUIndex)
  {
    aPoles(aUIndex, 1) = gp_Pnt(static_cast<double>(aUIndex - 1), 0.0, 0.0);
    aPoles(aUIndex, 2) = gp_Pnt(static_cast<double>(aUIndex - 1), 2.0, 0.0);
  }

  NCollection_Array1<double> aUKnots(1, aNbUPoles);
  NCollection_Array1<int>    aUMultiplicities(1, aNbUPoles);
  for (int anIndex = 1; anIndex <= aNbUPoles; ++anIndex)
  {
    aUKnots(anIndex)          = static_cast<double>(anIndex - 1);
    aUMultiplicities(anIndex) = anIndex == 1 || anIndex == aNbUPoles ? 2 : 1;
  }

  NCollection_Array1<double> aVKnots(1, 2);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  NCollection_Array1<int> aVMultiplicities(1, 2);
  aVMultiplicities.Init(2);

  occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMultiplicities, aVMultiplicities, 1, 1);
  TopoDS_Face aFace;
  BRep_Builder().MakeFace(aFace, aSurface, Precision::Confusion());
  ASSERT_EQ(aFace.NbChildren(), 0);

  BRepGProp_Face aFixedFace(aFace);
  EXPECT_EQ(aFixedFace.SUIntSubs(), aNbUIntervals);
  BRepGProp_Sinert aFixed(aFixedFace, gp_Pnt(0.0, 0.0, 0.0));
  BRepGProp_Face   anAdaptiveFace(aFace);
  BRepGProp_Sinert anAdaptive(anAdaptiveFace, gp_Pnt(0.0, 0.0, 0.0), 1.0e-8);

  EXPECT_NEAR(anAdaptive.Mass(), 2.0 * aNbUIntervals, 1.0e-10);
  EXPECT_NEAR(anAdaptive.CentreOfMass().X(), 0.5 * aNbUIntervals, 1.0e-10);
  EXPECT_NEAR(anAdaptive.CentreOfMass().Y(), 1.0, 1.0e-12);
  EXPECT_NEAR(anAdaptive.CentreOfMass().Z(), 0.0, 1.0e-12);
  expectGPropsNear(anAdaptive, aFixed, 1.0e-9);
}

TEST(BRepGPropTest, AdaptiveTrimmedQuarterDisk_ReusesBoundaryBuffers)
{
  const double aRadius = 4.0;
  const gp_Pnt anOrigin(0.0, 0.0, 0.0);
  const gp_Pnt anArcStart(aRadius, 0.0, 0.0);
  const gp_Pnt anArcEnd(0.0, aRadius, 0.0);

  const occ::handle<Geom_TrimmedCurve> anArc =
    GC_MakeArcOfCircle(gp_Circ(gp_Ax2(anOrigin, gp_Dir(0.0, 0.0, 1.0)), aRadius), 0.0, M_PI_2, true)
      .Value();
  BRepBuilderAPI_MakeWire aWireBuilder;
  aWireBuilder.Add(BRepBuilderAPI_MakeEdge(anArc).Edge());
  aWireBuilder.Add(BRepBuilderAPI_MakeEdge(anArcEnd, anOrigin).Edge());
  aWireBuilder.Add(BRepBuilderAPI_MakeEdge(anOrigin, anArcStart).Edge());
  ASSERT_TRUE(aWireBuilder.IsDone());

  BRepBuilderAPI_MakeFace aFaceBuilder(gp_Pln(anOrigin, gp_Dir(0.0, 0.0, 1.0)),
                                       aWireBuilder.Wire());
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();

  BRepGProp_Face   anOrderFace(aFace);
  BRepGProp_Domain anOrderDomain(aFace);
  int              aFirstOrder        = 0;
  bool             hasDifferentOrders = false;
  size_t           aNbBoundaries      = 0;
  for (; anOrderDomain.More(); anOrderDomain.Next(), ++aNbBoundaries)
  {
    ASSERT_TRUE(anOrderFace.Load(anOrderDomain.Value()));
    const int anOrder = anOrderFace.IntegrationOrder();
    if (aNbBoundaries == 0)
    {
      aFirstOrder = anOrder;
    }
    else
    {
      hasDifferentOrders = hasDifferentOrders || anOrder != aFirstOrder;
    }
  }
  EXPECT_EQ(aNbBoundaries, 3u);
  EXPECT_TRUE(hasDifferentOrders);

  BRepGProp_Face   aFixedFace(aFace);
  BRepGProp_Domain aFixedDomain(aFace);
  BRepGProp_Sinert aFixed(aFixedFace, aFixedDomain, anOrigin);

  BRepGProp_Face   anAdaptiveFace(aFace);
  BRepGProp_Domain anAdaptiveDomain(aFace);
  BRepGProp_Sinert anAdaptive(anAdaptiveFace, anAdaptiveDomain, anOrigin, 1.0e-8);

  EXPECT_GE(anAdaptive.GetEpsilon(), 0.0);
  EXPECT_LE(anAdaptive.GetEpsilon(), 1.0e-8);
  EXPECT_NEAR(anAdaptive.Mass(), M_PI * aRadius * aRadius / 4.0, 1.0e-10);
  EXPECT_NEAR(anAdaptive.CentreOfMass().X(), 4.0 * aRadius / (3.0 * M_PI), 1.0e-7);
  EXPECT_NEAR(anAdaptive.CentreOfMass().Y(), 4.0 * aRadius / (3.0 * M_PI), 1.0e-7);
  EXPECT_NEAR(anAdaptive.CentreOfMass().Z(), 0.0, 1.0e-12);
  expectGPropsNear(anAdaptive, aFixed, 5.0e-5);

  BRepGProp_Face   aFallbackFace(aFace);
  BRepGProp_Domain aFallbackDomain(aFace);
  BRepGProp_Sinert aFallback(aFallbackFace, aFallbackDomain, anOrigin, 1.0e-2);
  EXPECT_DOUBLE_EQ(aFallback.GetEpsilon(), 1.0e-2);
  expectGPropsNear(aFallback, aFixed, 5.0e-5);
}

TEST(BRepGPropTest, AdaptiveQuarterDisk_BoundaryBeyondLastKnot)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(1.0, 0.0, 0.0);
  aPoles(2) = gp_Pnt(1.0, 1.0, 0.0);
  aPoles(3) = gp_Pnt(0.0, 1.0, 0.0);

  // Projective scaling preserves the quarter circle.
  const double               aParameterScale = 1.0e-3;
  NCollection_Array1<double> aWeights(1, 3);
  aWeights(1) = aParameterScale * aParameterScale;
  aWeights(2) = aParameterScale * std::sqrt(0.5);
  aWeights(3) = 1.0;
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMultiplicities(1, 2);
  aMultiplicities.Init(3);
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMultiplicities, 2);
  BRepBuilderAPI_MakeEdge anArcBuilder(aCurve);
  ASSERT_TRUE(anArcBuilder.IsDone());
  const TopoDS_Edge       anArc = anArcBuilder.Edge();
  BRepBuilderAPI_MakeWire aWireBuilder;
  aWireBuilder.Add(anArc);
  aWireBuilder.Add(BRepBuilderAPI_MakeEdge(aPoles(3), gp_Pnt(0.0, 0.0, 0.0)).Edge());
  aWireBuilder.Add(BRepBuilderAPI_MakeEdge(gp_Pnt(0.0, 0.0, 0.0), aPoles(1)).Edge());
  ASSERT_TRUE(aWireBuilder.IsDone());
  BRepBuilderAPI_MakeFace aFaceBuilder(gp_Pln(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)),
                                       aWireBuilder.Wire());
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();

  const std::array<double, 2> aLastParameters = {1.0, std::nextafter(1.0, 2.0)};
  for (const double aLast : aLastParameters)
  {
    BRep_Builder().Range(anArc, 0.0, aLast);
    ASSERT_TRUE(BRepCheck_Analyzer(aFace).IsValid());
    BRepGProp_Face   aSurface(aFace);
    BRepGProp_Domain aDomain(aFace);
    BRepGProp_Sinert anInertia(aSurface, aDomain, gp_Pnt(0.0, 0.0, 0.0), 1.0e-8);

    EXPECT_LE(anInertia.GetEpsilon(), 1.0e-8);
    EXPECT_NEAR(anInertia.Mass(), M_PI / 4.0, 1.0e-10);
    EXPECT_NEAR(anInertia.CentreOfMass().X(), 4.0 / (3.0 * M_PI), 1.0e-7);
    EXPECT_NEAR(anInertia.CentreOfMass().Y(), 4.0 / (3.0 * M_PI), 1.0e-7);
    EXPECT_NEAR(anInertia.CentreOfMass().Z(), 0.0, 1.0e-12);
    const gp_Mat aMatrix = anInertia.MatrixOfInertia();
    const double aMoment = M_PI / 16.0 - 4.0 / (9.0 * M_PI);
    EXPECT_NEAR(aMatrix(1, 1), aMoment, 1.0e-10);
    EXPECT_NEAR(aMatrix(2, 2), aMoment, 1.0e-10);
    EXPECT_NEAR(aMatrix(3, 3), 2.0 * aMoment, 1.0e-10);
    EXPECT_NEAR(aMatrix(1, 2), 4.0 / (9.0 * M_PI) - 1.0 / 8.0, 1.0e-10);
  }
}

TEST(BRepGPropTest, AdaptiveVolumeProperties_Cylinder)
{
  const double       aRadius   = 3.0;
  const double       aHeight   = 7.0;
  const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(aRadius, aHeight).Shape();

  GProp_GProps aFixed;
  BRepGProp::VolumeProperties(aCylinder, aFixed);
  GProp_GProps     anAdaptive;
  constexpr double anEps   = 1.0e-8;
  const double     anError = BRepGProp::VolumeProperties(aCylinder, anAdaptive, anEps);

  EXPECT_GE(anError, 0.0);
  EXPECT_LE(anError, anEps);
  EXPECT_NEAR(anAdaptive.Mass(), M_PI * aRadius * aRadius * aHeight, 1.0e-10);
  // A first moment has the relative error anEps of the volume, times its distance to the origin.
  EXPECT_NEAR(anAdaptive.CentreOfMass().X(), 0.0, anEps * aRadius);
  EXPECT_NEAR(anAdaptive.CentreOfMass().Y(), 0.0, anEps * aRadius);
  EXPECT_NEAR(anAdaptive.CentreOfMass().Z(), aHeight * 0.5, anEps * aHeight);
  const double aMass = M_PI * aRadius * aRadius * aHeight;
  EXPECT_NEAR(anAdaptive.MatrixOfInertia().Value(1, 1),
              aMass * (3.0 * aRadius * aRadius + aHeight * aHeight) / 12.0,
              2.0e-4);
  EXPECT_NEAR(anAdaptive.MatrixOfInertia().Value(2, 2),
              aMass * (3.0 * aRadius * aRadius + aHeight * aHeight) / 12.0,
              2.0e-4);
  EXPECT_NEAR(anAdaptive.MatrixOfInertia().Value(3, 3), aMass * aRadius * aRadius / 2.0, 2.0e-4);
  expectGPropsNear(anAdaptive, aFixed, 2.0e-4);
}

TEST(BRepGPropTest, AdaptivePlaneLimitedInertia)
{
  const gp_Dir            aNormal(0.0, 0.0, 1.0);
  BRepBuilderAPI_MakeFace aFaceBuilder(gp_Pln(gp_Pnt(0.0, 0.0, 2.0), aNormal), 0.0, 3.0, 0.0, 4.0);
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();
  const gp_Pln      aReferencePlane(gp_Pnt(0.0, 0.0, 0.0), aNormal);
  const gp_Pnt      aLocation(0.0, 0.0, 0.0);

  BRepGProp_Face   aFixedFace(aFace);
  BRepGProp_Domain aFixedDomain(aFace);
  BRepGProp_Vinert aFixed(aFixedFace, aFixedDomain, aReferencePlane, aLocation);

  BRepGProp_Face   anAdaptiveFace(aFace);
  BRepGProp_Domain anAdaptiveDomain(aFace);
  BRepGProp_Vinert anAdaptive(anAdaptiveFace, anAdaptiveDomain, aReferencePlane, aLocation, 1.0e-8);

  // MatrixOfInertia is about the centre of mass: m (b^2 + c^2) / 12 on the diagonal for the block,
  // zero elsewhere.
  const gp_Mat anAdaptiveInertia = anAdaptive.MatrixOfInertia();
  EXPECT_NEAR(anAdaptiveInertia.Value(1, 1), 40.0, 1.0e-10);
  EXPECT_NEAR(anAdaptiveInertia.Value(2, 2), 26.0, 1.0e-10);
  EXPECT_NEAR(anAdaptiveInertia.Value(3, 3), 50.0, 1.0e-10);
  EXPECT_NEAR(anAdaptiveInertia.Value(1, 2), 0.0, 1.0e-10);
  EXPECT_NEAR(anAdaptiveInertia.Value(1, 3), 0.0, 1.0e-10);
  EXPECT_NEAR(anAdaptiveInertia.Value(2, 3), 0.0, 1.0e-10);
  expectGPropsNear(anAdaptive, aFixed, 1.0e-10);
}

TEST(BRepGPropTest, VinertByPlane_BoxVolume_KeepsMassAndCentre)
{
  const gp_Dir            aNormal(0.0, 0.0, 1.0);
  BRepBuilderAPI_MakeFace aFaceBuilder(gp_Pln(gp_Pnt(0.0, 0.0, 2.0), aNormal), 0.0, 3.0, 0.0, 4.0);
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();
  const gp_Pln      aReferencePlane(gp_Pnt(0.0, 0.0, 0.0), aNormal);
  const gp_Pnt      aLocation(0.0, 0.0, 0.0);

  // The volume between the face and the reference plane is a 3 x 4 x 2 block.
  GProp_GProps aBlock;
  BRepGProp::VolumeProperties(BRepPrimAPI_MakeBox(3.0, 4.0, 2.0).Shape(), aBlock);

  BRepGProp_Face   aFixedFace(aFace);
  BRepGProp_Domain aFixedDomain(aFace);
  BRepGProp_Vinert aFixed(aFixedFace, aFixedDomain, aReferencePlane, aLocation);
  EXPECT_NEAR(aFixed.Mass(), 24.0, 1.0e-10);
  EXPECT_NEAR(aFixed.CentreOfMass().X(), 1.5, 1.0e-10);
  EXPECT_NEAR(aFixed.CentreOfMass().Y(), 2.0, 1.0e-10);
  EXPECT_NEAR(aFixed.CentreOfMass().Z(), 1.0, 1.0e-10);
  expectGPropsNear(aFixed, aBlock, 1.0e-9);

  BRepGProp_Face   anAdaptiveFace(aFace);
  BRepGProp_Domain anAdaptiveDomain(aFace);
  BRepGProp_Vinert anAdaptive(anAdaptiveFace, anAdaptiveDomain, aReferencePlane, aLocation, 1.0e-8);
  EXPECT_NEAR(anAdaptive.Mass(), 24.0, 1.0e-10);
  EXPECT_NEAR(anAdaptive.CentreOfMass().X(), 1.5, 1.0e-10);
  EXPECT_NEAR(anAdaptive.CentreOfMass().Y(), 2.0, 1.0e-10);
  EXPECT_NEAR(anAdaptive.CentreOfMass().Z(), 1.0, 1.0e-10);
  expectGPropsNear(anAdaptive, aBlock, 1.0e-9);
}

TEST(BRepGPropTest, NaturalInfinitePlane_UsesInfiniteArithmetic)
{
  const occ::handle<Geom_Plane> aPlane =
    new Geom_Plane(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0));
  TopoDS_Face aFace;
  BRep_Builder().MakeFace(aFace, aPlane, Precision::Confusion());

  BRepGProp_Face   aFaceTool(aFace);
  BRepGProp_Sinert aProperties(aFaceTool, gp_Pnt(0.0, 0.0, 0.0));
  EXPECT_TRUE(Precision::IsPositiveInfinite(aProperties.Mass()));
}

// A 3 x 4 face at z = 2 and the plane z = 1 delimit a 3 x 4 x 1 block. The by-plane overloads
// must measure about the plane as passed, not its mirror through the origin. The location is the
// centre of the block, so the diagonal is m (b^2 + c^2) / 12 whichever point the matrix refers to.
TEST(BRepGPropTest, VolumePropertiesByPlane_OffsetPlane_Inertia)
{
  const gp_Dir            aNormal(0.0, 0.0, 1.0);
  BRepBuilderAPI_MakeFace aFaceBuilder(gp_Pln(gp_Pnt(0.0, 0.0, 2.0), aNormal), 0.0, 3.0, 0.0, 4.0);
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();
  const gp_Pln      aPlane(gp_Pnt(0.0, 0.0, 1.0), aNormal);
  const gp_Pnt      aCentre(1.5, 2.0, 1.5);

  BRepGProp_Face   aFaceTool(aFace);
  BRepGProp_Domain aDomain(aFace);
  BRepGProp_Vinert aVinert(aFaceTool, aDomain, aPlane, aCentre);
  EXPECT_NEAR(aVinert.MatrixOfInertia().Value(1, 1), 17.0, 1.0e-10);
  EXPECT_NEAR(aVinert.MatrixOfInertia().Value(2, 2), 10.0, 1.0e-10);
  EXPECT_NEAR(aVinert.MatrixOfInertia().Value(3, 3), 25.0, 1.0e-10);
}

TEST(BRepGPropTest, VolumePropertiesByPlane_OffsetPlane_MassAndCentre)
{
  const gp_Dir            aNormal(0.0, 0.0, 1.0);
  BRepBuilderAPI_MakeFace aFaceBuilder(gp_Pln(gp_Pnt(0.0, 0.0, 2.0), aNormal), 0.0, 3.0, 0.0, 4.0);
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();
  const gp_Pln      aPlane(gp_Pnt(0.0, 0.0, 1.0), aNormal);

  for (const gp_Pnt& aLocation : {gp_Pnt(0.0, 0.0, 0.0), gp_Pnt(0.0, 0.0, 4.0)})
  {
    BRepGProp_Face     aFaceTool(aFace);
    BRepGProp_Domain   aDomain(aFace);
    BRepGProp_VinertGK aGK(aFaceTool, aDomain, aPlane, aLocation, 1.0e-8, true);
    EXPECT_NEAR(aGK.Mass(), 12.0, 1.0e-8);
    EXPECT_NEAR(aGK.CentreOfMass().X(), 1.5, 1.0e-8);
    EXPECT_NEAR(aGK.CentreOfMass().Y(), 2.0, 1.0e-8);
    EXPECT_NEAR(aGK.CentreOfMass().Z(), 1.5, 1.0e-8);
  }
}

TEST(BRepGPropTest, LinearProperties_SkipShared)
{
  BRepPrimAPI_MakeBox aBox(10.0, 10.0, 10.0);
  TopoDS_Shape        aShape = aBox.Shape();
  ASSERT_TRUE(aBox.IsDone());

  // With SkipShared = false, shared edges are counted multiple times
  GProp_GProps aPropsNotSkipped;
  BRepGProp::LinearProperties(aShape, aPropsNotSkipped, false);

  // With SkipShared = true, each edge is counted once
  GProp_GProps aPropsSkipped;
  BRepGProp::LinearProperties(aShape, aPropsSkipped, true);

  // Box has 12 edges, each of length 10 = total 120
  EXPECT_NEAR(aPropsSkipped.Mass(), 120.0, Precision::Confusion())
    << "Total edge length of 10x10x10 box with SkipShared=true should be 120";

  // Without SkipShared, each edge is counted for each face it belongs to (2 faces per edge)
  // So total = 240
  EXPECT_NEAR(aPropsNotSkipped.Mass(), 240.0, Precision::Confusion())
    << "Total edge length with SkipShared=false should be double";
}

// Test OCC49: GProp_PrincipalProps::HasSymmetryAxis - cylinder has symmetry, cut does not.
// Migrated from QABugs_16.cxx OCC49
TEST(BRepGPropTest, OCC49_CylinderHasSymmetryAxis)
{
  const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(10., 20.).Shape();

  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aCylinder, aProps);
  const GProp_PrincipalProps aPrincipal = aProps.PrincipalProperties();
  EXPECT_TRUE(aPrincipal.HasSymmetryAxis());
}

TEST(BRepGPropTest, OCC49_CutShapeHasNoSymmetryAxis)
{
  const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(10., 20.).Shape();
  const TopoDS_Shape aBox      = BRepPrimAPI_MakeBox(10., 10., 10.).Shape();

  BRepAlgoAPI_Cut aCut(aCylinder, aBox);
  ASSERT_TRUE(aCut.IsDone());

  GProp_GProps aProps;
  BRepGProp::VolumeProperties(aCut.Shape(), aProps);
  const GProp_PrincipalProps aPrincipal = aProps.PrincipalProperties();
  EXPECT_FALSE(aPrincipal.HasSymmetryAxis());
}

// OCC8797: Verify that GCPnts_AbscissaPoint::Length and BRepGProp::LinearProperties
// produce consistent arc-length values for a degree-3 BSpline curve with 7 poles.
// Both methods must agree within a tight relative tolerance.

TEST(BRepGPropTest, OCC8797_BSplineLengthConsistencyAbscissaVsLinearProperties)
{
  NCollection_Array1<gp_Pnt> aPoles(0, 6);
  aPoles(0) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(1) = gp_Pnt(1.0, 1.0, 0.0);
  aPoles(2) = gp_Pnt(2.0, 1.0, 0.0);
  aPoles(3) = gp_Pnt(3.0, 0.0, 0.0);
  aPoles(4) = gp_Pnt(4.0, 1.0, 0.0);
  aPoles(5) = gp_Pnt(5.0, 1.0, 0.0);
  aPoles(6) = gp_Pnt(6.0, 0.0, 0.0);

  NCollection_Array1<double> aKnots(0, 2);
  aKnots(0) = 0.0;
  aKnots(1) = 0.5;
  aKnots(2) = 1.0;

  NCollection_Array1<int> aMults(0, 2);
  aMults(0) = 4;
  aMults(1) = 3;
  aMults(2) = 4;

  occ::handle<Geom_BSplineCurve> aSpline = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
  ASSERT_FALSE(aSpline.IsNull());
  EXPECT_EQ(aSpline->NbPoles(), 7);
  EXPECT_EQ(aSpline->NbKnots(), 3);

  // Method 1: GCPnts_AbscissaPoint::Length
  GeomAdaptor_Curve anAdaptor(aSpline);
  const double      aLengthAbscissa = GCPnts_AbscissaPoint::Length(anAdaptor);
  EXPECT_GT(aLengthAbscissa, 0.0);

  // Method 2: BRepGProp::LinearProperties on the equivalent edge
  const TopoDS_Edge aEdge = BRepBuilderAPI_MakeEdge(aSpline);
  GProp_GProps      aEdgeProps;
  BRepGProp::LinearProperties(aEdge, aEdgeProps);
  const double aLengthGProp = aEdgeProps.Mass();
  EXPECT_GT(aLengthGProp, 0.0);

  // Both methods must agree within 0.1 %
  EXPECT_NEAR(aLengthAbscissa, aLengthGProp, aLengthGProp * 1e-3);
}

// Regression: a degenerate edge whose ONLY representation is a Bezier/BSpline-type
// curve-on-surface pcurve (no 3D curve) used to SIGSEGV inside
// BRepGProp_EdgeTool::IntegrationOrder, which read the pole count via BAC.Curve().Curve()
// (null when there is no 3D curve) instead of the adaptor's own NbPoles(). This is the
// shape BRepBuilderAPI_Sewing produces reconciling near-coincident vertices between two
// faces that do not share an edge outright.
TEST(BRepGPropTest, LinearProperties_DegenerateEdgeWithBSplinePCurveNoCrash)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0));

  NCollection_Array1<gp_Pnt2d> aPoles(1, 4);
  aPoles.SetValue(1, gp_Pnt2d(0.0, 0.0));
  aPoles.SetValue(2, gp_Pnt2d(0.1, 0.05));
  aPoles.SetValue(3, gp_Pnt2d(0.2, -0.05));
  aPoles.SetValue(4, gp_Pnt2d(0.3, 0.0));

  NCollection_Array1<double> aKnots(1, 2);
  aKnots.SetValue(1, 0.0);
  aKnots.SetValue(2, 1.0);

  NCollection_Array1<int> aMults(1, 2);
  aMults.SetValue(1, 4);
  aMults.SetValue(2, 4);

  occ::handle<Geom2d_BSplineCurve> aPCurve = new Geom2d_BSplineCurve(aPoles, aKnots, aMults, 3);

  BRep_Builder aBuilder;
  TopoDS_Edge  anEdge;
  aBuilder.MakeEdge(anEdge);
  aBuilder.UpdateEdge(anEdge, aPCurve, aPlane, TopLoc_Location(), Precision::Confusion());
  aBuilder.Range(anEdge,
                 aPlane,
                 TopLoc_Location(),
                 aPCurve->FirstParameter(),
                 aPCurve->LastParameter());
  aBuilder.Degenerated(anEdge, true);

  GProp_GProps aProps;
  BRepGProp::LinearProperties(anEdge, aProps);

  // Reaching this point at all is the regression check: IntegrationOrder used to SIGSEGV
  // before returning.
  EXPECT_TRUE(std::isfinite(aProps.Mass()));
  EXPECT_GE(aProps.Mass(), 0.0);
}

TEST(BRepGPropTest, ExtrusionBSpline_UniformPeriodic_MatchesSectionIntegral)
{
  for (const int aDegree : THE_DEGREES)
  {
    for (const int aNbPoles : {5, 11, 16})
    {
      SCOPED_TRACE(testing::Message() << "degree " << aDegree << " poles " << aNbPoles);
      const occ::handle<Geom_BSplineCurve> aCurve = makeUniformProfile(aDegree, aNbPoles);
      checkProfileExtrusion(aCurve,
                            aCurve->FirstParameter(),
                            aCurve->LastParameter(),
                            false,
                            gp_Vec(),
                            false,
                            THE_ROUNDOFF_TOL);
    }
  }
}

TEST(BRepGPropTest, ExtrusionBSpline_Degree1_MatchesPolygonShoelace)
{
  const occ::handle<Geom_BSplineCurve> aCurve     = makeUniformProfile(1, 8);
  const NCollection_Array1<gp_Pnt>&    aPoles     = aCurve->Poles();
  double                               aShoelace  = 0.0;
  double                               aPerimeter = 0.0;
  for (int anIdx = aPoles.Lower(); anIdx <= aPoles.Upper(); ++anIdx)
  {
    const gp_Pnt& aCurrent = aPoles.Value(anIdx);
    const gp_Pnt& aNext    = aPoles.Value(anIdx == aPoles.Upper() ? aPoles.Lower() : anIdx + 1);
    aShoelace += 0.5 * (aCurrent.X() * aNext.Y() - aNext.X() * aCurrent.Y());
    aPerimeter += aCurrent.Distance(aNext);
  }
  ASSERT_GT(aShoelace, 0.0);

  const TopoDS_Shape aShape =
    makeExtrusion(aCurve, aCurve->FirstParameter(), aCurve->LastParameter(), false);
  ASSERT_FALSE(aShape.IsNull());

  // The polygon formulas are exact, so only rounding of the sums remains.
  const double aVolumeTol = THE_ROUNDOFF_TOL * THE_PRISM_HEIGHT * aShoelace;
  GProp_GProps anAdaptiveVolume;
  const double anEstimate = BRepGProp::VolumeProperties(aShape, anAdaptiveVolume, THE_ADAPTIVE_EPS);
  EXPECT_LE(std::abs(anAdaptiveVolume.Mass() - THE_PRISM_HEIGHT * aShoelace),
            anEstimate * THE_PRISM_HEIGHT * aShoelace + aVolumeTol);

  const double anExpectedArea = 2.0 * aShoelace + THE_PRISM_HEIGHT * aPerimeter;
  GProp_GProps anAdaptiveArea;
  const double anAreaEstimate =
    BRepGProp::SurfaceProperties(aShape, anAdaptiveArea, THE_ADAPTIVE_EPS);
  EXPECT_LE(std::abs(anAdaptiveArea.Mass() - anExpectedArea),
            anAreaEstimate * anExpectedArea + THE_ROUNDOFF_TOL * anExpectedArea);

  // The section reference must agree with the polygon formula.
  const SectionIntegrals aSection =
    integrateSection(aCurve, aCurve->FirstParameter(), aCurve->LastParameter(), false);
  EXPECT_NEAR(aSection.Area, aShoelace, THE_ROUNDOFF_TOL * aShoelace);
  EXPECT_NEAR(aSection.Length, aPerimeter, THE_ROUNDOFF_TOL * aPerimeter);
}

TEST(BRepGPropTest, ExtrusionBSpline_NonuniformKnots_MatchesSectionIntegral)
{
  // Eight poles; spans of length 0.5, 1.2, 0.3, 1.6, 0.5, 1.8, 0.3, 1.8.
  const double               aKnotValues[] = {0.0, 0.5, 1.7, 2.0, 3.6, 4.1, 5.9, 6.2, 8.0};
  NCollection_Array1<double> aKnots(1, 9);
  NCollection_Array1<int>    aMults(1, 9);
  aMults.Init(1);
  for (int anIdx = 1; anIdx <= 9; ++anIdx)
  {
    aKnots.SetValue(anIdx, aKnotValues[anIdx - 1]);
  }
  for (const int aDegree : THE_DEGREES)
  {
    SCOPED_TRACE(testing::Message() << "degree " << aDegree);
    const occ::handle<Geom_BSplineCurve> aCurve = makeProfile(aDegree, aKnots, aMults, false);
    checkProfileExtrusion(aCurve,
                          aCurve->FirstParameter(),
                          aCurve->LastParameter(),
                          false,
                          gp_Vec(),
                          false,
                          THE_ROUNDOFF_TOL);
  }
}

TEST(BRepGPropTest, ExtrusionBSpline_RepeatedInteriorKnot_MatchesSectionIntegral)
{
  // Multiplicity 2 at knots 2 and 5; eight poles = 1 + 1 + 2 + 1 + 1 + 2 (last knot excluded).
  // Degree 1 cannot hold a multiplicity above 1, so only degrees 2 and 3 apply.
  const double               aKnotValues[] = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  const int                  aMultValues[] = {1, 1, 2, 1, 1, 2, 1};
  NCollection_Array1<double> aKnots(1, 7);
  NCollection_Array1<int>    aMults(1, 7);
  for (int anIdx = 1; anIdx <= 7; ++anIdx)
  {
    aKnots.SetValue(anIdx, aKnotValues[anIdx - 1]);
    aMults.SetValue(anIdx, aMultValues[anIdx - 1]);
  }
  for (const int aDegree : {2, 3})
  {
    SCOPED_TRACE(testing::Message() << "degree " << aDegree);
    const occ::handle<Geom_BSplineCurve> aCurve = makeProfile(aDegree, aKnots, aMults, false);
    checkProfileExtrusion(aCurve,
                          aCurve->FirstParameter(),
                          aCurve->LastParameter(),
                          false,
                          gp_Vec(),
                          false,
                          THE_ROUNDOFF_TOL);
  }
}

TEST(BRepGPropTest, ExtrusionBSpline_ShiftedPeriodicRange_MatchesSectionIntegral)
{
  // One full period starting inside a span, before the first knot and past one period.
  for (const int aDegree : THE_DEGREES)
  {
    for (const double aStart : {0.37, -2.6, 9.4})
    {
      SCOPED_TRACE(testing::Message() << "degree " << aDegree << " start " << aStart);
      const occ::handle<Geom_BSplineCurve> aCurve = makeUniformProfile(aDegree, 8);
      const double aPeriod = aCurve->LastParameter() - aCurve->FirstParameter();
      checkProfileExtrusion(aCurve,
                            aStart,
                            aStart + aPeriod,
                            false,
                            gp_Vec(),
                            false,
                            THE_ROUNDOFF_TOL);
    }
  }
}

TEST(BRepGPropTest, ExtrusionBSpline_TrimmedArcWithChord_MatchesSectionIntegral)
{
  // Arc over [1.3, 8.9] of 12 spans, closed by the chord between its end points.
  for (const int aDegree : THE_DEGREES)
  {
    SCOPED_TRACE(testing::Message() << "degree " << aDegree);
    const occ::handle<Geom_BSplineCurve> aCurve = makeUniformProfile(aDegree, 12);
    checkProfileExtrusion(aCurve, 1.3, 8.9, true, gp_Vec(), false, THE_ROUNDOFF_TOL);
  }
}

TEST(BRepGPropTest, ExtrusionBSpline_ReversedOrientation_NegatesVolumeKeepsArea)
{
  for (const int aDegree : THE_DEGREES)
  {
    SCOPED_TRACE(testing::Message() << "degree " << aDegree);
    const occ::handle<Geom_BSplineCurve> aCurve = makeUniformProfile(aDegree, 11);
    checkProfileExtrusion(aCurve,
                          aCurve->FirstParameter(),
                          aCurve->LastParameter(),
                          false,
                          gp_Vec(),
                          true,
                          THE_ROUNDOFF_TOL);
  }
}

TEST(BRepGPropTest, ExtrusionBSpline_TranslatedGeometry_MatchesSectionIntegral)
{
  for (const int aDegree : THE_DEGREES)
  {
    SCOPED_TRACE(testing::Message() << "degree " << aDegree);
    const occ::handle<Geom_BSplineCurve> aCurve = makeUniformProfile(aDegree, 11);
    checkProfileExtrusion(aCurve,
                          aCurve->FirstParameter(),
                          aCurve->LastParameter(),
                          false,
                          gp_Vec(100.0, -60.0, 40.0),
                          false,
                          THE_ROUNDOFF_TOL);
  }
}

TEST(BRepGPropTest, ExtrusionBSpline_RationalProfile_MatchesSectionIntegral)
{
  // Rational integrands are not polynomial, so the smooth tolerance applies.
  for (const int aDegree : THE_DEGREES)
  {
    SCOPED_TRACE(testing::Message() << "degree " << aDegree);
    const occ::handle<Geom_BSplineCurve> aCurve = makeUniformProfile(aDegree, 11, true);
    ASSERT_TRUE(aCurve->IsRational());
    checkProfileExtrusion(aCurve,
                          aCurve->FirstParameter(),
                          aCurve->LastParameter(),
                          false,
                          gp_Vec(),
                          false,
                          THE_ADAPTIVE_EPS);
  }
}

TEST(BRepGPropTest, ExtrusionBSpline_RationalCircle_MatchesAnalytic)
{
  // Exact circle of radius R as a closed rational quadratic: four spans, corner weights sqrt(2)/2.
  const double aRadius = 3.0;
  const double aCorner = std::sqrt(0.5);
  const gp_Vec aShift(2.0, -1.0, 5.0);
  const double aCoords[9][2] =
    {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}, {1, 0}};
  NCollection_Array1<gp_Pnt> aPoles(1, 9);
  NCollection_Array1<double> aWeights(1, 9);
  for (int anIdx = 1; anIdx <= 9; ++anIdx)
  {
    aPoles.SetValue(anIdx,
                    gp_Pnt(aRadius * aCoords[anIdx - 1][0] + aShift.X(),
                           aRadius * aCoords[anIdx - 1][1] + aShift.Y(),
                           aShift.Z()));
    aWeights.SetValue(anIdx, anIdx % 2 == 0 ? aCorner : 1.0);
  }
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMults(1, 5);
  const int                  aMultValues[] = {3, 2, 2, 2, 3};
  for (int anIdx = 1; anIdx <= 5; ++anIdx)
  {
    aKnots.SetValue(anIdx, anIdx - 1);
    aMults.SetValue(anIdx, aMultValues[anIdx - 1]);
  }
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 2, false);
  const TopoDS_Shape aShape =
    makeExtrusion(aCurve, aCurve->FirstParameter(), aCurve->LastParameter(), false);
  ASSERT_FALSE(aShape.IsNull());

  ExtrusionExpected anExpected;
  const double      anAreaOfDisk = M_PI * aRadius * aRadius;
  anExpected.Volume              = THE_PRISM_HEIGHT * anAreaOfDisk;
  anExpected.Area                = 2.0 * anAreaOfDisk + THE_PRISM_HEIGHT * 2.0 * M_PI * aRadius;
  anExpected.Centroid    = gp_Pnt(aShift.X(), aShift.Y(), aShift.Z() + 0.5 * THE_PRISM_HEIGHT);
  anExpected.ShiftLength = aShift.Magnitude();
  anExpected.RelTol      = THE_ADAPTIVE_EPS;
  expectExtrusionProperties(aShape, anExpected);
}

TEST(BRepGPropTest, ExtrusionCircle_NonSplineControl_MatchesAnalytic)
{
  const double                   aRadius = 4.0;
  const gp_Pnt                   aCenter(3.0, -2.0, 1.0);
  const occ::handle<Geom_Circle> aCircle =
    new Geom_Circle(gp_Ax2(aCenter, gp_Dir(0.0, 0.0, 1.0)), aRadius);
  BRepBuilderAPI_MakeEdge anEdge(aCircle);
  ASSERT_TRUE(anEdge.IsDone());
  BRepBuilderAPI_MakeWire aWire(anEdge.Edge());
  ASSERT_TRUE(aWire.IsDone());
  BRepBuilderAPI_MakeFace aFace(aWire.Wire(), true);
  ASSERT_TRUE(aFace.IsDone());
  BRepPrimAPI_MakePrism aPrism(aFace.Face(), gp_Vec(0.0, 0.0, THE_PRISM_HEIGHT));
  ASSERT_TRUE(aPrism.IsDone());

  ExtrusionExpected anExpected;
  const double      aDiskArea = M_PI * aRadius * aRadius;
  anExpected.Volume           = THE_PRISM_HEIGHT * aDiskArea;
  anExpected.Area             = 2.0 * aDiskArea + THE_PRISM_HEIGHT * 2.0 * M_PI * aRadius;
  anExpected.Centroid    = gp_Pnt(aCenter.X(), aCenter.Y(), aCenter.Z() + 0.5 * THE_PRISM_HEIGHT);
  anExpected.ShiftLength = gp_Vec(aCenter.XYZ()).Magnitude();
  anExpected.RelTol      = THE_ROUNDOFF_TOL;
  anExpected.CheckFixed  = true;
  expectExtrusionProperties(aPrism.Shape(), anExpected);
}

TEST(BRepGPropTest, RevolutionBSplineBasis_FullTurn_MatchesProfileIntegral)
{
  // Profile in the XZ plane between two points of the Z axis, revolved about Z (no caps).
  // V = pi * int x^2 dz, centroid z = pi * int x^2 z dz / V, area = 2 pi * int x ds.
  constexpr double THE_PROFILE_TOP = 8.0;
  for (const int aDegree : {2, 3})
  {
    SCOPED_TRACE(testing::Message() << "degree " << aDegree);
    const int                  aNbPoles = aDegree + 5;
    NCollection_Array1<gp_Pnt> aPoles(1, aNbPoles);
    for (int anIdx = 1; anIdx <= aNbPoles; ++anIdx)
    {
      const bool   isOnAxis = anIdx == 1 || anIdx == aNbPoles;
      const double aRadius  = isOnAxis ? 0.0 : 3.0 + std::sin(1.7 * anIdx);
      aPoles.SetValue(anIdx, gp_Pnt(aRadius, 0.0, THE_PROFILE_TOP * (anIdx - 1) / (aNbPoles - 1)));
    }
    NCollection_Array1<double> aKnots(1, 6);
    NCollection_Array1<int>    aMults(1, 6);
    aMults.Init(1);
    aMults.SetValue(1, aDegree + 1);
    aMults.SetValue(6, aDegree + 1);
    for (int anIdx = 1; anIdx <= 6; ++anIdx)
    {
      aKnots.SetValue(anIdx, anIdx - 1);
    }
    const occ::handle<Geom_BSplineCurve> aCurve =
      new Geom_BSplineCurve(aPoles, aKnots, aMults, aDegree);

    NCollection_LinearVector<double> aBreaks;
    collectBreaks(aCurve, aCurve->FirstParameter(), aCurve->LastParameter(), aBreaks);
    double aVolume = 0.0, aMomentZ = 0.0, aArea = 0.0;
    integrateSpans(aCurve, aBreaks, [&](const gp_Pnt& thePnt, const gp_Vec& theD1, double theW) {
      aVolume += theW * M_PI * thePnt.X() * thePnt.X() * theD1.Z();
      aMomentZ += theW * M_PI * thePnt.X() * thePnt.X() * thePnt.Z() * theD1.Z();
      aArea +=
        theW * 2.0 * M_PI * thePnt.X() * std::sqrt(theD1.X() * theD1.X() + theD1.Z() * theD1.Z());
    });

    BRepBuilderAPI_MakeVertex aBottom(aCurve->EvalD0(aCurve->FirstParameter()));
    BRepBuilderAPI_MakeVertex aTop(aCurve->EvalD0(aCurve->LastParameter()));
    BRepBuilderAPI_MakeEdge   anArc(aCurve,
                                  aBottom.Vertex(),
                                  aTop.Vertex(),
                                  aCurve->FirstParameter(),
                                  aCurve->LastParameter());
    BRepBuilderAPI_MakeEdge   anAxisEdge(aTop.Vertex(), aBottom.Vertex());
    ASSERT_TRUE(anArc.IsDone());
    ASSERT_TRUE(anAxisEdge.IsDone());
    BRepBuilderAPI_MakeWire aWire;
    aWire.Add(anArc.Edge());
    aWire.Add(anAxisEdge.Edge());
    ASSERT_TRUE(aWire.IsDone());
    BRepBuilderAPI_MakeFace aFace(aWire.Wire(), true);
    ASSERT_TRUE(aFace.IsDone());
    BRepPrimAPI_MakeRevol aRevol(aFace.Face(), gp_Ax1(gp_Pnt(), gp_Dir(0.0, 0.0, 1.0)));
    ASSERT_TRUE(aRevol.IsDone());
    ASSERT_TRUE(BRepCheck_Analyzer(aRevol.Shape()).IsValid());

    ExtrusionExpected anExpected;
    anExpected.Volume   = aVolume;
    anExpected.Area     = aArea;
    anExpected.Centroid = gp_Pnt(0.0, 0.0, aMomentZ / aVolume);
    anExpected.RelTol   = THE_ADAPTIVE_EPS;
    expectExtrusionProperties(aRevol.Shape(), anExpected);
  }
}

TEST(BRepGPropTest, AdaptiveTrimmedBSplineSurface_DenseKnots)
{
  const int                    aNbIntervals = 2 * MathUtils::THE_GAUSS_TABLE_MAX_ORDER;
  NCollection_Array2<gp_Pnt>   aPoles(1, aNbIntervals + 1, 1, 2);
  NCollection_Array1<double>   aUKnots(1, aNbIntervals + 1);
  NCollection_Array1<int>      aUMultiplicities(1, aNbIntervals + 1);
  NCollection_Array1<gp_Pnt2d> aCurvePoles(1, aNbIntervals + 1);
  NCollection_Array1<double>   aCurveKnots(1, aNbIntervals + 1);
  for (int anIndex = 0; anIndex <= aNbIntervals; ++anIndex)
  {
    const double aU               = static_cast<double>(anIndex);
    const double aV               = aU / aNbIntervals;
    aPoles(anIndex + 1, 1)        = gp_Pnt(aU, 0.0, 0.0);
    aPoles(anIndex + 1, 2)        = gp_Pnt(aU, 1.0, 0.0);
    aUKnots(anIndex + 1)          = aU;
    aUMultiplicities(anIndex + 1) = anIndex == 0 || anIndex == aNbIntervals ? 2 : 1;
    aCurvePoles(anIndex + 1)      = gp_Pnt2d(aU, aV);
    aCurveKnots(anIndex + 1)      = aV;
  }
  NCollection_Array1<double> aVKnots(1, 2);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  NCollection_Array1<int> aVMultiplicities(1, 2);
  aVMultiplicities.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMultiplicities, aVMultiplicities, 1, 1);
  const occ::handle<Geom2d_BSplineCurve> aDiagonal =
    new Geom2d_BSplineCurve(aCurvePoles, aCurveKnots, aUMultiplicities, 1);
  BRepBuilderAPI_MakeEdge aDiagonalBuilder(aDiagonal, aSurface);
  ASSERT_TRUE(aDiagonalBuilder.IsDone());
  BRepBuilderAPI_MakeEdge aTopBuilder(
    new Geom2d_Line(gp_Pnt2d(aNbIntervals, 1.0), gp_Dir2d(-1.0, 0.0)),
    aSurface,
    0.0,
    aNbIntervals);
  ASSERT_TRUE(aTopBuilder.IsDone());
  BRepBuilderAPI_MakeEdge aLeftBuilder(new Geom2d_Line(gp_Pnt2d(0.0, 1.0), gp_Dir2d(0.0, -1.0)),
                                       aSurface,
                                       0.0,
                                       1.0);
  ASSERT_TRUE(aLeftBuilder.IsDone());
  BRepBuilderAPI_MakeWire aWireBuilder;
  aWireBuilder.Add(aDiagonalBuilder.Edge());
  aWireBuilder.Add(aTopBuilder.Edge());
  aWireBuilder.Add(aLeftBuilder.Edge());
  ASSERT_TRUE(aWireBuilder.IsDone());
  BRepBuilderAPI_MakeFace aFaceBuilder(aSurface, aWireBuilder.Wire());
  ASSERT_TRUE(aFaceBuilder.IsDone());
  const TopoDS_Face aFace = aFaceBuilder.Face();
  ASSERT_TRUE(BRepLib::BuildCurves3d(aFace));
  ASSERT_TRUE(BRepCheck_Analyzer(aFace).IsValid());

  BRepGProp_Face   anIntegrationFace(aFace);
  BRepGProp_Domain aDomain(aFace);
  BRepGProp_Sinert aProperties(anIntegrationFace, aDomain, gp_Pnt(0.0, 0.0, 0.0), 1.0e-8);
  EXPECT_GE(aProperties.GetEpsilon(), 0.0);
  EXPECT_LE(aProperties.GetEpsilon(), 1.0e-8);
  EXPECT_NEAR(aProperties.Mass(), 0.5 * aNbIntervals, 1.0e-10);
  EXPECT_NEAR(aProperties.CentreOfMass().X(), aNbIntervals / 3.0, 1.0e-10);
  EXPECT_NEAR(aProperties.CentreOfMass().Y(), 2.0 / 3.0, 1.0e-12);
  EXPECT_NEAR(aProperties.CentreOfMass().Z(), 0.0, 1.0e-12);
}

//==================================================================================================

TEST(BRepGPropTest, VIntegrationBoundsUseTheSurfaceVRange)
{
  const gp_Pln            aPlane(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1));
  BRepBuilderAPI_MakeFace aBuilder(aPlane, 2.0, 5.0, 11.0, 17.0);
  ASSERT_TRUE(aBuilder.IsDone());
  const BRepGProp_Face       aFace(aBuilder.Face());
  NCollection_Array1<double> aKnots(1, aFace.SVIntSubs() + 1);
  aFace.VKnots(aKnots);
  EXPECT_DOUBLE_EQ(aKnots.First(), 11.0);
  EXPECT_DOUBLE_EQ(aKnots.Last(), 17.0);

  NCollection_Array1<gp_Pnt> aCurvePoles(1, 3);
  aCurvePoles(1) = gp_Pnt(-1, 1, 0);
  aCurvePoles(2) = gp_Pnt(0, -1, 0);
  aCurvePoles(3) = gp_Pnt(1, 1, 0);
  const occ::handle<Geom_Surface> anExtrusion =
    new Geom_SurfaceOfLinearExtrusion(new Geom_BezierCurve(aCurvePoles), gp_Dir(0, 0, 1));
  NCollection_Array2<gp_Pnt> aSurfacePoles(1, 2, 1, 2);
  aSurfacePoles(1, 1)                                      = gp_Pnt(0, 0, 0);
  aSurfacePoles(2, 1)                                      = gp_Pnt(1, 0, 0);
  aSurfacePoles(1, 2)                                      = gp_Pnt(0, 1, 0);
  aSurfacePoles(2, 2)                                      = gp_Pnt(1, 1, 0);
  const std::array<occ::handle<Geom_Surface>, 2> aSurfaces = {
    anExtrusion,
    new Geom_BezierSurface(aSurfacePoles)};
  for (const occ::handle<Geom_Surface>& aSurface : aSurfaces)
  {
    BRepBuilderAPI_MakeFace aSurfaceBuilder(aSurface, 0.2, 0.5, 0.6, 0.9, Precision::Confusion());
    ASSERT_TRUE(aSurfaceBuilder.IsDone());
    const BRepGProp_Face       aSurfaceFace(aSurfaceBuilder.Face());
    NCollection_Array1<double> aVKnots(1, aSurfaceFace.SVIntSubs() + 1);
    aSurfaceFace.VKnots(aVKnots);
    EXPECT_DOUBLE_EQ(aVKnots.First(), 0.6);
    EXPECT_DOUBLE_EQ(aVKnots.Last(), 0.9);
  }
}

//==================================================================================================

TEST(BRepGPropTest, PeriodicBSplineSurface_ShiftedURange_SplitsAtKnotImages)
{
  // Lateral surface of an irregular pentagonal prism: periodic degree-1 U, linear V.
  // The integrand has a kink at every U knot, so every knot image must bound a span.
  constexpr int              aNbSides  = 5;
  constexpr double           aHeight   = 2.0;
  const double               aRadii[]  = {1.0, 2.5, 1.5, 3.0, 2.0};
  const double               aAngles[] = {0.0, 1.1, 2.3, 3.9, 5.0};
  NCollection_Array2<gp_Pnt> aPoles(1, aNbSides, 1, 2);
  NCollection_Array1<double> aUKnots(1, aNbSides + 1);
  NCollection_Array1<int>    aUMults(1, aNbSides + 1);
  aUMults.Init(1);
  for (int anIndex = 0; anIndex < aNbSides; ++anIndex)
  {
    const gp_Pnt aPoint(aRadii[anIndex] * std::cos(aAngles[anIndex]),
                        aRadii[anIndex] * std::sin(aAngles[anIndex]),
                        0.0);
    aPoles(anIndex + 1, 1) = aPoint;
    aPoles(anIndex + 1, 2) = gp_Pnt(aPoint.X(), aPoint.Y(), aHeight);
  }
  for (int anIndex = 0; anIndex <= aNbSides; ++anIndex)
  {
    aUKnots(anIndex + 1) = anIndex;
  }
  NCollection_Array1<double> aVKnots(1, 2);
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  NCollection_Array1<int> aVMults(1, 2);
  aVMults.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1, true, false);

  // Independent reference: side lengths, side midpoints and the section area.
  double aPerimeter   = 0.0;
  double aSectionArea = 0.0;
  gp_XYZ aMoment;
  for (int anIndex = 1; anIndex <= aNbSides; ++anIndex)
  {
    const gp_Pnt& aFirst  = aPoles(anIndex, 1);
    const gp_Pnt& aSecond = aPoles(anIndex % aNbSides + 1, 1);
    const double  aLength = aFirst.Distance(aSecond);
    aPerimeter += aLength;
    aSectionArea += 0.5 * (aFirst.X() * aSecond.Y() - aSecond.X() * aFirst.Y());
    aMoment += aLength * 0.5 * (aFirst.XYZ() + aSecond.XYZ());
  }
  const gp_XYZ aCentre = aMoment / aPerimeter + gp_XYZ(0.0, 0.0, 0.5 * aHeight);

  // A full period that is native, shifted by one period, and crossing the seam.
  // Each span integrand is polynomial, so exact span bounds give round-off accuracy.
  constexpr double anEps = 1.0e-6;
  for (const double aStart : {0.0, 5.0, -5.0, 2.5, -1.5, 7.5})
  {
    SCOPED_TRACE(testing::Message() << "start " << aStart);
    BRepBuilderAPI_MakeFace aBuilder(aSurface,
                                     aStart,
                                     aStart + aNbSides,
                                     0.0,
                                     1.0,
                                     Precision::Confusion());
    ASSERT_TRUE(aBuilder.IsDone());
    const TopoDS_Face& aFace = aBuilder.Face();

    GProp_GProps aProps;
    EXPECT_LE(BRepGProp::SurfaceProperties(aFace, aProps, anEps), anEps);
    EXPECT_NEAR(aProps.Mass(), aPerimeter * aHeight, 1.0e-10 * aPerimeter * aHeight);
    EXPECT_NEAR(aProps.CentreOfMass().X(), aCentre.X(), 1.0e-10);
    EXPECT_NEAR(aProps.CentreOfMass().Y(), aCentre.Y(), 1.0e-10);
    EXPECT_NEAR(aProps.CentreOfMass().Z(), aCentre.Z(), 1.0e-10);

    // The Gauss-Kronrod path splits at the same spans: the volume of the cone from the
    // origin over the lateral surface is 2/3 of the prism volume.
    GProp_GProps aVolume;
    BRepGProp::VolumePropertiesGK(aFace, aVolume, anEps, false, true);
    EXPECT_NEAR(std::abs(aVolume.Mass()),
                2.0 / 3.0 * aSectionArea * aHeight,
                1.0e-10 * aSectionArea * aHeight);
  }
}

namespace
{
// Frame tilted against the world axes, so that the products of inertia are not zero.
gp_Ax3 tiltedFrame()
{
  return gp_Ax3(gp_Pnt(1.0, 2.0, 3.0), gp_Dir(1.0, 2.0, 2.0), gp_Dir(2.0, 1.0, -2.0));
}

// Checks mass, centre and the matrix of inertia about the centre against a body whose principal
// moments are theMoments along the X, Y and main directions of theFrame.
void expectPropsInFrame(const GProp_GProps& theProps,
                        const double        theMass,
                        const gp_Ax3&       theFrame,
                        const gp_XYZ&       theLocalCentre,
                        const gp_XYZ&       theMoments,
                        const double        theRelTolerance)
{
  const gp_XYZ aX      = theFrame.XDirection().XYZ();
  const gp_XYZ aY      = theFrame.YDirection().XYZ();
  const gp_XYZ aZ      = theFrame.Direction().XYZ();
  const gp_XYZ aCentre = theFrame.Location().XYZ() + aX * theLocalCentre.X()
                         + aY * theLocalCentre.Y() + aZ * theLocalCentre.Z();
  const gp_Mat aRotation(aX, aY, aZ);
  const gp_Mat aMoments(gp_XYZ(theMoments.X(), 0.0, 0.0),
                        gp_XYZ(0.0, theMoments.Y(), 0.0),
                        gp_XYZ(0.0, 0.0, theMoments.Z()));
  const gp_Mat anExpected = aRotation * aMoments * aRotation.Transposed();

  EXPECT_NEAR(theProps.Mass(), theMass, theMass * theRelTolerance);
  const double aLength = std::sqrt(theMass);
  EXPECT_NEAR(theProps.CentreOfMass().X(), aCentre.X(), aLength * theRelTolerance);
  EXPECT_NEAR(theProps.CentreOfMass().Y(), aCentre.Y(), aLength * theRelTolerance);
  EXPECT_NEAR(theProps.CentreOfMass().Z(), aCentre.Z(), aLength * theRelTolerance);

  const double aScale   = theMoments.Modulus();
  const gp_Mat anActual = theProps.MatrixOfInertia();
  for (int aRow = 1; aRow <= 3; ++aRow)
  {
    for (int aColumn = 1; aColumn <= 3; ++aColumn)
    {
      EXPECT_NEAR(anActual.Value(aRow, aColumn),
                  anExpected.Value(aRow, aColumn),
                  aScale * theRelTolerance)
        << "row " << aRow << ", column " << aColumn;
    }
  }
}
} // namespace

// Two edges of a rectangle run along U and one lies on the lower U bound, so three of its four
// edges give integration strips of zero weight.
TEST(BRepGPropTest, SurfaceProperties_TiltedRectangle_Inertia)
{
  const gp_Ax3            aFrame = tiltedFrame();
  BRepBuilderAPI_MakeFace aFaceBuilder(gp_Pln(aFrame), 0.0, 3.0, 0.0, 4.0);
  ASSERT_TRUE(aFaceBuilder.IsDone());

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aFaceBuilder.Face(), aProps);
  expectPropsInFrame(aProps, 12.0, aFrame, gp_XYZ(1.5, 2.0, 0.0), gp_XYZ(16.0, 9.0, 25.0), 1.0e-12);
}

TEST(BRepGPropTest, VolumeProperties_TiltedBox_Inertia)
{
  const gp_Ax3       aFrame = tiltedFrame();
  const TopoDS_Shape aBox   = BRepPrimAPI_MakeBox(aFrame.Ax2(), 3.0, 4.0, 5.0).Shape();

  GProp_GProps aVolume;
  BRepGProp::VolumeProperties(aBox, aVolume);
  expectPropsInFrame(aVolume,
                     60.0,
                     aFrame,
                     gp_XYZ(1.5, 2.0, 2.5),
                     gp_XYZ(205.0, 170.0, 125.0),
                     1.0e-12);

  // A face of area m adds m (s1^2 + s2^2) / 12 about its normal through the centre, and
  // m (s^2 / 12 + d^2) about an axis in its plane, with s its side across that axis and d its
  // distance from the centre.
  GProp_GProps aSurface;
  BRepGProp::SurfaceProperties(aBox, aSurface);
  const double aXY = 12.0, aXZ = 15.0, aYZ = 20.0;
  const double anIxx = 2.0 * aYZ * (16.0 + 25.0) / 12.0 + 2.0 * aXY * (16.0 / 12.0 + 25.0 / 4.0)
                       + 2.0 * aXZ * (25.0 / 12.0 + 16.0 / 4.0);
  const double anIyy = 2.0 * aXZ * (9.0 + 25.0) / 12.0 + 2.0 * aXY * (9.0 / 12.0 + 25.0 / 4.0)
                       + 2.0 * aYZ * (25.0 / 12.0 + 9.0 / 4.0);
  const double anIzz = 2.0 * aXY * (9.0 + 16.0) / 12.0 + 2.0 * aXZ * (9.0 / 12.0 + 16.0 / 4.0)
                       + 2.0 * aYZ * (16.0 / 12.0 + 9.0 / 4.0);
  expectPropsInFrame(aSurface,
                     2.0 * (aXY + aXZ + aYZ),
                     aFrame,
                     gp_XYZ(1.5, 2.0, 2.5),
                     gp_XYZ(anIxx, anIyy, anIzz),
                     1.0e-12);
}

// The circles of a cylinder run along U and one side of its seam lies on the lower U bound.
TEST(BRepGPropTest, TiltedCylinder_Inertia)
{
  const gp_Ax3       aFrame    = tiltedFrame();
  const double       aRadius   = 2.0;
  const double       aHeight   = 5.0;
  const double       aR2       = aRadius * aRadius;
  const double       aH2       = aHeight * aHeight;
  const TopoDS_Shape aCylinder = BRepPrimAPI_MakeCylinder(aFrame.Ax2(), aRadius, aHeight).Shape();
  const gp_XYZ       aLocalCentre(0.0, 0.0, 0.5 * aHeight);

  GProp_GProps aVolume;
  BRepGProp::VolumeProperties(aCylinder, aVolume);
  const double aSolidMass = M_PI * aR2 * aHeight;
  const double aSolidPerp = aSolidMass * (3.0 * aR2 + aH2) / 12.0;
  expectPropsInFrame(aVolume,
                     aSolidMass,
                     aFrame,
                     aLocalCentre,
                     gp_XYZ(aSolidPerp, aSolidPerp, 0.5 * aSolidMass * aR2),
                     1.0e-6);

  GProp_GProps aSurface;
  BRepGProp::SurfaceProperties(aCylinder, aSurface);
  const double aSideMass = 2.0 * M_PI * aRadius * aHeight;
  const double aCapMass  = M_PI * aR2;
  const double aShellPerp =
    aSideMass * (0.5 * aR2 + aH2 / 12.0) + 2.0 * aCapMass * (0.25 * aR2 + 0.25 * aH2);
  const double aShellAxis = aSideMass * aR2 + aCapMass * aR2;
  expectPropsInFrame(aSurface,
                     aSideMass + 2.0 * aCapMass,
                     aFrame,
                     aLocalCentre,
                     gp_XYZ(aShellPerp, aShellPerp, aShellAxis),
                     1.0e-6);
}

// A planar Bezier patch with evenly spaced poles is the rectangle of
// SurfaceProperties_TiltedRectangle_Inertia, parametrised linearly, bounded by its four
// natural edges.
TEST(BRepGPropTest, SurfaceProperties_NaturalBezierPatch_Inertia)
{
  const gp_Ax3               aFrame = tiltedFrame();
  const gp_XYZ               aX     = aFrame.XDirection().XYZ();
  const gp_XYZ               aY     = aFrame.YDirection().XYZ();
  NCollection_Array2<gp_Pnt> aPoles(1, 4, 1, 4);
  for (int anI = 1; anI <= 4; ++anI)
  {
    for (int aJ = 1; aJ <= 4; ++aJ)
    {
      aPoles(anI, aJ) =
        gp_Pnt(aFrame.Location().XYZ() + aX * (anI - 1) + aY * (4.0 * (aJ - 1) / 3.0));
    }
  }
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMultiplicities(1, 2);
  aMultiplicities.Init(4);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMultiplicities, aMultiplicities, 3, 3);
  BRepBuilderAPI_MakeFace aFaceBuilder(aSurface, Precision::Confusion());
  ASSERT_TRUE(aFaceBuilder.IsDone());

  GProp_GProps aProps;
  BRepGProp::SurfaceProperties(aFaceBuilder.Face(), aProps);
  expectPropsInFrame(aProps, 12.0, aFrame, gp_XYZ(1.5, 2.0, 0.0), gp_XYZ(16.0, 9.0, 25.0), 1.0e-12);
}
