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

#include <GeomLib_PolyFunc.hxx>
#include <NCollection_Array1.hxx>

#include <gtest/gtest.h>

TEST(GeomLib_PolyFuncTest, Values_Cubic_GivesDerivativeOfPolynomial)
{
  // p(x) = 5 - x + 2 x^2 + 3 x^3
  constexpr double                 aCoefficients[] = {5.0, -1.0, 2.0, 3.0};
  const NCollection_Array1<double> anArray(aCoefficients[0], 1, 4);
  GeomLib_PolyFunc                 aFunction(anArray);
  double                           aValue = 0.0, aDerivative = 0.0;
  ASSERT_TRUE(aFunction.Values(2.0, aValue, aDerivative));
  EXPECT_NEAR(aValue, -1.0 + 8.0 + 36.0, 1.0e-13);
  EXPECT_NEAR(aDerivative, 4.0 + 36.0, 1.0e-13);
}
