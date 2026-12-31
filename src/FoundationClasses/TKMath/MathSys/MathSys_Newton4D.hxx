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

#ifndef _MathSys_Newton4D_HeaderFile
#define _MathSys_Newton4D_HeaderFile

#include <MathSys_NewtonTypes.hxx>

#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <array>
#include <cmath>
#include <optional>

//! @file MathSys_Newton4D.hxx
//! @brief 4D Newton-Raphson solver for systems of 4 equations in 4 unknowns.
//!
//! Typical 4D problems:
//! - Surface-surface extrema (find u1,v1,u2,v2 where distance is extremal)
//! - Curve-surface intersection with tangent constraints
//! - Two-curve closest point with additional constraints
//!
//! A singular Jacobian gives a step of least norm.

namespace MathSys
{
//! Solve a 4x4 nonlinear system by Newton iteration with bounds.
//!
//! Solves the system [F1, F2, F3, F4] = [0, 0, 0, 0] using Newton-Raphson iteration
//! with Gaussian elimination for the 4x4 linear system at each step.
//!
//! The function type must be callable with signature:
//! @code
//!   bool operator()(double theX1, double theX2, double theX3, double theX4,
//!                   double theF[4], double theJ[4][4]) const;
//! @endcode
//! where theF is the function values and theJ is the 4x4 Jacobian matrix.
//!
//! @tparam Function callable type (functor, lambda, or function pointer)
//! @param[in] theFunc function to solve (provides F and Jacobian)
//! @param[in] theX0 initial guess {x1, x2, x3, x4}
//! @param[in] theBounds box bounds for each variable; not limited if not set
//! @param[in] theOptions solver options (tolerances, max iterations, etc.)
//! @return NewtonResultN<4> containing solution, status, and diagnostics
template <typename Function>
NewtonResultN<4> Solve4D(const Function&                        theFunc,
                         const std::array<double, 4>&           theX0,
                         const std::optional<NewtonBoundsN<4>>& theBounds,
                         const NewtonOptions&                   theOptions = NewtonOptions())
{
  const auto anEvaluate =
    [&theFunc](const std::array<double, 4>& theX, double (&theF)[4], double (&theJ)[4][4]) {
      if (!theFunc(theX[0], theX[1], theX[2], theX[3], theF, theJ))
      {
        return MathUtils::Status::CallbackError;
      }
      return Utils::IsFiniteSystemN(theF, theJ) ? MathUtils::Status::OK
                                                : MathUtils::Status::NumericalError;
    };
  return Utils::IterateNewton(anEvaluate, anEvaluate, true, theX0, theBounds, theOptions);
}

//! 4D Newton solver for surface-surface extrema.
//!
//! Specialized version for finding extrema between two surfaces S1(u1,v1) and S2(u2,v2).
//! The function values are the gradient components of the squared distance:
//! - F1 = (S1-S2) . dS1/dU1
//! - F2 = (S1-S2) . dS1/dV1
//! - F3 = (S2-S1) . dS2/dU2
//! - F4 = (S2-S1) . dS2/dV2
//!
//! The Jacobian has a special block structure with 2x2 blocks.
//!
//! @tparam SurfaceEvaluator1 type providing D2 evaluation for first surface
//! @tparam SurfaceEvaluator2 type providing D2 evaluation for second surface
//! @param[in] theSurf1 first surface evaluator
//! @param[in] theSurf2 second surface evaluator
//! @param[in] theX0 initial guess {u1, v1, u2, v2}
//! @param[in] theBounds box bounds for {u1, v1, u2, v2}; not limited if not set
//! @param[in] theOptions solver options
//! @return NewtonResultN<4> with u1, v1, u2, v2 stored in X[0..3]
template <typename SurfaceEvaluator1, typename SurfaceEvaluator2>
NewtonResultN<4> SolveSurfaceSurfaceExtrema4D(const SurfaceEvaluator1&               theSurf1,
                                              const SurfaceEvaluator2&               theSurf2,
                                              const std::array<double, 4>&           theX0,
                                              const std::optional<NewtonBoundsN<4>>& theBounds,
                                              const NewtonOptions& theOptions = NewtonOptions())
{
  auto aFunc = [&theSurf1, &theSurf2](double theU1,
                                      double theV1,
                                      double theU2,
                                      double theV2,
                                      double theF[4],
                                      double theJ[4][4]) -> bool {
    gp_Pnt aPt1, aPt2;
    gp_Vec aD1U1, aD1V1, aD2UU1, aD2VV1, aD2UV1;
    gp_Vec aD1U2, aD1V2, aD2UU2, aD2VV2, aD2UV2;

    theSurf1.D2(theU1, theV1, aPt1, aD1U1, aD1V1, aD2UU1, aD2VV1, aD2UV1);
    theSurf2.D2(theU2, theV2, aPt2, aD1U2, aD1V2, aD2UU2, aD2VV2, aD2UV2);

    // D = P1 - P2
    const gp_Vec aD(aPt2, aPt1);

    // Function values: gradient of ||S1 - S2||^2
    theF[0] = aD.Dot(aD1U1);
    theF[1] = aD.Dot(aD1V1);
    theF[2] = -aD.Dot(aD1U2);
    theF[3] = -aD.Dot(aD1V2);

    // Jacobian: Hessian of ||S1 - S2||^2
    // Block [0:2, 0:2]: derivatives w.r.t. (u1, v1)
    theJ[0][0] = aD1U1.Dot(aD1U1) + aD.Dot(aD2UU1);
    theJ[0][1] = aD1V1.Dot(aD1U1) + aD.Dot(aD2UV1);
    theJ[1][0] = theJ[0][1]; // Symmetric
    theJ[1][1] = aD1V1.Dot(aD1V1) + aD.Dot(aD2VV1);

    // Block [0:2, 2:4]: cross derivatives
    theJ[0][2] = -aD1U2.Dot(aD1U1);
    theJ[0][3] = -aD1V2.Dot(aD1U1);
    theJ[1][2] = -aD1U2.Dot(aD1V1);
    theJ[1][3] = -aD1V2.Dot(aD1V1);

    // Block [2:4, 0:2]: cross derivatives (symmetric to above)
    theJ[2][0] = theJ[0][2];
    theJ[2][1] = theJ[1][2];
    theJ[3][0] = theJ[0][3];
    theJ[3][1] = theJ[1][3];

    // Block [2:4, 2:4]: derivatives w.r.t. (u2, v2)
    theJ[2][2] = aD1U2.Dot(aD1U2) - aD.Dot(aD2UU2);
    theJ[2][3] = aD1V2.Dot(aD1U2) - aD.Dot(aD2UV2);
    theJ[3][2] = theJ[2][3]; // Symmetric
    theJ[3][3] = aD1V2.Dot(aD1V2) - aD.Dot(aD2VV2);
    return true;
  };

  return Solve4D(aFunc, theX0, theBounds, theOptions);
}

} // namespace MathSys

#endif // _MathSys_Newton4D_HeaderFile
