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

#ifndef _MathPoly_Types_HeaderFile
#define _MathPoly_Types_HeaderFile

#include <MathUtils_Types.hxx>

#include <array>
#include <complex>
#include <cstddef>
#include <cstdint>

namespace MathPoly
{

//! Maximum degree accepted by the polynomial solvers.
inline constexpr size_t THE_MAX_POLY_DEGREE = 20;

//! Decides when two nearly equal real roots of an equation of degree 2 to 4 are one repeated
//! root. Quadratic() uses Exact by default, Cubic() and Quartic() use WithinCoefficientRounding.
enum class RootCriterion
{
  //! Coefficients are exact: only roots equal within computing accuracy are merged.
  Exact,
  //! Coefficients have rounding errors: roots which can be equal within these errors are merged.
  WithinCoefficientRounding
};

//! Root with given index when each root is repeated by its multiplicity.
//! @param[in] theIndex below sum of multiplicities
template <size_t theSize, typename TheMultiplicity>
double RootWithMultiplicity(const std::array<double, theSize>&          theRoots,
                            const std::array<TheMultiplicity, theSize>& theMultiplicities,
                            size_t                                      theNbRoots,
                            size_t                                      theIndex)
{
  size_t aRoot = 0;
  while (aRoot + 1 < theNbRoots && theIndex >= theMultiplicities[aRoot])
  {
    theIndex -= theMultiplicities[aRoot];
    ++aRoot;
  }
  return theRoots[aRoot];
}

//! Status and distinct real roots of a polynomial. A repeated root is stored once, with its
//! algebraic multiplicity in element of Multiplicities with same index.
//! Use it through PolyResult or GeneralPolyResult.
//! @tparam theCapacity maximum number of roots
//! @tparam TheMultiplicity unsigned type which can hold theCapacity
template <size_t theCapacity, typename TheMultiplicity>
struct PolyRealRoots
{
  std::array<double, theCapacity>          Roots          = {}; //!< distinct real roots
  size_t                                   NbRoots        = 0;  //!< number of roots in Roots
  std::array<TheMultiplicity, theCapacity> Multiplicities = {}; //!< multiplicity of each root
  MathUtils::Status                        Status         = MathUtils::Status::NotConverged;

  //! Returns true when all roots were computed and verified.
  bool IsDone() const { return Status == MathUtils::Status::OK; }

  explicit operator bool() const { return IsDone(); }

  //! True if equation was solved, with or without roots.
  bool IsSolved() const { return IsDone() || Status == MathUtils::Status::NoSolution; }

  double operator[](size_t theIndex) const { return Roots[theIndex]; }

  //! Real root with given index, each root repeated by its multiplicity.
  //! @param[in] theIndex from 0 to NbRealRootsWithMultiplicity() - 1
  double RootWithMultiplicity(size_t theIndex) const
  {
    return MathPoly::RootWithMultiplicity(Roots, Multiplicities, NbRoots, theIndex);
  }

  //! Returns the number of real roots including multiplicity.
  size_t NbRealRootsWithMultiplicity() const
  {
    size_t aCount = 0;
    for (size_t anIndex = 0; anIndex < NbRoots; ++anIndex)
    {
      aCount += Multiplicities[anIndex];
    }
    return aCount;
  }
};

//! Result of solvers of polynomials of degree 1 to 4.
struct PolyResult : public PolyRealRoots<4, uint8_t>
{
};

//! Result of solver for polynomials of any degree up to THE_MAX_POLY_DEGREE. It adds complex roots:
//! a conjugate pair is stored as two elements of ComplexRoots.
struct GeneralPolyResult : public PolyRealRoots<THE_MAX_POLY_DEGREE, size_t>
{
  std::array<std::complex<double>, THE_MAX_POLY_DEGREE> ComplexRoots          = {};
  std::array<size_t, THE_MAX_POLY_DEGREE>               ComplexMultiplicities = {};
  size_t                                                NbComplexRoots        = 0;

  GeneralPolyResult() = default;

  //! Copies status and real roots of a result of degree 1 to 4.
  GeneralPolyResult(const PolyResult& theResult)
  {
    Status  = theResult.Status;
    NbRoots = theResult.NbRoots;
    for (size_t anIndex = 0; anIndex < theResult.NbRoots; ++anIndex)
    {
      Roots[anIndex]          = theResult.Roots[anIndex];
      Multiplicities[anIndex] = theResult.Multiplicities[anIndex];
    }
  }
};

} // namespace MathPoly

#endif // _MathPoly_Types_HeaderFile
