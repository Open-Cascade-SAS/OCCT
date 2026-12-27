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

#ifndef _ExtremaCC_Solver_HeaderFile
#define _ExtremaCC_Solver_HeaderFile

#include <ExtremaCC.hxx>
#include <Precision.hxx>
#include <Standard_DefineAlloc.hxx>
#include <Standard_Handle.hxx>
#include <Standard_Macro.hxx>

#include <array>
#include <optional>

class Adaptor2d_Curve2d;
class Adaptor3d_Curve;
class Geom_Curve;
class ExtremaCC_Impl;

//! Extrema between two curves, both 3D or both 2D.
//!
//! Algorithm is taken from ExtremaCC_Factory at creation. Set geometry once, run many queries.
//!
//! Keeps shallow copies of adaptors. Results are valid until next call. Use one object per thread.
//!
//! @code
//! ExtremaCC_Solver anExtrema(aCurve1, aCurve2);
//! const ExtremaCC::Result& aResult =
//!   anExtrema.Perform(Precision::Confusion(), ExtremaCC::SearchMode::Nearest);
//! if (aResult.NbExt() > 0)
//! {
//!   const double aSquareDistance = aResult[0].SquareDistance;
//! }
//! @endcode
class ExtremaCC_Solver
{
public:
  DEFINE_STANDARD_ALLOC

  //! Creates an object without geometry, with algorithm of current factory.
  Standard_EXPORT ExtremaCC_Solver();

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  Standard_EXPORT ExtremaCC_Solver(const Adaptor3d_Curve& theCurve1,
                                   const Adaptor3d_Curve& theCurve2);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT ExtremaCC_Solver(const Adaptor3d_Curve&     theCurve1,
                                   const Adaptor3d_Curve&     theCurve2,
                                   const ExtremaCC::Domain2D& theDomain);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  Standard_EXPORT ExtremaCC_Solver(const Adaptor2d_Curve2d& theCurve1,
                                   const Adaptor2d_Curve2d& theCurve2);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT ExtremaCC_Solver(const Adaptor2d_Curve2d&   theCurve1,
                                   const Adaptor2d_Curve2d&   theCurve2,
                                   const ExtremaCC::Domain2D& theDomain);

  //! Creates an object and calls Initialize() with same arguments.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  Standard_EXPORT ExtremaCC_Solver(const occ::handle<Geom_Curve>& theCurve1,
                                   const occ::handle<Geom_Curve>& theCurve2);

  ExtremaCC_Solver(const ExtremaCC_Solver&)            = delete;
  ExtremaCC_Solver& operator=(const ExtremaCC_Solver&) = delete;

  //! Takes algorithm and data of another object, which can only be assigned or destroyed then.
  //! @param[in] theOther object to move from
  Standard_EXPORT                   ExtremaCC_Solver(ExtremaCC_Solver&& theOther) noexcept;
  Standard_EXPORT ExtremaCC_Solver& operator=(ExtremaCC_Solver&& theOther) noexcept;

  Standard_EXPORT ~ExtremaCC_Solver();

  //! Sets two 3D curves with ranges of adaptors.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  Standard_EXPORT void Initialize(const Adaptor3d_Curve& theCurve1,
                                  const Adaptor3d_Curve& theCurve2);

  //! Sets two 3D curves and their ranges.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void Initialize(const Adaptor3d_Curve&     theCurve1,
                                  const Adaptor3d_Curve&     theCurve2,
                                  const ExtremaCC::Domain2D& theDomain);

  //! Changes first curve to a 3D one.
  //! @param[in] theCurve curve
  Standard_EXPORT void SetCurve1(const Adaptor3d_Curve& theCurve);

  //! Changes second curve to a 3D one.
  //! @param[in] theCurve curve
  Standard_EXPORT void SetCurve2(const Adaptor3d_Curve& theCurve);

  //! Sets two 2D curves with ranges of adaptors.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  Standard_EXPORT void Initialize(const Adaptor2d_Curve2d& theCurve1,
                                  const Adaptor2d_Curve2d& theCurve2);

  //! Sets two 2D curves and their ranges.
  //! @param[in] theCurve1 first curve
  //! @param[in] theCurve2 second curve
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void Initialize(const Adaptor2d_Curve2d&   theCurve1,
                                  const Adaptor2d_Curve2d&   theCurve2,
                                  const ExtremaCC::Domain2D& theDomain);

  //! Changes first curve to a 2D one.
  //! @param[in] theCurve curve
  Standard_EXPORT void SetCurve1(const Adaptor2d_Curve2d& theCurve);

  //! Changes second curve to a 2D one.
  //! @param[in] theCurve curve
  Standard_EXPORT void SetCurve2(const Adaptor2d_Curve2d& theCurve);

  //! Returns true if both curves are set.
  Standard_EXPORT bool IsInitialized() const;

  //! Changes ranges of both curves.
  //! @param[in] theDomain parameter ranges
  Standard_EXPORT void SetDomain(const ExtremaCC::Domain2D& theDomain);

  //! Returns ranges of both curves.
  Standard_EXPORT ExtremaCC::Domain2D Domain() const;

  //! Sets limits and tolerances of search.
  //! @param[in] theConfig settings
  Standard_EXPORT void SetConfig(const ExtremaCC::Config& theConfig);

  //! Returns limits and tolerances of search.
  //! @return settings
  Standard_EXPORT const ExtremaCC::Config& GetConfig() const;

  //! Finds extrema inside of domain.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaCC::Result& Perform(
    const double                theTol  = Precision::Confusion(),
    const ExtremaCC::SearchMode theMode = ExtremaCC::SearchMode::MinMax) const;

  //! Finds extrema of closed domain, including those on its bounds.
  //! @param[in] theTol 3D tolerance
  //! @param[in] theMode needed extrema
  //! @return result, valid until next call
  [[nodiscard]] Standard_EXPORT const ExtremaCC::Result& PerformWithEndpoints(
    const double                theTol  = Precision::Confusion(),
    const ExtremaCC::SearchMode theMode = ExtremaCC::SearchMode::MinMax) const;

  //! Finds one stationary solution near start parameters.
  //! @param[in] theU1 start parameter on first curve
  //! @param[in] theU2 start parameter on second curve
  //! @param[in] theTol 3D tolerance
  //! @return solution, empty if it is not found
  [[nodiscard]] Standard_EXPORT std::optional<ExtremaCC::ExtremumResult> PerformLocal(
    const double theU1,
    const double theU2,
    const double theTol) const;

  //! Returns distances between ends of ranges, without classification.
  //! @return pairs first-first, first-last, last-first, last-last, empty for infinite end
  Standard_EXPORT std::array<std::optional<ExtremaCC::ExtremumResult>, 4> EndDistances() const;

  //! Sets geometry with natural ranges. A null handle removes geometry.
  //! @param[in] theCurve1 geometry
  //! @param[in] theCurve2 geometry
  Standard_EXPORT void Initialize(const occ::handle<Geom_Curve>& theCurve1,
                                  const occ::handle<Geom_Curve>& theCurve2);

  //! Returns algorithm of this object. It can have own settings.
  const occ::handle<ExtremaCC_Impl>& Implementation() const { return myImpl; }

private:
  occ::handle<ExtremaCC_Impl> myImpl; //!< Algorithm with geometry and result
};

#endif // _ExtremaCC_Solver_HeaderFile
