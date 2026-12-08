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

#include <GeomFill_Generator.hxx>
#include <GeomConvert.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_Circle.hxx>
#include <gp_Ax2.hxx>

#include <gtest/gtest.h>

#include <initializer_list>

//==================================================================================================

TEST(GeomFill_ProfilerTest, UnchangedSectionPeriodicityControl)
{
  for (const bool isPeriodic : {false, true})
  {
    GeomFill_Generator aGenerator;
    for (const double aRadius : {2., 3.})
    {
      const occ::handle<Geom_BSplineCurve> aCurve =
        GeomConvert::CurveToBSplineCurve(new Geom_Circle(gp_Ax2(), aRadius));
      if (!isPeriodic)
      {
        aCurve->SetNotPeriodic();
        aCurve->Segment(aCurve->FirstParameter(), aCurve->LastParameter(), 0);
      }
      aGenerator.AddCurve(aCurve);
    }
    aGenerator.Perform(0);
    const occ::handle<Geom_BSplineSurface> aSurface =
      occ::down_cast<Geom_BSplineSurface>(aGenerator.Surface());
    ASSERT_FALSE(aSurface.IsNull());
    EXPECT_EQ(aSurface->IsUPeriodic(), isPeriodic);
  }
}

//==================================================================================================

TEST(GeomFill_ProfilerTest, CurrentPreparedRowsDetermineGeneratorPeriodicity)
{
  for (const bool isPeriodic : {false, true})
  {
    GeomFill_Generator aGenerator;
    for (const double aRadius : {2., 3.})
    {
      const occ::handle<Geom_BSplineCurve> aCurve =
        GeomConvert::CurveToBSplineCurve(new Geom_Circle(gp_Ax2(), aRadius));
      ASSERT_TRUE(aCurve->IsPeriodic());
      if (isPeriodic)
      {
        aCurve->SetNotPeriodic();
      }
      aGenerator.AddCurve(aCurve);
    }
    for (const int anIndex : {1, 2})
    {
      const occ::handle<Geom_BSplineCurve> aPrepared =
        occ::down_cast<Geom_BSplineCurve>(aGenerator.Curve(anIndex));
      if (isPeriodic)
      {
        aPrepared->SetPeriodic();
      }
      else
      {
        aPrepared->SetNotPeriodic();
        aPrepared->Segment(aPrepared->FirstParameter(), aPrepared->LastParameter(), 0);
      }
    }
    aGenerator.Perform(0);
    const occ::handle<Geom_BSplineSurface> aSurface =
      occ::down_cast<Geom_BSplineSurface>(aGenerator.Surface());
    ASSERT_FALSE(aSurface.IsNull());
    EXPECT_EQ(aGenerator.IsPeriodic(), isPeriodic);
    EXPECT_EQ(aSurface->IsUPeriodic(), isPeriodic);
    EXPECT_TRUE(aSurface->IsUClosed());
  }
}
