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

#include <Extrema_ExtPS.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_SurfaceOfRevolution.hxx>
#include <Precision.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

TEST(Extrema_ExtPRevSTest, EllipseArc_NearestPointOnBound_IsFound)
{
  // Nearest point of arc is its end (4.433, 0, 1). Arc contains no minimum of full ellipse.
  const gp_Ax2 aPosition(gp_Pnt(4.0, 0.0, 0.0), gp_Dir(0.0, -1.0, 0.0), gp_Dir(0.0, 0.0, 1.0));
  const occ::handle<Geom_Ellipse>             anEllipse = new Geom_Ellipse(aPosition, 2.0, 0.5);
  const occ::handle<Geom_SurfaceOfRevolution> aSurface =
    new Geom_SurfaceOfRevolution(anEllipse, gp_Ax1());
  const double              aVFirst = 2.0 * M_PI / 3.0;
  const double              aVLast  = 5.0 * M_PI / 3.0;
  const GeomAdaptor_Surface anAdaptor(aSurface, 0.0, 2.0 * M_PI, aVFirst, aVLast);
  const gp_Pnt              aPoint(2.5, 0.0, 1.0);

  const Extrema_ExtPS anExtrema(aPoint, anAdaptor, 1.0e-10, 1.0e-10);
  ASSERT_TRUE(anExtrema.IsDone());
  ASSERT_GT(anExtrema.NbExt(), 0);

  double aSqDistance = Precision::Infinite();
  for (int anIndex = 1; anIndex <= anExtrema.NbExt(); ++anIndex)
  {
    aSqDistance = std::min(aSqDistance, anExtrema.SquareDistance(anIndex));
  }
  EXPECT_NEAR(std::sqrt(aSqDistance),
              aPoint.Distance(anEllipse->EvalD0(aVLast)),
              Precision::Confusion());
}
