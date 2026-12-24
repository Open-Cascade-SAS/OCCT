# MathOpt Package

The MathOpt package provides optimization and minimization algorithms for scalar and vector functions in the OCCT mathematical library.

## Algorithms

### 1D Minimization (MathOpt_Brent.hxx)

- **Brent**: Combines golden-section search with parabolic interpolation for bounded 1D minimization
- **BrentWithBracket**: Automatic bracket search followed by Brent's method
- **SampledBrent** (MathOpt_SampledBrent.hxx): Global minimum on an interval from uniform samples
  refined by Brent's method

### Gradient-Free N-D Optimization

- **Powell** (MathOpt_Powell.hxx): Conjugate direction method without derivatives
- **PSO** (MathOpt_PSO.hxx): Particle Swarm Optimization for global search
- **DifferentialEvolution** (MathOpt_GlobOpt.hxx): Evolutionary algorithm for global optimization
- **MultiStart** (MathOpt_GlobOpt.hxx): Multiple local searches from random starts
- **Lipschitz** (MathOpt_Lipschitz.hxx): Deterministic global minimization of a Lipschitz
  continuous function on a box

### Gradient-Based N-D Optimization

- **BFGS** (MathOpt_BFGS.hxx): Quasi-Newton method with a Wolfe line search
- **L-BFGS** (MathOpt_BFGS.hxx): Limited-memory BFGS for large-scale problems
- **FRPR** (MathOpt_FRPR.hxx): Fletcher-Reeves-Polak-Ribiere conjugate gradient
- **Newton** (MathOpt_Newton.hxx): Hessian-based method with line search

### Constrained Optimization

- **Uzawa** (MathOpt_Uzawa.hxx): Constrained least squares with equality/inequality constraints

## Usage

All algorithms are implemented as template functions in the `MathOpt` namespace:

```cpp
#include <MathOpt_BFGS.hxx>

// Define function with Value and Gradient methods
class MyFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF);
  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad);
};

// Use BFGS optimization
MyFunction aFunc;
MathUtils_Vector aStart(size_t{2});
aStart[0] = 0.0;
aStart[1] = 0.0;

MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart);
if (aResult.IsDone())
{
  const MathUtils_Vector& aSolution = *aResult.Solution;
  double aMinValue = *aResult.Value;
}
```

## Dependencies

- MathUtils_Types.hxx - Common types (Status, Result structs)
- MathUtils_Config.hxx - Configuration structures
- MathUtils_Core.hxx - Core utilities
- MathUtils_Deriv.hxx - Numerical differentiation
- MathUtils_Bracket.hxx - Bracket finding utilities
- MathLin_*.hxx - Linear algebra solvers

MathOpt reads input vectors positionally, regardless of their lower bounds, and returns zero-based
result vectors. Dimensions and indices use `size_t`; bounded iteration counters stored in
configurations and results use `uint32_t`.

`PSO`, `DifferentialEvolution`, `MultiStart`, and `PSOHybrid` treat lower and upper vectors as
inclusive box bounds; objective callbacks are evaluated only inside that box. Stochastic candidate
evaluations that report failure are rejected without invalidating an existing finite best candidate.
If PSO or Differential Evolution exhausts `MaxIterations` before its stopping criterion, the result
has status `MaxIterations` while retaining the best-so-far `Solution` and `Value`. PSO evaluates the
callback at the clamped position of a seed particle. With `PSOConfig::TrustSeedValues`, the optional
`Value` of a seed inside of the bounds is used instead.

`Config::Tolerance`, `Config::XTolerance`, and `Config::FTolerance` are independent after
construction. Assigning one field does not update the others.

For BFGS, `FTolerance` is the absolute gradient-norm tolerance. If the coordinate step reaches
`XTolerance`, `RelativeTolerance` additionally scales the initial gradient norm; a small objective
change alone is not treated as convergence because it depends on the arbitrary objective offset.
