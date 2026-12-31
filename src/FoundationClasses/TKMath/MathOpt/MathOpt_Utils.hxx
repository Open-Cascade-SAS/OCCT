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

#ifndef _MathOpt_Utils_HeaderFile
#define _MathOpt_Utils_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Types.hxx>

#include <NCollection_LinearVector.hxx>

#include <algorithm>
#include <cmath>
#include <limits>

namespace MathOpt
{
using MathUtils::Config;
using MathUtils::ScalarResult;
using MathUtils::Status;
using MathUtils::VectorResult;

namespace Utils
{

//! Square root of machine epsilon: relative precision of a minimum found from values only.
inline constexpr double THE_SQRT_EPSILON = 0x1p-26;

//! Step limit which means that step is not limited.
inline constexpr double THE_NO_STEP_LIMIT = std::numeric_limits<double>::max();

//! Non-owning view of row theRow of theData, which holds rows of theSize elements.
inline MathUtils_Vector RowView(NCollection_LinearVector<double>& theData,
                                size_t                            theRow,
                                size_t                            theSize)
{
  return MathUtils_Vector(
    NCollection_Array1<double>(&theData.ChangeValue(theRow * theSize), theSize));
}

//! Evaluates function: NumericalError if not finite, CallbackError if it returns false.
template <typename Function>
MathUtils::Status ValueStatus(Function& theFunc, double theX, double& theValue)
{
  if (!std::isfinite(theX))
  {
    return MathUtils::Status::NumericalError;
  }
  if (!theFunc.Value(theX, theValue))
  {
    return MathUtils::Status::CallbackError;
  }
  return std::isfinite(theValue) ? MathUtils::Status::OK : MathUtils::Status::NumericalError;
}

//! Returns true if vector is not empty and all its components are finite.
inline bool IsFinite(const MathUtils_Vector& theVector)
{
  return theVector.Size() > 0 && MathUtils::IsFinite(theVector);
}

//! Returns true if matrix is not empty and all its entries are finite.
inline bool IsFinite(const MathUtils_Matrix& theMatrix)
{
  return theMatrix.RowSize() > 0 && theMatrix.ColSize() > 0 && MathUtils::IsFinite(theMatrix);
}

//! Returns true if corners have same size and each coordinate has a finite, not empty range.
inline bool IsValidBounds(const MathUtils_Vector& theLowerBounds,
                          const MathUtils_Vector& theUpperBounds)
{
  if (theLowerBounds.Size() == 0 || theUpperBounds.Size() != theLowerBounds.Size())
  {
    return false;
  }
  for (size_t anOffset = 0; anOffset < theLowerBounds.Size(); ++anOffset)
  {
    const double aLower  = theLowerBounds.At(anOffset);
    const double anUpper = theUpperBounds.At(anOffset);
    if (!std::isfinite(aLower) || !std::isfinite(anUpper) || aLower >= anUpper
        || !std::isfinite(anUpper - aLower))
    {
      return false;
    }
  }
  return true;
}

//! Euclidean norm, without overflow of squares.
inline double Norm(const MathUtils_Vector& theVector)
{
  double aNorm = 0.0;
  for (size_t anIdx = 0; anIdx < theVector.Size(); ++anIdx)
  {
    aNorm = std::hypot(aNorm, theVector.At(anIdx));
  }
  return aNorm;
}

//! Same as ValueStatus() above for a function of several variables.
template <typename Function>
MathUtils::Status ValueStatus(Function& theFunc, const MathUtils_Vector& theX, double& theValue)
{
  if (!IsFinite(theX))
  {
    return MathUtils::Status::NumericalError;
  }
  if (!theFunc.Value(theX, theValue))
  {
    return MathUtils::Status::CallbackError;
  }
  return std::isfinite(theValue) ? MathUtils::Status::OK : MathUtils::Status::NumericalError;
}

//! Returns true if ValueStatus() is OK.
template <typename Function>
bool Value(Function& theFunc, const MathUtils_Vector& theX, double& theValue)
{
  return ValueStatus(theFunc, theX, theValue) == MathUtils::Status::OK;
}

//! Function which records first failed evaluation.
template <typename Function>
class CheckedFunction
{
public:
  explicit CheckedFunction(Function& theFunction)
      : myFunction(theFunction)
  {
  }

  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    const MathUtils::Status aStatus = Utils::ValueStatus(myFunction, theX, theValue);
    const bool              isValid = aStatus == MathUtils::Status::OK;
    if (!isValid && myFailureStatus == MathUtils::Status::OK)
    {
      myFailureStatus = aStatus;
    }
    return isValid;
  }

  //! Returns true if an evaluation failed.
  bool HadFailure() const { return myFailureStatus != MathUtils::Status::OK; }

  //! Status of first failed evaluation, OK if none failed.
  MathUtils::Status FailureStatus() const { return myFailureStatus; }

private:
  Function&         myFunction;                              //!< Wrapped function.
  MathUtils::Status myFailureStatus = MathUtils::Status::OK; //!< First failure.
};

template <typename Function>
MathUtils::Status GradientStatus(Function&               theFunc,
                                 const MathUtils_Vector& theX,
                                 MathUtils_Vector&       theGradient)
{
  if (!IsFinite(theX))
  {
    return MathUtils::Status::NumericalError;
  }
  if (!theFunc.Gradient(theX, theGradient))
  {
    return MathUtils::Status::CallbackError;
  }
  return IsFinite(theGradient) ? MathUtils::Status::OK : MathUtils::Status::NumericalError;
}

template <typename Function>
MathUtils::Status HessianStatus(Function&               theFunc,
                                const MathUtils_Vector& theX,
                                MathUtils_Matrix&       theHessian)
{
  if (!IsFinite(theX))
  {
    return MathUtils::Status::NumericalError;
  }
  if (!theFunc.Hessian(theX, theHessian))
  {
    return MathUtils::Status::CallbackError;
  }
  return IsFinite(theHessian) ? MathUtils::Status::OK : MathUtils::Status::NumericalError;
}

//! Keeps a wrapped function inside box by clamping its argument.
template <typename Function>
class BoundedFunction
{
public:
  BoundedFunction(Function&               theFunction,
                  const MathUtils_Vector& theLowerBounds,
                  const MathUtils_Vector& theUpperBounds)
      : myFunction(theFunction),
        myLowerBounds(theLowerBounds),
        myUpperBounds(theUpperBounds),
        myPoint(theLowerBounds)
  {
  }

  //! Moves a point to nearest point of box.
  void Restrict(MathUtils_Vector& theX) const
  {
    for (size_t anIdx = 0; anIdx < theX.Size(); ++anIdx)
    {
      theX.ChangeAt(anIdx) =
        std::max(myLowerBounds.At(anIdx), std::min(myUpperBounds.At(anIdx), theX.At(anIdx)));
    }
  }

  bool Value(const MathUtils_Vector& theX, double& theValue)
  {
    for (size_t anIdx = 0; anIdx < theX.Size(); ++anIdx)
    {
      myPoint.ChangeAt(anIdx) = theX.At(anIdx);
    }
    Restrict(myPoint);
    return myFunction.Value(myPoint, theValue);
  }

private:
  Function&               myFunction;    //!< Wrapped function.
  const MathUtils_Vector& myLowerBounds; //!< Lower corner of box.
  const MathUtils_Vector& myUpperBounds; //!< Upper corner of box.
  MathUtils_Vector        myPoint;       //!< Point of last evaluation.
};

} // namespace Utils
} // namespace MathOpt

#endif // _MathOpt_Utils_HeaderFile
