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

#ifndef _MathUtils_FunctorVector_HeaderFile
#define _MathUtils_FunctorVector_HeaderFile

#include <MathUtils_Vector.hxx>
#include <utility>

//! @file MathUtils_FunctorVector.hxx
//! @brief Non-virtual functor classes for N-dimensional (vector) functions.
//!
//! Provides ready-to-use functor classes that work with the template-based
//! math API (MathOpt::Powell, MathOpt::BFGS, MathSys::Newton) without
//! virtual dispatch overhead.

namespace MathUtils
{

//! Lambda wrapper for N-D objective functions (value only).
//! Wraps a lambda/callable into a functor with Value() method.
//!
//! Usage:
//! @code
//! auto aFunc = VectorLambda([](const MathUtils_Vector& x, double& y) {
//!   y = x.At(0)*x.At(0) + x.At(1)*x.At(1);  // Sphere function
//!   return true;
//! });
//! auto aResult = MathOpt::Powell(aFunc, aStartPoint);
//! @endcode
//!
//! @tparam Lambda callable type with signature bool(const MathUtils_Vector&, double&)
template <typename Lambda>
class VectorLambda
{
public:
  //! Constructor from lambda/callable.
  //! @param theLambda callable with signature bool(const MathUtils_Vector&, double&)
  explicit VectorLambda(Lambda theLambda)
      : myLambda(std::move(theLambda))
  {
  }

  //! Evaluates the function at theX.
  //! @param[in] theX input vector
  //! @param[out] theY function value f(theX)
  //! @return true if evaluation succeeded
  bool Value(const MathUtils_Vector& theX, double& theY) const { return myLambda(theX, theY); }

private:
  Lambda myLambda;
};

//! Lambda wrapper for N-D objective functions with gradient.
//! Wraps a lambda/callable into a functor with Value() and Gradient() methods.
//!
//! Usage:
//! @code
//! auto aFunc = VectorLambdaWithGradient(
//!   [](const MathUtils_Vector& x, double& y) {
//!     y = x.At(0)*x.At(0) + x.At(1)*x.At(1);
//!     return true;
//!   },
//!   [](const MathUtils_Vector& x, MathUtils_Vector& g) {
//!     g.ChangeAt(0) = 2.0 * x.At(0);
//!     g.ChangeAt(1) = 2.0 * x.At(1);
//!     return true;
//!   });
//! auto aResult = MathOpt::BFGS(aFunc, aStartPoint);
//! @endcode
//!
//! @tparam ValueLambda callable for value: bool(const MathUtils_Vector&, double&)
//! @tparam GradLambda callable for gradient: bool(const MathUtils_Vector&, MathUtils_Vector&)
template <typename ValueLambda, typename GradLambda>
class VectorLambdaWithGradient
{
public:
  //! Constructor from value and gradient lambdas.
  //! @param theValueLambda callable for value evaluation
  //! @param theGradLambda callable for gradient evaluation
  VectorLambdaWithGradient(ValueLambda theValueLambda, GradLambda theGradLambda)
      : myValueLambda(std::move(theValueLambda)),
        myGradLambda(std::move(theGradLambda))
  {
  }

  //! Evaluates the function value at theX.
  //! @param[in] theX input vector
  //! @param[out] theY function value f(theX)
  //! @return true if evaluation succeeded
  bool Value(const MathUtils_Vector& theX, double& theY) const { return myValueLambda(theX, theY); }

  //! Evaluates the gradient at theX.
  //! @param[in] theX input vector
  //! @param[out] theG gradient vector
  //! @return true if evaluation succeeded
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    return myGradLambda(theX, theG);
  }

  //! Evaluates both value and gradient at theX.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @param[out] theG gradient vector
  //! @return true if evaluation succeeded
  bool Values(const MathUtils_Vector& theX, double& theY, MathUtils_Vector& theG) const
  {
    return myValueLambda(theX, theY) && myGradLambda(theX, theG);
  }

private:
  ValueLambda myValueLambda;
  GradLambda  myGradLambda;
};

//! Helper function to create VectorLambda with type deduction.
//! @tparam Lambda callable type (auto-deduced)
//! @param theLambda callable with signature bool(const MathUtils_Vector&, double&)
//! @return VectorLambda wrapper
template <typename Lambda>
VectorLambda<Lambda> MakeVector(Lambda theLambda)
{
  return VectorLambda<Lambda>(std::move(theLambda));
}

//! Helper function to create VectorLambdaWithGradient with type deduction.
//! @tparam ValueLambda callable for value
//! @tparam GradLambda callable for gradient
//! @param theValueLambda callable for value evaluation
//! @param theGradLambda callable for gradient evaluation
//! @return VectorLambdaWithGradient wrapper
template <typename ValueLambda, typename GradLambda>
VectorLambdaWithGradient<ValueLambda, GradLambda> MakeVectorWithGradient(ValueLambda theValueLambda,
                                                                         GradLambda  theGradLambda)
{
  return VectorLambdaWithGradient<ValueLambda, GradLambda>(std::move(theValueLambda),
                                                           std::move(theGradLambda));
}

//! Nonlinear system functor: F(x) = [f1(x), f2(x), ..., fn(x)].
//! Lambda wrapper for systems of nonlinear equations.
//!
//! Usage:
//! @code
//! auto aSys = SystemLambda([](const MathUtils_Vector& x, MathUtils_Vector& f) {
//!   f.ChangeAt(0) = x.At(0)*x.At(0) + x.At(1)*x.At(1) - 1.0;  // Circle
//!   f.ChangeAt(1) = x.At(0) - x.At(1);                         // Line y=x
//!   return true;
//! }, 2);
//! @endcode
//!
//! @tparam Lambda callable with signature bool(const MathUtils_Vector&, MathUtils_Vector&)
template <typename Lambda>
class SystemLambda
{
public:
  //! Constructor from lambda.
  //! @param theLambda callable for system evaluation
  //! @param theNbEquations number of equations in the system
  SystemLambda(Lambda theLambda, size_t theNbEquations)
      : myLambda(std::move(theLambda)),
        myNbEquations(theNbEquations)
  {
  }

  //! Returns the number of equations.
  //! @return number of equations
  size_t NbEquations() const { return myNbEquations; }

  //! Evaluates the system F(x).
  //! @param[in] theX input vector
  //! @param[out] theF system values
  //! @return true if evaluation succeeded
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
  {
    return myLambda(theX, theF);
  }

private:
  Lambda myLambda;
  size_t myNbEquations;
};

//! Helper function to create SystemLambda with type deduction.
//! @tparam Lambda callable type
//! @param theLambda callable for system evaluation
//! @param theNbEquations number of equations
//! @return SystemLambda wrapper
template <typename Lambda>
SystemLambda<Lambda> MakeSystem(Lambda theLambda, size_t theNbEquations)
{
  return SystemLambda<Lambda>(std::move(theLambda), theNbEquations);
}

} // namespace MathUtils

#endif // _MathUtils_FunctorVector_HeaderFile
