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

#include <MathSys_LinearAlgebra.hxx>
#include <MathSys_Newton.hxx>
#include <MathUtils_Matrix.hxx>
#include <MathUtils_Vector.hxx>
#include <gtest/gtest.h>
#include <cmath>
#include <array>
#include <cfenv>
#include <initializer_list>
#include <limits>
#include <type_traits>

namespace
{
//! Independent quadratic equations with roots 1, 2, ... .
struct MathSys_IndependentQuadratics
{
  int  Count; //!< Number of variables and equations.
  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_IndependentQuadratics::NbVariables() const
{
  return Count;
}

//==================================================================================================

int MathSys_IndependentQuadratics::NbEquations() const
{
  return Count;
}

//==================================================================================================

bool MathSys_IndependentQuadratics::Value(const MathUtils_Vector& theX,
                                          MathUtils_Vector&       theF) const
{
  for (size_t anIndex = 0; anIndex < static_cast<size_t>(Count); ++anIndex)
  {
    const double aRoot     = static_cast<double>(anIndex + 1);
    theF.ChangeAt(anIndex) = theX.At(anIndex) * theX.At(anIndex) - aRoot * aRoot;
  }
  return true;
}

//==================================================================================================

bool MathSys_IndependentQuadratics::Values(const MathUtils_Vector& theX,
                                           MathUtils_Vector&       theF,
                                           MathUtils_Matrix&       theD) const
{
  theD.Init(0.0);
  for (size_t anIndex = 0; anIndex < static_cast<size_t>(Count); ++anIndex)
  {
    theD.ChangeAt(anIndex, anIndex) = 2.0 * theX.At(anIndex);
  }
  return Value(theX, theF);
}

//! Three consistent linear equations x + y = 3, x - y = 1 and 2x = 4.
struct MathSys_Overdetermined
{
  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_Overdetermined::NbVariables() const
{
  return 2;
}

//==================================================================================================

int MathSys_Overdetermined::NbEquations() const
{
  return 3;
}

//==================================================================================================

bool MathSys_Overdetermined::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  theF.ChangeAt(0) = theX.At(0) + theX.At(1) - 3.0;
  theF.ChangeAt(1) = theX.At(0) - theX.At(1) - 1.0;
  theF.ChangeAt(2) = 2.0 * theX.At(0) - 4.0;
  return true;
}

//==================================================================================================

bool MathSys_Overdetermined::Values(const MathUtils_Vector& theX,
                                    MathUtils_Vector&       theF,
                                    MathUtils_Matrix&       theD) const
{
  theD.ChangeAt(0, 0) = 1.0;
  theD.ChangeAt(0, 1) = 1.0;
  theD.ChangeAt(1, 0) = 1.0;
  theD.ChangeAt(1, 1) = -1.0;
  theD.ChangeAt(2, 0) = 2.0;
  theD.ChangeAt(2, 1) = 0.0;
  return Value(theX, theF);
}

//! A bounded exponential residual whose Newton direction needs deep backtracking.
class MathSys_ExponentialBacktrackingSystem
{
public:
  //! One unknown coordinate.
  int NbVariables() const;
  //! One residual equation.
  int NbEquations() const;
  //! Evaluate exp(x) - 1.
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  //! Evaluate the residual and its derivative exp(x).
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_ExponentialBacktrackingSystem::NbVariables() const
{
  return 1;
}

//==================================================================================================

int MathSys_ExponentialBacktrackingSystem::NbEquations() const
{
  return 1;
}

//==================================================================================================

bool MathSys_ExponentialBacktrackingSystem::Value(const MathUtils_Vector& theX,
                                                  MathUtils_Vector&       theF) const
{
  theF.ChangeAt(0) = std::expm1(theX.At(0));
  return true;
}

//==================================================================================================

bool MathSys_ExponentialBacktrackingSystem::Values(const MathUtils_Vector& theX,
                                                   MathUtils_Vector&       theF,
                                                   MathUtils_Matrix&       theD) const
{
  theD.ChangeAt(0, 0) = std::exp(theX.At(0));
  return Value(theX, theF);
}

//! Configuration which requires a small residual norm and computes rank.
MathSys::NewtonConfig residualConfig(const double theTolF, const uint32_t theMaxIter = 100)
{
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Residual, theTolF);
  aConfig.MaxIterations  = theMaxIter;
  aConfig.IsRankRequired = true;
  return aConfig;
}

//==================================================================================================

//! F0 = u - v and F1 = F0 + 1e-11 * atan(v - 999): flat valley of |F| along u = v with one root at
//! (999, 999). In a part of valley without root, residual is within its rounding estimate.
struct MathSys_FlatValley
{
  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_FlatValley::NbVariables() const
{
  return 2;
}

//==================================================================================================

int MathSys_FlatValley::NbEquations() const
{
  return 2;
}

//==================================================================================================

bool MathSys_FlatValley::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  theF.ChangeAt(0) = theX.At(0) - theX.At(1);
  theF.ChangeAt(1) = theF.At(0) + 1.0e-11 * std::atan(theX.At(1) - 999.0);
  return true;
}

//==================================================================================================

bool MathSys_FlatValley::Values(const MathUtils_Vector& theX,
                                MathUtils_Vector&       theF,
                                MathUtils_Matrix&       theD) const
{
  theD.ChangeAt(0, 0) = 1.0;
  theD.ChangeAt(0, 1) = -1.0;
  theD.ChangeAt(1, 0) = 1.0;
  const double aShift = theX.At(1) - 999.0;
  theD.ChangeAt(1, 1) = -1.0 + 1.0e-11 / (1.0 + aShift * aShift);
  return Value(theX, theF);
}

//==================================================================================================

//! Curved valley v = u^2 / 100000 with roots at u = 0, 10 and 20. Residual grows 10000 times faster
//! across valley than along it.
struct MathSys_BadlyScaledValley
{
  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_BadlyScaledValley::NbVariables() const
{
  return 2;
}

//==================================================================================================

int MathSys_BadlyScaledValley::NbEquations() const
{
  return 2;
}

//==================================================================================================

bool MathSys_BadlyScaledValley::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  const double anU      = theX.At(0);
  const double anAcross = theX.At(1) - 1.0e-5 * anU * anU;
  theF.ChangeAt(0)      = anAcross;
  theF.ChangeAt(1)      = 1.0e-6 * anU * (anU - 10.0) * (anU - 20.0) + anAcross;
  return true;
}

//==================================================================================================

bool MathSys_BadlyScaledValley::Values(const MathUtils_Vector& theX,
                                       MathUtils_Vector&       theF,
                                       MathUtils_Matrix&       theD) const
{
  const double anU    = theX.At(0);
  theD.ChangeAt(0, 0) = -2.0e-5 * anU;
  theD.ChangeAt(0, 1) = 1.0;
  theD.ChangeAt(1, 0) = 1.0e-6 * (3.0 * anU * anU - 60.0 * anU + 200.0) - 2.0e-5 * anU;
  theD.ChangeAt(1, 1) = 1.0;
  return Value(theX, theF);
}

//! atan(x) = 0, which cannot be evaluated below Limit.
struct MathSys_PartialArcTangent
{
  double Limit; //!< smallest argument for which function exists

  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_PartialArcTangent::NbVariables() const
{
  return 1;
}

//==================================================================================================

int MathSys_PartialArcTangent::NbEquations() const
{
  return 1;
}

//==================================================================================================

bool MathSys_PartialArcTangent::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  theF.ChangeAt(0) = std::atan(theX.At(0));
  return theX.At(0) >= Limit;
}

//==================================================================================================

bool MathSys_PartialArcTangent::Values(const MathUtils_Vector& theX,
                                       MathUtils_Vector&       theF,
                                       MathUtils_Matrix&       theD) const
{
  theD.ChangeAt(0, 0) = 1.0 / (1.0 + theX.At(0) * theX.At(0));
  return Value(theX, theF);
}

//! Two equations x + y = First and 2x + 2y = Second with a matrix of rank one.
struct MathSys_DependentLines
{
  double First;  //!< right hand side of first equation
  double Second; //!< right hand side of second equation

  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_DependentLines::NbVariables() const
{
  return 2;
}

//==================================================================================================

int MathSys_DependentLines::NbEquations() const
{
  return 2;
}

//==================================================================================================

bool MathSys_DependentLines::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  theF.ChangeAt(0) = theX.At(0) + theX.At(1) - First;
  theF.ChangeAt(1) = 2.0 * (theX.At(0) + theX.At(1)) - Second;
  return true;
}

//==================================================================================================

bool MathSys_DependentLines::Values(const MathUtils_Vector& theX,
                                    MathUtils_Vector&       theF,
                                    MathUtils_Matrix&       theD) const
{
  theD.ChangeAt(0, 0) = 1.0;
  theD.ChangeAt(0, 1) = 1.0;
  theD.ChangeAt(1, 0) = 2.0;
  theD.ChangeAt(1, 1) = 2.0;
  return Value(theX, theF);
}

//! Configuration with step acceptance and line minimization.
MathSys::NewtonConfig lineConfig()
{
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
  aConfig.StepRule = MathSys::StepRule::LineMinimization;
  return aConfig;
}
} // namespace

//==================================================================================================

TEST(MathSys_NewtonTest, NewtonBounded_MultipleIterationsWithFixedVariable)
{
  for (const int aCount : {4, 40})
  {
    SCOPED_TRACE(aCount);
    MathSys_IndependentQuadratics aFunction{aCount};
    const size_t                  aSize = static_cast<size_t>(aCount);
    MathUtils_Vector              aStart(aSize);
    MathUtils_Vector              aLower(aSize, 0.0);
    MathUtils_Vector              anUpper(aSize, 100.0);
    for (size_t anIndex = 0; anIndex < aSize; ++anIndex)
    {
      aStart.ChangeAt(anIndex) = static_cast<double>(anIndex + 2);
    }
    aLower.ChangeAt(0) = anUpper.ChangeAt(0) = 1.0;
    const MathUtils_Vector      aTolerance(aSize, 1.e-10);
    const MathSys::SystemResult aResult = MathSys::NewtonBounded(aFunction,
                                                                 aStart,
                                                                 aLower,
                                                                 anUpper,
                                                                 aTolerance,
                                                                 residualConfig(1.e-10));
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_TRUE(aResult.IsRoot);
    ASSERT_TRUE(aResult.Solution.has_value());
    EXPECT_LE(aResult.ResidualNorm.value(), 1.e-10);
    for (size_t anIndex = 0; anIndex < aSize; ++anIndex)
    {
      EXPECT_NEAR(aResult.Solution->At(anIndex), static_cast<double>(anIndex + 1), 1.e-10);
    }
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, NewtonBounded_BacktrackingContinuesWhileRepresentable)
{
  MathSys_ExponentialBacktrackingSystem aFunction;
  const MathUtils_Vector                aLower(size_t{1}, -23.0);
  const MathUtils_Vector                anUpper(size_t{1}, 40.0);
  const MathUtils_Vector                aTolX(size_t{1}, 1.0e-8);
  for (const double aSeed : std::array<double, 3>{{-18.0, -20.0, -22.0}})
  {
    SCOPED_TRACE(aSeed);
    const MathUtils_Vector      aStart(size_t{1}, aSeed);
    const MathSys::SystemResult aResult =
      MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolX, residualConfig(1.0e-8));
    EXPECT_TRUE(aResult.IsDone()) << "status " << static_cast<int>(aResult.Status)
                                  << ", iterations " << aResult.NbIterations;
    EXPECT_TRUE(aResult.IsRoot);
    ASSERT_TRUE(aResult.Solution.has_value());
    EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-8);
    EXPECT_LE(aResult.ResidualNorm.value(), 1.0e-8);
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, NewtonBounded_DeepBacktrackingPreservesIterationBudget)
{
  MathSys_ExponentialBacktrackingSystem aFunction;
  const MathUtils_Vector                aStart(size_t{1}, -20.0);
  const MathUtils_Vector                aLower(size_t{1}, -23.0);
  const MathUtils_Vector                anUpper(size_t{1}, 40.0);
  const MathUtils_Vector                aTolerance(size_t{1}, 1.e-8);
  const MathSys::SystemResult           aResult = MathSys::NewtonBounded(aFunction,
                                                               aStart,
                                                               aLower,
                                                               anUpper,
                                                               aTolerance,
                                                               residualConfig(1.e-8, 1));
  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  EXPECT_EQ(aResult.NbIterations, 1u);
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_GT(aResult.Solution->At(0), aStart.At(0));
  EXPECT_FALSE(aResult.IsRoot);
  const MathSys::SystemResult aZeroBudget = MathSys::NewtonBounded(aFunction,
                                                                   aStart,
                                                                   aLower,
                                                                   anUpper,
                                                                   aTolerance,
                                                                   residualConfig(1.e-8, 0));
  EXPECT_EQ(aZeroBudget.Status, MathUtils::Status::InvalidInput);
}

namespace
{
//! Linear residual with a root between adjacent representable coordinates.
class MathSys_RoundedStepSystem
{
public:
  //! One unknown coordinate.
  int NbVariables() const;
  //! One residual equation.
  int NbEquations() const;
  //! Evaluate (x - 1e16) + 1 without rounding the target coordinate.
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  //! Evaluate the residual with unit derivative.
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_RoundedStepSystem::NbVariables() const
{
  return 1;
}

//==================================================================================================

int MathSys_RoundedStepSystem::NbEquations() const
{
  return 1;
}

//==================================================================================================

bool MathSys_RoundedStepSystem::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  theF.ChangeAt(0) = (theX.At(0) - 1.e16) + 1;
  return true;
}

//==================================================================================================

bool MathSys_RoundedStepSystem::Values(const MathUtils_Vector& theX,
                                       MathUtils_Vector&       theF,
                                       MathUtils_Matrix&       theD) const
{
  theD.ChangeAt(0, 0) = 1;
  return Value(theX, theF);
}
} // namespace

//==================================================================================================

TEST(MathSys_NewtonTest, Newton_BacktrackingStopsWithoutRepresentableMovement)
{
  MathSys_RoundedStepSystem   aFunction;
  const MathUtils_Vector      aStart(size_t{1}, 1.e16);
  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.e-8),
                                                        residualConfig(1.e-8));
  EXPECT_EQ(aResult.Status, MathUtils::Status::NotConverged);
  EXPECT_EQ(aResult.NbIterations, 1u);
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_EQ(aResult.Solution->At(0), aStart.At(0));
  EXPECT_FALSE(aResult.IsRoot);
}

namespace
{
//! Linear system with a scaled first equation; optionally one equation in three variables.
class MathSys_ScaledLinearSystem
{
public:
  MathSys_ScaledLinearSystem(const double theScale, const bool theIsSingleEquation)
      : myScale(theScale),
        myIsSingleEquation(theIsSingleEquation)
  {
  }

  int NbVariables() const { return myIsSingleEquation ? 3 : 2; }

  int NbEquations() const { return myIsSingleEquation ? 1 : 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;

private:
  double myScale;            //!< scale of the first equation
  bool   myIsSingleEquation; //!< one equation in three variables
};

//==================================================================================================

bool MathSys_ScaledLinearSystem::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  theF.ChangeAt(0) = myScale * (theX.At(0) - 2.0);
  if (myIsSingleEquation)
  {
    theF.ChangeAt(0) += myScale * (0.5 * theX.At(1) - 0.25 * theX.At(2));
  }
  else
  {
    theF.ChangeAt(1) = theX.At(1) - 1.0;
  }
  return true;
}

//==================================================================================================

bool MathSys_ScaledLinearSystem::Values(const MathUtils_Vector& theX,
                                        MathUtils_Vector&       theF,
                                        MathUtils_Matrix&       theD) const
{
  theD.Init(0.0);
  theD.ChangeAt(0, 0) = myScale;
  if (myIsSingleEquation)
  {
    theD.ChangeAt(0, 1) = 0.5 * myScale;
    theD.ChangeAt(0, 2) = -0.25 * myScale;
  }
  else
  {
    theD.ChangeAt(1, 1) = 1.0;
  }
  return Value(theX, theF);
}

//! Equation x^2 + theShift = 0, which fails beyond a limit and records its last call.
class MathSys_RecordingSquare
{
public:
  explicit MathSys_RecordingSquare(const double theShift,
                                   const double theLimit = std::numeric_limits<double>::max())
      : myShift(theShift),
        myLimit(theLimit)
  {
  }

  int NbVariables() const { return 1; }

  int NbEquations() const { return 1; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    LastX = theX.At(0);
    if (LastX > myLimit)
    {
      ++NbFailures;
      return false;
    }
    theF.ChangeAt(0) = LastX * LastX + myShift;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    theD.ChangeAt(0, 0) = 2.0 * theX.At(0);
    return Value(theX, theF);
  }

  double LastX      = 0.0; //!< argument of last call
  int    NbFailures = 0;   //!< number of rejected calls

private:
  double myShift; //!< constant term
  double myLimit; //!< largest accepted argument
};

//! Configuration with step acceptance.
MathSys::NewtonConfig stepConfig()
{
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
  return aConfig;
}

//==================================================================================================

//! Two almost equal equations: every point with x0 = x1 satisfies them within rounding, and
//! Jacobian is almost singular.
struct MathSys_NearContinuum
{
  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_NearContinuum::NbVariables() const
{
  return 2;
}

//==================================================================================================

int MathSys_NearContinuum::NbEquations() const
{
  return 2;
}

//==================================================================================================

bool MathSys_NearContinuum::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  theF.ChangeAt(0) = theX.At(0) - theX.At(1);
  theF.ChangeAt(1) = theX.At(0) - theX.At(1) + 1.0e-13 * (theX.At(0) + theX.At(1) - 2.0);
  return true;
}

//==================================================================================================

bool MathSys_NearContinuum::Values(const MathUtils_Vector& theX,
                                   MathUtils_Vector&       theF,
                                   MathUtils_Matrix&       theD) const
{
  theD.ChangeAt(0, 0) = 1.0;
  theD.ChangeAt(0, 1) = -1.0;
  theD.ChangeAt(1, 0) = 1.0 + 1.0e-13;
  theD.ChangeAt(1, 1) = -1.0 + 1.0e-13;
  return Value(theX, theF);
}

//! Linear system A * x = b.
class MathSys_LinearEquations
{
public:
  MathSys_LinearEquations(const size_t                        theSize,
                          const std::initializer_list<double> theMatrix,
                          const std::initializer_list<double> theRight);

  int NbVariables() const { return static_cast<int>(myRight.Size()); }

  int NbEquations() const { return static_cast<int>(myRight.Size()); }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;

private:
  MathUtils_Matrix myMatrix; //!< matrix A
  MathUtils_Vector myRight;  //!< right hand side b
};

//==================================================================================================

MathSys_LinearEquations::MathSys_LinearEquations(const size_t                        theSize,
                                                 const std::initializer_list<double> theMatrix,
                                                 const std::initializer_list<double> theRight)
    : myMatrix(theSize, theSize, 0.0),
      myRight(theSize, 0.0)
{
  size_t anIndex = 0;
  for (const double aValue : theMatrix)
  {
    myMatrix.ChangeAt(anIndex / theSize, anIndex % theSize) = aValue;
    ++anIndex;
  }
  anIndex = 0;
  for (const double aValue : theRight)
  {
    myRight.ChangeAt(anIndex++) = aValue;
  }
}

//==================================================================================================

bool MathSys_LinearEquations::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  for (size_t aRow = 0; aRow < myRight.Size(); ++aRow)
  {
    double aSum = -myRight.At(aRow);
    for (size_t aCol = 0; aCol < myRight.Size(); ++aCol)
    {
      aSum += myMatrix.At(aRow, aCol) * theX.At(aCol);
    }
    theF.ChangeAt(aRow) = aSum;
  }
  return true;
}

//==================================================================================================

bool MathSys_LinearEquations::Values(const MathUtils_Vector& theX,
                                     MathUtils_Vector&       theF,
                                     MathUtils_Matrix&       theD) const
{
  theD = myMatrix;
  return Value(theX, theF);
}

//! Intersection of circle x^2 + y^2 = theSquareRadius with second equation
//! x * y = 2 (if theIsProduct) or x = y.
class MathSys_CircleSystem
{
public:
  MathSys_CircleSystem(const double theSquareRadius, const bool theIsProduct)
      : mySquareRadius(theSquareRadius),
        myIsProduct(theIsProduct)
  {
  }

  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;

private:
  double mySquareRadius; //!< squared radius of circle
  bool   myIsProduct;    //!< second equation is x * y = 2
};

//==================================================================================================

bool MathSys_CircleSystem::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  theF.ChangeAt(0) = theX.At(0) * theX.At(0) + theX.At(1) * theX.At(1) - mySquareRadius;
  theF.ChangeAt(1) = myIsProduct ? theX.At(0) * theX.At(1) - 2.0 : theX.At(0) - theX.At(1);
  return true;
}

//==================================================================================================

bool MathSys_CircleSystem::Values(const MathUtils_Vector& theX,
                                  MathUtils_Vector&       theF,
                                  MathUtils_Matrix&       theD) const
{
  theD.ChangeAt(0, 0) = 2.0 * theX.At(0);
  theD.ChangeAt(0, 1) = 2.0 * theX.At(1);
  theD.ChangeAt(1, 0) = myIsProduct ? theX.At(1) : 1.0;
  theD.ChangeAt(1, 1) = myIsProduct ? theX.At(0) : -1.0;
  return Value(theX, theF);
}

//! Configuration which limits each residual component and length of last Newton step.
MathSys::NewtonConfig rootConfig(const double theFTolerance)
{
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::ResidualAndStep, theFTolerance);
  aConfig.IsComponentwise = true;
  return aConfig;
}

} // namespace

//==================================================================================================

TEST(MathSys_NewtonTest, Step_OverdeterminedConsistentSystemReachesRoot)
{
  MathSys_Overdetermined aFunction;
  const MathUtils_Vector aStart(size_t{2}, 0.0);
  const MathUtils_Vector aTolerance(size_t{2}, 1.0e-5);
  MathSys::NewtonConfig  aConfig      = stepConfig();
  aConfig.FTolerance                  = 1.0e-10;
  aConfig.IsRankRequired              = true;
  const MathSys::SystemResult aResult = MathSys::Newton(aFunction, aStart, aTolerance, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.IsRoot);
  EXPECT_EQ(aResult.Rank, 2u);
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-12);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_SmallNecessaryNewtonDirectionIsRetained)
{
  MathSys_ScaledLinearSystem  aFunction(1.0e-10, false);
  const MathUtils_Vector      aStart(size_t{2}, 0.0);
  const MathUtils_Vector      aTolerance(size_t{2}, 1.0e-12);
  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-12);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_SingleEquationMinimumNormWithScalesAndBounds)
{
  for (const double aScale : {-1.0e12, -1.0, -1.0e-12, 1.0e-12, 1.0, 1.0e12})
  {
    for (const bool isBounded : {false, true})
    {
      SCOPED_TRACE(aScale);
      MathSys_ScaledLinearSystem aFunction(aScale, true);
      const MathUtils_Vector     aStart(size_t{3}, 0.0);
      const MathUtils_Vector     aTolerance(size_t{3}, 1.0e-12);
      MathUtils_Vector           aLower(size_t{3}, -10.0), anUpper(size_t{3}, 10.0);
      if (isBounded)
      {
        aLower.ChangeAt(0) = anUpper.ChangeAt(0) = 0.0;
      }
      const MathSys::SystemResult aResult =
        MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, stepConfig());
      ASSERT_TRUE(aResult.IsDone());
      EXPECT_NEAR(aResult.Solution->At(0), isBounded ? 0.0 : 32.0 / 21.0, 1.0e-12);
      EXPECT_NEAR(aResult.Solution->At(1), isBounded ? 3.2 : 16.0 / 21.0, 1.0e-12);
      EXPECT_NEAR(aResult.Solution->At(2), isBounded ? -1.6 : -8.0 / 21.0, 1.0e-12);
    }
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_ZeroGradientDoesNotRaiseFloatingPointErrors)
{
  MathSys_RecordingSquare aFunction(-4.0);
  const MathUtils_Vector  aStart(size_t{1}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{1}, 1.0e-12);
  std::feclearexcept(FE_ALL_EXCEPT);
  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  EXPECT_EQ(std::fetestexcept(FE_INVALID | FE_DIVBYZERO), 0);
  std::feclearexcept(FE_ALL_EXCEPT);
  EXPECT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.IsStationary);
  EXPECT_FALSE(aResult.IsRoot);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_MinimumWithoutRootIsStationaryNotRoot)
{
  MathSys_RecordingSquare     aFunction(1.0);
  const MathUtils_Vector      aStart(size_t{1}, 0.0);
  const MathUtils_Vector      aTolerance(size_t{1}, 1.0e-10);
  const MathSys::SystemResult aStep = MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  EXPECT_TRUE(aStep.IsDone());
  EXPECT_TRUE(aStep.IsStationary);
  EXPECT_FALSE(aStep.IsRoot);
  EXPECT_DOUBLE_EQ(aStep.ResidualNorm.value(), 1.0);

  const MathSys::SystemResult aResidual =
    MathSys::Newton(aFunction, aStart, aTolerance, residualConfig(1.0e-10));
  EXPECT_FALSE(aResidual.IsDone());
}

//==================================================================================================

TEST(MathSys_NewtonTest, MaxStepFraction_LimitsEveryStep)
{
  MathSys_ScaledLinearSystem aFunction(1.0, false);
  const MathUtils_Vector     aStart(size_t{2}, -10.0);
  const MathUtils_Vector     aLower(size_t{2}, -10.0), anUpper(size_t{2}, 10.0);
  const MathUtils_Vector     aTolerance(size_t{2}, 1.0e-12);
  MathSys::NewtonConfig      aConfig = stepConfig();
  aConfig.MaxStepFraction            = 0.25;
  aConfig.MaxIterations              = 1;
  const MathSys::SystemResult aResult =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, aConfig);
  EXPECT_EQ(aResult.Status, MathUtils::Status::MaxIterations);
  ASSERT_TRUE(aResult.Solution.has_value());
  // Full step (12, 11) is scaled to a quarter of range width.
  EXPECT_NEAR(aResult.Solution->At(0), -10.0 + 5.0, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), -10.0 + 5.0 * 11.0 / 12.0, 1.0e-12);
}

//==================================================================================================

TEST(MathSys_NewtonTest, FailedTrialPointShortensStep)
{
  // First Newton step from 1 reaches 50.5, where function fails.
  MathSys_RecordingSquare     aFunction(-100.0, 20.0);
  const MathUtils_Vector      aStart(size_t{1}, 1.0);
  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.0e-12),
                                                        residualConfig(1.0e-10));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_GT(aFunction.NbFailures, 0);
  EXPECT_NEAR(aResult.Solution->At(0), 10.0, 1.0e-10);
  EXPECT_EQ(aFunction.LastX, aResult.Solution->At(0));
}

//==================================================================================================

TEST(MathSys_NewtonTest, LastCallIsAtReturnedPoint)
{
  const MathUtils_Vector aTolerance(size_t{1}, 1.0e-12);
  for (const double aShift : {-4.0, 0.0, 1.0})
  {
    for (const double aSeed : {-7.0, 0.3, 5.0})
    {
      MathSys_RecordingSquare     aFunction(aShift);
      const MathUtils_Vector      aStart(size_t{1}, aSeed);
      const MathSys::SystemResult aResult =
        MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
      ASSERT_TRUE(aResult.Solution.has_value());
      EXPECT_EQ(aFunction.LastX, aResult.Solution->At(0));
    }
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_DoubleRootIsExtrapolated)
{
  MathSys_RecordingSquare     aFunction(0.0);
  const MathUtils_Vector      aStart(size_t{1}, 1.0);
  const MathUtils_Vector      aTolerance(size_t{1}, 1.0e-10);
  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-10);
  // Newton steps alone would need more than 30 iterations.
  EXPECT_LT(aResult.NbIterations, 6u);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_RequiredStepPolishesRootAtStart)
{
  MathSys_RecordingSquare     aFunction(-4.0);
  const MathUtils_Vector      aStart(size_t{1}, 2.001);
  const MathUtils_Vector      aTolerance(size_t{1}, 1.0);
  MathSys::NewtonConfig       aConfig(MathSys::Acceptance::Residual, 0.1);
  const MathSys::SystemResult aKept = MathSys::Newton(aFunction, aStart, aTolerance, aConfig);
  ASSERT_TRUE(aKept.IsDone());
  EXPECT_EQ(aKept.Solution->At(0), 2.001);

  aConfig.Acceptance                    = MathSys::Acceptance::ResidualAndStep;
  const MathSys::SystemResult aPolished = MathSys::Newton(aFunction, aStart, aTolerance, aConfig);
  ASSERT_TRUE(aPolished.IsDone());
  EXPECT_NEAR(aPolished.Solution->At(0), 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_ComponentwiseTolerance)
{
  MathSys_ScaledLinearSystem aFunction(1.0, false);
  MathUtils_Vector           aStart(size_t{2});
  aStart.ChangeAt(0) = 2.0 + 0.9e-3;
  aStart.ChangeAt(1) = 1.0 + 0.9e-3;
  const MathUtils_Vector aTolerance(size_t{2}, 1.0);
  MathSys::NewtonConfig  aConfig(MathSys::Acceptance::Residual, 1.0e-3);
  aConfig.IsComponentwise             = true;
  const MathSys::SystemResult aResult = MathSys::Newton(aFunction, aStart, aTolerance, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbIterations, 0u);
  EXPECT_GT(aResult.ResidualNorm.value(), 1.0e-3);
}

//==================================================================================================

// Start is a root within rounding, so it is kept although Newton step is long.
TEST(MathSys_NewtonTest, Step_RootWithinRoundingIsKept)
{
  MathSys_NearContinuum       aFunction;
  const MathUtils_Vector      aStart(size_t{2}, 1.001);
  const MathUtils_Vector      aTolerance(size_t{2}, 1.0e-10);
  MathSys::NewtonConfig       aConfig(MathSys::Acceptance::Step, 0.0);
  const MathSys::SystemResult aResult = MathSys::Newton(aFunction, aStart, aTolerance, aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Solution->At(0), 1.001);
  EXPECT_EQ(aResult.Solution->At(1), 1.001);
  EXPECT_EQ(aResult.StepNorm, 0.0);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_LinearSystemRootAndJacobian)
{
  MathSys_LinearEquations aFunction(2, {2.0, 1.0, 1.0, 2.0}, {5.0, 4.0});
  const MathUtils_Vector  aStart(size_t{2}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{2}, 1.0e-6);
  for (const uint32_t aMaxIterations : {50u, 100u})
  {
    SCOPED_TRACE(aMaxIterations);
    MathSys::NewtonConfig aConfig = stepConfig();
    aConfig.MaxIterations         = aMaxIterations;

    const MathSys::SystemResult aResult = MathSys::Newton(aFunction, aStart, aTolerance, aConfig);
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-6);
    EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-6);
    EXPECT_GT(aResult.NbIterations, 0u);
    EXPECT_LE(aResult.NbIterations, aMaxIterations);
    EXPECT_TRUE(std::isfinite(aResult.ResidualNorm.value()));
    ASSERT_TRUE(aResult.Jacobian.has_value());
    ASSERT_EQ(aResult.Jacobian->RowSize(), 2u);
    ASSERT_EQ(aResult.Jacobian->ColSize(), 2u);
    EXPECT_NEAR(aResult.Jacobian->At(0, 0), 2.0, 1.0e-6);
    EXPECT_NEAR(aResult.Jacobian->At(0, 1), 1.0, 1.0e-6);
    EXPECT_NEAR(aResult.Jacobian->At(1, 0), 1.0, 1.0e-6);
    EXPECT_NEAR(aResult.Jacobian->At(1, 1), 2.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_SingularJacobianAtStartStaysFinite)
{
  MathSys_CircleSystem aFunction(5.0, true);
  MathUtils_Vector     aStart(size_t{2});
  aStart.ChangeAt(0) = 1.5;
  aStart.ChangeAt(1) = 1.5;
  const MathUtils_Vector aTolerance(size_t{2}, 1.0e-5);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  ASSERT_TRUE(aResult.IsDone());
  // Steps stay on line x = y and end where residual norm is least on it.
  EXPECT_NEAR(aResult.Solution->At(0), std::sqrt(2.4), 1.0e-5);
  EXPECT_NEAR(aResult.Solution->At(1), std::sqrt(2.4), 1.0e-5);
  EXPECT_FALSE(aResult.IsRoot);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_SquareRootFromNearbyStart)
{
  MathSys_RecordingSquare aFunction(-4.0);
  const MathUtils_Vector  aStart(size_t{1}, 1.5);
  const MathUtils_Vector  aTolerance(size_t{1}, 1.0e-6);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(std::abs(aResult.Solution->At(0)), 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_ThreeLinearEquations)
{
  MathSys_LinearEquations aFunction(3,
                                    {1.0, 1.0, 1.0, 2.0, -1.0, 0.0, 0.0, 0.0, 1.0},
                                    {6.0, 2.0, 2.0});
  const MathUtils_Vector  aStart(size_t{3}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{3}, 1.0e-6);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(2), 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_BoundedLinearSystem)
{
  MathSys_LinearEquations aFunction(2, {2.0, 1.0, 1.0, 2.0}, {5.0, 4.0});
  const MathUtils_Vector  aStart(size_t{2}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{2}, 1.0e-6);
  const MathUtils_Vector  anUpper(size_t{2}, 3.0);
  MathSys::NewtonConfig   aConfig = stepConfig();
  aConfig.MaxStepFraction         = 0.25;

  // Second lower bound is above starting point, so start is moved into box.
  for (const double aLowerBound : {0.0, 0.5})
  {
    SCOPED_TRACE(aLowerBound);
    const MathUtils_Vector      aLower(size_t{2}, aLowerBound);
    const MathSys::SystemResult aResult =
      MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, aConfig);
    ASSERT_TRUE(aResult.IsDone());
    for (size_t anIndex = 0; anIndex < 2; ++anIndex)
    {
      EXPECT_GE(aResult.Solution->At(anIndex), aLowerBound - 1.0e-6);
      EXPECT_LE(aResult.Solution->At(anIndex), 3.0 + 1.0e-6);
    }
    EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-6);
    EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_NearbyStartConvergesQuickly)
{
  MathSys_LinearEquations aFunction(2, {2.0, 1.0, 1.0, 2.0}, {5.0, 4.0});
  MathUtils_Vector        aStart(size_t{2});
  aStart.ChangeAt(0) = 1.99;
  aStart.ChangeAt(1) = 1.01;
  const MathUtils_Vector aTolerance(size_t{2}, 1.0e-6);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LE(aResult.NbIterations, 5u);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_TightTolerance)
{
  MathSys_LinearEquations aFunction(2, {2.0, 1.0, 1.0, 2.0}, {5.0, 4.0});
  const MathUtils_Vector  aStart(size_t{2}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{2}, 1.0e-10);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, stepConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-8);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_LinearSystemRootAndJacobian)
{
  MathSys_LinearEquations aFunction(2, {2.0, 1.0, 1.0, 2.0}, {3.0, 3.0});
  const MathUtils_Vector  aStart(size_t{2}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{2}, 1.0e-6);
  for (const uint32_t aMaxIterations : {10u, 100u})
  {
    SCOPED_TRACE(aMaxIterations);
    MathSys::NewtonConfig aConfig = rootConfig(1.0e-6);
    aConfig.MaxIterations         = aMaxIterations;

    const MathSys::SystemResult aResult = MathSys::Newton(aFunction, aStart, aTolerance, aConfig);
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-6);
    EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-6);
    EXPECT_GT(aResult.NbIterations, 0u);
    EXPECT_LE(aResult.NbIterations, 10u);
    EXPECT_LT(aResult.ResidualNorm.value(), 1.0e-5);
    ASSERT_TRUE(aResult.Jacobian.has_value());
    ASSERT_EQ(aResult.Jacobian->RowSize(), 2u);
    ASSERT_EQ(aResult.Jacobian->ColSize(), 2u);
    EXPECT_NEAR(aResult.Jacobian->At(0, 0), 2.0, 1.0e-6);
    EXPECT_NEAR(aResult.Jacobian->At(0, 1), 1.0, 1.0e-6);
    EXPECT_NEAR(aResult.Jacobian->At(1, 0), 1.0, 1.0e-6);
    EXPECT_NEAR(aResult.Jacobian->At(1, 1), 2.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_SquareRootFromNearbyStart)
{
  MathSys_RecordingSquare aFunction(-4.0);
  const MathUtils_Vector  aStart(size_t{1}, 1.5);
  const MathUtils_Vector  aTolerance(size_t{1}, 1.0e-6);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, rootConfig(1.0e-6));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(std::abs(aResult.Solution->At(0)), 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_CircleAndLine)
{
  MathSys_CircleSystem   aFunction(1.0, false);
  const MathUtils_Vector aStart(size_t{2}, 0.7);
  const MathUtils_Vector aTolerance(size_t{2}, 1.0e-6);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, rootConfig(1.0e-6));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(std::abs(aResult.Solution->At(0)), std::sqrt(0.5), 1.0e-5);
  EXPECT_NEAR(std::abs(aResult.Solution->At(1)), std::sqrt(0.5), 1.0e-5);
  EXPECT_NEAR(aResult.Solution->At(0), aResult.Solution->At(1), 1.0e-6);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_ThreeLinearEquations)
{
  MathSys_LinearEquations aFunction(3,
                                    {1.0, 1.0, 1.0, 1.0, -1.0, 0.0, 0.0, 0.0, 2.0},
                                    {6.0, 0.0, 4.0});
  const MathUtils_Vector  aStart(size_t{3}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{3}, 1.0e-6);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, rootConfig(1.0e-6));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 2.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-6);
  EXPECT_NEAR(aResult.Solution->At(2), 2.0, 1.0e-6);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_BoundedLinearSystem)
{
  MathSys_LinearEquations aFunction(2, {2.0, 1.0, 1.0, 2.0}, {3.0, 3.0});
  const MathUtils_Vector  aStart(size_t{2}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{2}, 1.0e-6);
  const MathUtils_Vector  aLower(size_t{2}, 0.0);
  const MathUtils_Vector  anUpper(size_t{2}, 2.0);

  const MathSys::SystemResult aResult =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, rootConfig(1.0e-6));
  ASSERT_TRUE(aResult.IsDone());
  for (size_t anIndex = 0; anIndex < 2; ++anIndex)
  {
    EXPECT_NEAR(aResult.Solution->At(anIndex), 1.0, 1.0e-6);
    EXPECT_GE(aResult.Solution->At(anIndex), -1.0e-6);
    EXPECT_LE(aResult.Solution->At(anIndex), 2.0 + 1.0e-6);
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_NearbyStartConvergesQuickly)
{
  MathSys_LinearEquations aFunction(2, {2.0, 1.0, 1.0, 2.0}, {3.0, 3.0});
  MathUtils_Vector        aStart(size_t{2});
  aStart.ChangeAt(0) = 0.99;
  aStart.ChangeAt(1) = 1.01;
  const MathUtils_Vector aTolerance(size_t{2}, 1.0e-6);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, rootConfig(1.0e-6));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_LE(aResult.NbIterations, 5u);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_TightTolerance)
{
  MathSys_LinearEquations aFunction(2, {2.0, 1.0, 1.0, 2.0}, {3.0, 3.0});
  const MathUtils_Vector  aStart(size_t{2}, 0.0);
  const MathUtils_Vector  aTolerance(size_t{2}, 1.0e-10);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, rootConfig(1.0e-10));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-8);
}

namespace
{
//! A small system given by functions of its residual and Jacobian.
struct MathSys_SmallSystem
{
  int Variables; //!< Number of variables.
  int Equations; //!< Number of equations.
  void (*Residual)(const MathUtils_Vector& theX, MathUtils_Vector& theF);
  void (*Jacobian)(const MathUtils_Vector& theX, MathUtils_Matrix& theD);

  int  NbVariables() const;
  int  NbEquations() const;
  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_SmallSystem::NbVariables() const
{
  return Variables;
}

//==================================================================================================

int MathSys_SmallSystem::NbEquations() const
{
  return Equations;
}

//==================================================================================================

bool MathSys_SmallSystem::Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const
{
  Residual(theX, theF);
  return true;
}

//==================================================================================================

bool MathSys_SmallSystem::Values(const MathUtils_Vector& theX,
                                 MathUtils_Vector&       theF,
                                 MathUtils_Matrix&       theD) const
{
  theD.Init(0.0);
  Jacobian(theX, theD);
  return Value(theX, theF);
}

//! Zero-based vector of given values.
MathUtils_Vector makeVector(const std::initializer_list<double> theValues)
{
  MathUtils_Vector aVector(theValues.size());
  size_t           anIndex = 0;
  for (const double aValue : theValues)
  {
    aVector.ChangeAt(anIndex++) = aValue;
  }
  return aVector;
}

//! x = y / 2, y^2 = 1.
MathSys_SmallSystem coupledSystem()
{
  return {2,
          2,
          [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
            theF.ChangeAt(0) = theX.At(0) - 0.5 * theX.At(1);
            theF.ChangeAt(1) = theX.At(1) * theX.At(1) - 1.0;
          },
          [](const MathUtils_Vector& theX, MathUtils_Matrix& theD) {
            theD.ChangeAt(0, 0) = 1.0;
            theD.ChangeAt(0, 1) = -0.5;
            theD.ChangeAt(1, 1) = 2.0 * theX.At(1);
          }};
}

//! x = 0 and 1 = 0.495 * x^2. No root; |F| has its minimum 1 at x = 0, and Gauss-Newton iteration
//! approaches it by about 1 percent per step.
MathSys_SmallSystem slowMinimumSystem()
{
  return {1,
          2,
          [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
            theF.ChangeAt(0) = theX.At(0);
            theF.ChangeAt(1) = 1.0 - 0.495 * theX.At(0) * theX.At(0);
          },
          [](const MathUtils_Vector& theX, MathUtils_Matrix& theD) {
            theD.ChangeAt(0, 0) = 1.0;
            theD.ChangeAt(1, 0) = -0.99 * theX.At(0);
          }};
}

//! y = sin(6 x) with weight 100, and x = 1: a curved valley which leads to root.
MathSys_SmallSystem curvedValleySystem()
{
  return {2,
          2,
          [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
            theF.ChangeAt(0) = 100.0 * (theX.At(1) - std::sin(6.0 * theX.At(0)));
            theF.ChangeAt(1) = theX.At(0) - 1.0;
          },
          [](const MathUtils_Vector& theX, MathUtils_Matrix& theD) {
            theD.ChangeAt(0, 0) = -600.0 * std::cos(6.0 * theX.At(0));
            theD.ChangeAt(0, 1) = 100.0;
            theD.ChangeAt(1, 0) = 1.0;
          }};
}

constexpr double THE_TOLERANCE = 1.0e-8;

//! Rosenbrock-like 2D system: F1 = 10*(y - x^2), F2 = 1 - x
//! Solution: x = 1, y = 1
class RosenbrockSystem
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& X, MathUtils_Vector& F)
  {
    F.ChangeAt(0) = 10.0 * (X.At(1) - X.At(0) * X.At(0));
    F.ChangeAt(1) = 1.0 - X.At(0);
    return true;
  }

  bool Derivatives(const MathUtils_Vector& X, MathUtils_Matrix& D)
  {
    D.ChangeAt(0, 0) = -20.0 * X.At(0);
    D.ChangeAt(0, 1) = 10.0;
    D.ChangeAt(1, 0) = -1.0;
    D.ChangeAt(1, 1) = 0.0;
    return true;
  }

  bool Values(const MathUtils_Vector& X, MathUtils_Vector& F, MathUtils_Matrix& D)
  {
    return Value(X, F) && Derivatives(X, D);
  }
};

class DiagonalQuadraticSystem
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    theF.ChangeAt(0) = theX.At(0) * theX.At(0) - 2.0;
    theF.ChangeAt(1) = theX.At(1);
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    theD.ChangeAt(0, 0) = 2.0 * theX.At(0);
    theD.ChangeAt(0, 1) = 0.0;
    theD.ChangeAt(1, 0) = 0.0;
    theD.ChangeAt(1, 1) = 1.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

class BoundaryTangentSystem
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    const double aX  = theX.At(0);
    const double aY  = theX.At(1);
    theF.ChangeAt(0) = (1.0 + aX) * (aY - 1.0);
    theF.ChangeAt(1) = aY * (aY - 1.0);
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    const double aX     = theX.At(0);
    const double aY     = theX.At(1);
    theD.ChangeAt(0, 0) = aY - 1.0;
    theD.ChangeAt(0, 1) = 1.0 + aX;
    theD.ChangeAt(1, 0) = 0.0;
    theD.ChangeAt(1, 1) = 2.0 * aY - 1.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

//! 3x3 linear-like system: F1 = 2x + y - 2, F2 = x + 3y - 5, F3 = z - 1
//! Solution: x = 0.2, y = 1.6, z = 1
class Linear3System
{
public:
  int NbVariables() const { return 3; }

  int NbEquations() const { return 3; }

  bool Value(const MathUtils_Vector& X, MathUtils_Vector& F)
  {
    F.ChangeAt(0) = 2.0 * X.At(0) + X.At(1) - 2.0;
    F.ChangeAt(1) = X.At(0) + 3.0 * X.At(1) - 5.0;
    F.ChangeAt(2) = X.At(2) - 1.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix& D)
  {
    D.ChangeAt(0, 0) = 2.0;
    D.ChangeAt(0, 1) = 1.0;
    D.ChangeAt(0, 2) = 0.0;
    D.ChangeAt(1, 0) = 1.0;
    D.ChangeAt(1, 1) = 3.0;
    D.ChangeAt(1, 2) = 0.0;
    D.ChangeAt(2, 0) = 0.0;
    D.ChangeAt(2, 1) = 0.0;
    D.ChangeAt(2, 2) = 1.0;
    return true;
  }

  bool Values(const MathUtils_Vector& X, MathUtils_Vector& F, MathUtils_Matrix& D)
  {
    return Value(X, F) && Derivatives(X, D);
  }
};

//! Polynomial system: x^3 - y = 0, y^3 - x = 0
//! Solutions: (0,0), (1,1), (-1,-1)
class PolynomialSystem
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& X, MathUtils_Vector& F)
  {
    F.ChangeAt(0) = X.At(0) * X.At(0) * X.At(0) - X.At(1);
    F.ChangeAt(1) = X.At(1) * X.At(1) * X.At(1) - X.At(0);
    return true;
  }

  bool Derivatives(const MathUtils_Vector& X, MathUtils_Matrix& D)
  {
    D.ChangeAt(0, 0) = 3.0 * X.At(0) * X.At(0);
    D.ChangeAt(0, 1) = -1.0;
    D.ChangeAt(1, 0) = -1.0;
    D.ChangeAt(1, 1) = 3.0 * X.At(1) * X.At(1);
    return true;
  }

  bool Values(const MathUtils_Vector& X, MathUtils_Vector& F, MathUtils_Matrix& D)
  {
    return Value(X, F) && Derivatives(X, D);
  }
};

class RectangularSystem
{
public:
  RectangularSystem(int theNbVariables, int theNbEquations)
      : myNbVariables(theNbVariables),
        myNbEquations(theNbEquations)
  {
  }

  int NbVariables() const { return myNbVariables; }

  int NbEquations() const { return myNbEquations; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    if (myNbEquations == 1)
    {
      theF.ChangeAt(0) = theX.At(0) + theX.At(1) - 3.0;
      return true;
    }
    theF.ChangeAt(0) = theX.At(0) - 1.0;
    theF.ChangeAt(1) = theX.At(1) - 2.0;
    theF.ChangeAt(2) = theX.At(0) + theX.At(1) - 3.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix& theD)
  {
    theD.Init(0.0);
    if (myNbEquations == 1)
    {
      theD.ChangeAt(0, 0) = 1.0;
      theD.ChangeAt(0, 1) = 1.0;
      return true;
    }
    theD.ChangeAt(0, 0) = 1.0;
    theD.ChangeAt(1, 1) = 1.0;
    theD.ChangeAt(2, 0) = 1.0;
    theD.ChangeAt(2, 1) = 1.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }

private:
  int myNbVariables;
  int myNbEquations;
};

class SingularSystem
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    const double aValue = theX.At(0) + theX.At(1) - 2.0;
    theF.ChangeAt(0)    = aValue;
    theF.ChangeAt(1)    = 2.0 * aValue;
    return true;
  }

  bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix& theD)
  {
    theD.ChangeAt(0, 0) = theD.ChangeAt(0, 1) = 1.0;
    theD.ChangeAt(1, 0) = theD.ChangeAt(1, 1) = 2.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

class FailingSystem : public SingularSystem
{
public:
  bool Values(const MathUtils_Vector&, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    theF.ChangeAt(0) = std::numeric_limits<double>::quiet_NaN();
    theF.ChangeAt(1) = 0.0;
    theD.Init(0.0);
    return true;
  }
};

class CallbackFailingSystem : public SingularSystem
{
public:
  bool Values(const MathUtils_Vector&, MathUtils_Vector&, MathUtils_Matrix&) { return false; }
};

class CoupledBoundedSystem
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    constexpr double THE_INV_SQRT_TWO = 0.70710678118654752440;
    theF.ChangeAt(0) =
      std::sqrt(2.0) * theX.At(0) + 3.0 * THE_INV_SQRT_TWO * theX.At(1) - THE_INV_SQRT_TWO;
    theF.ChangeAt(1) = THE_INV_SQRT_TWO * theX.At(1) - THE_INV_SQRT_TWO;
    return true;
  }

  bool Derivatives(const MathUtils_Vector&, MathUtils_Matrix& theD)
  {
    constexpr double THE_INV_SQRT_TWO = 0.70710678118654752440;
    theD.ChangeAt(0, 0)               = std::sqrt(2.0);
    theD.ChangeAt(0, 1)               = 3.0 * THE_INV_SQRT_TWO;
    theD.ChangeAt(1, 0)               = 0.0;
    theD.ChangeAt(1, 1)               = THE_INV_SQRT_TWO;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

class ExponentialCircleFunctionSet
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    const double aX  = theX.At(0);
    const double aY  = theX.At(1);
    theF.ChangeAt(0) = std::exp(aX) + aY * aY - 2.0;
    theF.ChangeAt(1) = aX * aX + aY - 1.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    const double aX     = theX.At(0);
    const double aY     = theX.At(1);
    theD.ChangeAt(0, 0) = std::exp(aX);
    theD.ChangeAt(0, 1) = 2.0 * aY;
    theD.ChangeAt(1, 0) = 2.0 * aX;
    theD.ChangeAt(1, 1) = 1.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

class TrigonometricProductFunctionSet
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    const double aX  = theX.At(0);
    const double aY  = theX.At(1);
    theF.ChangeAt(0) = std::sin(aX) + aY * aY - 1.0;
    theF.ChangeAt(1) = aX * aY + std::cos(aY) - 1.2;
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    const double aX     = theX.At(0);
    const double aY     = theX.At(1);
    theD.ChangeAt(0, 0) = std::cos(aX);
    theD.ChangeAt(0, 1) = 2.0 * aY;
    theD.ChangeAt(1, 0) = aY;
    theD.ChangeAt(1, 1) = aX - std::sin(aY);
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

class MixedSpaceFunctionSet
{
public:
  int NbVariables() const { return 3; }

  int NbEquations() const { return 3; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    const double aX  = theX.At(0);
    const double aY  = theX.At(1);
    const double aZ  = theX.At(2);
    theF.ChangeAt(0) = aX * aX + aY + aZ - 2.5;
    theF.ChangeAt(1) = std::sin(aX) + aY * aY - aZ - 1.0;
    theF.ChangeAt(2) = std::exp(aZ) + aX * aY - 2.8;
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    const double aX     = theX.At(0);
    const double aY     = theX.At(1);
    const double aZ     = theX.At(2);
    theD.ChangeAt(0, 0) = 2.0 * aX;
    theD.ChangeAt(0, 1) = 1.0;
    theD.ChangeAt(0, 2) = 1.0;
    theD.ChangeAt(1, 0) = std::cos(aX);
    theD.ChangeAt(1, 1) = 2.0 * aY;
    theD.ChangeAt(1, 2) = -1.0;
    theD.ChangeAt(2, 0) = aY;
    theD.ChangeAt(2, 1) = aX;
    theD.ChangeAt(2, 2) = std::exp(aZ);
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

class CubicSpaceFunctionSet
{
public:
  int NbVariables() const { return 3; }

  int NbEquations() const { return 3; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    const double aX  = theX.At(0);
    const double aY  = theX.At(1);
    const double aZ  = theX.At(2);
    theF.ChangeAt(0) = aX * aY + aZ * aZ - 1.5;
    theF.ChangeAt(1) = std::cos(aX) + aY - aZ - 0.6;
    theF.ChangeAt(2) = aX * aX * aX + aY * aY + aZ - 2.2;
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    const double aX     = theX.At(0);
    const double aY     = theX.At(1);
    const double aZ     = theX.At(2);
    theD.ChangeAt(0, 0) = aY;
    theD.ChangeAt(0, 1) = aX;
    theD.ChangeAt(0, 2) = 2.0 * aZ;
    theD.ChangeAt(1, 0) = -std::sin(aX);
    theD.ChangeAt(1, 1) = 1.0;
    theD.ChangeAt(1, 2) = -1.0;
    theD.ChangeAt(2, 0) = 3.0 * aX * aX;
    theD.ChangeAt(2, 1) = 2.0 * aY;
    theD.ChangeAt(2, 2) = 1.0;
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

class OverdeterminedTranscendentalFunctionSet
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 3; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    const double aX  = theX.At(0);
    const double aY  = theX.At(1);
    theF.ChangeAt(0) = std::exp(aX) + aY * aY - 2.4621188003905088;
    theF.ChangeAt(1) = std::sin(aY) + aX * aY - 1.1973560908995227;
    theF.ChangeAt(2) = aX * aX + std::cos(aY) - 1.0567067093471654;
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    const double aX     = theX.At(0);
    const double aY     = theX.At(1);
    theD.ChangeAt(0, 0) = std::exp(aX);
    theD.ChangeAt(0, 1) = 2.0 * aY;
    theD.ChangeAt(1, 0) = aY;
    theD.ChangeAt(1, 1) = std::cos(aY) + aX;
    theD.ChangeAt(2, 0) = 2.0 * aX;
    theD.ChangeAt(2, 1) = -std::sin(aY);
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};

class BoundedLogarithmicFunctionSet
{
public:
  int NbVariables() const { return 2; }

  int NbEquations() const { return 2; }

  bool Value(const MathUtils_Vector& theX, MathUtils_Vector& theF)
  {
    const double aX  = theX.At(0);
    const double aY  = theX.At(1);
    theF.ChangeAt(0) = std::log(1.0 + aX) + aY * aY - 1.5;
    theF.ChangeAt(1) = aX * aY + std::sin(aY) - 1.0;
    return true;
  }

  bool Derivatives(const MathUtils_Vector& theX, MathUtils_Matrix& theD)
  {
    const double aX     = theX.At(0);
    const double aY     = theX.At(1);
    theD.ChangeAt(0, 0) = 1.0 / (1.0 + aX);
    theD.ChangeAt(0, 1) = 2.0 * aY;
    theD.ChangeAt(1, 0) = aY;
    theD.ChangeAt(1, 1) = aX + std::cos(aY);
    return true;
  }

  bool Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD)
  {
    return Value(theX, theF) && Derivatives(theX, theD);
  }
};
} // namespace

//==================================================================================================

// Solve continues if a variable next to its bound has an outward step.
TEST(MathSys_NewtonTest, Step_VariableNextToBoundDoesNotStopTheSolve)
{
  MathSys_SmallSystem   aFunction = coupledSystem();
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
  for (const double aStart :
       {std::nextafter(1.0, 0.0), 1.0 - 4.0 * std::numeric_limits<double>::epsilon()})
  {
    const MathSys::SystemResult aResult = MathSys::NewtonBounded(aFunction,
                                                                 makeVector({aStart, 0.1}),
                                                                 makeVector({0.0, 0.0}),
                                                                 makeVector({1.0, 3.0}),
                                                                 makeVector({1.0e-9, 1.0e-9}),
                                                                 aConfig);
    ASSERT_TRUE(aResult.IsDone());
    EXPECT_NEAR(aResult.Solution->At(0), 0.5, 1.0e-9);
    EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-9);
  }
}

//==================================================================================================

// Circle and line which touch at (1, 1).
TEST(MathSys_NewtonTest, Residual_RootAtTangencyIsAccepted)
{
  MathSys_SmallSystem         aFunction{2,
                                2,
                                [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
                                  theF.ChangeAt(0) =
                                    theX.At(0) * theX.At(0) + theX.At(1) * theX.At(1) - 2.0;
                                  theF.ChangeAt(1) = theX.At(0) + theX.At(1) - 2.0;
                                },
                                [](const MathUtils_Vector& theX, MathUtils_Matrix& theD) {
                                  theD.ChangeAt(0, 0) = 2.0 * theX.At(0);
                                  theD.ChangeAt(0, 1) = 2.0 * theX.At(1);
                                  theD.ChangeAt(1, 0) = 1.0;
                                  theD.ChangeAt(1, 1) = 1.0;
                                }};
  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        makeVector({1.7, 0.1}),
                                                        makeVector({1.0e-7, 1.0e-7}),
                                                        residualConfig(1.0e-10));
  ASSERT_TRUE(aResult.IsDone()) << "status " << static_cast<int>(aResult.Status);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-5);
  EXPECT_LE(aResult.ResidualNorm.value(), 1.0e-10);
}

//==================================================================================================

// Root is outside of bounds, but residual on bound is within its limit.
TEST(MathSys_NewtonTest, Residual_RootOnBoundIsAccepted)
{
  MathSys_SmallSystem aFunction{
    1,
    1,
    [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
      theF.ChangeAt(0) = theX.At(0) - 1.0 - 1.0e-12;
    },
    [](const MathUtils_Vector&, MathUtils_Matrix& theD) { theD.ChangeAt(0, 0) = 1.0; }};
  const MathSys::SystemResult aResult = MathSys::NewtonBounded(aFunction,
                                                               makeVector({0.3}),
                                                               makeVector({0.0}),
                                                               makeVector({1.0}),
                                                               makeVector({1.0e-9}),
                                                               residualConfig(1.0e-9));
  ASSERT_TRUE(aResult.IsDone()) << "status " << static_cast<int>(aResult.Status);
  EXPECT_EQ(aResult.Solution->At(0), 1.0);
}

//==================================================================================================

// Each residual is compared with rounding error of its own equation.
TEST(MathSys_NewtonTest, Step_RoundingLimitIsPerEquation)
{
  MathSys_SmallSystem         aFunction{2,
                                2,
                                [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
                                  theF.ChangeAt(0) = 1.0e4 * (theX.At(0) - 1000.0);
                                  theF.ChangeAt(1) = theX.At(1) - 1.0;
                                },
                                [](const MathUtils_Vector&, MathUtils_Matrix& theD) {
                                  theD.ChangeAt(0, 0) = 1.0e4;
                                  theD.ChangeAt(1, 1) = 1.0;
                                }};
  MathSys::NewtonConfig       aConfig(MathSys::Acceptance::Step, 0.0);
  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        makeVector({1000.0, 1.0 + 1.0e-8}),
                                                        makeVector({1.0e-12, 1.0e-12}),
                                                        aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-12);
}

//==================================================================================================

// A small column of a singular matrix belongs to a well determined variable, which must be solved.
TEST(MathSys_NewtonTest, Step_SingularSystemKeepsVariableWithSmallColumn)
{
  MathSys_SmallSystem aFunction{
    3,
    3,
    [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
      const double aPlane = 1.0e7 * (theX.At(0) + theX.At(2) - 1.0);
      theF.ChangeAt(0)    = aPlane;
      theF.ChangeAt(1)    = 2.0 * aPlane;
      theF.ChangeAt(2)    = 1.0e-7 * (theX.At(1) * theX.At(1) * theX.At(1) + theX.At(1) - 2.0);
    },
    [](const MathUtils_Vector& theX, MathUtils_Matrix& theD) {
      theD.ChangeAt(0, 0) = theD.ChangeAt(0, 2) = 1.0e7;
      theD.ChangeAt(1, 0) = theD.ChangeAt(1, 2) = 2.0e7;
      theD.ChangeAt(2, 1)                       = 1.0e-7 * (3.0 * theX.At(1) * theX.At(1) + 1.0);
    }};
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
  aConfig.IsRankRequired              = true;
  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        makeVector({0.5, 0.0, 0.0}),
                                                        makeVector({1.0e-9, 1.0e-9, 1.0e-9}),
                                                        aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-9);
  EXPECT_EQ(aResult.Rank, 2u);
}

//==================================================================================================

// First variable is on its bound. It must be released after second one has made its last small
// step.
TEST(MathSys_NewtonTest, Step_BoundReleasedByLastSmallStepContinues)
{
  MathSys_SmallSystem         aFunction{2,
                                2,
                                [](const MathUtils_Vector& theX, MathUtils_Vector& theF) {
                                  theF.ChangeAt(0) = theX.At(0) - 10.0 * theX.At(1);
                                  theF.ChangeAt(1) = theX.At(1) - 4.0e-10;
                                },
                                [](const MathUtils_Vector&, MathUtils_Matrix& theD) {
                                  theD.ChangeAt(0, 0) = 1.0;
                                  theD.ChangeAt(0, 1) = -10.0;
                                  theD.ChangeAt(1, 1) = 1.0;
                                }};
  MathSys::NewtonConfig       aConfig(MathSys::Acceptance::Step, 0.0);
  const MathSys::SystemResult aResult = MathSys::NewtonBounded(aFunction,
                                                               makeVector({0.0, -4.0e-10}),
                                                               makeVector({0.0, -1.0}),
                                                               makeVector({1.0, 1.0}),
                                                               makeVector({1.0e-9, 1.0e-9}),
                                                               aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 4.0e-9, 1.0e-10);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Bounded_InfiniteBoundsAndZeroToleranceAreAccepted)
{
  MathSys_SmallSystem   aFunction = coupledSystem();
  const double          anInf     = std::numeric_limits<double>::infinity();
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
  aConfig.MaxStepFraction             = 0.25;
  const MathSys::SystemResult aResult = MathSys::NewtonBounded(aFunction,
                                                               makeVector({3.0, 3.0}),
                                                               makeVector({-anInf, 0.0}),
                                                               makeVector({anInf, anInf}),
                                                               makeVector({0.0, 0.0}),
                                                               aConfig);
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.5, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-12);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_SlowApproachToMinimumIsReportedAsStationary)
{
  MathSys_SmallSystem   aFunction = slowMinimumSystem();
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);

  const MathSys::SystemResult aResult = MathSys::NewtonBounded(aFunction,
                                                               makeVector({0.8}),
                                                               makeVector({-2.0}),
                                                               makeVector({2.0}),
                                                               makeVector({1.0e-9}),
                                                               aConfig);

  ASSERT_TRUE(aResult.IsDone());
  EXPECT_TRUE(aResult.IsStationary);
  EXPECT_FALSE(aResult.IsRoot);
  EXPECT_NEAR(aResult.ResidualNorm.value(), 1.0, 1.0e-3);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Residual_SlowApproachToMinimumIsNotConverged)
{
  MathSys_SmallSystem   aFunction = slowMinimumSystem();
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Residual, 1.0e-9);

  const MathSys::SystemResult aResult = MathSys::NewtonBounded(aFunction,
                                                               makeVector({0.8}),
                                                               makeVector({-2.0}),
                                                               makeVector({2.0}),
                                                               makeVector({1.0e-9}),
                                                               aConfig);

  EXPECT_EQ(aResult.Status, MathUtils::Status::NotConverged);
  EXPECT_FALSE(aResult.IsRoot);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_SteadyProgressAlongCurvedValleyIsNotStationary)
{
  MathSys_SmallSystem   aFunction = curvedValleySystem();
  MathSys::NewtonConfig aConfig(MathSys::Acceptance::Step, 0.0);
  aConfig.MaxStepFraction        = 0.25;
  const MathUtils_Vector aStart  = makeVector({-1.5, std::sin(-9.0)});
  const MathUtils_Vector aLower  = makeVector({-3.0, -3.0});
  const MathUtils_Vector anUpper = makeVector({3.0, 3.0});
  const MathUtils_Vector aTol    = makeVector({1.0e-9, 1.0e-9});

  // Valley is too long for default limit of steps.
  const MathSys::SystemResult aShort =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTol, aConfig);
  EXPECT_FALSE(aShort.IsDone());
  EXPECT_FALSE(aShort.IsStationary);

  aConfig.MaxIterations = 1000;
  const MathSys::SystemResult aLong =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTol, aConfig);
  ASSERT_TRUE(aLong.IsDone());
  EXPECT_NEAR(aLong.Solution->At(0), 1.0, 1.0e-8);
  EXPECT_NEAR(aLong.Solution->At(1), std::sin(6.0), 1.0e-8);
}

//==================================================================================================

// Caller has to choose FTolerance, so there is no default constructor.
static_assert(!std::is_default_constructible_v<MathSys::NewtonConfig>);

//=================================================================================================
// Circle and line system
//=================================================================================================

TEST(MathSys_NewtonTest, Newton_CircleLineSystem)
{
  MathSys_CircleSystem aFunc(1.0, false);

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.5;
  aStart(2) = 0.5;

  MathUtils_Vector aTolX(1, 2, 1.0e-10);
  double           aTolF = 1.0e-10;

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunc, aStart, aTolX, residualConfig(aTolF));
  ASSERT_TRUE(aResult.IsDone());

  // Expected solution: x = y = sqrt(0.5)
  const double aExpected = std::sqrt(0.5);

  // Compare solutions
  EXPECT_NEAR(aResult.Solution->At(0), aExpected, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), aExpected, THE_TOLERANCE);

  MathUtils_Vector aF(1, 2);
  ASSERT_TRUE(aFunc.Value(*aResult.Solution, aF));
  EXPECT_NEAR(aF(1), 0.0, 1.0e-8);
  EXPECT_NEAR(aF(2), 0.0, 1.0e-8);
}

TEST(MathSys_NewtonTest, Newton_CircleLineFromUnequalStart)
{
  MathSys_CircleSystem aFunc(1.0, false);
  MathUtils_Vector     aStart(2);
  aStart.ChangeAt(0)                  = 0.8;
  aStart.ChangeAt(1)                  = 0.6;
  const MathSys::SystemResult aResult = MathSys::Newton(aFunc,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.0e-13),
                                                        residualConfig(1.0e-13));

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.70710678118654746, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), 0.70710678118654746, 1.0e-12);
}

//=================================================================================================
// Test: Rosenbrock system
//=================================================================================================

TEST(MathSys_NewtonTest, Newton_RosenbrockSystem)
{
  RosenbrockSystem aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  MathUtils_Vector aTolX(1, 2, 1.0e-10);
  double           aTolF = 1.0e-10;

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunc, aStart, aTolX, residualConfig(aTolF));
  ASSERT_TRUE(aResult.IsDone());

  // Expected solution: x = 1, y = 1
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//=================================================================================================
// Test: 3D linear system
//=================================================================================================

TEST(MathSys_NewtonTest, Newton_Linear3System)
{
  Linear3System aFunc;

  MathUtils_Vector aStart(1, 3);
  aStart(1) = 0.0;
  aStart(2) = 0.0;
  aStart(3) = 0.0;

  MathUtils_Vector aTolX(1, 3, 1.0e-10);
  double           aTolF = 1.0e-10;

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunc, aStart, aTolX, residualConfig(aTolF));
  ASSERT_TRUE(aResult.IsDone());

  // Expected solution: x = 0.2, y = 1.6, z = 1.0
  EXPECT_NEAR(aResult.Solution->At(0), 0.2, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.6, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(2), 1.0, THE_TOLERANCE);
}

//=================================================================================================
// Test: Polynomial system finding (1,1) solution
//=================================================================================================

TEST(MathSys_NewtonTest, Newton_PolynomialSystem)
{
  PolynomialSystem aFunc;

  // Start near (1,1)
  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.9;
  aStart(2) = 0.9;

  MathUtils_Vector aTolX(1, 2, 1.0e-10);
  double           aTolF = 1.0e-10;

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunc, aStart, aTolX, residualConfig(aTolF));
  ASSERT_TRUE(aResult.IsDone());

  // Expected solution: x = 1, y = 1
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, THE_TOLERANCE);
}

//=================================================================================================
// Test: Bounded Newton with simple system
//=================================================================================================

TEST(MathSys_NewtonTest, NewtonBounded_CircleLineSystem)
{
  MathSys_CircleSystem aFunc(1.0, false);

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.5;
  aStart(2) = 0.5;

  MathUtils_Vector aInfBound(1, 2);
  aInfBound(1) = 0.0;
  aInfBound(2) = 0.0;

  MathUtils_Vector aSupBound(1, 2);
  aSupBound(1) = 2.0;
  aSupBound(2) = 2.0;

  MathUtils_Vector aTolX(1, 2, 1.0e-10);
  double           aTolF = 1.0e-10;

  const MathSys::SystemResult aResult =
    MathSys::NewtonBounded(aFunc, aStart, aInfBound, aSupBound, aTolX, residualConfig(aTolF));
  ASSERT_TRUE(aResult.IsDone());

  // Expected solution: x = y = sqrt(0.5)
  const double aExpected = std::sqrt(0.5);

  EXPECT_NEAR(aResult.Solution->At(0), aExpected, THE_TOLERANCE);
  EXPECT_NEAR(aResult.Solution->At(1), aExpected, THE_TOLERANCE);
}

//=================================================================================================
// Test: Iteration count
//=================================================================================================

TEST(MathSys_NewtonTest, IterationCount_Rosenbrock)
{
  RosenbrockSystem aFunc;

  MathUtils_Vector aStart(1, 2);
  aStart(1) = 0.0;
  aStart(2) = 0.0;

  MathUtils_Vector aTolX(1, 2, 1.0e-10);
  double           aTolF = 1.0e-10;

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunc, aStart, aTolX, residualConfig(aTolF));
  ASSERT_TRUE(aResult.IsDone());

  EXPECT_GT(aResult.NbIterations, 0u);
  EXPECT_LE(aResult.NbIterations, 6u);
}

//=================================================================================================
// Test: Simplified Newton interface with uniform tolerance
TEST(MathSys_NewtonTest, Newton_ComponentToleranceControlsConvergence)
{
  DiagonalQuadraticSystem aFunc;
  MathUtils_Vector        aStart(size_t{2}, 0.0);
  aStart.ChangeAt(0) = 1.4;

  MathUtils_Vector aLooseTolX(size_t{2}, 1.0e-6);
  aLooseTolX.ChangeAt(0) = 2.0e-2;
  const MathSys::SystemResult aLooseResult =
    MathSys::Newton(aFunc, aStart, aLooseTolX, residualConfig(1.0e-3, 10));
  ASSERT_TRUE(aLooseResult.IsDone());

  MathUtils_Vector aTightTolX(size_t{2}, 1.0e-6);
  aTightTolX.ChangeAt(0) = 1.0e-5;
  const MathSys::SystemResult aTightResult =
    MathSys::Newton(aFunc, aStart, aTightTolX, residualConfig(1.0e-3, 10));
  ASSERT_TRUE(aTightResult.IsDone());
  EXPECT_GT(aTightResult.NbIterations, aLooseResult.NbIterations);
  EXPECT_LT(aTightResult.ResidualNorm.value(), aLooseResult.ResidualNorm.value());

  MathUtils_Vector aRoot(size_t{2}, 0.0);
  aRoot.ChangeAt(0) = std::sqrt(2.0);
  const MathSys::SystemResult anInitialRoot =
    MathSys::Newton(aFunc, aRoot, aTightTolX, residualConfig(1.0e-12, 10));
  EXPECT_TRUE(anInitialRoot.IsDone());
  EXPECT_EQ(anInitialRoot.NbIterations, 0u);
}

TEST(MathSys_NewtonTest, NewtonBoundedResolvesFreeVariablesAtActiveBound)
{
  BoundaryTangentSystem aFunc;
  MathUtils_Vector      aStart(size_t{2}, 0.0);
  MathUtils_Vector      aLower(size_t{2});
  MathUtils_Vector      anUpper(size_t{2}, 2.0);
  MathUtils_Vector      aTolX(size_t{2}, 1.0e-10);
  aLower.ChangeAt(0) = 0.0;
  aLower.ChangeAt(1) = -2.0;

  const MathSys::SystemResult aResult =
    MathSys::NewtonBounded(aFunc, aStart, aLower, anUpper, aTolX, residualConfig(1.0e-10));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-12);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-10);
}

//=================================================================================================
// Test: Different starting points
//=================================================================================================

TEST(MathSys_NewtonTest, Newton_DifferentStartingPoints)
{
  MathSys_CircleSystem aFunc(1.0, false);

  MathUtils_Vector aTolX(1, 2, 1.0e-10);
  double           aTolF = 1.0e-10;

  // Test several starting points
  double aStartPoints[][2] = {
    {0.1, 0.1},
    {0.9, 0.9},
    {0.3, 0.7},
    {1.0, 0.0},
  };

  for (const auto& aStartPt : aStartPoints)
  {
    MathUtils_Vector aStart(1, 2);
    aStart(1) = aStartPt[0];
    aStart(2) = aStartPt[1];

    const MathSys::SystemResult aResult =
      MathSys::Newton(aFunc, aStart, aTolX, residualConfig(aTolF));
    ASSERT_TRUE(aResult.IsDone()) << "Failed for start (" << aStartPt[0] << ", " << aStartPt[1]
                                  << "), status=" << static_cast<int>(aResult.Status)
                                  << ", residual=" << aResult.ResidualNorm.value_or(-1.0)
                                  << ", step=" << aResult.StepNorm
                                  << ", iterations=" << aResult.NbIterations;

    // Every start leads to root in first quadrant.
    EXPECT_NEAR(aResult.Solution->At(0), std::sqrt(0.5), THE_TOLERANCE);
    EXPECT_NEAR(aResult.Solution->At(1), std::sqrt(0.5), THE_TOLERANCE);
  }
}

TEST(MathSys_NewtonTest, Newton_RectangularAndRankDeficientSystems)
{
  MathUtils_Vector            aStart(1, 2, 0.0);
  RectangularSystem           anOverdetermined(2, 3);
  const MathSys::SystemResult anOverResult =
    MathSys::Newton(anOverdetermined,
                    aStart,
                    MathUtils_Vector(aStart.Size(), 1.0e-12),
                    residualConfig(1.0e-12));
  ASSERT_TRUE(anOverResult.IsDone());
  EXPECT_EQ(anOverResult.Rank, 2);
  EXPECT_NEAR(anOverResult.Solution->At(0), 1.0, 1.0e-10);
  EXPECT_NEAR(anOverResult.Solution->At(1), 2.0, 1.0e-10);

  RectangularSystem           anUnderdetermined(2, 1);
  const MathSys::SystemResult anUnderResult =
    MathSys::Newton(anUnderdetermined,
                    aStart,
                    MathUtils_Vector(aStart.Size(), 1.0e-12),
                    residualConfig(1.0e-12));
  ASSERT_TRUE(anUnderResult.IsDone());
  EXPECT_EQ(anUnderResult.Rank, 1);
  EXPECT_NEAR(anUnderResult.Solution->At(0), 1.5, 1.0e-10);
  EXPECT_NEAR(anUnderResult.Solution->At(1), 1.5, 1.0e-10);

  SingularSystem              aSingular;
  const MathSys::SystemResult aSingularResult =
    MathSys::Newton(aSingular,
                    aStart,
                    MathUtils_Vector(aStart.Size(), 1.0e-12),
                    residualConfig(1.0e-12));
  ASSERT_TRUE(aSingularResult.IsDone());
  EXPECT_EQ(aSingularResult.Rank, 1);
  EXPECT_TRUE(aSingularResult.IsRoot);
}

TEST(MathSys_NewtonTest, Newton_ArbitraryBoundsIndicesAndBoundStagnation)
{
  RectangularSystem           aSystem(2, 3);
  MathUtils_Vector            aStart(5, 6, 0.0);
  MathUtils_Vector            aTolerance(5, 6, 1.0e-12);
  MathUtils_Vector            aLower(-2, -1, -10.0);
  MathUtils_Vector            anUpper(9, 10, 10.0);
  const MathSys::SystemResult aResult =
    MathSys::NewtonBounded(aSystem, aStart, aLower, anUpper, aTolerance, residualConfig(1.0e-12));
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.Jacobian->LowerCol(), 0);
  EXPECT_NEAR(aResult.Solution->At(0), 1.0, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 2.0, 1.0e-10);

  anUpper(9)                           = 0.5;
  const MathSys::SystemResult aBlocked = MathSys::NewtonBounded(aSystem,
                                                                aStart,
                                                                aLower,
                                                                anUpper,
                                                                aTolerance,
                                                                residualConfig(1.0e-12, 20));
  EXPECT_FALSE(aBlocked.IsDone());
  EXPECT_FALSE(aBlocked.IsRoot);
  EXPECT_GT(aBlocked.ResidualNorm.value(), 0.1);
}

TEST(MathSys_NewtonTest, Newton_NonFiniteCallbackIsNumericalError)
{
  FailingSystem               aSystem;
  MathUtils_Vector            aStart(1, 2, 0.0);
  const MathSys::SystemResult aResult = MathSys::Newton(aSystem,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.0e-12),
                                                        residualConfig(1.0e-12));
  EXPECT_EQ(aResult.Status, MathUtils::Status::NumericalError);
  EXPECT_FALSE(aResult.IsDone());
}

TEST(MathSys_NewtonTest, Newton_CallbackFalseIsCallbackError)
{
  CallbackFailingSystem       aSystem;
  MathUtils_Vector            aStart(1, 2, 0.0);
  const MathSys::SystemResult aResult = MathSys::Newton(aSystem,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.0e-12),
                                                        residualConfig(1.0e-12));
  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
  EXPECT_TRUE(aResult.Solution.has_value());
  EXPECT_FALSE(aResult.Residual.has_value());
  EXPECT_FALSE(aResult.ResidualNorm.has_value());
}

TEST(MathSys_NewtonTest, NewtonBounded_UsesFeasibleGradientForActiveSet)
{
  CoupledBoundedSystem aSystem;
  MathUtils_Vector     aStart(size_t{2}, 0.0);
  MathUtils_Vector     aLower(size_t{2});
  MathUtils_Vector     anUpper(size_t{2});
  aLower.ChangeAt(0)  = 0.0;
  aLower.ChangeAt(1)  = -2.0;
  anUpper.ChangeAt(0) = 2.0;
  anUpper.ChangeAt(1) = 0.0;
  MathUtils_Vector aTolerance(size_t{2}, 1.0e-12);

  const MathSys::SystemResult aResult = MathSys::NewtonBounded(aSystem,
                                                               aStart,
                                                               aLower,
                                                               anUpper,
                                                               aTolerance,
                                                               residualConfig(1.0e-12, 10));
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_GT(aResult.Solution->At(0), 0.1);
  EXPECT_LT(aResult.ResidualNorm.value(), 1.0);
}

TEST(MathSys_NewtonTest, Linearized_UnequalColumnsRetainMinimumNormSolution)
{
  MathUtils_Matrix aMatrix(1, 2, 0.0);
  aMatrix.ChangeAt(0, 0) = 1.0;
  aMatrix.ChangeAt(0, 1) = 100.0;
  MathUtils_Vector aRhs(1, 1, 1.0);

  const MathSys::Utils::LinearStep aStep = MathSys::Utils::SolveLinearized(aMatrix, aRhs);
  ASSERT_TRUE(aStep.Solution.has_value());
  EXPECT_EQ(aStep.Rank, 1u);
  EXPECT_NEAR(aStep.Solution->At(0), 1.0 / 10001.0, 1.0e-10);
  EXPECT_NEAR(aStep.Solution->At(1), 100.0 / 10001.0, 1.0e-10);
}

TEST(MathSys_NewtonTest, Newton_ExponentialCircleSystem)
{
  ExponentialCircleFunctionSet aFunction;
  MathUtils_Vector             aStart(size_t{2});
  aStart.ChangeAt(0) = 0.5;
  aStart.ChangeAt(1) = 0.5;

  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.0e-12),
                                                        residualConfig(1.0e-12));
  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 1.0, 1.0e-10);
  EXPECT_LE(aResult.ResidualNorm.value(), 1.0e-12);
  MathUtils_Vector aResidual(size_t{2});
  ASSERT_TRUE(aFunction.Value(*aResult.Solution, aResidual));
  EXPECT_NEAR(aResidual.At(0), 0.0, 1.0e-12);
  EXPECT_NEAR(aResidual.At(1), 0.0, 1.0e-12);
}

TEST(MathSys_NewtonTest, NewtonBounded_TrigonometricProductSystem)
{
  TrigonometricProductFunctionSet aFunction;
  MathUtils_Vector                aStart(size_t{2});
  MathUtils_Vector                aLower(size_t{2}, 0.3);
  MathUtils_Vector                anUpper(size_t{2}, 0.9);
  MathUtils_Vector                aTolerance(size_t{2}, 1.0e-12);
  aStart.ChangeAt(0) = 0.7;
  aStart.ChangeAt(1) = 0.6;

  const MathSys::SystemResult aResult =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, residualConfig(1.0e-12));
  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.62151009999442219, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 0.64632535504472388, 1.0e-10);
  EXPECT_LE(aResult.ResidualNorm.value(), 1.0e-12);
  MathUtils_Vector aResidual(size_t{2});
  ASSERT_TRUE(aFunction.Value(*aResult.Solution, aResidual));
  EXPECT_NEAR(aResidual.At(0), 0.0, 1.0e-12);
  EXPECT_NEAR(aResidual.At(1), 0.0, 1.0e-12);
}

TEST(MathSys_NewtonTest, Newton_MixedSpaceSystem)
{
  MixedSpaceFunctionSet aFunction;
  MathUtils_Vector      aStart(size_t{3});
  aStart.ChangeAt(0) = 0.8;
  aStart.ChangeAt(1) = 1.0;
  aStart.ChangeAt(2) = 0.7;

  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.0e-12),
                                                        residualConfig(1.0e-12));
  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.96889156551226008, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 0.90960651426100725, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(2), 0.65164262001819440, 1.0e-10);
  EXPECT_LE(aResult.ResidualNorm.value(), 1.0e-12);
  MathUtils_Vector aResidual(size_t{3});
  ASSERT_TRUE(aFunction.Value(*aResult.Solution, aResidual));
  for (size_t anIndex = 0; anIndex < aResidual.Size(); ++anIndex)
  {
    EXPECT_NEAR(aResidual.At(anIndex), 0.0, 1.0e-12);
  }
}

TEST(MathSys_NewtonTest, Newton_CubicSpaceSystem)
{
  CubicSpaceFunctionSet aFunction;
  MathUtils_Vector      aStart(size_t{3}, 0.8);

  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.0e-12),
                                                        residualConfig(1.0e-12));
  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.85234294426009105, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 0.83137580328938510, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(2), 0.88959693122094752, 1.0e-10);
  EXPECT_LE(aResult.ResidualNorm.value(), 1.0e-12);
  MathUtils_Vector aResidual(size_t{3});
  ASSERT_TRUE(aFunction.Value(*aResult.Solution, aResidual));
  for (size_t anIndex = 0; anIndex < aResidual.Size(); ++anIndex)
  {
    EXPECT_NEAR(aResidual.At(anIndex), 0.0, 1.0e-12);
  }
}

TEST(MathSys_NewtonTest, Newton_OverdeterminedTranscendentalSystem)
{
  OverdeterminedTranscendentalFunctionSet aFunction;
  MathUtils_Vector                        aStart(size_t{2});
  aStart.ChangeAt(0) = 0.4;
  aStart.ChangeAt(1) = 0.9;

  const MathSys::SystemResult aResult = MathSys::Newton(aFunction,
                                                        aStart,
                                                        MathUtils_Vector(aStart.Size(), 1.0e-12),
                                                        residualConfig(1.0e-12));
  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_EQ(aResult.Rank, 2u);
  EXPECT_NEAR(aResult.Solution->At(0), 0.6, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 0.8, 1.0e-10);
  EXPECT_LE(aResult.ResidualNorm.value(), 1.0e-12);
  MathUtils_Vector aResidual(size_t{3});
  ASSERT_TRUE(aFunction.Value(*aResult.Solution, aResidual));
  for (size_t anIndex = 0; anIndex < aResidual.Size(); ++anIndex)
  {
    EXPECT_NEAR(aResidual.At(anIndex), 0.0, 1.0e-12);
  }
}

TEST(MathSys_NewtonTest, NewtonBounded_LogarithmicSystem)
{
  BoundedLogarithmicFunctionSet aFunction;
  MathUtils_Vector              aStart(size_t{2});
  MathUtils_Vector              aLower(size_t{2});
  MathUtils_Vector              anUpper(size_t{2});
  MathUtils_Vector              aTolerance(size_t{2}, 1.0e-12);
  aStart.ChangeAt(0)  = 0.4;
  aStart.ChangeAt(1)  = 1.2;
  aLower.ChangeAt(0)  = 0.01;
  aLower.ChangeAt(1)  = 0.8;
  anUpper.ChangeAt(0) = 0.8;
  anUpper.ChangeAt(1) = 1.4;

  const MathSys::SystemResult aResult =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, residualConfig(1.0e-12));
  ASSERT_EQ(aResult.Status, MathUtils::Status::OK);
  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 0.055810767307769064, 1.0e-10);
  EXPECT_NEAR(aResult.Solution->At(1), 1.2023689235833408, 1.0e-10);
  EXPECT_LE(aResult.ResidualNorm.value(), 1.0e-12);
  MathUtils_Vector aResidual(size_t{2});
  ASSERT_TRUE(aFunction.Value(*aResult.Solution, aResidual));
  EXPECT_NEAR(aResidual.At(0), 0.0, 1.0e-12);
  EXPECT_NEAR(aResidual.At(1), 0.0, 1.0e-12);
}

//==================================================================================================

namespace
{
//! Independent equations atan(x_i) = 0. Full Newton step overshoots for |x_i| > 1.4, so solver
//! computes its second order correction.
struct MathSys_IndependentArcTangents
{
  size_t Count; //!< Number of variables and equations.
  int    NbVariables() const;
  int    NbEquations() const;
  bool   Value(const MathUtils_Vector& theX, MathUtils_Vector& theF) const;
  bool   Values(const MathUtils_Vector& theX, MathUtils_Vector& theF, MathUtils_Matrix& theD) const;
};

//==================================================================================================

int MathSys_IndependentArcTangents::NbVariables() const
{
  return static_cast<int>(Count);
}

//==================================================================================================

int MathSys_IndependentArcTangents::NbEquations() const
{
  return static_cast<int>(Count);
}

//==================================================================================================

bool MathSys_IndependentArcTangents::Value(const MathUtils_Vector& theX,
                                           MathUtils_Vector&       theF) const
{
  for (size_t anIndex = 0; anIndex < Count; ++anIndex)
  {
    theF.ChangeAt(anIndex) = std::atan(theX.At(anIndex));
  }
  return true;
}

//==================================================================================================

bool MathSys_IndependentArcTangents::Values(const MathUtils_Vector& theX,
                                            MathUtils_Vector&       theF,
                                            MathUtils_Matrix&       theD) const
{
  theD.Init(0.0);
  for (size_t anIndex = 0; anIndex < Count; ++anIndex)
  {
    theD.ChangeAt(anIndex, anIndex) = 1.0 / (1.0 + theX.At(anIndex) * theX.At(anIndex));
  }
  return Value(theX, theF);
}
} // namespace

//==================================================================================================

// Vectors of more than 32 elements are on heap.
TEST(MathSys_NewtonTest, Newton_OvershootingStepOfManyEquations_Converges)
{
  for (const size_t aCount : {size_t{32}, size_t{33}, size_t{70}})
  {
    MathSys_IndependentArcTangents aFunction{aCount};
    const MathUtils_Vector         aStart(aCount, 2.0), aTolerance(aCount, 1.0e-12);
    const MathSys::SystemResult    aResult =
      MathSys::Newton(aFunction, aStart, aTolerance, residualConfig(1.0e-12));
    ASSERT_TRUE(aResult.IsDone()) << aCount;
    for (size_t anIndex = 0; anIndex < aCount; ++anIndex)
    {
      EXPECT_NEAR(aResult.Solution->At(anIndex), 0.0, 1.0e-10) << aCount;
    }
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, Step_ResidualWithinRoundingAlongFlatValleyIsNotTakenAsRoot)
{
  MathSys_FlatValley aFunction;
  MathUtils_Vector   aStart(1, 2, 1000.0);
  aStart.ChangeAt(0) = 1001.0;
  const MathUtils_Vector aTolerance(1, 2, 1.0e-7);
  MathSys::NewtonConfig  aConfig(MathSys::Acceptance::Step, 0.0);

  const MathSys::SystemResult aResult = MathSys::Newton(aFunction, aStart, aTolerance, aConfig);

  ASSERT_TRUE(aResult.IsDone());
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_NEAR(aResult.Solution->At(0), 999.0, 1.0e-2);
  EXPECT_NEAR(aResult.Solution->At(1), 999.0, 1.0e-2);
}

//==================================================================================================

TEST(MathSys_NewtonTest, NewtonBounded_BadlyScaledValley_LineMinimizationEndsAtNearZero)
{
  MathSys_BadlyScaledValley aFunction;
  MathUtils_Vector          aStart(size_t{2}, 0.0);
  aStart.ChangeAt(0) = 3.35;
  aStart.ChangeAt(1) = 1.0e-5 * 3.35 * 3.35;
  const MathUtils_Vector aTolerance(size_t{2}, 1.0e-10);
  const MathUtils_Vector aLower(size_t{2}, -100.0), anUpper(size_t{2}, 100.0);

  MathSys::NewtonConfig       aConfig = lineConfig();
  const MathSys::SystemResult aNear =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, aConfig);
  ASSERT_TRUE(aNear.IsDone());
  EXPECT_NEAR(aNear.Solution->At(0), 0.0, 1.0e-8);

  aConfig.StepRule = MathSys::StepRule::TrustRegion;
  const MathSys::SystemResult aFar =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, aConfig);
  ASSERT_TRUE(aFar.IsDone());
  EXPECT_NEAR(aFar.Solution->At(0), 10.0, 1.0e-8);
}

//==================================================================================================

TEST(MathSys_NewtonTest, NewtonBounded_LineMinimizationRootOutsideBounds_StopsOnBound)
{
  MathSys_IndependentArcTangents aFunction{2};
  const MathUtils_Vector         aStart(size_t{2}, 3.0), aTolerance(size_t{2}, 1.0e-12);
  MathUtils_Vector               aLower(size_t{2}, -5.0), anUpper(size_t{2}, 5.0);
  aLower.ChangeAt(0) = 1.0;

  const MathSys::SystemResult aResult =
    MathSys::NewtonBounded(aFunction, aStart, aLower, anUpper, aTolerance, lineConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_DOUBLE_EQ(aResult.Solution->At(0), 1.0);
  EXPECT_NEAR(aResult.Solution->At(1), 0.0, 1.0e-10);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Newton_LineMinimizationStartAtRoot_TakesNoStep)
{
  MathSys_IndependentArcTangents aFunction{2};
  const MathUtils_Vector         aStart(size_t{2}, 0.0), aTolerance(size_t{2}, 1.0e-12);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, lineConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_EQ(aResult.NbIterations, 0u);
  EXPECT_EQ(aResult.Solution->At(0), 0.0);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Newton_LineMinimizationSingularMatrix_FindsSolutionOrSmallestResidual)
{
  const MathUtils_Vector aStart(size_t{2}, 0.0), aTolerance(size_t{2}, 1.0e-12);

  MathSys_DependentLines      aConsistent{2.0, 4.0};
  const MathSys::SystemResult aRoot =
    MathSys::Newton(aConsistent, aStart, aTolerance, lineConfig());
  ASSERT_TRUE(aRoot.IsDone());
  EXPECT_NEAR(aRoot.Solution->At(0), 1.0, 1.0e-12);
  EXPECT_NEAR(aRoot.Solution->At(1), 1.0, 1.0e-12);

  // |F| is smallest on line x + y = (1 + 2 * 3) / 5.
  MathSys_DependentLines      anInconsistent{1.0, 3.0};
  const MathSys::SystemResult aMinimum =
    MathSys::Newton(anInconsistent, aStart, aTolerance, lineConfig());
  ASSERT_TRUE(aMinimum.IsDone());
  EXPECT_NEAR(aMinimum.Solution->At(0) + aMinimum.Solution->At(1), 1.4, 1.0e-10);
}

//==================================================================================================

// Whole Newton step from 2 ends at -3.5, where function does not exist.
TEST(MathSys_NewtonTest, Newton_LineMinimizationCallbackFailsOnTheLine_UsesShorterSteps)
{
  MathSys_PartialArcTangent aFunction{-1.0};
  const MathUtils_Vector    aStart(size_t{1}, 2.0), aTolerance(size_t{1}, 1.0e-12);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, lineConfig());
  ASSERT_TRUE(aResult.IsDone());
  EXPECT_NEAR(aResult.Solution->At(0), 0.0, 1.0e-10);
}

//==================================================================================================

TEST(MathSys_NewtonTest, Newton_LineMinimizationCallbackFailsBesideStart_ReportsCallbackError)
{
  MathSys_PartialArcTangent aFunction{2.0};
  const MathUtils_Vector    aStart(size_t{1}, 2.0), aTolerance(size_t{1}, 1.0e-12);

  const MathSys::SystemResult aResult =
    MathSys::Newton(aFunction, aStart, aTolerance, lineConfig());
  EXPECT_EQ(aResult.Status, MathUtils::Status::CallbackError);
  ASSERT_TRUE(aResult.Solution.has_value());
  EXPECT_EQ(aResult.Solution->At(0), 2.0);
}

//==================================================================================================

// Vectors of more than 32 elements are on heap.
TEST(MathSys_NewtonTest, Newton_LineMinimizationManyEquations_Converges)
{
  for (const size_t aCount : {size_t{33}, size_t{70}})
  {
    MathSys_IndependentArcTangents aFunction{aCount};
    const MathUtils_Vector         aStart(aCount, 2.0), aTolerance(aCount, 1.0e-12);
    const MathSys::SystemResult    aResult =
      MathSys::Newton(aFunction, aStart, aTolerance, lineConfig());
    ASSERT_TRUE(aResult.IsDone()) << aCount;
    for (size_t anIndex = 0; anIndex < aCount; ++anIndex)
    {
      EXPECT_NEAR(aResult.Solution->At(anIndex), 0.0, 1.0e-10) << aCount;
    }
  }
}

//==================================================================================================

TEST(MathSys_NewtonTest, Newton_LineSettingsOutOfRange_ReportsInvalidInput)
{
  MathSys_IndependentArcTangents       aFunction{1};
  const MathUtils_Vector               aStart(size_t{1}, 1.0), aTolerance(size_t{1}, 1.0e-12);
  std::array<MathSys::NewtonConfig, 4> aConfigs{lineConfig(),
                                                lineConfig(),
                                                lineConfig(),
                                                lineConfig()};
  aConfigs[0].LineGoal          = 1.0;
  aConfigs[1].LineGoal          = -0.5;
  aConfigs[2].LineTolerance     = 0.0;
  aConfigs[3].MaxLineIterations = 0;

  for (const MathSys::NewtonConfig& aConfig : aConfigs)
  {
    EXPECT_EQ(MathSys::Newton(aFunction, aStart, aTolerance, aConfig).Status,
              MathUtils::Status::InvalidInput);
  }
}
