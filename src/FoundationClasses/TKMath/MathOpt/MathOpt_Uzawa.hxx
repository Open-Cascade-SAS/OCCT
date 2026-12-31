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

#ifndef _MathOpt_Uzawa_HeaderFile
#define _MathOpt_Uzawa_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathLin_Utils.hxx>
#include <Standard_Macro.hxx>

#include <optional>

namespace MathOpt
{

//! Result for Uzawa constrained optimization.
struct UzawaResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Vector> Solution;     //!< Solution vector X
  std::optional<MathUtils_Vector> Dual;         //!< Dual (Lagrange) variables
  std::optional<MathUtils_Vector> Error;        //!< X - X0 (difference from starting point)
  std::optional<MathUtils_Vector> InitialError; //!< C*X0 - S (initial constraint violation)
  std::optional<MathUtils_Matrix> InverseCCT;   //!< (C * C^T)^-1 for gradient computation
  uint32_t                        NbIterations = 0;

  bool IsDone() const { return Status == MathUtils::Status::OK; }

  explicit operator bool() const { return IsDone(); }
};

//! Configuration for Uzawa algorithm.
struct UzawaConfig
{
  double   SolutionTolerance = 1.0e-6; //!< Tolerance for X convergence
  double   DualTolerance     = 1.0e-6; //!< Tolerance for dual variable convergence
  uint32_t MaxIterations     = 500;    //!< Maximum iterations
  //! Relative pivot limit of LU factorization of C * C^T.
  double MinPivot = MathLin::Utils::THE_PIVOT_TOLERANCE;
};

//! Solves min ||X - X0||^2 subject to C*X = S (equalities) or C*X <= S (other rows).
//!
//! @param theConstraints constraint matrix C (one row per constraint)
//! @param theRightSide right-hand side S
//! @param theStartingPoint initial point X0
//! @param theNbEqualities number of equality constraints, which are first rows of C
//! @param theConfig algorithm configuration
//! @return UzawaResult with solution and auxiliary data
Standard_EXPORT UzawaResult Uzawa(const MathUtils_Matrix& theConstraints,
                                  const MathUtils_Vector& theRightSide,
                                  const MathUtils_Vector& theStartingPoint,
                                  size_t                  theNbEqualities,
                                  const UzawaConfig&      theConfig = UzawaConfig());

} // namespace MathOpt

#endif // _MathOpt_Uzawa_HeaderFile
