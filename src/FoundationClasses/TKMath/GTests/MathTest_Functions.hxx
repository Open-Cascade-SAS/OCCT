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

#ifndef _MathTest_Functions_HeaderFile
#define _MathTest_Functions_HeaderFile

#include <MathUtils_Core.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>

#include <cmath>
#include <initializer_list>

//! Test functions of Math packages. Functions of several variables have Value(); those with a known
//! derivative also have Gradient() and Values().
namespace MathTest
{

//! Polynomial functor: f(x) = sum(a[i] * x^i).
//! Coefficients are stored in order: a[0] + a[1]*x + a[2]*x^2 + ...
//!
//! Usage:
//! @code
//! // x^2 - 2 (find sqrt(2))
//! Polynomial aPoly({-2.0, 0.0, 1.0});
//!
//! // x^3 - 6x^2 + 11x - 6 = (x-1)(x-2)(x-3)
//! Polynomial aCubic({-6.0, 11.0, -6.0, 1.0});
//! @endcode
class Polynomial
{
public:
  //! Constructor from initializer list.
  //! @param theCoeffs coefficients in ascending power order
  Polynomial(std::initializer_list<double> theCoeffs)
      : myCoeffs(theCoeffs.size())
  {
    size_t anIdx = 0;
    for (double aCoeff : theCoeffs)
    {
      myCoeffs.ChangeAt(anIdx++) = aCoeff;
    }
  }

  //! Constructor from MathUtils_Vector.
  //! @param theCoeffs coefficients in ascending power order
  explicit Polynomial(const MathUtils_Vector& theCoeffs)
      : myCoeffs(theCoeffs)
  {
  }

  //! Evaluates polynomial at theX using Horner's method.
  //! @param[in] theX input value
  //! @param[out] theY polynomial value p(theX)
  //! @return false for a non-finite argument or an empty polynomial
  bool Value(double theX, double& theY) const
  {
    if (!std::isfinite(theX) || myCoeffs.Size() == 0)
    {
      return false;
    }

    // Horner's method: p(x) = a[0] + x*(a[1] + x*(a[2] + ...))
    const int aDegree = static_cast<int>(myCoeffs.Size()) - 1;
    theY              = myCoeffs.At(static_cast<size_t>(aDegree));
    for (int i = aDegree - 1; i >= 0; --i)
    {
      theY = theY * theX + myCoeffs.At(static_cast<size_t>(i));
    }
    return std::isfinite(theY);
  }

  //! Evaluates polynomial and its derivative at theX.
  //! @param[in] theX input value
  //! @param[out] theY polynomial value p(theX)
  //! @param[out] theDY derivative value p'(theX)
  //! @return false for a non-finite argument or an empty polynomial
  bool Values(double theX, double& theY, double& theDY) const
  {
    if (!std::isfinite(theX) || myCoeffs.Size() == 0)
    {
      return false;
    }

    const size_t n = myCoeffs.Size();
    if (n == 1)
    {
      theY  = myCoeffs.At(0);
      theDY = 0.0;
      return std::isfinite(theY);
    }

    // Horner's method for value and derivative simultaneously
    const int aDegree = static_cast<int>(n) - 1;
    theY              = myCoeffs.At(static_cast<size_t>(aDegree));
    theDY             = 0.0;
    for (int i = aDegree - 1; i >= 0; --i)
    {
      theDY = theDY * theX + theY;
      theY  = theY * theX + myCoeffs.At(static_cast<size_t>(i));
    }
    return std::isfinite(theY) && std::isfinite(theDY);
  }

  //! Returns the degree of the polynomial.
  //! @return polynomial degree (number of coefficients - 1)
  int Degree() const { return myCoeffs.Size() == 0 ? 0 : static_cast<int>(myCoeffs.Size()) - 1; }

  //! Returns coefficient by index.
  //! @param theIndex coefficient index (0 = constant term)
  //! @return coefficient value
  double Coefficient(size_t theIndex) const
  {
    return theIndex < myCoeffs.Size() ? myCoeffs.At(theIndex) : 0.0;
  }

private:
  MathUtils_Vector myCoeffs;
};

//! Constant function functor: f(x) = c.
class Constant
{
public:
  //! Constructor from constant value.
  //! @param theValue constant value
  explicit Constant(double theValue)
      : myValue(theValue)
  {
  }

  //! Evaluates constant function.
  //! @param[in] theX input value (ignored)
  //! @param[out] theY constant value
  //! @return true (always succeeds)
  bool Value(double /*theX*/, double& theY) const
  {
    theY = myValue;
    return true;
  }

  //! Evaluates constant and derivative (derivative is always 0).
  //! @param[in] theX input value (ignored)
  //! @param[out] theY constant value
  //! @param[out] theDY derivative (always 0)
  //! @return true (always succeeds)
  bool Values(double /*theX*/, double& theY, double& theDY) const
  {
    theY  = myValue;
    theDY = 0.0;
    return true;
  }

private:
  double myValue;
};

//! Sine function functor: f(x) = a * sin(b*x + c) + d.
class Sine
{
public:
  //! Constructor with full parameters.
  //! @param theAmplitude amplitude a
  //! @param theFrequency angular frequency b
  //! @param thePhase phase shift c
  //! @param theOffset vertical offset d
  Sine(double theAmplitude = 1.0,
       double theFrequency = 1.0,
       double thePhase     = 0.0,
       double theOffset    = 0.0)
      : myAmplitude(theAmplitude),
        myFrequency(theFrequency),
        myPhase(thePhase),
        myOffset(theOffset)
  {
  }

  //! Evaluates sine function.
  //! @param[in] theX input value
  //! @param[out] theY function value
  //! @return true (always succeeds)
  bool Value(double theX, double& theY) const
  {
    theY = myAmplitude * std::sin(myFrequency * theX + myPhase) + myOffset;
    return true;
  }

  //! Evaluates sine function and derivative.
  //! @param[in] theX input value
  //! @param[out] theY function value
  //! @param[out] theDY derivative value
  //! @return true (always succeeds)
  bool Values(double theX, double& theY, double& theDY) const
  {
    const double anArg = myFrequency * theX + myPhase;
    theY               = myAmplitude * std::sin(anArg) + myOffset;
    theDY              = myAmplitude * myFrequency * std::cos(anArg);
    return true;
  }

private:
  double myAmplitude;
  double myFrequency;
  double myPhase;
  double myOffset;
};

//! Quadratic form functor: f(x) = x^T A x + b^T x + c.
class QuadraticForm
{
public:
  //! Constructor from matrix, vector, and constant.
  //! @param theA quadratic coefficient matrix (must be square)
  //! @param theB linear coefficient vector
  //! @param theC constant term
  QuadraticForm(const MathUtils_Matrix& theA, const MathUtils_Vector& theB, double theC)
      : myA(theA),
        myB(theB),
        myC(theC)
  {
  }

  //! Evaluates the quadratic form f(x) = x^T A x + b^T x + c.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @return true if evaluation succeeded
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    theY = myC;
    // x^T A x
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      for (size_t j = 0; j < theX.Size(); ++j)
      {
        theY += theX.At(i) * myA.At(i, j) * theX.At(j);
      }
    }
    // b^T x
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      theY += myB.At(i) * theX.At(i);
    }
    return true;
  }

  //! Evaluates the gradient: g = 2*A*x + b.
  //! @param[in] theX input vector
  //! @param[out] theG gradient vector
  //! @return true if evaluation succeeded
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    // g = (A + A^T) * x + b = 2*A*x + b (for symmetric A)
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      theG.ChangeAt(i) = myB.At(i);
      for (size_t j = 0; j < theX.Size(); ++j)
      {
        theG.ChangeAt(i) += (myA.At(i, j) + myA.At(j, i)) * theX.At(j);
      }
    }
    return true;
  }

  //! Evaluates both value and gradient.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @param[out] theG gradient vector
  //! @return true if evaluation succeeded
  bool Values(const MathUtils_Vector& theX, double& theY, MathUtils_Vector& theG) const
  {
    return Value(theX, theY) && Gradient(theX, theG);
  }

private:
  MathUtils_Matrix myA;
  MathUtils_Vector myB;
  double           myC;
};

//! Rosenbrock function.
//! f(x,y) = (a - x)^2 + b*(y - x^2)^2
//! Default: a = 1, b = 100
//! Global minimum at (a, a^2) = (1, 1) with f = 0.
class Rosenbrock
{
public:
  //! Constructor with parameters.
  //! @param theA parameter a (default 1.0)
  //! @param theB parameter b (default 100.0)
  Rosenbrock(double theA = 1.0, double theB = 100.0)
      : myA(theA),
        myB(theB)
  {
  }

  //! Evaluates the Rosenbrock function.
  //! @param[in] theX input vector (must have length 2)
  //! @param[out] theY function value
  //! @return true if evaluation succeeded
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    const double x  = theX.At(0);
    const double y  = theX.At(1);
    const double t1 = myA - x;
    const double t2 = y - x * x;
    theY            = t1 * t1 + myB * t2 * t2;
    return true;
  }

  //! Evaluates the gradient of the Rosenbrock function.
  //! @param[in] theX input vector
  //! @param[out] theG gradient vector
  //! @return true if evaluation succeeded
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    const double x   = theX.At(0);
    const double y   = theX.At(1);
    const double t2  = y - x * x;
    theG.ChangeAt(0) = -2.0 * (myA - x) - 4.0 * myB * x * t2;
    theG.ChangeAt(1) = 2.0 * myB * t2;
    return true;
  }

  //! Evaluates both value and gradient.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @param[out] theG gradient vector
  //! @return true if evaluation succeeded
  bool Values(const MathUtils_Vector& theX, double& theY, MathUtils_Vector& theG) const
  {
    return Value(theX, theY) && Gradient(theX, theG);
  }

private:
  double myA;
  double myB;
};

//! Sphere function.
//! f(x) = sum(x[i]^2) for all i.
//! Global minimum at origin with f = 0.
class Sphere
{
public:
  //! Evaluates the sphere function.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @return true (always succeeds)
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    theY = 0.0;
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      theY += theX.At(i) * theX.At(i);
    }
    return true;
  }

  //! Evaluates the gradient of the sphere function.
  //! @param[in] theX input vector
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      theG.ChangeAt(i) = 2.0 * theX.At(i);
    }
    return true;
  }

  //! Evaluates both value and gradient.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Values(const MathUtils_Vector& theX, double& theY, MathUtils_Vector& theG) const
  {
    return Value(theX, theY) && Gradient(theX, theG);
  }
};

//! Booth function.
//! f(x,y) = (x + 2y - 7)^2 + (2x + y - 5)^2
//! Global minimum at (1, 3) with f = 0.
class Booth
{
public:
  //! Evaluates the Booth function.
  //! @param[in] theX input vector (must have length 2)
  //! @param[out] theY function value
  //! @return true (always succeeds)
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    const double x  = theX.At(0);
    const double y  = theX.At(1);
    const double t1 = x + 2.0 * y - 7.0;
    const double t2 = 2.0 * x + y - 5.0;
    theY            = t1 * t1 + t2 * t2;
    return true;
  }

  //! Evaluates the gradient of the Booth function.
  //! @param[in] theX input vector
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    const double x   = theX.At(0);
    const double y   = theX.At(1);
    const double t1  = x + 2.0 * y - 7.0;
    const double t2  = 2.0 * x + y - 5.0;
    theG.ChangeAt(0) = 2.0 * t1 + 4.0 * t2;
    theG.ChangeAt(1) = 4.0 * t1 + 2.0 * t2;
    return true;
  }

  //! Evaluates both value and gradient.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Values(const MathUtils_Vector& theX, double& theY, MathUtils_Vector& theG) const
  {
    return Value(theX, theY) && Gradient(theX, theG);
  }
};

//! Beale function.
//! f(x,y) = (1.5 - x + xy)^2 + (2.25 - x + xy^2)^2 + (2.625 - x + xy^3)^2
//! Global minimum at (3, 0.5) with f = 0.
class Beale
{
public:
  //! Evaluates the Beale function.
  //! @param[in] theX input vector (must have length 2)
  //! @param[out] theY function value
  //! @return true (always succeeds)
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    const double x  = theX.At(0);
    const double y  = theX.At(1);
    const double t1 = 1.5 - x + x * y;
    const double t2 = 2.25 - x + x * y * y;
    const double t3 = 2.625 - x + x * y * y * y;
    theY            = t1 * t1 + t2 * t2 + t3 * t3;
    return true;
  }

  //! Evaluates the gradient of the Beale function.
  //! @param[in] theX input vector
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    const double x   = theX.At(0);
    const double y   = theX.At(1);
    const double y2  = y * y;
    const double y3  = y2 * y;
    const double t1  = 1.5 - x + x * y;
    const double t2  = 2.25 - x + x * y2;
    const double t3  = 2.625 - x + x * y3;
    theG.ChangeAt(0) = 2.0 * ((y - 1.0) * t1 + (y2 - 1.0) * t2 + (y3 - 1.0) * t3);
    theG.ChangeAt(1) = 2.0 * x * (t1 + 2.0 * y * t2 + 3.0 * y2 * t3);
    return true;
  }

  //! Evaluates both value and gradient.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Values(const MathUtils_Vector& theX, double& theY, MathUtils_Vector& theG) const
  {
    return Value(theX, theY) && Gradient(theX, theG);
  }
};

//! Himmelblau function.
//! f(x,y) = (x^2 + y - 11)^2 + (x + y^2 - 7)^2
//! Has four local minima, all with f = 0:
//! (3.0, 2.0), (-2.805118, 3.131312), (-3.779310, -3.283186), (3.584428, -1.848126)
class Himmelblau
{
public:
  //! Evaluates the Himmelblau function.
  //! @param[in] theX input vector (must have length 2)
  //! @param[out] theY function value
  //! @return true (always succeeds)
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    const double x  = theX.At(0);
    const double y  = theX.At(1);
    const double t1 = x * x + y - 11.0;
    const double t2 = x + y * y - 7.0;
    theY            = t1 * t1 + t2 * t2;
    return true;
  }

  //! Evaluates the gradient of the Himmelblau function.
  //! @param[in] theX input vector
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    const double x   = theX.At(0);
    const double y   = theX.At(1);
    const double t1  = x * x + y - 11.0;
    const double t2  = x + y * y - 7.0;
    theG.ChangeAt(0) = 4.0 * x * t1 + 2.0 * t2;
    theG.ChangeAt(1) = 2.0 * t1 + 4.0 * y * t2;
    return true;
  }

  //! Evaluates both value and gradient.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Values(const MathUtils_Vector& theX, double& theY, MathUtils_Vector& theG) const
  {
    return Value(theX, theY) && Gradient(theX, theG);
  }
};

//! Rastrigin function.
//! f(x) = A*n + sum(x[i]^2 - A*cos(2*pi*x[i])) for all i
//! Default: A = 10
//! Global minimum at origin with f = 0.
//! It has many local minima.
class Rastrigin
{
public:
  //! Constructor with parameter.
  //! @param theA parameter A (default 10.0)
  explicit Rastrigin(double theA = 10.0)
      : myA(theA)
  {
  }

  //! Evaluates the Rastrigin function.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @return true (always succeeds)
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    const size_t n = theX.Size();
    theY           = myA * static_cast<double>(n);
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      theY += theX.At(i) * theX.At(i) - myA * std::cos(MathUtils::THE_2PI * theX.At(i));
    }
    return true;
  }

  //! Evaluates the gradient of the Rastrigin function.
  //! @param[in] theX input vector
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      theG.ChangeAt(i) =
        2.0 * theX.At(i) + myA * MathUtils::THE_2PI * std::sin(MathUtils::THE_2PI * theX.At(i));
    }
    return true;
  }

  //! Evaluates both value and gradient.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @param[out] theG gradient vector
  //! @return true (always succeeds)
  bool Values(const MathUtils_Vector& theX, double& theY, MathUtils_Vector& theG) const
  {
    return Value(theX, theY) && Gradient(theX, theG);
  }

private:
  double myA;
};

//! Ackley function.
//! f(x) = -a*exp(-b*sqrt(sum(x[i]^2)/n)) - exp(sum(cos(c*x[i]))/n) + a + e
//! Default: a = 20, b = 0.2, c = 2*pi
//! Global minimum at origin with f = 0.
class Ackley
{
public:
  //! Constructor with parameters.
  //! @param theA parameter a (default 20.0)
  //! @param theB parameter b (default 0.2)
  //! @param theC parameter c (default 2*pi)
  Ackley(double theA = 20.0, double theB = 0.2, double theC = MathUtils::THE_2PI)
      : myA(theA),
        myB(theB),
        myC(theC)
  {
  }

  //! Evaluates the Ackley function.
  //! @param[in] theX input vector
  //! @param[out] theY function value
  //! @return false for empty or non-finite input, parameters, or result
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    const size_t aSize = theX.Size();
    if (aSize == 0 || !std::isfinite(myA) || !std::isfinite(myB) || !std::isfinite(myC))
    {
      return false;
    }

    double aSumSq  = 0.0;
    double aSumCos = 0.0;
    for (size_t i = 0; i < aSize; ++i)
    {
      const double aValue = theX.At(i);
      if (!std::isfinite(aValue) || !std::isfinite(myC * aValue))
      {
        return false;
      }
      aSumSq += aValue * aValue;
      aSumCos += std::cos(myC * aValue);
      if (!std::isfinite(aSumSq) || !std::isfinite(aSumCos))
      {
        return false;
      }
    }
    const double aDivisor = static_cast<double>(aSize);
    theY = -myA * std::exp(-myB * std::sqrt(aSumSq / aDivisor)) - std::exp(aSumCos / aDivisor) + myA
           + std::exp(1.0);
    return std::isfinite(theY);
  }

private:
  double myA;
  double myB;
  double myC;
};

//! (x - 1)^2 + (y - 2)^2, minimum 0 at (1, 2).
class Shifted2D
{
public:
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    theY = (theX.At(0) - 1.0) * (theX.At(0) - 1.0) + (theX.At(1) - 2.0) * (theX.At(1) - 2.0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    theG.ChangeAt(0) = 2.0 * (theX.At(0) - 1.0);
    theG.ChangeAt(1) = 2.0 * (theX.At(1) - 2.0);
    return true;
  }
};

//! (x - 3)^2, minimum 0 at 3.
class Shifted1D
{
public:
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    theY = (theX.At(0) - 3.0) * (theX.At(0) - 3.0);
    return true;
  }
};

//! x^2 + 2 y^2 + 3 z^2, minimum 0 at origin.
class Paraboloid3D
{
public:
  bool Value(const MathUtils_Vector& theX, double& theY) const
  {
    theY = theX.At(0) * theX.At(0) + 2.0 * theX.At(1) * theX.At(1) + 3.0 * theX.At(2) * theX.At(2);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG) const
  {
    theG.ChangeAt(0) = 2.0 * theX.At(0);
    theG.ChangeAt(1) = 4.0 * theX.At(1);
    theG.ChangeAt(2) = 6.0 * theX.At(2);
    return true;
  }
};

} // namespace MathTest

#endif // _MathTest_Functions_HeaderFile
