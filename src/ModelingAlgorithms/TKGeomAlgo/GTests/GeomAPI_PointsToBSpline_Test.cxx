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

#include <GeomAPI_ProjectPointOnCurve.hxx>
#include <algorithm>
#include <cmath>
#include <GeomAPI_PointsToBSpline.hxx>
#include <Geom_BSplineCurve.hxx>

#include <GeomAbs_Shape.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

TEST(GeomAPI_PointsToBSpline_Test, DegenerateExplicitParametersResetDoneState)
{
  NCollection_Array1<gp_Pnt> aPoints(1, 3);
  aPoints(1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoints(2) = gp_Pnt(1.0, 0.5, 0.0);
  aPoints(3) = gp_Pnt(2.0, 0.0, 0.0);

  NCollection_Array1<double> aParameters(1, 3);
  aParameters(1) = 2.0;
  aParameters(2) = 2.0;
  aParameters(3) = 2.0;

  GeomAPI_PointsToBSpline anApprox(aPoints, 3, 5, GeomAbs_C2, Precision::Confusion());
  ASSERT_TRUE(anApprox.IsDone());

  EXPECT_NO_THROW(anApprox.Init(aPoints, aParameters, 3, 5, GeomAbs_C2, Precision::Confusion()));
  EXPECT_FALSE(anApprox.IsDone());
}

TEST(GeomAPI_PointsToBSpline_Test, Smoothing_LowMaxDegree_RespectsDegreeOrFails)
{
  NCollection_Array1<gp_Pnt> aPoints(1, 9);
  for (int anIndex = 1; anIndex <= 9; ++anIndex)
  {
    const double aT = (anIndex - 1) / 8.0;
    aPoints(anIndex).SetCoord(aT, aT * aT, aT * aT * aT);
  }

  // C1 needs degree 4 in the variational base: the result is built.
  const GeomAPI_PointsToBSpline aC1(aPoints, 1.0, 0.0, 0.0, 4, GeomAbs_C1, 1.0e-3);
  ASSERT_TRUE(aC1.IsDone());
  EXPECT_LE(aC1.Curve()->Degree(), 4);

  // C2 needs degree 6: degree 5 is rejected without an exception.
  const GeomAPI_PointsToBSpline aC2(aPoints, 1.0, 0.0, 0.0, 5, GeomAbs_C2, 1.0e-3);
  EXPECT_FALSE(aC2.IsDone());
}

namespace
{
//==================================================================================================

void checkOptimizedFit3d(const Approx_ParametrizationType theParType,
                         const int                        theDegMax,
                         const double                     theTolerance,
                         const int                        theMaxNbPoles)
{
  NCollection_Array1<gp_Pnt> aPoints(1, 41);
  for (int anIndex = 1; anIndex <= aPoints.Length(); ++anIndex)
  {
    const double aRatio = double(anIndex - 1) / (aPoints.Length() - 1);
    const double aT     = 9.0 * aRatio * (0.5 + 0.5 * aRatio);
    aPoints(anIndex)    = gp_Pnt(aT, 2.0 * std::sin(aT), std::cos(0.5 * aT));
  }

  GeomAPI_PointsToBSpline aBuilder(aPoints, theParType, 3, theDegMax, GeomAbs_C2, theTolerance);
  ASSERT_TRUE(aBuilder.IsDone());
  const occ::handle<Geom_BSplineCurve>& aCurve = aBuilder.Curve();

  double aMaxDistance = 0.0;
  for (int anIndex = 2; anIndex < aPoints.Length(); ++anIndex)
  {
    GeomAPI_ProjectPointOnCurve aProjector(aPoints(anIndex), aCurve);
    ASSERT_GT(aProjector.NbPoints(), 0);
    aMaxDistance = std::max(aMaxDistance, aProjector.LowerDistance());
  }
  EXPECT_LE(aMaxDistance, theTolerance);
  EXPECT_LE(aCurve->Value(aCurve->FirstParameter()).Distance(aPoints.First()), 1.e-9);
  EXPECT_LE(aCurve->Value(aCurve->LastParameter()).Distance(aPoints.Last()), 1.e-9);

  // Pole count checks that parameter optimization converges.
  EXPECT_LE(aCurve->NbPoles(), theMaxNbPoles);
}
} // namespace

//==================================================================================================

TEST(GeomAPI_PointsToBSpline_Test, ParameterOptimization_ChordLength_MeetsTolerance)
{
  checkOptimizedFit3d(Approx_ChordLength, 8, 2.e-3, 21);
}

//==================================================================================================

TEST(GeomAPI_PointsToBSpline_Test, ParameterOptimization_Centripetal_MeetsTolerance)
{
  checkOptimizedFit3d(Approx_Centripetal, 6, 5.e-3, 19);
}

//==================================================================================================

TEST(GeomAPI_PointsToBSpline_Test, ParameterOptimization_IsoParametric_MeetsTolerance)
{
  checkOptimizedFit3d(Approx_IsoParametric, 8, 1.e-2, 9);
}
