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

#ifndef _MathSys_LinearAlgebra_HeaderFile
#define _MathSys_LinearAlgebra_HeaderFile

#include <MathUtils_Finite.hxx>
#include <MathLin_SVD.hxx>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>

namespace MathSys
{
namespace Utils
{

//! Relative size below which a singular value, a pivot or a sum is rounding.
constexpr double THE_RANK_TOL = 64.0 * std::numeric_limits<double>::epsilon();

//! Euclidean norm of theValue(0) .. theValue(theSize - 1) without avoidable overflow.
template <typename TheAccessor>
inline double EuclideanNorm(const size_t theSize, const TheAccessor& theValue)
{
  double aSum = 0.0;
  for (size_t anIndex = 0; anIndex < theSize; ++anIndex)
  {
    const double aValue = theValue(anIndex);
    aSum += aValue * aValue;
  }
  if (aSum > 1.0e-280 && aSum < 1.0e280)
  {
    return std::sqrt(aSum);
  }
  double aNorm = 0.0;
  for (size_t anIndex = 0; anIndex < theSize; ++anIndex)
  {
    aNorm = std::hypot(aNorm, theValue(anIndex));
  }
  return aNorm;
}

//! Accumulate a Euclidean norm without avoidable overflow or underflow.
inline double SafeNorm(const MathUtils_Vector& theVector)
{
  return EuclideanNorm(theVector.Size(),
                       [&](const size_t theIndex) { return theVector.At(theIndex); });
}

//! Result of SolveLinearized().
struct LinearStep
{
  MathUtils::Status               Status = MathUtils::Status::NotConverged;
  std::optional<MathUtils_Vector> Solution; //!< Set if status is OK
  size_t                          Rank = 0; //!< Rank of matrix, 0 if it was not decomposed
};

//! Divides each column by its norm; a zero column is left as it is.
//! @param[out] theScale divisors, one for each column
inline void ScaleColumns(MathUtils_Matrix& theMatrix, MathUtils_Vector& theScale)
{
  for (size_t aCol = 0; aCol < theMatrix.ColSize(); ++aCol)
  {
    double aNorm = 0.0;
    for (size_t aRow = 0; aRow < theMatrix.RowSize(); ++aRow)
    {
      aNorm = std::hypot(aNorm, theMatrix.At(aRow, aCol));
    }
    theScale.ChangeAt(aCol) = aNorm > 0.0 ? aNorm : 1.0;
    for (size_t aRow = 0; aRow < theMatrix.RowSize(); ++aRow)
    {
      theMatrix.ChangeAt(aRow, aCol) /= theScale.At(aCol);
    }
  }
}

//! Rank of a matrix with columns scaled to unit norm.
//! @return no value if decomposition fails
inline std::optional<size_t> ScaledRank(const MathUtils_Matrix& theMatrix,
                                        double                  theTolerance = THE_RANK_TOL)
{
  MathUtils_Vector aScale(theMatrix.ColSize());
  MathUtils_Matrix aScaled(theMatrix);
  ScaleColumns(aScaled, aScale);
  const MathLin::SVDResult aSVD = MathLin::SVD(aScaled, theTolerance);
  return aSVD.IsDone() ? std::optional<size_t>(aSVD.Rank) : std::nullopt;
}

//! Least squares solution by SVD; for a rank deficient matrix it is solution of least norm. Rank
//! does not depend on units of columns.
//! @param[in] theRankTolerance smallest singular value taken into account, relative to largest one
//! @return rank, and a solution if status is OK
inline LinearStep SolveLinearized(const MathUtils_Matrix& theA,
                                  const MathUtils_Vector& theB,
                                  double                  theRankTolerance = THE_RANK_TOL)
{
  const size_t     aN = theA.ColSize();
  MathUtils_Vector aScale(aN);
  MathUtils_Matrix aScaled(theA);
  ScaleColumns(aScaled, aScale);

  LinearStep               aResult;
  const MathLin::SVDResult aSVD = MathLin::SVD(aScaled, theRankTolerance);
  if (!aSVD.IsDone())
  {
    aResult.Status = aSVD.Status;
    return aResult;
  }
  aResult.Rank = aSVD.Rank;

  // Least norm solution depends on units, so a deficient matrix is solved without scaling.
  const bool              isFullRank = aResult.Rank == aN;
  MathUtils::LinearResult aSolution  = isFullRank ? MathLin::SolveSVD(aSVD, theB, theRankTolerance)
                                                  : MathLin::SolveSVD(theA, theB, theRankTolerance);
  aResult.Status                     = aSolution.Status;
  if (!aSolution.IsDone())
  {
    return aResult;
  }
  if (isFullRank)
  {
    for (size_t aCol = 0; aCol < aN; ++aCol)
    {
      aSolution.Solution->ChangeAt(aCol) /= aScale.At(aCol);
    }
    if (!MathUtils::IsFinite(*aSolution.Solution))
    {
      aResult.Status = MathUtils::Status::NumericalError;
      return aResult;
    }
  }
  aResult.Solution = std::move(aSolution.Solution);
  return aResult;
}

//! Applies Householder reflection of a column to columns after it and right hand side. Entries
//! below diagonal are destroyed.
//! @param[in,out] theA matrix, theNbRows * theNbCols elements by rows
//! @param[in,out] theB right hand side, theNbRows elements
//! @param[in] theCol column, below theNbRows and theNbCols
//! @param[in] theColumnNorm norm of column from diagonal on, positive
template <typename TheRows, typename TheCols>
inline void ReflectColumn(double*       theA,
                          double*       theB,
                          const TheRows theNbRows,
                          const TheCols theNbCols,
                          const size_t  theCol,
                          const double  theColumnNorm)
{
  const auto anA = [theA, theNbCols](const size_t theRow, const size_t theColumn) -> double& {
    return theA[theRow * theNbCols + theColumn];
  };
  const double aAlpha = std::copysign(theColumnNorm, anA(theCol, theCol));
  anA(theCol, theCol) += aAlpha;
  // Division by column norm prevents underflow of square.
  double aVNormSq = 0.0;
  for (size_t aRow = theCol; aRow < theNbRows; ++aRow)
  {
    anA(aRow, theCol) /= aAlpha;
    aVNormSq += anA(aRow, theCol) * anA(aRow, theCol);
  }
  for (size_t aNext = theCol + 1; aNext <= theNbCols; ++aNext)
  {
    double aDot = 0.0;
    for (size_t aRow = theCol; aRow < theNbRows; ++aRow)
    {
      aDot += anA(aRow, theCol) * (aNext < theNbCols ? anA(aRow, aNext) : theB[aRow]);
    }
    const double aFactor = 2.0 * aDot / aVNormSq;
    for (size_t aRow = theCol; aRow < theNbRows; ++aRow)
    {
      double& aValue = aNext < theNbCols ? anA(aRow, aNext) : theB[aRow];
      aValue -= aFactor * anA(aRow, theCol);
    }
  }
  anA(theCol, theCol) = -aAlpha;
}

//! Reduces a matrix of any rank to an upper triangle by Householder reflections, applied to right
//! hand side too. Entries below diagonal are destroyed.
//! @param[in,out] theA matrix
//! @param[in,out] theB right hand side, one element for each row
inline void ReduceToTriangle(MathUtils_Matrix& theA, MathUtils_Vector& theB)
{
  const size_t aNbRows = theA.RowSize();
  const size_t aNbCols = theA.ColSize();
  for (size_t aCol = 0; aCol < std::min(aNbRows, aNbCols); ++aCol)
  {
    const double aColumnNorm = EuclideanNorm(aNbRows - aCol, [&](const size_t theRow) {
      return theA.At(aCol + theRow, aCol);
    });
    if (aColumnNorm > 0.0)
    {
      ReflectColumn(&theA.ChangeAt(0, 0), &theB.ChangeAt(0), aNbRows, aNbCols, aCol, aColumnNorm);
    }
  }
}

//! Solves a system of full rank without heap memory. Sizes given as std::integral_constant let
//! compiler unroll loops.
//! @param[in,out] theA matrix, theNbRows * theNbCols elements by rows, destroyed
//! @param[in,out] theB right hand side, theNbRows elements, destroyed
//! @param[out] theX solution, theNbCols elements
//! @return false if matrix is not of full rank within rounding; theX is then not defined
template <typename TheRows, typename TheCols>
inline bool SolveFullRank(double*       theA,
                          double*       theB,
                          const TheRows theNbRows,
                          const TheCols theNbCols,
                          double*       theX)
{
  const auto anA = [theA, theNbCols](const size_t theRow, const size_t theCol) -> double& {
    return theA[theRow * theNbCols + theCol];
  };
  const double aLimit = THE_RANK_TOL * static_cast<double>(std::max<size_t>(theNbRows, theNbCols));
  if (theNbRows < theNbCols)
  {
    // Row scaling does not change minimum norm solution of a system of full row rank.
    for (size_t aRow = 0; aRow < theNbRows; ++aRow)
    {
      const double aNorm =
        EuclideanNorm(theNbCols, [&](const size_t theCol) { return anA(aRow, theCol); });
      if (!(aNorm > 0.0) || !std::isfinite(aNorm))
      {
        return false;
      }
      for (size_t aCol = 0; aCol < theNbCols; ++aCol)
      {
        anA(aRow, aCol) /= aNorm;
      }
      theB[aRow] /= aNorm;
    }
    // Modified Gram-Schmidt: rows become orthonormal and theB gets coordinates in that basis.
    for (size_t aRow = 0; aRow < theNbRows; ++aRow)
    {
      const double aNorm =
        EuclideanNorm(theNbCols, [&](const size_t theCol) { return anA(aRow, theCol); });
      if (!(aNorm > aLimit))
      {
        return false;
      }
      for (size_t aCol = 0; aCol < theNbCols; ++aCol)
      {
        anA(aRow, aCol) /= aNorm;
      }
      theB[aRow] /= aNorm;
      for (size_t aNext = aRow + 1; aNext < theNbRows; ++aNext)
      {
        double aDot = 0.0;
        for (size_t aCol = 0; aCol < theNbCols; ++aCol)
        {
          aDot += anA(aRow, aCol) * anA(aNext, aCol);
        }
        for (size_t aCol = 0; aCol < theNbCols; ++aCol)
        {
          anA(aNext, aCol) -= aDot * anA(aRow, aCol);
        }
        theB[aNext] -= aDot * theB[aRow];
      }
    }
    for (size_t aCol = 0; aCol < theNbCols; ++aCol)
    {
      double aValue = 0.0;
      for (size_t aRow = 0; aRow < theNbRows; ++aRow)
      {
        aValue += anA(aRow, aCol) * theB[aRow];
      }
      if (!std::isfinite(aValue))
      {
        return false;
      }
      theX[aCol] = aValue;
    }
    return true;
  }

  // Columns are scaled to unit norm; theX holds column norms until back substitution.
  for (size_t aCol = 0; aCol < theNbCols; ++aCol)
  {
    const double aNorm =
      EuclideanNorm(theNbRows, [&](const size_t theRow) { return anA(theRow, aCol); });
    if (!(aNorm > 0.0) || !std::isfinite(aNorm))
    {
      return false;
    }
    for (size_t aRow = 0; aRow < theNbRows; ++aRow)
    {
      anA(aRow, aCol) /= aNorm;
    }
    theX[aCol] = aNorm;
  }

  if (theNbRows == theNbCols)
  {
    for (size_t aCol = 0; aCol < theNbCols; ++aCol)
    {
      size_t aPivot = aCol;
      for (size_t aRow = aCol + 1; aRow < theNbRows; ++aRow)
      {
        if (std::abs(anA(aRow, aCol)) > std::abs(anA(aPivot, aCol)))
        {
          aPivot = aRow;
        }
      }
      if (!(std::abs(anA(aPivot, aCol)) > aLimit))
      {
        return false;
      }
      if (aPivot != aCol)
      {
        for (size_t aNext = aCol; aNext < theNbCols; ++aNext)
        {
          std::swap(anA(aPivot, aNext), anA(aCol, aNext));
        }
        std::swap(theB[aPivot], theB[aCol]);
      }
      for (size_t aRow = aCol + 1; aRow < theNbRows; ++aRow)
      {
        const double aFactor = anA(aRow, aCol) / anA(aCol, aCol);
        for (size_t aNext = aCol + 1; aNext < theNbCols; ++aNext)
        {
          anA(aRow, aNext) -= aFactor * anA(aCol, aNext);
        }
        theB[aRow] -= aFactor * theB[aCol];
      }
    }
  }
  else
  {
    for (size_t aCol = 0; aCol < theNbCols; ++aCol)
    {
      const double aColumnNorm = EuclideanNorm(theNbRows - aCol, [&](const size_t theRow) {
        return anA(aCol + theRow, aCol);
      });
      if (!(aColumnNorm > aLimit))
      {
        return false;
      }
      ReflectColumn(theA, theB, theNbRows, theNbCols, aCol, aColumnNorm);
    }
  }

  for (size_t aCol = theNbCols; aCol-- > 0;)
  {
    double aValue = theB[aCol];
    for (size_t aNext = aCol + 1; aNext < theNbCols; ++aNext)
    {
      aValue -= anA(aCol, aNext) * theB[aNext];
    }
    theB[aCol] = aValue / anA(aCol, aCol);
  }
  for (size_t aCol = 0; aCol < theNbCols; ++aCol)
  {
    theX[aCol] = theB[aCol] / theX[aCol];
    if (!std::isfinite(theX[aCol]))
    {
      return false;
    }
  }
  return true;
}

//! SolveFullRank() for sizes known at run time; small sizes are passed on as constants.
inline bool SolveFullRank(double*      theA,
                          double*      theB,
                          const size_t theNbRows,
                          const size_t theNbCols,
                          double*      theX)
{
  const std::integral_constant<size_t, 1> anOne;
  const std::integral_constant<size_t, 2> aTwo;
  const std::integral_constant<size_t, 3> aThree;
  const std::integral_constant<size_t, 4> aFour;
  if (theNbRows == theNbCols)
  {
    switch (theNbRows)
    {
      case 2:
        return SolveFullRank(theA, theB, aTwo, aTwo, theX);
      case 3:
        return SolveFullRank(theA, theB, aThree, aThree, theX);
      case 4:
        return SolveFullRank(theA, theB, aFour, aFour, theX);
      default:
        break;
    }
  }
  else if (theNbRows == 1 && theNbCols == 2)
  {
    return SolveFullRank(theA, theB, anOne, aTwo, theX);
  }
  else if (theNbRows == 3 && theNbCols == 4)
  {
    return SolveFullRank(theA, theB, aThree, aFour, theX);
  }
  return SolveFullRank<size_t, size_t>(theA, theB, theNbRows, theNbCols, theX);
}

} // namespace Utils
} // namespace MathSys

#endif // _MathSys_LinearAlgebra_HeaderFile
