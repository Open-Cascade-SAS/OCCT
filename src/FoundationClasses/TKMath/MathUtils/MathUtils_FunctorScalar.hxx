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

#ifndef _MathUtils_FunctorScalar_HeaderFile
#define _MathUtils_FunctorScalar_HeaderFile

#include <utility>

//! Functor of a scalar function for template solvers of MathRoot, MathOpt and MathInteg.
namespace MathUtils
{

//! Lambda wrapper for scalar functions with value only.
//! Wraps a lambda/callable into a functor with Value() method.
//!
//! Usage:
//! @code
//! auto aFunc = ScalarLambda([](double x, double& y) {
//!   y = x * x - 2.0;
//!   return true;
//! });
//! auto aResult = MathRoot::Brent(aFunc, 0.0, 2.0);
//! @endcode
//!
//! @tparam Lambda callable type with signature bool(double, double&)
template <typename Lambda>
class ScalarLambda
{
public:
  //! Constructor from lambda/callable.
  //! @param theLambda callable with signature bool(double theX, double& theY)
  explicit ScalarLambda(Lambda theLambda)
      : myLambda(std::move(theLambda))
  {
  }

  //! Evaluates the function at theX.
  //! @param[in] theX input value
  //! @param[out] theY function value f(theX)
  //! @return true if evaluation succeeded
  bool Value(double theX, double& theY) const { return myLambda(theX, theY); }

private:
  Lambda myLambda;
};

//! Helper function to create ScalarLambda with type deduction.
//! @tparam Lambda callable type (auto-deduced)
//! @param theLambda callable with signature bool(double, double&)
//! @return ScalarLambda wrapper
template <typename Lambda>
ScalarLambda<Lambda> MakeScalar(Lambda theLambda)
{
  return ScalarLambda<Lambda>(std::move(theLambda));
}

//! Lambda wrapper for scalar functions with value and derivative.
//! Wraps a lambda/callable into a functor with Values() method.
//!
//! Usage:
//! @code
//! auto aFunc = ScalarLambdaWithDerivative([](double x, double& y, double& dy) {
//!   y = x * x - 2.0;
//!   dy = 2.0 * x;
//!   return true;
//! });
//! auto aResult = MathRoot::Newton(aFunc, 1.0);
//! @endcode
//!
//! @tparam Lambda callable type with signature bool(double, double&, double&)
template <typename Lambda>
class ScalarLambdaWithDerivative
{
public:
  //! Constructor from lambda/callable.
  //! @param theLambda callable with signature bool(double theX, double& theY, double& theDY)
  explicit ScalarLambdaWithDerivative(Lambda theLambda)
      : myLambda(std::move(theLambda))
  {
  }

  //! Evaluates function and derivative at theX.
  //! @param[in] theX input value
  //! @param[out] theY function value f(theX)
  //! @param[out] theDY derivative value f'(theX)
  //! @return true if evaluation succeeded
  bool Values(double theX, double& theY, double& theDY) const
  {
    return myLambda(theX, theY, theDY);
  }

  //! Evaluates only the function value (for algorithms that don't need derivative).
  //! @param[in] theX input value
  //! @param[out] theY function value f(theX)
  //! @return true if evaluation succeeded
  bool Value(double theX, double& theY) const
  {
    double aDummy = 0.0;
    return myLambda(theX, theY, aDummy);
  }

private:
  Lambda myLambda;
};

//! Helper function to create ScalarLambdaWithDerivative with type deduction.
//! @tparam Lambda callable type (auto-deduced)
//! @param theLambda callable with signature bool(double, double&, double&)
//! @return ScalarLambdaWithDerivative wrapper
template <typename Lambda>
ScalarLambdaWithDerivative<Lambda> MakeScalarWithDerivative(Lambda theLambda)
{
  return ScalarLambdaWithDerivative<Lambda>(std::move(theLambda));
}

} // namespace MathUtils

#endif // _MathUtils_FunctorScalar_HeaderFile
