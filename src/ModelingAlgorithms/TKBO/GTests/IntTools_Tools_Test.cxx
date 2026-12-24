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

#include <IntTools_Tools.hxx>

#include <Geom2d_Line.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <GeomLib_CheckCurveOnSurface.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Adaptor3d_CurveOnSurface.hxx>
#include <NCollection_HArray1.hxx>
#include <Precision.hxx>
#include <gp_Ax3.hxx>

#include <gtest/gtest.h>

//==================================================================================================

// Distance measured after trimming must stay within the tolerance of the whole curve.
TEST(IntTools_ToolsTest, ComputeTolerance_LargeCoordinates_CoversTrimmedCurve)
{
  constexpr int    aNbPoints = 81;
  constexpr double aLast     = 2.0;

  const occ::handle<Geom2d_Line> aPCurve = new Geom2d_Line(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 1.0));
  const occ::handle<NCollection_HArray1<gp_Pnt>> aPoints =
    new NCollection_HArray1<gp_Pnt>(1, aNbPoints);
  const occ::handle<NCollection_HArray1<double>> aParameters =
    new NCollection_HArray1<double>(1, aNbPoints);

  int aNbExceeded = 0;
  for (int aPosition = 0; aPosition < 40; ++aPosition)
  {
    const gp_Ax3 anAxis(
      gp_Pnt(-30481.1 + 17.3 * aPosition, 52754.4 - 11.9 * aPosition, 36859.4 + 3.7 * aPosition),
      gp_Dir(1.0 + 0.1 * aPosition, 2.0, 3.0));
    const occ::handle<Geom_CylindricalSurface> aSurface = new Geom_CylindricalSurface(anAxis, 10.0);
    for (int anIndex = 0; anIndex < aNbPoints; ++anIndex)
    {
      const double   aParameter      = aLast * anIndex / (aNbPoints - 1);
      const gp_Pnt2d aUV             = aPCurve->EvalD0(aParameter);
      aParameters->ChangeAt(anIndex) = aParameter;
      aPoints->ChangeAt(anIndex)     = aSurface->EvalD0(aUV.X(), aUV.Y());
    }
    GeomAPI_Interpolate anInterpolation(aPoints, aParameters, false, Precision::Confusion());
    anInterpolation.Perform();
    ASSERT_TRUE(anInterpolation.IsDone());
    const occ::handle<Geom_BSplineCurve> aCurve = anInterpolation.Curve();

    double aTolerance    = 0.0;
    double aMaxParameter = 0.0;
    ASSERT_TRUE(IntTools_Tools::ComputeTolerance(aCurve,
                                                 aPCurve,
                                                 aSurface,
                                                 0.0,
                                                 aLast,
                                                 aTolerance,
                                                 aMaxParameter));
    EXPECT_LT(aTolerance, Precision::Confusion());

    for (int aTrim = 1; aTrim <= 20; ++aTrim)
    {
      const double                                aTrimmed = aLast - 1.0e-5 * aTrim;
      const occ::handle<Adaptor3d_CurveOnSurface> aCurveOnSurface =
        new Adaptor3d_CurveOnSurface(new Geom2dAdaptor_Curve(aPCurve, 0.0, aTrimmed),
                                     new GeomAdaptor_Surface(aSurface));
      GeomLib_CheckCurveOnSurface aChecker(new GeomAdaptor_Curve(aCurve, 0.0, aTrimmed));
      aChecker.Perform(aCurveOnSurface);
      ASSERT_TRUE(aChecker.IsDone());
      aNbExceeded += aChecker.MaxDistance() > aTolerance ? 1 : 0;
    }
  }
  EXPECT_EQ(aNbExceeded, 0);
}
