# MathUtils Package

Core utilities and helper functions for modern math solvers in OCCT.

## Overview

The MathUtils package provides foundational utilities used by all other modern math packages:
- **MathPoly** - Polynomial solvers
- **MathLin** - Linear algebra
- **MathOpt** - Optimization/Minimization
- **MathRoot** - Root finding
- **MathInteg** - Integration
- **MathSys** - Nonlinear systems

## Contents

### Types and Configuration
- `MathUtils_Types.hxx` - Common result types and status enums
- `MathUtils_Config.hxx` - Solver configuration structures and shared constants

### Core Utilities
- `MathUtils_Core.hxx` - Mathematical constants and helper functions
- `MathUtils_Domain.hxx` - 1D parameter domain (contains/clamp/normalize checks)
- `MathUtils_Bracket.hxx` - Root and minimum bracketing algorithms (including bounded options for minima)
- `MathUtils_Gauss.hxx` - Gauss-Legendre quadrature points and weights (orders >= 1)
- `MathUtils_Deriv.hxx` - Numerical differentiation utilities
- `MathUtils_Finite.hxx` - Finiteness test of vectors and matrices
- `MathUtils_Poly.hxx` - Depressed form of cubic and quartic polynomials

### Gauss-Kronrod Weights
- `MathUtils_GaussKronrodWeights.hxx/.cxx` - Access to Gauss-Kronrod quadrature weights

### Functors
- `MathUtils_FunctorScalar.hxx` - Lambda wrappers of a scalar (1D) function, with or without derivative
- `MathUtils_FunctorVector.hxx` - Vector (N-D) function functors

## Usage

All utilities are in the `MathUtils` namespace:

```cpp
#include <MathUtils_Core.hxx>

// Use constants
double x = MathUtils::THE_PI;

// Check convergence
bool converged = MathUtils::IsWithinTolerance(xOld, xNew, 1e-8, 1e-8);
```

### Functor Usage

```cpp
#include <MathUtils_FunctorScalar.hxx>
#include <MathRoot_Brent.hxx>

auto func = MathUtils::MakeScalar([](double x, double& y) {
  y = x * x - 2.0;
  return true;
});
auto result = MathRoot::Brent(func, 0.0, 2.0);  // Find sqrt(2)
```

## Key Types

### Status Enum
```cpp
enum class Status {
  OK,
  NotConverged,
  MaxIterations,
  NumericalError,
  InvalidInput,
  InfiniteSolutions,
  NoSolution,
  Singular,
  NonDescentDirection,
  CallbackError,
  UserAborted
};
```

Note: specialized `MathSys` 2D/3D/4D Newton solvers also use `MathUtils::Status`
via `MathSys_NewtonTypes.hxx`.

### Result Types
- `ScalarResult` - For 1D root finding results
- `VectorResult` - For N-D optimization results
- `LinearMultipleResult` - For linear systems with matrix right-hand side (`AX=B`)
- `IntegResult` - For integration results with error estimate

### Configuration
```cpp
struct Config {
  uint32_t MaxIterations     = 100;
  double   Tolerance         = 1.0e-10;
  double   XTolerance        = 1.0e-10;
  double   FTolerance        = 1.0e-10;
  double   RelativeTolerance = 1.0e-10;
  double   StepMin           = Precision::Computational();
};
```

Solver iteration limits and stored iteration counters use `uint32_t`. Collection dimensions,
indices, and evaluation counts use `size_t`.

## Design Principles

1. **Template-based** - No virtual dispatch overhead
2. **Header-only** - Most utilities are header-only templates; the quadrature tables and the
   matrix operations are compiled
3. **Constexpr** - Constants are compile-time evaluated
4. **Status-based failures** - Numerical and callback failures are reported through result statuses
