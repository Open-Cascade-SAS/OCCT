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

#ifndef _MathUtils_Finite_HeaderFile
#define _MathUtils_Finite_HeaderFile

#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>

#include <cmath>

namespace MathUtils
{

//! Returns true if every element of vector is finite. An empty vector gives true.
inline bool IsFinite(const MathUtils_Vector& theVector)
{
  for (size_t i = 0; i < theVector.Size(); ++i)
  {
    if (!std::isfinite(theVector.At(i)))
    {
      return false;
    }
  }
  return true;
}

//! Returns true if every element of matrix is finite.
inline bool IsFinite(const MathUtils_Matrix& theMatrix)
{
  for (size_t i = 0; i < theMatrix.RowSize(); ++i)
  {
    for (size_t j = 0; j < theMatrix.ColSize(); ++j)
    {
      if (!std::isfinite(theMatrix.At(i, j)))
      {
        return false;
      }
    }
  }
  return true;
}

} // namespace MathUtils

#endif // _MathUtils_Finite_HeaderFile
