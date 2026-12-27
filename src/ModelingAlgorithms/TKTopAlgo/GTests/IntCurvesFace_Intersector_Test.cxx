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

// Copyright (c) 2026 OPEN CASCADE SAS
// This file is part of Open CASCADE Technology software library.

#include <IntCurvesFace_Intersector.hxx>
#include <Geom_BSplineSurface.hxx>
#include <GeomAdaptor_Curve.hxx>
#include <Geom_Line.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <gp_Lin.hxx>

#include <gtest/gtest.h>

namespace
{

//==================================================================================================

occ::handle<Geom_BSplineSurface> capSurface()
{
  NCollection_Array2<gp_Pnt> aPoles(1, 3, 1, 5);
  NCollection_Array2<double> aWeights(1, 3, 1, 5);
  aPoles(1, 1)   = gp_Pnt(20.954999999999998, 44.449999999999996, 15.239999999999998);
  aWeights(1, 1) = 1;
  aPoles(1, 2)   = gp_Pnt(20.954999999999998, 44.449999999999996, 15.239999999999998);
  aWeights(1, 2) = 0.70710678118699999;
  aPoles(1, 3)   = gp_Pnt(20.954999999999998, 44.449999999999996, 15.239999999999998);
  aWeights(1, 3) = 1;
  aPoles(1, 4)   = gp_Pnt(20.954999999999998, 44.449999999999996, 15.239999999999998);
  aWeights(1, 4) = 0.70710678118699999;
  aPoles(1, 5)   = gp_Pnt(20.954999999999998, 44.449999999999996, 15.239999999999998);
  aWeights(1, 5) = 1;
  aPoles(2, 1)   = gp_Pnt(18.386551211177597, 44.449999999999996, 15.239999999999998);
  aWeights(2, 1) = 0.68085094284100001;
  aPoles(2, 2)   = gp_Pnt(18.386551211177597, 41.881551211177594, 15.239999999999998);
  aWeights(2, 2) = 0.48143431866000003;
  aPoles(2, 3)   = gp_Pnt(20.954999999999998, 41.881551211177594, 15.239999999999998);
  aWeights(2, 3) = 0.68085094284100001;
  aPoles(2, 4)   = gp_Pnt(23.5234487888224, 41.881551211177594, 15.239999999999998);
  aWeights(2, 4) = 0.48143431866000003;
  aPoles(2, 5)   = gp_Pnt(23.5234487888224, 44.449999999999996, 15.239999999999998);
  aWeights(2, 5) = 0.68085094284100001;
  aPoles(3, 1)   = gp_Pnt(18.573749999999997, 44.449999999999996, 12.678382192003799);
  aWeights(3, 1) = 1;
  aPoles(3, 2)   = gp_Pnt(18.573749999999997, 42.068749999999994, 12.678382192003799);
  aWeights(3, 2) = 0.70710678118699999;
  aPoles(3, 3)   = gp_Pnt(20.954999999999998, 42.068749999999994, 12.678382192003799);
  aWeights(3, 3) = 1;
  aPoles(3, 4)   = gp_Pnt(23.336249999999996, 42.068749999999994, 12.678382192003799);
  aWeights(3, 4) = 0.70710678118699999;
  aPoles(3, 5)   = gp_Pnt(23.336249999999996, 44.449999999999996, 12.678382192003799);
  aWeights(3, 5) = 1;
  NCollection_Array1<double> aUKnots(1, 2), aVKnots(1, 3);
  aUKnots(1) = 0.0;
  aUKnots(2) = 1.0;
  aVKnots(1) = 0.0;
  aVKnots(2) = 0.5;
  aVKnots(3) = 1.0;
  NCollection_Array1<int> aUMults(1, 2), aVMults(1, 3);
  aUMults(1) = 3;
  aUMults(2) = 3;
  aVMults(1) = 3;
  aVMults(2) = 2;
  aVMults(3) = 3;
  return new Geom_BSplineSurface(aPoles, aWeights, aUKnots, aVKnots, aUMults, aVMults, 2, 2);
}

//==================================================================================================

void checkCrossings(IntCurvesFace_Intersector& theIntersector, const gp_Lin& theLine)
{
  theIntersector.Perform(theLine, -0.402, 40.603);
  ASSERT_TRUE(theIntersector.IsDone());
  ASSERT_EQ(theIntersector.NbPnt(), 2);
  EXPECT_NEAR(theIntersector.WParameter(1), 0.0025936222303358371, 1.e-7);
  EXPECT_NEAR(theIntersector.WParameter(2), 0.18411708382231728, 1.e-7);
  EXPECT_LT(theIntersector.VParameter(1), 0.5);
  EXPECT_GT(theIntersector.VParameter(2), 0.5);
  EXPECT_EQ(theIntersector.Transition(1), IntCurveSurface_In);
  EXPECT_EQ(theIntersector.Transition(2), IntCurveSurface_Out);
  const occ::handle<GeomAdaptor_Curve> aCurve = new GeomAdaptor_Curve(new Geom_Line(theLine));
  theIntersector.Perform(aCurve, -0.402, 40.603);
  ASSERT_TRUE(theIntersector.IsDone());
  ASSERT_EQ(theIntersector.NbPnt(), 2);
  EXPECT_NEAR(theIntersector.WParameter(1), 0.0025936222303358371, 1.e-7);
  EXPECT_NEAR(theIntersector.WParameter(2), 0.18411708382231728, 1.e-7);
}

//==================================================================================================

occ::handle<Geom_BSplineSurface> transitionSurface()
{
  NCollection_Array2<gp_Pnt> aPoles(1, 8, 1, 5);
  aPoles(1, 1) = gp_Pnt(80.836050087789701, 351.646192835242, -330);
  aPoles(1, 2) = gp_Pnt(80.836050087789701, 351.646192835242, -330);
  aPoles(1, 3) = gp_Pnt(80.836050087789701, 351.646192835242, -330);
  aPoles(1, 4) = gp_Pnt(80.836050087789701, 351.646192835242, -330);
  aPoles(1, 5) = gp_Pnt(80.836050087789701, 351.646192835242, -330);
  aPoles(2, 1) = gp_Pnt(81.769856537789593, 352.065948849015, -329.99999999999102);
  aPoles(2, 2) = gp_Pnt(81.784851053913997, 352.00513006972602, -329.99999999999);
  aPoles(2, 3) = gp_Pnt(81.816299113881101, 351.88786753887001, -329.99999999999199);
  aPoles(2, 4) = gp_Pnt(81.842962666960005, 351.76942541480599, -329.99999999999);
  aPoles(2, 5) = gp_Pnt(81.857957183072102, 351.70860663557198, -329.99999999999102);
  aPoles(3, 1) = gp_Pnt(83.646113808763701, 352.919306848112, -330.40016249246702);
  aPoles(3, 2) = gp_Pnt(83.690201476733193, 352.73866224202601, -330.38763408734701);
  aPoles(3, 3) = gp_Pnt(83.781054619607403, 352.37226659769999, -330.37461587409899);
  aPoles(3, 4) = gp_Pnt(83.870926548808995, 352.00562904112002, -330.38763408736003);
  aPoles(3, 5) = gp_Pnt(83.915861154706704, 351.82519324304701, -330.400162492466);
  aPoles(4, 1) = gp_Pnt(86.003613272693897, 354.03425290814801, -332.097306996447);
  aPoles(4, 2) = gp_Pnt(86.130250802230407, 353.68028914034602, -332.04736468290298);
  aPoles(4, 3) = gp_Pnt(86.329021346347602, 353.00045298421497, -332.00192509405201);
  aPoles(4, 4) = gp_Pnt(86.4690412158496, 352.30613219022899, -332.047364682911);
  aPoles(4, 5) = gp_Pnt(86.521450971598398, 351.93386799592901, -332.097306996447);
  aPoles(5, 1) = gp_Pnt(87.322018411772206, 354.71290086584798, -334.20657801460402);
  aPoles(5, 2) = gp_Pnt(87.508888741415106, 354.30557246145202, -334.15636448772301);
  aPoles(5, 3) = gp_Pnt(87.843445714802698, 353.37382551533801, -334.09910667237);
  aPoles(5, 4) = gp_Pnt(87.980337237934606, 352.39334530062899, -334.15636448772301);
  aPoles(5, 5) = gp_Pnt(88.004222690354098, 351.945833921386, -334.20657801460601);
  aPoles(6, 1) = gp_Pnt(87.892586905633806, 355.02470145114899, -336.09881916085499);
  aPoles(6, 2) = gp_Pnt(88.140262343596802, 354.53908242208701, -336.06706544027799);
  aPoles(6, 3) = gp_Pnt(88.509673795980802, 353.53808017751999, -336.03530252852897);
  aPoles(6, 4) = gp_Pnt(88.647897447024505, 352.48007992366303, -336.06706544028299);
  aPoles(6, 5) = gp_Pnt(88.654338320369405, 351.93498591434098, -336.09881916085499);
  aPoles(7, 1) = gp_Pnt(88.019796386391903, 355.09393442566801, -337.08643916707899);
  aPoles(7, 2) = gp_Pnt(88.272501110304404, 354.60971554537798, -337.07018871525003);
  aPoles(7, 3) = gp_Pnt(88.664086026270894, 353.57614961584397, -337.05764624756898);
  aPoles(7, 4) = gp_Pnt(88.797814043778999, 352.47901056611499, -337.07018871524701);
  aPoles(7, 5) = gp_Pnt(88.799151161279894, 351.93281846288301, -337.08643916707899);
  aPoles(8, 1) = gp_Pnt(88.042917154597902, 355.10568943079397, -337.58131235005601);
  aPoles(8, 2) = gp_Pnt(88.297565978708107, 354.61984715824002, -337.57424425781301);
  aPoles(8, 3) = gp_Pnt(88.691074805799502, 353.58280354263502, -337.56702080194498);
  aPoles(8, 4) = gp_Pnt(88.824715942808297, 352.48169105784501, -337.57424425781301);
  aPoles(8, 5) = gp_Pnt(88.825086365826195, 351.93315792418002, -337.58131235005698);
  NCollection_Array1<double> aUKnots(1, 6), aVKnots(1, 3);
  NCollection_Array1<int>    aUMults(1, 6), aVMults(1, 3);
  aUKnots(1) = 0;
  aUMults(1) = 4;
  aUKnots(2) = 0.25396362946776102;
  aUMults(2) = 1;
  aUKnots(3) = 0.50589465234630804;
  aUMults(3) = 1;
  aUKnots(4) = 0.75414884497327905;
  aUMults(4) = 1;
  aUKnots(5) = 0.87707471659024405;
  aUMults(5) = 1;
  aUKnots(6) = 1;
  aUMults(6) = 4;
  aVKnots(1) = 0;
  aVMults(1) = 4;
  aVKnots(2) = 0.49999999999990202;
  aVMults(2) = 1;
  aVKnots(3) = 1;
  aVMults(3) = 4;
  return new Geom_BSplineSurface(aPoles, aUKnots, aVKnots, aUMults, aVMults, 3, 3);
}

} // namespace

//==================================================================================================

TEST(IntCurvesFace_IntersectorTest, C2Patches_PreserveBothCloseCrossings)
{
  const occ::handle<Geom_BSplineSurface> aSurface = capSurface();
  const gp_Lin                           aLine(gp_Pnt(20.8330888729, 42.0822561462, 13.1353098974),
                     gp_Dir(0.96374271744589657, -0.041684632041798085, -0.26355713995552954));
  BRepBuilderAPI_MakeFace                aFace(aSurface, 0.0, 1.0, 0.0, 1.0, 1.e-7);
  ASSERT_TRUE(aFace.IsDone());
  IntCurvesFace_Intersector anIntersector(aFace.Face(), 1.e-7);
  checkCrossings(anIntersector, aLine);
}

//==================================================================================================

TEST(IntCurvesFace_IntersectorTest, CubicSurface_PreservesBothCloseCrossings)
{
  const occ::handle<Geom_BSplineSurface> aSurface = transitionSurface();
  const gp_Lin                           aLine(gp_Pnt(88.1993290573, 354.173820546, -336.036910854),
                     gp_Dir(-0.42871011270189174, 0.71278382963534959, 0.55510976525142841));
  BRepBuilderAPI_MakeFace                aFace(aSurface, 0.0, 1.0, 0.0, 1.0, 1.e-7);
  ASSERT_TRUE(aFace.IsDone());
  IntCurvesFace_Intersector anIntersector(aFace.Face(), 1.e-7);
  anIntersector.Perform(aLine, -5.575, 563.2);
  ASSERT_TRUE(anIntersector.IsDone());
  ASSERT_EQ(anIntersector.NbPnt(), 2);
  EXPECT_NEAR(anIntersector.WParameter(1), 0.0050843463911812862, 1.e-7);
  EXPECT_NEAR(anIntersector.WParameter(2), 0.28024843177420272, 1.e-7);
  EXPECT_EQ(anIntersector.Transition(1), IntCurveSurface_Out);
  EXPECT_EQ(anIntersector.Transition(2), IntCurveSurface_In);
}
