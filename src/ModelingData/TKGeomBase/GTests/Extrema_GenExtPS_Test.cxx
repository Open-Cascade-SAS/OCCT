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

#include <Adaptor3d_Surface.hxx>
#include <Extrema_ExtAlgo.hxx>
#include <Extrema_ExtFlag.hxx>
#include <Extrema_GenExtPS.hxx>
#include <Extrema_POnSurf.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <Geom_Surface.hxx>
#include <NCollection_FlatMap.hxx>
#include <Precision.hxx>
#include <Standard_OutOfRange.hxx>
#include <limits>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>
#include <gtest/gtest.h>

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
