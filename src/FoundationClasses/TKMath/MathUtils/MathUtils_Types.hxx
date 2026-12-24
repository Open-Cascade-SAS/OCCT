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

#ifndef _MathUtils_Types_HeaderFile
#define _MathUtils_Types_HeaderFile

#include <MathUtils_Vector.hxx>
#include <MathUtils_Matrix.hxx>

#include <cstdint>
#include <optional>

namespace MathUtils
{

//! Computation status for all math solvers.
//! Provides detailed information about solver outcome.
enum class Status
{
  OK,                  //!< Computation successful, solution found
  NotConverged,        //!< Did not converge within tolerance
  MaxIterations,       //!< Maximum iterations reached without convergence
  NumericalError,      //!< Numerical issue (overflow, NaN, division by zero, etc.)
  InvalidInput,        //!< Invalid input parameters
  InfiniteSolutions,   //!< Infinite number of solutions (degenerate case)
  NoSolution,          //!< No solution exists
  Singular,            //!< Matrix is singular or nearly singular
  NonDescentDirection, //!< Search direction is not a descent direction for merit function
  CallbackError,       //!< User callback reported failure
  UserAborted          //!< Computation was interrupted through progress indicator
};

//! Result for scalar (1D) root finding and minimization.
//! Contains the found root/minimum location and diagnostic information.
//! If function fails during iterations, Root and Value are those of last accepted point; they are
//! not set if there is none.
struct ScalarResult
{
  MathUtils::Status     Status       = MathUtils::Status::NotConverged; //!< Computation status
  uint32_t              NbIterations = 0; //!< Number of iterations performed
  std::optional<double> Root;             //!< Found root or minimum location
  std::optional<double> Value;            //!< Function value at root/minimum
  std::optional<double> Derivative;       //!< Derivative at root (if computed)

  //! Returns true if computation succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  //! Example: if (aResult) { use *aResult.Root; }
  explicit operator bool() const { return IsDone(); }
};

//! Result for N-dimensional optimization and system solving.
//! Assignment requires results of equal dimensions.
struct VectorResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged; //!< Computation status
  uint32_t                        NbIterations = 0; //!< Number of iterations performed
  std::optional<MathUtils_Vector> Solution;         //!< Solution vector (set by solver on success)
  std::optional<double>           Value;            //!< Function value at solution (if computed)
  std::optional<MathUtils_Vector> Gradient;         //!< Gradient at solution (if computed)

  //! Returns true if computation succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

//! Result for linear system solving (Ax = b).
//! Check IsDone() first: after a NumericalError some solvers leave a solution with non-finite
//! elements. Assignment requires results of equal dimensions.
struct LinearResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged; //!< Computation status
  std::optional<MathUtils_Vector> Solution;    //!< Solution vector X in AX = B
  std::optional<double>           Determinant; //!< Determinant of matrix (if computed)

  //! Returns true if computation succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

//! Result for multiple linear systems solving (AX = B with matrix RHS).
//! Contains the full solution matrix and determinant if computed.
//! Assignment requires results of equal dimensions.
struct LinearMultipleResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged; //!< Computation status
  std::optional<MathUtils_Matrix> Solutions;   //!< Solution matrix X in AX = B (set by solver)
  std::optional<double>           Determinant; //!< Determinant of matrix (if computed)

  //! Returns true if computation succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

//! Result for eigenvalue/eigenvector computation.
//! Contains eigenvalues and optionally eigenvectors.
//! Assignment requires results of equal dimensions.
struct EigenResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged; //!< Computation status
  uint32_t                        NbIterations = 0; //!< Number of iterations performed
  std::optional<MathUtils_Vector> EigenValues;      //!< Computed eigenvalues (set by solver)
  std::optional<MathUtils_Matrix> EigenVectors;     //!< Computed eigenvectors (set by solver)

  //! Returns true if computation succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

//! Result for numerical integration.
//! Contains integral value and error estimates.
struct IntegResult
{
  MathUtils::Status     Status       = MathUtils::Status::NotConverged; //!< Computation status
  uint32_t              NbIterations = 0; //!< Number of adaptive iterations
  size_t                NbPoints     = 0; //!< Total number of quadrature points used
  std::optional<double> Value;            //!< Computed integral value
  std::optional<double> AbsoluteError;    //!< Estimated absolute error (if computed)

  //! Returns true if integration succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

//! Result for matrix inverse computation.
//! Contains the inverse matrix if computation succeeded.
//! Assignment requires results of equal dimensions.
struct InverseResult
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged; //!< Computation status
  std::optional<MathUtils_Matrix> Inverse;     //!< Computed inverse matrix
  std::optional<double>           Determinant; //!< Determinant of matrix (if computed)

  //! Returns true if inversion succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

} // namespace MathUtils

#endif // _MathUtils_Types_HeaderFile
