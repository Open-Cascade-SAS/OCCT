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

#ifndef _MathUtils_Config_HeaderFile
#define _MathUtils_Config_HeaderFile

#include <Precision.hxx>

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace MathUtils
{

//! Armijo condition constant (sufficient decrease).
//! Step accepted if: f(x + alpha*d) <= f(x) + c1 * alpha * grad_f . d
inline constexpr double THE_ARMIJO_C1 = 1.0e-4;

//! Configuration for iterative solvers.
//! Provides common settings for convergence criteria and iteration limits.
struct Config
{
  uint32_t MaxIterations = 100; //!< Maximum number of iterations allowed

  //! Tolerance read only by global optimizers and LevenbergMarquardt().
  double Tolerance = 1.0e-10;

  //! Tolerance of solution change; variables should have a magnitude near one.
  double XTolerance = 1.0e-10;
  double FTolerance = 1.0e-10; //!< Absolute function, residual, or gradient tolerance

  //! Relative tolerance used together with the absolute X/F tolerances.
  double RelativeTolerance = 1.0e-10;

  //! Smallest line search step factor accepted without curvature condition.
  double StepMin = Precision::Computational();

  //! Default constructor with standard tolerances.
  Config() = default;

  //! Constructor with custom tolerance (sets all tolerances to same value).
  //! @param theTolerance convergence tolerance
  //! @param theMaxIter maximum iterations
  explicit Config(double theTolerance, uint32_t theMaxIter = 100)
      : MaxIterations(theMaxIter),
        Tolerance(theTolerance),
        XTolerance(theTolerance),
        FTolerance(theTolerance),
        RelativeTolerance(theTolerance)
  {
  }

  //! Return true when all iteration and tolerance settings are usable.
  bool IsValid() const
  {
    return MaxIterations > 0 && std::isfinite(Tolerance) && Tolerance >= 0.0
           && std::isfinite(XTolerance) && XTolerance >= 0.0 && std::isfinite(FTolerance)
           && FTolerance >= 0.0 && std::isfinite(RelativeTolerance) && RelativeTolerance >= 0.0
           && std::isfinite(StepMin) && StepMin >= 0.0;
  }
};

//! Settings shared by adaptive integrators.
struct IntegConfig
{
  uint32_t MaxIterations = 100;     //!< Maximum adaptive subdivision iterations
  double   Tolerance     = 1.0e-10; //!< Relative tolerance for error estimation

  //! Default constructor.
  IntegConfig() = default;

  //! Constructor with custom tolerance.
  //! @param theTolerance relative tolerance
  //! @param theMaxIter maximum adaptive iterations
  explicit IntegConfig(double theTolerance, uint32_t theMaxIter = 100)
      : MaxIterations(theMaxIter),
        Tolerance(theTolerance)
  {
  }

  //! Returns true when tolerance is positive and finite and iterations are allowed.
  bool IsValid() const { return MaxIterations > 0 && std::isfinite(Tolerance) && Tolerance > 0.0; }
};

} // namespace MathUtils

#endif // _MathUtils_Config_HeaderFile
