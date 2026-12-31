// Created on: 1991-03-18
// Created by: Remy GILET
// Copyright (c) 1991-1999 Matra Datavision
// Copyright (c) 1999-2014 OPEN CASCADE SAS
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

#ifndef _GccAna_Circ2d3Tan_HeaderFile
#define _GccAna_Circ2d3Tan_HeaderFile

#include <Standard.hxx>
#include <Standard_DefineAlloc.hxx>

#include <Standard_Integer.hxx>
#include <gp_Circ2d.hxx>
#include <NCollection_Array1.hxx>
#include <GccEnt_Position.hxx>
#include <gp_Pnt2d.hxx>

#include <array>

class GccEnt_QualifiedCirc;
class GccEnt_QualifiedLin;
class gp_Pnt2d;
class gp_Circ2d;

namespace GccAna_Circ2dTangency
{
struct Argument;
}

//! This class implements the algorithms used to
//! create 2d circles tangent to 3 points/lines/circles.
//! The arguments of all construction methods are :
//! - The three qualified elements for the
//! tangency constraints (QualifiedCirc, QualifiedLine,
//! Points).
//! - A real Tolerance.
//! Tolerance is only used in the limit cases.
//! For example :
//! We want to create a circle tangent to an UnqualifiedCirc
//! C1 and an UnqualifiedCirc C2 and an UnqualifiedCirc C3
//! with a tolerance Tolerance.
//! If we do not use Tolerance it is impossible to find
//! a solution in the following case : C2 is inside C1
//! and there is no intersection point between the two
//! circles, and C3 is completely outside C1.
//! With Tolerance we will find a solution if the
//! lowest distance between C1 and C2 is lower than or
//! equal Tolerance.
class GccAna_Circ2d3Tan
{
public:
  DEFINE_STANDARD_ALLOC

  //! This method implements the algorithms used to
  //! create 2d circles tangent to 3 circles.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedCirc& Qualified1,
                                    const GccEnt_QualifiedCirc& Qualified2,
                                    const GccEnt_QualifiedCirc& Qualified3,
                                    const double                Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles tangent to 2 circles and 1 line.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedCirc& Qualified1,
                                    const GccEnt_QualifiedCirc& Qualified2,
                                    const GccEnt_QualifiedLin&  Qualified3,
                                    const double                Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles tangent to 1 circle and 2 lines.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedCirc& Qualified1,
                                    const GccEnt_QualifiedLin&  Qualified2,
                                    const GccEnt_QualifiedLin&  Qualified3,
                                    const double                Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles tangent to 3 lines.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedLin& Qualified1,
                                    const GccEnt_QualifiedLin& Qualified2,
                                    const GccEnt_QualifiedLin& Qualified3,
                                    const double               Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles tangent to 2 circles and 1 Point.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedCirc& Qualified1,
                                    const GccEnt_QualifiedCirc& Qualified2,
                                    const gp_Pnt2d&             Point3,
                                    const double                Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles tangent to a circle and a line and
  //! 1 Point.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedCirc& Qualified1,
                                    const GccEnt_QualifiedLin&  Qualified2,
                                    const gp_Pnt2d&             Point3,
                                    const double                Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles tangent to 2 lines and 1 Point.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedLin& Qualified1,
                                    const GccEnt_QualifiedLin& Qualified2,
                                    const gp_Pnt2d&            Point3,
                                    const double               Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles tangent to a circle and passing
  //! through 2 Points.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedCirc& Qualified1,
                                    const gp_Pnt2d&             Point2,
                                    const gp_Pnt2d&             Point3,
                                    const double                Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles tangent to a line and passing
  //! through 2 Points.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const GccEnt_QualifiedLin& Qualified1,
                                    const gp_Pnt2d&            Point2,
                                    const gp_Pnt2d&            Point3,
                                    const double               Tolerance);

  //! This method implements the algorithms used to
  //! create 2d circles passing through 3 Points.
  //! ConstructionError is raised if there is a problem during
  //! the computation.
  Standard_EXPORT GccAna_Circ2d3Tan(const gp_Pnt2d& Point1,
                                    const gp_Pnt2d& Point2,
                                    const gp_Pnt2d& Point3,
                                    const double    Tolerance);

  //! This method returns True if the construction
  //! algorithm succeeded.
  //! Note: IsDone protects against a failure arising from a
  //! more internal intersection algorithm, which has
  //! reached its numeric limits.
  Standard_EXPORT bool IsDone() const;

  //! This method returns the number of solutions.
  //! Raises NotDone if the construction algorithm didn't succeed.
  Standard_EXPORT int NbSolutions() const;

  //! Returns the solution number Index and raises OutOfRange
  //! exception if Index is greater than the number of
  //! solutions.
  //! Be careful: the Index is only a way to get all the
  //! solutions, but is not associated to those outside the
  //! context of the algorithm-object.
  //! Raises OutOfRange if Index is greater than
  //! the number of solutions.
  //! It raises NotDone if the algorithm failed.
  Standard_EXPORT gp_Circ2d ThisSolution(const int Index) const;

  //! Returns the information about the qualifiers of the
  //! tangency
  //! arguments concerning the solution number Index.
  //! It returns the real qualifiers (the qualifiers given to the
  //! constructor method in case of enclosed, enclosing and outside
  //! and the qualifiers computedin case of unqualified).
  Standard_EXPORT void WhichQualifier(const int        Index,
                                      GccEnt_Position& Qualif1,
                                      GccEnt_Position& Qualif2,
                                      GccEnt_Position& Qualif3) const;

  //! Returns information about the tangency point between the
  //! result number Index and the first argument.
  //! ParSol is the intrinsic parameter of the point PntSol
  //! on the solution curv.
  //! ParArg is the intrinsic parameter of the point PntArg
  //! on the argument curv. Raises OutOfRange if Index is greater than
  //! the number of solutions.
  //! It raises NotDone if the algorithm failed.
  Standard_EXPORT void Tangency1(const int Index,
                                 double&   ParSol,
                                 double&   ParArg,
                                 gp_Pnt2d& PntSol) const;

  //! Returns information about the tangency point between the
  //! result number Index and the first argument.
  //! ParSol is the intrinsic parameter of the point PntSol
  //! on the solution curv.
  //! ParArg is the intrinsic parameter of the point Pntsol
  //! on the argument curv. Raises OutOfRange if Index is greater than
  //! the number of solutions.
  //! It raises NotDone if the algorithm failed.
  Standard_EXPORT void Tangency2(const int Index,
                                 double&   ParSol,
                                 double&   ParArg,
                                 gp_Pnt2d& PntSol) const;

  //! Returns information about the tangency point between the
  //! result number Index and the first argument.
  //! ParSol is the intrinsic parameter of the point PntSol
  //! on the solution curv.
  //! ParArg is the intrinsic parameter of the point Pntsol
  //! on the argument curv. Raises OutOfRange if Index is greater than
  //! the number of solutions.
  //! It raises NotDone if the algorithm failed.
  Standard_EXPORT void Tangency3(const int Index,
                                 double&   ParSol,
                                 double&   ParArg,
                                 gp_Pnt2d& PntSol) const;

  //! Returns True if the solution number Index is equal to
  //! the first argument. Raises OutOfRange if Index is greater than
  //! the number of solutions.
  //! It raises NotDone if the algorithm failed.
  Standard_EXPORT bool IsTheSame1(const int Index) const;

  //! Returns True if the solution number Index is equal to
  //! the second argument. Raises OutOfRange Index is greater than
  //! the number of solutions.
  //! It raises NotDone if the algorithm failed.
  Standard_EXPORT bool IsTheSame2(const int Index) const;

  //! Returns True if the solution number Index is equal to
  //! the third argument. Raises OutOfRange if Index is greater than
  //! the number of solutions.
  //! It raises NotDone if the algorithm failed.
  Standard_EXPORT bool IsTheSame3(const int Index) const;

private:
  //! Appends circles at theCenter which are tangent to all arguments as qualified.
  void addTangent(const std::array<const GccAna_Circ2dTangency::Argument*, 3>& theArguments,
                  const gp_Pnt2d&                                              theCenter,
                  const double                                                 theTolerance);

  //! Appends a circle which touches arguments in given positions, if it is not known yet.
  void append(const std::array<const GccAna_Circ2dTangency::Argument*, 3>& theArguments,
              const std::array<GccEnt_Position, 3>&                        thePositions,
              const gp_Pnt2d&                                              theCenter,
              const double                                                 theRadius,
              const double                                                 theTolerance);

  //! Returns true if this circle is already stored.
  bool isKnown(const std::array<const GccAna_Circ2dTangency::Argument*, 3>& theArguments,
               const std::array<GccEnt_Position, 3>&                        thePositions,
               const gp_Pnt2d&                                              theCenter,
               const double                                                 theRadius,
               const double                                                 theTolerance) const;

  bool                                WellDone;
  int                                 NbrSol;
  NCollection_Array1<gp_Circ2d>       cirsol;
  NCollection_Array1<GccEnt_Position> qualifier1;
  NCollection_Array1<GccEnt_Position> qualifier2;
  NCollection_Array1<GccEnt_Position> qualifier3;
  NCollection_Array1<int>             TheSame1;
  NCollection_Array1<int>             TheSame2;
  NCollection_Array1<int>             TheSame3;
  NCollection_Array1<gp_Pnt2d>        pnttg1sol;
  NCollection_Array1<gp_Pnt2d>        pnttg2sol;
  NCollection_Array1<gp_Pnt2d>        pnttg3sol;
  NCollection_Array1<double>          par1sol;
  NCollection_Array1<double>          par2sol;
  NCollection_Array1<double>          par3sol;
  NCollection_Array1<double>          pararg1;
  NCollection_Array1<double>          pararg2;
  NCollection_Array1<double>          pararg3;
};

#endif // _GccAna_Circ2d3Tan_HeaderFile
