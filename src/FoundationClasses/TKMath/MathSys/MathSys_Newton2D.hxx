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

#ifndef _MathSys_Newton2D_HeaderFile
#define _MathSys_Newton2D_HeaderFile

#include <MathSys_NewtonTypes.hxx>

#include <array>
#include <cmath>
#include <optional>

//! @file MathSys_Newton2D.hxx
//! @brief 2D Newton-Raphson solvers.
//!
//! Typical 2D problems:
//! - Point-surface extrema (find u,v where gradient is zero)
//! - Curve intersection (find t1,t2 where curves meet)
//! - Surface intersection curves

namespace MathSys
{
//! Solve a general 2x2 nonlinear system by Newton iteration.
//! Function is called as
//! bool operator()(double u, double v, double f[2], double j[2][2]) const;
template <typename Function>
NewtonResultN<2> Solve2D(const Function&                        theFunc,
                         const std::array<double, 2>&           theX0,
                         const std::optional<NewtonBoundsN<2>>& theBounds,
                         const NewtonOptions&                   theOptions = NewtonOptions())
{
  const auto anEvaluate =
    [&theFunc](const std::array<double, 2>& theX, double (&theF)[2], double (&theJ)[2][2]) {
      if (!theFunc(theX[0], theX[1], theF, theJ))
      {
        return MathUtils::Status::CallbackError;
      }
      return Utils::IsFiniteSystemN(theF, theJ) ? MathUtils::Status::OK
                                                : MathUtils::Status::NumericalError;
    };
  return Utils::IterateNewton(anEvaluate, anEvaluate, true, theX0, theBounds, theOptions);
}

//! Solve a 2x2 system with symmetric Jacobian by Newton iteration.
//! Function provides
//! bool ValueAndJacobian(double u, double v, double& f1, double& f2,
//!                       double& j11, double& j12, double& j22) const;
//! bool Value(double u, double v, double& f1, double& f2) const;
//! Value() is used where Jacobian is not needed.
template <typename Function>
NewtonResultN<2> Solve2DSymmetric(const Function&                        theFunc,
                                  const std::array<double, 2>&           theX0,
                                  const std::optional<NewtonBoundsN<2>>& theBounds,
                                  const NewtonOptions& theOptions = NewtonOptions())
{
  const auto anEvaluate =
    [&theFunc](const std::array<double, 2>& theX, double (&theF)[2], double (&theJ)[2][2]) {
      if (!theFunc.ValueAndJacobian(theX[0],
                                    theX[1],
                                    theF[0],
                                    theF[1],
                                    theJ[0][0],
                                    theJ[0][1],
                                    theJ[1][1]))
      {
        return MathUtils::Status::CallbackError;
      }
      theJ[1][0] = theJ[0][1];
      return Utils::IsFiniteSystemN(theF, theJ) ? MathUtils::Status::OK
                                                : MathUtils::Status::NumericalError;
    };
  const auto aValue =
    [&theFunc](const std::array<double, 2>& theX, double (&theF)[2], double (&)[2][2]) {
      if (!theFunc.Value(theX[0], theX[1], theF[0], theF[1]))
      {
        return MathUtils::Status::CallbackError;
      }
      return std::isfinite(theF[0]) && std::isfinite(theF[1]) ? MathUtils::Status::OK
                                                              : MathUtils::Status::NumericalError;
    };
  return Utils::IterateNewton(anEvaluate, aValue, false, theX0, theBounds, theOptions);
}

} // namespace MathSys

#endif // _MathSys_Newton2D_HeaderFile
