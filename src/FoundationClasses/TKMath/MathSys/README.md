# MathSys Package

## Overview

The MathSys package provides algorithms for solving systems of nonlinear equations.
These solvers are used by geometric algorithms for extrema, projection, and intersection tasks.

## Available Algorithms

### Newton-Raphson Method (`MathSys_Newton.hxx`)

`MathSys::Newton()` and `MathSys::NewtonBounded()` solve `F(x) = 0`, or reduce `|F(x)|`, for any
number of equations and unknowns. Each iteration follows the dogleg path between the steepest
descent step and the Newton step (minimum norm or least squares if the Jacobian is not square or
singular) inside a trust radius. A trial point at which the function fails shortens the step.

`MathSys::NewtonConfig` selects the acceptance condition:

- `Acceptance::Residual`: the residual is within `FTolerance` and the last step is within
  the step tolerance.
- `Acceptance::ResidualAndStep`: as `Residual`, but the Newton step must be within the step
  tolerance also at the start.
- `Acceptance::Step`: every component of the Newton step is within its tolerance, or the residual
  cannot be decreased inside the bounds. Check `IsRoot` if a root is required.

`MaxStepFraction` limits each step to a fraction of the width of the bounds. The result reports
`IsRoot`, `IsStationary`, the norms of the residual and of the last step, and the rank of the
Jacobian if it is requested.

```cpp
#include <MathSys_Newton.hxx>

MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
aConfig.MaxStepFraction = 0.25;
const MathSys::SystemResult aResult =
  MathSys::NewtonBounded(aFunc, aStart, aLower, anUpper, aTolX, aConfig);
```

### Optimized 2D Newton Solvers (`MathSys_Newton2D.hxx`)

Specialized 2D solvers target compact, allocation-free execution for common CAD kernels.

**Features:**
- Zero allocation overhead (no `MathUtils_Vector`/`MathUtils_Matrix` in iteration loop)
- Direct 2x2 solve path
- Overflow-safe residual norm convergence checks
- Step limiting to prevent wild oscillations
- Least norm step for a singular Jacobian
- Armijo backtracking line search for symmetric mode

**Functions:**
- `MathSys::Solve2D()` - General 2D Newton solver
- `MathSys::Solve2DSymmetric()` - 2D solver with line search for symmetric Jacobian systems

**Usage Example (2D):**
```cpp
#include <MathSys_Newton2D.hxx>

MySymmetricFunc aFunc;

MathSys::NewtonBoundsN<2> aBounds;
aBounds.Min = {-10.0, -10.0};
aBounds.Max = {10.0, 10.0};

MathSys::NewtonOptions aOptions;
aOptions.FTolerance      = 1.0e-10;
aOptions.MaxIterations    = 100;
aOptions.EnableLineSearch = true;

const MathSys::NewtonResultN<2> aResult =
  MathSys::Solve2DSymmetric(aFunc, {0.0, 0.0}, aBounds, aOptions);
if (aResult.IsDone())
{
  const double aU = aResult.X[0];
  const double aV = aResult.X[1];
}
```

### Optimized 3D Newton Solvers (`MathSys_Newton3D.hxx`)

3D solvers cover constrained geometric systems such as curve-surface extrema.

**Features:**
- Zero allocation overhead in core iteration path
- Elimination with row scaling and partial pivoting
- Overflow-safe residual norm convergence checks
- Step limiting for stability
- Least norm step for a singular Jacobian
- Specialized curve-surface extrema formulation

**Functions:**
- `MathSys::Solve3D()` - General 3D Newton solver
- `MathSys::SolveCurveSurfaceExtrema3D()` - Specialized curve-surface extrema solver

**Usage Example (General 3D):**
```cpp
#include <MathSys_Newton3D.hxx>

MyFunc3D aFunc;

MathSys::NewtonBoundsN<3> aBounds;
aBounds.Min = {-100.0, -100.0, -100.0};
aBounds.Max = {100.0, 100.0, 100.0};

MathSys::NewtonOptions aOptions;
aOptions.FTolerance   = 1.0e-10;
aOptions.MaxIterations = 100;

const MathSys::NewtonResultN<3> aResult =
  MathSys::Solve3D(aFunc, {1.0, 2.0, 3.0}, aBounds, aOptions);
if (aResult.IsDone())
{
  const double aX1 = aResult.X[0];
  const double aX2 = aResult.X[1];
  const double aX3 = aResult.X[2];
}
```

**Usage Example (Curve-Surface Extrema):**
```cpp
#include <MathSys_Newton3D.hxx>

CurveEval aCurve;
SurfaceEval aSurface;

MathSys::NewtonBoundsN<3> aBounds;
aBounds.Min = {tMin, uMin, vMin};
aBounds.Max = {tMax, uMax, vMax};

MathSys::NewtonOptions aOptions;
aOptions.FTolerance   = tolerance;
aOptions.MaxIterations = maxIter;

const MathSys::NewtonResultN<3> aResult =
  MathSys::SolveCurveSurfaceExtrema3D(aCurve, aSurface, {t0, u0, v0}, aBounds, aOptions);
```

### Optimized 4D Newton Solvers (`MathSys_Newton4D.hxx`)

4D solvers handle coupled geometric systems such as surface-surface extrema.

**Features:**
- Zero allocation overhead in iteration loop
- Gaussian elimination with partial pivoting for 4x4 systems
- Overflow-safe residual norm convergence checks
- Step limiting
- Least norm step for a singular Jacobian
- Specialized surface-surface extrema system with structured Jacobian blocks

**Functions:**
- `MathSys::Solve4D()` - General 4D Newton solver
- `MathSys::SolveSurfaceSurfaceExtrema4D()` - Specialized surface-surface extrema solver

**Usage Example (General 4D):**
```cpp
#include <MathSys_Newton4D.hxx>

MyFunc4D aFunc;

MathSys::NewtonBoundsN<4> aBounds;
aBounds.Min = {-10.0, -10.0, -10.0, -10.0};
aBounds.Max = {10.0, 10.0, 10.0, 10.0};

MathSys::NewtonOptions aOptions;
aOptions.FTolerance   = 1.0e-10;
aOptions.MaxIterations = 100;

const MathSys::NewtonResultN<4> aResult =
  MathSys::Solve4D(aFunc, {0.0, 0.0, 0.0, 0.0}, aBounds, aOptions);
```

**Usage Example (Surface-Surface Extrema):**
```cpp
#include <MathSys_Newton4D.hxx>

SurfaceEval1 aSurf1;
SurfaceEval2 aSurf2;

MathSys::NewtonBoundsN<4> aBounds;
aBounds.Min = {u1Min, v1Min, u2Min, v2Min};
aBounds.Max = {u1Max, v1Max, u2Max, v2Max};

MathSys::NewtonOptions aOptions;
aOptions.FTolerance   = tolerance;
aOptions.MaxIterations = maxIter;

const MathSys::NewtonResultN<4> aResult =
  MathSys::SolveSurfaceSurfaceExtrema4D(aSurf1, aSurf2, {u1_0, v1_0, u2_0, v2_0}, aBounds, aOptions);
```

### Levenberg-Marquardt Algorithm (`MathSys_LevenbergMarquardt.hxx`)

Levenberg-Marquardt targets nonlinear least-squares problems by minimizing `||F(X)||^2`.
It uses damped Gauss-Newton steps and adjusts the damping from the reduction in residual norm.

**Features:**
- Adaptive damping to stabilize updates
- Works with the generic vector interface
- Bounded variant with projected-gradient stationarity checks

## Interface Styles and Return Types

MathSys exposes two interface styles:

- Generic vector API:
  - Headers: `MathSys_Newton.hxx`, `MathSys_LevenbergMarquardt.hxx`
  - Uses `MathUtils_Vector`/`MathUtils_Matrix`-based interfaces
  - Returns `MathSys::SystemResult`

- Specialized small-dimension API:
  - Headers: `MathSys_Newton2D.hxx`, `MathSys_Newton3D.hxx`, `MathSys_Newton4D.hxx`
  - Uses scalar callables + fixed-size arrays
  - Returns `MathSys::NewtonResultN<N>`

Shared specialized API types are defined in `MathSys_NewtonTypes.hxx`:
- `MathUtils::Status`
- `MathSys::NewtonResultN<N>`
- `MathSys::NewtonBoundsN<N>`, passed as `std::optional`; `std::nullopt` means no bounds
- `MathSys::NewtonOptions`

## Convergence Notes

- Specialized solvers use strict residual-based convergence (`ResidualNorm <= FTolerance`).
- Step-size stagnation alone does not produce `Status::OK` status.
- `Solve2DSymmetric()` uses Armijo backtracking with directional derivative based on `J^T * F`.
- Levenberg-Marquardt combines absolute and relative residual tolerances and treats `StepMin` as
  the minimum step threshold for stagnation checks.
- Bounded Levenberg-Marquardt reports stationarity using the projected gradient at active bounds.
- `SystemResult::Rank` is set only if `IsRankRequired` is set in `LMConfig` or `NewtonConfig`.

## Dependencies

- `MathUtils` - common utilities, numeric types, and generic solver support
- `gp` package - geometric point/vector primitives for extrema-specialized solvers

Generic solver vectors, matrices, and results are zero-based. Dimensions and positional indices use
`size_t`; iteration limits and stored iteration counters use `uint32_t`.
