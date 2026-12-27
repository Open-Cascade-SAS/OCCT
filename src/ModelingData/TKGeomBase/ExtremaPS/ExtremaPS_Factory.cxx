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

#include <ExtremaPS_Factory.hxx>

#include <ExtremaPS_DefaultImpl.hxx>
#include <NCollection_List.hxx>

#include <atomic>
#include <mutex>

namespace
{

//! Registered factories and current one.
struct Registry
{
  std::atomic<const ExtremaPS_Factory*> Current{nullptr};     //!< Current factory, null for default
  std::mutex                            Mutex;                //!< Guard of Factories
  NCollection_List<occ::handle<ExtremaPS_Factory>> Factories; //!< Owner of registered factories
};

//==================================================================================================

Registry& registry()
{
  static Registry THE_REGISTRY;
  return THE_REGISTRY;
}

} // namespace

//==================================================================================================

void ExtremaPS_Factory::RegisterFactory(const occ::handle<ExtremaPS_Factory>& theFactory)
{
  // Factories are kept until program end, so CreateImpl() reads Current without a lock.
  Registry& aRegistry = registry();
  if (!theFactory.IsNull())
  {
    const std::lock_guard<std::mutex> aLock(aRegistry.Mutex);
    if (!aRegistry.Factories.Contains(theFactory))
    {
      aRegistry.Factories.Append(theFactory);
    }
  }
  aRegistry.Current.store(theFactory.get(), std::memory_order_release);
}

//==================================================================================================

void ExtremaPS_Factory::ResetFactory()
{
  registry().Current.store(nullptr, std::memory_order_release);
}

//==================================================================================================

occ::handle<ExtremaPS_Impl> ExtremaPS_Factory::CreateImpl()
{
  if (const ExtremaPS_Factory* aFactory = registry().Current.load(std::memory_order_acquire))
  {
    if (occ::handle<ExtremaPS_Impl> anImpl = aFactory->Create(); !anImpl.IsNull())
    {
      return anImpl;
    }
  }
  return new ExtremaPS_DefaultImpl();
}
