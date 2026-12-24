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

#ifndef _MathLin_Skyline_HeaderFile
#define _MathLin_Skyline_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathUtils_Types.hxx>
#include <MathLin_Utils.hxx>
#include <MathUtils_IntegerVector.hxx>
#include <MathUtils_Vector.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace MathLin
{
using MathUtils::LinearResult;
using MathUtils::Status;

//! @name Symmetric skyline (variable band) storage
//!
//! A symmetric n x n matrix is stored by rows of its lower triangle. Row i holds contiguous entries
//! from its first stored column to diagonal; entries before that column are zero.
//!
//! theRowEnds(i) is total number of values stored in rows 0..i. Diagonal element of row i is at
//! zero-based position theRowEnds(i) - 1. Length of row i must be in range [1, i + 1].
//!
//! @code
//!   // | 4 2 0 |
//!   // | 2 5 1 |    values  = { 4, 2, 5, 1, 6 }
//!   // | 0 1 6 |    rowEnds = { 1, 3, 5 }
//! @endcode
//!
//! Decomposition A = L * D * L^T without pivoting keeps storage profile: off-diagonal positions
//! hold unit lower triangular L, diagonal positions hold D.
//! Vectors may have any lower bound.

//! Result of decomposition of a symmetric skyline matrix.
//! Assignment requires results of equal dimensions.
struct SkylineResult
{
  MathUtils::Status                      Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Vector>        Factor;  //!< L and D in profile of input
  std::optional<MathUtils_IntegerVector> RowEnds; //!< Profile, see storage description

  //! Returns true if decomposition succeeded.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  //! Same as IsDone().
  explicit operator bool() const { return IsDone(); }
};

//! Decomposes a symmetric skyline matrix as L * D * L^T without pivoting.
//! @param theValues stored values of matrix, see storage description
//! @param theRowEnds cumulative row lengths
//! @param theMinPivot absolute limit: matrix is singular if |D(i)| <= theMinPivot. Scale a matrix
//!   with very small elements before decomposition
//! @return decomposition; InvalidInput for a bad profile, non-finite values or a negative limit;
//!   NumericalError if factor is not finite
inline SkylineResult DecomposeSkyline(const MathUtils_Vector&        theValues,
                                      const MathUtils_IntegerVector& theRowEnds,
                                      double theMinPivot = THE_ABSOLUTE_MIN_PIVOT)
{
  SkylineResult aResult;

  const size_t aN       = theRowEnds.Size();
  size_t       aPrevEnd = 0;
  for (size_t i = 0; i < aN; ++i)
  {
    const int anEnd = theRowEnds.At(i);
    if (anEnd < 0 || static_cast<size_t>(anEnd) <= aPrevEnd
        || static_cast<size_t>(anEnd) - aPrevEnd > i + 1)
    {
      aResult.Status = Status::InvalidInput;
      return aResult;
    }
    aPrevEnd = static_cast<size_t>(anEnd);
  }
  if (aN == 0 || theValues.Size() != aPrevEnd || !(theMinPivot >= 0.0)
      || !MathUtils::IsFinite(theValues))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }

  MathUtils_Vector aFactor(theValues);
  size_t           aStart = 0;
  for (size_t j = 0; j < aN; ++j)
  {
    const size_t anEnd     = static_cast<size_t>(theRowEnds.At(j));
    const size_t aDiagonal = anEnd - 1;
    const size_t aFirstCol = j + 1 - (anEnd - aStart);

    // Reduction of off-diagonal elements of row j.
    for (size_t i = aFirstCol + 1; i < j; ++i)
    {
      const size_t aPosition = aStart + (i - aFirstCol);
      const size_t aRowEnd   = static_cast<size_t>(theRowEnds.At(i));
      const size_t aRowLen   = aRowEnd - static_cast<size_t>(theRowEnds.At(i - 1));
      const size_t anOverlap = std::min(aRowLen - 1, i - aFirstCol);
      if (anOverlap > 0)
      {
        double aDot = 0.0;
        for (size_t k = 0; k < anOverlap; ++k)
        {
          aDot =
            aDot + aFactor.At(aPosition - anOverlap + k) * aFactor.At(aRowEnd - 1 - anOverlap + k);
        }
        aFactor.ChangeAt(aPosition) = aFactor.At(aPosition) - aDot;
      }
    }

    // Scaling by previous diagonal elements and reduction of diagonal element of row j.
    for (size_t aPosition = aStart; aPosition < aDiagonal; ++aPosition)
    {
      const size_t aColumn        = aFirstCol + (aPosition - aStart);
      const double aPivot         = aFactor.At(static_cast<size_t>(theRowEnds.At(aColumn)) - 1);
      const double aValue         = aFactor.At(aPosition);
      aFactor.ChangeAt(aPosition) = aValue / aPivot;
      aFactor.ChangeAt(aDiagonal) = aFactor.At(aDiagonal) - aValue * aFactor.At(aPosition);
    }

    // Diagonal element is final here; later rows and solve divide by it.
    if (std::abs(aFactor.At(aDiagonal)) <= theMinPivot)
    {
      aResult.Status = Status::Singular;
      return aResult;
    }
    aStart = anEnd;
  }

  if (!MathUtils::IsFinite(aFactor))
  {
    aResult.Status = Status::NumericalError;
    return aResult;
  }

  aResult.Factor.emplace(std::move(aFactor));
  aResult.RowEnds.emplace(theRowEnds);
  aResult.Status = Status::OK;
  return aResult;
}

//! Solves Ax = b in place without allocation; non-finite entries propagate.
//! @param theDecomposition successful result of DecomposeSkyline()
//! @param theVector right-hand side on input, solution on output
//! @return OK; NumericalError if solution is not finite; InvalidInput for a wrong vector size or
//!   status of a failed decomposition, theVector is then unchanged
inline MathUtils::Status SolveSkylineInPlace(const SkylineResult& theDecomposition,
                                             MathUtils_Vector&    theVector)
{
  if (!theDecomposition.IsDone())
  {
    return theDecomposition.Status;
  }

  const MathUtils_Vector&        aFactor  = *theDecomposition.Factor;
  const MathUtils_IntegerVector& aRowEnds = *theDecomposition.RowEnds;
  const size_t                   aN       = aRowEnds.Size();
  if (theVector.Size() != aN)
  {
    return Status::InvalidInput;
  }

  // Forward substitution with L.
  size_t aStart = 0;
  for (size_t j = 0; j < aN; ++j)
  {
    const size_t anEnd     = static_cast<size_t>(aRowEnds.At(j));
    const size_t aFirstCol = j + 1 - (anEnd - aStart);
    double       aDot      = 0.0;
    for (size_t k = 0; aStart + k + 1 < anEnd; ++k)
    {
      aDot = aDot + aFactor.At(aStart + k) * theVector.At(aFirstCol + k);
    }
    theVector.ChangeAt(j) = theVector.At(j) - aDot;
    aStart                = anEnd;
  }

  // Division by D.
  for (size_t i = 0; i < aN; ++i)
  {
    theVector.ChangeAt(i) = theVector.At(i) / aFactor.At(static_cast<size_t>(aRowEnds.At(i)) - 1);
  }

  // Back substitution with L^T, one column of L^T at a time.
  for (size_t aRow = aN; aRow-- > 1;)
  {
    const double aValue    = theVector.At(aRow);
    const size_t aRowStart = static_cast<size_t>(aRowEnds.At(aRow - 1));
    const size_t anEnd     = static_cast<size_t>(aRowEnds.At(aRow));
    const size_t aFirstCol = aRow + 1 - (anEnd - aRowStart);
    for (size_t k = 0; aRowStart + k + 1 < anEnd; ++k)
    {
      theVector.ChangeAt(aFirstCol + k) =
        theVector.At(aFirstCol + k) - aFactor.At(aRowStart + k) * aValue;
    }
  }

  return MathUtils::IsFinite(theVector) ? Status::OK : Status::NumericalError;
}

//! Solves Ax = b from a skyline decomposition.
//! @param theDecomposition successful result of DecomposeSkyline()
//! @param theB right-hand side vector
//! @return solution; InvalidInput for a wrong size or non-finite entries; status of a failed
//!   decomposition
inline LinearResult SolveSkyline(const SkylineResult&    theDecomposition,
                                 const MathUtils_Vector& theB)
{
  LinearResult aResult;
  if (!theDecomposition.IsDone())
  {
    aResult.Status = theDecomposition.Status;
    return aResult;
  }
  if (theB.Size() != theDecomposition.RowEnds->Size() || !MathUtils::IsFinite(theB))
  {
    aResult.Status = Status::InvalidInput;
    return aResult;
  }
  aResult.Solution.emplace(theB.Size());
  for (size_t i = 0; i < theB.Size(); ++i)
  {
    (*aResult.Solution)[i] = theB.At(i);
  }
  aResult.Status = SolveSkylineInPlace(theDecomposition, *aResult.Solution);
  return aResult;
}

} // namespace MathLin

#endif // _MathLin_Skyline_HeaderFile
