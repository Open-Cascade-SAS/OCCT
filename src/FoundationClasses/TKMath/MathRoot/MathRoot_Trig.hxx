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

#ifndef _MathRoot_Trig_HeaderFile
#define _MathRoot_Trig_HeaderFile

#include <MathUtils_Types.hxx>
#include <MathUtils_Config.hxx>
#include <MathPoly_Types.hxx>
#include <MathUtils_Core.hxx>

#include <Standard_Macro.hxx>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace MathRoot
{

//! Result for trigonometric equation solver.
struct TrigResult
{
  MathUtils::Status     Status  = MathUtils::Status::NotConverged;
  std::array<double, 4> Roots   = {0.0, 0.0, 0.0, 0.0};
  size_t                NbRoots = 0;
  //! Multiplicity of each root; at least 2 where left side of equation only touches zero.
  std::array<size_t, 4> Multiplicities = {0, 0, 0, 0};

  bool IsDone() const { return Status == MathUtils::Status::OK; }

  explicit operator bool() const { return IsDone(); }

  //! Returns number of roots including multiplicity, at most 4.
  size_t NbRootsWithMultiplicity() const
  {
    size_t aCount = 0;
    for (size_t anIndex = 0; anIndex < NbRoots; ++anIndex)
    {
      aCount += Multiplicities[anIndex];
    }
    return std::min(aCount, Roots.size());
  }

  //! Returns root with given index when each root is repeated by its multiplicity.
  //! @param[in] theIndex from 0 to NbRootsWithMultiplicity() - 1
  double RootWithMultiplicity(size_t theIndex) const
  {
    return MathPoly::RootWithMultiplicity(Roots, Multiplicities, NbRoots, theIndex);
  }
};

//! Value of theZeroTolerance of Trigonometric() for coefficients computed by geometric algorithms.
inline constexpr double THE_TRIG_RESIDUE_TOLERANCE = 1.5e-12;

//! Default theEps of Trigonometric().
inline constexpr double THE_TRIG_COEFFICIENT_TOLERANCE = 1.5e-12;

//! Solves a*cos^2(x) + 2*b*cos(x)*sin(x) + c*cos(x) + d*sin(x) + e = 0 in an interval.
//! A stationary point with a value within rounding error is a repeated root.
//!
//! @param theA coefficient of cos^2(x)
//! @param theB coefficient of cos(x)*sin(x) (equation uses 2*b)
//! @param theC coefficient of cos(x)
//! @param theD coefficient of sin(x)
//! @param theE constant term
//! @param theInfBound lower bound for roots (default 0)
//! @param theSupBound upper bound for roots (default 2*PI)
//! @param theEps coefficients up to theEps * largest one are taken as zero; it is also an angle
//!   within which roots are merged or moved onto a bound
//! @param theZeroTolerance equation is an identity if no coefficient is above this absolute value;
//!   pass THE_TRIG_RESIDUE_TOLERANCE if coefficients can be residues of cancelled terms
//! @return roots in interval, status is OK also without roots; InfiniteSolutions if every angle is
//!   a root
Standard_EXPORT TrigResult Trigonometric(double theA,
                                         double theB,
                                         double theC,
                                         double theD,
                                         double theE,
                                         double theInfBound      = 0.0,
                                         double theSupBound      = MathUtils::THE_2PI,
                                         double theEps           = THE_TRIG_COEFFICIENT_TOLERANCE,
                                         double theZeroTolerance = 0.0);

} // namespace MathRoot

#endif // _MathRoot_Trig_HeaderFile
