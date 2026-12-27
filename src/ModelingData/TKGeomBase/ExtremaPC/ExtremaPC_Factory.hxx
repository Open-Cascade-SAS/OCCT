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

#ifndef _ExtremaPC_Factory_HeaderFile
#define _ExtremaPC_Factory_HeaderFile

#include <ExtremaPC_Impl.hxx>
#include <Standard_Macro.hxx>

//! Creator of implementations used by ExtremaPC_Solver. A factory is registered once:
//! @code
//! class MyFactory : public ExtremaPC_Factory
//! {
//! public:
//!   occ::handle<ExtremaPC_Impl> Create() const override { return new MyImpl(); }
//! };
//!
//! ExtremaPC_Factory::RegisterFactory(new MyFactory());
//! @endcode
//!
//! Registration affects objects created after it. Thread-safe.
class ExtremaPC_Factory : public Standard_Transient
{
  DEFINE_STANDARD_RTTI_INLINE(ExtremaPC_Factory, Standard_Transient)

public:
  //! Creates an algorithm.
  //! @return new object, or null to use default implementation
  virtual occ::handle<ExtremaPC_Impl> Create() const = 0;

  //! Registers a factory which creates implementations for new solver objects.
  //! A registered factory is kept until program end, its library must stay loaded.
  //! @param[in] theFactory factory to use
  Standard_EXPORT static void RegisterFactory(const occ::handle<ExtremaPC_Factory>& theFactory);

  //! Restores default implementation for new solver objects.
  Standard_EXPORT static void ResetFactory();

  //! Creates an algorithm by current factory.
  //! @return new object, never null
  Standard_EXPORT static occ::handle<ExtremaPC_Impl> CreateImpl();
};

#endif // _ExtremaPC_Factory_HeaderFile
