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

#ifndef _MathInteg_Multiple_HeaderFile
#define _MathInteg_Multiple_HeaderFile

#include <MathInteg_Utils.hxx>
#include <MathUtils_Gauss.hxx>
#include <MathUtils_Vector.hxx>

#include <NCollection_Array1.hxx>
#include <NCollection_LocalArray.hxx>

#include <cmath>
#include <limits>

namespace MathInteg
{
using MathUtils::IntegResult;
using MathUtils::QuadratureHalfRule;
using MathUtils::Status;

//! Gauss-Legendre integration of a multi-variable function.
//!
//! Computes the N-dimensional integral using tensor product of 1D
//! Gauss-Legendre quadrature:
//! I = integral_{Lower}^{Upper} F(x1,...,xN) dx1...dxN
//!
//! @tparam Func function type with bool Value(const MathUtils_Vector&, double&)
//! @param theFunc N-dimensional function to integrate
//! @param theNVars number of variables
//! @param theLower lower bounds for each variable
//! @param theUpper upper bounds for each variable
//! @param theOrders number of Gauss points for each variable, 1 to THE_GAUSS_MAX_ORDER
//! @return IntegResult containing the integral value
template <typename Func>
IntegResult GaussMultiple(Func&                             theFunc,
                          size_t                            theNVars,
                          const MathUtils_Vector&           theLower,
                          const MathUtils_Vector&           theUpper,
                          const NCollection_Array1<size_t>& theOrders)
{
  IntegResult aResult;

  if (theNVars == 0 || theLower.Size() != theNVars || theUpper.Size() != theNVars
      || theOrders.Size() != theNVars)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  size_t                                        aNbEvaluations = 1;
  bool                                          hasZeroWidth   = false;
  NCollection_LocalArray<QuadratureHalfRule, 8> aRules(theNVars);
  for (size_t i = 0; i < theNVars; ++i)
  {
    const double aLower  = theLower.At(i);
    const double anUpper = theUpper.At(i);
    const size_t anOrder = theOrders.At(i);
    aRules[i]            = MathUtils::GetGaussHalfRule(anOrder);
    if (!std::isfinite(aLower) || !std::isfinite(anUpper) || !std::isfinite(anUpper - aLower)
        || aRules[i].NbValues() == 0
        || aNbEvaluations > std::numeric_limits<size_t>::max() / anOrder)
    {
      aResult.Status = Status::InvalidInput;
      return aResult;
    }
    hasZeroWidth = hasZeroWidth || aLower == anUpper;
    aNbEvaluations *= anOrder;
  }

  if (hasZeroWidth)
  {
    aResult.Status = Status::OK;
    aResult.Value  = 0.0;
    return aResult;
  }

  MathUtils_Vector aXm(theNVars);
  MathUtils_Vector aXr(theNVars);
  for (size_t i = 0; i < theNVars; ++i)
  {
    aXr.ChangeAt(i) = 0.5 * (theUpper.At(i) - theLower.At(i));
    aXm.ChangeAt(i) = theLower.At(i) + aXr.At(i);
  }

  double                            aVal = 0.0;
  MathUtils_Vector                  aX(theNVars);
  NCollection_LocalArray<size_t, 8> anIndices(theNVars);
  std::fill_n(&anIndices[0], theNVars, size_t{0});

  for (size_t anEval = 0; anEval < aNbEvaluations; ++anEval)
  {
    double aWeight = 1.0;
    for (size_t j = 0; j < theNVars; ++j)
    {
      aX.ChangeAt(j) = aXm.At(j) + aXr.At(j) * aRules[j].Point(anIndices[j], theOrders.At(j));
      aWeight *= aRules[j].Weight(anIndices[j], theOrders.At(j));
    }

    double aFunctionValue = 0.0;
    ++aResult.NbPoints;
    if (!theFunc.Value(aX, aFunctionValue))
    {
      aResult.Status = Status::CallbackError;
      return aResult;
    }
    if (!std::isfinite(aFunctionValue))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
    aVal += aWeight * aFunctionValue;
    if (!std::isfinite(aVal))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }

    for (size_t j = theNVars; j-- > 0;)
    {
      if (++anIndices[j] < theOrders.At(j))
      {
        break;
      }
      anIndices[j] = 0;
    }
  }

  for (size_t i = 0; i < theNVars; ++i)
  {
    aVal *= aXr.At(i);
    if (!std::isfinite(aVal))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
  }

  aResult.Value        = aVal;
  aResult.Status       = Status::OK;
  aResult.NbIterations = 1;
  return aResult;
}

} // namespace MathInteg

#endif // _MathInteg_Multiple_HeaderFile
