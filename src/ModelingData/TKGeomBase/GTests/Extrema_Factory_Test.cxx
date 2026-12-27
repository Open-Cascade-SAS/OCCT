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

#include <ExtremaCC_Factory.hxx>
#include <ExtremaCC_Solver.hxx>
#include <ExtremaCS_DefaultImpl.hxx>
#include <ExtremaCS_Factory.hxx>
#include <ExtremaCS_Solver.hxx>
#include <ExtremaPC2d_Factory.hxx>
#include <ExtremaPC2d_Solver.hxx>
#include <ExtremaPC_Factory.hxx>
#include <ExtremaPC_Impl.hxx>
#include <ExtremaPC_Solver.hxx>
#include <ExtremaPS_Factory.hxx>
#include <ExtremaPS_Solver.hxx>
#include <ExtremaSS_Factory.hxx>
#include <ExtremaSS_Solver.hxx>
#include <Geom2dAdaptor_Curve.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_Line.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SphericalSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <Precision.hxx>
#include <Standard_NotImplemented.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Ax3.hxx>

#include <gtest/gtest.h>

#include <array>
#include <limits>
#include <optional>
#include <utility>

namespace
{

constexpr double THE_TOL = 1.0e-7;

//! Factory which returns no object and counts requests.
template <class FactoryType, class ImplType>
class CountingFactory : public FactoryType
{
public:
  occ::handle<ImplType> Create() const override;

  int NbCalls() const { return myNbCalls; }

private:
  mutable int myNbCalls = 0; //!< Number of Create() calls
};

//==================================================================================================

template <class FactoryType, class ImplType>
occ::handle<ImplType> CountingFactory<FactoryType, ImplType>::Create() const
{
  ++myNbCalls;
  return nullptr;
}

//! Implementation which records calls and finds no extrema.
class FakeImpl : public ExtremaPC_Impl
{
public:
  void Initialize(const Adaptor3d_Curve& theCurve) override;

  void Initialize(const Adaptor3d_Curve& theCurve,
                  const double           theUMin,
                  const double           theUMax) override;

  void Clear() override;

  bool IsInitialized() const override;

  ExtremaPC::Domain1D Domain() const override;

  void SetDomain(const double theUMin, const double theUMax) override;

  void SetConfig(const ExtremaPC::Config& theConfig) override;

  const ExtremaPC::Config& GetConfig() const override;

  const ExtremaPC::Result& Perform(const gp_Pnt&               thePoint,
                                   const double                theTol,
                                   const ExtremaPC::SearchMode theMode) const override;

  const ExtremaPC::Result& PerformWithEndpoints(const gp_Pnt&               thePoint,
                                                const double                theTol,
                                                const ExtremaPC::SearchMode theMode) const override;

  std::optional<ExtremaPC::ExtremumResult> PerformLocal(
    const gp_Pnt&               thePoint,
    const double                theU,
    const double                theTol,
    const ExtremaPC::SearchMode theMode) const override;

  std::array<std::optional<ExtremaPC::ExtremumResult>, 2> EndPoints(
    const gp_Pnt& thePoint) const override;

  int NbPerforms() const { return myNbPerforms; }

private:
  ExtremaPC::Domain1D       myDomain;             //!< Range set by caller
  ExtremaPC::Config         myConfig;             //!< Settings set by caller
  mutable ExtremaPC::Result myResult;             //!< Result without extrema
  mutable int               myNbPerforms = 0;     //!< Number of Perform() calls
  bool                      myIsSet      = false; //!< True if a curve is set
};

//==================================================================================================

void FakeImpl::Initialize(const Adaptor3d_Curve&)
{
  myIsSet = true;
}

//==================================================================================================

void FakeImpl::Initialize(const Adaptor3d_Curve&, const double theUMin, const double theUMax)
{
  myIsSet = true;
  SetDomain(theUMin, theUMax);
}

//==================================================================================================

void FakeImpl::Clear()
{
  myIsSet = false;
  myResult.Clear();
}

//==================================================================================================

bool FakeImpl::IsInitialized() const
{
  return myIsSet;
}

//==================================================================================================

ExtremaPC::Domain1D FakeImpl::Domain() const
{
  return myDomain;
}

//==================================================================================================

void FakeImpl::SetDomain(const double theUMin, const double theUMax)
{
  myDomain = ExtremaPC::Domain1D{theUMin, theUMax};
}

//==================================================================================================

void FakeImpl::SetConfig(const ExtremaPC::Config& theConfig)
{
  myConfig = theConfig;
}

//==================================================================================================

const ExtremaPC::Config& FakeImpl::GetConfig() const
{
  return myConfig;
}

//==================================================================================================

const ExtremaPC::Result& FakeImpl::Perform(const gp_Pnt&,
                                           const double,
                                           const ExtremaPC::SearchMode) const
{
  ++myNbPerforms;
  myResult.Status = ExtremaPC::Status::NoSolution;
  return myResult;
}

//==================================================================================================

const ExtremaPC::Result& FakeImpl::PerformWithEndpoints(const gp_Pnt&               thePoint,
                                                        const double                theTol,
                                                        const ExtremaPC::SearchMode theMode) const
{
  return Perform(thePoint, theTol, theMode);
}

//==================================================================================================

std::optional<ExtremaPC::ExtremumResult> FakeImpl::PerformLocal(const gp_Pnt&,
                                                                const double,
                                                                const double,
                                                                const ExtremaPC::SearchMode) const
{
  return std::nullopt;
}

//==================================================================================================

std::array<std::optional<ExtremaPC::ExtremumResult>, 2> FakeImpl::EndPoints(const gp_Pnt&) const
{
  return {};
}

//! Factory which returns one given algorithm.
class SingleFactory : public ExtremaPC_Factory
{
public:
  explicit SingleFactory(const occ::handle<ExtremaPC_Impl>& theImpl);

  occ::handle<ExtremaPC_Impl> Create() const override;

private:
  occ::handle<ExtremaPC_Impl> myImpl; //!< Returned algorithm
};

//==================================================================================================

SingleFactory::SingleFactory(const occ::handle<ExtremaPC_Impl>& theImpl)
    : myImpl(theImpl)
{
}

//==================================================================================================

occ::handle<ExtremaPC_Impl> SingleFactory::Create() const
{
  return myImpl;
}

//! Returns a circle of radius 2 in XY plane.
occ::handle<Geom_Circle> circle()
{
  return new Geom_Circle(gp_Ax2(gp::Origin(), gp::DZ()), 2.0);
}

//! Curve adaptor which cannot be copied.
class CurveWithoutCopy : public Adaptor3d_Curve
{
public:
  double FirstParameter() const override;

  double LastParameter() const override;
};

//==================================================================================================

double CurveWithoutCopy::FirstParameter() const
{
  return 0.0;
}

//==================================================================================================

double CurveWithoutCopy::LastParameter() const
{
  return 1.0;
}

class Extrema_FactoryTest : public testing::Test
{
protected:
  void TearDown() override;
};

//==================================================================================================

void Extrema_FactoryTest::TearDown()
{
  ExtremaPC_Factory::ResetFactory();
  ExtremaPC2d_Factory::ResetFactory();
  ExtremaPS_Factory::ResetFactory();
  ExtremaCC_Factory::ResetFactory();
  ExtremaCS_Factory::ResetFactory();
  ExtremaSS_Factory::ResetFactory();
}

} // namespace

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_AffectsNewObjectsUntilReset)
{
  ExtremaPC_Solver                  aBefore;
  const occ::handle<ExtremaPC_Impl> aShared = ExtremaPC_Factory::CreateImpl();
  ExtremaPC_Factory::RegisterFactory(new SingleFactory(aShared));
  ExtremaPC_Solver aRegistered;
  ExtremaPC_Factory::ResetFactory();
  ExtremaPC_Solver anAfter;

  EXPECT_NE(aBefore.Implementation(), aShared);
  EXPECT_EQ(aRegistered.Implementation(), aShared);
  EXPECT_NE(anAfter.Implementation(), aShared);
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_NullAlgorithm_UsesDefaultOne)
{
  ExtremaPC_Factory::RegisterFactory(new SingleFactory(nullptr));
  ExtremaPC_Solver anExtrema(circle());
  ExtremaPC_Factory::ResetFactory();
  ASSERT_FALSE(anExtrema.Implementation().IsNull());
  EXPECT_EQ(anExtrema.Perform(gp_Pnt(5.0, 0.0, 0.0), THE_TOL).NbExt(), 2u);
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_PC_IsUsedUntilReset)
{
  const occ::handle<CountingFactory<ExtremaPC_Factory, ExtremaPC_Impl>> aFactory =
    new CountingFactory<ExtremaPC_Factory, ExtremaPC_Impl>();
  ExtremaPC_Factory::RegisterFactory(aFactory);
  const ExtremaPC_Solver aRegistered;
  ExtremaPC_Factory::ResetFactory();
  const ExtremaPC_Solver anAfter;

  EXPECT_EQ(aFactory->NbCalls(), 1);
  EXPECT_FALSE(aRegistered.Implementation().IsNull());
  EXPECT_FALSE(anAfter.Implementation().IsNull());
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_PC2d_IsUsedUntilReset)
{
  const occ::handle<CountingFactory<ExtremaPC2d_Factory, ExtremaPC2d_Impl>> aFactory =
    new CountingFactory<ExtremaPC2d_Factory, ExtremaPC2d_Impl>();
  ExtremaPC2d_Factory::RegisterFactory(aFactory);
  const ExtremaPC2d_Solver aRegistered;
  ExtremaPC2d_Factory::ResetFactory();
  const ExtremaPC2d_Solver anAfter;

  EXPECT_EQ(aFactory->NbCalls(), 1);
  EXPECT_FALSE(aRegistered.Implementation().IsNull());
  EXPECT_FALSE(anAfter.Implementation().IsNull());
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_PS_IsUsedUntilReset)
{
  const occ::handle<CountingFactory<ExtremaPS_Factory, ExtremaPS_Impl>> aFactory =
    new CountingFactory<ExtremaPS_Factory, ExtremaPS_Impl>();
  ExtremaPS_Factory::RegisterFactory(aFactory);
  const ExtremaPS_Solver aRegistered;
  ExtremaPS_Factory::ResetFactory();
  const ExtremaPS_Solver anAfter;

  EXPECT_EQ(aFactory->NbCalls(), 1);
  EXPECT_FALSE(aRegistered.Implementation().IsNull());
  EXPECT_FALSE(anAfter.Implementation().IsNull());
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_CC_IsUsedUntilReset)
{
  const occ::handle<CountingFactory<ExtremaCC_Factory, ExtremaCC_Impl>> aFactory =
    new CountingFactory<ExtremaCC_Factory, ExtremaCC_Impl>();
  ExtremaCC_Factory::RegisterFactory(aFactory);
  const ExtremaCC_Solver aRegistered;
  ExtremaCC_Factory::ResetFactory();
  const ExtremaCC_Solver anAfter;

  EXPECT_EQ(aFactory->NbCalls(), 1);
  EXPECT_FALSE(aRegistered.Implementation().IsNull());
  EXPECT_FALSE(anAfter.Implementation().IsNull());
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_CS_IsUsedUntilReset)
{
  const occ::handle<CountingFactory<ExtremaCS_Factory, ExtremaCS_Impl>> aFactory =
    new CountingFactory<ExtremaCS_Factory, ExtremaCS_Impl>();
  ExtremaCS_Factory::RegisterFactory(aFactory);
  const ExtremaCS_Solver aRegistered;
  ExtremaCS_Factory::ResetFactory();
  const ExtremaCS_Solver anAfter;

  EXPECT_EQ(aFactory->NbCalls(), 1);
  EXPECT_FALSE(aRegistered.Implementation().IsNull());
  EXPECT_FALSE(anAfter.Implementation().IsNull());
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_SS_IsUsedUntilReset)
{
  const occ::handle<CountingFactory<ExtremaSS_Factory, ExtremaSS_Impl>> aFactory =
    new CountingFactory<ExtremaSS_Factory, ExtremaSS_Impl>();
  ExtremaSS_Factory::RegisterFactory(aFactory);
  const ExtremaSS_Solver aRegistered;
  ExtremaSS_Factory::ResetFactory();
  const ExtremaSS_Solver anAfter;

  EXPECT_EQ(aFactory->NbCalls(), 1);
  EXPECT_FALSE(aRegistered.Implementation().IsNull());
  EXPECT_FALSE(anAfter.Implementation().IsNull());
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_OwnImplementation_ReceivesCallsOfSolver)
{
  const occ::handle<FakeImpl> anImpl = new FakeImpl();
  ExtremaPC_Factory::RegisterFactory(new SingleFactory(anImpl));
  ExtremaPC_Solver anExtrema;
  ExtremaPC_Factory::ResetFactory();

  anExtrema.Initialize(GeomAdaptor_Curve(circle()));
  const ExtremaPC::Result& aResult = anExtrema.Perform(gp_Pnt(5.0, 0.0, 0.0), THE_TOL);

  EXPECT_EQ(anExtrema.Implementation(), anImpl);
  EXPECT_TRUE(anExtrema.IsInitialized());
  EXPECT_EQ(aResult.Status, ExtremaPC::Status::NoSolution);
  EXPECT_EQ(anImpl->NbPerforms(), 1);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve_Circle_FindsNearestAndFarthest)
{
  ExtremaPC_Solver         anExtrema(circle());
  const ExtremaPC::Result& aResult = anExtrema.Perform(gp_Pnt(5.0, 0.0, 0.0), THE_TOL);
  ASSERT_EQ(aResult.Status, ExtremaPC::Status::OK);
  ASSERT_EQ(aResult.NbExt(), 2u);
  EXPECT_NEAR(*aResult.MinSquareDistance(), 9.0, THE_TOL);
  EXPECT_NEAR(*aResult.MaxSquareDistance(), 49.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve_SegmentOutsideProjection_ReturnsEnd)
{
  const occ::handle<Geom_Line> aLine = new Geom_Line(gp::Origin(), gp::DX());
  const GeomAdaptor_Curve      aCurve(aLine, 0.0, 1.0);
  ExtremaPC_Solver             anExtrema(aCurve);

  const ExtremaPC::Result& anInterior = anExtrema.Perform(gp_Pnt(3.0, 1.0, 0.0), THE_TOL);
  EXPECT_EQ(anInterior.Status, ExtremaPC::Status::NoSolution);

  const ExtremaPC::Result& aResult =
    anExtrema.PerformWithEndpoints(gp_Pnt(3.0, 1.0, 0.0), THE_TOL, ExtremaPC::SearchMode::Nearest);
  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(aResult[0].Parameter, 1.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve_WrongInput_ReportsStatus)
{
  ExtremaPC_Solver anEmpty;
  EXPECT_EQ(anEmpty.Perform(gp::Origin(), THE_TOL).Status, ExtremaPC::Status::NotDone);

  ExtremaPC_Solver anExtrema(circle());
  EXPECT_EQ(anExtrema.Perform(gp::Origin(), -1.0).Status, ExtremaPC::Status::InvalidInput);
}

//==================================================================================================

TEST(Extrema_SolverTest, IsValidParameterTolerance_ZeroAndUnset_AreValid)
{
  EXPECT_TRUE(ExtremaPC::IsValidParameterTolerance(std::nullopt));
  EXPECT_TRUE(ExtremaPC::IsValidParameterTolerance(0.0));
  EXPECT_TRUE(ExtremaPC::IsValidParameterTolerance(ExtremaPC::THE_EXTREMA_TOLERANCE));
  EXPECT_FALSE(ExtremaPC::IsValidParameterTolerance(-1.0));
  EXPECT_FALSE(ExtremaPC::IsValidParameterTolerance(std::numeric_limits<double>::infinity()));
  EXPECT_FALSE(ExtremaPC::IsValidParameterTolerance(std::numeric_limits<double>::quiet_NaN()));
  EXPECT_FALSE(ExtremaPC::IsValidTolerance(0.0));

  // Same rule in every package.
  EXPECT_TRUE(ExtremaPC2d::IsValidParameterTolerance(0.0));
  EXPECT_TRUE(ExtremaPS::IsValidParameterTolerance(0.0));
  EXPECT_TRUE(ExtremaCC::IsValidParameterTolerance(0.0));
  EXPECT_TRUE(ExtremaCS::IsValidParameterTolerance(0.0));
  EXPECT_TRUE(ExtremaSS::IsValidParameterTolerance(0.0));
  EXPECT_FALSE(ExtremaPC2d::IsValidTolerance(0.0));
  EXPECT_FALSE(ExtremaPS::IsValidTolerance(0.0));
  EXPECT_FALSE(ExtremaCC::IsValidTolerance(0.0));
  EXPECT_FALSE(ExtremaCS::IsValidTolerance(0.0));
  EXPECT_FALSE(ExtremaSS::IsValidTolerance(0.0));
}

//==================================================================================================

TEST(Extrema_SolverTest, ParameterTolerance_AllPackages_ZeroIsAcceptedNegativeIsRejected)
{
  const occ::handle<Geom_Line>  aLine1  = new Geom_Line(gp::Origin(), gp::DX());
  const occ::handle<Geom_Line>  aLine2  = new Geom_Line(gp_Pnt(0.0, 3.0, 0.0), gp::DX());
  const occ::handle<Geom_Plane> aPlane1 = new Geom_Plane(gp_Ax3());
  const occ::handle<Geom_Plane> aPlane2 = new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 5.0), gp::DZ()));
  const occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(gp_Ax3(), 2.0);
  const GeomAdaptor_Curve                  aCurve(aLine2);
  const GeomAdaptor_Surface                aSurface(aPlane2);

  ExtremaPC_Solver aPointCurve(circle());
  ExtremaPS_Solver aPointSurface(aSphere);
  ExtremaCC_Solver aCurveCurve(aLine1, aLine2);
  ExtremaCS_Solver aCurveSurface(aCurve, aSurface);
  ExtremaSS_Solver aSurfaceSurface(aPlane1, aPlane2);
  const gp_Pnt     aPoint(3.0, 3.0, 1.0);

  ExtremaCC::Config aConfigCC;
  ExtremaCS::Config aConfigCS;
  ExtremaSS::Config aConfigSS;
  aConfigCC.ParameterTolerance = 0.0;
  aConfigCS.ParameterTolerance = 0.0;
  aConfigSS.ParameterTolerance = 0.0;
  aPointCurve.SetConfig(ExtremaPC::Config::FromTolerance(0.0));
  aPointSurface.SetConfig(ExtremaPS::Config::FromTolerances(0.0, 0.0));
  aCurveCurve.SetConfig(aConfigCC);
  aCurveSurface.SetConfig(aConfigCS);
  aSurfaceSurface.SetConfig(aConfigSS);
  EXPECT_NE(aPointCurve.Perform(aPoint, THE_TOL).Status, ExtremaPC::Status::InvalidInput);
  EXPECT_NE(aPointSurface.Perform(aPoint, THE_TOL).Status, ExtremaPS::Status::InvalidInput);
  EXPECT_NE(aCurveCurve.Perform(THE_TOL).Status, ExtremaCC::Status::InvalidInput);
  EXPECT_NE(aCurveSurface.Perform(THE_TOL).Status, ExtremaCS::Status::InvalidInput);
  EXPECT_NE(aSurfaceSurface.Perform(THE_TOL).Status, ExtremaSS::Status::InvalidInput);

  aConfigCC.ParameterTolerance = -1.0;
  aConfigCS.ParameterTolerance = -1.0;
  aConfigSS.ParameterTolerance = -1.0;
  aPointCurve.SetConfig(ExtremaPC::Config::FromTolerance(-1.0));
  aPointSurface.SetConfig(ExtremaPS::Config::FromTolerances(-1.0, 1.0));
  aCurveCurve.SetConfig(aConfigCC);
  aCurveSurface.SetConfig(aConfigCS);
  aSurfaceSurface.SetConfig(aConfigSS);
  EXPECT_EQ(aPointCurve.Perform(aPoint, THE_TOL).Status, ExtremaPC::Status::InvalidInput);
  EXPECT_EQ(aPointSurface.Perform(aPoint, THE_TOL).Status, ExtremaPS::Status::InvalidInput);
  EXPECT_EQ(aCurveCurve.Perform(THE_TOL).Status, ExtremaCC::Status::InvalidInput);
  EXPECT_EQ(aCurveSurface.Perform(THE_TOL).Status, ExtremaCS::Status::InvalidInput);
  EXPECT_EQ(aSurfaceSurface.Perform(THE_TOL).Status, ExtremaSS::Status::InvalidInput);
}

//==================================================================================================

TEST_F(Extrema_FactoryTest, RegisterFactory_SameFactoryTwice_IsUsedAfterReset)
{
  const occ::handle<ExtremaPC_Impl>    aShared  = ExtremaPC_Factory::CreateImpl();
  const occ::handle<ExtremaPC_Factory> aFactory = new SingleFactory(aShared);
  ExtremaPC_Factory::RegisterFactory(aFactory);
  ExtremaPC_Factory::ResetFactory();
  ExtremaPC_Factory::RegisterFactory(aFactory);

  EXPECT_EQ(ExtremaPC_Solver().Implementation(), aShared);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve_MovedObject_KeepsCurve)
{
  ExtremaPC_Solver aSource(circle());
  ExtremaPC_Solver aTarget(std::move(aSource));
  EXPECT_EQ(aTarget.Perform(gp_Pnt(5.0, 0.0, 0.0), THE_TOL).NbExt(), 2u);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve2d_Circle_FindsNearest)
{
  const occ::handle<Geom2d_Circle> aCircle = new Geom2d_Circle(gp_Ax2d(), 2.0);
  ExtremaPC2d_Solver               anExtrema(aCircle);
  const ExtremaPC2d::Result&       aResult =
    anExtrema.Perform(gp_Pnt2d(5.0, 0.0), THE_TOL, ExtremaPC2d::SearchMode::Min);
  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(aResult[0].SquareDistance, 9.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointSurface_Sphere_FindsNearest)
{
  const occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(gp_Ax3(), 2.0);
  ExtremaPS_Solver                         anExtrema(aSphere);
  const ExtremaPS::Result&                 aResult =
    anExtrema.Perform(gp_Pnt(3.0, 3.0, 1.0), THE_TOL, ExtremaPS::SearchMode::Nearest);
  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(std::sqrt(aResult[0].SquareDistance), std::sqrt(19.0) - 2.0, 1.0e-6);
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveCurve_ParallelLines_ReportsConstantDistance)
{
  const occ::handle<Geom_Line> aLine1 = new Geom_Line(gp::Origin(), gp::DX());
  const occ::handle<Geom_Line> aLine2 = new Geom_Line(gp_Pnt(0.0, 3.0, 0.0), gp::DX());
  ExtremaCC_Solver             anExtrema(aLine1, aLine2);
  const ExtremaCC::Result&     aResult = anExtrema.Perform(THE_TOL);
  ASSERT_EQ(aResult.Status, ExtremaCC::Status::InfiniteSolutions);
  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_TRUE(aResult[0].IsConstant);
  EXPECT_NEAR(aResult[0].SquareDistance, 9.0, THE_TOL);
  EXPECT_NEAR(aResult[0].Point1.SquareDistance(aResult[0].Point2), 9.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveSurface_LineParallelToPlane_ReportsConstantDistance)
{
  const occ::handle<Geom_Line>  aLine  = new Geom_Line(gp_Pnt(0.0, 0.0, 2.0), gp::DX());
  const occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Ax3());
  const GeomAdaptor_Curve       aCurve(aLine);
  const GeomAdaptor_Surface     aSurface(aPlane);
  ExtremaCS_Solver              anExtrema(aCurve, aSurface);
  const ExtremaCS::Result&      aResult = anExtrema.Perform(THE_TOL);
  ASSERT_EQ(aResult.Status, ExtremaCS::Status::InfiniteSolutions);
  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(aResult[0].SquareDistance, 4.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, SurfaceSurface_TwoSpheres_FindsDistance)
{
  const occ::handle<Geom_SphericalSurface> aSphere1 = new Geom_SphericalSurface(gp_Ax3(), 1.0);
  const occ::handle<Geom_SphericalSurface> aSphere2 =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(10.0, 0.0, 0.0), gp::DZ()), 2.0);
  ExtremaSS_Solver         anExtrema(aSphere1, aSphere2);
  const ExtremaSS::Result& aResult = anExtrema.Perform(THE_TOL, ExtremaSS::SearchMode::Nearest);
  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(std::sqrt(aResult[0].SquareDistance), 7.0, 1.0e-6);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointSurface_Sphere_ModesSeparateMinimumAndMaximum)
{
  const occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(gp_Ax3(), 2.0);
  ExtremaPS_Solver                         anExtrema(aSphere);
  const gp_Pnt                             aPoint(3.0, 3.0, 1.0);

  const ExtremaPS::Result& aMin = anExtrema.Perform(aPoint, THE_TOL, ExtremaPS::SearchMode::Min);
  ASSERT_EQ(aMin.NbExt(), 1u);
  EXPECT_TRUE(aMin[0].IsMinimum);
  EXPECT_FALSE(aMin[0].IsMaximum);
  EXPECT_NEAR(std::sqrt(aMin[0].SquareDistance), std::sqrt(19.0) - 2.0, 1.0e-6);

  const ExtremaPS::Result& aMax = anExtrema.Perform(aPoint, THE_TOL, ExtremaPS::SearchMode::Max);
  ASSERT_EQ(aMax.NbExt(), 1u);
  EXPECT_TRUE(aMax[0].IsMaximum);
  EXPECT_FALSE(aMax[0].IsMinimum);
  EXPECT_NEAR(std::sqrt(aMax[0].SquareDistance), std::sqrt(19.0) + 2.0, 1.0e-6);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve_ArcFacingAway_HasNoNearestMinimum)
{
  const GeomAdaptor_Curve aCurve(circle(), -0.5, 0.5);
  ExtremaPC_Solver        anExtrema(aCurve);
  const gp_Pnt            aPoint(-5.0, 0.0, 0.0);

  EXPECT_EQ(anExtrema.Perform(aPoint, THE_TOL, ExtremaPC::SearchMode::Nearest).NbExt(), 0u);
  const ExtremaPC::Result& aMax = anExtrema.Perform(aPoint, THE_TOL, ExtremaPC::SearchMode::Max);
  ASSERT_EQ(aMax.NbExt(), 1u);
  EXPECT_TRUE(aMax[0].IsMaximum);
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveCurve_TwoCircles_ModesSeparateMinimumAndMaximum)
{
  const occ::handle<Geom_Circle> aCircle =
    new Geom_Circle(gp_Ax2(gp_Pnt(10.0, 0.0, 0.0), gp::DZ()), 1.0);
  ExtremaCC_Solver anExtrema(circle(), aCircle);
  EXPECT_EQ(anExtrema.Perform(THE_TOL).NbExt(), 4u);

  const ExtremaCC::Result& aMin = anExtrema.Perform(THE_TOL, ExtremaCC::SearchMode::Min);
  ASSERT_EQ(aMin.NbExt(), 1u);
  EXPECT_TRUE(aMin[0].IsMinimum);
  EXPECT_NEAR(aMin[0].SquareDistance, 49.0, 1.0e-6);

  const ExtremaCC::Result& aMax = anExtrema.Perform(THE_TOL, ExtremaCC::SearchMode::Max);
  ASSERT_EQ(aMax.NbExt(), 1u);
  EXPECT_TRUE(aMax[0].IsMaximum);
  EXPECT_NEAR(aMax[0].SquareDistance, 169.0, 1.0e-6);
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveSurface_Modes_ReturnOnlyRequestedKind)
{
  const occ::handle<Geom_Circle> aCircle =
    new Geom_Circle(gp_Ax2(gp_Pnt(10.0, 0.0, 0.0), gp::DZ()), 2.0);
  const occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(gp_Ax3(), 1.0);
  const GeomAdaptor_Curve                  aCurve(aCircle);
  const GeomAdaptor_Surface                aSurface(aSphere);
  ExtremaCS_Solver                         anExtrema(aCurve, aSurface);

  const ExtremaCS::Result& aMin = anExtrema.Perform(THE_TOL, ExtremaCS::SearchMode::Min);
  ASSERT_GE(aMin.NbExt(), 1u);
  for (size_t anIndex = 0; anIndex < aMin.NbExt(); ++anIndex)
  {
    EXPECT_TRUE(aMin[anIndex].IsMinimum);
    EXPECT_NEAR(aMin[anIndex].SquareDistance, 49.0, 1.0e-6);
  }

  const ExtremaCS::Result& aMax = anExtrema.Perform(THE_TOL, ExtremaCS::SearchMode::Max);
  for (size_t anIndex = 0; anIndex < aMax.NbExt(); ++anIndex)
  {
    EXPECT_TRUE(aMax[anIndex].IsMaximum);
    EXPECT_NEAR(aMax[anIndex].SquareDistance, 169.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(Extrema_SolverTest, SurfaceSurface_Modes_ReturnOnlyRequestedKind)
{
  const occ::handle<Geom_SphericalSurface> aSphere1 = new Geom_SphericalSurface(gp_Ax3(), 1.0);
  const occ::handle<Geom_SphericalSurface> aSphere2 =
    new Geom_SphericalSurface(gp_Ax3(gp_Pnt(10.0, 0.0, 0.0), gp::DZ()), 2.0);
  ExtremaSS_Solver anExtrema(aSphere1, aSphere2);

  const ExtremaSS::Result& aMin = anExtrema.Perform(THE_TOL, ExtremaSS::SearchMode::Min);
  ASSERT_GE(aMin.NbExt(), 1u);
  for (size_t anIndex = 0; anIndex < aMin.NbExt(); ++anIndex)
  {
    EXPECT_TRUE(aMin[anIndex].IsMinimum);
    EXPECT_NEAR(aMin[anIndex].SquareDistance, 49.0, 1.0e-6);
  }

  const ExtremaSS::Result& aMax = anExtrema.Perform(THE_TOL, ExtremaSS::SearchMode::Max);
  for (size_t anIndex = 0; anIndex < aMax.NbExt(); ++anIndex)
  {
    EXPECT_TRUE(aMax[anIndex].IsMaximum);
    EXPECT_NEAR(aMax[anIndex].SquareDistance, 169.0, 1.0e-6);
  }
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveCurve_ParallelLinesInAllModes_KeepsDistance)
{
  const occ::handle<Geom_Line> aLine1 = new Geom_Line(gp::Origin(), gp::DX());
  const occ::handle<Geom_Line> aLine2 = new Geom_Line(gp_Pnt(0.0, 3.0, 0.0), gp::DX());
  ExtremaCC_Solver             anExtrema(aLine1, aLine2);
  const ExtremaCC::Result&     aResult = anExtrema.Perform(THE_TOL, ExtremaCC::SearchMode::Max);
  ASSERT_EQ(aResult.Status, ExtremaCC::Status::InfiniteSolutions);
  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(*aResult.MinSquareDistance(), 9.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveSurface_LongLineOverSmallPatch_KeepsDistance)
{
  const occ::handle<Geom_Line>  aLine  = new Geom_Line(gp_Pnt(0.0, 0.0, 2.0), gp::DX());
  const occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Ax3());
  const GeomAdaptor_Curve       aCurve(aLine, -1000.0, 1000.0);
  const GeomAdaptor_Surface     aSurface(aPlane, 10.3, 10.9, -1.0, 1.0);
  ExtremaCS_Solver              anExtrema(aCurve, aSurface);
  const ExtremaCS::Result&      aResult = anExtrema.Perform(THE_TOL, ExtremaCS::SearchMode::Max);
  ASSERT_GE(aResult.NbExt(), 1u);
  EXPECT_NEAR(*aResult.MinSquareDistance(), 4.0, THE_TOL);
  EXPECT_GE(aResult[0].ParameterOnSurfaceU, 10.3 - THE_TOL);
  EXPECT_LE(aResult[0].ParameterOnSurfaceU, 10.9 + THE_TOL);
}

//==================================================================================================

TEST(ExtremaCS_DefaultImplTest, ParallelGeometryWithoutPairInRanges_StaysInfinite)
{
  const occ::handle<Geom_Line>  aLine  = new Geom_Line(gp_Pnt(0.0, 0.0, 2.0), gp::DX());
  const occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Ax3());
  const GeomAdaptor_Curve       aCurve(aLine, 0.0, 1.0);
  const GeomAdaptor_Surface     aSurface(aPlane, 10.3, 10.9, -1.0, 1.0);
  ExtremaCS_DefaultImpl         anExtrema;
  anExtrema.Initialize(aCurve, aSurface);

  const ExtremaCS::Result& aResult = anExtrema.Perform(THE_TOL, ExtremaCS::SearchMode::MinMax);

  EXPECT_EQ(aResult.Status, ExtremaCS::Status::InfiniteSolutions);
  EXPECT_EQ(aResult.NbExt(), 0u);
}

//==================================================================================================

TEST(Extrema_SolverTest, SurfaceSurface_PartlyOverlappingPlanes_KeepsDistance)
{
  const occ::handle<Geom_Plane> aPlane1 = new Geom_Plane(gp_Ax3());
  const occ::handle<Geom_Plane> aPlane2 =
    new Geom_Plane(gp_Ax3(gp_Pnt(0.0, 0.0, 3.0), gp::DZ(), gp::DX()));
  const GeomAdaptor_Surface aSurface1(aPlane1, 0.0, 10.0, 0.0, 10.0);
  const GeomAdaptor_Surface aSurface2(aPlane2, 9.7, 12.0, 9.7, 12.0);
  ExtremaSS_Solver          anExtrema(aSurface1, aSurface2);
  const ExtremaSS::Result&  aResult = anExtrema.Perform(THE_TOL, ExtremaSS::SearchMode::Max);
  ASSERT_GE(aResult.NbExt(), 1u);
  EXPECT_NEAR(*aResult.MinSquareDistance(), 9.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, Initialize_NullHandle_RemovesGeometry)
{
  ExtremaPC_Solver anExtrema(circle());
  anExtrema.Initialize(occ::handle<Geom_Curve>());
  EXPECT_FALSE(anExtrema.IsInitialized());
  EXPECT_EQ(anExtrema.Perform(gp::Origin(), THE_TOL).Status, ExtremaPC::Status::NotDone);

  const occ::handle<Geom_SphericalSurface> aSphere = new Geom_SphericalSurface(gp_Ax3(), 2.0);
  ExtremaPS_Solver                         aSurfaceExtrema(aSphere);
  aSurfaceExtrema.Initialize(occ::handle<Geom_Surface>());
  EXPECT_FALSE(aSurfaceExtrema.IsInitialized());
  EXPECT_EQ(aSurfaceExtrema.Perform(gp::Origin(), THE_TOL).Status, ExtremaPS::Status::NotDone);

  ExtremaCC_Solver aCurveExtrema(circle(), circle());
  aCurveExtrema.Initialize(circle(), occ::handle<Geom_Curve>());
  EXPECT_FALSE(aCurveExtrema.IsInitialized());
}

//==================================================================================================

TEST(Extrema_SolverTest, Initialize_AdaptorWithoutShallowCopy_Throws)
{
  const CurveWithoutCopy aCurve;
  ExtremaPC_Solver       anExtrema;
  EXPECT_THROW(anExtrema.Initialize(aCurve), Standard_NotImplemented);
}

//==================================================================================================

TEST(Extrema_SolverTest, SurfaceSurface_Intersection_EveryPointIsMinimum)
{
  // Smooth and piecewise flat surfaces with same poles cross along curves.
  NCollection_Array2<gp_Pnt> aPoles(1, 5, 1, 5);
  for (int aRow = 1; aRow <= 5; ++aRow)
  {
    for (int aCol = 1; aCol <= 5; ++aCol)
    {
      aPoles(aRow, aCol) = gp_Pnt(aRow - 3.0, aCol - 3.0, (aRow + aCol) % 2 != 0 ? 0.8 : -0.4);
    }
  }
  const auto aSurface = [&aPoles](const int theDegree) {
    NCollection_Array1<double> aKnots(1, 6 - theDegree);
    NCollection_Array1<int>    aMults(1, 6 - theDegree);
    for (int anIndex = 1; anIndex <= 6 - theDegree; ++anIndex)
    {
      aKnots(anIndex) = anIndex - 1.0;
      aMults(anIndex) = anIndex == 1 || anIndex == 6 - theDegree ? theDegree + 1 : 1;
    }
    return occ::handle<Geom_Surface>(
      new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, theDegree, theDegree));
  };

  ExtremaSS_Solver         anExtrema(aSurface(2), aSurface(1));
  const ExtremaSS::Result& aResult      = anExtrema.Perform(THE_TOL);
  size_t                   aNbCrossings = 0;
  for (size_t anIndex = 0; anIndex < aResult.NbExt(); ++anIndex)
  {
    if (aResult[anIndex].SquareDistance <= Precision::SquareConfusion())
    {
      ++aNbCrossings;
      EXPECT_TRUE(aResult[anIndex].IsMinimum) << "solution " << anIndex;
      EXPECT_FALSE(aResult[anIndex].IsMaximum) << "solution " << anIndex;
    }
  }
  EXPECT_GT(aNbCrossings, 0u);
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveSurface_Handles_UseDefaultToleranceAndCanBeCleared)
{
  const occ::handle<Geom_Line>  aLine  = new Geom_Line(gp_Pnt(0.0, 0.0, 2.0), gp::DX());
  const occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Ax3());
  ExtremaCS_Solver              anExtrema(aLine, aPlane);
  EXPECT_TRUE(anExtrema.IsInitialized());

  anExtrema.Initialize(aLine, occ::handle<Geom_Surface>());
  EXPECT_FALSE(anExtrema.IsInitialized());
  EXPECT_EQ(anExtrema.Perform().Status, ExtremaCS::Status::NotDone);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve_DefaultTolerance_FindsNearest)
{
  const ExtremaPC_Solver      anExtrema(circle());
  const ExtremaPC::Result&    aResult   = anExtrema.Perform(gp_Pnt(3.0, 0.0, 0.0));
  const std::optional<double> aDistance = aResult.MinSquareDistance();
  ASSERT_TRUE(aDistance.has_value());
  EXPECT_NEAR(*aDistance, 1.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointSurface_OutsideSplinePatch_FindsBoundaryPoint)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  for (int i = 1; i <= 2; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      aPoles(i, j) = gp_Pnt(i - 1.0, j - 1.0, 0.0);
    }
  }
  NCollection_Array1<double> aKnots(1, 2);
  NCollection_Array1<int>    aMults(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aMults.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 1, 1);

  ExtremaPS_Solver         aSolver(aSurface);
  const gp_Pnt             aPoint(2.0, 0.5, 1.0);
  const ExtremaPS::Result& aResult = aSolver.Perform(aPoint);
  ASSERT_TRUE(aResult.MinIndex().has_value());
  EXPECT_NEAR(aResult[*aResult.MinIndex()].SquareDistance, 2.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointSurfaceLocal_OutsideSplinePatch_FindsBoundaryPoint)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  for (int i = 1; i <= 2; ++i)
  {
    for (int j = 1; j <= 2; ++j)
    {
      aPoles(i, j) = gp_Pnt(i - 1.0, j - 1.0, 0.0);
    }
  }
  NCollection_Array1<double> aKnots(1, 2);
  NCollection_Array1<int>    aMults(1, 2);
  aKnots(1) = 0.0;
  aKnots(2) = 1.0;
  aMults.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 1, 1);

  ExtremaPS_Solver                               aSolver(aSurface);
  const std::optional<ExtremaPS::ExtremumResult> anExtremum =
    aSolver.PerformLocal(gp_Pnt(2.0, 0.5, 1.0), 0.8, 0.5, Precision::Confusion());
  ASSERT_TRUE(anExtremum.has_value());
  EXPECT_NEAR(anExtremum->SquareDistance, 2.0, THE_TOL);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurveLocal_StartNearMaximum_ReturnsExtremum)
{
  ExtremaPC_Solver                               aSolver(circle());
  const std::optional<ExtremaPC::ExtremumResult> anExtremum =
    aSolver.PerformLocal(gp_Pnt(3.0, 0.0, 0.0), 3.0, Precision::Confusion());
  ASSERT_TRUE(anExtremum.has_value());
}

//==================================================================================================

TEST(Extrema_DefaultImplTest, CurveSurfaceSampledSearch_NewCurve_FindsIntersection)
{
  const occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax3(gp::Origin(), gp::DZ()), 2.0);
  const GeomAdaptor_Surface aSurface(aSphere);
  const GeomAdaptor_Curve   aCurve1(new Geom_Line(gp_Pnt(0.5, 0.5, 0.0), gp::DZ()), 0.0, 4.0);
  const GeomAdaptor_Curve   aCurve2(new Geom_Line(gp_Pnt(-0.5, 0.5, 0.0), gp::DZ()), 0.0, 4.0);
  const ExtremaCS::Domain3D aDomain{{0.0, 4.0}, {0.0, 2.0 * M_PI}, {0.0, 0.5 * M_PI}};

  ExtremaCS_DefaultImpl anImpl;
  ExtremaCS::Config     aConfig;
  aConfig.IsSampledSearch = true;
  anImpl.SetConfig(aConfig);
  anImpl.Initialize(aCurve1, aSurface, aDomain);
  for (const GeomAdaptor_Curve* aCurve : {&aCurve1, &aCurve2})
  {
    anImpl.SetCurve(*aCurve);
    anImpl.SetDomain(aDomain);
    const ExtremaCS::Result& aResult =
      anImpl.Perform(Precision::Confusion(), ExtremaCS::SearchMode::MinMax);
    const std::optional<size_t> aNearest = aResult.MinIndex();
    ASSERT_TRUE(aNearest.has_value());
    EXPECT_NEAR(aResult[*aNearest].SquareDistance, 0.0, 1.e-12);
  }
}

//==================================================================================================

TEST(Extrema_DefaultImplTest, MinimumSearchMode_Surfaces_KeepsAllOnElementary)
{
  const GeomAdaptor_Surface aPlane(new Geom_Plane(gp::XOY()));
  EXPECT_EQ(ExtremaPS::MinimumSearchMode(aPlane), ExtremaPS::SearchMode::MinMax);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve_Bezier_FindsApex)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2) = gp_Pnt(1.0, 1.0, 0.0);
  aPoles(3) = gp_Pnt(2.0, 0.0, 0.0);

  const occ::handle<Geom_BezierCurve> aCurve = new Geom_BezierCurve(aPoles);
  ExtremaPC_Solver                    anExtrema(aCurve);
  const ExtremaPC::Result&            aResult =
    anExtrema.Perform(gp_Pnt(1.0, 2.0, 0.0), THE_TOL, ExtremaPC::SearchMode::Min);

  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(aResult[0].Parameter, 0.5, 1.0e-6);
  EXPECT_NEAR(aResult[0].SquareDistance, 2.25, 1.0e-6);
}

//==================================================================================================

TEST(Extrema_SolverTest, PointCurve2d_Bezier_FindsApex)
{
  NCollection_Array1<gp_Pnt2d> aPoles(1, 3);
  aPoles(1) = gp_Pnt2d(0.0, 0.0);
  aPoles(2) = gp_Pnt2d(1.0, 1.0);
  aPoles(3) = gp_Pnt2d(2.0, 0.0);

  const occ::handle<Geom2d_BezierCurve> aCurve = new Geom2d_BezierCurve(aPoles);
  ExtremaPC2d_Solver                    anExtrema(aCurve);
  const ExtremaPC2d::Result&            aResult =
    anExtrema.Perform(gp_Pnt2d(1.0, 2.0), THE_TOL, ExtremaPC2d::SearchMode::Min);

  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(aResult[0].Parameter, 0.5, 1.0e-6);
  EXPECT_NEAR(aResult[0].SquareDistance, 2.25, 1.0e-6);
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveCurve_FacingBeziers_FindsApexDistance)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1)                                   = gp_Pnt(0.0, 0.0, 0.0);
  aPoles(2)                                   = gp_Pnt(1.0, 1.0, 0.0);
  aPoles(3)                                   = gp_Pnt(2.0, 0.0, 0.0);
  const occ::handle<Geom_BezierCurve> aLower  = new Geom_BezierCurve(aPoles);
  aPoles(1)                                   = gp_Pnt(0.0, 3.0, 0.0);
  aPoles(2)                                   = gp_Pnt(1.0, 2.0, 0.0);
  aPoles(3)                                   = gp_Pnt(2.0, 3.0, 0.0);
  const occ::handle<Geom_BezierCurve> anUpper = new Geom_BezierCurve(aPoles);

  ExtremaCC_Solver         anExtrema(aLower, anUpper);
  const ExtremaCC::Result& aResult = anExtrema.Perform(THE_TOL, ExtremaCC::SearchMode::Min);

  ASSERT_EQ(aResult.NbExt(), 1u);
  EXPECT_NEAR(aResult[0].SquareDistance, 4.0, 1.0e-6);
}

//==================================================================================================

TEST(Extrema_SolverTest, CurveSurface_BezierOverPlane_FindsLowestPoint)
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0.0, 0.0, 3.0);
  aPoles(2) = gp_Pnt(1.0, 0.0, 1.0);
  aPoles(3) = gp_Pnt(2.0, 0.0, 3.0);
  const GeomAdaptor_Curve   aCurve(new Geom_BezierCurve(aPoles));
  const GeomAdaptor_Surface aSurface(new Geom_Plane(gp_Ax3()), -5.0, 5.0, -5.0, 5.0);

  ExtremaCS_Solver         anExtrema(aCurve, aSurface);
  const ExtremaCS::Result& aResult = anExtrema.Perform(THE_TOL, ExtremaCS::SearchMode::Min);

  const std::optional<double> aDistance = aResult.MinSquareDistance();
  ASSERT_TRUE(aDistance.has_value());
  EXPECT_NEAR(*aDistance, 4.0, 1.0e-6);
}
