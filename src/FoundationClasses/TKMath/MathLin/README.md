# MathLin Package

The MathLin package provides modern C++ implementations of linear algebra solvers for the Open CASCADE Technology (OCCT) library. These solvers are designed for solving linear systems, matrix decompositions, eigenvalue problems, and least squares computations.

## Components

### MathLin_Utils.hxx
Finiteness tests, scaled norms, the default tolerances and the pivot range shared by the solvers.

### MathLin_Gauss.hxx
LU decomposition with partial pivoting for solving general linear systems Ax = b.
- `LU()` - LU decomposition of a square matrix; supports a progress range
- `Solve()` - Solve linear system from a matrix or from an existing `LUResult`
- `SolveInPlace()` - Solve from an existing `LUResult` without allocation
- `SolveMultiple()` - Solve multiple right-hand sides (returns full solution matrix)
- `Determinant()` - Compute matrix determinant
- `Invert()` - Compute matrix inverse from a matrix or from an existing `LUResult`

### MathLin_Crout.hxx
Crout (LDL^T) decomposition optimized for symmetric matrices.
- `Crout()` - LDL^T decomposition for symmetric matrices
- `SolveCrout()` - Solve symmetric linear system from a matrix or an existing `CroutResult`
- `InvertCrout()` - Invert symmetric matrix from a matrix or an existing `CroutResult`

### MathLin_SVD.hxx
Singular Value Decomposition for general and ill-conditioned matrices.
- `SVD()` - Compute singular value decomposition A = U * S * V^T
- `SolveSVD()` - Solve linear system using SVD (handles rank-deficient systems); from an existing
  `SVDResult` with its own singular value tolerance
- `PseudoInverse()` - Compute Moore-Penrose pseudo-inverse from a matrix or an existing `SVDResult`
- `ConditionNumber()` - Compute an optional full-rank matrix condition number
- `NumericalRank()` - Compute the numerical rank, no value if the decomposition fails

### MathLin_Householder.hxx
QR decomposition using Householder reflections.
- `QR()` - QR decomposition of a matrix
- `SolveQR()` - Solve overdetermined system (least squares)
- `SolveQRMultiple()` - Solve multiple right-hand sides (returns full solution matrix)

### MathLin_Jacobi.hxx
Jacobi method for eigenvalue decomposition of symmetric matrices.
- `Jacobi()` - Compute eigenvalues and eigenvectors
- `MatrixPower()` - Compute matrix power using eigendecomposition

### MathLin_LeastSquares.hxx
Least squares solvers with multiple methods.
- `LeastSquares()` - Solve overdetermined systems with choice of method
- `WeightedLeastSquares()` - Weighted least squares
- `RegularizedLeastSquares()` - Tikhonov/Ridge regression
- `OptimalRegularization()` - Find an optimal regularization parameter, returned as
  `std::optional<double>` when a finite GCV score can be evaluated

### MathLin_EigenSearch.hxx
QL algorithm for eigenvalue decomposition of tridiagonal matrices.
- `EigenTridiagonal()` - Eigenvalues and eigenvectors of tridiagonal matrix
- `GetEigenVector()` - Copy one eigenvector of a result, no value if it does not exist

### MathLin_Skyline.hxx
L * D * L^T decomposition of symmetric matrices in skyline (variable band) storage.
- `DecomposeSkyline()` - Decompose; the storage format is described in the header
- `SolveSkyline()`, `SolveSkylineInPlace()` - Solve from an existing decomposition

## Usage

All functions are in the `MathLin` namespace and return result structures with status information:

```cpp
#include <MathLin_Gauss.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>

MathUtils_Matrix A(size_t{3}, size_t{3});
MathUtils_Vector b(size_t{3});
// ... initialize A and b ...

auto result = MathLin::Solve(A, b);
if (result.IsDone())
{
  const MathUtils_Vector& x = *result.Solution;
  // Use solution x
}
```

For matrix right-hand sides (`SolveMultiple`, `SolveQRMultiple`), APIs return
`LinearMultipleResult` with `Solutions` (`MathUtils_Matrix`) instead of a single vector.

## Dependencies

The MathLin package depends on:
- MathUtils package for common types and utilities
- MathUtils_Matrix, MathUtils_Vector, MathUtils_IntegerVector from the MathUtils package

## Indexing

MathLin reads input vectors and matrices positionally, regardless of their lower bounds, and returns
zero-based results. Dimensions and positional indices use `size_t`; use `Size()`, `RowSize()`,
`ColSize()`, `At()`, and `ChangeAt()`. Input lower bounds are not propagated to results.
