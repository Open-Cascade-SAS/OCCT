// Created by: Eugene Maltchikov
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

#ifndef NCollection_DefaultHasher_HeaderFile
#define NCollection_DefaultHasher_HeaderFile

#include <Standard_HashUtils.hxx>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <type_traits>

//! Default hash and equality for NCollection maps.
//! Integers, enums, pointers, floats and doubles use built-in hash functions.
//! Other keys use std::hash. Positive and negative floating-point zero hash equally.
//! Hash codes depend on size_t width and are not persistent identifiers.
template <class TheKeyType>
struct NCollection_DefaultHasher
{
  //! @param[in] theKey key to hash
  //! @return hash code for the key
  constexpr size_t operator()(const TheKeyType& theKey) const noexcept
  {
    if constexpr (std::is_integral_v<TheKeyType>)
    {
      return opencascade::hashInteger(theKey);
    }
    else if constexpr (std::is_enum_v<TheKeyType>)
    {
      return opencascade::hashInteger(static_cast<std::underlying_type_t<TheKeyType>>(theKey));
    }
    else if constexpr (std::is_same_v<TheKeyType, float> || std::is_same_v<TheKeyType, double>)
    {
      if (theKey == 0)
      {
        return 0;
      }
      using Bits = std::conditional_t<std::is_same_v<TheKeyType, float>, uint32_t, uint64_t>;
      Bits aBits;
      std::memcpy(&aBits, &theKey, sizeof(aBits));
      return opencascade::hashInteger(aBits);
    }
    else
    {
      return std::hash<TheKeyType>{}(theKey);
    }
  }

  //! @param[in] theLeft first key
  //! @param[in] theRight second key
  //! @return equality defined by std::equal_to for the key type
  constexpr bool operator()(const TheKeyType& theLeft, const TheKeyType& theRight) const noexcept
  {
    return std::equal_to<TheKeyType>{}(theLeft, theRight);
  }
};

//! Default hash and address equality for raw pointers.
template <class TheKeyType>
struct NCollection_DefaultHasher<TheKeyType*>
{
  //! @param[in] theKey pointer to hash, including nullptr
  //! @return mixed pointer address
  size_t operator()(const TheKeyType* theKey) const noexcept
  {
    return opencascade::hashInteger(reinterpret_cast<std::uintptr_t>(theKey));
  }

  //! @param[in] theLeft first pointer
  //! @param[in] theRight second pointer
  //! @return true when both pointers refer to the same address
  bool operator()(const TheKeyType* theLeft, const TheKeyType* theRight) const noexcept
  {
    return theLeft == theRight;
  }
};

#endif // NCollection_DefaultHasher_HeaderFile
