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

#include <Geom_BSplineCurve.hxx>
#include <Geom_Line.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomFill_GuideTrihedronPlan.hxx>
#include <GeomFill_LocationGuide.hxx>
#include <GeomFill_UniformSection.hxx>
#include <gp_Lin.hxx>
#include <gp_Mat.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

// Guide ends before last section; contact comes from previous section.
TEST(GeomFill_LocationGuideTest, Set_GuideEndsBeforeLastSection_ContactIsOnGuide)
{
  const gp_Lin aGuideLine(gp_Pnt(2.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0));

  NCollection_Array1<gp_Pnt> aPoles(1, 2);
  aPoles(1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2) = gp_Pnt(3.0, 0.0, 0.0);
  NCollection_Array1<double> aKnots(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(2);
  const occ::handle<GeomFill_SectionLaw> aSection =
    new GeomFill_UniformSection(new Geom_BSplineCurve(aPoles, aKnots, aMults, 1), 0.0, 1.0);

  const occ::handle<GeomAdaptor_Curve> aSpine =
    new GeomAdaptor_Curve(new Geom_Line(gp::Origin(), gp::DZ()), 0.0, 10.0);

  for (const double aGuideEnd : {9.0, 9.2, 9.4, 9.5, 9.95})
  {
    SCOPED_TRACE(aGuideEnd);
    const occ::handle<GeomAdaptor_Curve> aGuide =
      new GeomAdaptor_Curve(new Geom_Line(aGuideLine), 0.0, aGuideEnd);
    GeomFill_LocationGuide aLocation(new GeomFill_GuideTrihedronPlan(aGuide));
    aLocation.SetCurve(aSpine);
    double aLastAngle = 0.0;
    aLocation.Set(aSection, true, 0.0, 1.0, 0.0, aLastAngle);
    ASSERT_EQ(aLocation.ErrorStatus(), GeomFill_PipeOk);

    for (int i = 0; i <= 20; ++i)
    {
      gp_Mat aMatrix;
      gp_Vec aTranslation;
      ASSERT_TRUE(aLocation.D0(0.5 * i, aMatrix, aTranslation));
      const gp_Lin aPlacedSection(gp_Pnt(aTranslation.XYZ()), gp_Dir(aMatrix.Column(1)));
      EXPECT_NEAR(aPlacedSection.Distance(aGuideLine), 0.0, 1.0e-7);
    }
  }
}
