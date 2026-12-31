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

#ifndef _MathLin_Utils_HeaderFile
#define _MathLin_Utils_HeaderFile

#include <MathUtils_Core.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace MathLin
{

//! Absolute pivot limit for badly scaled systems, in matrix element units.
inline constexpr double THE_ABSOLUTE_MIN_PIVOT = 1.0e-20;

namespace Utils
{

//! Default relative pivot and rank tolerance.
inline constexpr double THE_PIVOT_TOLERANCE = 1.0e-15;

//! Default relative singular value cutoff of SolveSVD() and PseudoInverse().
inline constexpr double THE_SVD_SOLVE_CUTOFF = 1.0e-6;

//! Smallest and largest pivot magnitude of a factorization.
struct PivotRange
{
  double Min = std::numeric_limits<double>::max(); //!< smallest magnitude
  double Max = 0.0;                                //!< largest magnitude

  //! Adds magnitude of a pivot.
  void Add(const double theAbsPivot)
  {
    Max = std::max(Max, theAbsPivot);
    Min = std::min(Min, theAbsPivot);
  }

  //! Returns Max / Min, or no value if it is not finite. Needs at least one pivot.
  std::optional<double> ConditionEstimate() const
  {
    const double aRatio = Max / Min;
    return std::isfinite(aRatio) ? std::optional<double>(aRatio) : std::nullopt;
  }
};

//! Accumulates a Euclidean norm without forming overflow-prone squares.
//! @return false if the value or accumulation state is not finite
inline bool AccumulateNorm(double theValue, double& theScale, double& theSumSquares)
{
  if (!std::isfinite(theValue) || !std::isfinite(theScale) || !std::isfinite(theSumSquares))
  {
    return false;
  }
  const double anAbs = std::abs(theValue);
  if (anAbs == 0.0)
  {
    return true;
  }
  if (theScale < anAbs)
  {
    const double aRatio = theScale / anAbs;
    theSumSquares       = 1.0 + theSumSquares * aRatio * aRatio;
    theScale            = anAbs;
  }
  else
  {
    const double aRatio = anAbs / theScale;
    theSumSquares += aRatio * aRatio;
  }
  return std::isfinite(theScale) && std::isfinite(theSumSquares);
}

//! Returns the accumulated norm, or no value if the state or result is not finite.
inline std::optional<double> Norm(double theScale, double theSumSquares)
{
  if (!std::isfinite(theScale) || !std::isfinite(theSumSquares) || theScale < 0.0
      || theSumSquares < 0.0)
  {
    return std::nullopt;
  }
  const double aNorm = theScale == 0.0 ? 0.0 : theScale * std::sqrt(theSumSquares);
  return std::isfinite(aNorm) ? std::optional<double>(aNorm) : std::nullopt;
}

//! Computes ||A*x - b||_2 using scaled norm accumulation.
//! Returns no value for incompatible dimensions or non-finite arithmetic.
inline std::optional<double> ResidualNorm(const MathUtils_Matrix& theA,
                                          const MathUtils_Vector& theX,
                                          const MathUtils_Vector& theB)
{
  if (theA.ColSize() != theX.Size() || theA.RowSize() != theB.Size())
  {
    return std::nullopt;
  }

  double aScale      = 0.0;
  double aSumSquares = 1.0;
  for (size_t i = 0; i < theA.RowSize(); ++i)
  {
    double aResidual = -theB.At(i);
    for (size_t j = 0; j < theA.ColSize(); ++j)
    {
      aResidual = std::fma(theA.At(i, j), theX.At(j), aResidual);
    }
    if (!AccumulateNorm(aResidual, aScale, aSumSquares))
    {
      return std::nullopt;
    }
  }
  return Norm(aScale, aSumSquares);
}

//! Returns max(theTolerance, theDimension * machine epsilon).
//! @return no value if tolerance is negative or not finite
inline std::optional<double> RelativeTolerance(double theTolerance, size_t theDimension)
{
  if (!std::isfinite(theTolerance) || theTolerance < 0.0)
  {
    return std::nullopt;
  }
  const double anArithmeticFloor =
    MathUtils::THE_EPSILON * static_cast<double>(std::max<size_t>(1, theDimension));
  return std::max(theTolerance, anArithmeticFloor);
}

} // namespace Utils
} // namespace MathLin

#endif // _MathLin_Utils_HeaderFile
