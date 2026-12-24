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

#ifndef _MathInteg_Set_HeaderFile
#define _MathInteg_Set_HeaderFile

#include <MathInteg_Utils.hxx>
#include <MathUtils_Vector.hxx>
#include <MathUtils_Gauss.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <type_traits>
#include <utility>

namespace MathInteg
{
using MathUtils::QuadratureHalfRule;
using MathUtils::Status;

//! Result for vector function integration.
//! Assignment requires results of equal dimensions.
struct SetResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Vector> Values;       //!< Integral of each component
  size_t                          NbPoints = 0; //!< Number of callback evaluations

  bool IsDone() const { return Status == MathUtils::Status::OK; }

  explicit operator bool() const { return IsDone(); }
};

//! Gauss-Legendre integration of a vector-valued function.
//!
//! Integrates F: R -> R^N over interval [Lower, Upper]:
//! Result[i] = integral_{Lower}^{Upper} F_i(x) dx
//!
//! Uses Gauss-Legendre quadrature applied to each component.
//!
//! Function gets a vector with one element.
//!
//! @tparam Func function type with:
//!   - integral NbEquations() - positive number of output components
//!   - bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
//! @param theFunc vector-valued function to integrate
//! @param theLower lower bound
//! @param theUpper upper bound
//! @param theOrder integration order (values above 61 are clamped)
//! @return SetResult containing vector of integrals
template <typename Func>
SetResult GaussSet(Func& theFunc, double theLower, double theUpper, size_t theOrder)
{
  SetResult aResult;

  if (!std::isfinite(theLower) || !std::isfinite(theUpper) || !std::isfinite(theUpper - theLower)
      || theOrder == 0)
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  using NbEquationsType = decltype(theFunc.NbEquations());
  static_assert(std::is_integral_v<NbEquationsType>, "NbEquations() must return an integral type");
  const NbEquationsType aNbEquaValue = theFunc.NbEquations();
  if (!(aNbEquaValue > 0))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  const size_t aNbEqua = static_cast<size_t>(aNbEquaValue);

  if (theLower == theUpper)
  {
    aResult.Values = MathUtils_Vector(aNbEqua, 0.0);
    aResult.Status = Status::OK;
    return aResult;
  }

  theOrder = std::min(theOrder, THE_GAUSS_MAX_ORDER);

  // Rule exists for every order up to THE_GAUSS_MAX_ORDER.
  const QuadratureHalfRule aRule = MathUtils::GetGaussHalfRule(theOrder);

  const double aXr = 0.5 * (theUpper - theLower);
  const double aXm = theLower + aXr;

  MathUtils_Vector aVal(aNbEqua, 0.0);
  MathUtils_Vector aTval(size_t{1});
  MathUtils_Vector aFVal1(aNbEqua);
  MathUtils_Vector aFVal2(aNbEqua);

  const size_t aInd  = theOrder / 2;
  const size_t aInd1 = (theOrder + 1) / 2;

  // Handle odd order case (middle point)
  if (aInd1 > aInd)
  {
    aTval.ChangeAt(0) = aXm;
    aVal.Init(0.0);
    ++aResult.NbPoints;
    if (!theFunc.Value(aTval, aVal))
    {
      aResult.Status = Status::CallbackError;
      return aResult;
    }
    for (size_t j = 0; j < aNbEqua; ++j)
    {
      if (!std::isfinite(aVal.At(j)))
      {
        aResult.Status = Status::NumericalError;
        return aResult;
      }
      aVal.ChangeAt(j) *= aRule.HalfWeight(aInd1 - 1);
    }
  }

  // Symmetric Gauss quadrature
  for (size_t i = 0; i < aInd; ++i)
  {
    aTval.ChangeAt(0) = aXm - aXr * aRule.HalfPoint(i);
    aFVal1.Init(0.0);
    ++aResult.NbPoints;
    if (!theFunc.Value(aTval, aFVal1))
    {
      aResult.Status = Status::CallbackError;
      return aResult;
    }

    aTval.ChangeAt(0) = aXm + aXr * aRule.HalfPoint(i);
    aFVal2.Init(0.0);
    ++aResult.NbPoints;
    if (!theFunc.Value(aTval, aFVal2))
    {
      aResult.Status = Status::CallbackError;
      return aResult;
    }

    for (size_t j = 0; j < aNbEqua; ++j)
    {
      if (!std::isfinite(aFVal1.At(j)) || !std::isfinite(aFVal2.At(j)))
      {
        aResult.Status = Status::NumericalError;
        return aResult;
      }
      aVal.ChangeAt(j) += (aFVal1.At(j) + aFVal2.At(j)) * aRule.HalfWeight(i);
      if (!std::isfinite(aVal.At(j)))
      {
        aResult.Status = Status::NumericalError;
        return aResult;
      }
    }
  }

  for (size_t j = 0; j < aNbEqua; ++j)
  {
    aVal.ChangeAt(j) *= aXr;
    if (!std::isfinite(aVal.At(j)))
    {
      aResult.Status = Status::NumericalError;
      return aResult;
    }
  }

  aResult.Values = std::move(aVal);
  aResult.Status = Status::OK;
  return aResult;
}

} // namespace MathInteg

#endif // _MathInteg_Set_HeaderFile
