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

#ifndef _MathSys_Newton_HeaderFile
#define _MathSys_Newton_HeaderFile

#include <MathSys_Types.hxx>

#include <Standard_Macro.hxx>

#include <cstdint>
#include <optional>
#include <type_traits>

namespace MathSys
{

//! Condition under which Newton() and NewtonBounded() report Status::OK.
enum class Acceptance
{
  //! |F| within FTolerance and last step, if any, within step tolerance.
  Residual,
  //! As Residual, but Newton step must be within tolerance also at start.
  ResidualAndStep,
  //! Newton step within tolerance, or |F| cannot be decreased; result need not be a root.
  Step
};

//! How next point is found from linearization of system.
enum class StepRule
{
  //! Dogleg step inside a trust radius; about one function call per iteration.
  TrustRegion,
  //! Line minimization of |F| along each step; several function calls per iteration.
  LineMinimization
};

//! Parameters of Newton() and NewtonBounded().
struct NewtonConfig
{
  //! Acceptance condition and FTolerance have to be chosen by caller.
  NewtonConfig(const MathSys::Acceptance theAcceptance, const double theFTolerance)
      : Acceptance(theAcceptance),
        FTolerance(theFTolerance)
  {
  }

  MathSys::Acceptance Acceptance; //!< condition of Status::OK
  //! Residual limit of a root; positive, or zero (exact roots only) with Acceptance::Step.
  double FTolerance;
  //! Limit of number of accepted steps.
  uint32_t MaxIterations = 100;
  //! Largest step component as a positive fraction of width of bounds; no limit if not set.
  std::optional<double> MaxStepFraction;
  //! If true, FTolerance limits each component, otherwise norm.
  bool IsComponentwise = false;
  //! If true, SystemResult::Rank is computed by one more linear solve.
  bool IsRankRequired = false;
  //! Method which finds next point.
  MathSys::StepRule StepRule = MathSys::StepRule::TrustRegion;
  //! LineMinimization: search ends when |F| is reduced to this ratio of its start value; in [0, 1).
  double LineGoal = 0.2;
  //! LineMinimization: tolerance of line search as a multiple of step tolerance; positive.
  double LineTolerance = 100.0;
  //! LineMinimization: limit of points beyond a step and of Brent iterations.
  uint32_t MaxLineIterations = 100;
};

namespace Utils
{

//! Reference to a function set of any type, so that solver is compiled only once. Function set has
//! to stay alive while reference is used.
class FunctionSetRef
{
public:
  template <typename FuncSetType>
  explicit FunctionSetRef(FuncSetType& theFunc)
      : NbVariables(static_cast<int>(theFunc.NbVariables())),
        NbEquations(static_cast<int>(theFunc.NbEquations())),
        myFunc(const_cast<std::remove_const_t<FuncSetType>*>(&theFunc)),
        myValue([](void* theObject, const MathUtils_Vector& theX, MathUtils_Vector& theF) -> bool {
          return static_cast<FuncSetType*>(theObject)->Value(theX, theF);
        }),
        myValues([](void*                   theObject,
                    const MathUtils_Vector& theX,
                    MathUtils_Vector&       theF,
                    MathUtils_Matrix&       theJ) -> bool {
          return static_cast<FuncSetType*>(theObject)->Values(theX, theF, theJ);
        })
  {
  }

  //! Residuals at theX; false if they cannot be computed.
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
  {
    return myValue(myFunc, theX, theF);
  }

  //! Residuals and Jacobian at theX; false if they cannot be computed.
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theJ) const
  {
    return myValues(myFunc, theX, theF, theJ);
  }

  const int NbVariables; //!< number of variables
  const int NbEquations; //!< number of equations

private:
  void* myFunc;                                                       //!< function set
  bool (*myValue)(void*, const MathUtils_Vector&, MathUtils_Vector&); //!< calls Value()
  //! Calls Values().
  bool (*myValues)(void*, const MathUtils_Vector&, MathUtils_Vector&, MathUtils_Matrix&);
};

//! Implementation of MathSys::Newton() and MathSys::NewtonBounded(); bounds are null for Newton().
Standard_EXPORT SystemResult Newton(const FunctionSetRef&   theFunc,
                                    const MathUtils_Vector& theStart,
                                    const MathUtils_Vector& theTolX,
                                    const NewtonConfig&     theConfig,
                                    const MathUtils_Vector* theInfBound,
                                    const MathUtils_Vector* theSupBound);

} // namespace Utils

//! Solve a square, overdetermined, or underdetermined nonlinear system.
//!
//! Function set provides NbVariables(), NbEquations(), Value() and Values() with zero-based
//! vectors. A failed trial point shortens step, a failed start gives Status::CallbackError. If
//! there is a solution, last call of function set was made at it.
//!
//! @code
//!   const MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
//!   const MathSys::SystemResult aResult = MathSys::Newton(aFunc, aStart, aTolX, aConfig);
//! @endcode
//! @param[in,out] theFunc function set
//! @param[in] theStart starting point
//! @param[in] theTolX non-negative step tolerance of each variable
//! @param[in] theConfig acceptance condition and limits
//! @return status, solution, residual, Jacobian and length of last step
template <typename FuncSetType>
SystemResult Newton(FuncSetType&            theFunc,
                    const MathUtils_Vector& theStart,
                    const MathUtils_Vector& theTolX,
                    const NewtonConfig&     theConfig)
{
  return Utils::Newton(Utils::FunctionSetRef(theFunc),
                       theStart,
                       theTolX,
                       theConfig,
                       nullptr,
                       nullptr);
}

//! Newton() inside [theInfBound, theSupBound]; function is not evaluated outside. Bounds can be
//! infinite, but start has to be finite after it is moved into box.
template <typename FuncSetType>
SystemResult NewtonBounded(FuncSetType&            theFunc,
                           const MathUtils_Vector& theStart,
                           const MathUtils_Vector& theInfBound,
                           const MathUtils_Vector& theSupBound,
                           const MathUtils_Vector& theTolX,
                           const NewtonConfig&     theConfig)
{
  return Utils::Newton(Utils::FunctionSetRef(theFunc),
                       theStart,
                       theTolX,
                       theConfig,
                       &theInfBound,
                       &theSupBound);
}

} // namespace MathSys

#endif // _MathSys_Newton_HeaderFile
