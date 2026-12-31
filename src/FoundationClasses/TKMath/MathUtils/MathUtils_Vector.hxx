// Copyright (c) 1997-1999 Matra Datavision
// Copyright (c) 1999-2014 OPEN CASCADE SAS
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

#ifndef _MathUtils_Vector_HeaderFile
#define _MathUtils_Vector_HeaderFile

#include <MathUtils_VectorBase.hxx>

#include <cmath>
#include <optional>

//! Vector of double values, see MathUtils_VectorBase.
using MathUtils_Vector = MathUtils_VectorBase<double>;

namespace MathUtils
{

//! Dot product with a compensated sum.
//! @param theA first vector
//! @param theB second vector of same size
//! @return no value if sizes differ or an element is not finite
inline std::optional<double> DotProduct(const MathUtils_Vector& theA, const MathUtils_Vector& theB)
{
  if (theA.Size() != theB.Size())
  {
    return std::nullopt;
  }
  long double aSum        = 0.0L;
  long double aCorrection = 0.0L;
  for (size_t i = 0; i < theA.Size(); ++i)
  {
    const double anA = theA.At(i);
    const double aB  = theB.At(i);
    if (!std::isfinite(anA) || !std::isfinite(aB))
    {
      return std::nullopt;
    }
    const long double aProduct = static_cast<long double>(anA) * static_cast<long double>(aB);
    const long double aNewSum  = aSum + aProduct;
    aCorrection += std::abs(aSum) >= std::abs(aProduct) ? (aSum - aNewSum) + aProduct
                                                        : (aProduct - aNewSum) + aSum;
    aSum = aNewSum;
  }
  return static_cast<double>(aSum + aCorrection);
}

} // namespace MathUtils

#endif
