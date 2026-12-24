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

#ifndef _GeomLib_SystemSolver_HeaderFile
#define _GeomLib_SystemSolver_HeaderFile

#include <GeomLib_SolverSettings.hxx>
#include <MathSys_Newton.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Vector.hxx>
#include <Standard_Real.hxx>

#include <algorithm>
#include <cmath>
#include <cstdint>

//! Settings of MathSys::NewtonBounded() shared by geometric algorithms which solve a system of
//! equations inside a box of parameters.
//!
//! A function set provides NbVariables(), NbEquations(), Value() and Values(). It must access
//! vectors and matrices with At() and ChangeAt(), because solver gives them zero lower bounds.
//! Vectors given to functions of this namespace may have any bounds; returned solution has a zero
//! lower bound. Bounds may be infinite and tolerances may be zero, but not negative.
//!
//! @code
//!   const MathSys::SystemResult aResult =
//!     GeomLib_SystemSolver::SolveStep(aFunction, aStart, aTolerance, aLower, anUpper);
//!   if (aResult.IsDone())
//!   {
//!     const double aU = aResult.Solution->At(0);
//!   }
//! @endcode
namespace GeomLib_SystemSolver
{

//! Solves until step is within tolerance or |F| cannot be decreased, so solution can be no root.
//! Last evaluation is at solution. IsRoot is true only for an exactly zero residual.
//! @param[in] theFunction function set
//! @param[in] theTolerance step tolerance of each variable
//! @param[in] theStepRule how an iteration finds its next point
template <typename TheFunction>
MathSys::SystemResult SolveStep(
  TheFunction&            theFunction,
  const MathUtils_Vector& theStart,
  const MathUtils_Vector& theTolerance,
  const MathUtils_Vector& theLower,
  const MathUtils_Vector& theUpper,
  const uint32_t          theMaxIterations = MathUtils::Config().MaxIterations,
  const MathSys::StepRule theStepRule      = MathSys::StepRule::TrustRegion)
{
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
  aConfig.StepRule        = theStepRule;
  aConfig.MaxStepFraction = GeomLib_SolverSettings::THE_STEP_FRACTION;
  aConfig.MaxIterations   = theMaxIterations;

  return MathSys::NewtonBounded(theFunction, theStart, theLower, theUpper, theTolerance, aConfig);
}

//! Solves to residuals within tolerance; last evaluation is at solution.
//! @param[in] theFunction function set
//! @param[in] theTolerance step tolerance of each variable
//! @param[in] theResidualTolerance residual limit of each equation
template <typename TheFunction>
MathSys::SystemResult SolveResidual(
  TheFunction&            theFunction,
  const MathUtils_Vector& theStart,
  const MathUtils_Vector& theTolerance,
  const double            theResidualTolerance,
  const MathUtils_Vector& theLower,
  const MathUtils_Vector& theUpper,
  const uint32_t          theMaxIterations = MathUtils::Config().MaxIterations)
{
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::ResidualAndStep,
                                std::max(theResidualTolerance, RealSmall()));
  aConfig.MaxIterations   = theMaxIterations;
  aConfig.IsComponentwise = true;
  return MathSys::NewtonBounded(theFunction, theStart, theLower, theUpper, theTolerance, aConfig);
}

} // namespace GeomLib_SystemSolver

#endif // _GeomLib_SystemSolver_HeaderFile
