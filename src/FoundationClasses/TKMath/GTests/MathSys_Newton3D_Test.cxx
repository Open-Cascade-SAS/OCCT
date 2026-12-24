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

#include <gtest/gtest.h>

#include <MathSys_Newton3D.hxx>

#include <array>
#include <optional>

class MathSys_Newton3DTest : public testing::Test
{
protected:
  static constexpr double THE_TOL = 1.0e-10;
};

TEST_F(MathSys_Newton3DTest, Solve3D_LinearSystem)
{
  auto aFunc =
    [](double theX1, double theX2, double theX3, double theF[3], double theJ[3][3]) -> bool {
    theF[0] = 2.0 * theX1 + theX2 + theX3 - 4.0;
    theF[1] = theX1 + 3.0 * theX2 + theX3 - 5.0;
    theF[2] = theX1 + theX2 + 4.0 * theX3 - 6.0;

    theJ[0][0] = 2.0;
    theJ[0][1] = 1.0;
    theJ[0][2] = 1.0;
    theJ[1][0] = 1.0;
    theJ[1][1] = 3.0;
    theJ[1][2] = 1.0;
    theJ[2][0] = 1.0;
    theJ[2][1] = 1.0;
    theJ[2][2] = 4.0;
    return true;
  };

  const std::optional<MathSys::NewtonBoundsN<3>> aBounds;

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance = THE_TOL;

  const MathSys::NewtonResultN<3> aResult =
    MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds, aOptions);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.X[0], 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.X[1], 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.X[2], 1.0, 1.0e-8);
}

TEST_F(MathSys_Newton3DTest, Solve3D_NonlinearSystem)
{
  auto aFunc =
    [](double theX1, double theX2, double theX3, double theF[3], double theJ[3][3]) -> bool {
    theF[0] = theX1 * theX1 + theX2 * theX2 + theX3 * theX3 - 3.0;
    theF[1] = theX1 + theX2 + theX3 - 3.0;
    theF[2] = theX1 - theX2;

    theJ[0][0] = 2.0 * theX1;
    theJ[0][1] = 2.0 * theX2;
    theJ[0][2] = 2.0 * theX3;
    theJ[1][0] = 1.0;
    theJ[1][1] = 1.0;
    theJ[1][2] = 1.0;
    theJ[2][0] = 1.0;
    theJ[2][1] = -1.0;
    theJ[2][2] = 0.0;
    return true;
  };

  const std::optional<MathSys::NewtonBoundsN<3>> aBounds;

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = 1.0e-10;
  aOptions.MaxIterations = 50;

  const MathSys::NewtonResultN<3> aResult =
    MathSys::Solve3D(aFunc, {0.8, 0.8, 1.4}, aBounds, aOptions);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.X[0], 1.0, 1.0e-5);
  EXPECT_NEAR(aResult.X[1], 1.0, 1.0e-5);
  EXPECT_NEAR(aResult.X[2], 1.0, 1.0e-5);
}

TEST_F(MathSys_Newton3DTest, Solve3D_SmallStepAtRoot_ReturnsOK)
{
  auto aFunc =
    [](double theX1, double theX2, double theX3, double theF[3], double theJ[3][3]) -> bool {
    theF[0] = theX1 - 1.0;
    theF[1] = theX2 - 2.0;
    theF[2] = theX3 - 3.0;

    theJ[0][0] = 1.0;
    theJ[0][1] = 0.0;
    theJ[0][2] = 0.0;
    theJ[1][0] = 0.0;
    theJ[1][1] = 1.0;
    theJ[1][2] = 0.0;
    theJ[2][0] = 0.0;
    theJ[2][1] = 0.0;
    theJ[2][2] = 1.0;
    return true;
  };

  const std::optional<MathSys::NewtonBoundsN<3>> aBounds;

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = 1.0e-12;
  aOptions.XTolerance    = 100.0;
  aOptions.MaxIterations = 5;
  aOptions.MaxStepRatio  = 100.0;

  const MathSys::NewtonResultN<3> aResult =
    MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds, aOptions);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::OK);
  EXPECT_NEAR(aResult.X[0], 1.0, 1.0e-14);
  EXPECT_NEAR(aResult.X[1], 2.0, 1.0e-14);
  EXPECT_NEAR(aResult.X[2], 3.0, 1.0e-14);
}

TEST_F(MathSys_Newton3DTest, Solve3D_TinyStepLargeResidual_ReturnsNotConverged)
{
  auto aFunc = [](double /*theX1*/,
                  double /*theX2*/,
                  double /*theX3*/,
                  double theF[3],
                  double theJ[3][3]) -> bool {
    theF[0]    = 1.0;
    theF[1]    = 1.0;
    theF[2]    = 1.0;
    theJ[0][0] = 1.0e20;
    theJ[0][1] = 0.0;
    theJ[0][2] = 0.0;
    theJ[1][0] = 0.0;
    theJ[1][1] = 1.0e20;
    theJ[1][2] = 0.0;
    theJ[2][0] = 0.0;
    theJ[2][1] = 0.0;
    theJ[2][2] = 1.0e20;
    return true;
  };

  const std::optional<MathSys::NewtonBoundsN<3>> aBounds;

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance       = 1.0e-8;
  aOptions.XTolerance       = 1.0e-16;
  aOptions.MaxIterations    = 10;
  aOptions.EnableLineSearch = false;

  const MathSys::NewtonResultN<3> aResult =
    MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds, aOptions);
  EXPECT_FALSE(aResult.IsDone());
  EXPECT_EQ(aResult.Status, MathUtils::Status::NotConverged);
  EXPECT_GT(aResult.ResidualNorm.value(), 1.0e-2);
}

TEST_F(MathSys_Newton3DTest, Solve3D_Bounded)
{
  auto aFunc =
    [](double theX1, double theX2, double theX3, double theF[3], double theJ[3][3]) -> bool {
    theF[0] = 2.0 * theX1 + theX2 + theX3 - 4.0;
    theF[1] = theX1 + 3.0 * theX2 + theX3 - 5.0;
    theF[2] = theX1 + theX2 + 4.0 * theX3 - 6.0;

    theJ[0][0] = 2.0;
    theJ[0][1] = 1.0;
    theJ[0][2] = 1.0;
    theJ[1][0] = 1.0;
    theJ[1][1] = 3.0;
    theJ[1][2] = 1.0;
    theJ[2][0] = 1.0;
    theJ[2][1] = 1.0;
    theJ[2][2] = 4.0;
    return true;
  };

  MathSys::NewtonBoundsN<3> aBounds;
  aBounds.Min = {-10.0, -10.0, -10.0};
  aBounds.Max = {10.0, 10.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance = THE_TOL;

  const MathSys::NewtonResultN<3> aResult =
    MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds, aOptions);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.X[0], 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.X[1], 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.X[2], 1.0, 1.0e-8);
}

TEST_F(MathSys_Newton3DTest, Solve3D_InvalidInput)
{
  auto aFunc = [](double /*theX1*/,
                  double /*theX2*/,
                  double /*theX3*/,
                  double theF[3],
                  double theJ[3][3]) -> bool {
    theF[0]    = 0.0;
    theF[1]    = 0.0;
    theF[2]    = 0.0;
    theJ[0][0] = 1.0;
    theJ[0][1] = 0.0;
    theJ[0][2] = 0.0;
    theJ[1][0] = 0.0;
    theJ[1][1] = 1.0;
    theJ[1][2] = 0.0;
    theJ[2][0] = 0.0;
    theJ[2][1] = 0.0;
    theJ[2][2] = 1.0;
    return true;
  };

  MathSys::NewtonBoundsN<3> aBounds;
  aBounds.Min = {1.0, 0.0, 0.0};
  aBounds.Max = {0.0, 1.0, 1.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance = THE_TOL;

  const MathSys::NewtonResultN<3> aResult =
    MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds, aOptions);

  EXPECT_EQ(aResult.Status, MathUtils::Status::InvalidInput);
  EXPECT_FALSE(aResult.IsDone());
}

namespace
{
class LineCurveEval
{
public:
  void D2(double theT, gp_Pnt& theP, gp_Vec& theD1, gp_Vec& theD2) const
  {
    theP.SetCoord(0.0, 0.0, theT);
    theD1.SetCoord(0.0, 0.0, 1.0);
    theD2.SetCoord(0.0, 0.0, 0.0);
  }
};

class PlaneSurfaceEval
{
public:
  void D2(double  theU,
          double  theV,
          gp_Pnt& theP,
          gp_Vec& theD1U,
          gp_Vec& theD1V,
          gp_Vec& theD2UU,
          gp_Vec& theD2VV,
          gp_Vec& theD2UV) const
  {
    theP.SetCoord(theU, theV, 0.0);
    theD1U.SetCoord(1.0, 0.0, 0.0);
    theD1V.SetCoord(0.0, 1.0, 0.0);
    theD2UU.SetCoord(0.0, 0.0, 0.0);
    theD2VV.SetCoord(0.0, 0.0, 0.0);
    theD2UV.SetCoord(0.0, 0.0, 0.0);
  }
};
} // namespace

TEST_F(MathSys_Newton3DTest, SolveCurveSurfaceExtrema3D_Smoke)
{
  LineCurveEval    aCurve;
  PlaneSurfaceEval aSurface;

  MathSys::NewtonBoundsN<3> aBounds;
  aBounds.Min = {-10.0, -10.0, -10.0};
  aBounds.Max = {10.0, 10.0, 10.0};

  MathSys::NewtonOptions aOptions;
  aOptions.FTolerance    = THE_TOL;
  aOptions.MaxIterations = 20;

  const MathSys::NewtonResultN<3> aResult =
    MathSys::SolveCurveSurfaceExtrema3D(aCurve,
                                        aSurface,
                                        std::array<double, 3>{1.0, 2.0, -3.0},
                                        aBounds,
                                        aOptions);

  EXPECT_TRUE(aResult.IsDone());
  EXPECT_GT(aResult.NbIterations, 0u);
  EXPECT_NEAR(aResult.X[0], 0.0, 1.0e-12);
  EXPECT_NEAR(aResult.X[1], 0.0, 1.0e-12);
  EXPECT_NEAR(aResult.X[2], 0.0, 1.0e-12);
  EXPECT_NEAR(aResult.ResidualNorm.value(), 0.0, 1.0e-12);
}

TEST_F(MathSys_Newton3DTest, Solve3D_ScaleRelativeJacobian)
{
  const auto aFunc = [](double theX, double theY, double theZ, double theF[3], double theJ[3][3]) {
    constexpr double THE_SCALE = 1.0e-150;
    theF[0]                    = THE_SCALE * (theX - 1.0);
    theF[1]                    = THE_SCALE * (theY - 2.0);
    theF[2]                    = THE_SCALE * (theZ - 3.0);
    for (size_t aRow = 0; aRow < 3; ++aRow)
    {
      for (size_t aCol = 0; aCol < 3; ++aCol)
      {
        theJ[aRow][aCol] = (aRow == aCol) ? THE_SCALE : 0.0;
      }
    }
    return true;
  };
  const std::optional<MathSys::NewtonBoundsN<3>> aBounds;
  MathSys::NewtonOptions                         aOptions;
  aOptions.FTolerance   = 1.0e-200;
  aOptions.MaxStepRatio = 10.0;
  const MathSys::NewtonResultN<3> aResult =
    MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds, aOptions);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.X[0], 1.0, 1.0e-12);
  EXPECT_NEAR(aResult.X[1], 2.0, 1.0e-12);
  EXPECT_NEAR(aResult.X[2], 3.0, 1.0e-12);
}

TEST_F(MathSys_Newton3DTest, Solve3D_HeterogeneousFullRankJacobian)
{
  const auto aFunc = [](double theX, double theY, double theZ, double theF[3], double theJ[3][3]) {
    constexpr double THE_SMALL_SCALE = 1.0e-7;
    theF[0]                          = theX - 1.0;
    theF[1]                          = THE_SMALL_SCALE * (theY - 2.0);
    theF[2]                          = THE_SMALL_SCALE * (theZ - 3.0);
    for (size_t aRow = 0; aRow < 3; ++aRow)
    {
      for (size_t aCol = 0; aCol < 3; ++aCol)
      {
        theJ[aRow][aCol] = 0.0;
      }
    }
    theJ[0][0] = 1.0;
    theJ[1][1] = THE_SMALL_SCALE;
    theJ[2][2] = THE_SMALL_SCALE;
    return true;
  };
  const std::optional<MathSys::NewtonBoundsN<3>> aBounds;
  MathSys::NewtonOptions                         aOptions;
  aOptions.FTolerance   = 1.0e-14;
  aOptions.MaxStepRatio = 10.0;
  const MathSys::NewtonResultN<3> aResult =
    MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds, aOptions);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.X[0], 1.0, 1.0e-12);
  EXPECT_NEAR(aResult.X[1], 2.0, 1.0e-12);
  EXPECT_NEAR(aResult.X[2], 3.0, 1.0e-12);
}

TEST_F(MathSys_Newton3DTest, HeterogeneousUnboundedSystemTakesFullNewtonStep)
{
  const auto aFunc = [](double theX, double theY, double theZ, double theF[3], double theJ[3][3]) {
    const double aX[3]      = {theX, theY, theZ};
    const double aTarget[3] = {100.0, -200.0, 300.0};
    const double aScale[3]  = {1.0e20, 1.0, 1.0};
    for (size_t aRow = 0; aRow < 3; ++aRow)
    {
      theF[aRow] = aScale[aRow] * (aX[aRow] - aTarget[aRow]);
      for (size_t aCol = 0; aCol < 3; ++aCol)
      {
        theJ[aRow][aCol] = aRow == aCol ? aScale[aRow] : 0.0;
      }
    }
    return true;
  };
  const std::optional<MathSys::NewtonBoundsN<3>> aBounds;

  const MathSys::NewtonResultN<3> aResult = MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_DOUBLE_EQ(aResult.X[0], 100.0);
  EXPECT_DOUBLE_EQ(aResult.X[1], -200.0);
  EXPECT_DOUBLE_EQ(aResult.X[2], 300.0);
}

TEST_F(MathSys_Newton3DTest, SingularJacobian_LeastNormStepFindsRoot)
{
  // Last equation repeats first one, so that roots form a line.
  const auto aFunc = [](double theX, double theY, double theZ, double theF[3], double theJ[3][3]) {
    const double aX[3] = {theX, theY, theZ};
    for (size_t aRow = 0; aRow < 3; ++aRow)
    {
      const size_t anIndex = aRow % 2;
      for (size_t aCol = 0; aCol < 3; ++aCol)
      {
        theJ[aRow][aCol] = aCol == anIndex || aCol == 2 ? 1.0 : 0.0;
      }
      theF[aRow] = aX[anIndex] + aX[2] - static_cast<double>(anIndex + 1);
    }
    return true;
  };
  const std::optional<MathSys::NewtonBoundsN<3>> aBounds;

  const MathSys::NewtonResultN<3> aResult = MathSys::Solve3D(aFunc, {0.0, 0.0, 0.0}, aBounds);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LE(aResult.NbIterations, 3u);
  for (size_t anIndex = 0; anIndex < 2; ++anIndex)
  {
    EXPECT_NEAR(aResult.X[anIndex] + aResult.X[2], static_cast<double>(anIndex + 1), 1.0e-10);
  }
}
