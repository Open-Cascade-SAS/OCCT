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

#ifndef _MathUtils_Gauss_HeaderFile
#define _MathUtils_Gauss_HeaderFile

#include <Standard_Macro.hxx>
#include <MathUtils_Vector.hxx>

#include <cstddef>

namespace MathUtils
{

//! Largest number of points of tabulated Gauss-Legendre rules.
inline constexpr int THE_GAUSS_TABLE_MAX_ORDER = 61;

//! Non-negative half of a symmetric rule on [-1, 1] in tables, largest point first.
//! A rule of n points has (n + 1) / 2 values; for odd n last point is zero.
class QuadratureHalfRule
{
public:
  //! Creates an empty rule, which means that a rule is not tabulated.
  QuadratureHalfRule() = default;

  //! Refers to theNbValues values of static tables, starting from index theStart.
  template <size_t theSize>
  QuadratureHalfRule(const double (&thePoints)[theSize],
                     const double (&theWeights)[theSize],
                     const size_t theStart,
                     const size_t theNbValues)
      : myPoints(thePoints + theStart),
        myWeights(theWeights + theStart),
        myNbValues(theNbValues)
  {
  }

  //! Returns number of values, zero if rule is not tabulated.
  size_t NbValues() const { return myNbValues; }

  //! Returns non-negative point theIndex, less than NbValues().
  double HalfPoint(const size_t theIndex) const { return myPoints[theIndex]; }

  //! Returns weight of non-negative point theIndex, less than NbValues().
  double HalfWeight(const size_t theIndex) const { return myWeights[theIndex]; }

  //! Returns point theIndex of full rule of theNbPoints points in ascending order.
  double Point(const size_t theIndex, const size_t theNbPoints) const
  {
    return theIndex < theNbPoints / 2 ? -myPoints[theIndex] : myPoints[theNbPoints - 1 - theIndex];
  }

  //! Returns weight of point theIndex of full rule of theNbPoints points.
  double Weight(const size_t theIndex, const size_t theNbPoints) const
  {
    return myWeights[theIndex < myNbValues ? theIndex : theNbPoints - 1 - theIndex];
  }

private:
  const double* myPoints   = nullptr; //!< first point in table
  const double* myWeights  = nullptr; //!< first weight in table
  size_t        myNbValues = 0;       //!< number of points and of weights
};

//! Tabulated Gauss-Legendre rule; empty if theOrder is not in [1, THE_GAUSS_TABLE_MAX_ORDER].
Standard_EXPORT QuadratureHalfRule GetGaussHalfRule(size_t theOrder);

//! Gauss-Legendre points (ascending on [-1, 1]) and weights; tabulated or computed.
//! @param[in] theOrder number of quadrature points (>= 1)
//! @param[out] thePoints points array of size theOrder
//! @param[out] theWeights weights array of size theOrder
//! @return true if points/weights are available
Standard_EXPORT bool GetGaussPointsAndWeights(size_t            theOrder,
                                              MathUtils_Vector& thePoints,
                                              MathUtils_Vector& theWeights);

//! As above, but in symmetric order: non-negative points from largest one, then negated ones.
Standard_EXPORT bool GetSymmetricGaussPointsAndWeights(size_t            theOrder,
                                                       MathUtils_Vector& thePoints,
                                                       MathUtils_Vector& theWeights);

//! Computes a Gauss-Legendre rule by Golub-Welsch, without table.
//! @param[in] theOrder number of quadrature points (>= 1)
//! @param[out] thePoints points array of size theOrder, ascending on [-1, 1]
//! @param[out] theWeights weights array of size theOrder
//! @return false for invalid arguments or if eigenvalue iteration failed
Standard_EXPORT bool ComputeGaussPointsAndWeights(size_t            theOrder,
                                                  MathUtils_Vector& thePoints,
                                                  MathUtils_Vector& theWeights);

} // namespace MathUtils

#endif // _MathUtils_Gauss_HeaderFile
