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
#include <BSplSLib.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>

#include <cmath>
#include <initializer_list>
#include <limits>

namespace
{
constexpr int    THE_DEGREE    = 3;
constexpr double THE_PI        = 0x1.921fb54442d18p+1;
constexpr double THE_TOLERANCE = 0x1p-50;

//==================================================================================================

// The middle knot is one ulp below PI, as in the failing insertion.
void setInsertionKnots(NCollection_Array1<double>& theKnots,
                       NCollection_Array1<int>&    theMults,
                       const bool                  thePeriodic)
{
  for (size_t anOffset = 0; anOffset < theKnots.Size(); ++anOffset)
  {
    theKnots.ChangeAt(anOffset) = 2.0 * THE_PI * static_cast<double>(anOffset) / 22;
    theMults.ChangeAt(anOffset) = 1;
  }
  theKnots.ChangeAt(11) = std::nextafter(THE_PI, 0.0);
  theKnots.ChangeAt(22) = 2.0 * THE_PI;
  if (!thePeriodic)
  {
    theMults.ChangeAt(0) = theMults.ChangeAt(22) = THE_DEGREE + 1;
  }
}

//==================================================================================================

// Check the raw 2D interface, including the output arrays used by the curve wrappers.
void checkInsertion(const NCollection_Array1<double>& theAddKnots,
                    const NCollection_Array1<int>*    theAddMults,
                    const bool                        theAdd,
                    const bool                        thePeriodic,
                    const int                         theExpectedKnots,
                    const int                         theExpectedPoles)
{
  NCollection_Array1<double> aKnots(1, 23);
  NCollection_Array1<int>    aMults(1, 23);
  setInsertionKnots(aKnots, aMults, thePeriodic);
  const int                  anOldNbPoles = BSplCLib::NbPoles(THE_DEGREE, thePeriodic, aMults);
  NCollection_Array1<double> aPoles(1, 2 * anOldNbPoles);
  for (int anIndex = aPoles.Lower(); anIndex <= aPoles.Upper(); ++anIndex)
  {
    aPoles(anIndex) = anIndex;
  }

  int aNbPoles = 0, aNbKnots = 0;
  ASSERT_TRUE(BSplCLib::PrepareInsertKnots(THE_DEGREE,
                                           thePeriodic,
                                           aKnots,
                                           aMults,
                                           theAddKnots,
                                           theAddMults,
                                           aNbPoles,
                                           aNbKnots,
                                           THE_TOLERANCE,
                                           theAdd));
  ASSERT_EQ(aNbKnots, theExpectedKnots);
  ASSERT_EQ(aNbPoles, theExpectedPoles);

  // Keep guard elements outside the declared result bounds. Unchecked writes in
  // a No_Exception build remain inside this storage and fail the assertions.
  const double               aGuard = std::numeric_limits<double>::quiet_NaN();
  NCollection_Array1<double> aKnotStorage(1, aNbKnots + THE_DEGREE + 1);
  NCollection_Array1<int>    aMultStorage(1, aKnotStorage.Length());
  NCollection_Array1<double> aPoleStorage(1, 2 * aNbPoles + 2 * (THE_DEGREE + 1));
  aKnotStorage.Init(aGuard);
  aMultStorage.Init(-1);
  aPoleStorage.Init(aGuard);
  NCollection_Array1<double> aNewKnots(aKnotStorage.First(), 1, aNbKnots);
  NCollection_Array1<int>    aNewMults(aMultStorage.First(), 1, aNbKnots);
  NCollection_Array1<double> aNewPoles(aPoleStorage.First(), 1, 2 * aNbPoles);
  BSplCLib::InsertKnots(THE_DEGREE,
                        thePeriodic,
                        2,
                        aPoles,
                        aKnots,
                        aMults,
                        theAddKnots,
                        theAddMults,
                        aNewPoles,
                        aNewKnots,
                        aNewMults,
                        THE_TOLERANCE,
                        theAdd);

  int aWrittenKnots = 0;
  for (int anIndex = aKnotStorage.Lower(); anIndex <= aKnotStorage.Upper(); ++anIndex)
  {
    if (std::isfinite(aKnotStorage(anIndex)))
    {
      ++aWrittenKnots;
    }
    if (anIndex > aNbKnots)
    {
      EXPECT_TRUE(std::isnan(aKnotStorage(anIndex)));
      EXPECT_EQ(aMultStorage(anIndex), -1);
    }
  }
  ASSERT_EQ(aWrittenKnots, aNbKnots);
  for (int anIndex = aNewKnots.Lower(); anIndex <= aNewKnots.Upper(); ++anIndex)
  {
    ASSERT_TRUE(std::isfinite(aNewKnots(anIndex)));
    ASSERT_GT(aNewMults(anIndex), 0);
    if (anIndex > aNewKnots.Lower())
    {
      ASSERT_GT(aNewKnots(anIndex), aNewKnots(anIndex - 1));
    }
  }
  ASSERT_EQ(BSplCLib::NbPoles(THE_DEGREE, thePeriodic, aNewMults), aNbPoles);
  for (int anIndex = aPoleStorage.Lower(); anIndex <= aPoleStorage.Upper(); ++anIndex)
  {
    if (anIndex <= aNewPoles.Upper())
    {
      ASSERT_TRUE(std::isfinite(aPoleStorage(anIndex)));
    }
    else
    {
      EXPECT_TRUE(std::isnan(aPoleStorage(anIndex)));
    }
  }

  NCollection_Array1<gp_Pnt2d> anOldPoints(1, anOldNbPoles);
  NCollection_Array1<gp_Pnt2d> aNewPoints(1, aNbPoles);
  for (int anIndex = 1; anIndex <= anOldNbPoles; ++anIndex)
  {
    anOldPoints(anIndex).SetCoord(aPoles(2 * anIndex - 1), aPoles(2 * anIndex));
  }
  for (int anIndex = 1; anIndex <= aNbPoles; ++anIndex)
  {
    aNewPoints(anIndex).SetCoord(aNewPoles(2 * anIndex - 1), aNewPoles(2 * anIndex));
  }

  // The poles are at most 50. This allows roundoff from cubic insertion and
  // evaluation while detecting changed geometry or wrapped pole writes.
  for (int aSample = 0; aSample <= 64; ++aSample)
  {
    const double aParameter = 2.0 * THE_PI * aSample / 64;
    gp_Pnt2d     anOldPoint, aNewPoint;
    BSplCLib::D0(aParameter,
                 0,
                 THE_DEGREE,
                 thePeriodic,
                 anOldPoints,
                 nullptr,
                 aKnots,
                 &aMults,
                 anOldPoint);
    BSplCLib::D0(aParameter,
                 0,
                 THE_DEGREE,
                 thePeriodic,
                 aNewPoints,
                 nullptr,
                 aNewKnots,
                 &aNewMults,
                 aNewPoint);
    EXPECT_NEAR(anOldPoint.Distance(aNewPoint), 0.0, 1.0e-11) << "U=" << aParameter;
  }
  for (const double aParameter : theAddKnots)
  {
    gp_Pnt2d anOldPoint, aNewPoint;
    BSplCLib::D0(aParameter,
                 0,
                 THE_DEGREE,
                 thePeriodic,
                 anOldPoints,
                 nullptr,
                 aKnots,
                 &aMults,
                 anOldPoint);
    BSplCLib::D0(aParameter,
                 0,
                 THE_DEGREE,
                 thePeriodic,
                 aNewPoints,
                 nullptr,
                 aNewKnots,
                 &aNewMults,
                 aNewPoint);
    EXPECT_NEAR(anOldPoint.Distance(aNewPoint), 0.0, 1.0e-11);
  }
}
} // namespace

//==================================================================================================

TEST(BSplCLibTest, InsertKnots_NontransitiveTolerance_CountsAndGeometry)
{
  NCollection_Array1<double> anAddKnots(1, 2);
  NCollection_Array1<int>    anAddMults(1, 2);
  anAddKnots(1) = THE_PI;
  anAddKnots(2) = 0x1.921fb54442d1ap+1;
  anAddMults.Init(THE_DEGREE);
  checkInsertion(anAddKnots, &anAddMults, false, false, 23, 27);
}

//==================================================================================================

TEST(BSplCLibTest, InsertKnots_SecondKnotUlpScan_CountsAndGeometry)
{
  NCollection_Array1<double> anAddKnots(-1, 0);
  NCollection_Array1<int>    anAddMults(-1, 0);
  anAddKnots(-1) = anAddKnots(0) = THE_PI;
  anAddMults.Init(THE_DEGREE);
  for (int anOffset = 0; anOffset <= 8; ++anOffset)
  {
    SCOPED_TRACE(anOffset);
    for (const bool isPeriodic : {false, true})
    {
      for (const bool isAdd : {false, true})
      {
        SCOPED_TRACE(isPeriodic);
        SCOPED_TRACE(isAdd);
        const int aNbKnots = anOffset <= 2 ? 23 : 24;
        const int aNbPoles = (isPeriodic ? 24 : 27) + (anOffset <= 2 ? 0 : 3);
        checkInsertion(anAddKnots, &anAddMults, isAdd, isPeriodic, aNbKnots, aNbPoles);
      }
    }
    anAddKnots(0) = std::nextafter(anAddKnots(0), std::numeric_limits<double>::infinity());
  }
}

//==================================================================================================

TEST(BSplCLibTest, InsertKnots_GroupMultiplicities_MaximumAndSum)
{
  NCollection_Array1<double> anAddKnots(1, 2);
  NCollection_Array1<int>    anAddMults(1, 2);
  anAddKnots(1) = THE_PI;
  anAddKnots(2) = 0x1.921fb54442d1ap+1;
  anAddMults(1) = 1;
  anAddMults(2) = THE_DEGREE;
  checkInsertion(anAddKnots, &anAddMults, false, false, 23, 27);
  checkInsertion(anAddKnots, &anAddMults, true, false, 23, 27);
  checkInsertion(anAddKnots, nullptr, false, false, 23, 25);
  checkInsertion(anAddKnots, nullptr, true, false, 23, 27);
  anAddMults(1) = -1;
  anAddMults(2) = 0;
  checkInsertion(anAddKnots, &anAddMults, true, false, 23, 25);
  anAddKnots(2) = THE_PI + 0.1;
  anAddMults.Init(THE_DEGREE);
  checkInsertion(anAddKnots, &anAddMults, false, false, 24, 30);
}

//==================================================================================================

TEST(BSplCLibTest, InsertKnots_PeriodicEndpoints_CountOnce)
{
  NCollection_Array1<double> anAddKnots(1, 2);
  NCollection_Array1<int>    anAddMults(1, 2);
  anAddKnots(1) = 0.0;
  anAddKnots(2) = 2.0 * THE_PI;
  anAddMults.Init(THE_DEGREE);
  checkInsertion(anAddKnots, &anAddMults, false, true, 23, 24);
  anAddMults.Init(1);
  checkInsertion(anAddKnots, &anAddMults, true, true, 23, 23);
}

//==================================================================================================

TEST(BSplCLibTest, PrepareInsertKnots_DecreasingWithinGroup_Rejects)
{
  NCollection_Array1<double> aKnots(1, 23), anAddKnots(1, 3);
  NCollection_Array1<int>    aMults(1, 23);
  setInsertionKnots(aKnots, aMults, false);
  anAddKnots(1) = THE_PI;
  anAddKnots(2) = std::nextafter(THE_PI, std::numeric_limits<double>::infinity());
  anAddKnots(3) = THE_PI;
  int aNbPoles = 0, aNbKnots = 0;
  EXPECT_FALSE(BSplCLib::PrepareInsertKnots(THE_DEGREE,
                                            false,
                                            aKnots,
                                            aMults,
                                            anAddKnots,
                                            nullptr,
                                            aNbPoles,
                                            aNbKnots,
                                            THE_TOLERANCE,
                                            false));
}

//==================================================================================================

TEST(BSplCLibTest, InsertKnots_NontransitiveTolerance_BothDirections)
{
  NCollection_Array1<double> aKnots(1, 23), anAddKnots(1, 2);
  NCollection_Array1<int>    aMults(1, 23), anAddMults(1, 2);
  setInsertionKnots(aKnots, aMults, false);
  anAddKnots(1) = THE_PI;
  anAddKnots(2) = 0x1.921fb54442d1ap+1;
  anAddMults.Init(THE_DEGREE);
  int aNbPoles = 0, aNbKnots = 0;
  ASSERT_TRUE(BSplCLib::PrepareInsertKnots(THE_DEGREE,
                                           false,
                                           aKnots,
                                           aMults,
                                           anAddKnots,
                                           &anAddMults,
                                           aNbPoles,
                                           aNbKnots,
                                           THE_TOLERANCE,
                                           false));
  ASSERT_EQ(aNbPoles, 27);
  ASSERT_EQ(aNbKnots, 23);
  for (const bool isU : {false, true})
  {
    SCOPED_TRACE(isU);
    NCollection_Array2<gp_Pnt> aPoles(1, isU ? 25 : 2, 1, isU ? 2 : 25);
    NCollection_Array2<gp_Pnt> aNewPoles(1, isU ? aNbPoles : 2, 1, isU ? 2 : aNbPoles);
    for (int aRow = aPoles.LowerRow(); aRow <= aPoles.UpperRow(); ++aRow)
    {
      for (int aCol = aPoles.LowerCol(); aCol <= aPoles.UpperCol(); ++aCol)
      {
        const int anAlong  = isU ? aRow : aCol;
        const int anAcross = isU ? aCol : aRow;
        aPoles(aRow, aCol).SetCoord(2 * anAlong - 1, 2 * anAlong, anAcross);
      }
    }
    NCollection_Array1<double> aKnotStorage(1, aNbKnots + THE_DEGREE + 1);
    NCollection_Array1<int>    aMultStorage(1, aKnotStorage.Length());
    aKnotStorage.Init(std::numeric_limits<double>::quiet_NaN());
    aMultStorage.Init(-1);
    NCollection_Array1<double> aNewKnots(aKnotStorage.First(), 1, aNbKnots);
    NCollection_Array1<int>    aNewMults(aMultStorage.First(), 1, aNbKnots);
    BSplSLib::InsertKnots(isU,
                          THE_DEGREE,
                          false,
                          aPoles,
                          nullptr,
                          aKnots,
                          aMults,
                          anAddKnots,
                          &anAddMults,
                          aNewPoles,
                          nullptr,
                          aNewKnots,
                          aNewMults,
                          THE_TOLERANCE,
                          false);
    for (int anIndex = aNbKnots + 1; anIndex <= aKnotStorage.Upper(); ++anIndex)
    {
      ASSERT_TRUE(std::isnan(aKnotStorage(anIndex)));
      ASSERT_EQ(aMultStorage(anIndex), -1);
    }
    ASSERT_EQ(BSplCLib::NbPoles(THE_DEGREE, false, aNewMults), aNbPoles);
    NCollection_Array1<gp_Pnt> anOldRow(1, 25), aNewRow(1, aNbPoles);
    for (int anAcross = 1; anAcross <= 2; ++anAcross)
    {
      for (int anIndex = 1; anIndex <= 25; ++anIndex)
      {
        anOldRow(anIndex) = isU ? aPoles(anIndex, anAcross) : aPoles(anAcross, anIndex);
      }
      for (int anIndex = 1; anIndex <= aNbPoles; ++anIndex)
      {
        aNewRow(anIndex) = isU ? aNewPoles(anIndex, anAcross) : aNewPoles(anAcross, anIndex);
      }
      for (int aSample = 0; aSample <= 32; ++aSample)
      {
        const double aParameter = 2.0 * THE_PI * aSample / 32;
        gp_Pnt       anOldPoint, aNewPoint;
        BSplCLib::D0(aParameter,
                     0,
                     THE_DEGREE,
                     false,
                     anOldRow,
                     nullptr,
                     aKnots,
                     &aMults,
                     anOldPoint);
        BSplCLib::D0(aParameter,
                     0,
                     THE_DEGREE,
                     false,
                     aNewRow,
                     nullptr,
                     aNewKnots,
                     &aNewMults,
                     aNewPoint);
        EXPECT_NEAR(anOldPoint.Distance(aNewPoint), 0.0, 1.0e-11);
      }
    }
  }
}

TEST(BSplCLibTest, PeriodicInsertionAcrossEpsilonChangeKeepsSeamMultiplicity)
{
  const double                     aValues[]   = {0., 2., 4., 6., 8.};
  const int                        aCounts[]   = {1, 1, 1, 1, 1};
  const double                     aRequests[] = {1. - 0x1p-52, 1.};
  const NCollection_Array1<double> aKnots(aValues[0], 1, 5);
  const NCollection_Array1<int>    aMults(aCounts[0], 1, 5);
  const NCollection_Array1<double> anAdd(aRequests[0], 1, 2);
  int                              aNbPoles = 0, aNbKnots = 0;
  ASSERT_TRUE(BSplCLib::PrepareInsertKnots(3,
                                           true,
                                           aKnots,
                                           aMults,
                                           anAdd,
                                           nullptr,
                                           aNbPoles,
                                           aNbKnots,
                                           0.,
                                           true));
  ASSERT_EQ(aNbKnots, 6);
  ASSERT_EQ(aNbPoles, 6);
  NCollection_Array1<double> aPoles(1, 4), aNewPoles(1, aNbPoles), aNewKnots(1, aNbKnots);
  NCollection_Array1<int>    aNewMults(1, aNbKnots);
  aPoles.Init(1.);
  BSplCLib::InsertKnots(3,
                        true,
                        1,
                        aPoles,
                        aKnots,
                        aMults,
                        anAdd,
                        nullptr,
                        aNewPoles,
                        aNewKnots,
                        aNewMults,
                        0.,
                        true);
  EXPECT_EQ(aNewMults.First(), 1);
  EXPECT_EQ(aNewMults(2), 2);
  EXPECT_EQ(aNewMults.Last(), 1);
}

TEST(BSplCLibTest, DegreeZeroRepeatedRequestsPreservePoleCount)
{
  const double                     aValues[]   = {0., 1.};
  const int                        aCounts[]   = {1, 1};
  const double                     aRequests[] = {0.5, 0.5};
  const NCollection_Array1<double> aKnots(aValues[0], 1, 2);
  const NCollection_Array1<int>    aMults(aCounts[0], 1, 2);
  const NCollection_Array1<double> anAdd(aRequests[0], 1, 2);
  int                              aNbPoles = 0, aNbKnots = 0;
  ASSERT_TRUE(BSplCLib::PrepareInsertKnots(0,
                                           false,
                                           aKnots,
                                           aMults,
                                           anAdd,
                                           nullptr,
                                           aNbPoles,
                                           aNbKnots,
                                           0.,
                                           false));
  EXPECT_EQ(aNbKnots, 2);
  EXPECT_EQ(aNbPoles, 1);
}
