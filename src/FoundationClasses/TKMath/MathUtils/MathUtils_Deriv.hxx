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

#ifndef _MathUtils_Deriv_HeaderFile
#define _MathUtils_Deriv_HeaderFile

#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Finite.hxx>
#include <MathUtils_FunctorScalar.hxx>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

namespace MathUtils
{

// Steps of central differences, near eps^(1/3) and eps^(1/4).
inline constexpr double THE_FIRST_DERIVATIVE_STEP  = 6.0e-6;
inline constexpr double THE_SECOND_DERIVATIVE_STEP = 1.2e-4;
//! Step of one-sided difference, near eps^(1/2).
inline constexpr double THE_FORWARD_DERIVATIVE_STEP = 1.5e-8;

namespace Utils
{
//! theX + theStep, moved to neighbor number if step is lost in rounding.
//! @return no value for a zero step or if a number is not finite
inline std::optional<double> Perturbed(const double theX, const double theStep)
{
  if (!std::isfinite(theX) || !std::isfinite(theStep) || theStep == 0.0)
  {
    return std::nullopt;
  }
  double aMoved = theX + theStep;
  if (aMoved == theX)
  {
    aMoved = std::nextafter(theX, std::copysign(std::numeric_limits<double>::infinity(), theStep));
  }
  if (!std::isfinite(aMoved))
  {
    return std::nullopt;
  }
  return aMoved;
}

//! theX -/+ theStep, moved to neighbor numbers if step is lost in rounding.
//! @return no value for a step that is not positive or if points are not finite
inline std::optional<std::pair<double, double>> Perturbations(const double theX,
                                                              const double theStep)
{
  const std::optional<double> aMinus = Perturbed(theX, -theStep);
  const std::optional<double> aPlus  = Perturbed(theX, theStep);
  if (!(theStep > 0.0) || !aMinus || !aPlus)
  {
    return std::nullopt;
  }
  return std::make_pair(*aMinus, *aPlus);
}
} // namespace Utils

//! First derivative by central difference (f(x+h) - f(x-h)) / (2h), h = theStep * max(1, |x|).
//! @tparam Function type with Value(double, double&) method
//! @param theFunc function to differentiate
//! @param theX point of evaluation
//! @param theStep step relative to max(1, |theX|)
//! @return no value if function cannot be evaluated or result is not finite
template <typename Function>
std::optional<double> CentralDifference(Function& theFunc,
                                        double    theX,
                                        double    theStep = THE_FIRST_DERIVATIVE_STEP)
{
  const std::optional<std::pair<double, double>> aPoints =
    Utils::Perturbations(theX, theStep * std::max(1.0, std::abs(theX)));
  if (!aPoints)
  {
    return std::nullopt;
  }
  const auto [aMinus, aPlus] = *aPoints;

  double aFPlus  = 0.0;
  double aFMinus = 0.0;
  if (!theFunc.Value(aPlus, aFPlus) || !std::isfinite(aFPlus) || !theFunc.Value(aMinus, aFMinus)
      || !std::isfinite(aFMinus))
  {
    return std::nullopt;
  }

  const double aDeriv = (aFPlus - aFMinus) / (aPlus - aMinus);
  if (!std::isfinite(aDeriv))
  {
    return std::nullopt;
  }
  return aDeriv;
}

//! First derivative by one-sided difference (f(x+h) - f(x)) / h, h = theStep * max(1, |x|).
//! A negative step evaluates function below theX, for example at an upper bound.
//! @tparam Function type with Value(double, double&) method
//! @param theFunc function to differentiate
//! @param theX point of evaluation
//! @param theFx function value at theX
//! @param theStep signed step relative to max(1, |theX|), not zero
//! @return no value if function cannot be evaluated or result is not finite
template <typename Function>
std::optional<double> ForwardDifference(Function& theFunc,
                                        double    theX,
                                        double    theFx,
                                        double    theStep = THE_FORWARD_DERIVATIVE_STEP)
{
  const std::optional<double> aMoved =
    Utils::Perturbed(theX, theStep * std::max(1.0, std::abs(theX)));
  double aFMoved = 0.0;
  if (!std::isfinite(theFx) || !aMoved || !theFunc.Value(*aMoved, aFMoved)
      || !std::isfinite(aFMoved))
  {
    return std::nullopt;
  }

  const double aDeriv = (aFMoved - theFx) / (*aMoved - theX);
  if (!std::isfinite(aDeriv))
  {
    return std::nullopt;
  }
  return aDeriv;
}

//! Numerical gradient by central differences with step theRelStep * max(1, |x[i]|).
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc function to differentiate
//! @param theX point of evaluation; changed during call and restored at its end
//! @param theGrad gradient; partly written on a failure
//! @param theRelStep step relative to max(1, |x[i]|)
//! @return true if successful
template <typename Function>
bool NumericalGradientAdaptive(Function&         theFunc,
                               MathUtils_Vector& theX,
                               MathUtils_Vector& theGrad,
                               double            theRelStep = THE_FIRST_DERIVATIVE_STEP)
{
  if (theX.Size() != theGrad.Size() || !IsFinite(theX) || !std::isfinite(theRelStep)
      || theRelStep <= 0.0)
  {
    return false;
  }
  for (size_t i = 0; i < theX.Size(); ++i)
  {
    // Function of one variable, others are fixed.
    auto aSection = MakeScalar([&theFunc, &theX, i](double theXi, double& theF) {
      theX.ChangeAt(i) = theXi;
      return theFunc.Value(theX, theF);
    });

    const double                aXi    = theX.At(i);
    const std::optional<double> aDeriv = CentralDifference(aSection, aXi, theRelStep);
    theX.ChangeAt(i)                   = aXi;
    if (!aDeriv)
    {
      return false;
    }
    theGrad.ChangeAt(i) = *aDeriv;
  }

  return true;
}

//! Numerical Jacobian dF[i]/dx[j] by central differences with step theStep * max(1, |x[j]|).
//! @tparam Function type with Value(const MathUtils_Vector&, MathUtils_Vector&) method
//! @param theFunc vector function F: R^n -> R^m
//! @param theX point of evaluation; changed during call and restored at its end
//! @param theJac m x n Jacobian matrix; partly written on a failure
//! @param theStep step relative to max(1, |x[j]|)
//! @return true if successful
template <typename Function>
bool NumericalJacobian(Function&         theFunc,
                       MathUtils_Vector& theX,
                       MathUtils_Matrix& theJac,
                       double            theStep = THE_FIRST_DERIVATIVE_STEP)
{
  if (theJac.ColSize() != theX.Size() || theJac.RowSize() == 0 || !IsFinite(theX)
      || !std::isfinite(theStep) || theStep <= 0.0)
  {
    return false;
  }

  MathUtils_Vector aFPlus(theJac.RowSize());
  MathUtils_Vector aFMinus(theJac.RowSize());
  for (size_t j = 0; j < theX.Size(); ++j)
  {
    const double                                   aXj = theX.At(j);
    const std::optional<std::pair<double, double>> aPoints =
      Utils::Perturbations(aXj, theStep * std::max(1.0, std::abs(aXj)));
    if (!aPoints)
    {
      return false;
    }
    const auto [aMinus, aPlus] = *aPoints;

    const auto anEvaluate = [&theFunc, &theX, j](const double theXj, MathUtils_Vector& theF) {
      theX.ChangeAt(j) = theXj;
      return theFunc.Value(theX, theF) && IsFinite(theF);
    };
    const bool isEvaluated = anEvaluate(aPlus, aFPlus) && anEvaluate(aMinus, aFMinus);
    theX.ChangeAt(j)       = aXj;
    if (!isEvaluated)
    {
      return false;
    }

    for (size_t i = 0; i < theJac.RowSize(); ++i)
    {
      const double aDeriv = (aFPlus.At(i) - aFMinus.At(i)) / (aPlus - aMinus);
      if (!std::isfinite(aDeriv))
      {
        return false;
      }
      theJac.ChangeAt(i, j) = aDeriv;
    }
  }

  return true;
}

//! Numerical Hessian d^2f/dx[i]dx[j] by central differences of function.
//! @tparam Function type with Value(const MathUtils_Vector&, double&) method
//! @param theFunc scalar function f: R^n -> R
//! @param theX point of evaluation; changed during call and restored at its end
//! @param theHess symmetric n x n Hessian matrix; partly written on a failure
//! @param theStep step relative to max(1, |x[i]|)
//! @return true if successful
template <typename Function>
bool NumericalHessian(Function&         theFunc,
                      MathUtils_Vector& theX,
                      MathUtils_Matrix& theHess,
                      double            theStep = THE_SECOND_DERIVATIVE_STEP)
{
  if (theHess.RowSize() != theX.Size() || theHess.ColSize() != theX.Size() || !IsFinite(theX)
      || !std::isfinite(theStep) || theStep <= 0.0)
  {
    return false;
  }

  double aFx = 0.0;
  if (!theFunc.Value(theX, aFx) || !std::isfinite(aFx))
  {
    return false;
  }

  // Diagonal elements: d^2f/dx[i]^2 ~= (f(x+h[i]*e[i]) - 2f(x) + f(x-h[i]*e[i])) / h^2
  for (size_t i = 0; i < theX.Size(); ++i)
  {
    const double                                   aXi = theX.At(i);
    const std::optional<std::pair<double, double>> aPoints =
      Utils::Perturbations(aXi, theStep * std::max(1.0, std::abs(aXi)));
    if (!aPoints)
    {
      return false;
    }
    const auto [aMinus, aPlus] = *aPoints;

    double aFPlus  = 0.0;
    double aFMinus = 0.0;

    theX.ChangeAt(i) = aPlus;
    if (!theFunc.Value(theX, aFPlus) || !std::isfinite(aFPlus))
    {
      theX.ChangeAt(i) = aXi;
      return false;
    }

    theX.ChangeAt(i) = aMinus;
    if (!theFunc.Value(theX, aFMinus) || !std::isfinite(aFMinus))
    {
      theX.ChangeAt(i) = aXi;
      return false;
    }

    theX.ChangeAt(i) = aXi;

    const double aHPlus  = aPlus - aXi;
    const double aHMinus = aXi - aMinus;
    const double aD2 =
      2.0 * ((aFPlus - aFx) / aHPlus - (aFx - aFMinus) / aHMinus) / (aHPlus + aHMinus);
    if (!std::isfinite(aD2))
    {
      return false;
    }
    theHess.ChangeAt(i, i) = aD2;
  }

  // Off-diagonal elements: d^2f/dx[i]dx[j]
  // ~= (f(x+h[i]*e[i]+h[j]*e[j]) - f(x+h[i]*e[i]-h[j]*e[j])
  //    - f(x-h[i]*e[i]+h[j]*e[j]) + f(x-h[i]*e[i]-h[j]*e[j])) / (4h^2)
  for (size_t i = 0; i < theX.Size(); ++i)
  {
    for (size_t j = i + 1; j < theX.Size(); ++j)
    {
      const double                                   aXi = theX.At(i);
      const double                                   aXj = theX.At(j);
      const std::optional<std::pair<double, double>> aPointsI =
        Utils::Perturbations(aXi, theStep * std::max(1.0, std::abs(aXi)));
      const std::optional<std::pair<double, double>> aPointsJ =
        Utils::Perturbations(aXj, theStep * std::max(1.0, std::abs(aXj)));
      if (!aPointsI || !aPointsJ)
      {
        return false;
      }
      const auto [aMinusI, aPlusI] = *aPointsI;
      const auto [aMinusJ, aPlusJ] = *aPointsJ;

      double aFpp = 0.0, aFpm = 0.0, aFmp = 0.0, aFmm = 0.0;

      // f(x + h[i]*e[i] + h[j]*e[j])
      theX.ChangeAt(i) = aPlusI;
      theX.ChangeAt(j) = aPlusJ;
      if (!theFunc.Value(theX, aFpp) || !std::isfinite(aFpp))
      {
        theX.ChangeAt(i) = aXi;
        theX.ChangeAt(j) = aXj;
        return false;
      }

      // f(x + h[i]*e[i] - h[j]*e[j])
      theX.ChangeAt(j) = aMinusJ;
      if (!theFunc.Value(theX, aFpm) || !std::isfinite(aFpm))
      {
        theX.ChangeAt(i) = aXi;
        theX.ChangeAt(j) = aXj;
        return false;
      }

      // f(x - h[i]*e[i] - h[j]*e[j])
      theX.ChangeAt(i) = aMinusI;
      if (!theFunc.Value(theX, aFmm) || !std::isfinite(aFmm))
      {
        theX.ChangeAt(i) = aXi;
        theX.ChangeAt(j) = aXj;
        return false;
      }

      // f(x - h[i]*e[i] + h[j]*e[j])
      theX.ChangeAt(j) = aPlusJ;
      if (!theFunc.Value(theX, aFmp) || !std::isfinite(aFmp))
      {
        theX.ChangeAt(i) = aXi;
        theX.ChangeAt(j) = aXj;
        return false;
      }

      // Restore
      theX.ChangeAt(i) = aXi;
      theX.ChangeAt(j) = aXj;

      const double aHij = (aFpp - aFpm - aFmp + aFmm) / ((aPlusI - aMinusI) * (aPlusJ - aMinusJ));
      if (!std::isfinite(aHij))
      {
        return false;
      }

      // Symmetric
      theHess.ChangeAt(i, j) = aHij;
      theHess.ChangeAt(j, i) = aHij;
    }
  }

  return true;
}

//! Second derivative using central difference.
//! f''(x) ~= (f(x+h) - 2f(x) + f(x-h)) / h^2
//!
//! @tparam Function type with Value(double theX, double& theF) method
//! @param theFunc function to differentiate
//! @param theX point at which to evaluate second derivative
//! @param theFx function value at theX
//! @param theStep step relative to max(1, |theX|)
//! @return no value if function cannot be evaluated or result is not finite
template <typename Function>
std::optional<double> SecondDerivative(Function& theFunc,
                                       double    theX,
                                       double    theFx,
                                       double    theStep = THE_SECOND_DERIVATIVE_STEP)
{
  const std::optional<std::pair<double, double>> aPoints =
    Utils::Perturbations(theX, theStep * std::max(1.0, std::abs(theX)));
  if (!std::isfinite(theFx) || !aPoints)
  {
    return std::nullopt;
  }
  const auto [aMinus, aPlus] = *aPoints;

  double aFPlus  = 0.0;
  double aFMinus = 0.0;

  if (!theFunc.Value(aPlus, aFPlus) || !std::isfinite(aFPlus))
  {
    return std::nullopt;
  }
  if (!theFunc.Value(aMinus, aFMinus) || !std::isfinite(aFMinus))
  {
    return std::nullopt;
  }

  const double aHPlus  = aPlus - theX;
  const double aHMinus = theX - aMinus;
  const double aD2 =
    2.0 * ((aFPlus - theFx) / aHPlus - (theFx - aFMinus) / aHMinus) / (aHPlus + aHMinus);
  if (!std::isfinite(aD2))
  {
    return std::nullopt;
  }
  return aD2;
}

} // namespace MathUtils

#endif // _MathUtils_Deriv_HeaderFile
