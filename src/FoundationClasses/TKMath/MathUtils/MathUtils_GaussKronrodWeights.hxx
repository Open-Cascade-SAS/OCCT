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

#ifndef _MathUtils_GaussKronrodWeights_HeaderFile
#define _MathUtils_GaussKronrodWeights_HeaderFile

//! @file MathUtils_GaussKronrodWeights.hxx
//! Points and weights of Gauss-Kronrod rules.

#include <Standard_Macro.hxx>
#include <MathUtils_Gauss.hxx>
#include <MathUtils_Vector.hxx>

namespace MathUtils
{

//! Largest number of points of tabulated Kronrod rules.
inline constexpr size_t THE_KRONROD_TABLE_MAX_NB_POINTS = 61;

//! Tabulated Kronrod rule, odd indices are Gauss points; empty for an unsupported size.
Standard_EXPORT QuadratureHalfRule GetKronrodHalfRule(size_t theNbKronrod);

//! Gauss-Kronrod points (ascending) and weights; odd zero-based indices are Gauss points.
//! @param[in] theNbKronrod number of Kronrod points, 2n+1 with n >= 1
//! @param[out] thePoints points array of size theNbKronrod
//! @param[out] theWeights weights array of size theNbKronrod
//! @return true if successful
Standard_EXPORT bool GetKronrodPointsAndWeights(size_t            theNbKronrod,
                                                MathUtils_Vector& thePoints,
                                                MathUtils_Vector& theWeights);

//! Computes a Gauss-Kronrod rule by algorithm of D. Laurie, without table.
//! @param[in] theNbGauss number n of points of embedded Gauss rule (>= 1)
//! @param[out] thePoints points array of size 2n+1, ascending on [-1, 1]
//! @param[out] theWeights weights array of size 2n+1
//! @return false for invalid arguments or if eigenvalue iteration failed
Standard_EXPORT bool ComputeKronrodPointsAndWeights(size_t            theNbGauss,
                                                    MathUtils_Vector& thePoints,
                                                    MathUtils_Vector& theWeights);

} // namespace MathUtils

#endif // _MathUtils_GaussKronrodWeights_HeaderFile
