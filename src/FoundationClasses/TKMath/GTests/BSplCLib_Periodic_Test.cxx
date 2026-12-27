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

#include <BSplCLib.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_XY.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_LinearVector.hxx>
#include <Precision.hxx>

#include <cstddef>

#include <gtest/gtest.h>

namespace
{
//==================================================================================================

//! Value of basis function starting at flat knot theIndex.
double basis(const NCollection_LinearVector<double>& theKnots,
             const size_t                            theIndex,
             const int                               theDegree,
             const double                            theU)
{
  const double aFirst = theKnots.Value(theIndex);
  const double aNext  = theKnots.Value(theIndex + 1);
  if (theDegree == 0)
  {
    return theU >= aFirst && theU < aNext ? 1.0 : 0.0;
  }
  const double aLast    = theKnots.Value(theIndex + theDegree + 1);
  const double aLeftEnd = theKnots.Value(theIndex + theDegree);
  double       aValue   = 0.0;
  if (aLeftEnd > aFirst)
  {
    aValue +=
      (theU - aFirst) / (aLeftEnd - aFirst) * basis(theKnots, theIndex, theDegree - 1, theU);
  }
  if (aLast > aNext)
  {
    aValue += (aLast - theU) / (aLast - aNext) * basis(theKnots, theIndex + 1, theDegree - 1, theU);
  }
  return aValue;
}

//==================================================================================================

//! Point of periodic curve as plain sum over many periods of its knots and poles.
gp_Pnt2d directSum(const int                           theDegree,
                   const NCollection_Array1<double>&   theKnots,
                   const NCollection_Array1<int>&      theMults,
                   const NCollection_Array1<gp_Pnt2d>& thePoles,
                   const double                        theU)
{
  // Enough periods for support of every basis function reaching domain.
  constexpr int                    THE_TURNS = 8;
  const double                     aPeriod   = theKnots.Last() - theKnots.First();
  NCollection_LinearVector<double> aLine;
  for (int aTurn = -THE_TURNS; aTurn <= THE_TURNS; ++aTurn)
  {
    for (int aKnot = theKnots.Lower(); aKnot < theKnots.Upper(); ++aKnot)
    {
      for (int aCopy = 0; aCopy < theMults(aKnot); ++aCopy)
      {
        aLine.Append(theKnots(aKnot) + aTurn * aPeriod);
      }
    }
  }
  // Pole cycle starts degree + 1 - Mults(1) flat knots before Knots(1).
  const int aNbPoles = thePoles.Length();
  const int aStart   = THE_TURNS * aNbPoles - (theDegree + 1 - theMults.First());
  gp_XY     aSum(0.0, 0.0);
  for (int anIndex = 0; anIndex + theDegree + 1 < static_cast<int>(aLine.Size()); ++anIndex)
  {
    const int aPole = ((anIndex - aStart) % aNbPoles + aNbPoles) % aNbPoles;
    aSum += thePoles.At(aPole).XY() * basis(aLine, anIndex, theDegree, theU);
  }
  return gp_Pnt2d(aSum);
}

//==================================================================================================

//! Compare evaluated curve with direct sum of source curve over one period.
void expectSameCurve(const int                           theSourceDegree,
                     const NCollection_Array1<double>&   theSourceKnots,
                     const NCollection_Array1<int>&      theSourceMults,
                     const NCollection_Array1<gp_Pnt2d>& theSourcePoles,
                     const int                           theDegree,
                     const bool                          thePeriodic,
                     const NCollection_Array1<gp_Pnt2d>& thePoles,
                     const NCollection_Array1<double>&   theKnots,
                     const NCollection_Array1<int>*      theMults)
{
  constexpr int THE_SAMPLES = 16;
  const double  aFirst      = theSourceKnots.First();
  const double  aStep       = (theSourceKnots.Last() - aFirst) / THE_SAMPLES;
  for (int aSample = 0; aSample < THE_SAMPLES; ++aSample)
  {
    const double aU = aFirst + (aSample + 0.25) * aStep;
    gp_Pnt2d     aPoint;
    BSplCLib::D0(aU, 0, theDegree, thePeriodic, thePoles, nullptr, theKnots, theMults, aPoint);
    const gp_Pnt2d anExpected =
      directSum(theSourceDegree, theSourceKnots, theSourceMults, theSourcePoles, aU);
    EXPECT_NEAR(aPoint.Distance(anExpected), 0.0, Precision::Confusion()) << "U = " << aU;
  }
}

//==================================================================================================

//! Check flat knots, both periodic evaluations, open form and degree elevation.
void checkPeriodicCurve(const int                           theDegree,
                        const NCollection_Array1<double>&   theKnots,
                        const NCollection_Array1<int>&      theMults,
                        const NCollection_Array1<gp_Pnt2d>& thePoles,
                        const NCollection_Array1<double>&   theFlatKnots)
{
  ASSERT_EQ(BSplCLib::KnotSequenceLength(theMults, theDegree, true), theFlatKnots.Length());
  NCollection_Array1<double> aFlatKnots(1, theFlatKnots.Length());
  BSplCLib::KnotSequence(theKnots, theMults, theDegree, true, aFlatKnots);
  for (int anIndex = 1; anIndex <= aFlatKnots.Length(); ++anIndex)
  {
    ASSERT_DOUBLE_EQ(aFlatKnots(anIndex), theFlatKnots(anIndex)) << "flat knot " << anIndex;
  }

  {
    SCOPED_TRACE("periodic, flat knots");
    expectSameCurve(theDegree,
                    theKnots,
                    theMults,
                    thePoles,
                    theDegree,
                    true,
                    thePoles,
                    aFlatKnots,
                    nullptr);
  }
  {
    SCOPED_TRACE("periodic, knots and multiplicities");
    expectSameCurve(theDegree,
                    theKnots,
                    theMults,
                    thePoles,
                    theDegree,
                    true,
                    thePoles,
                    theKnots,
                    &theMults);
  }

  // Open form has same flat knots as periodic one.
  int aNbKnots = 0;
  int aNbPoles = 0;
  BSplCLib::PrepareUnperiodize(theDegree, theMults, aNbKnots, aNbPoles);
  ASSERT_EQ(aNbPoles, theFlatKnots.Length() - theDegree - 1);
  NCollection_Array1<double>   anOpenKnots(1, aNbKnots);
  NCollection_Array1<int>      anOpenMults(1, aNbKnots);
  NCollection_Array1<gp_Pnt2d> anOpenPoles(1, aNbPoles);
  BSplCLib::Unperiodize(theDegree,
                        theMults,
                        theKnots,
                        thePoles,
                        nullptr,
                        anOpenMults,
                        anOpenKnots,
                        anOpenPoles,
                        nullptr);
  ASSERT_EQ(BSplCLib::KnotSequenceLength(anOpenMults, theDegree, false), theFlatKnots.Length());
  NCollection_Array1<double> anOpenFlatKnots(1, theFlatKnots.Length());
  BSplCLib::KnotSequence(anOpenKnots, anOpenMults, theDegree, false, anOpenFlatKnots);
  for (int anIndex = 1; anIndex <= anOpenFlatKnots.Length(); ++anIndex)
  {
    EXPECT_DOUBLE_EQ(anOpenFlatKnots(anIndex), theFlatKnots(anIndex)) << "open knot " << anIndex;
  }
  {
    SCOPED_TRACE("open form");
    expectSameCurve(theDegree,
                    theKnots,
                    theMults,
                    thePoles,
                    theDegree,
                    false,
                    anOpenPoles,
                    anOpenFlatKnots,
                    nullptr);
  }

  const int                    aNewDegree = theDegree + 1;
  NCollection_Array1<gp_Pnt2d> aNewPoles(1, thePoles.Length() + theKnots.Length() - 1);
  NCollection_Array1<double>   aNewKnots(1, theKnots.Length());
  NCollection_Array1<int>      aNewMults(1, theKnots.Length());
  BSplCLib::IncreaseDegree(theDegree,
                           aNewDegree,
                           true,
                           thePoles,
                           nullptr,
                           theKnots,
                           theMults,
                           aNewPoles,
                           nullptr,
                           aNewKnots,
                           aNewMults);
  for (int anIndex = 1; anIndex <= theKnots.Length(); ++anIndex)
  {
    EXPECT_DOUBLE_EQ(aNewKnots(anIndex), theKnots(anIndex));
    EXPECT_EQ(aNewMults(anIndex), theMults(anIndex) + 1);
  }
  {
    SCOPED_TRACE("elevated degree");
    expectSameCurve(theDegree,
                    theKnots,
                    theMults,
                    thePoles,
                    aNewDegree,
                    true,
                    aNewPoles,
                    aNewKnots,
                    &aNewMults);
  }
}

//==================================================================================================

template <size_t NbKnots, size_t NbPoles, size_t NbFlatKnots>
void checkPeriodicData(const int theDegree,
                       const double (&theKnots)[NbKnots],
                       const int (&theMults)[NbKnots],
                       const gp_Pnt2d (&thePoles)[NbPoles],
                       const double (&theFlatKnots)[NbFlatKnots])
{
  const NCollection_Array1<double>   aKnots(theKnots[0], 1, static_cast<int>(NbKnots));
  const NCollection_Array1<int>      aMults(theMults[0], 1, static_cast<int>(NbKnots));
  const NCollection_Array1<gp_Pnt2d> aPoles(thePoles[0], 1, static_cast<int>(NbPoles));
  const NCollection_Array1<double>   aFlatKnots(theFlatKnots[0], 1, static_cast<int>(NbFlatKnots));
  checkPeriodicCurve(theDegree, aKnots, aMults, aPoles, aFlatKnots);
}
} // namespace

//==================================================================================================

TEST(BSplCLibPeriodicTest, TwoPolesAtDegreeThree_MatchesDirectSum)
{
  // Extension on each side covers more than one period.
  const double   aKnots[] = {2.0, 5.0, 9.0};
  const int      aMults[] = {1, 1, 1};
  const gp_Pnt2d aPoles[] = {{0.0, 1.0}, {4.0, -2.0}};
  const double   aFlat[]  = {-9.0, -5.0, -2.0, 2.0, 5.0, 9.0, 12.0, 16.0, 19.0};
  checkPeriodicData(3, aKnots, aMults, aPoles, aFlat);
}

//==================================================================================================

TEST(BSplCLibPeriodicTest, PolesAndSeamMultiplicityEqualToDegree_MatchesDirectSum)
{
  const double   aKnots[] = {0.0, 1.0, 3.0, 6.0};
  const int      aMults[] = {1, 1, 1, 1};
  const gp_Pnt2d aPoles[] = {{0.0, 0.0}, {4.0, 1.0}, {1.0, 5.0}};
  const double   aFlat[]  = {-9.0, -6.0, -5.0, -3.0, 0.0, 1.0, 3.0, 6.0, 7.0, 9.0, 12.0, 13.0};
  checkPeriodicData(4, aKnots, aMults, aPoles, aFlat);
}

//==================================================================================================

TEST(BSplCLibPeriodicTest, DoubleSeamKnotWithFewPoles_MatchesDirectSum)
{
  const double   aKnots[] = {0.0, 1.0, 4.0};
  const int      aMults[] = {2, 1, 2};
  const gp_Pnt2d aPoles[] = {{0.0, 0.0}, {4.0, 1.0}, {1.0, 5.0}};
  const double   aFlat[]  = {-7.0, -4.0, -4.0, -3.0, 0.0, 0.0, 1.0, 4.0, 4.0, 5.0, 8.0, 8.0, 9.0};
  checkPeriodicData(5, aKnots, aMults, aPoles, aFlat);
}

//==================================================================================================

TEST(BSplCLibPeriodicTest, FivePolesAtDegreeThree_MatchesDirectSum)
{
  const double   aKnots[] = {0.0, 1.0, 2.0, 3.0, 4.0, 5.0};
  const int      aMults[] = {1, 1, 1, 1, 1, 1};
  const gp_Pnt2d aPoles[] = {{0.0, 0.0}, {4.0, 1.0}, {5.0, 4.0}, {2.0, 6.0}, {-1.0, 3.0}};
  const double   aFlat[]  = {-3.0, -2.0, -1.0, 0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0};
  checkPeriodicData(3, aKnots, aMults, aPoles, aFlat);
}
