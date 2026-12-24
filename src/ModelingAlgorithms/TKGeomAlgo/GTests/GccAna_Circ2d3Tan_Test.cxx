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

#include "GccTest_Argument.pxx"

#include <GccAna_Circ2d3Tan.hxx>
#include <GccEnt.hxx>
#include <GccEnt_QualifiedCirc.hxx>
#include <GccEnt_QualifiedLin.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_Circle.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Circ2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Lin2d.hxx>
#include <gp_Pnt2d.hxx>
#include <NCollection_Array1.hxx>
#include <Precision.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
gp_Circ2d makeCircle(const double theX, const double theY, const double theRadius)
{
  return gp_Circ2d(gp_Ax2d(gp_Pnt2d(theX, theY), gp_Dir2d(1.0, 0.0)), theRadius);
}

GccEnt_QualifiedCirc makeQualifiedCircle(const double theX,
                                         const double theY,
                                         const double theRadius)
{
  return GccEnt_QualifiedCirc(makeCircle(theX, theY, theRadius), GccEnt_unqualified);
}

GccEnt_QualifiedLin makeQualifiedLine(const double theX,
                                      const double theY,
                                      const double theDX,
                                      const double theDY)
{
  return GccEnt_QualifiedLin(gp_Lin2d(gp_Pnt2d(theX, theY), gp_Dir2d(theDX, theDY)),
                             GccEnt_unqualified);
}

double circleLength(const gp_Circ2d& theCircle)
{
  const occ::handle<Geom2d_Circle> aCurve = new Geom2d_Circle(theCircle);
  Geom2dAdaptor_Curve              anAdaptor(aCurve);
  return GCPnts_AbscissaPoint::Length(anAdaptor);
}

NCollection_Array1<double> makeExpectedLengths(const double* theValues, const int theLength)
{
  NCollection_Array1<double> anExpected(1, theLength);
  for (int anIndex = 1; anIndex <= theLength; ++anIndex)
  {
    anExpected.SetValue(anIndex, theValues[anIndex - 1]);
  }
  return anExpected;
}

void verifySolutionLengths(GccAna_Circ2d3Tan&                theSolver,
                           const NCollection_Array1<double>& theExpected)
{
  ASSERT_TRUE(theSolver.IsDone());
  ASSERT_GE(theSolver.NbSolutions(), theExpected.Length());

  for (int anIndex = 1; anIndex <= theExpected.Length(); ++anIndex)
  {
    const double    anExpectedLength = theExpected.Value(anIndex);
    const double    aTolerance       = 1.e-7 * (anExpectedLength > 1.0 ? anExpectedLength : 1.0);
    const gp_Circ2d aSolution        = theSolver.ThisSolution(anIndex);
    EXPECT_GT(aSolution.Radius(), 0.0);
    EXPECT_NEAR(circleLength(aSolution), anExpectedLength, aTolerance)
      << "Unexpected circumference for solution " << anIndex;
  }
}

void verifySolverDoesNotFail(GccAna_Circ2d3Tan& theSolver)
{
  ASSERT_TRUE(theSolver.IsDone());
  for (int anIndex = 1; anIndex <= theSolver.NbSolutions(); ++anIndex)
  {
    EXPECT_GT(theSolver.ThisSolution(anIndex).Radius(), 0.0)
      << "Invalid zero-radius solution " << anIndex;
  }
}
} // namespace

// Migrated from tests/geometry/circ2d3Tan/CircleCircleCircle_11.
TEST(GccAna_Circ2d3TanTest, CircleCircleCircle_11)
{
  const GccEnt_QualifiedCirc aCircle1 = makeQualifiedCircle(0.0, 0.0, 50.0);
  const GccEnt_QualifiedCirc aCircle2 = makeQualifiedCircle(20.0, 0.0, 10.0);
  const GccEnt_QualifiedCirc aCircle3 = makeQualifiedCircle(0.0, 20.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle1, aCircle2, aCircle3, Precision::Confusion());

  const double                     anExpectedValues[] = {244.52937099154383,
                                                         168.36566348025758,
                                                         182.73062928272694,
                                                         131.42863607625242,
                                                         182.7306292827268,
                                                         131.42863607625236,
                                                         178.56704904481091,
                                                         94.936311385359318};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 8);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CircleCirclePoint_11.
TEST(GccAna_Circ2d3TanTest, CircleCirclePoint_11)
{
  const GccEnt_QualifiedCirc aCircle1 = makeQualifiedCircle(0.0, 0.0, 10.0);
  const GccEnt_QualifiedCirc aCircle2 = makeQualifiedCircle(30.0, 0.0, 20.0);
  GccAna_Circ2d3Tan aSolver(aCircle1, aCircle2, gp_Pnt2d(10.0, 10.0), Precision::Confusion());

  const double                     anExpectedValues[] = {13.802267767659149, 80.445511840034683};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 2);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CircleCirclePoint_12.
TEST(GccAna_Circ2d3TanTest, CircleCirclePoint_12)
{
  const GccEnt_QualifiedCirc aCircle1 = makeQualifiedCircle(0.0, 0.0, 10.0);
  const GccEnt_QualifiedCirc aCircle2 = makeQualifiedCircle(30.0, 0.0, 20.0);
  GccAna_Circ2d3Tan aSolver(aCircle1, aCircle2, gp_Pnt2d(7.0, 30.0), Precision::Confusion());

  const double anExpectedValues[] = {951.90257403770727, 66.177052461460107, 190.20396243259333};
  const NCollection_Array1<double> anExpected = makeExpectedLengths(anExpectedValues, 3);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CircleLinLin_11.
TEST(GccAna_Circ2d3TanTest, CircleLinLin_11)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 120.0, 20.0);
  const GccEnt_QualifiedLin  aLine1  = makeQualifiedLine(0.0, 0.0, 10.0, 20.0);
  const GccEnt_QualifiedLin  aLine2  = makeQualifiedLine(0.0, 0.0, 10.0, -40.0);
  GccAna_Circ2d3Tan          aSolver(aCircle, aLine1, aLine2, Precision::Confusion());

  const double                     anExpectedValues[] = {163.75801021417183,
                                                         461.86006847878718,
                                                         235.02950419226329,
                                                         321.80336707682847};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 4);
  EXPECT_EQ(aSolver.NbSolutions(), 4);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_11.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_11)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(20.0, 0.0),
                            gp_Pnt2d(15.0, 5.0),
                            Precision::Confusion());

  const double                     anExpectedValues[] = {31.415926535897931, 157.07963267948966};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 2);
  EXPECT_EQ(aSolver.NbSolutions(), 2);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_21.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_21)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(5.0, 0.0),
                            gp_Pnt2d(0.0, 5.0),
                            Precision::Confusion());

  const double                     anExpectedValues[] = {26.383452602115419, 45.424379479936995};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 2);
  EXPECT_EQ(aSolver.NbSolutions(), 2);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/LinLinLin_11.
TEST(GccAna_Circ2d3TanTest, LinLinLin_11)
{
  const GccEnt_QualifiedLin aLine1 = makeQualifiedLine(0.0, 0.0, 10.0, 20.0);
  const GccEnt_QualifiedLin aLine2 = makeQualifiedLine(0.0, 0.0, 10.0, -40.0);
  const GccEnt_QualifiedLin aLine3 = makeQualifiedLine(160.0, 0.0, -40.0, 10.0);
  GccAna_Circ2d3Tan         aSolver(aLine1, aLine2, aLine3, Precision::Confusion());

  const double                     anExpectedValues[] = {213.09795279419643,
                                                         284.90187851033369,
                                                         131.38343888467227,
                                                         63.235238531994284};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 4);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/LinLinPoint_11.
TEST(GccAna_Circ2d3TanTest, LinLinPoint_11)
{
  const GccEnt_QualifiedLin aLine1 = makeQualifiedLine(0.0, 0.0, 10.0, 20.0);
  const GccEnt_QualifiedLin aLine2 = makeQualifiedLine(0.0, 0.0, 10.0, -40.0);
  GccAna_Circ2d3Tan         aSolver(aLine1, aLine2, gp_Pnt2d(10.0, 80.0), Precision::Confusion());

  const double                     anExpectedValues[] = {130.52381207643296, 269.03484941268533};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 2);
  EXPECT_EQ(aSolver.NbSolutions(), 2);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/LinPointPoint_11.
TEST(GccAna_Circ2d3TanTest, LinPointPoint_11)
{
  const GccEnt_QualifiedLin aLine = makeQualifiedLine(0.0, 0.0, 10.0, 20.0);
  GccAna_Circ2d3Tan         aSolver(aLine,
                            gp_Pnt2d(10.0, 10.0),
                            gp_Pnt2d(100.0, 10.0),
                            Precision::Confusion());

  const double                     anExpectedValues[] = {419.71016104587477, 282.77131205819785};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 2);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CircleCirclePoint_14.
TEST(GccAna_Circ2d3TanTest, CircleCirclePoint_14)
{
  const GccEnt_QualifiedCirc aCircle1 = makeQualifiedCircle(0.0, 0.0, 10.0);
  const GccEnt_QualifiedCirc aCircle2 = makeQualifiedCircle(30.0, 0.0, 20.0);
  GccAna_Circ2d3Tan aSolver(aCircle1, aCircle2, gp_Pnt2d(30.0, -20.0), Precision::Confusion());

  // Solutions have radii 20 and 60.
  const double                     anExpectedValues[] = {125.6637061435916, 376.99111854338514};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 2);
  verifySolutionLengths(aSolver, anExpected);
  EXPECT_EQ(aSolver.NbSolutions(), 2);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_12.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_12)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(20.0, 0.0),
                            gp_Pnt2d(10.0, 0.0),
                            Precision::Confusion());
  verifySolverDoesNotFail(aSolver);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_13.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_13)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(20.0, 0.0),
                            gp_Pnt2d(0.0, 10.0),
                            Precision::Confusion());

  // Second point lies on circle, so there is only one solution.
  const double                     anExpectedValues[] = {157.07963267948978};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 1);
  verifySolutionLengths(aSolver, anExpected);
  EXPECT_EQ(aSolver.NbSolutions(), 1);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_14.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_14)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(20.0, 0.0),
                            gp_Pnt2d(5.0, 5.0),
                            Precision::Confusion());
  verifySolverDoesNotFail(aSolver);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_15.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_15)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(20.0, 0.0),
                            gp_Pnt2d(-20.0, 0.0),
                            Precision::Confusion());

  const double                     anExpectedValues[] = {157.07963267948966, 157.07963267948966};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 2);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_22.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_22)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(5.0, 0.0),
                            gp_Pnt2d(0.0, 0.0),
                            Precision::Confusion());

  const double                     anExpectedValues[] = {31.415926535897931, 31.415926535897931};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 2);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_24.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_24)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(5.0, 0.0),
                            gp_Pnt2d(0.0, 10.0),
                            Precision::Confusion());

  const double                     anExpectedValues[] = {39.269908169872416};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 1);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/CirclePointPoint_31.
TEST(GccAna_Circ2d3TanTest, CirclePointPoint_31)
{
  const GccEnt_QualifiedCirc aCircle = makeQualifiedCircle(0.0, 0.0, 10.0);
  GccAna_Circ2d3Tan          aSolver(aCircle,
                            gp_Pnt2d(10.0, 0.0),
                            gp_Pnt2d(0.0, 10.0),
                            Precision::Confusion());

  const double                     anExpectedValues[] = {62.831853071795862};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 1);
  verifySolutionLengths(aSolver, anExpected);
}

// Migrated from tests/geometry/circ2d3Tan/PointPointPoint_11.
TEST(GccAna_Circ2d3TanTest, PointPointPoint_11)
{
  GccAna_Circ2d3Tan aSolver(gp_Pnt2d(0.0, 50.0),
                            gp_Pnt2d(30.0, 20.0),
                            gp_Pnt2d(150.0, 150.0),
                            Precision::Confusion());

  const double                     anExpectedValues[] = {566.81157580298293};
  const NCollection_Array1<double> anExpected         = makeExpectedLengths(anExpectedValues, 1);
  verifySolutionLengths(aSolver, anExpected);
}

// Touching circles give double roots; each solution is reported once.
TEST(GccAna_Circ2d3TanTest, TouchingCircles_EachSolutionOnceAndTangent)
{
  struct Configuration
  {
    double Circles[3][3]; // X and Y of centre, and radius of each argument
    int    NbSolutions;   // expected number of solutions
  };

  const Configuration aConfigurations[] = {
    {{{0.0, 0.0, 10.0}, {0.0, 4.0, 6.0}, {5.0, 4.0, 1.0}}, 3},
    {{{0.0, 0.0, 13.0}, {8.0, 0.0, 5.0}, {0.0, 8.0, 5.0}}, 5}};

  for (const Configuration& aConfiguration : aConfigurations)
  {
    const auto&       aData     = aConfiguration.Circles;
    const gp_Circ2d   anArgs[3] = {makeCircle(aData[0][0], aData[0][1], aData[0][2]),
                                   makeCircle(aData[1][0], aData[1][1], aData[1][2]),
                                   makeCircle(aData[2][0], aData[2][1], aData[2][2])};
    GccAna_Circ2d3Tan aSolver(GccEnt::Unqualified(anArgs[0]),
                              GccEnt::Unqualified(anArgs[1]),
                              GccEnt::Unqualified(anArgs[2]),
                              Precision::Confusion());

    ASSERT_TRUE(aSolver.IsDone());
    ASSERT_EQ(aSolver.NbSolutions(), aConfiguration.NbSolutions);
    for (int anIndex = 1; anIndex <= aSolver.NbSolutions(); ++anIndex)
    {
      const gp_Circ2d aSolution = aSolver.ThisSolution(anIndex);
      for (int anOther = 1; anOther < anIndex; ++anOther)
      {
        const gp_Circ2d anEarlier = aSolver.ThisSolution(anOther);
        EXPECT_GT(aSolution.Location().Distance(anEarlier.Location())
                    + std::abs(aSolution.Radius() - anEarlier.Radius()),
                  1.0e-6)
          << "Solutions " << anOther << " and " << anIndex << " coincide";
      }
      for (const gp_Circ2d& anArg : anArgs)
      {
        const double aDistance = aSolution.Location().Distance(anArg.Location());
        const double anOuter   = std::abs(aDistance - (aSolution.Radius() + anArg.Radius()));
        const double anInner = std::abs(aDistance - std::abs(aSolution.Radius() - anArg.Radius()));
        EXPECT_LE(std::min(anOuter, anInner), 1.0e-6) << "Solution " << anIndex;
      }
    }
  }
}

// Two touching circles give many candidates; all returned circles have to be tangent.
TEST(GccAna_Circ2d3TanTest, CircleCircleCircle_TouchingCircles_ManyCandidates)
{
  const std::array<gp_Circ2d, 3> aCircles = {
    makeCircle(0.72987495117929146, 2.5128212700460946, 2.0291748852353311),
    makeCircle(-3.881593668690523, -3.0819586759309314, 5.2211496216689861),
    makeCircle(4.5444051113342248, 0.67258600440124638, 2.1359345516393309)};
  const GccAna_Circ2d3Tan aSolver(GccEnt_QualifiedCirc(aCircles[0], GccEnt_unqualified),
                                  GccEnt_QualifiedCirc(aCircles[1], GccEnt_unqualified),
                                  GccEnt_QualifiedCirc(aCircles[2], GccEnt_unqualified),
                                  Precision::Confusion());

  ASSERT_TRUE(aSolver.IsDone());
  bool hasSmallCircle     = false;
  bool hasEnclosingCircle = false;
  for (int anIndex = 1; anIndex <= aSolver.NbSolutions(); ++anIndex)
  {
    const gp_Circ2d aSolution = aSolver.ThisSolution(anIndex);
    const double    aRadius   = aSolution.Radius();
    for (const gp_Circ2d& aCircle : aCircles)
    {
      const double aDistance = aSolution.Location().Distance(aCircle.Location());
      const double anError   = std::min(std::abs(aDistance - aRadius - aCircle.Radius()),
                                      std::abs(aDistance - std::abs(aRadius - aCircle.Radius())));
      EXPECT_LE(anError, 1.e-6 * (1.0 + aRadius)) << "solution " << anIndex;
    }
    hasSmallCircle     = hasSmallCircle || std::abs(aRadius - 0.943305950946) < 1.e-8;
    hasEnclosingCircle = hasEnclosingCircle || std::abs(aRadius - 9.24679546013) < 1.e-8;
  }
  EXPECT_TRUE(hasSmallCircle);
  EXPECT_TRUE(hasEnclosingCircle);
}

// With one qualified line, each circle which fits it is returned once.
TEST(GccAna_Circ2d3TanTest, LineLineLine_OnlyFirstQualified_EveryCircleOnce)
{
  const gp_Lin2d          aLine1(gp_Pnt2d(-0.11833247773234513, -0.44478957139993636),
                        gp_Dir2d(-0.29129452717176457, -0.9566334190481629));
  const gp_Lin2d          aLine2(gp_Pnt2d(-18.126650234948873, 8.12693052692374),
                        gp_Dir2d(-0.5375455163660352, -0.84323473471790333));
  const gp_Lin2d          aLine3(gp_Pnt2d(15.694633614902989, -8.0050735644301056),
                        gp_Dir2d(0.29058819192237145, 0.9568482129968614));
  const GccAna_Circ2d3Tan anAll(GccEnt_QualifiedLin(aLine1, GccEnt_unqualified),
                                GccEnt_QualifiedLin(aLine2, GccEnt_unqualified),
                                GccEnt_QualifiedLin(aLine3, GccEnt_unqualified),
                                Precision::Confusion());
  const GccAna_Circ2d3Tan anEnclosed(GccEnt_QualifiedLin(aLine1, GccEnt_enclosed),
                                     GccEnt_QualifiedLin(aLine2, GccEnt_unqualified),
                                     GccEnt_QualifiedLin(aLine3, GccEnt_unqualified),
                                     Precision::Confusion());
  ASSERT_TRUE(anAll.IsDone());
  ASSERT_TRUE(anEnclosed.IsDone());

  int aNbEnclosed = 0;
  for (int anIndex = 1; anIndex <= anAll.NbSolutions(); ++anIndex)
  {
    const gp_XY aDelta = anAll.ThisSolution(anIndex).Location().XY() - aLine1.Location().XY();
    aNbEnclosed += aLine1.Direction().XY().Crossed(aDelta) > 0.0 ? 1 : 0;
  }
  EXPECT_EQ(anAll.NbSolutions(), 4);
  EXPECT_EQ(anEnclosed.NbSolutions(), aNbEnclosed);
}

// Elements of a size near tolerance have more candidates than circles.
TEST(GccAna_Circ2d3TanTest, CircleCirclePoint_SizeNearTolerance_AllCandidatesFit)
{
  const GccEnt_QualifiedCirc aCircle1 =
    makeQualifiedCircle(-3.1837016965884667e-07, -1.4304673306161123e-07, 2.7724767317118875e-07);
  const GccEnt_QualifiedCirc aCircle2 =
    makeQualifiedCircle(-9.121517918814073e-07, -2.239588623615156e-07, 4.1560976596613393e-07);
  const gp_Pnt2d          aPoint(2.6424028677271954e-07, -4.6321330744924643e-07);
  const GccAna_Circ2d3Tan aSolver(aCircle1, aCircle2, aPoint, 1.e-5);

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 4);
  // Circles are about 1e-7 large: check has to be tighter than solver tolerance.
  constexpr double THE_FIT = 1.e-6;
  for (int anIndex = 1; anIndex <= aSolver.NbSolutions(); ++anIndex)
  {
    SCOPED_TRACE(anIndex);
    const gp_Circ2d aSolution = aSolver.ThisSolution(anIndex);
    EXPECT_NEAR(aSolution.Location().Distance(aPoint), aSolution.Radius(), THE_FIT);
    for (const GccEnt_QualifiedCirc& anArgument : {aCircle1, aCircle2})
    {
      EXPECT_NEAR(GccTest::TangencyGap(aSolution, anArgument.Qualified()), 0.0, THE_FIT);
    }
  }
}

// Point lies on second line.
TEST(GccAna_Circ2d3TanTest, LineLinePoint_PointOnLine_AllCandidatesFit)
{
  const gp_Lin2d          aLine1(gp_Pnt2d(1.e-4, -2.e-4), gp_Dir2d(6.123233995736766e-17, 1.0));
  const gp_Lin2d          aLine2(gp_Pnt2d(2.e-4, -2.e-4), gp_Dir2d(-1.0, 1.2246467991473532e-16));
  const gp_Pnt2d          aPoint(0.0, -2.e-4);
  const GccAna_Circ2d3Tan aSolver(GccEnt_QualifiedLin(aLine1, GccEnt_enclosed),
                                  GccEnt_QualifiedLin(aLine2, GccEnt_outside),
                                  aPoint,
                                  Precision::Confusion());

  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 1);
  const gp_Circ2d aSolution = aSolver.ThisSolution(1);
  EXPECT_NEAR(aSolution.Location().Distance(aPoint), aSolution.Radius(), Precision::Confusion());
  EXPECT_NEAR(aLine1.Distance(aSolution.Location()), aSolution.Radius(), Precision::Confusion());
  EXPECT_NEAR(aLine2.Distance(aSolution.Location()), aSolution.Radius(), Precision::Confusion());
}

// Circles outside second circle are listed before circles around it, smaller one first.
TEST(GccAna_Circ2d3TanTest, CircleCircleLine_FourSolutions_OrderedBySideAndRadius)
{
  const GccAna_Circ2d3Tan aSolver(makeQualifiedCircle(0.0, 0.0, 50.0),
                                  makeQualifiedCircle(20.0, 0.0, 10.0),
                                  makeQualifiedLine(-20.0, 0.0, 10.0, 20.0),
                                  Precision::Confusion());

  constexpr std::array<double, 4> THE_LENGTHS = {115.99869565347736,
                                                 156.18117752496227,
                                                 165.15717356376749,
                                                 198.5849242626559};
  ASSERT_TRUE(aSolver.IsDone());
  ASSERT_EQ(aSolver.NbSolutions(), 4);
  for (int anIndex = 1; anIndex <= aSolver.NbSolutions(); ++anIndex)
  {
    EXPECT_NEAR(2.0 * M_PI * aSolver.ThisSolution(anIndex).Radius(),
                THE_LENGTHS[anIndex - 1],
                1.e-7);
  }
}
