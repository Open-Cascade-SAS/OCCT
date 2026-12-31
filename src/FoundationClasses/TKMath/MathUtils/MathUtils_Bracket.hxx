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

#ifndef _MathUtils_Bracket_HeaderFile
#define _MathUtils_Bracket_HeaderFile

#include <MathUtils_Core.hxx>
#include <MathUtils_Domain.hxx>
#include <MathUtils_Types.hxx>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

//! Bracketing utilities.
namespace MathUtils
{

//! Result of root bracketing. Fa and Fb are empty while end point has no finite value.
struct BracketResult
{
  MathUtils::Status Status       = MathUtils::Status::NotConverged;
  uint32_t          NbIterations = 0;
  double            A            = 0.0; //!< First end of range
  double            B            = 0.0; //!< Second end of range

  std::optional<double> Fa; //!< Value at A
  std::optional<double> Fb; //!< Value at B

  bool IsDone() const { return Status == MathUtils::Status::OK; }
};

namespace Utils
{
template <typename Function>
bool EvaluateFinite(Function& theFunc, double theX, double& theValue, MathUtils::Status& theStatus)
{
  if (!theFunc.Value(theX, theValue))
  {
    theStatus = MathUtils::Status::CallbackError;
    return false;
  }
  if (!std::isfinite(theValue))
  {
    theStatus = MathUtils::Status::NumericalError;
    return false;
  }
  return true;
}

//! Same as above, but theValue is set only if it is finite.
template <typename Function>
bool EvaluateFinite(Function&              theFunc,
                    double                 theX,
                    std::optional<double>& theValue,
                    MathUtils::Status&     theStatus)
{
  double aValue = 0.0;
  if (!EvaluateFinite(theFunc, theX, aValue, theStatus))
  {
    return false;
  }
  theValue = aValue;
  return true;
}

inline bool OppositeSigns(double theA, double theB)
{
  return theA == 0.0 || theB == 0.0 || std::signbit(theA) != std::signbit(theB);
}
} // namespace Utils

//! Bracket a root by expanding the endpoint with the smaller residual.
template <typename Function>
BracketResult BracketRoot(Function& theFunc, double theA, double theB, uint32_t theMaxIter = 50)
{
  BracketResult aResult;
  aResult.A = theA;
  aResult.B = theB;
  if (!std::isfinite(theA) || !std::isfinite(theB) || theA == theB || theMaxIter == 0)
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }
  if (!Utils::EvaluateFinite(theFunc, aResult.A, aResult.Fa, aResult.Status))
  {
    return aResult;
  }
  if (!Utils::EvaluateFinite(theFunc, aResult.B, aResult.Fb, aResult.Status))
  {
    return aResult;
  }

  for (uint32_t anIter = 0; anIter <= theMaxIter; ++anIter)
  {
    if (Utils::OppositeSigns(*aResult.Fa, *aResult.Fb))
    {
      if (aResult.A > aResult.B)
      {
        std::swap(aResult.A, aResult.B);
        std::swap(aResult.Fa, aResult.Fb);
      }
      aResult.Status = MathUtils::Status::OK;
      return aResult;
    }
    if (anIter == theMaxIter)
    {
      break;
    }

    const bool             isA        = std::abs(*aResult.Fa) < std::abs(*aResult.Fb);
    double&                aPoint     = isA ? aResult.A : aResult.B;
    std::optional<double>& aValue     = isA ? aResult.Fa : aResult.Fb;
    const double           anOther    = isA ? aResult.B : aResult.A;
    const double           aCandidate = aPoint + THE_GOLDEN_RATIO * (aPoint - anOther);
    if (!std::isfinite(aCandidate) || aCandidate == aPoint)
    {
      aResult.Status = MathUtils::Status::NumericalError;
      return aResult;
    }
    double aCandidateValue = 0.0;
    if (!Utils::EvaluateFinite(theFunc, aCandidate, aCandidateValue, aResult.Status))
    {
      return aResult;
    }
    aPoint = aCandidate;
    aValue = aCandidateValue;
    ++aResult.NbIterations;
  }
  aResult.Status = MathUtils::Status::MaxIterations;
  return aResult;
}

//! Result of minimum bracketing. On success A < B < C and Fb < Fa,Fc.
struct MinBracketResult
{
  MathUtils::Status Status       = MathUtils::Status::NotConverged; //!< Status of search
  uint32_t          NbIterations = 0;                               //!< Expansion steps
  double            A            = 0.0;                             //!< First point
  double            B            = 0.0;                             //!< Middle point
  double            C            = 0.0;                             //!< Last point

  std::optional<double> Fa; //!< Value at A
  std::optional<double> Fb; //!< Value at B
  std::optional<double> Fc; //!< Value at C

  bool IsDone() const { return Status == MathUtils::Status::OK; }
};

//! Options for minimum bracketing. Limits apply only to points of expansion; two initial points are
//! used as given.
struct MinBracketOptions
{
  std::optional<Domain1D> Limits;             //!< Range of expansion; unlimited if not set
  std::optional<double>   FA;                 //!< Value at first initial point, if already known
  std::optional<double>   FB;                 //!< Value at second initial point, if already known
  uint32_t                MaxIterations = 50; //!< Largest number of expansion steps
};

namespace Utils
{
inline double Limited(double theValue, const MinBracketOptions& theOptions)
{
  return theOptions.Limits
           ? std::max(theOptions.Limits->Min, std::min(theOptions.Limits->Max, theValue))
           : theValue;
}

inline bool IsValid(const MinBracketOptions& theOptions)
{
  return theOptions.MaxIterations > 0
         && (!theOptions.Limits
             || (std::isfinite(theOptions.Limits->Min) && std::isfinite(theOptions.Limits->Max)
                 && theOptions.Limits->Min < theOptions.Limits->Max))
         && (!theOptions.FA || std::isfinite(*theOptions.FA))
         && (!theOptions.FB || std::isfinite(*theOptions.FB));
}
} // namespace Utils

//! Bracket a strict local minimum by parabolic extrapolation with golden-ratio expansion.
template <typename Function>
MinBracketResult BracketMinimum(Function&                theFunc,
                                double                   theA,
                                double                   theB,
                                const MinBracketOptions& theOptions = MinBracketOptions())
{
  MinBracketResult aResult;
  if (!Utils::IsValid(theOptions) || !std::isfinite(theA) || !std::isfinite(theB))
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }
  aResult.A = theA;
  aResult.B = theB;
  if (aResult.A == aResult.B)
  {
    aResult.Status = MathUtils::Status::InvalidInput;
    return aResult;
  }

  if (theOptions.FA)
  {
    aResult.Fa = theOptions.FA;
  }
  else if (!Utils::EvaluateFinite(theFunc, aResult.A, aResult.Fa, aResult.Status))
  {
    return aResult;
  }
  if (theOptions.FB)
  {
    aResult.Fb = theOptions.FB;
  }
  else if (!Utils::EvaluateFinite(theFunc, aResult.B, aResult.Fb, aResult.Status))
  {
    return aResult;
  }

  if (*aResult.Fb > *aResult.Fa)
  {
    std::swap(aResult.A, aResult.B);
    std::swap(aResult.Fa, aResult.Fb);
  }
  aResult.C = Utils::Limited(aResult.B + THE_GOLDEN_RATIO * (aResult.B - aResult.A), theOptions);
  if (!std::isfinite(aResult.C))
  {
    aResult.Status = MathUtils::Status::NumericalError;
    return aResult;
  }
  if (aResult.C == aResult.B)
  {
    aResult.Status = MathUtils::Status::NoSolution;
    return aResult;
  }
  if (!Utils::EvaluateFinite(theFunc, aResult.C, aResult.Fc, aResult.Status))
  {
    return aResult;
  }
  // A limit can move third point between first two; keep points in order.
  if ((aResult.A - aResult.B) * (aResult.B - aResult.C) < 0.0)
  {
    std::swap(aResult.B, aResult.C);
    std::swap(aResult.Fb, aResult.Fc);
  }

  for (uint32_t anIter = 0; anIter <= theOptions.MaxIterations; ++anIter)
  {
    if (*aResult.Fb < *aResult.Fa && *aResult.Fb < *aResult.Fc)
    {
      if (aResult.A > aResult.C)
      {
        std::swap(aResult.A, aResult.C);
        std::swap(aResult.Fa, aResult.Fc);
      }
      if (aResult.A < aResult.B && aResult.B < aResult.C)
      {
        aResult.Status = MathUtils::Status::OK;
        return aResult;
      }
      aResult.Status = MathUtils::Status::NumericalError;
      return aResult;
    }
    if (anIter == theOptions.MaxIterations)
    {
      break;
    }

    if (*aResult.Fb <= *aResult.Fa && *aResult.Fb <= *aResult.Fc)
    {
      // Middle value is equal to an end value: search a lower point between them.
      const bool   isTieAtA = *aResult.Fa == *aResult.Fb;
      const double aSide    = isTieAtA ? aResult.A : aResult.C;
      const double aSideF   = isTieAtA ? *aResult.Fa : *aResult.Fc;
      const double aMiddle  = aResult.B + THE_GOLDEN_SECTION * (aSide - aResult.B);
      double       aMiddleF = 0.0;
      if (!Utils::EvaluateFinite(theFunc, aMiddle, aMiddleF, aResult.Status))
      {
        return aResult;
      }
      ++aResult.NbIterations;
      if (aMiddleF < *aResult.Fb)
      {
        aResult.A  = aResult.B;
        aResult.Fa = *aResult.Fb;
        aResult.B  = aMiddle;
        aResult.Fb = aMiddleF;
        aResult.C  = aSide;
        aResult.Fc = aSideF;
      }
      else if (aMiddleF > *aResult.Fb)
      {
        (isTieAtA ? aResult.A : aResult.C)   = aMiddle;
        (isTieAtA ? aResult.Fa : aResult.Fc) = aMiddleF;
      }
      else
      {
        aResult.Status = MathUtils::Status::NoSolution;
        return aResult;
      }
      continue;
    }

    if (!(*aResult.Fc < *aResult.Fb))
    {
      // Only possible after a limit moved third point between first two.
      aResult.Status = MathUtils::Status::NoSolution;
      return aResult;
    }

    // Parabolic extrapolation through three points, with golden expansion as fallback. Step is
    // limited to THE_MAX_GROWTH times last interval.
    constexpr double THE_MAX_GROWTH = 100.0;
    constexpr double THE_SMALL      = 1.0e-20;
    const double     aR             = (aResult.B - aResult.A) * (*aResult.Fb - *aResult.Fc);
    const double     aQ             = (aResult.B - aResult.C) * (*aResult.Fb - *aResult.Fa);
    const double     aDenominator =
      2.0 * std::copysign(std::max(std::abs(aQ - aR), THE_SMALL), aQ - aR);
    const double aVertex =
      aResult.B - ((aResult.B - aResult.C) * aQ - (aResult.B - aResult.A) * aR) / aDenominator;
    const double aFarthest =
      Utils::Limited(aResult.C + THE_MAX_GROWTH * (aResult.C - aResult.B), theOptions);

    double     aCandidate      = 0.0;
    double     aCandidateValue = 0.0;
    const auto anEvaluate      = [&](const double theX) {
      aCandidate = theX;
      return Utils::EvaluateFinite(theFunc, aCandidate, aCandidateValue, aResult.Status);
    };
    const auto aGoldenPoint = [&]() {
      return Utils::Limited(aResult.C + THE_GOLDEN_RATIO * (aResult.C - aResult.B), theOptions);
    };

    // If vertex is at C, a short step is enough; a golden step could leave domain of function.
    // THE_VERTEX_TOLERANCE is precision of a minimum located from values, sqrt(epsilon).
    constexpr double THE_VERTEX_TOLERANCE = 0x1p-26;
    constexpr double THE_CONFIRMING_STEP  = 0.01;
    bool             isGolden             = false;
    if (std::abs(aVertex - aResult.C) <= THE_VERTEX_TOLERANCE * std::abs(aResult.C - aResult.B))
    {
      if (!anEvaluate(
            Utils::Limited(aResult.C + THE_CONFIRMING_STEP * (aResult.C - aResult.B), theOptions)))
      {
        return aResult;
      }
    }
    else if ((aResult.B - aVertex) * (aVertex - aResult.C) > 0.0)
    {
      if (!anEvaluate(aVertex))
      {
        return aResult;
      }
      if (aCandidateValue < *aResult.Fc)
      {
        aResult.A  = aResult.B;
        aResult.Fa = *aResult.Fb;
        aResult.B  = aCandidate;
        aResult.Fb = aCandidateValue;
        ++aResult.NbIterations;
        continue;
      }
      if (aCandidateValue > *aResult.Fb)
      {
        aResult.C  = aCandidate;
        aResult.Fc = aCandidateValue;
        ++aResult.NbIterations;
        continue;
      }
      isGolden = true;
    }
    else if ((aResult.C - aVertex) * (aVertex - aFarthest) > 0.0)
    {
      if (!anEvaluate(aVertex))
      {
        return aResult;
      }
    }
    else if ((aVertex - aFarthest) * (aFarthest - aResult.C) >= 0.0)
    {
      if (!anEvaluate(aFarthest))
      {
        return aResult;
      }
    }
    else
    {
      isGolden = true;
    }
    if (isGolden)
    {
      const double aNext = aGoldenPoint();
      if (!std::isfinite(aNext))
      {
        aResult.Status = MathUtils::Status::NumericalError;
        return aResult;
      }
      if (!anEvaluate(aNext))
      {
        return aResult;
      }
    }
    if (aCandidate == aResult.C)
    {
      // Expansion has reached its limit.
      aResult.Status = MathUtils::Status::NoSolution;
      return aResult;
    }
    aResult.A  = aResult.B;
    aResult.Fa = *aResult.Fb;
    aResult.B  = aResult.C;
    aResult.Fb = *aResult.Fc;
    aResult.C  = aCandidate;
    aResult.Fc = aCandidateValue;
    ++aResult.NbIterations;
  }
  aResult.Status = MathUtils::Status::MaxIterations;
  return aResult;
}

} // namespace MathUtils

#endif // _MathUtils_Bracket_HeaderFile
