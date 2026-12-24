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

#include <MathOpt_Powell.hxx>
#include <MathOpt_BFGS.hxx>

#include <MathOpt_FRPR.hxx>
#include <Precision.hxx>
#include <array>
#include "MathTest_Functions.hxx"

#include <cmath>
#include <limits>
#include <utility>

//=============================================================================
// Test functions for N-dimensional optimization
//=============================================================================

// Simple quadratic: f(x,y) = x^2 + y^2
// Minimum at (0, 0) with f = 0
class SimpleQuadratic
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = 0.0;
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      theF += theX.At(i) * theX.At(i);
    }
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGrad)
  {
    for (size_t i = 0; i < theX.Size(); ++i)
    {
      theGrad.ChangeAt(i) = 2.0 * theX.At(i);
    }
    return true;
  }
};

//! Saddle with descent only along mixed coordinate directions at the origin.
struct BilinearSaddle
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = theX.At(0) * theX.At(1);
    return true;
  }
};

class RotatedQuadraticFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX = theX.At(0);
    const double aY = theX.At(1);
    theF            = 3.0 * aX * aX + 2.0 * aX * aY + 2.0 * aY * aY - 7.0 * aX + aY + 5.0;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = 6.0 * theX.At(0) + 2.0 * theX.At(1) - 7.0;
    theGradient.ChangeAt(1) = 2.0 * theX.At(0) + 4.0 * theX.At(1) + 1.0;
    return true;
  }
};

class LineSearchFailureFunction
{
public:
  explicit LineSearchFailureFunction(bool theReturnNonFinite = false)
      : myReturnNonFinite(theReturnNonFinite)
  {
  }

  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    if (++myNbValueCalls > 1)
    {
      if (!myReturnNonFinite)
      {
        return false;
      }
      theF = std::numeric_limits<double>::quiet_NaN();
      return true;
    }
    theF = theX.At(0) * theX.At(0);
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = 2.0 * theX.At(0);
    return true;
  }

private:
  bool myReturnNonFinite = false;
  int  myNbValueCalls    = 0;
};

struct GradientCallbackFailureFunction
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    theF = theX.At(0) * theX.At(0);
    return true;
  }

  bool Gradient(const MathUtils_Vector&, MathUtils_Vector&) { return false; }
};

struct ValueCallbackFailureFunction
{
  bool Value(const MathUtils_Vector&, double&) { return false; }
};

class MathOptTest_RotatedQuadratic2DFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX = theX.At(0);
    const double aY = theX.At(1);
    theF            = 5.0 * aX * aX + 4.0 * aX * aY + 2.0 * aY * aY - 12.0 * aX + 2.0 * aY + 7.0;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = 10.0 * theX.At(0) + 4.0 * theX.At(1) - 12.0;
    theGradient.ChangeAt(1) = 4.0 * theX.At(0) + 4.0 * theX.At(1) + 2.0;
    return true;
  }
};

class MathOptTest_RotatedQuadratic3DFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aR1 = theX.At(0) + theX.At(1) - 1.0;
    const double aR2 = theX.At(1) + theX.At(2) + 2.0;
    const double aR3 = theX.At(0) - 2.0 * theX.At(2) - 4.0;
    theF             = aR1 * aR1 + 2.0 * aR2 * aR2 + 3.0 * aR3 * aR3 + 0.75;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    const double aR1        = theX.At(0) + theX.At(1) - 1.0;
    const double aR2        = theX.At(1) + theX.At(2) + 2.0;
    const double aR3        = theX.At(0) - 2.0 * theX.At(2) - 4.0;
    theGradient.ChangeAt(0) = 2.0 * aR1 + 6.0 * aR3;
    theGradient.ChangeAt(1) = 2.0 * aR1 + 4.0 * aR2;
    theGradient.ChangeAt(2) = 4.0 * aR2 - 12.0 * aR3;
    return true;
  }
};

class MathOptTest_LargeOffsetQuadraticFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX = theX.At(0);
    theF            = 1.0e20 + aX * aX;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = 2.0 * theX.At(0);
    return true;
  }
};

class MathOptTest_WeightedShiftedSphereFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aD0 = theX.At(0) - 1.25;
    const double aD1 = theX.At(1) + 2.5;
    const double aD2 = theX.At(2) - 0.75;
    const double aD3 = theX.At(3) + 1.0;
    theF             = 0.5 * aD0 * aD0 + 3.0 * aD1 * aD1 + 7.0 * aD2 * aD2 + 2.0 * aD3 * aD3 + 4.5;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    theGradient.ChangeAt(0) = theX.At(0) - 1.25;
    theGradient.ChangeAt(1) = 6.0 * (theX.At(1) + 2.5);
    theGradient.ChangeAt(2) = 14.0 * (theX.At(2) - 0.75);
    theGradient.ChangeAt(3) = 4.0 * (theX.At(3) + 1.0);
    return true;
  }
};

class MathOptTest_SeparableQuarticFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX  = theX.At(0);
    const double aY  = theX.At(1);
    const double aX2 = aX * aX;
    const double aY2 = aY * aY;
    theF             = aX2 * aX2 + 2.0 * aX2 - 3.0 * aX + 0.5 * aY2 * aY2 + aY2 + 2.0 * aY + 6.0;
    return true;
  }
};

class MathOptTest_ExponentialQuadraticFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double anExp = std::exp(theX.At(0) + theX.At(1));
    const double aDx   = theX.At(0) - 1.0;
    const double aDy   = theX.At(1) + 1.0;
    theF               = anExp + aDx * aDx + 2.0 * aDy * aDy;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    const double anExp      = std::exp(theX.At(0) + theX.At(1));
    theGradient.ChangeAt(0) = anExp + 2.0 * (theX.At(0) - 1.0);
    theGradient.ChangeAt(1) = anExp + 4.0 * (theX.At(1) + 1.0);
    return true;
  }
};

class MathOptTest_ActiveBoundaryFunction
{
public:
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aR1 = theX.At(0) + theX.At(1) - 3.0;
    const double aR2 = theX.At(0) - 2.0 * theX.At(1) + 1.0;
    theF             = aR1 * aR1 + 2.0 * aR2 * aR2 + 0.25;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theGradient)
  {
    const double aR1        = theX.At(0) + theX.At(1) - 3.0;
    const double aR2        = theX.At(0) - 2.0 * theX.At(1) + 1.0;
    theGradient.ChangeAt(0) = 2.0 * aR1 + 4.0 * aR2;
    theGradient.ChangeAt(1) = 2.0 * aR1 - 8.0 * aR2;
    return true;
  }
};

//=============================================================================
// Practical convex optimization tests
//=============================================================================

TEST(MathOpt_BFGSTest, RotatedQuadratic2DGeneralMinimum)
{
  MathOptTest_RotatedQuadratic2DFunction aFunc;
  MathUtils_Vector                       aStart(size_t{2}, 4.0);
  MathOpt::BFGSConfig                    aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-12;
  aConfig.FTolerance    = 1.0e-12;

  const MathUtils::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 2.333333333333333, 1.0e-9);
  EXPECT_NEAR(aResult.Solution->At(1), -2.833333333333333, 1.0e-9);
  EXPECT_NEAR(*aResult.Value, -9.833333333333332, 1.0e-10);
}

TEST(MathOpt_BFGSTest, RotatedQuadratic3DLeastSquares)
{
  MathOptTest_RotatedQuadratic3DFunction aFunc;
  MathUtils_Vector                       aStart(3);
  aStart.ChangeAt(0) = -3.0;
  aStart.ChangeAt(1) = 4.0;
  aStart.ChangeAt(2) = 2.0;
  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-12;
  aConfig.FTolerance    = 1.0e-12;

  const MathUtils::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-9);
  EXPECT_NEAR(aResult.Solution->At(1), -1.0, 1.0e-9);
  EXPECT_NEAR(aResult.Solution->At(2), -1.0, 1.0e-9);
  EXPECT_NEAR(*aResult.Value, 0.75, 1.0e-10);
}

TEST(MathOpt_BFGSTest, LargeObjectiveOffsetDoesNotImplyConvergence)
{
  MathOptTest_LargeOffsetQuadraticFunction aFunc;
  MathUtils_Vector                         aStart(size_t{1}, 1.0);
  MathOpt::BFGSConfig                      aConfig;
  aConfig.XTolerance        = 3.0;
  aConfig.FTolerance        = 1.0e-12;
  aConfig.RelativeTolerance = 0.0;

  const MathUtils::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::NotConverged);
  ASSERT_TRUE(aResult.Gradient.has_value());
  EXPECT_GT(std::abs(aResult.Gradient->At(0)), aConfig.FTolerance);
}

TEST(MathOpt_LBFGSTest, WeightedShiftedSphere4D)
{
  MathOptTest_WeightedShiftedSphereFunction aFunc;
  MathUtils_Vector                          aStart(4);
  aStart.ChangeAt(0) = -4.0;
  aStart.ChangeAt(1) = 3.0;
  aStart.ChangeAt(2) = -2.0;
  aStart.ChangeAt(3) = 5.0;
  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 150;
  aConfig.XTolerance    = 1.0e-11;
  aConfig.FTolerance    = 1.0e-11;

  const MathUtils::VectorResult aResult = MathOpt::LBFGS(aFunc, aStart, 6, aConfig);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 1.25, 1.0e-7);
  EXPECT_NEAR(aResult.Solution->At(1), -2.5, 1.0e-7);
  EXPECT_NEAR(aResult.Solution->At(2), 0.75, 1.0e-7);
  EXPECT_NEAR(aResult.Solution->At(3), -1.0, 1.0e-7);
  EXPECT_NEAR(*aResult.Value, 4.5, 1.0e-10);
}

TEST(MathOpt_PowellTest, SeparableQuarticNonzeroMinimum)
{
  MathOptTest_SeparableQuarticFunction aFunc;
  MathUtils_Vector                     aStart(2);
  aStart.ChangeAt(0) = -1.5;
  aStart.ChangeAt(1) = 1.5;
  MathOpt::PowellConfig aConfig;
  aConfig.MaxIterations = 200;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 1.0e-12;

  const MathUtils::VectorResult aResult = MathOpt::Powell(aFunc, aStart, aConfig);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.5673642266809229, 2.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), -0.6823278038280193, 2.0e-6);
  EXPECT_NEAR(*aResult.Value, 4.254626565881520, 1.0e-9);
}

TEST(MathOpt_BFGSTest, ExponentialQuadraticConvexMinimum)
{
  MathOptTest_ExponentialQuadraticFunction aFunc;
  MathUtils_Vector                         aStart(2);
  aStart.ChangeAt(0) = -2.0;
  aStart.ChangeAt(1) = 2.0;
  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 150;
  aConfig.XTolerance    = 1.0e-11;
  aConfig.FTolerance    = 1.0e-11;

  const MathUtils::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.6872331928700078, 1.0e-7);
  EXPECT_NEAR(aResult.Solution->At(1), -1.156383403564996, 1.0e-7);
  EXPECT_NEAR(*aResult.Value, 0.7722682277234190, 1.0e-10);
}

TEST(MathOpt_BFGSBoundedTest, CoupledQuadraticActiveUpperBoundary)
{
  MathOptTest_ActiveBoundaryFunction aFunc;
  MathUtils_Vector                   aStart(size_t{2}, 0.5);
  MathUtils_Vector                   aLower(2);
  MathUtils_Vector                   anUpper(2);
  aLower.ChangeAt(0)  = -1.0;
  aLower.ChangeAt(1)  = 0.0;
  anUpper.ChangeAt(0) = 1.0;
  anUpper.ChangeAt(1) = 2.0;
  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-11;
  aConfig.FTolerance    = 1.0e-11;

  const MathUtils::VectorResult aResult =
    MathOpt::BFGSBounded(aFunc, aStart, aLower, anUpper, aConfig);

  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 1.111111111111111, 1.0e-7);
  EXPECT_NEAR(*aResult.Value, 1.138888888888889, 1.0e-10);
}

//=============================================================================
// Powell's Method Tests
//=============================================================================

TEST(MathOpt_PowellTest, SimpleQuadratic)
{
  SimpleQuadratic  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 5.0;

  MathOpt::PowellConfig aConfig;
  aConfig.MaxIterations = 200;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aResult = MathOpt::Powell(aFunc, aStart, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-4);
}

TEST(MathOpt_PowellTest, BoothFunction)
{
  MathTest::Booth  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  MathOpt::PowellConfig aConfig;
  aConfig.MaxIterations = 200;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aResult = MathOpt::Powell(aFunc, aStart, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 1.0e-4);
}

TEST(MathOpt_PowellTest, SphereFunction3D)
{
  MathTest::Sphere aFunc;
  MathUtils_Vector aStart(3);
  aStart.ChangeAt(0) = 3.0;
  aStart.ChangeAt(1) = -2.0;
  aStart.ChangeAt(2) = 4.0;

  MathOpt::PowellConfig aConfig;
  aConfig.MaxIterations = 200;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aResult = MathOpt::Powell(aFunc, aStart, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6);
  for (int i = 1; i <= 3; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(static_cast<size_t>(i - 1)), 0.0, 1.0e-4);
  }
}

TEST(MathOpt_PowellTest, MixedDirectionSaddleIsNotConverged)
{
  BilinearSaddle   aFunc;
  MathUtils_Vector aStart(size_t{2}, 0.0);

  const MathUtils::VectorResult aResult = MathOpt::Powell(aFunc, aStart);

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_FALSE(aResult.IsDone());

  MathUtils_Matrix aDirections(size_t{2}, size_t{2}, 0.0);
  aDirections.ChangeAt(0, 0) = 1.0;
  aDirections.ChangeAt(1, 1) = 1.0;
  const MathUtils::VectorResult aCustomResult =
    MathOpt::PowellWithDirections(aFunc, aStart, aDirections);
  EXPECT_EQ(aCustomResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_FALSE(aCustomResult.IsDone());
}

//=============================================================================
// BFGS Tests
//=============================================================================

TEST(MathOpt_BFGSTest, SimpleQuadratic)
{
  SimpleQuadratic  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 5.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 1.0e-12;

  const MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-6);
  EXPECT_LT(aResult.NbIterations, 20); // BFGS should converge quickly on quadratics
}

TEST(MathOpt_BFGSTest, BoothFunction)
{
  MathTest::Booth  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 1.0e-12;

  const MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 1.0e-6);
}

TEST(MathOpt_BFGSTest, RotatedQuadraticMinimum)
{
  RotatedQuadraticFunction aFunc;
  MathUtils_Vector         aStart(size_t{2}, 4.0);
  MathOpt::BFGSConfig      aConfig;
  aConfig.XTolerance                    = 1.0e-12;
  aConfig.FTolerance                    = 1.0e-12;
  const MathUtils::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  ASSERT_TRUE(aResult.Value.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 1.5, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), -1.0, 1.0e-10);
  EXPECT_NEAR(*aResult.Value, -0.75, 1.0e-11);
}

TEST(MathOpt_BFGSTest, RosenbrockFunction)
{
  MathTest::Rosenbrock aFunc;
  MathUtils_Vector     aStart(2);
  aStart.ChangeAt(0) = -1.0;
  aStart.ChangeAt(1) = 1.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 500;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-3);
}

TEST(MathOpt_BFGSTest, BealeFunction)
{
  MathTest::Beale  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 200;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(0), 3.0, 1.0e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 0.5, 1.0e-3);
}

TEST(MathOpt_BFGSTest, SphereFunction5D)
{
  MathTest::Sphere aFunc;
  MathUtils_Vector aStart(5);
  for (size_t i = 0; i < aStart.Size(); ++i)
  {
    aStart.ChangeAt(i) = static_cast<double>(i + 1);
  }

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 1.0e-12;

  const MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
  for (int i = 1; i <= 5; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(static_cast<size_t>(i - 1)), 0.0, 1.0e-6);
  }
  EXPECT_LT(aResult.NbIterations, 20); // Should converge quickly on quadratics
}

//=============================================================================
// BFGS Numerical Gradient Tests
//=============================================================================

TEST(MathOpt_BFGSNumericalTest, SimpleQuadratic)
{
  // Same test but using numerical gradient
  class QuadraticNoGrad
  {
  public:
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      theF = 0.0;
      for (size_t i = 0; i < theX.Size(); ++i)
      {
        theF += theX.At(i) * theX.At(i);
      }
      return true;
    }
  };

  QuadraticNoGrad  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 5.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aResult = MathOpt::BFGSNumerical(aFunc, aStart, 1.0e-7, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-4);
}

//=============================================================================
// L-BFGS Tests
//=============================================================================

TEST(MathOpt_LBFGSTest, SimpleQuadratic)
{
  SimpleQuadratic  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 5.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 1.0e-12;

  const MathOpt::VectorResult aResult = MathOpt::LBFGS(aFunc, aStart, 10, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-6);
}

TEST(MathOpt_LBFGSTest, BoothFunction)
{
  MathTest::Booth  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 1.0e-12;

  const MathOpt::VectorResult aResult = MathOpt::LBFGS(aFunc, aStart, 10, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 1.0e-6);
}

TEST(MathOpt_LBFGSTest, SphereFunction10D)
{
  MathTest::Sphere aFunc;
  MathUtils_Vector aStart(10);
  for (size_t i = 0; i < aStart.Size(); ++i)
  {
    aStart.ChangeAt(i) = static_cast<double>(i + 1);
  }

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 1.0e-12;

  // Use small memory size for L-BFGS
  const MathOpt::VectorResult aResult = MathOpt::LBFGS(aFunc, aStart, 5, aConfig);

  EXPECT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
  for (int i = 1; i <= 10; ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(static_cast<size_t>(i - 1)), 0.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(MathOpt_LBFGSTest, ResultDoesNotDependOnTheScaleOfTheFunction)
{
  constexpr double THE_SCALE = 1.0e-9;

  struct ScaledQuadratic
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      const double anA = theX.At(0) - 1.0, aB = theX.At(1) + 2.0, aC = theX.At(2) - 3.0;
      theF = THE_SCALE * (anA * anA + 50.0 * aB * aB + 3.0 * aC * aC + anA * aB);
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
    {
      const double anA = theX.At(0) - 1.0, aB = theX.At(1) + 2.0, aC = theX.At(2) - 3.0;
      theG.ChangeAt(0) = THE_SCALE * (2.0 * anA + aB);
      theG.ChangeAt(1) = THE_SCALE * (100.0 * aB + anA);
      theG.ChangeAt(2) = THE_SCALE * 6.0 * aC;
      return true;
    }
  } aFunc;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 200;
  aConfig.Tolerance     = 1.0e-10;
  aConfig.XTolerance    = 1.0e-10;
  aConfig.FTolerance    = 1.0e-30;

  const MathUtils::VectorResult aResult =
    MathOpt::LBFGS(aFunc, MathUtils_Vector(size_t{3}, 0.0), 5, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), -2.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(2), 3.0, 1.0e-8);
}

TEST(MathOpt_BFGSStatusTest, LineSearchCallbackErrorIsPreserved)
{
  MathUtils_Vector aStart(size_t{1}, 1.0);

  LineSearchFailureFunction aBFGSFunc;
  EXPECT_EQ(MathOpt::BFGS(aBFGSFunc, aStart).Status, MathUtils::Status::CallbackError);

  LineSearchFailureFunction anLBFGSFunc;
  EXPECT_EQ(MathOpt::LBFGS(anLBFGSFunc, aStart).Status, MathUtils::Status::CallbackError);

  MathUtils_Vector          aLower(size_t{1}, -2.0);
  MathUtils_Vector          anUpper(size_t{1}, 2.0);
  LineSearchFailureFunction aBoundedFunc;
  EXPECT_EQ(MathOpt::BFGSBounded(aBoundedFunc, aStart, aLower, anUpper).Status,
            MathUtils::Status::CallbackError);

  LineSearchFailureFunction aPowellFunc;
  EXPECT_EQ(MathOpt::Powell(aPowellFunc, aStart).Status, MathUtils::Status::CallbackError);
}

TEST(MathOpt_BFGSStatusTest, LineSearchNonFiniteValueIsNumericalError)
{
  LineSearchFailureFunction aFunc(true);
  MathUtils_Vector          aStart(size_t{1}, 1.0);

  EXPECT_EQ(MathOpt::BFGS(aFunc, aStart).Status, MathUtils::Status::NumericalError);
}

TEST(MathOpt_NDimStatusTest, DirectCallbackFailureIsCallbackError)
{
  MathUtils_Vector aStart(size_t{1}, 1.0);

  GradientCallbackFailureFunction aBFGSFunc;
  EXPECT_EQ(MathOpt::BFGS(aBFGSFunc, aStart).Status, MathUtils::Status::CallbackError);

  ValueCallbackFailureFunction aPowellFunc;
  EXPECT_EQ(MathOpt::Powell(aPowellFunc, aStart).Status, MathUtils::Status::CallbackError);
}

//=============================================================================
// Comparison Tests: Powell vs BFGS
//=============================================================================

TEST(MathOpt_ComparisonTest, BFGSFasterThanPowellOnQuadratic)
{
  SimpleQuadratic  aFunc;
  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 10.0;
  aStart.ChangeAt(1) = 10.0;

  MathOpt::PowellConfig aConfig;
  aConfig.MaxIterations = 500;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aPowellResult =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(aConfig));
  const MathOpt::VectorResult aBFGSResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(aConfig));

  EXPECT_TRUE(aPowellResult.IsDone());
  EXPECT_TRUE(aBFGSResult.IsDone());

  // Both should find the same minimum
  EXPECT_NEAR(*aPowellResult.Value, *aBFGSResult.Value, 1.0e-4);

  // BFGS should use fewer iterations on quadratic functions
  EXPECT_LT(aBFGSResult.NbIterations, aPowellResult.NbIterations);
}

namespace
{
struct Shifted4D
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    const double aX1 = theX.At(1);
    const double aX2 = theX.At(2);
    const double aX3 = theX.At(3);
    theF = (aX0 - 1.0) * (aX0 - 1.0) + (aX1 - 2.0) * (aX1 - 2.0) + (aX2 - 3.0) * (aX2 - 3.0)
           + (aX3 - 4.0) * (aX3 - 4.0);
    return true;
  }
};

struct Square1D
{
  bool Value(const MathUtils_Vector& theX, double& theF)
  {
    const double aX0 = theX.At(0);
    theF             = aX0 * aX0;
    return true;
  }

  bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
  {
    const double aX0 = theX.At(0);
    theG.ChangeAt(0) = 2.0 * aX0;
    return true;
  }
};

//! Accuracy required from minimizers at their default settings.
constexpr double THE_MINIMUM_TOLERANCE = 1.0e-6;
} // namespace

//==================================================================================================

TEST(MathOpt_PowellTest, SimpleQuadraticFunction)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  const MathOpt::VectorResult aResult =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(1.0e-8, 100));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_PowellTest, Simple1DOptimization)
{
  MathTest::Shifted1D aFunc;
  MathUtils_Vector    aStart(size_t{1});
  aStart.ChangeAt(0) = 10.0;

  const MathOpt::VectorResult aResult =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(1.0e-10, 50));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 3.0, 1.0e-8);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
}

//==================================================================================================

TEST(MathOpt_PowellTest, RosenbrockFromClassicStart)
{
  MathTest::Rosenbrock aFunc;
  MathUtils_Vector     aStart(size_t{2});
  aStart.ChangeAt(0) = -1.0;
  aStart.ChangeAt(1) = 1.0;

  const MathOpt::VectorResult aResult =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(1.0e-6, 1000));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-3);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-3);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-5);
}

//==================================================================================================

TEST(MathOpt_PowellTest, HigherDimensionalOptimization)
{
  Shifted4D        aFunc;
  MathUtils_Vector aStart(size_t{4});
  aStart.ChangeAt(0) = 0.0;
  aStart.ChangeAt(1) = 0.0;
  aStart.ChangeAt(2) = 0.0;
  aStart.ChangeAt(3) = 0.0;

  const MathOpt::VectorResult aResult =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(1.0e-8, 200));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(2), 3.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(3), 4.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_PowellTest, NonOrthogonalStartingDirections)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 3.0;
  aStart.ChangeAt(1) = 5.0;
  MathUtils_Matrix aDirections(2, 2);
  aDirections.ChangeAt(0, 0) = 1.0;
  aDirections.ChangeAt(0, 1) = 1.0;
  aDirections.ChangeAt(1, 0) = 1.0;
  aDirections.ChangeAt(1, 1) = -1.0;

  const MathOpt::VectorResult aResult =
    MathOpt::PowellWithDirections(aFunc, aStart, aDirections, MathOpt::PowellConfig(1.0e-8, 100));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathOpt_PowellTest, IterationLimit_IsNotDone)
{
  MathTest::Rosenbrock aFunc;
  MathUtils_Vector     aStart(size_t{2});
  aStart.ChangeAt(0) = -2.0;
  aStart.ChangeAt(1) = 3.0;

  EXPECT_FALSE(MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(1.0e-12, 5)).IsDone());
}

//==================================================================================================

TEST(MathOpt_PowellTest, TighterTolerance_NeedsNotFewerIterations)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  const MathOpt::VectorResult aLoose =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(1.0e-2, 100));
  const MathOpt::VectorResult aTight =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(1.0e-10, 100));

  ASSERT_TRUE(aLoose.IsDone());
  ASSERT_TRUE(aTight.IsDone());
  EXPECT_GE(aTight.NbIterations, aLoose.NbIterations);
}

//==================================================================================================

TEST(MathOpt_PowellTest, AlreadyAtOptimum)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 1.0;
  aStart.ChangeAt(1) = 2.0;

  const MathOpt::VectorResult aResult =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(1.0e-8, 100));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-10);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-12);
  EXPECT_LE(aResult.NbIterations, 5u);
}

//==================================================================================================

TEST(MathOpt_BFGSTest, QuadraticFunction2DOptimization)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  const MathOpt::VectorResult aResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(1.0e-8, 100));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
  ASSERT_TRUE(aResult.Gradient.has_value());
  EXPECT_NEAR(aResult.Gradient->At(0), 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Gradient->At(1), 0.0, 1.0e-6);
  EXPECT_GT(aResult.NbIterations, 0u);
  EXPECT_LE(aResult.NbIterations, 100u);
}

//==================================================================================================

TEST(MathOpt_BFGSTest, RosenbrockFromClassicStart)
{
  MathTest::Rosenbrock aFunc;
  MathUtils_Vector     aStart(size_t{2});
  aStart.ChangeAt(0) = -1.0;
  aStart.ChangeAt(1) = 1.0;

  const MathOpt::VectorResult aResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(1.0e-6, 1000));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-4);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-4);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_BFGSTest, Paraboloid3DOptimization)
{
  MathTest::Paraboloid3D aFunc;
  MathUtils_Vector       aStart(size_t{3});
  aStart.ChangeAt(0) = 3.0;
  aStart.ChangeAt(1) = 4.0;
  aStart.ChangeAt(2) = 5.0;

  const MathOpt::VectorResult aResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(1.0e-8, 100));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(2), 0.0, 1.0e-6);
  EXPECT_NEAR(*aResult.Value, 0.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_BFGSBoundedTest, MinimumOutsideBox_StopsAtCorner)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aLower(size_t{2});
  aLower.ChangeAt(0) = 2.0;
  aLower.ChangeAt(1) = 3.0;
  MathUtils_Vector anUpper(size_t{2});
  anUpper.ChangeAt(0) = 4.0;
  anUpper.ChangeAt(1) = 5.0;
  MathUtils_Vector aStart(size_t{2});
  aStart.ChangeAt(0) = 3.0;
  aStart.ChangeAt(1) = 4.0;

  const MathOpt::VectorResult aResult =
    MathOpt::BFGSBounded(aFunc, aStart, aLower, anUpper, MathOpt::BFGSConfig(1.0e-8));

  ASSERT_TRUE(aResult.IsDone());
  for (size_t i = 0; i < 2; ++i)
  {
    EXPECT_GE(aResult.Solution->At(i), aLower.At(i));
    EXPECT_LE(aResult.Solution->At(i), anUpper.At(i));
  }
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 3.0, 1.0e-6);
}

//==================================================================================================

TEST(MathOpt_BFGSTest, VeryTightTolerance)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 2.0;
  aStart.ChangeAt(1) = 3.0;

  const MathOpt::VectorResult aResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(1.0e-12, 100));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-11);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-11);
}

//==================================================================================================

TEST(MathOpt_BFGSTest, LooseTolerance)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 10.0;
  aStart.ChangeAt(1) = 10.0;

  const MathOpt::VectorResult aResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(1.0e-3, 100));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-2);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-2);
}

//==================================================================================================

TEST(MathOpt_BFGSTest, MaxIterationsLimit)
{
  MathTest::Rosenbrock aFunc;
  MathUtils_Vector     aStart(size_t{2});
  aStart.ChangeAt(0) = -2.0;
  aStart.ChangeAt(1) = 2.0;

  const MathOpt::VectorResult aResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(1.0e-12, 5));

  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aResult.NbIterations, 5u);
}

//==================================================================================================

TEST(MathOpt_BFGSTest, FewIterationsFromFarStart)
{
  MathTest::Shifted2D aFunc;
  MathUtils_Vector    aStart(size_t{2});
  aStart.ChangeAt(0) = 50.0;
  aStart.ChangeAt(1) = 50.0;

  const MathOpt::VectorResult aResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(1.0e-12, 3));

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LE(aResult.NbIterations, 3u);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-10);
}

//==================================================================================================

TEST(MathOpt_BFGSTest, RepeatedSolvesFromSeveralStarts)
{
  MathTest::Shifted2D                        aFunc;
  const std::array<std::array<double, 2>, 5> aStarts = {
    {{5.0, 7.0}, {-3.0, -4.0}, {0.5, 1.5}, {10.0, -5.0}, {100.0, -50.0}}};

  for (const std::array<double, 2>& aPoint : aStarts)
  {
    MathUtils_Vector aStart(size_t{2});
    aStart.ChangeAt(0) = aPoint[0];
    aStart.ChangeAt(1) = aPoint[1];

    const MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart);

    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
    EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(MathOpt_BFGSTest, OCC30492_StartingPointAtMinimum)
{
  Square1D         aFunc;
  MathUtils_Vector aStart(size_t{1}, 0.0);

  const MathOpt::VectorResult aBFGS =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(Precision::Confusion()));
  MathOpt::FRPRConfig aFRPRConfig;
  aFRPRConfig.Tolerance             = Precision::Confusion();
  aFRPRConfig.XTolerance            = Precision::Confusion();
  aFRPRConfig.FTolerance            = Precision::Confusion();
  aFRPRConfig.RelativeTolerance     = Precision::Confusion();
  const MathOpt::VectorResult aFRPR = MathOpt::FRPR(aFunc, aStart, aFRPRConfig);

  for (const MathOpt::VectorResult* aResult : {&aBFGS, &aFRPR})
  {
    ASSERT_TRUE(aResult->IsDone());
    EXPECT_NEAR(aResult->Solution->At(0), 0.0, Precision::Confusion());
    EXPECT_NEAR(*aResult->Value, 0.0, Precision::Confusion());
  }
}

//=================================================================================================

TEST(MathOpt_LBFGSTest, GradientIsNotEvaluatedTwiceAtOnePoint)
{
  struct Function
  {
    double LastX  = std::numeric_limits<double>::quiet_NaN();
    double LastY  = std::numeric_limits<double>::quiet_NaN();
    int    NbSame = 0;

    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      theF = std::pow(theX.At(0) - 1.0, 2.0) + 10.0 * std::pow(theX.At(1) + 2.0, 2.0);
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
    {
      NbSame += theX.At(0) == LastX && theX.At(1) == LastY ? 1 : 0;
      LastX            = theX.At(0);
      LastY            = theX.At(1);
      theG.ChangeAt(0) = 2.0 * (theX.At(0) - 1.0);
      theG.ChangeAt(1) = 20.0 * (theX.At(1) + 2.0);
      return true;
    }
  } aFunction;

  MathUtils_Vector aStart(2);
  aStart.Init(0.0);
  const MathUtils::VectorResult aResult = MathOpt::LBFGS(aFunction, aStart);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), -2.0, 1.0e-6);
  EXPECT_EQ(aFunction.NbSame, 0);
}

//==================================================================================================

TEST(MathOpt_PowellTest, MinimumAtTheEdgeOfTheDomainIsFound)
{
  struct HalfPlaneFunc
  {
    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      theF = theX.At(0) + theX.At(1) * theX.At(1);
      return theX.At(0) >= 0.0;
    }
  } aFunc;

  MathUtils_Vector aStart(2);
  aStart.Init(1.0);

  const MathUtils::VectorResult aResult = MathOpt::Powell(aFunc, aStart);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-6);
}

//==================================================================================================

TEST(MathOpt_NDimTest, BFGS_Sphere3D)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aStart(3);
  aStart.ChangeAt(0) = 3.0;
  aStart.ChangeAt(1) = -2.0;
  aStart.ChangeAt(2) = 4.0;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations               = 100;
  aConfig.XTolerance                  = 1.0e-8;
  aConfig.FTolerance                  = 1.0e-10;
  const MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  for (size_t i = 0; i < aResult.Solution->Size(); ++i)
  {
    EXPECT_NEAR(aResult.Solution->At(i), 0.0, THE_MINIMUM_TOLERANCE);
  }
  EXPECT_NEAR(*aResult.Value, 0.0, THE_MINIMUM_TOLERANCE);
}

//==================================================================================================

TEST(MathOpt_NDimTest, IterationCount_BFGSVsPowell)
{
  MathTest::Shifted2D aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 10.0;
  aStart.ChangeAt(1) = 10.0;

  MathOpt::PowellConfig aConfig;
  aConfig.MaxIterations = 500;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aPowellResult =
    MathOpt::Powell(aFunc, aStart, MathOpt::PowellConfig(aConfig));
  const MathOpt::VectorResult aBFGSResult =
    MathOpt::BFGS(aFunc, aStart, MathOpt::BFGSConfig(aConfig));

  ASSERT_TRUE(aPowellResult.IsDone());
  ASSERT_TRUE(aBFGSResult.IsDone());

  // Both should find the same minimum
  EXPECT_NEAR(*aPowellResult.Value, *aBFGSResult.Value, THE_MINIMUM_TOLERANCE);

  // BFGS should use fewer iterations on quadratic functions (due to superlinear convergence)
  EXPECT_LT(aBFGSResult.NbIterations, aPowellResult.NbIterations);
}

//==================================================================================================

TEST(MathOpt_NDimTest, IterationCount_LBFGSVsBFGS)
{
  MathTest::Sphere aFunc;

  MathUtils_Vector aStart(5);
  for (size_t i = 0; i < aStart.Size(); ++i)
  {
    aStart.ChangeAt(i) = static_cast<double>(i + 1);
  }

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations = 100;
  aConfig.XTolerance    = 1.0e-8;
  aConfig.FTolerance    = 1.0e-10;

  const MathOpt::VectorResult aBFGSResult  = MathOpt::BFGS(aFunc, aStart, aConfig);
  const MathOpt::VectorResult aLBFGSResult = MathOpt::LBFGS(aFunc, aStart, 10, aConfig);

  ASSERT_TRUE(aBFGSResult.IsDone());
  ASSERT_TRUE(aLBFGSResult.IsDone());

  // Both should find the same minimum
  EXPECT_NEAR(*aBFGSResult.Value, *aLBFGSResult.Value, THE_MINIMUM_TOLERANCE);

  // Both should find the origin
  for (size_t i = 0; i < aBFGSResult.Solution->Size(); ++i)
  {
    EXPECT_NEAR(aBFGSResult.Solution->At(i), 0.0, THE_MINIMUM_TOLERANCE);
    EXPECT_NEAR(aLBFGSResult.Solution->At(i), 0.0, THE_MINIMUM_TOLERANCE);
  }
}

//==================================================================================================

TEST(MathOpt_NDimTest, Accuracy_BFGSTightTolerance)
{
  MathTest::Shifted2D aFunc;

  MathUtils_Vector aStart(2);
  aStart.ChangeAt(0) = 5.0;
  aStart.ChangeAt(1) = 7.0;

  // Tighter tolerance
  const double aTightTol = 1.0e-12;

  MathOpt::BFGSConfig aConfig;
  aConfig.MaxIterations               = 200;
  aConfig.XTolerance                  = aTightTol;
  aConfig.FTolerance                  = 1.0e-14;
  const MathOpt::VectorResult aResult = MathOpt::BFGS(aFunc, aStart, aConfig);

  ASSERT_TRUE(aResult.IsDone());

  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-8);
}

//==================================================================================================

TEST(MathOpt_LBFGSTest, MinimumReachedByLastIteration_IsConverged)
{
  MathTest::Sphere       aFunc;
  const MathUtils_Vector aStart(size_t{1}, 1.0);
  MathOpt::BFGSConfig    aConfig;
  aConfig.MaxIterations = 1;

  const MathOpt::VectorResult aResult = MathOpt::LBFGS(aFunc, aStart, 10, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-12);
}

//==================================================================================================

TEST(MathOpt_LBFGSTest, FailedSearchAlongGradient_IsNotRepeated)
{
  // Gradient has wrong sign, so no search along it decreases value.
  struct WrongGradientFunc
  {
    int NbValues = 0;

    bool Value(const MathUtils_Vector& theX, double& theF)
    {
      ++NbValues;
      theF = theX.At(0) * theX.At(0);
      return true;
    }

    bool Gradient(const MathUtils_Vector& theX, MathUtils_Vector& theG)
    {
      theG.ChangeAt(0) = -2.0 * theX.At(0);
      return true;
    }
  } aLimited, aDense;

  const MathUtils_Vector aStart(size_t{1}, 1.0);
  EXPECT_FALSE(MathOpt::LBFGS(aLimited, aStart).IsDone());
  EXPECT_FALSE(MathOpt::BFGS(aDense, aStart).IsDone());
  EXPECT_EQ(aLimited.NbValues, aDense.NbValues);
}
