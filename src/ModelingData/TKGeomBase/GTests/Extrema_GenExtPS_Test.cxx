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

#include <gtest/gtest.h>
#include <Adaptor3d_Surface.hxx>
#include <Extrema_ExtAlgo.hxx>
#include <Extrema_ExtFlag.hxx>
#include <Extrema_ExtPS.hxx>
#include <Extrema_GenExtCS.hxx>
#include <Extrema_GenExtPS.hxx>
#include <Extrema_POnCurv.hxx>
#include <Extrema_POnSurf.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_Surface.hxx>
#include <Geom_SurfaceOfRevolution.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <NCollection_FlatMap.hxx>
#include <Precision.hxx>
#include <Standard_OutOfRange.hxx>
#include <algorithm>
#include <array>
#include <cmath>
#include <gp_Ax1.hxx>
#include <gp_Ax3.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <limits>
#include <utility>

namespace
{
// Keep the grid evaluator on the adaptor path to observe its sample coordinates.
struct SampledPlane : Adaptor3d_Surface
{
  GeomAbs_SurfaceType GetType() const override;
  gp_Pnt              EvalD0(double theU, double theV) const override;
  Geom_Surface::ResD1 EvalD1(double theU, double theV) const override;
  Geom_Surface::ResD2 EvalD2(double theU, double theV) const override;

  double                              ScaleU = 1.0; //!< Length of the U side.
  double                              ScaleV = 1.0; //!< Length of the V side.
  mutable size_t                      NbU    = 0;   //!< Samples along the lower V boundary.
  mutable size_t                      NbV    = 0;   //!< Samples along the lower U boundary.
  mutable NCollection_FlatMap<double> GridU;        //!< Interior U parameters.
  mutable NCollection_FlatMap<double> GridV;        //!< Interior V parameters.
};

//==================================================================================================

GeomAbs_SurfaceType SampledPlane::GetType() const
{
  return GeomAbs_OtherSurface;
}

//==================================================================================================

gp_Pnt SampledPlane::EvalD0(double theU, double theV) const
{
  if (theV == 0.0 && theU > 0.0)
  {
    ++NbU;
  }
  if (theU == 0.0 && theV > 0.0)
  {
    ++NbV;
  }
  if (theU > 0.0 && theU < 1.0 && theV > 0.0 && theV < 1.0)
  {
    GridU.Add(theU);
    GridV.Add(theV);
  }
  return gp_Pnt(theU * ScaleU, theV * ScaleV, 0);
}

//==================================================================================================

Geom_Surface::ResD1 SampledPlane::EvalD1(double theU, double theV) const
{
  return {gp_Pnt(theU * ScaleU, theV * ScaleV, 0), gp_Vec(ScaleU, 0, 0), gp_Vec(0, ScaleV, 0)};
}

//==================================================================================================

Geom_Surface::ResD2 SampledPlane::EvalD2(double theU, double theV) const
{
  const auto [aPoint, aDU, aDV] = EvalD1(theU, theV);
  return {aPoint, aDU, aDV, gp_Vec(), gp_Vec(), gp_Vec()};
}
} // namespace

//==================================================================================================

TEST(Extrema_GenExtPSTest, TreeRefinesOnlyTheCoarseDirection)
{
  // Power-of-two subdivisions keep both boundary coordinates exact.
  constexpr int    aNbU      = 5;
  constexpr int    aNbV      = 3;
  constexpr double aLongSide = 128.0;
  for (const bool isLongU : {true, false})
  {
    SampledPlane aPlane;
    aPlane.ScaleU = isLongU ? aLongSide : 1.0;
    aPlane.ScaleV = isLongU ? 1.0 : aLongSide;
    const gp_Pnt           aQuery(aPlane.ScaleU / 2, aPlane.ScaleV / 2, 1);
    const Extrema_GenExtPS anExtrema(aQuery,
                                     aPlane,
                                     aNbU,
                                     aNbV,
                                     0,
                                     1,
                                     0,
                                     1,
                                     Precision::PConfusion(),
                                     Precision::PConfusion(),
                                     Extrema_ExtFlag_MIN,
                                     Extrema_ExtAlgo_Tree);
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_EQ(anExtrema.NbExt(), 1);
    EXPECT_NEAR(anExtrema.SquareDistance(1), 1.0, Precision::SquareConfusion());
    EXPECT_LE(anExtrema.Point(1).Value().Distance(gp_Pnt(aQuery.X(), aQuery.Y(), 0)),
              Precision::Confusion());
    // Each lower boundary also meets the opposite upper boundary at one corner.
    EXPECT_EQ(aPlane.NbU, aNbU);
    EXPECT_EQ(aPlane.NbV, aNbV);
    if (isLongU)
    {
      EXPECT_GT(aPlane.GridU.Size(), aNbU);
      EXPECT_EQ(aPlane.GridV.Size(), aNbV);
    }
    else
    {
      EXPECT_EQ(aPlane.GridU.Size(), aNbU);
      EXPECT_GT(aPlane.GridV.Size(), aNbV);
    }
  }
}

//==================================================================================================

TEST(Extrema_GenExtPSTest, TreeOnCollapsedVRange)
{
  SampledPlane           aPlane;
  const Extrema_GenExtPS anExtrema(gp_Pnt(0.5, 0, 1),
                                   aPlane,
                                   5,
                                   3,
                                   0,
                                   1,
                                   0,
                                   0,
                                   Precision::PConfusion(),
                                   Precision::PConfusion(),
                                   Extrema_ExtFlag_MIN,
                                   Extrema_ExtAlgo_Tree);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_EQ(anExtrema.NbExt(), 1);
  EXPECT_LE(anExtrema.Point(1).Value().Distance(gp_Pnt(0.5, 0, 0)), Precision::Confusion());
}

//==================================================================================================

TEST(Extrema_GenExtPSTest, TreeRejectsUnrepresentableGrid)
{
  SampledPlane aPlane;
  const int    aCount = std::numeric_limits<int>::max();
  EXPECT_THROW(Extrema_GenExtPS(gp_Pnt(),
                                aPlane,
                                aCount,
                                aCount,
                                0,
                                1,
                                0,
                                1,
                                Precision::PConfusion(),
                                Precision::PConfusion(),
                                Extrema_ExtFlag_MIN,
                                Extrema_ExtAlgo_Tree),
               Standard_OutOfRange);
}

//==================================================================================================

namespace
{
constexpr double THE_RANGE_TOLERANCE = 1.e-9;

//! Bump over square [1, 3] x [1, 3].
occ::handle<Geom_BezierSurface> makeBump()
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 3; ++j)
    {
      aPoles(i, j) = gp_Pnt(i, j, (i == 2 && j == 2) ? 2.0 : 0.0);
    }
  }
  return new Geom_BezierSurface(aPoles);
}
} // namespace

//==================================================================================================

TEST(Extrema_GenExtPSTest, Perform_ReversedBounds_GivesExtremaOfTheRange)
{
  const GeomAdaptor_Surface aSurface(makeBump());
  const gp_Pnt              aPoint(1.7, 2.2, 3.0);

  Extrema_GenExtPS anOrdered, aReversed;
  anOrdered
    .Initialize(aSurface, 32, 32, 0.0, 1.0, 0.0, 1.0, THE_RANGE_TOLERANCE, THE_RANGE_TOLERANCE);
  aReversed
    .Initialize(aSurface, 32, 32, 1.0, 0.0, 1.0, 0.0, THE_RANGE_TOLERANCE, THE_RANGE_TOLERANCE);
  anOrdered.Perform(aPoint);
  aReversed.Perform(aPoint);

  ASSERT_TRUE(anOrdered.IsDone());
  ASSERT_TRUE(aReversed.IsDone());
  ASSERT_EQ(anOrdered.NbExt(), 5);
  ASSERT_EQ(aReversed.NbExt(), anOrdered.NbExt());
  for (int i = 1; i <= anOrdered.NbExt(); ++i)
  {
    EXPECT_NEAR(aReversed.SquareDistance(i), anOrdered.SquareDistance(i), THE_RANGE_TOLERANCE);
  }
}

//==================================================================================================

TEST(Extrema_GenExtCSTest, Perform_ReversedBounds_GivesExtremaOfTheRange)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(1.0, 1.0, 3.0);
  aPoles(2) = gp_Pnt(2.0, 2.0, 2.0);
  aPoles(3) = gp_Pnt(3.0, 3.0, 4.0);
  const GeomAdaptor_Curve   aCurve(new Geom_BezierCurve(aPoles));
  const GeomAdaptor_Surface aSurface(makeBump());

  const Extrema_GenExtCS
    anOrdered(aCurve, aSurface, 12, 12, 12, 0.0, 1.0, 0.0, 1.0, 0.0, 1.0, 1.e-9, 1.e-9);
  const Extrema_GenExtCS
    aReversed(aCurve, aSurface, 12, 12, 12, 1.0, 0.0, 1.0, 0.0, 1.0, 0.0, 1.e-9, 1.e-9);

  ASSERT_TRUE(anOrdered.IsDone());
  ASSERT_TRUE(aReversed.IsDone());
  ASSERT_EQ(anOrdered.NbExt(), 1);
  ASSERT_EQ(aReversed.NbExt(), anOrdered.NbExt());
  for (int i = 1; i <= anOrdered.NbExt(); ++i)
  {
    EXPECT_NEAR(aReversed.SquareDistance(i), anOrdered.SquareDistance(i), 1.e-7);
  }
}

//==================================================================================================

TEST(Extrema_GenExtCSTest, Perform_CurveSampleCountBelowOne_FindsNearestPoints)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles(1) = gp_Pnt(3.0, 0.0, 0.0);
  aPoles(2) = gp_Pnt(3.0, 2.0, 1.0);
  aPoles(3) = gp_Pnt(4.0, 3.0, 2.0);
  aPoles(4) = gp_Pnt(2.0, 4.0, 3.0);
  const GeomAdaptor_Curve   aCurve(new Geom_BezierCurve(aPoles));
  const GeomAdaptor_Surface aCylinder(new Geom_CylindricalSurface(gp_Ax3(), 1.0),
                                      0.0,
                                      6.0,
                                      0.0,
                                      5.0);
  const GeomAdaptor_Surface aBump(makeBump());

  for (const GeomAdaptor_Surface* aSurface : {&aCylinder, &aBump})
  {
    SCOPED_TRACE(aSurface->GetType() == GeomAbs_Cylinder ? "cylinder" : "bump");
    const Extrema_GenExtCS aReference(aCurve, *aSurface, 12, 20, 20, 1.e-9, 1.e-9);
    ASSERT_TRUE(aReference.IsDone());
    ASSERT_EQ(aReference.NbExt(), 1);
    for (const int aNbSamples : {1, 0, -1, -5, -20})
    {
      SCOPED_TRACE(aNbSamples);
      const Extrema_GenExtCS anExtrema(aCurve, *aSurface, aNbSamples, 20, 20, 1.e-9, 1.e-9);
      ASSERT_TRUE(anExtrema.IsDone());
      ASSERT_EQ(anExtrema.NbExt(), 1);
      EXPECT_NEAR(anExtrema.SquareDistance(1), aReference.SquareDistance(1), 1.e-7);
    }
  }
}

//==================================================================================================

TEST(Extrema_GenExtPSTest, BoundaryAndCornerMinimaOfBoundedPlane)
{
  const GeomAdaptor_Surface aPlane(new Geom_Plane(gp_Ax3()), 0.0, 1.0, 0.0, 1.0);

  // Points beside each side and each corner of plane, and above its interior.
  for (const double aX : {-1.0, 0.3, 2.0})
  {
    for (const double aY : {-1.0, 0.7, 2.0})
    {
      const gp_Pnt           aQuery(aX, aY, 1.0);
      const Extrema_GenExtPS anExtrema(aQuery, aPlane, 8, 8, 1.0e-9, 1.0e-9, Extrema_ExtFlag_MIN);
      ASSERT_TRUE(anExtrema.IsDone());
      ASSERT_EQ(anExtrema.NbExt(), 1) << aX << " " << aY;

      double aU = 0.0, aV = 0.0;
      anExtrema.Point(1).Parameter(aU, aV);
      EXPECT_NEAR(aU, std::clamp(aX, 0.0, 1.0), 1.0e-8);
      EXPECT_NEAR(aV, std::clamp(aY, 0.0, 1.0), 1.0e-8);
    }
  }
}

//==================================================================================================

TEST(Extrema_GenExtPSTest, BoundaryMinimaOfCylinderAreNotOnTheSeam)
{
  const GeomAdaptor_Surface aCylinder(new Geom_CylindricalSurface(gp_Ax3(), 1.0),
                                      0.0,
                                      2.0 * M_PI,
                                      0.0,
                                      1.0);

  // Points above upper end of cylinder, at angle of seam and away from it.
  for (const double anAngle : {0.0, 1.0})
  {
    const gp_Pnt           aQuery(2.0 * std::cos(anAngle), 2.0 * std::sin(anAngle), 3.0);
    const Extrema_GenExtPS anExtrema(aQuery, aCylinder, 16, 8, 1.0e-9, 1.0e-9, Extrema_ExtFlag_MIN);
    ASSERT_TRUE(anExtrema.IsDone());
    ASSERT_GE(anExtrema.NbExt(), 1);

    // Smallest result is minimum on upper circle.
    int aNearest = 1;
    for (int anExt = 2; anExt <= anExtrema.NbExt(); ++anExt)
    {
      if (anExtrema.SquareDistance(anExt) < anExtrema.SquareDistance(aNearest))
      {
        aNearest = anExt;
      }
    }
    EXPECT_NEAR(anExtrema.SquareDistance(aNearest), 5.0, 1.0e-12);
    EXPECT_NEAR(anExtrema.Point(aNearest).Value().Z(), 1.0, 1.0e-8);
  }
}

//==================================================================================================

TEST(Extrema_GenExtPSTest, MinimumNextToBoundaryMissedByTheGridSearch)
{
  // Poles of a wavy cubic surface, row by row.
  constexpr int    THE_NB                        = 7;
  constexpr double THE_POLES[THE_NB * THE_NB][3] = {
    {1.4686413889226386, 1.7793667406313241, -2.8108821847506307},
    {1.9349350283144771, 3.4292690785369331, 4.1934050978836099},
    {1.4843507555688968, 4.0644254253903416, -4.0028762699836173},
    {1.1658588228684785, 5.2080353649252498, 3.0444709459753949},
    {2.1871083354163652, 6.1479073847474437, 1.6905591097263102},
    {1.0299563826152585, 7.9696465457737622, 0.86539601910009023},
    {1.8243361922060353, 9.5105047131822786, 0.22543866138127422},
    {1.9781801377881121, 1.7836535168368921, 0.19197654811552045},
    {3.3035408605740333, 3.7777541704208693, -0.17883918962630041},
    {3.833011564304039, 3.40987724161567, -2.5770237355311583},
    {2.9487321576645313, 4.839134549815034, 4.3927758955386214},
    {2.2956037137772256, 7.1094738442431336, -3.6525539218557159},
    {2.1577188425330838, 7.5945301211245413, 1.8037497138857239},
    {3.1437004032649964, 9.6810971113000193, 0.67803470196108795},
    {4.7292599831312057, 2.2667742156538351, -1.5531537920149376},
    {5.1889677596103301, 2.859043319426871, 0.26106300535857363},
    {4.6186705686656984, 3.5741447327643727, -0.32119660504171244},
    {4.3140347101764913, 6.4414831259772098, 0.2802640586134868},
    {5.1614421484913482, 6.6596732738489832, -3.2711684773296845},
    {3.6617062757330907, 7.8132103525924794, -1.0654962716603069},
    {4.0145475265773038, 9.6145642516774377, 4.3084394650504567},
    {5.0282968431837247, 0.99267139352399025, 0.90939306138075526},
    {5.8848861125768828, 2.2861783961288733, -0.75388009451828841},
    {4.9855024378008839, 4.9448978448123615, 1.9508263343237688},
    {5.8143835210195469, 4.875185592713235, 1.7240973788333713},
    {4.9811882687951323, 6.4628660555264554, 0.99274578070445496},
    {5.5282640287328793, 9.3565629762050353, 4.1968326427581548},
    {6.5642130973071486, 10.848604335638797, -0.72872524701922592},
    {6.9341059108369603, 2.1516198291612567, -4.0898396742010048},
    {7.3957247104186106, 1.9481316480138373, 1.0860963390933063},
    {6.4830770783243139, 4.3465918395328957, -2.6166883068297593},
    {6.9967701075112378, 5.3570996725886975, -2.7458391692723314},
    {7.3424148856421549, 7.5598092171023898, -1.0918273118195572},
    {7.7308254299130406, 9.0579342243940957, 3.4794242624027625},
    {7.4997582478034737, 10.213266381981772, 0.15239601085906862},
    {9.3371841724723197, 2.0146027527882762, 3.9436973671512465},
    {9.4374283128978647, 1.9492932921547239, 0.24950527787723809},
    {9.4246607845823078, 4.4802005732154155, -1.2511128726661538},
    {9.440780771526569, 5.4976994093164935, -0.36225961225849224},
    {9.052239244863598, 6.362616094175582, 1.7098084934787845},
    {9.0303142851608786, 8.5534823296204188, 3.4445178356902275},
    {7.8218029107864053, 10.815363695921473, -1.5186828454191565},
    {9.2615728955793131, 1.9023662797114893, 0.57261556211500086},
    {10.959805884245707, 2.0235062316537631, 3.5126333833716443},
    {10.902652545415801, 3.3672370169596242, 2.8079030321054823},
    {9.6034015598561009, 4.9425940900784635, -0.11386589533876618},
    {10.957132752999039, 6.2778882812169714, 0.98578415815962284},
    {9.862888155465825, 9.0864738301359882, -1.6403386512723797},
    {9.5480110560106404, 9.8019932133823477, -1.1326034701629288}};

  NCollection_Array2<gp_Pnt> aPoles(1, THE_NB, 1, THE_NB);
  for (size_t i = 0; i < THE_NB * THE_NB; ++i)
  {
    aPoles.ChangeAt(i) = gp_Pnt(THE_POLES[i][0], THE_POLES[i][1], THE_POLES[i][2]);
  }
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMults(1, 5);
  for (size_t i = 0; i < 5; ++i)
  {
    aKnots.ChangeAt(i) = 0.25 * static_cast<double>(i);
    aMults.ChangeAt(i) = (i == 0 || i == 4) ? 4 : 1;
  }
  const GeomAdaptor_Surface aSurface(
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 3, 3));

  // Point is at a distance of 7.4e-6 from surface, next to boundary u = 1.
  const gp_Pnt           aQuery(9.9853403686823885, 2.0372227707195161, 1.9361436051770053);
  const Extrema_GenExtPS anExtrema(aQuery, aSurface, 32, 32, 1.0e-9, 1.0e-9);
  ASSERT_TRUE(anExtrema.IsDone());

  double aMinimum = Precision::Infinite();
  for (int anExt = 1; anExt <= anExtrema.NbExt(); ++anExt)
  {
    aMinimum = std::min(aMinimum, anExtrema.SquareDistance(anExt));
  }
  EXPECT_NEAR(std::sqrt(aMinimum), 7.3816e-6, 1.0e-9);
}

//==================================================================================================

TEST(Extrema_GenExtPSTest, CornerMinimumMissedByTheGridSearch)
{
  // Poles of a wavy cubic patch, row by row.
  constexpr int    THE_NB                        = 4;
  constexpr double THE_POLES[THE_NB * THE_NB][3] = {
    {2.4417654747070854, 2.9782795083855209, 1.1812182471820452},
    {2.7668514927700958, 5.9709406804682841, -1.1750976051797863},
    {3.4534010329972338, 7.2249229009195055, 0.51167836854689452},
    {3.4804763578675155, 10.903712856008573, 0.50818132470576793},
    {5.4969462026904372, 1.6679736511741035, 0.56479525961832322},
    {4.9689591292063326, 4.2338976881664561, -0.035777996072287155},
    {5.461643814883133, 6.7828736510584875, 0.78229730736912217},
    {5.497740643536881, 10.941618137915826, -0.092852366061763947},
    {7.3802877772988955, 2.1548651030740595, -0.46812608266400968},
    {7.2306914177450343, 5.2703242102297265, -0.81719587948312655},
    {8.3297402528215105, 7.9295874048336383, -0.1115928615777369},
    {8.2889250083111854, 9.6868285315577616, 0.45736957677428225},
    {10.704366982423945, 2.3051478745413592, -0.79949742899434983},
    {10.826860427990482, 4.5687206137392957, -1.2897819732225781},
    {10.708110284529333, 6.5435144233769194, -0.2811533583086222},
    {10.408961693545107, 10.544761155072809, 0.60364550947587992}};

  NCollection_Array2<gp_Pnt> aPoles(1, THE_NB, 1, THE_NB);
  for (size_t i = 0; i < THE_NB * THE_NB; ++i)
  {
    aPoles.ChangeAt(i) = gp_Pnt(THE_POLES[i][0], THE_POLES[i][1], THE_POLES[i][2]);
  }
  const GeomAdaptor_Surface aSurface(new Geom_BezierSurface(aPoles));

  // Nearest point of patch is its corner (0, 0).
  const gp_Pnt           aQuery(1.4350538959271795, 1.3110558346025907, 2.9807907403996827);
  const Extrema_GenExtPS anExtrema(aQuery, aSurface, 32, 32, 1.0e-9, 1.0e-9);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_GE(anExtrema.NbExt(), 1);

  int aNearest = 1;
  for (int anExt = 2; anExt <= anExtrema.NbExt(); ++anExt)
  {
    if (anExtrema.SquareDistance(anExt) < anExtrema.SquareDistance(aNearest))
    {
      aNearest = anExt;
    }
  }
  EXPECT_NEAR(anExtrema.SquareDistance(aNearest),
              aQuery.SquareDistance(aSurface.EvalD0(0.0, 0.0)),
              1.0e-10);
}

//==================================================================================================

// A planar surface of revolution of a zigzag polyline: C0 along V = 1, 2 and 3. Points lie on
// surface near these lines. Range of search in V also extends past meridian.
TEST(Extrema_GenExtPSTest, RevolvedPolyline_PointBesideKink_FindsPointOnSurface)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 5);
  NCollection_Array1<double> aKnots(1, 5);
  NCollection_Array1<int>    aMults(1, 5);
  for (int i = 1; i <= 5; ++i)
  {
    aPoles(i) = gp_Pnt(i - 1, (i - 1) % 2, 0.0);
    aKnots(i) = i - 1;
    aMults(i) = i == 1 || i == 5 ? 2 : 1;
  }
  const occ::handle<Geom_SurfaceOfRevolution> aSurface =
    new Geom_SurfaceOfRevolution(new Geom_BSplineCurve(aPoles, aKnots, aMults, 1),
                                 gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
  const GeomAdaptor_Surface anAdaptor(aSurface);

  for (const double aVMax : {4.0, 5.0, 6.0})
  {
    for (const double aV : {0.970662, 0.975, 0.995, 1.005, 1.03, 2.98})
    {
      for (int i = 0; i < 20; ++i)
      {
        const double aU = 0.1 + 0.31 * i;
        SCOPED_TRACE(testing::Message() << "vmax " << aVMax << " u " << aU << " v " << aV);
        const gp_Pnt        aPoint = aSurface->EvalD0(aU, aV);
        const Extrema_ExtPS anExtrema(aPoint,
                                      anAdaptor,
                                      0.0,
                                      13.0,
                                      0.0,
                                      aVMax,
                                      Precision::PConfusion(),
                                      Precision::PConfusion());
        ASSERT_TRUE(anExtrema.IsDone());
        double aMinimum = Precision::Infinite();
        for (int anExt = 1; anExt <= anExtrema.NbExt(); ++anExt)
        {
          aMinimum = std::min(aMinimum, anExtrema.SquareDistance(anExt));
        }
        EXPECT_LE(aMinimum, Precision::SquareConfusion());
      }
    }
  }
}

//=================================================================================================

TEST(Extrema_GenExtPSTest, FoldedSurface_PointAboveTheFold_FindsTheMinimumOfEachSide)
{
  // Two planes z = |x| with a C0 line at x = 0, 0 <= y <= 1.
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  for (int i = 1; i <= 3; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      aPoles(i, j) = gp_Pnt(i - 2.0, j - 1.0, std::abs(i - 2.0));
    }
  }
  NCollection_Array1<double> aUKnots(1, 3), aVKnots(1, 2);
  NCollection_Array1<int>    aUMults(1, 3), aVMults(1, 2);
  for (int i = 1; i <= 3; ++i)
  {
    aUKnots(i) = i - 2.0;
    aUMults(i) = i == 2 ? 1 : 2;
  }
  aVKnots(1) = 0.0;
  aVKnots(2) = 1.0;
  aVMults.Init(2);
  const GeomAdaptor_Surface anAdaptor(
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1));

  const Extrema_GenExtPS anExtrema(gp_Pnt(0.0, 0.4, 1.0),
                                   anAdaptor,
                                   20,
                                   20,
                                   Precision::PConfusion(),
                                   Precision::PConfusion(),
                                   Extrema_ExtFlag_MIN);
  ASSERT_TRUE(anExtrema.IsDone());
  int aNbLeft = 0, aNbRight = 0;
  for (int i = 1; i <= anExtrema.NbExt(); ++i)
  {
    const gp_Pnt& aPoint = anExtrema.Point(i).Value();
    aNbLeft += aPoint.Distance(gp_Pnt(-0.5, 0.4, 0.5)) < Precision::Confusion() ? 1 : 0;
    aNbRight += aPoint.Distance(gp_Pnt(0.5, 0.4, 0.5)) < Precision::Confusion() ? 1 : 0;
  }
  EXPECT_EQ(aNbLeft, 1);
  EXPECT_EQ(aNbRight, 1);
}

//=================================================================================================

TEST(Extrema_GenExtPSTest, MaximumOnTorus_EachPointIsStationary)
{
  // Surface has no boundary, so a point on a seam is an extremum only if it is stationary.
  const occ::handle<Geom_ToroidalSurface> aTorus = new Geom_ToroidalSurface(gp_Ax3(), 2.0, 0.7);
  const GeomAdaptor_Surface               anAdaptor(aTorus);
  for (int i = 0; i < 20; ++i)
  {
    const double anAngle = 0.1 + 0.3 * i;
    SCOPED_TRACE(testing::Message() << "angle " << anAngle);
    const gp_Pnt           aPoint(2.5 * std::cos(anAngle), 2.5 * std::sin(anAngle), 0.1 * (i - 10));
    const Extrema_GenExtPS anExtrema(aPoint,
                                     anAdaptor,
                                     32,
                                     32,
                                     Precision::PConfusion(),
                                     Precision::PConfusion(),
                                     Extrema_ExtFlag_MAX);
    ASSERT_TRUE(anExtrema.IsDone());
    EXPECT_GT(anExtrema.NbExt(), 0);
    for (int anExt = 1; anExt <= anExtrema.NbExt(); ++anExt)
    {
      double aU = 0.0, aV = 0.0;
      anExtrema.Point(anExt).Parameter(aU, aV);
      const auto [aFoot, aD1U, aD1V] = aTorus->EvalD1(aU, aV);
      const gp_Vec aDelta(aPoint, aFoot);
      EXPECT_NEAR(aDelta.Dot(aD1U), 0.0, 1.0e-6);
      EXPECT_NEAR(aDelta.Dot(aD1V), 0.0, 1.0e-6);
    }
  }
}

//=================================================================================================

TEST(Extrema_GenExtPSTest, SmallSurface_FindsTheProjectedPoint)
{
  const occ::handle<Geom_BezierSurface> aSurface = makeBump();
  gp_Trsf                               aScale;
  aScale.SetScale(gp_Pnt(), 1.0e-3);
  aSurface->Transform(aScale);
  const GeomAdaptor_Surface anAdaptor(aSurface);
  for (const double aU : {0.13, 0.47, 0.81})
  {
    for (const double aV : {0.22, 0.58, 0.9})
    {
      SCOPED_TRACE(testing::Message() << "u " << aU << " v " << aV);
      const auto [aFoot, aD1U, aD1V] = aSurface->EvalD1(aU, aV);
      const double aHeight           = 1.0e-5;
      const gp_Pnt aPoint =
        aFoot.Translated(gp_Vec(gp_Dir(aD1U.Crossed(aD1V))).Multiplied(aHeight));
      const Extrema_GenExtPS anExtrema(aPoint,
                                       anAdaptor,
                                       20,
                                       20,
                                       Precision::PConfusion(),
                                       Precision::PConfusion(),
                                       Extrema_ExtFlag_MIN);
      ASSERT_TRUE(anExtrema.IsDone());
      double aNearest = Precision::Infinite();
      for (int i = 1; i <= anExtrema.NbExt(); ++i)
      {
        aNearest = std::min(aNearest, std::sqrt(anExtrema.SquareDistance(i)));
      }
      EXPECT_NEAR(aNearest, aHeight, 1.0e-9);
    }
  }
}

//=================================================================================================

TEST(Extrema_GenExtPSTest, PointCloserToTheBoundThanTheTolerance_IsFoundExactly)
{
  const GeomAdaptor_Surface anAdaptor(new Geom_SphericalSurface(gp_Ax3(), 1.0),
                                      0.5,
                                      2.5,
                                      -1.0,
                                      1.0);
  for (const double aShift : {1.0e-8, 7.0e-8})
  {
    for (int i = 1; i < 10; ++i)
    {
      SCOPED_TRACE(testing::Message() << "shift " << aShift << " u " << 0.5 + 0.17 * i);
      const gp_Pnt           aPoint = anAdaptor.EvalD0(0.5 + 0.17 * i, 1.0 - aShift);
      const Extrema_GenExtPS anExtrema(aPoint,
                                       anAdaptor,
                                       20,
                                       20,
                                       Precision::PConfusion(),
                                       Precision::PConfusion(),
                                       Extrema_ExtFlag_MIN);
      ASSERT_TRUE(anExtrema.IsDone());
      double aMinimum = Precision::Infinite();
      for (int anExt = 1; anExt <= anExtrema.NbExt(); ++anExt)
      {
        aMinimum = std::min(aMinimum, anExtrema.SquareDistance(anExt));
      }
      EXPECT_LE(std::sqrt(aMinimum), 1.0e-12);
    }
  }
}

//=================================================================================================

// A foot next to a corner line of surface must not be moved onto line.
TEST(Extrema_GenExtPSTest, PointBesideKink_KeepsItsParameters)
{
  // Four pieces of degree 2 with different sizes, corner lines at U = 1 and V = 1. A point above
  // flat surface has same distance, within rounding, to foot and to line.
  constexpr double           THE_LENGTHS[5] = {0.0, 0.5, 1.0, 1.07, 1.14};
  NCollection_Array1<double> aKnots(1, 3);
  NCollection_Array1<int>    aMults(1, 3);
  for (size_t aKnot = 0; aKnot < 3; ++aKnot)
  {
    aKnots.ChangeAt(aKnot) = static_cast<double>(aKnot);
    aMults.ChangeAt(aKnot) = aKnot == 1 ? 2 : 3;
  }
  for (const auto& [aScale, isFlat] : {std::pair(0.002, false),
                                       std::pair(1.0, false),
                                       std::pair(20.0, false),
                                       std::pair(1.0, true)})
  {
    NCollection_Array2<gp_Pnt> aPoles(1, 5, 1, 5);
    for (size_t aRow = 0; aRow < 5; ++aRow)
    {
      for (size_t aCol = 0; aCol < 5; ++aCol)
      {
        const double aHeight =
          isFlat ? 0.0 : 0.05 * std::sin(static_cast<double>(7 * aRow + 3 * aCol));
        aPoles.ChangeAt(aRow, aCol) =
          gp_Pnt(aScale * THE_LENGTHS[aRow], aScale * THE_LENGTHS[aCol], aScale * aHeight);
      }
    }
    const GeomAdaptor_Surface anAdaptor(
      new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 2, 2));
    for (const double aShift : {-1.0e-6, -3.0e-8, -9.0e-10, 0.0, 9.0e-10, 3.0e-8, 1.0e-6})
    {
      for (const double anOther : {0.0, 0.2, 0.45, 0.8, 1.3, 1.6, 2.0})
      {
        for (const bool isU : {true, false})
        {
          SCOPED_TRACE(testing::Message()
                       << "scale " << aScale << " shift " << aShift << " other " << anOther
                       << (isU ? " U" : " V") << (isFlat ? " flat" : ""));
          const double           aU = isU ? 1.0 + aShift : anOther;
          const double           aV = isU ? anOther : 1.0 + aShift;
          const gp_Vec           anOffset(0.0, 0.0, isFlat ? 0.1 : 0.0);
          const Extrema_GenExtPS anExtrema(anAdaptor.EvalD0(aU, aV).Translated(anOffset),
                                           anAdaptor,
                                           20,
                                           20,
                                           Precision::PConfusion(),
                                           Precision::PConfusion(),
                                           Extrema_ExtFlag_MIN);
          ASSERT_TRUE(anExtrema.IsDone());
          ASSERT_GT(anExtrema.NbExt(), 0);
          int aBest = 1;
          for (int anExt = 2; anExt <= anExtrema.NbExt(); ++anExt)
          {
            if (anExtrema.SquareDistance(anExt) < anExtrema.SquareDistance(aBest))
            {
              aBest = anExt;
            }
          }
          double aFoundU = 0.0, aFoundV = 0.0;
          anExtrema.Point(aBest).Parameter(aFoundU, aFoundV);
          EXPECT_NEAR(aFoundU, aU, 1.0e-10);
          EXPECT_NEAR(aFoundV, aV, 1.0e-10);
        }
      }
    }
  }
}

//=================================================================================================

TEST(Extrema_GenExtPSTest, OverlappingSurface_FindsEachParameterOfThePoint)
{
  // Sides of a unit square, first side is passed again at end.
  const std::array<gp_Pnt2d, 6> aCorners = {gp_Pnt2d(0.0, 0.0),
                                            gp_Pnt2d(1.0, 0.0),
                                            gp_Pnt2d(1.0, 1.0),
                                            gp_Pnt2d(0.0, 1.0),
                                            gp_Pnt2d(0.0, 0.0),
                                            gp_Pnt2d(1.0, 0.0)};
  NCollection_Array2<gp_Pnt>    aPoles(1, 6, 1, 2);
  NCollection_Array1<double>    aUKnots(1, 6), aVKnots(1, 2);
  NCollection_Array1<int>       aUMults(1, 6), aVMults(1, 2);
  for (size_t aCorner = 0; aCorner < aCorners.size(); ++aCorner)
  {
    for (size_t aV = 0; aV < 2; ++aV)
    {
      aPoles.ChangeAt(aCorner, aV) =
        gp_Pnt(aCorners[aCorner].X(), aCorners[aCorner].Y(), static_cast<double>(aV));
    }
    aUKnots.ChangeAt(aCorner) = static_cast<double>(aCorner);
    aUMults.ChangeAt(aCorner) = aCorner == 0 || aCorner == 5 ? 2 : 1;
  }
  aVKnots.ChangeAt(0) = 0.0;
  aVKnots.ChangeAt(1) = 1.0;
  aVMults.Init(2);
  const GeomAdaptor_Surface anAdaptor(
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1));

  const Extrema_GenExtPS anExtrema(gp_Pnt(0.3, -0.1, 0.4),
                                   anAdaptor,
                                   20,
                                   20,
                                   Precision::PConfusion(),
                                   Precision::PConfusion(),
                                   Extrema_ExtFlag_MIN);
  ASSERT_TRUE(anExtrema.IsDone());
  int aNbFirst = 0, aNbLast = 0;
  for (int anExt = 1; anExt <= anExtrema.NbExt(); ++anExt)
  {
    if (std::abs(anExtrema.SquareDistance(anExt) - 0.01) > 1.0e-12)
    {
      continue;
    }
    double aU = 0.0, aV = 0.0;
    anExtrema.Point(anExt).Parameter(aU, aV);
    EXPECT_NEAR(aV, 0.4, 1.0e-10);
    aNbFirst += std::abs(aU - 0.3) < 1.0e-10 ? 1 : 0;
    aNbLast += std::abs(aU - 4.3) < 1.0e-10 ? 1 : 0;
  }
  EXPECT_EQ(aNbFirst, 1);
  EXPECT_EQ(aNbLast, 1);
}
