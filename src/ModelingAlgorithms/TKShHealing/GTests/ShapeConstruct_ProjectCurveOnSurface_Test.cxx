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

#include <gp_Vec.hxx>
#include <gp_XY.hxx>
#include <ShapeConstruct_ProjectCurveOnSurface.hxx>
#include <BSplCLib.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <gp_Ax3.hxx>
#include <Standard_Real.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <ShapeAnalysis_Surface.hxx>
#include <GC_MakeSegment.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom2d_Line.hxx>
#include <Geom_Line.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_BezierCurve.hxx>
#include <Geom_BezierSurface.hxx>
#include <GeomConvert.hxx>
#include <Geom_Circle.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <Geom_Surface.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <gp_Ax1.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_OffsetCurve.hxx>
#include <Geom_Plane.hxx>
#include <Geom_SphericalSurface.hxx>
#include <Geom_ToroidalSurface.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
#include <gp.hxx>
#include <gp_Ax2.hxx>
#include <gp_Circ.hxx>
#include <gp_Dir.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <Precision.hxx>
#include <ShapeExtend.hxx>
#include <Standard_DimensionMismatch.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <Standard_Integer.hxx>
#include <gp_Pnt2d.hxx>

#include <gtest/gtest.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <utility>

//==================================================================================================

TEST(ShapeConstruct_GlobalProjectionTest, NearbyEdgesOnOppositeFolds)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 4);
  for (int i = 1; i <= 2; ++i)
  {
    const double aX = i - 1;
    aPoles(i, 1)    = gp_Pnt(aX, 0.0, 0.0);
    aPoles(i, 2)    = gp_Pnt(aX, 0.8, 1.0);
    aPoles(i, 3)    = gp_Pnt(aX, -0.8, 1.0);
    aPoles(i, 4)    = gp_Pnt(aX, 0.005, 0.0);
  }
  const occ::handle<Geom_Surface>      aSurface = new Geom_BezierSurface(aPoles);
  ShapeConstruct_ProjectCurveOnSurface aProjector;
  aProjector.Init(aSurface, 0.01);
  // Both boundaries lie within the projection tolerance and have distinct UV branches.
  for (const double aV : {0.0, 1.0})
  {
    const occ::handle<Geom_Curve> aCurve = new Geom_TrimmedCurve(aSurface->VIso(aV), 0.25, 0.75);
    occ::handle<Geom2d_Curve>     aPCurve;
    ASSERT_TRUE(aProjector.Perform(aCurve, 0.25, 0.75, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    for (const double aU : {0.25, 0.5, 0.75})
    {
      const gp_Pnt2d aUV = aPCurve->EvalD0(aU);
      EXPECT_NEAR(aUV.X(), aU, Precision::PConfusion());
      EXPECT_NEAR(aUV.Y(), aV, Precision::PConfusion());
    }
  }
}

TEST(ShapeAnalysis_SurfaceTest, ConvergedHintAtSingularityKeepsParameters)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  aPoles.SetValue(1, 1, gp_Pnt(0.0, 0.0, 0.0));
  aPoles.SetValue(2, 1, gp_Pnt(0.0, 0.0, 0.0));
  aPoles.SetValue(1, 2, gp_Pnt(1.0, 0.0, 1.0));
  aPoles.SetValue(2, 2, gp_Pnt(0.0, 1.0, 1.0));
  NCollection_Array1<double> aKnots(1, 2);
  aKnots.SetValue(1, 0.0);
  aKnots.SetValue(2, 1.0);
  NCollection_Array1<int> aMultiplicities(1, 2);
  aMultiplicities.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMultiplicities, aMultiplicities, 1, 1);
  ShapeAnalysis_Surface anAnalysis(aSurface);
  for (const double aU : {0.0, 0.375, 1.0})
  {
    SCOPED_TRACE(aU);
    const gp_Pnt2d aHint(aU, 0.0);
    const gp_Pnt   aPoint  = aSurface->EvalD0(aHint.X(), aHint.Y());
    const gp_Pnt2d aResult = anAnalysis.NextValueOfUV(aHint, aPoint, Precision::Confusion());
    EXPECT_DOUBLE_EQ(aResult.X(), aHint.X());
    EXPECT_DOUBLE_EQ(aResult.Y(), aHint.Y());
    EXPECT_LE(aPoint.Distance(aSurface->EvalD0(aResult.X(), aResult.Y())), Precision::Confusion());
  }
  const double   aTolerance = Precision::Confusion();
  const gp_Pnt2d aHint(0.375, 0.0);
  const gp_Pnt   aClosePoint(0.0, 0.0, 0.5 * aTolerance);
  const gp_Pnt2d aCloseResult = anAnalysis.NextValueOfUV(aHint, aClosePoint, aTolerance);
  EXPECT_DOUBLE_EQ(aCloseResult.X(), aHint.X());
  EXPECT_DOUBLE_EQ(aCloseResult.Y(), aHint.Y());
  const gp_Pnt   aDistantPoint  = aSurface->EvalD0(aHint.X(), 0.25);
  const gp_Pnt2d aDistantResult = anAnalysis.NextValueOfUV(aHint, aDistantPoint, aTolerance);
  EXPECT_LE(aDistantPoint.Distance(aSurface->EvalD0(aDistantResult.X(), aDistantResult.Y())),
            aTolerance);
}

//==================================================================================================

TEST(ShapeAnalysis_SurfaceTest, ValueOfUV_NearlySingularParametrization_ReachesSurface)
{
  // A face surface from a STEP model. Its partial derivatives are nearly parallel near the
  // point, so a point search can stop far from the surface while its gradient is small.
  static const double THE_POLES[9][9][3] = {
    {{7.8270783919719999, -128.0964826121, -15385.33989777},
     {7.834599426274, -128.09170176469999, -13403.055030199999},
     {7.8401853258919996, -128.08540794410001, -11505.32092138},
     {7.843835842361, -128.07761764399999, -9692.4349867860001},
     {7.8455470346, -128.0682912069, -7962.8278853680004},
     {7.8453150963749998, -128.0574935429, -6318.0806905299996},
     {7.8431887250659997, -128.04512198469999, -4753.1135202969999},
     {7.8391156033279996, -128.0312601096, -3273.608753},
     {7.8331068995989996, -128.0158864942, -1878.3175521539999}},
    {{8.2045854017170008, -128.03815443299999, -7942.6012000399996},
     {8.2121063942059997, -128.0333735207, -5960.2623353230001},
     {8.2176918224340003, -128.02707731269999, -4062.560769918},
     {8.2213447008959992, -128.01929742850001, -2250.069844048},
     {8.2230505853350007, -128.0099580088, -520.48275331469995},
     {8.2228132532149996, -127.9991795216, 1123.334074908},
     {8.220689485087, -127.9868005183, 2688.73886722},
     {8.2166181307879995, -127.97293765409999, 4168.3853904549997},
     {8.2106096241939994, -127.95756394590001, 5563.7121896580002}},
    {{8.5329193903890008, -127.9412333539, -2628.4745298389998},
     {8.5404414267740005, -127.93645209020001, -646.05243387780001},
     {8.5460143950050007, -127.9301610836, 1251.621223074},
     {8.5497041098289994, -127.92237267119999, 3066.2187581859998},
     {8.5513455074380005, -127.9130566101, 4790.6990482780002},
     {8.5511675804540008, -127.9022504621, 6439.4257162450003},
     {8.5490092100409996, -127.8898977324, 8001.3915853449998},
     {8.544942552198, -127.8760269592, 9481.87759921},
     {8.5389372587930001, -127.8606508278, 10877.43365028}},
    {{8.8120715955950004, -127.80573527280001, 559.38906207593004},
     {8.819582796693, -127.8009484494, 2542.116852137},
     {8.8252033501990006, -127.79465444029999, 4439.0285258220001},
     {8.8287938592530004, -127.7868287486, 6247.7730656209997},
     {8.8305781492570006, -127.77760477210001, 7982.3009934499996},
     {8.830291199126, -127.76670551869999, 9622.4719871979996},
     {8.8281781320429999, -127.7543812082, 11189.08314932},
     {8.8240935535449996, -127.7405278797, 12666.524647349999},
     {8.8180874357550003, -127.72515083099999, 14062.331310289999}},
    {{9.0420494283830006, -127.6316367755, 1611.8743689959999},
     {9.049584485474, -127.6268771849, 3595.2262158019998},
     {9.0551371766760003, -127.6205453056, 5495.890349112},
     {9.058839235592, -127.6127869152, 7312.1365876110003},
     {9.0604707617720006, -127.6034336524, 9033.3354123339996},
     {9.0603200780359998, -127.5926457594, 10684.63260569},
     {9.0581493573480003, -127.58029350770001, 12243.58258941},
     {9.0540785408000009, -127.5664234899, 13725.34585009},
     {9.0480707947399992, -127.55105034180001, 15120.39697111}},
    {{9.2228845486520008, -127.418917693, 545.80157319726004},
     {9.2303836660840002, -127.41413467610001, 2528.342278914},
     {9.2359631086850005, -127.40790362369999, 4425.7366444279996},
     {9.2395774759859997, -127.40008853320001, 6235.5083420660003},
     {9.2413449904440004, -127.3907745532, 7967.2078788219997},
     {9.2410921680359994, -127.3799491898, 9610.1341530110003},
     {9.2389585951860003, -127.3675945432, 11175.485230599999},
     {9.2348842837680003, -127.3537389792, 12653.120737470001},
     {9.228878349675, -127.33836307830001, 14048.947714989999}},
    {{9.3545016153670009, -127.1676550346, -2655.3058255430001},
     {9.3620142476110004, -127.1628919835, -672.66538871889998},
     {9.3675911232030007, -127.1566000048, 1225.1294046840001},
     {9.3712239607549996, -127.14881395170001, 3038.3575156329998},
     {9.3729596671959996, -127.1394962804, 4765.1295065719996},
     {9.3727414278900003, -127.1286587263, 6412.012793975},
     {9.3705999949629994, -127.1163164625, 7974.7218061069998},
     {9.3665199080419992, -127.1024558308, 9455.1205411379997},
     {9.3605119387899993, -127.0870816398, 10850.66862248}},
    {{9.4369679555359998, -126.8777769292, -7982.8625757359996},
     {9.4444766033610001, -126.87301054389999, -6000.4604098990003},
     {9.4500495591250004, -126.8667318207, -4102.6211831330002},
     {9.4537000068089991, -126.85893791709999, -2290.5297494619999},
     {9.4554054790080002, -126.8496248144, -560.31513373209998},
     {9.4552156419010007, -126.8387816306, 1083.051618596},
     {9.4530581629619999, -126.8264435622, 2648.6230771989999},
     {9.448979551891, -126.8125832149, 4128.2207717990004},
     {9.4429741266560008, -126.79720826729999, 5523.5676851790004}},
    {{9.4702579818559993, -126.54930987580001, -15439.01609331},
     {9.4777663939860002, -126.54454391509999, -13456.667053089999},
     {9.4833408082670001, -126.538264783, -11558.84223728},
     {9.4869892329039995, -126.5304698817, -9746.1242195790001},
     {9.4886992748159997, -126.52115662769999, -8016.2118886620001},
     {9.48850282133, -126.51031696619999, -6371.673358383},
     {9.4863468854989996, -126.4979773613, -4806.6242080749998},
     {9.4822699727110002, -126.4841170789, -3327.1423145499998},
     {9.4762646645459991, -126.4687423498, -1931.824451342}}};
  NCollection_Array2<gp_Pnt> aPoles(1, 9, 1, 9);
  for (int i = 0; i < 9; ++i)
  {
    for (int j = 0; j < 9; ++j)
    {
      aPoles.SetValue(i + 1,
                      j + 1,
                      gp_Pnt(THE_POLES[i][j][0], THE_POLES[i][j][1], THE_POLES[i][j][2]));
    }
  }
  NCollection_Array1<double> aUKnots(1, 2), aVKnots(1, 2);
  aUKnots.SetValue(1, -1.1275551204550001);
  aUKnots.SetValue(2, 1.1295836781299999);
  aVKnots.SetValue(1, -0.15830510817499999);
  aVKnots.SetValue(2, 0.28843617358899998);
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(9);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aMults, aMults, 8, 8);
  ShapeAnalysis_Surface anAnalysis(aSurface);

  // The point lies on the surface; the precision is the projection precision of the model.
  const gp_Pnt   aPoint(7.9676893987749828, -128.00000237223793, -5.0000679334767861);
  const gp_Pnt2d aResult = anAnalysis.ValueOfUV(aPoint, 0.1);
  const double   aGap    = aPoint.Distance(aSurface->EvalD0(aResult.X(), aResult.Y()));
  EXPECT_LT(aGap, 1.0e-6);
  EXPECT_NEAR(anAnalysis.Gap(), aGap, Precision::Confusion());
  EXPECT_LT(aResult.Distance(gp_Pnt2d(-1.0272295, 0.2625309)), 1.0e-3);
}

//==================================================================================================

TEST(ShapeAnalysis_SurfaceTest, NextValueOfUV_PointsNearJoinsAndBoundary_MatchesGlobalSearch)
{
  constexpr int              aNbSpans   = 12;
  constexpr double           aStepAngle = M_PI / 6.0;
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, aNbSpans + 1);
  NCollection_Array1<double> aUKnots(1, 2), aVKnots(1, aNbSpans + 1);
  NCollection_Array1<int>    aUMults(1, 2), aVMults(1, aNbSpans + 1);
  for (int i = 1; i <= aNbSpans + 1; ++i)
  {
    const double anAngle = (i - 1) * aStepAngle;
    const double aHeight = 0.25 * (i - 1);
    aPoles(1, i)         = gp_Pnt(5.0 * std::cos(anAngle), 5.0 * std::sin(anAngle), aHeight);
    aPoles(2, i)         = gp_Pnt(6.5 * std::cos(anAngle), 6.5 * std::sin(anAngle), aHeight + 0.7);
    aVKnots(i)           = i - 1;
  }
  aUKnots(1) = 0.0;
  aUKnots(2) = 1.0;
  aUMults.Init(2);
  aVMults.Init(1);
  aVMults(1) = aVMults(aNbSpans + 1) = 2;
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1);

  constexpr double aPrecision = 1.0e-5;
  constexpr double aMaxGap    = 0.1;
  for (const double aU : {-0.02, 0.0, 0.4, 1.0, 1.02})
  {
    for (const double anOffset : {-0.03, 0.0, 0.03})
    {
      SCOPED_TRACE(aU);
      SCOPED_TRACE(anOffset);
      ShapeAnalysis_Surface aLocal(aSurface);
      ShapeAnalysis_Surface aGlobal(aSurface);
      gp_Pnt2d              aHint(std::clamp(aU, 0.0, 1.0), 0.45);
      for (double aV = 0.5; aV < aNbSpans - 0.5; aV += 0.0625)
      {
        gp_Pnt aPoint;
        gp_Vec aDU, aDV;
        aSurface->D1(aU, aV, aPoint, aDU, aDV);
        aPoint.Translate(anOffset * aDU.Crossed(aDV).Normalized());
        aHint = aLocal.NextValueOfUV(aHint, aPoint, aPrecision, aMaxGap);
        aGlobal.ValueOfUV(aPoint, aPrecision);
        EXPECT_NEAR(aPoint.Distance(aSurface->Value(aHint.X(), aHint.Y())),
                    aGlobal.Gap(),
                    aPrecision)
          << "V=" << aV;
      }
    }
  }
}

//==================================================================================================

TEST(ShapeAnalysis_SurfaceTest, ProjectSamplesAtSingularEnds)
{
  const occ::handle<Geom_Surface> aSphere = new Geom_SphericalSurface(gp_Ax3(), 1.0);
  ShapeAnalysis_Surface           anAnalysis(aSphere);
  const double                    aPoleV = M_PI / 2.0;
  NCollection_Array1<gp_Pnt>      aPoints(-2, 1);
  NCollection_Array1<gp_Pnt2d>    aUV(5, 8);
  for (size_t i = 0; i < aUV.Size(); ++i)
  {
    const double aV = (i == 0 || i == 3) ? aPoleV : 0.0;
    aUV.ChangeAt(i).SetCoord(static_cast<double>(i), aV);
    aPoints.ChangeAt(i) = aSphere->EvalD0(aUV.At(i).X(), aV);
  }
  ASSERT_TRUE(anAnalysis.ProjectDegenerated(aPoints, aUV, Precision::Confusion(), true));
  EXPECT_DOUBLE_EQ(aUV.First().X(), 1.0);
  EXPECT_DOUBLE_EQ(aUV.Last().X(), 3.0);
  ASSERT_TRUE(anAnalysis.ProjectDegenerated(aPoints, aUV, Precision::Confusion(), false));
  EXPECT_DOUBLE_EQ(aUV.Last().X(), 2.0);
  EXPECT_DOUBLE_EQ(aUV.Last().Y(), aPoleV);

  aPoints.Init(aPoints.First());
  aUV.Init(gp_Pnt2d(0.0, aPoleV));
  aUV.ChangeLast().SetX(3.0);
  ASSERT_TRUE(anAnalysis.ProjectDegenerated(aPoints, aUV, Precision::Confusion(), false));
  EXPECT_DOUBLE_EQ(aUV.At(1).X(), 1.0);
  EXPECT_DOUBLE_EQ(aUV.At(2).X(), 2.0);

  NCollection_Array1<gp_Pnt>   anEmpty;
  NCollection_Array1<gp_Pnt2d> anEmptyUV;
  EXPECT_FALSE(anAnalysis.ProjectDegenerated(anEmpty, anEmptyUV, Precision::Confusion(), true));
  EXPECT_THROW(anAnalysis.ProjectDegenerated(aPoints, anEmptyUV, Precision::Confusion(), true),
               Standard_DimensionMismatch);
}

//==================================================================================================

TEST(ShapeConstruct_ProjectCurveOnSurfaceBoundaryTest, InterpolationKeepsEndParameters)
{
  class Projector : public ShapeConstruct_ProjectCurveOnSurface
  {
  public:
    using ShapeConstruct_ProjectCurveOnSurface::interpolatePCurve;
  };

  Projector aProjector;
  aProjector.Init(new Geom_Plane(gp_Ax3()), Precision::Confusion());
  NCollection_Array1<gp_Pnt2d> aPoints(5, 9);
  NCollection_Array1<double>   aParams(-3, 1);
  for (size_t i = 0; i < aParams.Size(); ++i)
  {
    aParams.ChangeAt(i) = static_cast<double>(i);
  }
  aPoints.ChangeAt(0) = gp_Pnt2d(0.0, 0.0);
  aPoints.ChangeAt(1) = aPoints.At(0);
  aPoints.ChangeAt(2) = gp_Pnt2d(1.0, 0.0);
  aPoints.ChangeAt(3) = gp_Pnt2d(2.0, 1.0);
  aPoints.ChangeAt(4) = aPoints.At(3);
  const occ::handle<Geom2d_BSplineCurve> aCurve =
    aProjector.interpolatePCurve(aPoints, aParams, 0.0);
  ASSERT_FALSE(aCurve.IsNull());
  EXPECT_DOUBLE_EQ(aCurve->FirstParameter(), aParams.First());
  EXPECT_DOUBLE_EQ(aCurve->LastParameter(), aParams.Last());
  EXPECT_LE(aCurve->EvalD0(2.0).Distance(aPoints.At(2)), Precision::PConfusion());
  EXPECT_LE(aCurve->EndPoint().Distance(aPoints.Last()), Precision::PConfusion());

  aPoints.Init(gp_Pnt2d(1.0, 2.0));
  const occ::handle<Geom2d_BSplineCurve> aCollapsed =
    aProjector.interpolatePCurve(aPoints, aParams, 0.0);
  ASSERT_FALSE(aCollapsed.IsNull());
  EXPECT_DOUBLE_EQ(aCollapsed->FirstParameter(), aParams.First());
  EXPECT_DOUBLE_EQ(aCollapsed->LastParameter(), aParams.Last());
  EXPECT_GT(aCollapsed->EndPoint().Distance(aCollapsed->StartPoint()), 0.0);
  EXPECT_DOUBLE_EQ(aPoints.Last().Y(), 2.0);
}

//=================================================================================================
// Test fixture for ShapeConstruct_ProjectCurveOnSurface
//=================================================================================================

class ShapeConstruct_ProjectCurveOnSurfaceTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    myProjector = new ShapeConstruct_ProjectCurveOnSurface();
    myTolerance = Precision::Confusion();
  }

  //! Helper to create a simple B-spline curve lying on Z=0 plane
  occ::handle<Geom_BSplineCurve> createPlanarBSpline()
  {
    NCollection_Array1<gp_Pnt> aPoles(1, 5);
    aPoles(1) = gp_Pnt(0, 0, 0);
    aPoles(2) = gp_Pnt(2, 3, 0);
    aPoles(3) = gp_Pnt(5, 4, 0);
    aPoles(4) = gp_Pnt(8, 2, 0);
    aPoles(5) = gp_Pnt(10, 0, 0);

    GeomAPI_PointsToBSpline aBuilder(aPoles);
    return aBuilder.Curve();
  }

  //! Helper to create a helical B-spline on a cylinder
  occ::handle<Geom_BSplineCurve> createHelicalBSpline(const double theRadius, const int theNbPoints)
  {
    NCollection_Array1<gp_Pnt> aPoles(1, theNbPoints);
    for (int i = 1; i <= theNbPoints; ++i)
    {
      const double anAngle = (i - 1) * M_PI / 4.0;
      const double aZ      = (i - 1) * 1.0;
      aPoles(i)            = gp_Pnt(theRadius * cos(anAngle), theRadius * sin(anAngle), aZ);
    }
    GeomAPI_PointsToBSpline aBuilder(aPoles);
    return aBuilder.Curve();
  }

  //! Verifies that pcurve correctly maps to 3D points on surface
  void verifyProjection(const occ::handle<Geom_Curve>&            theCurve,
                        const occ::handle<Geom2d_Curve>&          thePCurve,
                        const occ::handle<ShapeAnalysis_Surface>& theSurface,
                        const double                              theTolerance)
  {
    const double aFirst = theCurve->FirstParameter();
    const double aLast  = theCurve->LastParameter();

    for (double t = 0.0; t <= 1.0; t += 0.25)
    {
      const double aParam = aFirst + t * (aLast - aFirst);
      gp_Pnt       a3DPnt;
      theCurve->D0(aParam, a3DPnt);

      const gp_Pnt2d a2DPnt   = thePCurve->Value(aParam);
      gp_Pnt         aSurfPnt = theSurface->Value(a2DPnt);

      EXPECT_NEAR(a3DPnt.Distance(aSurfPnt), 0.0, theTolerance) << "Point mismatch at t=" << t;
    }
  }

  occ::handle<ShapeConstruct_ProjectCurveOnSurface> myProjector;
  double                                            myTolerance;
};

//=================================================================================================
// Basic projection tests - lines and circles on analytical surfaces
//=================================================================================================

// Test: Project diagonal line on horizontal plane, verify 2D coordinates match X,Y of 3D points
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, LineOnPlane_A1)
{
  occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<Geom_TrimmedCurve> aLine = GC_MakeSegment(gp_Pnt(0, 0, 0), gp_Pnt(10, 10, 0)).Value();

  occ::handle<ShapeAnalysis_Surface> aSAS = new ShapeAnalysis_Surface(aPlane);
  myProjector->Init(aSAS, myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const double              aFirst  = aLine->FirstParameter();
  const double              aLast   = aLine->LastParameter();
  const bool                aResult = myProjector->Perform(aLine, aFirst, aLast, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  // Verify start point maps to (0,0) and end point maps to (10,10)
  const gp_Pnt2d aStart = aPCurve->Value(aFirst);
  const gp_Pnt2d aEnd   = aPCurve->Value(aLast);
  EXPECT_NEAR(aStart.X(), 0.0, 0.01);
  EXPECT_NEAR(aStart.Y(), 0.0, 0.01);
  EXPECT_NEAR(aEnd.X(), 10.0, 0.01);
  EXPECT_NEAR(aEnd.Y(), 10.0, 0.01);
}

// Test: Project circle lying on cylinder surface, V-coordinate should be constant
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, CircleOnCylinder_A2)
{
  const double                         aRadius = 5.0;
  occ::handle<Geom_CylindricalSurface> aCylinder =
    new Geom_CylindricalSurface(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aRadius);

  // Circle at height Z=3 on the cylinder
  gp_Circ                  aCirc(gp_Ax2(gp_Pnt(0, 0, 3), gp_Dir(0, 0, 1)), aRadius);
  occ::handle<Geom_Circle> aCircle = new Geom_Circle(aCirc);

  myProjector->Init(new ShapeAnalysis_Surface(aCylinder), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aCircle, 0.0, 2.0 * M_PI, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  // On cylinder parametrization, V = Z, so circle at Z=3 should have V=3
  const gp_Pnt2d aMid = aPCurve->Value(M_PI);
  EXPECT_NEAR(aMid.Y(), 3.0, 0.01) << "V coordinate should be 3";
}

// Test: Project vertical line on cylinder (isoparametric case), U should be constant
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, IsoparametricLineOnCylinder_A3)
{
  const double                         aRadius = 5.0;
  occ::handle<Geom_CylindricalSurface> aCylinder =
    new Geom_CylindricalSurface(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aRadius);

  // Line along cylinder axis at X=radius, Y=0 (U=0 on cylinder)
  occ::handle<Geom_TrimmedCurve> aLine =
    GC_MakeSegment(gp_Pnt(aRadius, 0, 0), gp_Pnt(aRadius, 0, 10)).Value();

  occ::handle<ShapeAnalysis_Surface> aSAS = new ShapeAnalysis_Surface(aCylinder);
  myProjector->Init(aSAS, myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const double              aFirst  = aLine->FirstParameter();
  const double              aLast   = aLine->LastParameter();
  const bool                aResult = myProjector->Perform(aLine, aFirst, aLast, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  // U should be constant (isoparametric curve)
  const gp_Pnt2d aStart = aPCurve->Value(aFirst);
  const gp_Pnt2d aEnd   = aPCurve->Value(aLast);
  EXPECT_NEAR(aStart.X(), aEnd.X(), 0.01) << "U should be constant for isoparametric curve";
}

//=================================================================================================
// B-Spline curve projection tests
//=================================================================================================

// Test: Project planar B-spline on plane, endpoints should match original curve
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, BSplineOnPlane_B1)
{
  occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<Geom_BSplineCurve> aBSpline = createPlanarBSpline();
  ASSERT_FALSE(aBSpline.IsNull());

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aBSpline, aBSpline->FirstParameter(), aBSpline->LastParameter(), aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  // Verify endpoints
  const gp_Pnt2d aStart = aPCurve->Value(aBSpline->FirstParameter());
  const gp_Pnt2d aEnd   = aPCurve->Value(aBSpline->LastParameter());
  EXPECT_NEAR(aStart.X(), 0.0, 0.1);
  EXPECT_NEAR(aStart.Y(), 0.0, 0.1);
  EXPECT_NEAR(aEnd.X(), 10.0, 0.1);
  EXPECT_NEAR(aEnd.Y(), 0.0, 0.1);
}

// Test: Project helical B-spline on cylinder, verify all sample points lie on surface
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, HelicalBSplineOnCylinder_B2)
{
  const double                         aRadius = 5.0;
  occ::handle<Geom_CylindricalSurface> aCylinder =
    new Geom_CylindricalSurface(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aRadius);

  occ::handle<Geom_BSplineCurve> aBSpline = createHelicalBSpline(aRadius, 9);
  ASSERT_FALSE(aBSpline.IsNull());

  occ::handle<ShapeAnalysis_Surface> aSAS = new ShapeAnalysis_Surface(aCylinder);
  myProjector->Init(aSAS, myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aBSpline, aBSpline->FirstParameter(), aBSpline->LastParameter(), aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  verifyProjection(aBSpline, aPCurve, aSAS, 0.1);
}

// Test: Project high-degree B-spline with many control points
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, HighDegreeBSpline_B3)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));

  // Create B-spline with 50 control points (sinusoidal shape)
  const int                  aNbPoles = 50;
  NCollection_Array1<gp_Pnt> aPoles(1, aNbPoles);
  for (int i = 1; i <= aNbPoles; ++i)
  {
    const double aX = (i - 1) * 0.5;
    const double aY = 5.0 * sin(aX * M_PI / 10.0);
    aPoles(i)       = gp_Pnt(aX, aY, 0);
  }

  GeomAPI_PointsToBSpline        aBuilder(aPoles, 3, 8);
  occ::handle<Geom_BSplineCurve> aBSpline = aBuilder.Curve();
  ASSERT_FALSE(aBSpline.IsNull());

  occ::handle<ShapeAnalysis_Surface> aSAS = new ShapeAnalysis_Surface(aPlane);
  myProjector->Init(aSAS, myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aBSpline, aBSpline->FirstParameter(), aBSpline->LastParameter(), aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  verifyProjection(aBSpline, aPCurve, aSAS, 0.5);
}

//=================================================================================================
// Periodic surface tests - sphere, torus
//=================================================================================================

// Test: Project equator circle on sphere
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, EquatorOnSphere_C1)
{
  const double                       aRadius = 10.0;
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aRadius);

  gp_Circ                  aCirc(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aRadius);
  occ::handle<Geom_Circle> aCircle = new Geom_Circle(aCirc);

  myProjector->Init(new ShapeAnalysis_Surface(aSphere), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aCircle, 0.0, 2.0 * M_PI, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";
}

// Test: Project latitude circle on sphere at 45 degrees, V should be constant
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, LatitudeOnSphere_C2)
{
  const double                       aRadius = 10.0;
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aRadius);

  // Latitude at 45 degrees
  const double aLatitude   = M_PI / 4.0;
  const double aZ          = aRadius * sin(aLatitude);
  const double aCircRadius = aRadius * cos(aLatitude);

  gp_Circ                  aCirc(gp_Ax2(gp_Pnt(0, 0, aZ), gp_Dir(0, 0, 1)), aCircRadius);
  occ::handle<Geom_Circle> aCircle = new Geom_Circle(aCirc);

  myProjector->Init(new ShapeAnalysis_Surface(aSphere), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aCircle, 0.0, 2.0 * M_PI, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  // V should be constant for latitude circle
  const gp_Pnt2d aStart = aPCurve->Value(0.0);
  const gp_Pnt2d aMid   = aPCurve->Value(M_PI);
  EXPECT_NEAR(aStart.Y(), aMid.Y(), 0.01) << "V should be constant for latitude circle";
}

// Test: Project on toroidal surface (both U and V periodic)
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, CircleOnTorus_C3)
{
  const double                      aMajorRadius = 10.0;
  const double                      aMinorRadius = 2.0;
  occ::handle<Geom_ToroidalSurface> aTorus =
    new Geom_ToroidalSurface(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aMajorRadius, aMinorRadius);

  // Circle in the minor cross-section plane at U=0
  gp_Circ aCirc(gp_Ax2(gp_Pnt(aMajorRadius + aMinorRadius, 0, 0), gp_Dir(0, 1, 0)), aMinorRadius);
  occ::handle<Geom_Circle> aCircle = new Geom_Circle(aCirc);

  myProjector->Init(new ShapeAnalysis_Surface(aTorus), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aCircle, 0.0, 2.0 * M_PI, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";
}

//=================================================================================================
// Conical surface tests
//=================================================================================================

// Test: Project circle on cone at specific height
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, CircleOnCone_D1)
{
  const double                     aRadius    = 5.0;
  const double                     aSemiAngle = M_PI / 6.0; // 30 degrees
  occ::handle<Geom_ConicalSurface> aCone =
    new Geom_ConicalSurface(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aSemiAngle, aRadius);

  // Circle at height Z=5, radius increases with height
  const double             aZ         = 5.0;
  const double             aRadiusAtZ = aRadius + aZ * tan(aSemiAngle);
  gp_Circ                  aCirc(gp_Ax2(gp_Pnt(0, 0, aZ), gp_Dir(0, 0, 1)), aRadiusAtZ);
  occ::handle<Geom_Circle> aCircle = new Geom_Circle(aCirc);

  myProjector->Init(new ShapeAnalysis_Surface(aCone), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aCircle, 0.0, 2.0 * M_PI, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";
}

//=================================================================================================
// Trimmed curve tests
//=================================================================================================

// Test: Project 90-degree arc on plane
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, ArcOnPlane_E1)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));

  gp_Circ                        aCirc(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 5.0);
  occ::handle<Geom_Circle>       aFullCircle = new Geom_Circle(aCirc);
  occ::handle<Geom_TrimmedCurve> aArc        = new Geom_TrimmedCurve(aFullCircle, 0.0, M_PI / 2.0);

  occ::handle<ShapeAnalysis_Surface> aSAS = new ShapeAnalysis_Surface(aPlane);
  myProjector->Init(aSAS, myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const double              aFirst  = aArc->FirstParameter();
  const double              aLast   = aArc->LastParameter();
  const bool                aResult = myProjector->Perform(aArc, aFirst, aLast, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  // Arc from (5,0) to (0,5)
  const gp_Pnt2d aStart = aPCurve->Value(aFirst);
  const gp_Pnt2d aEnd   = aPCurve->Value(aLast);
  EXPECT_NEAR(aStart.X(), 5.0, 0.01);
  EXPECT_NEAR(aStart.Y(), 0.0, 0.01);
  EXPECT_NEAR(aEnd.X(), 0.0, 0.01);
  EXPECT_NEAR(aEnd.Y(), 5.0, 0.01);
}

// Test: Project doubly-trimmed curve (tests recursive unwrapping of trimmed curves)
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, DoublyTrimmedCurve_E2)
{
  occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<Geom_BSplineCurve> aBSpline = createPlanarBSpline();
  ASSERT_FALSE(aBSpline.IsNull());

  // First trim: take first half
  const double                   aFirst1 = aBSpline->FirstParameter();
  const double                   aLast1  = aBSpline->LastParameter();
  const double                   aMid    = (aFirst1 + aLast1) / 2.0;
  occ::handle<Geom_TrimmedCurve> aTrim1  = new Geom_TrimmedCurve(aBSpline, aFirst1, aMid);

  // Second trim (nested): take first quarter of the first trim
  const double                   aFirst2 = aTrim1->FirstParameter();
  const double                   aLast2  = aTrim1->LastParameter();
  const double                   aQuart  = aFirst2 + (aLast2 - aFirst2) / 4.0;
  occ::handle<Geom_TrimmedCurve> aTrim2  = new Geom_TrimmedCurve(aTrim1, aFirst2, aQuart);

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aTrim2, aTrim2->FirstParameter(), aTrim2->LastParameter(), aPCurve);

  ASSERT_TRUE(aResult) << "Projection of doubly-trimmed curve should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";
}

//=================================================================================================
// Ellipse projection tests
//=================================================================================================

// Test: Project ellipse on plane, verify quadrant points
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, EllipseOnPlane_F1)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));

  // Ellipse with major radius 10, minor radius 5
  gp_Elips                  anElips(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 10.0, 5.0);
  occ::handle<Geom_Ellipse> anEllipse = new Geom_Ellipse(anElips);

  occ::handle<ShapeAnalysis_Surface> aSAS = new ShapeAnalysis_Surface(aPlane);
  myProjector->Init(aSAS, myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(anEllipse, 0.0, 2.0 * M_PI, aPCurve);

  ASSERT_TRUE(aResult) << "Projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull()) << "PCurve should not be null";

  // At parameter 0, ellipse is at (10, 0)
  gp_Pnt2d aP0 = aPCurve->Value(0.0);
  EXPECT_NEAR(aP0.X(), 10.0, 0.01);
  EXPECT_NEAR(aP0.Y(), 0.0, 0.01);

  // At parameter PI/2, ellipse is at (0, 5)
  gp_Pnt2d aP1 = aPCurve->Value(M_PI / 2.0);
  EXPECT_NEAR(aP1.X(), 0.0, 0.01);
  EXPECT_NEAR(aP1.Y(), 5.0, 0.01);
}

//=================================================================================================
// API method tests - Init, SetSurface, SetPrecision
//=================================================================================================

// Test: Init with Geom_Surface directly (not wrapped in ShapeAnalysis_Surface)
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, InitWithGeomSurface_G1)
{
  occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<Geom_TrimmedCurve> aLine = GC_MakeSegment(gp_Pnt(0, 0, 0), gp_Pnt(10, 10, 0)).Value();

  myProjector->Init(aPlane, Precision::Confusion());

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aLine, aLine->FirstParameter(), aLine->LastParameter(), aPCurve);

  ASSERT_TRUE(aResult) << "Init with Geom_Surface should work";
  ASSERT_FALSE(aPCurve.IsNull());
}

// Test: SetSurface + SetPrecision separately
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, SetSurfaceAndPrecision_G2)
{
  occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<Geom_TrimmedCurve> aLine = GC_MakeSegment(gp_Pnt(0, 0, 0), gp_Pnt(10, 10, 0)).Value();

  myProjector->SetSurface(aPlane);
  myProjector->SetPrecision(Precision::Confusion());

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aLine, aLine->FirstParameter(), aLine->LastParameter(), aPCurve);

  ASSERT_TRUE(aResult) << "SetSurface + SetPrecision should work";
  ASSERT_FALSE(aPCurve.IsNull());
}

// Test: AdjustOverDegenMode accessor returns modifiable reference
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, AdjustOverDegenModeAccessor_G3)
{
  // Default value should be 1
  EXPECT_EQ(myProjector->AdjustOverDegenMode(), 1);

  // Modify through reference
  myProjector->AdjustOverDegenMode() = 0;
  EXPECT_EQ(myProjector->AdjustOverDegenMode(), 0);

  // Restore
  myProjector->AdjustOverDegenMode() = 1;
  EXPECT_EQ(myProjector->AdjustOverDegenMode(), 1);
}

// Test: Status method returns meaningful status after projection
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, StatusMethod_G4)
{
  occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<Geom_TrimmedCurve> aLine = GC_MakeSegment(gp_Pnt(0, 0, 0), gp_Pnt(10, 10, 0)).Value();

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  myProjector->Perform(aLine, aLine->FirstParameter(), aLine->LastParameter(), aPCurve);

  // Status should indicate OK or DONE
  EXPECT_TRUE(myProjector->Status(ShapeExtend_OK) || myProjector->Status(ShapeExtend_DONE))
    << "Status should indicate OK or DONE";
}

//=================================================================================================
// Tolerance and precision tests
//=================================================================================================

// Test: Projection with very tight tolerance on exact curve
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, TightTolerance_H1)
{
  occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<Geom_TrimmedCurve> aLine = GC_MakeSegment(gp_Pnt(0, 0, 0), gp_Pnt(10, 10, 0)).Value();

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), 1e-15);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aLine, aLine->FirstParameter(), aLine->LastParameter(), aPCurve);

  ASSERT_TRUE(aResult) << "Tight tolerance should work for exact curve";
  ASSERT_FALSE(aPCurve.IsNull());
}

// Test: Projection with different endpoint tolerances
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, DifferentEndpointTolerances_H2)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));

  // Curve slightly off plane at end
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles(1) = gp_Pnt(0, 0, 0);
  aPoles(2) = gp_Pnt(5, 5, 0.05);
  aPoles(3) = gp_Pnt(10, 10, 0.1);

  GeomAPI_PointsToBSpline        aBuilder(aPoles, 2, 2);
  occ::handle<Geom_BSplineCurve> aBSpline = aBuilder.Curve();
  ASSERT_FALSE(aBSpline.IsNull());

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const double              aTolFirst = 0.01;
  const double              aTolLast  = 0.2;
  const bool                aResult   = myProjector->Perform(aBSpline,
                                            aBSpline->FirstParameter(),
                                            aBSpline->LastParameter(),
                                            aPCurve,
                                            aTolFirst,
                                            aTolLast);

  ASSERT_TRUE(aResult) << "Projection with different endpoint tolerances should succeed";
  ASSERT_FALSE(aPCurve.IsNull());
}

//=================================================================================================
// Partial curve projection tests
//=================================================================================================

// Test: Project only first quarter of full circle
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, PartialCircle_I1)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));

  gp_Circ                  aCirc(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), 5.0);
  occ::handle<Geom_Circle> aCircle = new Geom_Circle(aCirc);

  occ::handle<ShapeAnalysis_Surface> aSAS = new ShapeAnalysis_Surface(aPlane);
  myProjector->Init(aSAS, myTolerance);

  // Project only 0 to PI/2 (first quadrant)
  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aCircle, 0.0, M_PI / 2.0, aPCurve);

  ASSERT_TRUE(aResult) << "Partial projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull());

  // Verify endpoints: (5,0) to (0,5)
  gp_Pnt2d aStart = aPCurve->Value(0.0);
  gp_Pnt2d aEnd   = aPCurve->Value(M_PI / 2.0);
  EXPECT_NEAR(aStart.X(), 5.0, 0.01);
  EXPECT_NEAR(aStart.Y(), 0.0, 0.01);
  EXPECT_NEAR(aEnd.X(), 0.0, 0.01);
  EXPECT_NEAR(aEnd.Y(), 5.0, 0.01);
}

// Test: Project middle portion of B-spline
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, MiddlePortionBSpline_I2)
{
  occ::handle<Geom_Plane>        aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<Geom_BSplineCurve> aBSpline = createPlanarBSpline();
  ASSERT_FALSE(aBSpline.IsNull());

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), myTolerance);

  const double aFirst = aBSpline->FirstParameter();
  const double aLast  = aBSpline->LastParameter();
  const double aRange = aLast - aFirst;

  // Project middle 50%
  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aBSpline, aFirst + 0.25 * aRange, aFirst + 0.75 * aRange, aPCurve);

  ASSERT_TRUE(aResult) << "Middle portion projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull());
}

//=================================================================================================
// Multiple projection and reinitialization tests
//=================================================================================================

// Test: Multiple projections on same surface reuse setup correctly
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, MultipleProjections_J1)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  occ::handle<ShapeAnalysis_Surface> aSAS = new ShapeAnalysis_Surface(aPlane);
  myProjector->Init(aSAS, myTolerance);

  // Project 5 different curves
  for (int i = 0; i < 5; ++i)
  {
    const double                   aOffset = i * 10.0;
    occ::handle<Geom_TrimmedCurve> aLine =
      GC_MakeSegment(gp_Pnt(aOffset, 0, 0), gp_Pnt(aOffset + 5, 5, 0)).Value();

    occ::handle<Geom2d_Curve> aPCurve;
    const bool                aResult =
      myProjector->Perform(aLine, aLine->FirstParameter(), aLine->LastParameter(), aPCurve);

    EXPECT_TRUE(aResult) << "Projection " << i << " should succeed";
    EXPECT_FALSE(aPCurve.IsNull()) << "PCurve " << i << " should not be null";
  }
}

//==================================================================================================

TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, StraightProjectionKeepsNonlinearParameters)
{
  constexpr double                           aRadius    = 100.0;
  constexpr double                           aTolerance = 0.096;
  const occ::handle<Geom_CylindricalSurface> aSurface =
    new Geom_CylindricalSurface(gp_Ax3(), aRadius);
  NCollection_Array1<gp_Pnt> aPoles(1, 4);
  aPoles.ChangeAt(0)                             = gp_Pnt(aRadius, 0.0, 0.0);
  aPoles.ChangeAt(1)                             = gp_Pnt(aRadius, 0.0, 2.0 / 3.0);
  aPoles.ChangeAt(2)                             = gp_Pnt(aRadius, 0.0, 1.0 / 3.0);
  aPoles.ChangeAt(3)                             = gp_Pnt(aRadius, 0.0, 1.0);
  const double                     aKnotValues[] = {0.0, 1.0};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
  NCollection_Array1<int>          aMults(1, 2);
  aMults.Init(4);
  const occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
  myProjector->Init(aSurface, aTolerance);
  occ::handle<Geom2d_Curve> aPCurve;
  ASSERT_TRUE(myProjector->Perform(aCurve, 0.0, 1.0, aPCurve));
  ASSERT_FALSE(aPCurve.IsNull());
  // The parameter error t * (1 - t) * (1 - 2 * t) has two interior extrema.
  for (const double aParameter : {(3.0 - std::sqrt(3.0)) / 6.0, (3.0 + std::sqrt(3.0)) / 6.0})
  {
    const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
    EXPECT_LE(aCurve->EvalD0(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), aTolerance);
  }
}

TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, SurfaceParameterBreakPreservesProjection)
{
  const double                     aKnotValues[]       = {0.0, 0.5, 1.0};
  const int                        aMultValues[]       = {2, 1, 2};
  const double                     aLinearKnotValues[] = {0.0, 1.0};
  const int                        aLinearMultValues[] = {2, 2};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 3);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 3);
  const NCollection_Array1<double> aLinearKnots(aLinearKnotValues[0], 1, 2);
  const NCollection_Array1<int>    aLinearMults(aLinearMultValues[0], 1, 2);
  for (const bool isU : {false, true})
  {
    for (const double aCorner : {0.01, 0.5, 0.99})
    {
      for (const double anOffset : {0.0, 0.01})
      {
        SCOPED_TRACE(isU);
        SCOPED_TRACE(aCorner);
        SCOPED_TRACE(anOffset);
        const double               aValues[] = {0.0, aCorner, 1.0};
        NCollection_Array2<gp_Pnt> aPoles(1, isU ? 3 : 2, 1, isU ? 2 : 3);
        for (size_t anIndex = 0; anIndex < 3; ++anIndex)
        {
          for (size_t aLinearIndex = 0; aLinearIndex < 2; ++aLinearIndex)
          {
            aPoles.ChangeAt(isU ? anIndex : aLinearIndex, isU ? aLinearIndex : anIndex) =
              gp_Pnt(isU ? aValues[anIndex] : double(aLinearIndex),
                     isU ? double(aLinearIndex) : aValues[anIndex],
                     0.0);
          }
        }
        const occ::handle<Geom_BSplineSurface> aSurface =
          new Geom_BSplineSurface(aPoles,
                                  isU ? aKnots : aLinearKnots,
                                  isU ? aLinearKnots : aKnots,
                                  isU ? aMults : aLinearMults,
                                  isU ? aLinearMults : aMults,
                                  1,
                                  1);
        for (const bool isReversed : {false, true})
        {
          SCOPED_TRACE(isReversed);
          const double aStart = isReversed ? 1.0 : 0.0;
          const double anEnd  = isReversed ? 0.0 : 1.0;
          for (const bool isOutside : {false, true})
          {
            SCOPED_TRACE(isOutside);
            const double                         aFreePosition          = isOutside ? 1.1 : 0.5;
            const double                         aProjectedFreePosition = isOutside ? 1.0 : 0.5;
            const occ::handle<Geom_TrimmedCurve> aCurve =
              GC_MakeSegment(
                gp_Pnt(isU ? aStart : aFreePosition, isU ? aFreePosition : aStart, anOffset),
                gp_Pnt(isU ? anEnd : aFreePosition, isU ? aFreePosition : anEnd, anOffset))
                .Value();
            for (const bool isTrimmed : {false, true})
            {
              SCOPED_TRACE(isTrimmed);
              const double aFirst = isTrimmed ? 0.005 : 0.0;
              const double aLast  = isTrimmed ? 0.995 : 1.0;
              const double aBreak = isReversed ? 1.0 - aCorner : aCorner;
              myProjector->Init(aSurface, myTolerance);
              occ::handle<Geom2d_Curve> aPCurve;
              ASSERT_TRUE(myProjector->Perform(aCurve, aFirst, aLast, aPCurve));
              ASSERT_FALSE(aPCurve.IsNull());
              ShapeAnalysis_Surface aReference(aSurface);
              for (const double aParameter :
                   {0.5 * (aFirst + aBreak), aBreak, 0.5 * (aBreak + aLast)})
              {
                SCOPED_TRACE(aParameter);
                const double   aPosition = isReversed ? 1.0 - aParameter : aParameter;
                const gp_Pnt2d aUV       = aPCurve->EvalD0(aParameter);
                gp_Pnt         anExpected(isU ? aPosition : aProjectedFreePosition,
                                  isU ? aProjectedFreePosition : aPosition,
                                  0.0);
                if (isOutside)
                {
                  const gp_Pnt2d aProjectedUV =
                    aReference.ValueOfUV(aCurve->EvalD0(aParameter), myTolerance);
                  anExpected = aSurface->EvalD0(aProjectedUV.X(), aProjectedUV.Y());
                }
                EXPECT_LE(anExpected.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), myTolerance);
              }
            }
          }
        }
      }
    }
  }
}

// Test: Surface reinitialization between projections
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, SurfaceReinitialization_J2)
{
  // First surface
  occ::handle<Geom_Plane> aPlane1 = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));
  myProjector->Init(new ShapeAnalysis_Surface(aPlane1), myTolerance);

  occ::handle<Geom_TrimmedCurve> aLine1 =
    GC_MakeSegment(gp_Pnt(0, 0, 0), gp_Pnt(10, 10, 0)).Value();
  occ::handle<Geom2d_Curve> aPCurve1;
  myProjector->Perform(aLine1, aLine1->FirstParameter(), aLine1->LastParameter(), aPCurve1);
  ASSERT_FALSE(aPCurve1.IsNull());

  // Second surface (different plane)
  occ::handle<Geom_Plane> aPlane2 = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 5), gp_Dir(0, 0, 1)));
  myProjector->Init(new ShapeAnalysis_Surface(aPlane2), myTolerance);

  occ::handle<Geom_TrimmedCurve> aLine2 =
    GC_MakeSegment(gp_Pnt(0, 0, 5), gp_Pnt(10, 10, 5)).Value();
  occ::handle<Geom2d_Curve> aPCurve2;
  myProjector->Perform(aLine2, aLine2->FirstParameter(), aLine2->LastParameter(), aPCurve2);
  ASSERT_FALSE(aPCurve2.IsNull());
}

//=================================================================================================
// Near-singularity tests (poles, degenerate regions)
//=================================================================================================

// Test: Project small circle near north pole of sphere
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, NearPoleOnSphere_K1)
{
  const double                       aRadius = 10.0;
  occ::handle<Geom_SphericalSurface> aSphere =
    new Geom_SphericalSurface(gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)), aRadius);

  // Small circle very close to north pole (latitude = 89.4 degrees)
  const double aLatitude   = M_PI / 2.0 - 0.01;
  const double aZ          = aRadius * sin(aLatitude);
  const double aCircRadius = aRadius * cos(aLatitude);

  gp_Circ                  aCirc(gp_Ax2(gp_Pnt(0, 0, aZ), gp_Dir(0, 0, 1)), aCircRadius);
  occ::handle<Geom_Circle> aCircle = new Geom_Circle(aCirc);

  myProjector->Init(new ShapeAnalysis_Surface(aSphere), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aCircle, 0.0, 2.0 * M_PI, aPCurve);

  // Should succeed even near pole
  ASSERT_TRUE(aResult) << "Projection near pole should succeed";
  ASSERT_FALSE(aPCurve.IsNull());
}

//=================================================================================================
// Edge case tests
//=================================================================================================

// Test: Very short curve projection should not crash
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, VeryShortCurve_L1)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));

  // Very short line segment (1e-6 length)
  occ::handle<Geom_TrimmedCurve> aLine =
    GC_MakeSegment(gp_Pnt(0, 0, 0), gp_Pnt(1e-6, 0, 0)).Value();

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), 1e-4);

  occ::handle<Geom2d_Curve> aPCurve;
  // Result may vary but should not crash
  (void)myProjector->Perform(aLine, aLine->FirstParameter(), aLine->LastParameter(), aPCurve);

  SUCCEED() << "Short curve projection completed without crash";
}

// Test: Curve far from surface still projects
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, CurveFarFromSurface_L2)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));

  // Line at Z=100, far from plane at Z=0
  occ::handle<Geom_TrimmedCurve> aLine =
    GC_MakeSegment(gp_Pnt(0, 0, 100), gp_Pnt(10, 10, 100)).Value();

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), myTolerance);

  occ::handle<Geom2d_Curve> aPCurve;
  (void)myProjector->Perform(aLine, aLine->FirstParameter(), aLine->LastParameter(), aPCurve);

  // Projection should still produce result (it projects onto the surface)
  EXPECT_FALSE(aPCurve.IsNull()) << "PCurve should be created even for distant curve";
}

// Test: Large tolerance projection
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, LargeTolerance_L3)
{
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pln(gp_Pnt(0, 0, 0), gp_Dir(0, 0, 1)));

  // Line slightly off plane
  occ::handle<Geom_TrimmedCurve> aLine =
    GC_MakeSegment(gp_Pnt(0, 0, 0.1), gp_Pnt(10, 10, 0.1)).Value();

  myProjector->Init(new ShapeAnalysis_Surface(aPlane), 1.0);

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult =
    myProjector->Perform(aLine, aLine->FirstParameter(), aLine->LastParameter(), aPCurve);

  ASSERT_TRUE(aResult) << "Large tolerance projection should succeed";
  ASSERT_FALSE(aPCurve.IsNull());
}

//=================================================================================================
// Regression tests from bug reports
//=================================================================================================

// Test: Bug 27569 - B-spline with many knots on B-spline surface
// This test verifies that normal B-spline curves with many knots
// (but uniform spacing) project correctly without triggering false
// positive in knot spacing detection
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, Bug27569_ManyKnotsBSpline_M1)
{
  // Create a B-spline curve with many knots by manually constructing it
  // with degree 3 and 15 knots (requiring 15 + 3 + 1 - 2*(3+1) = 11 internal knots)
  // For degree 3 with 15 knots (all simple): nbPoles = nbKnots + degree - 1 = 15 + 3 - 1 = 17
  const int aDegree  = 3;
  const int aNbKnots = 15;
  const int aNbPoles = aNbKnots + aDegree - 1; // = 17

  NCollection_Array1<gp_Pnt> aPoles(1, aNbPoles);
  for (int i = 1; i <= aNbPoles; ++i)
  {
    const double t       = (i - 1.0) / (aNbPoles - 1.0);
    const double aAngle  = t * 2.0 * M_PI;
    const double aRadius = 50.0 + 20.0 * cos(3.0 * aAngle);
    aPoles(i)            = gp_Pnt(aRadius * cos(aAngle), -30.0 * t, aRadius * sin(aAngle));
  }

  // Uniform knot vector from 0 to 1
  NCollection_Array1<double> aKnots(1, aNbKnots);
  NCollection_Array1<int>    aMults(1, aNbKnots);
  for (int i = 1; i <= aNbKnots; ++i)
  {
    aKnots(i) = (i - 1.0) / (aNbKnots - 1.0);
    aMults(i) = 1;
  }
  // Clamp end knots
  aMults(1)        = aDegree + 1;
  aMults(aNbKnots) = aDegree + 1;

  occ::handle<Geom_BSplineCurve> aBSplineCurve =
    new Geom_BSplineCurve(aPoles, aKnots, aMults, aDegree);
  ASSERT_FALSE(aBSplineCurve.IsNull()) << "B-Spline curve should be created";
  EXPECT_GE(aBSplineCurve->NbKnots(), 10) << "Curve should have at least 10 knots";

  // Create a simple plane-like surface containing the curve
  occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(0, -15, 0), gp_Dir(0, 1, 0));

  // Test projection onto plane
  myProjector->Init(aPlane, Precision::Confusion());

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aBSplineCurve,
                                            aBSplineCurve->FirstParameter(),
                                            aBSplineCurve->LastParameter(),
                                            aPCurve);

  EXPECT_TRUE(aResult) << "Projection should succeed for B-spline with many knots";
  EXPECT_FALSE(aPCurve.IsNull()) << "PCurve should be created";
}

// Test: Bug 27569 - Actual bug reproduction with high-degree B-spline curve on B-spline surface
// This test uses a B-spline curve of degree 7 with high multiplicities and a section of
// repeated poles (degenerate section), which is the actual problematic geometry from bug27569.
// The curve is projected onto a B-spline surface.
TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, Bug27569_HighMultiplicityBSpline_M2)
{
  // Construct a degree 7 B-spline curve with structure similar to bug27569:
  // - 7 unique knots with high multiplicities: 15, 14, 14, 14, 14, 14, 15
  // - Total knot count (with mults) = 15 + 14*5 + 15 = 100
  // - Number of poles = 100 - 7 - 1 = 92 (approximately, depends on exact formula)
  // For B-spline: sum of multiplicities = nbPoles + degree + 1
  // => nbPoles = sum(mults) - degree - 1 = (15 + 14*5 + 15) - 7 - 1 = 100 - 8 = 92... but file has
  // 85 Actually for non-periodic: sum(mults) = nbPoles + degree + 1
  // => 15 + 14 + 14 + 14 + 14 + 14 + 15 = 100 = 85 + 7 + 1 = 93... doesn't match
  // Looking at file: 85 poles, degree 7, knots with mults summing to 100
  // Actually file shows: "14 85 7" meaning 14 spans(?), 85 poles, degree 7

  // Let's construct a simpler problematic case:
  // Degree 7 B-spline with a degenerate section (repeated identical poles)
  const int aDegree  = 7;
  const int aNbKnots = 7;

  // High multiplicities similar to bug27569 (adjusted for valid B-spline)
  NCollection_Array1<int> aMults(1, aNbKnots);
  aMults(1) = 8; // degree + 1 for clamped start
  aMults(2) = 7;
  aMults(3) = 7;
  aMults(4) = 7;
  aMults(5) = 7;
  aMults(6) = 7;
  aMults(7) = 8; // degree + 1 for clamped end
  // Sum = 8 + 7*5 + 8 = 51
  // nbPoles = sum(mults) - degree - 1 = 51 - 7 - 1 = 43

  const int aNbPoles = 43;

  // Uniform knot vector
  NCollection_Array1<double> aKnots(1, aNbKnots);
  for (int i = 1; i <= aNbKnots; ++i)
  {
    aKnots(i) = (i - 1); // Knots: 0, 1, 2, 3, 4, 5, 6
  }

  // Create poles with a degenerate section (repeated identical poles in the middle)
  NCollection_Array1<gp_Pnt> aPoles(1, aNbPoles);

  // First section: smooth curve from start
  for (int i = 1; i <= 15; ++i)
  {
    const double t  = (i - 1.0) / 14.0;
    const double aX = 144.0 - t * 74.0; // Decreasing from 144 to 70
    const double aY = -t * 0.0002;
    const double aZ = 8.3 + t * 51.7; // Increasing from 8.3 to 60
    aPoles(i)       = gp_Pnt(aX, aY, aZ);
  }

  // Middle section: degenerate (repeated identical poles) - like in bug27569
  for (int i = 16; i <= 28; ++i)
  {
    aPoles(i) = gp_Pnt(70.0, 0.0, 60.0); // All identical
  }

  // Last section: smooth curve to end
  for (int i = 29; i <= aNbPoles; ++i)
  {
    const double t  = (i - 29.0) / (aNbPoles - 29.0);
    const double aX = 70.0 - t * 80.0; // Decreasing from 70 to -10
    const double aY = -t * 32.0;
    const double aZ = 60.0 - t * 60.0; // Decreasing from 60 to 0
    aPoles(i)       = gp_Pnt(aX, aY, aZ);
  }

  occ::handle<Geom_BSplineCurve> aBSplineCurve;
  try
  {
    aBSplineCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, aDegree);
  }
  catch (Standard_Failure const&)
  {
    // If construction fails, the test documents the expected behavior
    GTEST_SKIP() << "Could not construct B-spline with high multiplicities";
  }
  ASSERT_FALSE(aBSplineCurve.IsNull()) << "B-Spline curve should be created";

  // Create B-spline surface (simplified version of bug27569 surface)
  // 8x2 poles B-spline surface
  const int aNbUPoles = 8;
  const int aNbVPoles = 2;

  NCollection_Array2<gp_Pnt> aSurfPoles(1, aNbUPoles, 1, aNbVPoles);
  // V=0 row
  aSurfPoles(1, 1) = gp_Pnt(70, 0, 60);
  aSurfPoles(2, 1) = gp_Pnt(85.01, 0, 60);
  aSurfPoles(3, 1) = gp_Pnt(98.87, 0, 55.07);
  aSurfPoles(4, 1) = gp_Pnt(111.6, 0, 46.57);
  aSurfPoles(5, 1) = gp_Pnt(123.15, 0, 35.68);
  aSurfPoles(6, 1) = gp_Pnt(133.46, 0, 23.56);
  aSurfPoles(7, 1) = gp_Pnt(142.46, 0, 11.32);
  aSurfPoles(8, 1) = gp_Pnt(150, 0, 0);
  // V=1 row (same with Y offset)
  aSurfPoles(1, 2) = gp_Pnt(54.99, 0, 60);
  aSurfPoles(2, 2) = gp_Pnt(41.13, 0, 55.07);
  aSurfPoles(3, 2) = gp_Pnt(28.4, 0, 46.57);
  aSurfPoles(4, 2) = gp_Pnt(16.85, 0, 35.68);
  aSurfPoles(5, 2) = gp_Pnt(6.54, 0, 23.56);
  aSurfPoles(6, 2) = gp_Pnt(-2.46, 0, 11.32);
  aSurfPoles(7, 2) = gp_Pnt(-10, 0, 0);
  aSurfPoles(8, 2) = gp_Pnt(-10, -35.91, 0);

  NCollection_Array1<double> aUKnots(1, 2);
  NCollection_Array1<double> aVKnots(1, 2);
  NCollection_Array1<int>    aUMults(1, 2);
  NCollection_Array1<int>    aVMults(1, 2);

  aUKnots(1) = 0;
  aUKnots(2) = 1;
  aVKnots(1) = 0;
  aVKnots(2) = 1;
  aUMults(1) = 8;
  aUMults(2) = 8;
  aVMults(1) = 2;
  aVMults(2) = 2;

  occ::handle<Geom_BSplineSurface> aBSplineSurface;
  try
  {
    aBSplineSurface = new Geom_BSplineSurface(aSurfPoles, aUKnots, aVKnots, aUMults, aVMults, 7, 1);
  }
  catch (Standard_Failure const&)
  {
    // Fall back to a simple plane if surface construction fails
    occ::handle<Geom_Plane> aPlane = new Geom_Plane(gp_Pnt(70, 0, 30), gp_Dir(0, 1, 0));
    myProjector->Init(aPlane, Precision::Confusion());

    occ::handle<Geom2d_Curve> aPCurve;
    const bool                aResult = myProjector->Perform(aBSplineCurve,
                                              aBSplineCurve->FirstParameter(),
                                              aBSplineCurve->LastParameter(),
                                              aPCurve);

    // This test documents expected behavior - projection should succeed
    EXPECT_TRUE(aResult) << "Projection should succeed";
    EXPECT_FALSE(aPCurve.IsNull()) << "PCurve should be created";
    return;
  }

  myProjector->Init(aBSplineSurface, Precision::Confusion());

  occ::handle<Geom2d_Curve> aPCurve;
  const bool                aResult = myProjector->Perform(aBSplineCurve,
                                            aBSplineCurve->FirstParameter(),
                                            aBSplineCurve->LastParameter(),
                                            aPCurve);

  // This is the key assertion - the projection SHOULD succeed but currently may fail
  // for curves with degenerate sections (repeated poles)
  EXPECT_TRUE(aResult) << "Projection should succeed for B-spline with degenerate section";
  EXPECT_FALSE(aPCurve.IsNull()) << "PCurve should be created";
}

//==================================================================================================

TEST(ShapeConstruct_ProjectCurveOnSurfaceBoundaryTest, PeriodicBoundaryWithSingularEndpoints)
{
  const std::array<gp_XY, 10> aRing     = {gp_XY(1.0, 0.0),
                                           gp_XY(1.0, 0.25),
                                           gp_XY(0.75, 0.75),
                                           gp_XY(0.0, 1.1),
                                           gp_XY(-0.75, 0.75),
                                           gp_XY(-1.0, 0.0),
                                           gp_XY(-0.75, -0.75),
                                           gp_XY(0.0, -1.1),
                                           gp_XY(0.75, -0.75),
                                           gp_XY(1.0, -0.25)};
  const std::array<gp_XY, 7>  aMeridian = {gp_XY(0.0, -50.0),
                                           gp_XY(12.0, -50.0),
                                           gp_XY(36.0, -40.0),
                                           gp_XY(54.0, 0.0),
                                           gp_XY(36.0, 40.0),
                                           gp_XY(12.0, 50.0),
                                           gp_XY(0.0, 50.0)};
  NCollection_Array2<gp_Pnt>  aPoles(1, 10, 1, 7);
  for (size_t aU = 0; aU < aRing.size(); ++aU)
  {
    for (size_t aV = 0; aV < aMeridian.size(); ++aV)
    {
      aPoles.ChangeAt(aU, aV) = gp_Pnt(aRing[aU].X() * aMeridian[aV].X(),
                                       aRing[aU].Y() * aMeridian[aV].X(),
                                       aMeridian[aV].Y());
    }
  }
  NCollection_Array1<double> aUKnots(1, 9);
  NCollection_Array1<int>    aUMults(1, 9);
  aUMults.Init(1);
  aUMults.ChangeAt(0) = aUMults.ChangeAt(aUMults.Size() - 1) = 3;
  for (size_t aU = 0; aU < aUKnots.Size(); ++aU)
  {
    aUKnots.ChangeAt(aU) = 2.0 + aU;
  }
  NCollection_Array1<double> aVKnots(1, 5);
  NCollection_Array1<int>    aVMults(1, 5);
  aVMults.Init(1);
  aVMults.ChangeAt(0) = aVMults.ChangeAt(aVMults.Size() - 1) = 4;
  for (size_t aV = 0; aV < aVKnots.Size(); ++aV)
  {
    aVKnots.ChangeAt(aV) = 2.0 + aV;
  }
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 3, 3, true, false);
  for (const bool toExchange : {false, true})
  {
    if (toExchange)
    {
      aSurface->ExchangeUV();
    }
    for (const double aBoundary : {2.0, 10.0})
    {
      for (const bool toReverse : {false, true})
      {
        SCOPED_TRACE(toExchange);
        SCOPED_TRACE(aBoundary);
        SCOPED_TRACE(toReverse);
        const occ::handle<Geom_Curve> aCurve =
          toExchange ? aSurface->VIso(aBoundary) : aSurface->UIso(aBoundary);
        if (toReverse)
        {
          aCurve->Reverse();
        }
        ShapeConstruct_ProjectCurveOnSurface aProjector;
        aProjector.Init(aSurface, 0.1);
        occ::handle<Geom2d_Curve> aPCurve;
        ASSERT_TRUE(aProjector.Perform(aCurve, 2.0, 6.0, aPCurve));
        ASSERT_FALSE(aPCurve.IsNull());
        for (int aSample = 0; aSample <= 32; ++aSample)
        {
          const double   aParam = 2.0 + 4.0 * aSample / 32.0;
          const gp_Pnt2d aUV    = aPCurve->EvalD0(aParam);
          EXPECT_LE(aCurve->EvalD0(aParam).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
                    Precision::Confusion());
        }
      }
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_ProjectCurveOnSurfaceBoundaryTest, NormalOffsetKeepsStraightProjection)
{
  constexpr double                           aRadius = 10.0;
  const occ::handle<Geom_CylindricalSurface> aSurface =
    new Geom_CylindricalSurface(gp_Ax3(), aRadius);
  NCollection_Array1<double> aKnots(size_t{2});
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 10.0;
  NCollection_Array1<int> aMults(size_t{2});
  aMults.Init(2);
  for (const double aGap : {0.0, -0.1, 0.1})
  {
    SCOPED_TRACE(aGap);
    NCollection_Array1<gp_Pnt> aPoles(size_t{2});
    aPoles.ChangeAt(0)                          = gp_Pnt(aRadius + aGap, 0.0, 0.0);
    aPoles.ChangeAt(1)                          = gp_Pnt(aRadius + aGap, 0.0, 10.0);
    const occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 1);
    ShapeConstruct_ProjectCurveOnSurface aProjector;
    aProjector.Init(aSurface, Precision::Confusion());
    occ::handle<Geom2d_Curve> aPCurve;
    ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, 10.0, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    EXPECT_FALSE(occ::down_cast<Geom2d_Line>(aPCurve).IsNull());
    for (const double aParameter : {0.0, 2.5, 5.0, 10.0})
    {
      const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
      const gp_Pnt   aProjected = aSurface->EvalD0(aUV.X(), aUV.Y());
      EXPECT_NEAR(aProjected.X(), aRadius, Precision::Confusion());
      EXPECT_NEAR(aProjected.Y(), 0.0, Precision::Confusion());
      EXPECT_NEAR(aProjected.Z(), aParameter, Precision::Confusion());
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_ProjectCurveOnSurfaceBoundaryTest, NormalOffsetKeepsNonlinearParameters)
{
  constexpr double                           aRadius    = 10.0;
  constexpr double                           aTolerance = 0.096;
  const occ::handle<Geom_CylindricalSurface> aSurface =
    new Geom_CylindricalSurface(gp_Ax3(), aRadius);
  NCollection_Array1<double> aKnots(size_t{2});
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 1.0;
  NCollection_Array1<int> aMults(size_t{2});
  aMults.Init(4);
  for (const double aGap : {-1.0, 1.0})
  {
    SCOPED_TRACE(aGap);
    NCollection_Array1<gp_Pnt> aPoles(size_t{4});
    aPoles.ChangeAt(0)                          = gp_Pnt(aRadius + aGap, 0.0, 0.0);
    aPoles.ChangeAt(1)                          = gp_Pnt(aRadius + aGap, 0.0, 2.0 / 3.0);
    aPoles.ChangeAt(2)                          = gp_Pnt(aRadius + aGap, 0.0, 1.0 / 3.0);
    aPoles.ChangeAt(3)                          = gp_Pnt(aRadius + aGap, 0.0, 1.0);
    const occ::handle<Geom_BSplineCurve> aCurve = new Geom_BSplineCurve(aPoles, aKnots, aMults, 3);
    ShapeConstruct_ProjectCurveOnSurface aProjector;
    aProjector.Init(aSurface, aTolerance);
    occ::handle<Geom2d_Curve> aPCurve;
    ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, 1.0, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    for (const double aParameter : {(3.0 - std::sqrt(3.0)) / 6.0, (3.0 + std::sqrt(3.0)) / 6.0})
    {
      const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
      const gp_Pnt   aProjected = aSurface->EvalD0(aUV.X(), aUV.Y());
      EXPECT_NEAR(aProjected.X(), aRadius, Precision::Confusion());
      EXPECT_NEAR(aProjected.Y(), 0.0, Precision::Confusion());
      EXPECT_NEAR(aProjected.Z(), aCurve->EvalD0(aParameter).Z(), aTolerance);
    }
  }
}

//==================================================================================================

TEST_F(ShapeConstruct_ProjectCurveOnSurfaceTest, PiecewiseLinearCurveKeepsKnotParameters)
{
  constexpr double                           aRadius     = 100.0;
  constexpr double                           anAngleStep = 0.02;
  constexpr double                           aTolerance  = 0.01;
  const occ::handle<Geom_CylindricalSurface> aSurface =
    new Geom_CylindricalSurface(gp_Ax3(), aRadius);
  const int                     aMultValues[] = {2, 1, 2};
  const NCollection_Array1<int> aMults(aMultValues[0], 1, 3);
  NCollection_Array1<double>    aKnots(1, 3);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(2) = 1.0;
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  for (const double aStartAngle : {0.0, 2.0 * M_PI - anAngleStep})
  {
    for (size_t i = 0; i < aPoles.Size(); ++i)
    {
      const double anAngle = aStartAngle + static_cast<double>(i) * anAngleStep;
      aPoles.ChangeAt(i)   = gp_Pnt(aRadius * std::cos(anAngle), aRadius * std::sin(anAngle), 0.0);
    }
    for (const double aKnot : {0.1, 0.9})
    {
      aKnots.ChangeAt(1) = aKnot;
      const occ::handle<Geom_BSplineCurve> aCurve =
        new Geom_BSplineCurve(aPoles, aKnots, aMults, 1);
      for (const bool isTrimmed : {false, true})
      {
        SCOPED_TRACE(::testing::Message() << aStartAngle << ' ' << aKnot << ' ' << isTrimmed);
        const double aFirst = isTrimmed ? 0.05 : 0.0;
        const double aLast  = isTrimmed ? 0.95 : 1.0;
        myProjector->Init(aSurface, aTolerance);
        occ::handle<Geom2d_Curve> aPCurve;
        ASSERT_TRUE(myProjector->Perform(aCurve, aFirst, aLast, aPCurve));
        ASSERT_FALSE(aPCurve.IsNull());
        EXPECT_DOUBLE_EQ(aPCurve->FirstParameter(), aFirst);
        EXPECT_DOUBLE_EQ(aPCurve->LastParameter(), aLast);
        const gp_Pnt2d aKnotUV = aPCurve->EvalD0(aKnot);
        EXPECT_LE(aCurve->EvalD0(aKnot).Distance(aSurface->EvalD0(aKnotUV.X(), aKnotUV.Y())),
                  Precision::Confusion());
        constexpr int aNbSamples = 100;
        for (int i = 0; i <= aNbSamples; ++i)
        {
          const double aParameter = aFirst + (aLast - aFirst) * static_cast<double>(i) / aNbSamples;
          const gp_Pnt2d aUV      = aPCurve->EvalD0(aParameter);
          EXPECT_LE(aCurve->EvalD0(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
                    aTolerance);
        }
      }
    }
  }

  const double                     aPeriodicKnotValues[] = {0.0, 0.1, 0.9, 1.0};
  const NCollection_Array1<double> aPeriodicKnots(aPeriodicKnotValues[0], 1, 4);
  NCollection_Array1<int>          aPeriodicMults(1, 4);
  aPeriodicMults.Init(1);
  const occ::handle<Geom_BSplineCurve> aPeriodicCurve =
    new Geom_BSplineCurve(aPoles, aPeriodicKnots, aPeriodicMults, 1, true);
  // The longest chord spans two angular steps.
  const double aPeriodicTolerance = 2.0 * aRadius * (1.0 - std::cos(anAngleStep));
  for (const double aFirst : {0.0, 0.8})
  {
    const double aLast = aFirst == 0.0 ? 1.0 : 1.2;
    SCOPED_TRACE(aFirst);
    myProjector->Init(aSurface, aPeriodicTolerance);
    occ::handle<Geom2d_Curve> aPCurve;
    ASSERT_TRUE(myProjector->Perform(aPeriodicCurve, aFirst, aLast, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    EXPECT_DOUBLE_EQ(aPCurve->FirstParameter(), aFirst);
    EXPECT_DOUBLE_EQ(aPCurve->LastParameter(), aLast);
    constexpr int aNbSamples = 100;
    for (int i = 0; i <= aNbSamples; ++i)
    {
      const double   aParameter = aFirst + (aLast - aFirst) * static_cast<double>(i) / aNbSamples;
      const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
      EXPECT_LE(aPeriodicCurve->EvalD0(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
                aPeriodicTolerance);
    }
  }

  NCollection_Array1<gp_Pnt> anOffsetPoles(1, 4);
  for (size_t i = 0; i < anOffsetPoles.Size(); ++i)
  {
    const double anAngle = static_cast<double>(i) * anAngleStep;
    anOffsetPoles.ChangeAt(i) =
      gp_Pnt(aRadius * std::cos(anAngle), aRadius * std::sin(anAngle), 0.0);
  }
  aKnots.ChangeAt(1)                                          = 0.1;
  const int                            aQuadraticMultValues[] = {3, 1, 3};
  const NCollection_Array1<int>        aQuadraticMults(aQuadraticMultValues[0], 1, 3);
  const occ::handle<Geom_BSplineCurve> aBasis =
    new Geom_BSplineCurve(anOffsetPoles, aKnots, aQuadraticMults, 2);
  constexpr double              anOffset      = 1.0;
  const occ::handle<Geom_Curve> anOffsetCurve = new Geom_OffsetCurve(aBasis, anOffset, gp::DZ());
  const occ::handle<Geom_CylindricalSurface> anOffsetSurface =
    new Geom_CylindricalSurface(gp_Ax3(), aRadius + anOffset);
  // A quadratic span stays within the control polygon's angular extent.
  const double anOffsetTolerance = 2.0 * (aRadius + anOffset) * (1.0 - std::cos(anAngleStep));
  myProjector->Init(anOffsetSurface, anOffsetTolerance);
  occ::handle<Geom2d_Curve> anOffsetPCurve;
  ASSERT_TRUE(myProjector->Perform(anOffsetCurve, 0.0, 1.0, anOffsetPCurve));
  ASSERT_FALSE(anOffsetPCurve.IsNull());
  for (int i = 0; i <= 100; ++i)
  {
    const double   aParameter = static_cast<double>(i) / 100.0;
    const gp_Pnt2d aUV        = anOffsetPCurve->EvalD0(aParameter);
    EXPECT_LE(anOffsetCurve->EvalD0(aParameter).Distance(anOffsetSurface->EvalD0(aUV.X(), aUV.Y())),
              anOffsetTolerance);
  }
}

//==================================================================================================

TEST(ShapeConstruct_ProjectCurveOnSurfaceBoundaryTest, AffineProjectionAcrossSurfaceJoins)
{
  const double                     aUKnotValues[] = {0.0, 0.37, 1.0};
  const double                     aVKnotValues[] = {0.0, 0.6, 1.0};
  const double                     aUPositions[]  = {0.0, 0.2, 1.0};
  const double                     aVPositions[]  = {0.0, 0.4, 1.0};
  const int                        aMultValues[]  = {2, 1, 2};
  const NCollection_Array1<double> aUKnots(aUKnotValues[0], 1, 3);
  const NCollection_Array1<double> aVKnots(aVKnotValues[0], 1, 3);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 3);
  constexpr double                 aSkew      = 0.3;
  constexpr double                 aTolerance = 1.0e-5;
  for (const bool toExchange : {false, true})
  {
    NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
    for (size_t aU = 0; aU < 3; ++aU)
    {
      for (size_t aV = 0; aV < 3; ++aV)
      {
        aPoles.ChangeAt(aU, aV) =
          gp_Pnt(aUPositions[aU] + aSkew * aVPositions[aV], aVPositions[aV], 0.0);
      }
    }
    const occ::handle<Geom_BSplineSurface> aSurface =
      new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aMults, aMults, 1, 1);
    if (toExchange)
    {
      aSurface->ExchangeUV();
    }
    for (const bool toReverse : {false, true})
    {
      for (const double aGap : {0.0, 0.1 * aTolerance})
      {
        SCOPED_TRACE(toExchange);
        SCOPED_TRACE(toReverse);
        SCOPED_TRACE(aGap);
        GC_MakeSegment aSegment(gp_Pnt(0.1 + aSkew * 0.2, 0.2, aGap),
                                gp_Pnt(0.9 + aSkew * 0.8, 0.8, aGap));
        ASSERT_TRUE(aSegment.IsDone());
        const occ::handle<Geom_TrimmedCurve> aCurve = aSegment.Value();
        if (toReverse)
        {
          aCurve->Reverse();
        }
        const double aFirst = aCurve->FirstParameter(), aLast = aCurve->LastParameter();
        ShapeConstruct_ProjectCurveOnSurface aProjector;
        aProjector.Init(aSurface, aTolerance);
        occ::handle<Geom2d_Curve> aPCurve;
        ASSERT_TRUE(aProjector.Perform(aCurve, aFirst, aLast, aPCurve));
        ASSERT_FALSE(aPCurve.IsNull());
        for (const double aJoinFraction : {(0.2 - 0.1) / 0.8, (0.4 - 0.2) / 0.6})
        {
          const double   aFraction  = toReverse ? 1.0 - aJoinFraction : aJoinFraction;
          const double   aParameter = aFirst + (aLast - aFirst) * aFraction;
          const gp_Pnt   aPoint     = aCurve->EvalD0(aParameter);
          const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
          EXPECT_LE(
            gp_Pnt(aPoint.X(), aPoint.Y(), 0.0).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
            Precision::Confusion());
        }
        for (int aSample = 0; aSample <= 100; ++aSample)
        {
          const double   aParameter = aFirst + (aLast - aFirst) * aSample / 100.0;
          const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
          EXPECT_LE(aCurve->EvalD0(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
                    aTolerance);
        }
      }
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_ProjectCurveOnSurfaceBoundaryTest, OpenSurfacePoleKeepsProjectionBranch)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 3);
  const double               aX[] = {-20.0, 0.0, 20.0};
  const double               aY[] = {0.0, -20.0, 0.0};
  for (size_t i = 0; i < 3; ++i)
  {
    aPoles.ChangeAt(i, 0) = gp_Pnt(aX[i], aY[i], 0.0);
    aPoles.ChangeAt(i, 1) = gp_Pnt(aX[i], aY[i], -20.0);
    aPoles.ChangeAt(i, 2) = gp_Pnt(0.0, 0.0, -20.0);
  }
  const double                     aKnotValues[] = {0.0, 1.0};
  const int                        aMultValues[] = {3, 3};
  const NCollection_Array1<double> aKnots(aKnotValues[0], 1, 2);
  const NCollection_Array1<int>    aMults(aMultValues[0], 1, 2);
  NCollection_Array1<gp_Pnt>       aCurvePoles(1, 3);
  aCurvePoles.ChangeAt(0) = gp_Pnt(0.0, 0.0, -20.0);
  aCurvePoles.ChangeAt(1) = gp_Pnt(10.0, 0.00005, -20.0);
  aCurvePoles.ChangeAt(2) = gp_Pnt(15.0, 0.0001, -15.0);
  const occ::handle<Geom_BSplineCurve> aBasis =
    GeomConvert::CurveToBSplineCurve(new Geom_BezierCurve(aCurvePoles));
  aBasis->InsertKnot(0.02, 1, Precision::PConfusion());
  aBasis->InsertKnot(0.1, 1, Precision::PConfusion());
  constexpr double aTolerance = 1.0;
  for (const bool toExchange : {false, true})
  {
    SCOPED_TRACE(toExchange);
    const occ::handle<Geom_BSplineSurface> aSurface =
      new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 2, 2);
    if (toExchange)
    {
      aSurface->ExchangeUV();
    }
    ASSERT_FALSE(aSurface->IsUClosed());
    ASSERT_FALSE(aSurface->IsVClosed());
    for (const bool toReverse : {false, true})
    {
      SCOPED_TRACE(toReverse);
      const occ::handle<Geom_Curve> aCurve = occ::down_cast<Geom_Curve>(aBasis->Copy());
      if (toReverse)
      {
        aCurve->Reverse();
      }
      ShapeConstruct_ProjectCurveOnSurface aProjector;
      aProjector.Init(aSurface, aTolerance);
      occ::handle<Geom2d_Curve> aPCurve;
      const double              aFirst = aCurve->FirstParameter(), aLast = aCurve->LastParameter();
      ASSERT_TRUE(aProjector.Perform(aCurve, aFirst, aLast, aPCurve));
      ASSERT_FALSE(aPCurve.IsNull());
      double aMaximum = 0.0;
      for (int i = 0; i <= 300; ++i)
      {
        const double   aParameter = aFirst + (aLast - aFirst) * double(i) / 300.0;
        const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
        aMaximum =
          std::max(aMaximum,
                   aCurve->EvalD0(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())));
      }
      EXPECT_LE(aMaximum, aTolerance);
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_ProjectCurveOnSurfaceBoundaryTest, PeriodicCurveTrimNearContinuityBoundary)
{
  const occ::handle<Geom_BSplineCurve> aCircle =
    GeomConvert::CurveToBSplineCurve(new Geom_Circle(gp_Ax2(), 10.0));
  aCircle->SetPeriodic();
  const int                  aNbPoles = aCircle->NbPoles();
  NCollection_Array2<gp_Pnt> aPoles(1, aNbPoles, 1, 2);
  NCollection_Array2<double> aWeights(1, aNbPoles, 1, 2);
  for (int anIndex = 1; anIndex <= aNbPoles; ++anIndex)
  {
    const gp_Pnt aPole = aCircle->Pole(anIndex);
    for (size_t aV = 0; aV < 2; ++aV)
    {
      aPoles.ChangeAt(static_cast<size_t>(anIndex - 1), aV) =
        gp_Pnt(aPole.X(), aPole.Y(), aV == 0 ? -2.0 : 2.0);
      aWeights.ChangeAt(static_cast<size_t>(anIndex - 1), aV) = aCircle->Weight(anIndex);
    }
  }
  NCollection_Array1<double> aVKnots(1, 2);
  aVKnots.ChangeAt(0) = 0.0;
  aVKnots.ChangeAt(1) = 1.0;
  NCollection_Array1<int> aVMults(1, 2);
  aVMults.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles,
                            aWeights,
                            aCircle->Knots(),
                            aVKnots,
                            aCircle->Multiplicities(),
                            aVMults,
                            aCircle->Degree(),
                            1,
                            true,
                            false);
  const GeomAdaptor_Surface aSurfaceAdaptor(aSurface);
  constexpr double          aTolerance   = 1.0e-6;
  const double              aUResolution = aSurfaceAdaptor.UResolution(aTolerance);
  const double              aVResolution = aSurfaceAdaptor.VResolution(aTolerance);
  for (const double aRadiusScale : std::array<double, 2>{1.0, 1.02})
  {
    const occ::handle<Geom_BSplineCurve> aCurve =
      occ::down_cast<Geom_BSplineCurve>(aCircle->Copy());
    for (int anIndex = 1; anIndex <= aNbPoles; ++anIndex)
    {
      gp_Pnt aPole = aCurve->Pole(anIndex);
      aPole.SetX(aRadiusScale * aPole.X());
      aPole.SetY(aRadiusScale * aPole.Y());
      aPole.SetZ(1.0e-5 * aPole.X());
      aCurve->SetPole(anIndex, aPole);
    }
    const auto aProjectedPoint = [&](const double theParameter) {
      const gp_Pnt aPoint = aCurve->EvalD0(theParameter);
      return gp_Pnt(aPoint.X() / aRadiusScale, aPoint.Y() / aRadiusScale, aPoint.Z());
    };
    for (const int aPeriodShift : std::array<int, 2>{0, -1})
    {
      const double aPeriod       = aCurve->Period();
      const double aNaturalFirst = aCurve->FirstParameter() + aPeriodShift * aPeriod;
      const double aNaturalLast  = aCurve->LastParameter() + aPeriodShift * aPeriod;
      for (const bool isLeading : std::array<bool, 2>{false, true})
      {
        for (const int anUlpCount : std::array<int, 7>{0, -4, -2, -1, 4, 2, 1})
        {
          double       aFirst    = aNaturalFirst;
          double       aLast     = aNaturalLast;
          double&      aTrim     = isLeading ? aFirst : aLast;
          const double aBoundary = aTrim;
          for (int anIndex = 0; anIndex < std::abs(anUlpCount); ++anIndex)
          {
            aTrim =
              std::nextafter(aTrim, anUlpCount < 0 ? aBoundary - aPeriod : aBoundary + aPeriod);
          }
          SCOPED_TRACE(::testing::Message()
                       << "radius=" << aRadiusScale << " period=" << aPeriodShift
                       << " leading=" << isLeading << " ulps=" << anUlpCount);
          ShapeConstruct_ProjectCurveOnSurface aProjector;
          aProjector.Init(aSurface, aTolerance);
          occ::handle<Geom2d_Curve> aPCurve;
          ASSERT_TRUE(aProjector.Perform(aCurve, aFirst, aLast, aPCurve));
          ASSERT_FALSE(aPCurve.IsNull());
          EXPECT_EQ(aPCurve->FirstParameter(), aFirst);
          EXPECT_EQ(aPCurve->LastParameter(), aLast);
          const occ::handle<Geom2d_BSplineCurve> aSpline =
            occ::down_cast<Geom2d_BSplineCurve>(aPCurve);
          ASSERT_FALSE(aSpline.IsNull());
          for (int aKnot = 1; aKnot < aSpline->NbKnots(); ++aKnot)
          {
            EXPECT_GT(aSpline->Knot(aKnot + 1) - aSpline->Knot(aKnot),
                      Epsilon(std::abs(aSpline->Knot(aKnot))));
          }
          for (int aSample = 0; aSample <= 64; ++aSample)
          {
            const double aParameter =
              aSample == 0 ? aFirst
              : aSample == 64
                ? aLast
                : std::clamp(aFirst + (aLast - aFirst) * aSample / 64.0, aFirst, aLast);
            const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
            EXPECT_LE(aProjectedPoint(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
                      aTolerance);
          }
          const double aTailFirst = std::min(aBoundary, aTrim);
          const double aTailLast  = std::max(aBoundary, aTrim);
          for (double aParameter = aTailFirst;; aParameter = std::nextafter(aParameter, aTailLast))
          {
            if (aParameter >= aFirst && aParameter <= aLast)
            {
              const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
              EXPECT_LE(aProjectedPoint(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
                        aTolerance);
            }
            if (aParameter == aTailLast)
            {
              break;
            }
          }
          for (int aKnot = 1; aKnot <= aCurve->NbKnots(); ++aKnot)
          {
            const double aJoin  = aCurve->Knot(aKnot) + aPeriodShift * aPeriod;
            const double aLeft  = std::nextafter(aJoin, aFirst);
            const double aRight = std::nextafter(aJoin, aLast);
            if (aLeft < aFirst || aRight > aLast)
            {
              continue;
            }
            const gp_Pnt2d aUVLeft  = aPCurve->EvalD0(aLeft);
            const gp_Pnt2d aUVRight = aPCurve->EvalD0(aRight);
            EXPECT_LE(std::abs(aUVLeft.X() - aUVRight.X()), aUResolution);
            EXPECT_LE(std::abs(aUVLeft.Y() - aUVRight.Y()), aVResolution);
          }
        }
      }
    }
  }
}

namespace
{
//==================================================================================================

occ::handle<Geom_BSplineCurve> makeSamplingKnotCurve()
{
  NCollection_Array1<gp_Pnt> aPoles(1, 3);
  aPoles.ChangeAt(0) = gp_Pnt(10, 0, 0);
  aPoles.ChangeAt(1) = gp_Pnt(10, 2.5, 0);
  aPoles.ChangeAt(2) = gp_Pnt(10, 5, 1);
  const occ::handle<Geom_BSplineCurve> aCurve =
    GeomConvert::CurveToBSplineCurve(new Geom_BezierCurve(aPoles));
  aCurve->IncreaseDegree(5);
  aCurve->InsertKnot(.5, 2, 0.0, false);
  return aCurve;
}
} // namespace

//==================================================================================================

TEST(ShapeConstruct_SamplingTest, OptionalC3TrimDoesNotAmplifyProjectionNoise)
{
  const occ::handle<Geom_BSplineCurve>       aCurve   = makeSamplingKnotCurve();
  const occ::handle<Geom_CylindricalSurface> aSurface = new Geom_CylindricalSurface(gp_Ax3(), 10.0);
  constexpr double                           aTolerance = 1.e-4;
  for (const bool isLeading : std::array<bool, 2>{false, true})
  {
    for (const int aSteps : std::array<int, 7>{0, -14, -4, -1, 1, 4, 14})
    {
      SCOPED_TRACE(::testing::Message() << "leading=" << isLeading << " steps=" << aSteps);
      double aBound = .5;
      for (int anIndex = 0; anIndex < std::abs(aSteps); ++anIndex)
      {
        aBound = std::nextafter(aBound, aSteps < 0 ? 0.0 : 1.0);
      }
      const double aFirst = isLeading ? aBound : .25, aLast = isLeading ? .75 : aBound;
      ShapeConstruct_ProjectCurveOnSurface aProjector;
      aProjector.Init(aSurface, aTolerance);
      occ::handle<Geom2d_Curve> aPCurve;
      ASSERT_TRUE(aProjector.Perform(aCurve, aFirst, aLast, aPCurve));
      ASSERT_FALSE(aPCurve.IsNull());
      EXPECT_EQ(aPCurve->FirstParameter(), aFirst);
      EXPECT_EQ(aPCurve->LastParameter(), aLast);
      for (int anIndex = 0; anIndex <= 256; ++anIndex)
      {
        const double aParameter =
          anIndex == 256 ? aLast : aFirst + (aLast - aFirst) * anIndex / 256.;
        const gp_Pnt   aPoint = aCurve->EvalD0(aParameter);
        const double   aScale = 10.0 / std::hypot(aPoint.X(), aPoint.Y());
        const gp_Pnt   anExpected(aScale * aPoint.X(), aScale * aPoint.Y(), aPoint.Z());
        const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
        EXPECT_LE(anExpected.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), aTolerance);
      }
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_SamplingTest, FastNarrowCurveKeepsOptionalKnot)
{
  const occ::handle<Geom_BSplineCurve> aCurve = makeSamplingKnotCurve();
  NCollection_Array1<double>           aKnots = aCurve->Knots();
  BSplCLib::Reparametrize(0.0, 1.e-12, aKnots);
  aCurve->SetKnots(aKnots);
  const occ::handle<Geom_CylindricalSurface> aSurface = new Geom_CylindricalSurface(gp_Ax3(), 10.0);
  constexpr double                           aTolerance = 1.e-4;
  const double                               aMiddle    = aCurve->Knot(2);
  GeomAdaptor_Curve                          anAdaptor(aCurve);
  EXPECT_LT(anAdaptor.Resolution(aTolerance), aMiddle);
  ShapeConstruct_ProjectCurveOnSurface aProjector;
  aProjector.Init(aSurface, aTolerance);
  occ::handle<Geom2d_Curve> aPCurve;
  ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, 1.e-12, aPCurve));
  const occ::handle<Geom2d_BSplineCurve> aSpline = occ::down_cast<Geom2d_BSplineCurve>(aPCurve);
  ASSERT_FALSE(aSpline.IsNull());
  bool hasMiddle = false;
  for (const double aKnot : aSpline->Knots())
  {
    hasMiddle = hasMiddle || aKnot == aMiddle;
  }
  EXPECT_TRUE(hasMiddle);
  for (int anIndex = 0; anIndex <= 256; ++anIndex)
  {
    const double   aParameter = 1.e-12 * anIndex / 256.;
    const gp_Pnt   aPoint     = aCurve->EvalD0(aParameter);
    const double   aScale     = 10.0 / std::hypot(aPoint.X(), aPoint.Y());
    const gp_Pnt   anExpected(aScale * aPoint.X(), aScale * aPoint.Y(), aPoint.Z());
    const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
    EXPECT_LE(anExpected.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), aTolerance);
  }
}

//==================================================================================================

TEST(ShapeConstruct_SamplingTest, BoundedProjectionKeepsUnsupportedReferenceSampling)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 2, 1, 2);
  for (size_t aUIndex = 0; aUIndex < 2; ++aUIndex)
  {
    for (size_t aVIndex = 0; aVIndex < 2; ++aVIndex)
    {
      aPoles.ChangeAt(aUIndex, aVIndex) = gp_Pnt(double(aUIndex), double(aVIndex), 0);
    }
  }
  NCollection_Array1<double> aKnots(1, 2);
  aKnots.ChangeAt(0) = 0;
  aKnots.ChangeAt(1) = 1;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aKnots, aKnots, aMults, aMults, 1, 1);
  NCollection_Array1<gp_Pnt> aCurvePoles(1, 2);
  aCurvePoles.ChangeAt(0) = gp_Pnt(-1.e-8, .5, 0);
  aCurvePoles.ChangeAt(1) = gp_Pnt(1.0 - 1.e-8, .5, 0);
  const occ::handle<Geom_BSplineCurve> aCurve =
    GeomConvert::CurveToBSplineCurve(new Geom_BezierCurve(aCurvePoles));
  aCurve->IncreaseDegree(5);
  aCurve->InsertKnot(1.e-8, 2, 0.0, false);
  ShapeConstruct_ProjectCurveOnSurface aProjector;
  aProjector.Init(aSurface, .001);
  occ::handle<Geom2d_Curve> aPCurve;
  ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, 1.0, aPCurve));
  ASSERT_FALSE(aPCurve.IsNull());
  for (int anIndex = 0; anIndex <= 64; ++anIndex)
  {
    const double   aParameter = anIndex / 64.;
    const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
    const gp_Pnt   anExpected(std::max(0.0, aParameter - 1.e-8), .5, 0);
    EXPECT_LE(anExpected.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), .001);
  }
}

namespace
{
//==================================================================================================

occ::handle<Geom_BSplineCurve> makeStoppedCircle(double theRadius, bool theCorner = false)
{
  // Compose a rational quarter circle with q(t) = 4*t^3 - 6*t^2 + 3*t.
  // Its parameter speed vanishes at t = 0.5.
  constexpr std::array<std::array<double, 2>, 7> aCoordinates{{{{1.0, 0.0}},
                                                               {{1.0, 1.0}},
                                                               {{0.4, 0.6}},
                                                               {{1.0, 1.0}},
                                                               {{0.6, 0.4}},
                                                               {{1.0, 1.0}},
                                                               {{0.0, 1.0}}}};
  NCollection_Array1<gp_Pnt>                     aPoles(1, 7);
  NCollection_Array1<double>                     aWeights(1, 7);
  for (size_t anIndex = 0; anIndex < aCoordinates.size(); ++anIndex)
  {
    aPoles.ChangeAt(anIndex) =
      gp_Pnt(theRadius * aCoordinates[anIndex][0], theRadius * aCoordinates[anIndex][1], 0.0);
    aWeights.ChangeAt(anIndex) = anIndex % 2 == 0 ? 1.0 : std::sqrt(0.5);
  }
  NCollection_Array1<double> aKnots(1, 2);
  aKnots.ChangeAt(0) = 0.0;
  aKnots.ChangeAt(1) = 1.0;
  NCollection_Array1<int> aMults(1, 2);
  aMults.Init(7);
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 6);
  aCurve->InsertKnot(0.5, 3, 0.0, false);
  if (theCorner)
  {
    aCurve->InsertKnot(0.25, 6, 0.0, false);
    for (int anIndex = 8; anIndex <= aCurve->NbPoles(); ++anIndex)
    {
      gp_Pnt aPole = aCurve->Pole(anIndex);
      aPole.SetZ(0.1 * (anIndex - 7));
      aCurve->SetPole(anIndex, aPole);
    }
  }
  return aCurve;
}

} // namespace

//==================================================================================================

TEST(ShapeConstruct_GlobalProjectionTest, OptionalKnotKeepsMandatoryCorner)
{
  constexpr double                     aTolerance = 1.e-7;
  const occ::handle<Geom_BSplineCurve> aCurve     = makeStoppedCircle(10.0, true);
  const occ::handle<Geom_Surface>      aSurface =
    new Geom_RectangularTrimmedSurface(new Geom_CylindricalSurface(gp_Ax3(), 10.0),
                                       -0.1,
                                       1.7,
                                       -2.0,
                                       2.0);
  double aLast = .5;
  for (int anIndex = 0; anIndex < 14; ++anIndex)
    aLast = std::nextafter(aLast, 1.0);
  ShapeConstruct_ProjectCurveOnSurface aProjector;
  aProjector.Init(aSurface, aTolerance);
  occ::handle<Geom2d_Curve> aPCurve;
  ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, aLast, aPCurve));
  const occ::handle<Geom2d_BSplineCurve> aBSpline = occ::down_cast<Geom2d_BSplineCurve>(aPCurve);
  ASSERT_FALSE(aBSpline.IsNull());
  bool hasCorner = false;
  for (int anIndex = 1; anIndex <= aBSpline->NbKnots(); ++anIndex)
  {
    if (aBSpline->Knot(anIndex) == .25 && aBSpline->Multiplicity(anIndex) == aBSpline->Degree())
      hasCorner = true;
  }
  EXPECT_TRUE(hasCorner);
  for (int anIndex = 0; anIndex <= 2048; ++anIndex)
  {
    const double   aParameter = anIndex == 2048 ? aLast : aLast * anIndex / 2048.;
    const gp_Pnt   aPoint     = aCurve->EvalD0(aParameter);
    const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
    EXPECT_LE(aPoint.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), aTolerance);
  }
}

//==================================================================================================

TEST(ShapeConstruct_GlobalProjectionTest, OptionalKnotFitsCompleteNormalProjection)
{
  constexpr double                aRadius    = 10.0;
  constexpr double                aTolerance = 1.e-7;
  const occ::handle<Geom_Surface> aSurface =
    new Geom_RectangularTrimmedSurface(new Geom_CylindricalSurface(gp_Ax3(), aRadius),
                                       -0.1,
                                       1.7,
                                       -2.0,
                                       2.0);
  ShapeAnalysis_Surface aAnalysis(aSurface);
  EXPECT_FALSE(aAnalysis.IsUClosed(aTolerance));
  EXPECT_FALSE(aAnalysis.IsVClosed(aTolerance));
  for (const double anOffset : std::array<double, 2>{0.0, 0.2})
  {
    const occ::handle<Geom_BSplineCurve> aCurve = makeStoppedCircle(aRadius + anOffset);
    for (const bool isLeading : std::array<bool, 2>{false, true})
    {
      double aBound = 0.5;
      for (int anIndex = 0; anIndex < 14; ++anIndex)
      {
        aBound = std::nextafter(aBound, isLeading ? 0.0 : 1.0);
      }
      const double aFirst = isLeading ? aBound : 0.0, aLast = isLeading ? 1.0 : aBound;
      ShapeConstruct_ProjectCurveOnSurface aProjector;
      aProjector.Init(aSurface, aTolerance);
      occ::handle<Geom2d_Curve> aPCurve;
      ASSERT_TRUE(aProjector.Perform(aCurve, aFirst, aLast, aPCurve));
      ASSERT_FALSE(aPCurve.IsNull());
      EXPECT_EQ(aPCurve->FirstParameter(), aFirst);
      EXPECT_EQ(aPCurve->LastParameter(), aLast);
      double aMaximum = 0.0;
      for (int anIndex = 0; anIndex <= 2048; ++anIndex)
      {
        const double aParameter =
          anIndex == 2048 ? aLast : aFirst + (aLast - aFirst) * anIndex / 2048.0;
        const gp_Pnt aPoint = aCurve->EvalD0(aParameter);
        EXPECT_NEAR(std::hypot(aPoint.X(), aPoint.Y()), aRadius + anOffset, 1.e-12);
        const gp_Pnt   anExpected(aPoint.X() * aRadius / (aRadius + anOffset),
                                aPoint.Y() * aRadius / (aRadius + anOffset),
                                0.0);
        const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
        aMaximum = std::max(aMaximum, anExpected.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())));
      }
      EXPECT_LE(aMaximum, aTolerance) << "offset=" << anOffset << " leading=" << isLeading;
    }
  }
}

TEST(ShapeConstruct_GlobalProjectionTest, ClosedSurfaceKeepsSeamBranch)
{
  const occ::handle<Geom_Surface>      aSurface = new Geom_CylindricalSurface(gp_Ax3(), 10.0);
  const occ::handle<Geom_BSplineCurve> aCurve   = makeStoppedCircle(10.0);
  aCurve->Rotate(gp_Ax1(gp::Origin(), gp::DZ()), -0.25 * M_PI);
  double aLast = 0.5;
  for (int anIndex = 0; anIndex < 14; ++anIndex)
  {
    aLast = std::nextafter(aLast, 1.0);
  }
  ShapeConstruct_ProjectCurveOnSurface aProjector;
  aProjector.Init(aSurface, 1.e-3);
  for (const int aMode : std::array<int, 3>{-1, 0, 1})
  {
    aProjector.AdjustOverDegenMode() = aMode;
    for (int aRepeat = 0; aRepeat < 2; ++aRepeat)
    {
      occ::handle<Geom2d_Curve> aPCurve;
      ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, aLast, aPCurve));
      ASSERT_FALSE(aPCurve.IsNull());
      const occ::handle<Geom2d_BSplineCurve> aSpline = occ::down_cast<Geom2d_BSplineCurve>(aPCurve);
      ASSERT_FALSE(aSpline.IsNull());
      EXPECT_NEAR(aPCurve->EvalD0(0.0).X(), 1.75 * M_PI, 1.e-6);
      EXPECT_NEAR(aPCurve->EvalD0(aLast).X(), 2.0 * M_PI, 1.e-6);
      for (int anIndex = 0; anIndex <= 256; ++anIndex)
      {
        const double   aParameter = anIndex == 256 ? aLast : aLast * anIndex / 256.0;
        const gp_Pnt   aSource    = aCurve->EvalD0(aParameter);
        const double   aScale     = 10.0 / std::hypot(aSource.X(), aSource.Y());
        const gp_Pnt   aReference(aScale * aSource.X(), aScale * aSource.Y(), aSource.Z());
        const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
        EXPECT_LE(aReference.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), 1.e-3);
      }
    }
  }
}

TEST(ShapeConstruct_GlobalProjectionTest, ClosedInteriorFitKeepsCachedBranch)
{
  const occ::handle<Geom_Surface>      aSurface = new Geom_CylindricalSurface(gp_Ax3(), 10.0);
  const occ::handle<Geom_BSplineCurve> aCurve   = makeStoppedCircle(10.2);
  aCurve->Rotate(gp_Ax1(gp::Origin(), gp::DZ()), 0.3);
  double aLast = 0.5;
  for (int anIndex = 0; anIndex < 14; ++anIndex)
  {
    aLast = std::nextafter(aLast, 1.0);
  }
  ShapeConstruct_ProjectCurveOnSurface aProjector;
  aProjector.Init(aSurface, 1.e-7);
  for (int aRepeat = 0; aRepeat < 2; ++aRepeat)
  {
    occ::handle<Geom2d_Curve> aPCurve;
    ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, aLast, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    EXPECT_NEAR(aPCurve->EvalD0(0.0).X(), 0.3, 1.e-8);
    EXPECT_NEAR(aPCurve->EvalD0(aLast).X(), 0.3 + 0.25 * M_PI, 1.e-8);
    for (int anIndex = 0; anIndex <= 2048; ++anIndex)
    {
      const double   aParameter = anIndex == 2048 ? aLast : aLast * anIndex / 2048.0;
      const gp_Pnt   aPoint     = aCurve->EvalD0(aParameter);
      const gp_Pnt   aReference(aPoint.X() / 1.02, aPoint.Y() / 1.02, aPoint.Z());
      const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
      EXPECT_LE(aReference.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), 1.e-7);
    }
  }
}

TEST(ShapeConstruct_GlobalProjectionTest, C0StartKeepsNearSurfaceProjection)
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  for (size_t i = 0; i < 3; ++i)
  {
    const double aU = static_cast<double>(i) - 1.0;
    for (size_t j = 0; j < 2; ++j)
      aPoles.ChangeAt(i, j) = gp_Pnt(aU, j == 0 ? -1.0 : 1.0, 2.0 * std::abs(aU));
  }
  const double                     aUValues[] = {-1.0, 0.0, 1.0}, aVValues[] = {-1.0, 1.0};
  const int                        aUMValues[] = {2, 1, 2}, aVMValues[] = {2, 2};
  const NCollection_Array1<double> aUKnots(aUValues[0], 1, 3), aVKnots(aVValues[0], 1, 2);
  const NCollection_Array1<int>    aUMults(aUMValues[0], 1, 3), aVMults(aVMValues[0], 1, 2);
  const occ::handle<Geom_Surface>  aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1);
  NCollection_Array1<gp_Pnt> aCurvePoles(1, 4);
  for (size_t i = 0; i < 4; ++i)
  {
    const double aT         = static_cast<double>(i) / 3.0;
    aCurvePoles.ChangeAt(i) = gp_Pnt(-aT, 0.0, 2.0 * aT);
  }
  const double                         aKValues[] = {0.0, 1.0};
  const int                            aMValues[] = {4, 4};
  const NCollection_Array1<double>     aKnots(aKValues[0], 1, 2);
  const NCollection_Array1<int>        aMults(aMValues[0], 1, 2);
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aCurvePoles, aKnots, aMults, 3);
  aCurve->InsertKnot(0.5, 1, 0.0);
  double aLast = 0.5;
  for (int i = 0; i < 14; ++i)
    aLast = std::nextafter(aLast, 1.0);
  ShapeConstruct_ProjectCurveOnSurface aProjector;
  aProjector.Init(aSurface, 1.e-6);
  occ::handle<Geom2d_Curve> aPCurve;
  ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, aLast, aPCurve));
  ASSERT_FALSE(aPCurve.IsNull());
  for (int i = 0; i <= 256; ++i)
  {
    const double   aT  = i == 256 ? aLast : aLast * i / 256.0;
    const gp_Pnt2d aUV = aPCurve->EvalD0(aT);
    EXPECT_LE(aCurve->EvalD0(aT).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), 0.5e-6);
    EXPECT_LE(aUV.X(), 1.e-6);
  }
}

namespace
{
//==================================================================================================

occ::handle<Geom_BSplineCurve> makeStoppedClosedTurn(const double theRotation = 0.0)
{
  // Five stopped quarters allow trimming one complete turn at the stationary points.
  constexpr std::array<std::array<double, 2>, 7> aCoordinates{{{{1.0, 0.0}},
                                                               {{1.0, 1.0}},
                                                               {{0.4, 0.6}},
                                                               {{1.0, 1.0}},
                                                               {{0.6, 0.4}},
                                                               {{1.0, 1.0}},
                                                               {{0.0, 1.0}}}};
  NCollection_Array1<gp_Pnt>                     aPoles(1, 31);
  NCollection_Array1<double>                     aWeights(1, 31);
  NCollection_Array1<double>                     aKnots(1, 6);
  NCollection_Array1<int>                        aMults(1, 6);
  aMults.Init(6);
  aMults.ChangeAt(0) = aMults.ChangeAt(5) = 7;
  for (int aQuarter = 0; aQuarter < 5; ++aQuarter)
  {
    aKnots(aQuarter + 1) = double(aQuarter);
    for (size_t anIndex = 0; anIndex < aCoordinates.size(); ++anIndex)
    {
      double aX = aCoordinates[anIndex][0], aY = aCoordinates[anIndex][1];
      for (int aRotation = 0; aRotation < aQuarter % 4; ++aRotation)
      {
        const double aPreviousX = aX;
        aX                      = -aY;
        aY                      = aPreviousX;
      }
      const size_t aPoleIndex       = size_t(aQuarter) * 6 + anIndex;
      aPoles.ChangeAt(aPoleIndex)   = gp_Pnt(10.2 * aX, 10.2 * aY, 0.0);
      aWeights.ChangeAt(aPoleIndex) = anIndex % 2 == 0 ? 1.0 : std::sqrt(0.5);
    }
  }
  aKnots.ChangeAt(5) = 5.0;
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aPoles, aWeights, aKnots, aMults, 6);

  for (int aQuarter = 0; aQuarter < 5; ++aQuarter)
  {
    aCurve->InsertKnot(aQuarter + 0.5, 3, 0.0, false);
  }
  aCurve->Rotate(gp_Ax1(gp::Origin(), gp::DZ()), -0.25 * std::acos(-1.0) + theRotation);
  return aCurve;
}
} // namespace

//==================================================================================================

TEST(ShapeConstruct_GlobalProjectionTest, ClosedAdaptiveFitKeepsEndpointCache)
{
  const double                    aPeriod   = 2.0 * std::acos(-1.0);
  const occ::handle<Geom_Surface> aCylinder = new Geom_CylindricalSurface(gp_Ax3(), 10.0);
  const occ::handle<Geom_Surface> aSpline   = GeomConvert::SurfaceToBSplineSurface(
    new Geom_RectangularTrimmedSurface(aCylinder, 0.0, aPeriod, -1.0, 1.0));
  const occ::handle<Geom_BSplineCurve> aCurve = makeStoppedClosedTurn();
  NCollection_Array1<gp_Pnt>           aSidePoles(1, 2);
  aSidePoles.ChangeAt(0) = aCurve->EvalD0(0.5);
  aSidePoles.ChangeAt(1) = aSidePoles.At(0).Translated(gp_Vec(0.0, 0.0, 0.5));
  const occ::handle<Geom_BSplineCurve> aSide =
    GeomConvert::CurveToBSplineCurve(new Geom_BezierCurve(aSidePoles));
  double aLast = 4.5;
  for (int anIndex = 0; anIndex < 14; ++anIndex)
  {
    aLast = std::nextafter(aLast, 5.0);
  }
  ASSERT_LE(aCurve->EvalD0(0.5).Distance(aCurve->EvalD0(aLast)), Precision::Confusion());
  for (const occ::handle<Geom_Surface>& aSurface :
       std::array<occ::handle<Geom_Surface>, 2>{aCylinder, aSpline})
  {
    SCOPED_TRACE(aSurface == aCylinder ? "analytic" : "bspline");
    for (const double aTolerance : std::array<double, 3>{1.e-3, 1.e-5, 1.e-7})
    {
      SCOPED_TRACE(aTolerance);
      ShapeConstruct_ProjectCurveOnSurface aProjector;
      aProjector.Init(aSurface, aTolerance);
      for (int aRepeat = 0; aRepeat < 4; ++aRepeat)
      {
        SCOPED_TRACE(aRepeat);
        const double aFirst = aRepeat == 2 ? 0.0 : 0.5, anEnd = aRepeat == 2 ? 1.0 : aLast;
        const occ::handle<Geom_BSplineCurve>& aSourceCurve = aRepeat == 2 ? aSide : aCurve;
        occ::handle<Geom2d_Curve>             aPCurve;
        ASSERT_TRUE(aProjector.Perform(aSourceCurve, aFirst, anEnd, aPCurve)) << aRepeat;
        ASSERT_FALSE(aPCurve.IsNull());
        if (aRepeat != 2)
        {
          EXPECT_NEAR(aPCurve->EvalD0(anEnd).X() - aPCurve->EvalD0(aFirst).X(),
                      aPeriod,
                      Precision::PConfusion());
        }
        for (int anIndex = 0; anIndex <= 256; ++anIndex)
        {
          const double aParameter =
            anIndex == 256 ? anEnd : aFirst + (anEnd - aFirst) * anIndex / 256.0;
          const gp_Pnt   aSource = aSourceCurve->EvalD0(aParameter);
          const gp_Pnt   aReference(aSource.X() / 1.02, aSource.Y() / 1.02, aSource.Z());
          const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
          EXPECT_LE(aReference.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), aTolerance)
            << aParameter;
        }
      }
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_GlobalProjectionTest, ClosedAdaptiveFitKeepsSeamChart)
{
  const double                    aPeriod    = 2.0 * std::acos(-1.0);
  constexpr double                aTolerance = 1.e-3;
  const occ::handle<Geom_Surface> aCylinder  = new Geom_CylindricalSurface(gp_Ax3(), 10.0);
  const occ::handle<Geom_Surface> aSpline    = GeomConvert::SurfaceToBSplineSurface(
    new Geom_RectangularTrimmedSurface(aCylinder, 0.0, aPeriod, -1.0, 1.0));
  double aLast = 4.5;
  for (int anIndex = 0; anIndex < 14; ++anIndex)
  {
    aLast = std::nextafter(aLast, 5.0);
  }
  const std::array<std::pair<occ::handle<Geom_Surface>, double>, 4> aCases = {
    std::make_pair(aCylinder, 1.e-14),
    std::make_pair(aSpline, -1.e-14),
    std::make_pair(aSpline, 0.0),
    std::make_pair(aSpline, 1.e-14)};
  for (const auto& [aSurface, aRotation] : aCases)
  {
    SCOPED_TRACE(aRotation);
    const occ::handle<Geom_BSplineCurve> aCurve = makeStoppedClosedTurn(aRotation);
    {
      SCOPED_TRACE(aSurface == aCylinder ? "analytic" : "bspline");
      ShapeConstruct_ProjectCurveOnSurface aProjector;
      aProjector.Init(aSurface, aTolerance);
      for (int aRepeat = 0; aRepeat < 2; ++aRepeat)
      {
        SCOPED_TRACE(aRepeat);
        occ::handle<Geom2d_Curve> aPCurve;
        ASSERT_TRUE(aProjector.Perform(aCurve, 0.5, aLast, aPCurve));
        ASSERT_FALSE(aPCurve.IsNull());
        EXPECT_EQ(aPCurve->FirstParameter(), 0.5);
        EXPECT_EQ(aPCurve->LastParameter(), aLast);
        EXPECT_NEAR(aPCurve->EvalD0(aLast).X() - aPCurve->EvalD0(0.5).X(),
                    aPeriod,
                    Precision::PConfusion());
        for (int anIndex = 0; anIndex <= 256; ++anIndex)
        {
          const double aParameter = anIndex == 256 ? aLast : 0.5 + (aLast - 0.5) * anIndex / 256.0;
          const gp_Pnt aSource    = aCurve->EvalD0(aParameter);
          const gp_Pnt aReference(aSource.X() / 1.02, aSource.Y() / 1.02, aSource.Z());
          const gp_Pnt2d aUV = aPCurve->EvalD0(aParameter);
          EXPECT_LE(aReference.Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), aTolerance)
            << aParameter;
        }
      }
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_GlobalProjectionTest, ClosedSamplingBoundaryKeepsWinding)
{
  const double                    aPeriod  = 2.0 * std::acos(-1.0);
  const occ::handle<Geom_Surface> aSurface = GeomConvert::SurfaceToBSplineSurface(
    new Geom_RectangularTrimmedSurface(new Geom_CylindricalSurface(gp_Ax3(), 10.0),
                                       0.0,
                                       aPeriod,
                                       -1.0,
                                       1.0));
  for (const bool isReversed : std::array<bool, 2>{false, true})
  {
    SCOPED_TRACE(isReversed);
    const occ::handle<Geom_BSplineCurve> aCurve = makeStoppedClosedTurn();
    if (isReversed)
    {
      aCurve->Reverse();
    }
    ShapeConstruct_ProjectCurveOnSurface aProjector;
    aProjector.Init(aSurface, 1.e-7);
    for (int aRepeat = 0; aRepeat < 2; ++aRepeat)
    {
      occ::handle<Geom2d_Curve> aPCurve;
      ASSERT_TRUE(aProjector.Perform(aCurve, 0.5, 4.5, aPCurve));
      ASSERT_FALSE(aPCurve.IsNull());
      EXPECT_NEAR(aPCurve->EvalD0(4.5).X() - aPCurve->EvalD0(0.5).X(),
                  isReversed ? -aPeriod : aPeriod,
                  Precision::PConfusion());
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_GlobalProjectionTest, ReversedPeriodicBoundaryWithDifferentKnotRanges)
{
  // The three rational arcs share their control points with the end of the ruled surface.
  const double aSourceKnots[]    = {0.0, 0.33333333333, 0.66666666667, 1.0};
  const double aSurfaceKnots[]   = {0.0, 43.30127019, 86.60254038, 129.90381057};
  const double aVKnots[]         = {0.0, 1.0};
  const int    aMultiplicities[] = {2, 2, 2, 2};
  const double aX[] =
    {-511.685841, -490.03520591, -500.86052345, -511.685841, -522.51115855, -533.33647609};
  const double               aZ[] = {64.0, 64.0, 82.75, 101.5, 82.75, 64.0};
  NCollection_Array1<gp_Pnt> aCurvePoles(1, 6);
  NCollection_Array1<double> aCurveWeights(1, 6);
  NCollection_Array2<gp_Pnt> aSurfacePoles(1, 6, 1, 2);
  NCollection_Array2<double> aSurfaceWeights(1, 6, 1, 2);
  for (size_t i = 0; i < aCurvePoles.Size(); ++i)
  {
    aCurvePoles.ChangeAt(i)   = gp_Pnt(aX[i], 1024.0, aZ[i]);
    aCurveWeights.ChangeAt(i) = i % 2 == 0 ? 1.0 : 0.5;
    const size_t j            = (aCurvePoles.Size() - i) % aCurvePoles.Size();
    for (size_t v = 0; v < 2; ++v)
    {
      aSurfacePoles.ChangeAt(j, v)   = aCurvePoles.At(i).Translated(gp_Vec(0, 1.0 - v, 0));
      aSurfaceWeights.ChangeAt(j, v) = aCurveWeights.At(i);
    }
  }
  const NCollection_Array1<int>        aMults(aMultiplicities[0], 1, 4);
  const occ::handle<Geom_BSplineCurve> aCurve =
    new Geom_BSplineCurve(aCurvePoles,
                          aCurveWeights,
                          NCollection_Array1<double>(aSourceKnots[0], 1, 4),
                          aMults,
                          2,
                          true);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aSurfacePoles,
                            aSurfaceWeights,
                            NCollection_Array1<double>(aSurfaceKnots[0], 1, 4),
                            NCollection_Array1<double>(aVKnots[0], 1, 2),
                            aMults,
                            NCollection_Array1<int>(aMultiplicities[0], 1, 2),
                            2,
                            1,
                            true,
                            false);
  constexpr double                     aTolerance = 2.e-12;
  ShapeConstruct_ProjectCurveOnSurface aProjector;
  for (const double aFirst : {0.0, std::nextafter(aSourceKnots[1], 0.0)})
  {
    SCOPED_TRACE(aFirst);
    aProjector.Init(aSurface, aTolerance);
    occ::handle<Geom2d_Curve> aPCurve;
    ASSERT_TRUE(aProjector.Perform(aCurve, aFirst, 1.0, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    EXPECT_DOUBLE_EQ(aPCurve->FirstParameter(), aFirst);
    EXPECT_DOUBLE_EQ(aPCurve->LastParameter(), 1.0);
    const double aWinding = aFirst == 0.0 ? aSurface->UPeriod() : aSurfaceKnots[2];
    EXPECT_NEAR(aPCurve->EvalD0(aFirst).X() - aPCurve->EvalD0(1.0).X(), aWinding, aTolerance);
    double aMaxDistance = 0.0;
    for (int i = 0; i <= 256; ++i)
    {
      const double   t   = aFirst + (1.0 - aFirst) * (i / 256.0);
      const gp_Pnt2d aUV = aPCurve->EvalD0(t);
      aMaxDistance =
        std::max(aMaxDistance, aSurface->EvalD0(aUV.X(), aUV.Y()).Distance(aCurve->EvalD0(t)));
    }
    // Two rational evaluations near Y = 1025 add coordinate rounding to the fit error.
    const double aRounding = 8.0 * Epsilon(1025.0);
    EXPECT_LE(aMaxDistance, aTolerance + aRounding);
  }
}

//==================================================================================================

namespace
{
// Returns maximum distance between curve and its pcurve at equal parameters.
double maxPCurveDistance(const Geom_Curve&   theCurve,
                         const Geom_Surface& theSurface,
                         const Geom2d_Curve& thePCurve,
                         const double        theFirst,
                         const double        theLast)
{
  double aMaxDistance = 0.0;
  for (int i = 0; i <= 1000; ++i)
  {
    const double   aParameter = theFirst + (theLast - theFirst) * (i / 1000.0);
    const gp_Pnt2d aUV        = thePCurve.EvalD0(aParameter);
    aMaxDistance =
      std::max(aMaxDistance,
               theCurve.EvalD0(aParameter).Distance(theSurface.EvalD0(aUV.X(), aUV.Y())));
  }
  return aMaxDistance;
}
} // namespace

//==================================================================================================

TEST(ShapeConstruct_SurfaceJoinTest, CurveAcrossConeTipHole_FollowsHoleBoundary)
{
  // Half cone made of two arcs in V, with small hole at its tip.
  constexpr double                aHoleRadius = 1.0e-3;
  constexpr double                aBaseRadius = 30.0;
  constexpr std::array<double, 5> aX{1.0, 1.0, 0.0, -1.0, -1.0};
  constexpr std::array<double, 5> aY{0.0, 1.0, 1.0, 1.0, 0.0};
  NCollection_Array2<gp_Pnt>      aPoles(1, 2, 1, 5);
  NCollection_Array2<double>      aWeights(1, 2, 1, 5);
  for (size_t i = 0; i < 2; ++i)
  {
    const double aRadius = i == 0 ? aHoleRadius : aBaseRadius;
    for (size_t j = 0; j < 5; ++j)
    {
      aPoles.ChangeAt(i, j)   = gp_Pnt(aRadius * aX[j], aRadius * aY[j], static_cast<double>(i));
      aWeights.ChangeAt(i, j) = j % 2 == 0 ? 1.0 : std::sqrt(0.5);
    }
  }
  NCollection_Array1<double> aUKnots(1, 2), aVKnots(1, 3);
  NCollection_Array1<int>    aUMults(1, 2), aVMults(1, 3);
  aUKnots.ChangeAt(0) = 0.0;
  aUKnots.ChangeAt(1) = 1.0;
  aVKnots.ChangeAt(0) = 0.0;
  aVKnots.ChangeAt(1) = 0.5;
  aVKnots.ChangeAt(2) = 1.0;
  aUMults.Init(2);
  aVMults.ChangeAt(0) = 3;
  aVMults.ChangeAt(1) = 2;
  aVMults.ChangeAt(2) = 3;
  const occ::handle<Geom_Surface> aSurface =
    new Geom_BSplineSurface(aPoles, aWeights, aUKnots, aVKnots, aUMults, aVMults, 1, 2);

  // Line starts on side V = 1, crosses hole and continues along side V = 0.
  const gp_Pnt                  aStart(-aHoleRadius, 0.0, 0.0);
  const gp_Pnt                  anEnd(aBaseRadius, 0.0, 1.0);
  const occ::handle<Geom_Curve> aLine   = new Geom_Line(aStart, gp_Dir(gp_Vec(aStart, anEnd)));
  const double                  aLength = aStart.Distance(anEnd);
  for (const double aPrecision : {1.0e-7, 1.0e-5, 1.0e-4, 5.0e-4})
  {
    SCOPED_TRACE(aPrecision);
    ShapeConstruct_ProjectCurveOnSurface aProjector;
    aProjector.Init(aSurface, aPrecision);
    occ::handle<Geom2d_Curve> aPCurve;
    ASSERT_TRUE(aProjector.Perform(aLine, 0.0, aLength, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    // Points of hole boundary are within its diameter from line.
    EXPECT_LE(maxPCurveDistance(*aLine, *aSurface, *aPCurve, 0.0, aLength), 2.0 * aHoleRadius);
  }
}

//==================================================================================================

TEST(ShapeConstruct_SurfaceJoinTest, CollapsedBoundarySpan_DoesNotThrow)
{
  // Boundary V = 1 is one point for U in [0, 1]. Curve starts at this point.
  constexpr double           aLength = 17.0;
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 2);
  aPoles.ChangeAt(0, 0) = gp_Pnt(-5.0, -5.0, 0.0);
  aPoles.ChangeAt(1, 0) = gp_Pnt(0.0, -5.0, 0.0);
  aPoles.ChangeAt(2, 0) = gp_Pnt(aLength, -5.0, 0.0);
  aPoles.ChangeAt(0, 1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles.ChangeAt(1, 1) = gp_Pnt(0.0, 0.0, 0.0);
  aPoles.ChangeAt(2, 1) = gp_Pnt(aLength, 0.0, 0.0);
  NCollection_Array1<double> aUKnots(1, 3), aVKnots(1, 2);
  NCollection_Array1<int>    aUMults(1, 3), aVMults(1, 2);
  for (size_t i = 0; i < 3; ++i)
  {
    aUKnots.ChangeAt(i) = static_cast<double>(i);
    aUMults.ChangeAt(i) = i == 1 ? 1 : 2;
  }
  aVKnots.ChangeAt(0) = 0.0;
  aVKnots.ChangeAt(1) = 1.0;
  aVMults.Init(2);
  const occ::handle<Geom_Surface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 1, 1);
  NCollection_Array1<gp_Pnt> aCurvePoles(1, 2);
  aCurvePoles.ChangeAt(0)              = aPoles.At(1, 1);
  aCurvePoles.ChangeAt(1)              = aPoles.At(2, 1);
  const occ::handle<Geom_Curve> aCurve = new Geom_BSplineCurve(aCurvePoles, aVKnots, aVMults, 1);
  for (const double aPrecision : {1.0e-5, 1.0e-3, 1.0e-2, 2.0e-2, 5.0e-2, 1.0e-1})
  {
    SCOPED_TRACE(aPrecision);
    ShapeConstruct_ProjectCurveOnSurface aProjector;
    aProjector.Init(aSurface, aPrecision);
    occ::handle<Geom2d_Curve> aPCurve;
    bool                      isDone = false;
    ASSERT_NO_THROW(isDone = aProjector.Perform(aCurve, 0.0, 1.0, aPCurve));
    ASSERT_TRUE(isDone);
    ASSERT_FALSE(aPCurve.IsNull());
    EXPECT_LE(maxPCurveDistance(*aCurve, *aSurface, *aPCurve, 0.0, 1.0), Precision::Confusion());
  }
}

//==================================================================================================

TEST(ShapeConstruct_SurfaceJoinTest, LocalSolutionNearJoin_DoesNotMoveAwayFromCurve)
{
  // Ruled strip with sharp turn at U = 8. Local search can stop on wrong side of it.
  constexpr std::array<std::array<double, 3>, 22> aSurfaceData{
    {{45.843369, -11.449886, 1.012386},  {45.857247, -11.469891, 0.987933},
     {45.837112, -11.454728, 0.470230},  {45.864022, -11.483094, 0.661076},
     {45.841577, -11.461631, 0.313559},  {45.846267, -11.469477, -0.008650},
     {45.846179, -11.469359, 0.002198},  {45.858038, -11.485279, -1.445133},
     {45.828794, -11.425832, -0.334586}, {45.825530, -11.406774, -1.745359},
     {45.797246, -11.339401, -1.758341}, {39.118670, -17.695357, 1.296178},
     {39.126683, -17.711817, 0.992261},  {39.128946, -17.746192, 0.735844},
     {39.135993, -17.729670, 0.510067},  {39.136252, -17.731994, 0.049609},
     {39.136142, -17.731490, 0.125035},  {39.135560, -17.715540, 0.820176},
     {39.133068, -17.793927, -3.481582}, {39.117550, -17.620428, 1.064674},
     {39.103188, -17.635937, -3.150703}, {39.079808, -17.499036, -2.516881}}};
  constexpr std::array<std::array<double, 3>, 6> aCurveData{{{45.846224, -11.456354, 0.913204},
                                                             {45.850791, -11.466920, 0.731044},
                                                             {45.852255, -11.471411, 0.548449},
                                                             {45.849689, -11.469925, 0.365512},
                                                             {45.843768, -11.465145, 0.182347},
                                                             {45.846156, -11.469285, 0.000002}}};
  NCollection_Array2<gp_Pnt>                     aPoles(1, 11, 1, 2);
  for (size_t i = 0; i < 11; ++i)
  {
    for (size_t j = 0; j < 2; ++j)
    {
      const std::array<double, 3>& aPole = aSurfaceData[j * 11 + i];
      aPoles.ChangeAt(i, j)              = gp_Pnt(aPole[0], aPole[1], aPole[2]);
    }
  }
  NCollection_Array1<gp_Pnt> aCurvePoles(1, 6);
  for (size_t i = 0; i < 6; ++i)
  {
    aCurvePoles.ChangeAt(i) = gp_Pnt(aCurveData[i][0], aCurveData[i][1], aCurveData[i][2]);
  }
  NCollection_Array1<double> aUKnots(1, 3), aVKnots(1, 2), aCurveKnots(1, 2);
  NCollection_Array1<int>    aUMults(1, 3), aVMults(1, 2), aCurveMults(1, 2);
  for (size_t i = 0; i < 3; ++i)
  {
    aUKnots.ChangeAt(i) = 7.0 + static_cast<double>(i);
    aUMults.ChangeAt(i) = i == 1 ? 5 : 6;
  }
  aVKnots.ChangeAt(0) = 0.0;
  aVKnots.ChangeAt(1) = 1.0;
  aVMults.Init(2);
  aCurveKnots.ChangeAt(0) = 6.4;
  aCurveKnots.ChangeAt(1) = 7.0;
  aCurveMults.Init(6);
  const occ::handle<Geom_Surface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 5, 1);
  const occ::handle<Geom_Curve> aCurve =
    new Geom_BSplineCurve(aCurvePoles, aCurveKnots, aCurveMults, 5);
  for (const double aPrecision : {0.02, 0.05})
  {
    SCOPED_TRACE(aPrecision);
    ShapeConstruct_ProjectCurveOnSurface aProjector;
    aProjector.Init(aSurface, aPrecision);
    occ::handle<Geom2d_Curve> aPCurve;
    ASSERT_TRUE(aProjector.Perform(aCurve, 6.4, 7.0, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    EXPECT_LE(maxPCurveDistance(*aCurve, *aSurface, *aPCurve, 6.4, 7.0), aPrecision);
  }
}

//==================================================================================================

TEST(ShapeConstruct_SurfaceJoinTest, OffSurfaceCurveCrossesOpenCorner)
{
  // Surface is a corner with edge at X = 0. Curve crosses it at constant height,
  // so its projection jumps over edge. Turn above right angle is a fold.
  constexpr double           aPrecision = 1.e-4;
  constexpr double           anOffset   = 0.2;
  NCollection_Array1<double> aJoinKnots(1, 3), aLinearKnots(1, 2);
  NCollection_Array1<int>    aJoinMults(1, 3), aLinearMults(1, 2);
  aJoinKnots.ChangeAt(0)   = 0.0;
  aJoinKnots.ChangeAt(1)   = 0.5;
  aJoinKnots.ChangeAt(2)   = 1.0;
  aLinearKnots.ChangeAt(0) = 0.0;
  aLinearKnots.ChangeAt(1) = 1.0;
  aJoinMults.Init(2);
  aJoinMults.ChangeAt(1) = 1;
  aLinearMults.Init(2);
  for (const bool isU : {false, true})
  {
    for (const double aTurn : {2.0, 14.0, 60.0, 120.0})
    {
      SCOPED_TRACE(isU);
      SCOPED_TRACE(aTurn);
      const double               aSlope = std::tan(0.5 * aTurn * M_PI / 180.0);
      NCollection_Array2<gp_Pnt> aPoles(1, isU ? 3 : 2, 1, isU ? 2 : 3);
      for (size_t aJoinIndex = 0; aJoinIndex < 3; ++aJoinIndex)
      {
        for (size_t aLinearIndex = 0; aLinearIndex < 2; ++aLinearIndex)
        {
          const double anX = double(aJoinIndex) - 1.0;
          aPoles.ChangeAt(isU ? aJoinIndex : aLinearIndex, isU ? aLinearIndex : aJoinIndex) =
            gp_Pnt(anX, double(aLinearIndex), aSlope * std::abs(anX));
        }
      }
      const occ::handle<Geom_BSplineSurface> aSurface =
        new Geom_BSplineSurface(aPoles,
                                isU ? aJoinKnots : aLinearKnots,
                                isU ? aLinearKnots : aJoinKnots,
                                isU ? aJoinMults : aLinearMults,
                                isU ? aLinearMults : aJoinMults,
                                1,
                                1);
      const double               aHeight = anOffset + 0.31 * aSlope;
      NCollection_Array1<gp_Pnt> aCurvePoles(1, 2);
      aCurvePoles.ChangeAt(0) = gp_Pnt(-0.3, 0.2, aHeight);
      aCurvePoles.ChangeAt(1) = gp_Pnt(0.31, 0.7, aHeight);
      const occ::handle<Geom_BSplineCurve> aCurve =
        GeomConvert::CurveToBSplineCurve(new Geom_BezierCurve(aCurvePoles));
      ShapeConstruct_ProjectCurveOnSurface aProjector;
      aProjector.Init(aSurface, aPrecision);
      occ::handle<Geom2d_Curve> aPCurve;
      const bool                isDone = aProjector.Perform(aCurve, 0.0, 1.0, aPCurve);
      if (aTurn > 90.0)
      {
        EXPECT_FALSE(isDone);
        EXPECT_TRUE(aPCurve.IsNull());
        continue;
      }
      ASSERT_TRUE(isDone);
      ASSERT_FALSE(aPCurve.IsNull());
      // Largest distance is from curve to corner edge. Spline passes jump of projection
      // with overshoot below 1/8 of its size.
      const double aJump = 2.0 * aHeight * std::sin(0.5 * aTurn * M_PI / 180.0);
      for (int anIndex = 0; anIndex <= 1000; ++anIndex)
      {
        const double   aParameter = anIndex / 1000.0;
        const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
        EXPECT_LE(aCurve->EvalD0(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
                  aHeight + aJump / 8.0 + 10.0 * aPrecision);
      }
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_SurfaceJoinTest, CurveEndingJustBehindFastJoin)
{
  // Flat surface, its U speed is about 0.004 before join and 300 after it.
  // Curve ends behind join at distance below precision.
  constexpr double                aPrecision = 2.e-4;
  constexpr std::array<double, 5> aXValues{-0.04, -0.001, 0.0, 75.0, 150.0};
  NCollection_Array2<gp_Pnt>      aPoles(1, 5, 1, 2);
  for (size_t aUIndex = 0; aUIndex < aXValues.size(); ++aUIndex)
  {
    aPoles.ChangeAt(aUIndex, 0) = gp_Pnt(aXValues[aUIndex], 0.0, 0.0);
    aPoles.ChangeAt(aUIndex, 1) = gp_Pnt(aXValues[aUIndex], 10.0, 0.0);
  }
  NCollection_Array1<double> aUKnots(1, 3), aVKnots(1, 2);
  NCollection_Array1<int>    aUMults(1, 3), aVMults(1, 2);
  aUKnots.ChangeAt(0) = 0.0;
  aUKnots.ChangeAt(1) = 0.5;
  aUKnots.ChangeAt(2) = 1.0;
  aVKnots.ChangeAt(0) = 0.0;
  aVKnots.ChangeAt(1) = 1.0;
  aUMults.Init(3);
  aUMults.ChangeAt(1) = 2;
  aVMults.Init(2);
  const occ::handle<Geom_BSplineSurface> aSurface =
    new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 2, 1);
  for (const double anEnd : {1.e-6, 1.e-5})
  {
    SCOPED_TRACE(anEnd);
    NCollection_Array1<gp_Pnt> aCurvePoles(1, 4);
    aCurvePoles.ChangeAt(0) = gp_Pnt(9.0, 4.9, 0.0);
    aCurvePoles.ChangeAt(1) = gp_Pnt(6.0, 4.72, 0.0);
    aCurvePoles.ChangeAt(2) = gp_Pnt(3.0, 4.42, 0.0);
    aCurvePoles.ChangeAt(3) = gp_Pnt(-anEnd, 4.0, 0.0);
    const occ::handle<Geom_BSplineCurve> aCurve =
      GeomConvert::CurveToBSplineCurve(new Geom_BezierCurve(aCurvePoles));
    ShapeConstruct_ProjectCurveOnSurface aProjector;
    aProjector.Init(aSurface, aPrecision);
    occ::handle<Geom2d_Curve> aPCurve;
    ASSERT_TRUE(aProjector.Perform(aCurve, 0.0, 1.0, aPCurve));
    ASSERT_FALSE(aPCurve.IsNull());
    for (int anIndex = 0; anIndex <= 1000; ++anIndex)
    {
      const double   aParameter = anIndex / 1000.0;
      const gp_Pnt2d aUV        = aPCurve->EvalD0(aParameter);
      EXPECT_LE(aCurve->EvalD0(aParameter).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())),
                aPrecision);
    }
  }
}

//==================================================================================================

TEST(ShapeConstruct_SurfaceJoinTest, ShortCurveAtSeam_DoesNotTurnAroundSurface)
{
  // One span of curve is shorter than precision and starts at seam of closed surface.
  constexpr double                       aRadius   = 10.0;
  const occ::handle<Geom_Surface>        aCylinder = new Geom_CylindricalSurface(gp_Ax3(), aRadius);
  const occ::handle<Geom_BSplineSurface> aSurface  = GeomConvert::SurfaceToBSplineSurface(
    new Geom_RectangularTrimmedSurface(aCylinder, 0.0, 2.0 * M_PI, 0.0, 10.0));
  for (const double aPrecision : {1.e-4, 1.e-3})
  {
    for (const double aLength : {1.e-5, 2.e-5})
    {
      for (const double aStart : {0.0, 1.e-6, -1.e-6, -5.e-6})
      {
        SCOPED_TRACE(testing::Message() << aPrecision << " " << aLength << " " << aStart);
        NCollection_Array1<gp_Pnt> aPoles(1, 3);
        aPoles.ChangeAt(0) = gp_Pnt(aRadius, aStart, 5.0);
        aPoles.ChangeAt(1) = gp_Pnt(aRadius, aStart + 0.5 * aLength, 5.0);
        aPoles.ChangeAt(2) = gp_Pnt(aRadius, aStart + aLength, 5.0);
        const occ::handle<Geom_BSplineCurve> aCurve =
          GeomConvert::CurveToBSplineCurve(new Geom_BezierCurve(aPoles));
        ShapeConstruct_ProjectCurveOnSurface aProjector;
        aProjector.Init(aSurface, aPrecision);
        occ::handle<Geom2d_Curve> aPCurve;
        EXPECT_TRUE(aProjector.Perform(aCurve, 0.0, 1.0, aPCurve));
        if (aPCurve.IsNull())
        {
          continue;
        }
        EXPECT_LE(aPCurve->EvalD0(0.0).Distance(aPCurve->EvalD0(1.0)), 1.e-5);
        const gp_Pnt2d aUV = aPCurve->EvalD0(0.5);
        EXPECT_LE(aCurve->EvalD0(0.5).Distance(aSurface->EvalD0(aUV.X(), aUV.Y())), aPrecision);
      }
    }
  }
}
