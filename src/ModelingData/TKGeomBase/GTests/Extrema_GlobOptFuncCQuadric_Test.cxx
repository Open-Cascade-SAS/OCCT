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

#include <Extrema_GlobOptFuncCQuadric.hxx>
#include <Geom_BezierSurface.hxx>
#include <Geom_Line.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <MathUtils_Vector.hxx>
#include <NCollection_Array2.hxx>

#include <gtest/gtest.h>

TEST(Extrema_GlobOptFuncCQuadricTest, QuadricParameters_UnsupportedSurface_ReturnsFirstParameters)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  for (int i = 0; i < 2; ++i)
  {
    for (int j = 0; j < 2; ++j)
    {
      aPoles.ChangeAt(i, j) = gp_Pnt(i, j, 0.0);
    }
  }
  const GeomAdaptor_Surface   aSurface(new Geom_BezierSurface(aPoles));
  const GeomAdaptor_Curve     aCurve(new Geom_Line(gp_Pnt(0.0, 0.0, 1.0), gp_Dir(1.0, 0.0, 0.0)),
                                 0.0,
                                 1.0);
  Extrema_GlobOptFuncCQuadric aFunction(&aCurve);
  aFunction.LoadQuad(&aSurface, 0.1, 0.9, 0.2, 0.8);

  MathUtils_Vector aCurveParameter(1, 1), aParameters(1, 2);
  aCurveParameter(1) = 0.5;
  aFunction.QuadricParameters(aCurveParameter, aParameters);
  EXPECT_DOUBLE_EQ(aParameters(1), 0.1);
  EXPECT_DOUBLE_EQ(aParameters(2), 0.2);
}
