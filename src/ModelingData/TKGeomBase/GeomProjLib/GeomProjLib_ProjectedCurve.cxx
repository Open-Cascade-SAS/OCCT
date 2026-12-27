// Copyright (c) 2026 OPEN CASCADE SAS
// This file is part of Open CASCADE Technology software library.
// Distributed under the OCCT LGPL exception; see LICENSE_LGPL_21.txt.

#include <GeomProjLib_ProjectedCurve.hxx>
#include <Precision.hxx>

IMPLEMENT_STANDARD_RTTIEXT(GeomProjLib_ProjectedCurve, Adaptor2d_Curve2d)

//=================================================================================================

GeomProjLib_ProjectedCurve::GeomProjLib_ProjectedCurve(const occ::handle<Adaptor3d_Curve>& theCurve,
                                                       const gp_Ax3&                       thePlane)
    : GeomProjLib_ProjectedCurve(theCurve, thePlane, thePlane.Direction())
{
}

//=================================================================================================

GeomProjLib_ProjectedCurve::GeomProjLib_ProjectedCurve(const occ::handle<Adaptor3d_Curve>& theCurve,
                                                       const gp_Ax3&                       thePlane,
                                                       const gp_Dir& theDirection)
    : myCurve(theCurve),
      myPlane(thePlane),
      myDirection(theDirection)
{
  const gp_XYZ aNormal = thePlane.Direction().XYZ();
  const double aDot    = aNormal.Dot(theDirection.XYZ());
  myNormalComponent    = std::abs(aDot);
  myX = thePlane.XDirection().XYZ() - aNormal * (thePlane.XDirection().Dot(theDirection) / aDot);
  myY = thePlane.YDirection().XYZ() - aNormal * (thePlane.YDirection().Dot(theDirection) / aDot);
}

//=================================================================================================

occ::handle<Adaptor2d_Curve2d> GeomProjLib_ProjectedCurve::ShallowCopy() const
{
  return new GeomProjLib_ProjectedCurve(myCurve->ShallowCopy(), myPlane, myDirection);
}

//=================================================================================================

occ::handle<Adaptor2d_Curve2d> GeomProjLib_ProjectedCurve::Trim(const double theFirst,
                                                                const double theLast,
                                                                const double theTolerance) const
{
  return new GeomProjLib_ProjectedCurve(myCurve->Trim(theFirst, theLast, theTolerance),
                                        myPlane,
                                        myDirection);
}

//=================================================================================================

bool GeomProjLib_ProjectedCurve::IsClosed() const
{
  if (Precision::IsInfinite(FirstParameter()) || Precision::IsInfinite(LastParameter()))
  {
    return false;
  }
  return EvalD0(FirstParameter()).Distance(EvalD0(LastParameter())) <= Precision::Confusion();
}

//=================================================================================================

gp_Pnt2d GeomProjLib_ProjectedCurve::projectPoint(const gp_Pnt& thePoint) const
{
  const gp_XYZ anOffset = thePoint.XYZ() - myPlane.Location().XYZ();
  return gp_Pnt2d(anOffset.Dot(myX), anOffset.Dot(myY));
}

//=================================================================================================

gp_Vec2d GeomProjLib_ProjectedCurve::projectVector(const gp_Vec& theVector) const
{
  return gp_Vec2d(theVector.XYZ().Dot(myX), theVector.XYZ().Dot(myY));
}

//=================================================================================================

gp_Pnt2d GeomProjLib_ProjectedCurve::EvalD0(const double theParameter) const
{
  return projectPoint(myCurve->EvalD0(theParameter));
}

//=================================================================================================

Geom2d_Curve::ResD1 GeomProjLib_ProjectedCurve::EvalD1(const double theParameter) const
{
  const Geom_Curve::ResD1 aValue = myCurve->EvalD1(theParameter);
  return {projectPoint(aValue.Point), projectVector(aValue.D1)};
}

//=================================================================================================

Geom2d_Curve::ResD2 GeomProjLib_ProjectedCurve::EvalD2(const double theParameter) const
{
  const Geom_Curve::ResD2 aValue = myCurve->EvalD2(theParameter);
  return {projectPoint(aValue.Point), projectVector(aValue.D1), projectVector(aValue.D2)};
}

//=================================================================================================

Geom2d_Curve::ResD3 GeomProjLib_ProjectedCurve::EvalD3(const double theParameter) const
{
  const Geom_Curve::ResD3 aValue = myCurve->EvalD3(theParameter);
  return {projectPoint(aValue.Point),
          projectVector(aValue.D1),
          projectVector(aValue.D2),
          projectVector(aValue.D3)};
}

//=================================================================================================

gp_Vec2d GeomProjLib_ProjectedCurve::EvalDN(const double theParameter, const int theOrder) const
{
  return projectVector(myCurve->EvalDN(theParameter, theOrder));
}
