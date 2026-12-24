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

#ifndef _GeomLib_SolverSettings_HeaderFile
#define _GeomLib_SolverSettings_HeaderFile

//! Thresholds and settings of MathLin, MathRoot and MathOpt solvers shared by several geometric
//! algorithms.
namespace GeomLib_SolverSettings
{

//! Largest step of a bounded Newton iteration as a fraction of range.
constexpr double THE_STEP_FRACTION = 0.25;

//! Largest step of a bounded Newton iteration on [theLower, theUpper].
inline double StepLimit(const double theLower, const double theUpper)
{
  return THE_STEP_FRACTION * (theUpper - theLower);
}

//! Disables convergence tests of a minimizer on step and gradient.
template <class TheConfig>
void StopByCallbackOnly(TheConfig& theConfig)
{
  theConfig.XTolerance        = 0.0;
  theConfig.FTolerance        = 0.0;
  theConfig.RelativeTolerance = 0.0;
  theConfig.StepMin           = 0.0;
}

//! Nearly exact line searches, without convergence tests on step and gradient.
template <class TheConfig>
void UseExactLineSearch(TheConfig& theConfig)
{
  StopByCallbackOnly(theConfig);
  theConfig.CurvatureCoefficient = 0.1;
  theConfig.IsStrongCurvature    = true;
}

} // namespace GeomLib_SolverSettings

#endif // _GeomLib_SolverSettings_HeaderFile
