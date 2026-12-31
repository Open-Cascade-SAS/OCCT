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

#ifndef _MathSys_Types_HeaderFile
#define _MathSys_Types_HeaderFile

#include <MathUtils_Types.hxx>

#include <cstddef>
#include <optional>

namespace MathSys
{
using MathUtils::Status;

//! Result shared by generic nonlinear system and least-squares solvers.
//! Solution, Residual, Jacobian and ResidualNorm are set if IsDone(); a failed evaluation leaves
//! all of them except Solution unset.
struct SystemResult
{
  MathUtils::Status               Status       = MathUtils::Status::NotConverged;
  uint32_t                        NbIterations = 0; //!< started iterations
  std::optional<MathUtils_Vector> Solution;         //!< last accepted point, also if not converged
  std::optional<MathUtils_Vector> Residual;         //!< residual at Solution, set with Jacobian
  std::optional<MathUtils_Matrix> Jacobian;         //!< Jacobian at Solution
  std::optional<double>           ResidualNorm;     //!< norm of Residual, set with it
  double                          StepNorm = 0.0;   //!< length of last step
  std::optional<size_t>           Rank; //!< set if it is requested and could be computed
  bool                            IsRoot       = false; //!< residual is within its tolerance
  bool                            IsStationary = false; //!< no step reduces residual

  //! Returns true when the requested computation completed successfully.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

} // namespace MathSys

#endif // _MathSys_Types_HeaderFile
