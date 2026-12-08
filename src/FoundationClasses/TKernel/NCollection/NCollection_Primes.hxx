// Copyright (c) 2024 OPEN CASCADE SAS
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

#ifndef _NCollection_Primes_HeaderFile
#define _NCollection_Primes_HeaderFile

#include <Standard_Macro.hxx>

#include <cstddef>

//! Provides bucket counts for NCollection maps.
namespace NCollection_Primes
{
//! Selects the first table entry strictly greater than the requested bucket count.
//! @param[in] theN requested count, less than the maximum size_t value
//! @return table prime, or theN + 1 when the table is exhausted (possibly composite)
Standard_EXPORT size_t NextPrimeForMap(const size_t theN) noexcept;
}; // namespace NCollection_Primes

#endif // _NCollection_Primes_HeaderFile
