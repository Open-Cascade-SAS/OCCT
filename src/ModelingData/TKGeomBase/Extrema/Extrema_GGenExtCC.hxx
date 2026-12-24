// Created on: 1995-07-18
// Created by: Modelistation
// Copyright (c) 1995-1999 Matra Datavision
// Copyright (c) 1999-2014 OPEN CASCADE SAS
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

#ifndef _Extrema_GGenExtCC_HeaderFile
#define _Extrema_GGenExtCC_HeaderFile

#include <algorithm>
#include <array>

#include <Extrema_GlobOptFuncCC.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <MathOpt_Brent.hxx>
#include <MathOpt_Lipschitz.hxx>
#include <MathUtils_Vector.hxx>
#include <NCollection_CellFilter.hxx>
#include <NCollection_DynamicArray.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>
#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_NullObject.hxx>
#include <Standard_OutOfRange.hxx>
#include <StdFail_NotDone.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_HArray1.hxx>
#include <Standard_Integer.hxx>
#include <NCollection_List.hxx>
#include <NCollection_Sequence.hxx>

#ifndef M_SQRT2
  #define M_SQRT2 1.41421356237309504880168872420969808
#endif

//! Template class for computing extremal distances between two curves.
//! The function F(u,v)=distance(C1(u),C2(v)) has an extremum when gradient(f)=0.
//! The algorithm uses Evtushenko's global optimization solver.
//!
//! @tparam TheCurve1 Type of the first curve (e.g., Adaptor3d_Curve)
//! @tparam TheCurveTool1 Tool class for the first curve
//! @tparam TheCurve2 Type of the second curve
//! @tparam TheCurveTool2 Tool class for the second curve
//! @tparam ThePOnC Point on curve type (e.g., Extrema_POnCurv)
//! @tparam ThePoint Point type (e.g., gp_Pnt)
//! @tparam TheExtPC Point-to-curve extremum class (e.g., Extrema_ExtPC)
template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
class Extrema_GGenExtCC
{
public:
  DEFINE_STANDARD_ALLOC

  //! Default constructor.
  Extrema_GGenExtCC();

  //! Constructor with two curves.
  Extrema_GGenExtCC(const TheCurve1& theC1, const TheCurve2& theC2);

  //! Constructor with two curves and parameter bounds.
  Extrema_GGenExtCC(const TheCurve1& theC1,
                    const TheCurve2& theC2,
                    const double     theUinf,
                    const double     theUsup,
                    const double     theVinf,
                    const double     theVsup);

  //! Sets parameters for computation.
  void SetParams(const TheCurve1& theC1,
                 const TheCurve2& theC2,
                 const double     theUinf,
                 const double     theUsup,
                 const double     theVinf,
                 const double     theVsup);

  //! Sets the tolerance.
  void SetTolerance(const double theTol);

  //! Set flag for single extrema computation.
  void SetSingleSolutionFlag(const bool theFlag);

  //! Get flag for single extrema computation.
  bool GetSingleSolutionFlag() const;

  //! Performs calculations.
  void Perform();

  //! Returns True if the distances are found.
  bool IsDone() const;

  //! Returns state of myParallel flag.
  bool IsParallel() const;

  //! Returns the number of extremum distances.
  int NbExt() const;

  //! Returns the value of the Nth square extremum distance.
  double SquareDistance(const int theN = 1) const;

  //! Returns the points of the Nth extremum distance.
  void Points(const int theN, ThePOnC& theP1, ThePOnC& theP2) const;

private:
  bool                         myIsFindSingleSolution;
  bool                         myParallel;
  double                       myCurveMinTol;
  MathUtils_Vector             myLowBorder;
  MathUtils_Vector             myUppBorder;
  NCollection_Sequence<double> myPoints1;
  NCollection_Sequence<double> myPoints2;
  void*                        myC[2];
  bool                         myDone;
};

//=================================================================================================
// Static helper functions
//=================================================================================================

namespace
{
// Comparator, used in std::sort.
inline bool Extrema_GGenExtCC_comp(const gp_XY& theA, const gp_XY& theB)
{
  if (theA.X() < theB.X())
  {
    return true;
  }
  else
  {
    if (theA.X() == theB.X())
    {
      if (theA.Y() < theB.Y())
        return true;
    }
  }
  return false;
}

inline void Extrema_GGenExtCC_ChangeIntervals(occ::handle<NCollection_HArray1<double>>& theInts,
                                              const int                                 theNbInts)
{
  int                                      aNbInts = theInts->Length() - 1;
  int                                      aNbAdd  = theNbInts - aNbInts;
  occ::handle<NCollection_HArray1<double>> aNewInts =
    new NCollection_HArray1<double>(1, theNbInts + 1);
  int aNbLast = theInts->Length();
  int i;
  if (aNbInts == 1)
  {
    aNewInts->SetValue(1, theInts->First());
    aNewInts->SetValue(theNbInts + 1, theInts->Last());
    double dt = (theInts->Last() - theInts->First()) / theNbInts;
    double t  = theInts->First() + dt;
    for (i = 2; i <= theNbInts; ++i, t += dt)
    {
      aNewInts->SetValue(i, t);
    }
    theInts = aNewInts;
    return;
  }
  for (i = 1; i <= aNbLast; ++i)
  {
    aNewInts->SetValue(i, theInts->Value(i));
  }
  while (aNbAdd > 0)
  {
    double anLIntMax = -1.;
    int    aMaxInd   = -1;
    for (i = 1; i < aNbLast; ++i)
    {
      double anL = aNewInts->Value(i + 1) - aNewInts->Value(i);
      if (anL > anLIntMax)
      {
        anLIntMax = anL;
        aMaxInd   = i;
      }
    }

    double t = (aNewInts->Value(aMaxInd + 1) + aNewInts->Value(aMaxInd)) / 2.;
    for (i = aNbLast; i > aMaxInd; --i)
    {
      aNewInts->SetValue(i + 1, aNewInts->Value(i));
    }
    aNbLast++;
    aNbAdd--;
    aNewInts->SetValue(aMaxInd + 1, t);
  }
  theInts = aNewInts;
}

class Extrema_GGenExtCC_PointsInspector
{
public:
  static constexpr int Dimension = 2;

  typedef gp_XY Point;
  typedef gp_XY Target;

  static double Coord(int i, const Point& thePnt) { return thePnt.Coord(i + 1); }

  static Point Shift(const Point& thePnt, double theTol)
  {
    return Point(thePnt.X() + theTol, thePnt.Y() + theTol);
  }

  Extrema_GGenExtCC_PointsInspector(const double theTol)
      : myTol(theTol * theTol),
        myIsFind(false)
  {
  }

  void ClearFind() { myIsFind = false; }

  bool isFind() const { return myIsFind; }

  void SetCurrent(const gp_XY& theCurPnt) { myCurrent = theCurPnt; }

  NCollection_CellFilter_Action Inspect(const Target& theObject)
  {
    gp_XY        aPt     = myCurrent.Subtracted(theObject);
    const double aSQDist = aPt.SquareModulus();
    if (aSQDist < myTol)
    {
      myIsFind = true;
    }
    return CellFilter_Keep;
  }

private:
  double myTol;
  gp_XY  myCurrent;
  bool   myIsFind;
};

template <typename TheCurve, typename TheExtPCType, typename ThePointType>
double Extrema_GGenExtCC_ProjPOnC(const ThePointType& theP, TheExtPCType& theProjTool)
{
  double aDist = ::RealLast();
  theProjTool.Perform(theP);
  if (theProjTool.IsDone() && theProjTool.NbExt())
  {
    for (int i = 1; i <= theProjTool.NbExt(); ++i)
    {
      double aD = theProjTool.SquareDistance(i);
      if (aD < aDist)
        aDist = aD;
    }
  }
  return aDist;
}

//! Squared distance from a point to point of a curve, as a function of its parameter.
template <typename TheCurve, typename ThePoint>
struct Extrema_GGenExtCC_SquareDistance
{
  const TheCurve& Curve; //!< Curve on which parameter is evaluated.
  const ThePoint  Point; //!< Point from which distance is measured.

  bool Value(const double theParam, double& theSquareDist) const
  {
    theSquareDist = Point.SquareDistance(Curve.Value(theParam));
    return true;
  }
};

//! Limits curve intervals to searched range, which becomes their first and last bound.
inline void Extrema_GGenExtCC_FitIntervals(occ::handle<NCollection_HArray1<double>>& theIntervals,
                                           const double                              theFirst,
                                           const double                              theLast)
{
  NCollection_LinearVector<double> aFitted;
  aFitted.Append(theFirst);
  for (const double aParam : theIntervals->Array1())
  {
    if (aParam > theFirst + Precision::PConfusion() && aParam < theLast - Precision::PConfusion())
    {
      aFitted.Append(aParam);
    }
  }
  aFitted.Append(theLast);
  theIntervals = new NCollection_HArray1<double>(1, static_cast<int>(aFitted.Size()));
  std::copy(aFitted.begin(), aFitted.end(), theIntervals->ChangeArray1().begin());
}

//! Result of comparison of two curves.
enum class Extrema_GGenExtCC_Stretch
{
  Differs,  //!< A point with a projection on other curve is at another distance.
  TooShort, //!< No point differs, but too few points have a projection on other curve.
  Common    //!< Curves stay at given distance along a common part.
};

//! Compares distance from first curve to second one with theDist at sample points.
template <typename TheCurve1, typename TheCurve2, typename TheExtPC, typename ThePoint>
Extrema_GGenExtCC_Stretch Extrema_GGenExtCC_CompareStretch(const TheCurve1& theC1,
                                                           const TheCurve2& theC2,
                                                           const gp_XY&     theLower,
                                                           const gp_XY&     theUpper,
                                                           const double     theDist,
                                                           const double     theFirstU1,
                                                           const double     theLastU1)
{
  constexpr int    THE_NB_SAMPLES        = 33;
  constexpr size_t THE_MIN_MATCHED       = 3;
  constexpr double THE_GOLDEN_RATIO_PART = MathUtils::THE_GOLDEN_RATIO - 1.0;
  // Number of parts of second curve searched one by one.
  constexpr int THE_NB_PARTS = 32;

  TheExtPC anExtPC;
  anExtPC.Initialize(theC2, theLower.Y(), theUpper.Y());
  const ThePoint aFirstEnd = theC2.Value(theLower.Y());
  const ThePoint aLastEnd  = theC2.Value(theUpper.Y());

  std::array<double, THE_NB_SAMPLES> aMatched{};
  size_t                             aNbMatched = 0;
  for (int aSample = 0; aSample < THE_NB_SAMPLES; ++aSample)
  {
    const double   aPart     = std::fmod((aSample + 0.5) * THE_GOLDEN_RATIO_PART, 1.0);
    const double   aU1       = theFirstU1 + aPart * (theLastU1 - theFirstU1);
    const ThePoint aPoint    = theC1.Value(aU1);
    const double   anEndDist = std::min(aPoint.Distance(aFirstEnd), aPoint.Distance(aLastEnd));
    double         aDist =
      std::sqrt(Extrema_GGenExtCC_ProjPOnC<TheCurve2, TheExtPC, ThePoint>(aPoint, anExtPC));
    if (std::abs(aDist - theDist) >= Precision::Confusion())
    {
      // Global projection can miss nearest point: minimize again on each part of curve.
      Extrema_GGenExtCC_SquareDistance<TheCurve2, ThePoint> aSquareDist{theC2, aPoint};
      const double aPartLength = (theUpper.Y() - theLower.Y()) / THE_NB_PARTS;
      for (int aPartIdx = 0;
           aPartIdx < THE_NB_PARTS && std::abs(aDist - theDist) >= Precision::Confusion();
           ++aPartIdx)
      {
        const double                  aFrom = theLower.Y() + aPartIdx * aPartLength;
        const MathUtils::ScalarResult aLocal =
          MathOpt::Brent(aSquareDist, aFrom, std::min(theUpper.Y(), aFrom + aPartLength));
        if (aLocal.IsDone())
        {
          aDist = std::min(aDist, std::sqrt(aLocal.Value.value()));
        }
      }
    }
    const bool isBeside = aDist < anEndDist - Precision::Confusion();
    if (std::abs(aDist - theDist) < Precision::Confusion())
    {
      if (isBeside)
      {
        aMatched[aNbMatched++] = aU1;
      }
    }
    else if (isBeside || aDist < theDist)
    {
      return Extrema_GGenExtCC_Stretch::Differs;
    }
  }
  if (aNbMatched < THE_MIN_MATCHED)
  {
    return Extrema_GGenExtCC_Stretch::TooShort;
  }

  std::sort(aMatched.begin(), aMatched.begin() + aNbMatched);
  double   aLength   = 0.0;
  ThePoint aPrevious = theC1.Value(aMatched[0]);
  for (size_t i = 1; i < aNbMatched; ++i)
  {
    const ThePoint aPoint = theC1.Value(aMatched[i]);
    aLength += aPrevious.Distance(aPoint);
    aPrevious = aPoint;
  }
  return aLength > Precision::Confusion() ? Extrema_GGenExtCC_Stretch::Common
                                          : Extrema_GGenExtCC_Stretch::TooShort;
}

//! Returns true if curves are at distance theDist between theFirstPart and theLastPart.
template <typename TheCurve1, typename TheCurve2, typename TheExtPC, typename ThePoint>
bool Extrema_GGenExtCC_IsStretch(const TheCurve1& theC1,
                                 const TheCurve2& theC2,
                                 const gp_XY&     theLower,
                                 const gp_XY&     theUpper,
                                 const double     theDist,
                                 const gp_XY&     theFirstPart,
                                 const gp_XY&     theLastPart)
{
  const Extrema_GGenExtCC_Stretch aFirst =
    Extrema_GGenExtCC_CompareStretch<TheCurve1, TheCurve2, TheExtPC, ThePoint>(theC1,
                                                                               theC2,
                                                                               theLower,
                                                                               theUpper,
                                                                               theDist,
                                                                               theFirstPart.X(),
                                                                               theLastPart.X());
  if (aFirst == Extrema_GGenExtCC_Stretch::Differs)
  {
    return false;
  }

  const Extrema_GGenExtCC_Stretch aSecond =
    Extrema_GGenExtCC_CompareStretch<TheCurve2, TheCurve1, TheExtPC, ThePoint>(
      theC2,
      theC1,
      gp_XY(theLower.Y(), theLower.X()),
      gp_XY(theUpper.Y(), theUpper.X()),
      theDist,
      theFirstPart.Y(),
      theLastPart.Y());
  return aSecond != Extrema_GGenExtCC_Stretch::Differs
         && (aFirst == Extrema_GGenExtCC_Stretch::Common
             || aSecond == Extrema_GGenExtCC_Stretch::Common);
}

//! Returns true if curves are at distance theDist along a common part, not only at one point.
//! theSolutions must be sorted by their first parameter.
template <typename TheCurve1, typename TheCurve2, typename TheExtPC, typename ThePoint>
bool Extrema_GGenExtCC_IsCommonStretch(const TheCurve1&                       theC1,
                                       const TheCurve2&                       theC2,
                                       const gp_XY&                           theLower,
                                       const gp_XY&                           theUpper,
                                       const double                           theDist,
                                       const NCollection_DynamicArray<gp_XY>& theSolutions)
{
  if (Extrema_GGenExtCC_IsStretch<TheCurve1, TheCurve2, TheExtPC, ThePoint>(theC1,
                                                                            theC2,
                                                                            theLower,
                                                                            theUpper,
                                                                            theDist,
                                                                            theLower,
                                                                            theUpper))
  {
    return true;
  }

  // Common part goes from first to last solution.
  const gp_XY& aFrom = theSolutions.First();
  const gp_XY& aTo   = theSolutions.Last();
  const gp_XY  aFirstPart(aFrom.X(), std::min(aFrom.Y(), aTo.Y()));
  const gp_XY  aLastPart(aTo.X(), std::max(aFrom.Y(), aTo.Y()));
  bool         isFromEnd = false;
  bool         isToEnd   = false;
  for (const gp_XY* aSolution : {&theSolutions.First(), &theSolutions.Last()})
  {
    const bool isAtEnd = aSolution->X() - theLower.X() <= Precision::PConfusion()
                         || theUpper.X() - aSolution->X() <= Precision::PConfusion()
                         || aSolution->Y() - theLower.Y() <= Precision::PConfusion()
                         || theUpper.Y() - aSolution->Y() <= Precision::PConfusion();
    (aSolution == &theSolutions.First() ? isFromEnd : isToEnd) = isAtEnd;
  }
  return isFromEnd && isToEnd
         && Extrema_GGenExtCC_IsStretch<TheCurve1, TheCurve2, TheExtPC, ThePoint>(theC1,
                                                                                  theC2,
                                                                                  theLower,
                                                                                  theUpper,
                                                                                  theDist,
                                                                                  aFirstPart,
                                                                                  aLastPart);
}
} // namespace

//=================================================================================================
// Implementation
//=================================================================================================

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
Extrema_GGenExtCC<TheCurve1, TheCurveTool1, TheCurve2, TheCurveTool2, ThePOnC, ThePoint, TheExtPC>::
  Extrema_GGenExtCC()
    : myIsFindSingleSolution(false),
      myParallel(false),
      myCurveMinTol(Precision::PConfusion()),
      myLowBorder(1, 2),
      myUppBorder(1, 2),
      myDone(false)
{
  myC[0] = myC[1] = nullptr;
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
Extrema_GGenExtCC<TheCurve1, TheCurveTool1, TheCurve2, TheCurveTool2, ThePOnC, ThePoint, TheExtPC>::
  Extrema_GGenExtCC(const TheCurve1& theC1, const TheCurve2& theC2)
    : myIsFindSingleSolution(false),
      myParallel(false),
      myCurveMinTol(Precision::PConfusion()),
      myLowBorder(1, 2),
      myUppBorder(1, 2),
      myDone(false)
{
  myC[0]         = (void*)&theC1;
  myC[1]         = (void*)&theC2;
  myLowBorder(1) = theC1.FirstParameter();
  myLowBorder(2) = theC2.FirstParameter();
  myUppBorder(1) = theC1.LastParameter();
  myUppBorder(2) = theC2.LastParameter();
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
Extrema_GGenExtCC<TheCurve1, TheCurveTool1, TheCurve2, TheCurveTool2, ThePOnC, ThePoint, TheExtPC>::
  Extrema_GGenExtCC(const TheCurve1& theC1,
                    const TheCurve2& theC2,
                    const double     theUinf,
                    const double     theUsup,
                    const double     theVinf,
                    const double     theVsup)
    : myIsFindSingleSolution(false),
      myParallel(false),
      myCurveMinTol(Precision::PConfusion()),
      myLowBorder(1, 2),
      myUppBorder(1, 2),
      myDone(false)
{
  myC[0]         = (void*)&theC1;
  myC[1]         = (void*)&theC2;
  myLowBorder(1) = theUinf;
  myLowBorder(2) = theVinf;
  myUppBorder(1) = theUsup;
  myUppBorder(2) = theVsup;
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
void Extrema_GGenExtCC<TheCurve1,
                       TheCurveTool1,
                       TheCurve2,
                       TheCurveTool2,
                       ThePOnC,
                       ThePoint,
                       TheExtPC>::SetParams(const TheCurve1& theC1,
                                            const TheCurve2& theC2,
                                            const double     theUinf,
                                            const double     theUsup,
                                            const double     theVinf,
                                            const double     theVsup)
{
  myC[0]         = (void*)&theC1;
  myC[1]         = (void*)&theC2;
  myLowBorder(1) = theUinf;
  myLowBorder(2) = theVinf;
  myUppBorder(1) = theUsup;
  myUppBorder(2) = theVsup;
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
void Extrema_GGenExtCC<TheCurve1,
                       TheCurveTool1,
                       TheCurve2,
                       TheCurveTool2,
                       ThePOnC,
                       ThePoint,
                       TheExtPC>::SetTolerance(const double theTol)
{
  myCurveMinTol = theTol;
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
void Extrema_GGenExtCC<TheCurve1,
                       TheCurveTool1,
                       TheCurve2,
                       TheCurveTool2,
                       ThePOnC,
                       ThePoint,
                       TheExtPC>::SetSingleSolutionFlag(const bool theFlag)
{
  myIsFindSingleSolution = theFlag;
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
bool Extrema_GGenExtCC<TheCurve1,
                       TheCurveTool1,
                       TheCurve2,
                       TheCurveTool2,
                       ThePOnC,
                       ThePoint,
                       TheExtPC>::GetSingleSolutionFlag() const
{
  return myIsFindSingleSolution;
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
void Extrema_GGenExtCC<TheCurve1,
                       TheCurveTool1,
                       TheCurve2,
                       TheCurveTool2,
                       ThePOnC,
                       ThePoint,
                       TheExtPC>::Perform()
{
  myDone     = false;
  myParallel = false;

  TheCurve1& C1 = *(TheCurve1*)myC[0];
  TheCurve2& C2 = *(TheCurve2*)myC[1];

  int           aNbInter[2];
  GeomAbs_Shape aContinuity = GeomAbs_C2;
  aNbInter[0]               = C1.NbIntervals(aContinuity);
  aNbInter[1]               = C2.NbIntervals(aContinuity);

  if (aNbInter[0] * aNbInter[1] > 100)
  {
    aContinuity = GeomAbs_C1;
    aNbInter[0] = C1.NbIntervals(aContinuity);
    aNbInter[1] = C2.NbIntervals(aContinuity);
  }

  double       anL[2];
  int          indmax = -1, indmin = -1;
  const double mult = 20.;
  if (!(Precision::IsInfinite(C1.FirstParameter()) || Precision::IsInfinite(C1.LastParameter())
        || Precision::IsInfinite(C2.FirstParameter()) || Precision::IsInfinite(C2.LastParameter())))
  {
    anL[0] = GCPnts_AbscissaPoint::Length(C1);
    anL[1] = GCPnts_AbscissaPoint::Length(C2);
    if (anL[0] / aNbInter[0] > mult * anL[1] / aNbInter[1])
    {
      indmax = 0;
      indmin = 1;
    }
    else if (anL[1] / aNbInter[1] > mult * anL[0] / aNbInter[0])
    {
      indmax = 1;
      indmin = 0;
    }
  }
  int aNbIntOpt = 0;
  if (indmax >= 0)
  {
    aNbIntOpt = RealToInt(anL[indmax] * aNbInter[indmin] / anL[indmin] / (mult / 4.)) + 1;
    if (aNbIntOpt > 100 || aNbIntOpt < aNbInter[indmax])
    {
      indmax = -1;
    }
    else
    {
      if (aNbIntOpt * aNbInter[indmin] > 100)
      {
        aNbIntOpt = 100 / aNbInter[indmin];
        if (aNbIntOpt < aNbInter[indmax])
        {
          indmax = -1;
        }
      }
    }
  }

  occ::handle<NCollection_HArray1<double>> anIntervals1 =
    new NCollection_HArray1<double>(1, aNbInter[0] + 1);
  occ::handle<NCollection_HArray1<double>> anIntervals2 =
    new NCollection_HArray1<double>(1, aNbInter[1] + 1);
  C1.Intervals(anIntervals1->ChangeArray1(), aContinuity);
  C2.Intervals(anIntervals2->ChangeArray1(), aContinuity);
  Extrema_GGenExtCC_FitIntervals(anIntervals1, myLowBorder(1), myUppBorder(1));
  Extrema_GGenExtCC_FitIntervals(anIntervals2, myLowBorder(2), myUppBorder(2));
  aNbInter[0] = anIntervals1->Length() - 1;
  aNbInter[1] = anIntervals2->Length() - 1;
  if (indmax >= 0)
  {
    if (indmax == 0)
    {
      Extrema_GGenExtCC_ChangeIntervals(anIntervals1, aNbIntOpt);
      aNbInter[0] = anIntervals1->Length() - 1;
    }
    else
    {
      Extrema_GGenExtCC_ChangeIntervals(anIntervals2, aNbIntOpt);
      aNbInter[1] = anIntervals2->Length() - 1;
    }
  }
  if (C1.IsClosed() && aNbInter[0] == 1)
  {
    Extrema_GGenExtCC_ChangeIntervals(anIntervals1, 3);
    aNbInter[0] = anIntervals1->Length() - 1;
  }
  if (C2.IsClosed() && aNbInter[1] == 1)
  {
    Extrema_GGenExtCC_ChangeIntervals(anIntervals2, 3);
    aNbInter[1] = anIntervals2->Length() - 1;
  }

  // Lipschitz constant is limited by derivatives of curves. Sampled gradient can raise it below.
  const double aMaxLC   = 10000.;
  double       aLC      = 100.0;
  const double aMaxDer1 = 1.0 / C1.Resolution(1.0);
  const double aMaxDer2 = 1.0 / C2.Resolution(1.0);
  double       aMaxDer  = std::max(aMaxDer1, aMaxDer2) * M_SQRT2;
  if (aLC > aMaxDer)
    aLC = aMaxDer;

  bool         isConstLockedFlag = false;
  const double aCR               = 0.001;
  if (aMaxDer1 / aMaxDer < aCR || aMaxDer2 / aMaxDer < aCR)
  {
    isConstLockedFlag = true;
  }
  if (aMaxDer > aMaxLC)
  {
    aLC               = aMaxLC;
    isConstLockedFlag = true;
  }
  if (C1.GetType() == GeomAbs_Line)
  {
    aMaxDer = 1.0 / C2.Resolution(1.0);
    if (aLC > aMaxDer)
    {
      isConstLockedFlag = true;
      aLC               = aMaxDer;
    }
  }
  if (C2.GetType() == GeomAbs_Line)
  {
    aMaxDer = 1.0 / C1.Resolution(1.0);
    if (aLC > aMaxDer)
    {
      isConstLockedFlag = true;
      aLC               = aMaxDer;
    }
  }

  Extrema_GlobOptFuncCCC2 aFunc(C1, C2);
  if (aLC < aMaxLC || aMaxDer > aMaxLC)
  {
    MathUtils_Vector aT(1, 2), aG(1, 2);
    double           aF, aMaxG = 0.;
    double           t1, t2, dt1, dt2;
    int              n1 = 21, n2 = 21, i1, i2;
    dt1 = (C1.LastParameter() - C1.FirstParameter()) / (n1 - 1);
    dt2 = (C2.LastParameter() - C2.FirstParameter()) / (n2 - 1);
    for (i1 = 1, t1 = C1.FirstParameter(); i1 <= n1; ++i1, t1 += dt1)
    {
      aT(1) = t1;
      for (i2 = 1, t2 = C2.FirstParameter(); i2 <= n2; ++i2, t2 += dt2)
      {
        aT(2) = t2;
        aFunc.Values(aT, aF, aG);
        double aMod = aG(1) * aG(1) + aG(2) * aG(2);
        aMaxG       = std::max(aMaxG, aMod);
      }
    }
    aMaxG = std::sqrt(aMaxG);
    // Search misses narrow minima if constant is smaller than gradient.
    if (aMaxG > std::min(aMaxDer, 100. * aMaxLC))
    {
      aLC               = aMaxG;
      isConstLockedFlag = true;
    }
    else if (aMaxG < 0.1 * aMaxDer)
    {
      isConstLockedFlag = true;
    }
  }
  double aDiscTol  = 1.0e-2;
  double aValueTol = 1.0e-2;
  double aSameTol  = myCurveMinTol / (aDiscTol);

  MathOpt::LipschitzConfig aConfig;
  aConfig.LipschitzConstant  = aLC;
  aConfig.IsLipschitzLocked  = isConstLockedFlag;
  aConfig.MaxDerivativeOrder = aContinuity == GeomAbs_C2 ? 2 : 1;
  aConfig.MeshTolerance      = aDiscTol;
  aConfig.SameTolerance      = aSameTol;
  aConfig.ValueTolerance     = myCurveMinTol * myCurveMinTol;
  // Keep all minima which are equal within rounding, for example those of parallel curves.
  aConfig.RelativeValueTolerance = 1.0e-12;
  aConfig.IsSingleSolution       = GetSingleSolutionFlag();
  aConfig.TargetValue            = 0.0;
  MathOpt::LipschitzSolver<Extrema_GlobOptFuncCCC2> aFinder(aFunc,
                                                            myLowBorder,
                                                            myUppBorder,
                                                            aConfig);

  const double aCellSize = std::max(std::max(anIntervals1->Last() - anIntervals1->First(),
                                             anIntervals2->Last() - anIntervals2->First())
                                      * Precision::PConfusion() / (2.0 * M_SQRT2),
                                    Precision::PConfusion());
  Extrema_GGenExtCC_PointsInspector                         anInspector(aCellSize);
  NCollection_CellFilter<Extrema_GGenExtCC_PointsInspector> aFilter(aCellSize);
  NCollection_DynamicArray<gp_XY>                           aPnts;

  int              i, j;
  MathUtils_Vector aFirstBorderInterval(1, 2);
  MathUtils_Vector aSecondBorderInterval(1, 2);
  double           aF     = RealLast();
  double           aCurrF = RealLast();
  for (i = 1; i <= aNbInter[0]; i++)
  {
    for (j = 1; j <= aNbInter[1]; j++)
    {
      aFirstBorderInterval(1)  = anIntervals1->Value(i);
      aFirstBorderInterval(2)  = anIntervals2->Value(j);
      aSecondBorderInterval(1) = anIntervals1->Value(i + 1);
      aSecondBorderInterval(2) = anIntervals2->Value(j + 1);

      const MathOpt::LipschitzResult& aResult =
        aFinder.Perform(aFirstBorderInterval, aSecondBorderInterval);

      if (!aResult.Value)
      {
        continue;
      }
      aCurrF = std::sqrt(*aResult.Value);
      if (aCurrF >= aF + aSameTol * aValueTol)
      {
        continue;
      }

      if (aCurrF > aF - aSameTol * aValueTol)
      {
        if (aCurrF < aF)
          aF = aCurrF;
      }
      else
      {
        aF = aCurrF;
        aFilter.Reset(aCellSize);
        aPnts.Clear();
      }

      for (size_t aSolIdx = 0; aSolIdx < aResult.NbSolutions(); ++aSolIdx)
      {
        const gp_XY aPnt2d(aResult.Coordinate(aSolIdx, 0), aResult.Coordinate(aSolIdx, 1));

        gp_XY aXYmin = anInspector.Shift(aPnt2d, -aCellSize);
        gp_XY aXYmax = anInspector.Shift(aPnt2d, aCellSize);

        anInspector.ClearFind();
        anInspector.SetCurrent(aPnt2d);
        aFilter.Inspect(aXYmin, aXYmax, anInspector);
        if (!anInspector.isFind())
        {
          aFilter.Add(aPnt2d, aPnt2d);
          aPnts.Append(aPnt2d);
        }
      }
    }
  }

  const int aNbSol = aPnts.Length();
  if (aNbSol == 0)
  {
    myDone = false;
    return;
  }

  myDone = true;

  if (aNbSol == 1)
  {
    const gp_XY& aSol = aPnts.First();
    myPoints1.Append(aSol.X());
    myPoints2.Append(aSol.Y());
    return;
  }

  std::sort(aPnts.begin(), aPnts.end(), Extrema_GGenExtCC_comp);

  // Of several coincident solutions keep one at a range end, otherwise one with smallest distance.
  const auto aNbAtBorder = [&](const gp_XY& theSol) {
    int aNb = 0;
    for (int aCoord = 1; aCoord <= 2; ++aCoord)
    {
      const double aParam = theSol.Coord(aCoord);
      aNb += std::min(aParam - myLowBorder(aCoord), myUppBorder(aCoord) - aParam)
                 <= Precision::PConfusion()
               ? 1
               : 0;
    }
    return aNb;
  };
  const auto anIsSamePair = [&](const gp_XY& theFirst, const gp_XY& theSecond) {
    const gp_XY    aMiddle = (theFirst + theSecond) * 0.5;
    const ThePoint aPoint1 = C1.Value(theFirst.X());
    const ThePoint aPoint2 = C2.Value(theFirst.Y());
    // Middle parameters distinguish two passes of a curve through one point.
    return aPoint1.Distance(C1.Value(theSecond.X())) <= Precision::Confusion()
           && aPoint2.Distance(C2.Value(theSecond.Y())) <= Precision::Confusion()
           && aPoint1.Distance(C1.Value(aMiddle.X())) <= Precision::Confusion()
           && aPoint2.Distance(C2.Value(aMiddle.Y())) <= Precision::Confusion();
  };
  const auto aSquareDistance = [&](const gp_XY& theSol) {
    return C1.Value(theSol.X()).SquareDistance(C2.Value(theSol.Y()));
  };
  NCollection_DynamicArray<gp_XY> aDistinct;
  for (const gp_XY& aSol : aPnts)
  {
    if (aDistinct.IsEmpty() || !anIsSamePair(aDistinct.Last(), aSol))
    {
      aDistinct.Append(aSol);
    }
    else
    {
      const int aNbNew  = aNbAtBorder(aSol);
      const int aNbKept = aNbAtBorder(aDistinct.Last());
      if (aNbNew > aNbKept
          || (aNbNew == aNbKept
              && aSquareDistance(aSol)
                   < (1.0 - aConfig.RelativeValueTolerance) * aSquareDistance(aDistinct.Last())))
      {
        aDistinct.ChangeLast() = aSol;
      }
    }
  }
  aPnts                 = std::move(aDistinct);
  const int aNbDistinct = aPnts.Length();
  if (aNbDistinct == 1)
  {
    const gp_XY& aSol = aPnts.First();
    myPoints1.Append(aSol.X());
    myPoints2.Append(aSol.Y());
    return;
  }

  NCollection_List<int> aSolutions;

  bool bSaveSolution       = true;
  bool bDirsCoinside       = true;
  bool bDifferentSolutions = false;

  double           aVal = 0.0;
  MathUtils_Vector aVec(1, 2, 0.0);

  for (int anIdx = 0; anIdx < aNbDistinct - 1; anIdx++)
  {
    const gp_XY& aCurrent = aPnts(anIdx);
    const gp_XY& aNext    = aPnts(anIdx + 1);

    aVec(1) = (aCurrent.X() + aNext.X()) * 0.5;
    aVec(2) = (aCurrent.Y() + aNext.Y()) * 0.5;

    aFunc.Value(aVec, aVal);
    aVal = std::sqrt(aVal);
    if (std::abs(aVal - aF) < Precision::Confusion())
    {
      if (bSaveSolution)
      {
        aSolutions.Append(anIdx);
        bSaveSolution = false;
      }
    }
    else
    {
      aSolutions.Append(anIdx);
      bSaveSolution = true;
    }

    if (!bDifferentSolutions)
    {
      if (aNext.X() > aCurrent.X())
      {
        if (aNext.Y() > aCurrent.Y())
        {
          bDifferentSolutions = true;
          bDirsCoinside       = true;
        }
        else if (aNext.Y() < aCurrent.Y())
        {
          bDifferentSolutions = true;
          bDirsCoinside       = false;
        }
      }
    }
  }
  aSolutions.Append(aNbDistinct - 1);

  // Solutions at one point (crossing or contact) do not make curves parallel.
  bool isParallel = false;
  if (bDifferentSolutions)
  {
    // Take direction from most steps, because first two solutions can be on different branches.
    int aNbSame = 0, aNbOpposite = 0;
    for (int anIdx = 0; anIdx < aNbDistinct - 1; anIdx++)
    {
      const double aStep = aPnts(anIdx + 1).Y() - aPnts(anIdx).Y();
      aNbSame += aStep > 0.0 ? 1 : 0;
      aNbOpposite += aStep < 0.0 ? 1 : 0;
    }
    bDirsCoinside = aNbSame >= aNbOpposite;

    isParallel = Extrema_GGenExtCC_IsCommonStretch<TheCurve1, TheCurve2, TheExtPC, ThePoint>(
      C1,
      C2,
      gp_XY(myLowBorder(1), myLowBorder(2)),
      gp_XY(myUppBorder(1), myUppBorder(2)),
      aF,
      aPnts);
  }

  if (isParallel)
  {
    double aT1[2] = {myLowBorder(1), myUppBorder(1)};

    TheExtPC anExtPC1, anExtPC2;
    anExtPC1.Initialize(C1, myLowBorder(1), myUppBorder(1));
    anExtPC2.Initialize(C2, myLowBorder(2), myUppBorder(2));

    const auto anIsEndsAtDistance = [&](const bool theIsSameDirection) {
      double aT2[2] = {theIsSameDirection ? myLowBorder(2) : myUppBorder(2),
                       theIsSameDirection ? myUppBorder(2) : myLowBorder(2)};
      for (int iT = 0; iT < 2; ++iT)
      {
        double aDist1 =
          Extrema_GGenExtCC_ProjPOnC<TheCurve2, TheExtPC, ThePoint>(C1.Value(aT1[iT]), anExtPC2);
        double aDist2 =
          Extrema_GGenExtCC_ProjPOnC<TheCurve1, TheExtPC, ThePoint>(C2.Value(aT2[iT]), anExtPC1);
        // aDist is squared: first test is weaker for distances below 0.5, second one above.
        const double aDist = std::min(aDist1, aDist2);
        if (!(std::abs(aDist - aF * aF) < Precision::Confusion()
              || std::abs(std::sqrt(aDist) - aF) < Precision::Confusion()))
        {
          return false;
        }
      }
      return true;
    };
    isParallel = anIsEndsAtDistance(bDirsCoinside);
  }

  if (isParallel)
  {
    const gp_XY& aSol = aPnts.First();
    myPoints1.Append(aSol.X());
    myPoints2.Append(aSol.Y());
    myParallel = true;
  }
  else
  {
    NCollection_List<int>::Iterator aItSol(aSolutions);
    for (; aItSol.More(); aItSol.Next())
    {
      const gp_XY& aSol = aPnts(aItSol.Value());
      myPoints1.Append(aSol.X());
      myPoints2.Append(aSol.Y());
    }
  }
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
bool Extrema_GGenExtCC<TheCurve1,
                       TheCurveTool1,
                       TheCurve2,
                       TheCurveTool2,
                       ThePOnC,
                       ThePoint,
                       TheExtPC>::IsDone() const
{
  return myDone;
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
bool Extrema_GGenExtCC<TheCurve1,
                       TheCurveTool1,
                       TheCurve2,
                       TheCurveTool2,
                       ThePOnC,
                       ThePoint,
                       TheExtPC>::IsParallel() const
{
  if (!IsDone())
    throw StdFail_NotDone();
  return myParallel;
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
int Extrema_GGenExtCC<TheCurve1,
                      TheCurveTool1,
                      TheCurve2,
                      TheCurveTool2,
                      ThePOnC,
                      ThePoint,
                      TheExtPC>::NbExt() const
{
  if (!IsDone())
    throw StdFail_NotDone();
  return myPoints1.Length();
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
double Extrema_GGenExtCC<TheCurve1,
                         TheCurveTool1,
                         TheCurve2,
                         TheCurveTool2,
                         ThePOnC,
                         ThePoint,
                         TheExtPC>::SquareDistance(const int theN) const
{
  if (theN < 1 || theN > NbExt())
  {
    throw Standard_OutOfRange();
  }

  return TheCurveTool1::Value(*((TheCurve1*)myC[0]), myPoints1(theN))
    .SquareDistance(TheCurveTool2::Value(*((TheCurve2*)myC[1]), myPoints2(theN)));
}

//=================================================================================================

template <typename TheCurve1,
          typename TheCurveTool1,
          typename TheCurve2,
          typename TheCurveTool2,
          typename ThePOnC,
          typename ThePoint,
          typename TheExtPC>
void Extrema_GGenExtCC<TheCurve1,
                       TheCurveTool1,
                       TheCurve2,
                       TheCurveTool2,
                       ThePOnC,
                       ThePoint,
                       TheExtPC>::Points(const int theN, ThePOnC& theP1, ThePOnC& theP2) const
{
  if (theN < 1 || theN > NbExt())
  {
    throw Standard_OutOfRange();
  }

  theP1.SetValues(myPoints1(theN), TheCurveTool1::Value(*((TheCurve1*)myC[0]), myPoints1(theN)));
  theP2.SetValues(myPoints2(theN), TheCurveTool2::Value(*((TheCurve2*)myC[1]), myPoints2(theN)));
}

#endif // _Extrema_GGenExtCC_HeaderFile
