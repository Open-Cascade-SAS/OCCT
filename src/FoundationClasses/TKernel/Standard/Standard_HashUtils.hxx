// Copyright (c) 2023 OPEN CASCADE SAS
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

#ifndef _Standard_HashUtils_HeaderFile
#define _Standard_HashUtils_HeaderFile

#include <Standard_Macro.hxx>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>

namespace opencascade
{
//! Mixes an integer value without reading its object representation.
//! @param[in] theValue integer value to hash
//! @return unsigned 32-bit or 64-bit hash computed from all input bits
template <typename T1, typename T = size_t>
constexpr T hashInteger(const T1 theValue) noexcept
{
  static_assert(std::is_integral<T1>::value && sizeof(T1) <= 8,
                "Integer hashes require an integer of at most 64 bits");
  static_assert(std::is_unsigned<T>::value && (sizeof(T) == 4 || sizeof(T) == 8),
                "Hash codes must be unsigned 32-bit or 64-bit integers");
  if constexpr (sizeof(T1) <= sizeof(uint32_t))
  {
    uint32_t aHash = static_cast<uint32_t>(theValue);
    aHash ^= aHash >> 16;
    aHash *= UINT32_C(0x85ebca6b);
    aHash ^= aHash >> 13;
    aHash *= UINT32_C(0xc2b2ae35);
    aHash ^= aHash >> 16;
    return static_cast<T>(aHash);
  }
  else
  {
    uint64_t aHash = static_cast<uint64_t>(theValue);
    aHash ^= aHash >> 33;
    aHash *= UINT64_C(0xff51afd7ed558ccd);
    aHash ^= aHash >> 33;
    aHash *= UINT64_C(0xc4ceb9fe1a85ec53);
    aHash ^= aHash >> 33;
    if constexpr (sizeof(T) == 4)
    {
      return static_cast<T>(aHash ^ (aHash >> 32));
    }
    else
    {
      return static_cast<T>(aHash);
    }
  }
}

//! Implementation of Murmur hash with autodetect of sizeof(size_t).
//!
//! The default value for the seed is optimal for general cases at a certain hash size.
namespace MurmurHash
{
//! Hashes a byte sequence with little-endian block order.
//! @param[in] theKey input buffer, which may be null for zero bytes
//! @param[in] theLen non-negative byte count
//! @param[in] theSeed initial hash value
//! @return 32-bit hash independent of host byte order
uint32_t MurmurHash2A(const void* theKey, int theLen, uint32_t theSeed) noexcept;
//! Hashes a byte sequence with little-endian block order.
//! @param[in] theKey input buffer, which may be null for zero bytes
//! @param[in] theLen non-negative byte count
//! @param[in] theSeed initial hash value
//! @return 64-bit hash independent of host byte order
uint64_t MurmurHash64A(const void* theKey, int theLen, uint64_t theSeed) noexcept;

template <typename T1, typename T = size_t>
typename std::enable_if<sizeof(T) == 8, uint64_t>::type hash_combine(
  const T1& theValue,
  const int theLen  = sizeof(T1),
  const T   theSeed = 0xA329F1D3A586ULL) noexcept
{
  return MurmurHash::MurmurHash64A(&theValue, theLen, theSeed);
}

template <typename T1, typename T = size_t>
typename std::enable_if<sizeof(T) != 8, T>::type hash_combine(
  const T1& theValue,
  const int theLen  = sizeof(T1),
  const T   theSeed = 0xc70f6907U) noexcept
{
  return static_cast<T>(MurmurHash::MurmurHash2A(&theValue, theLen, theSeed));
}

template <typename T = size_t>
constexpr T optimalSeed() noexcept
{
  return sizeof(T) == 8 ? static_cast<T>(0xA329F1D3A586ULL) : static_cast<T>(0xc70f6907U);
}
}; // namespace MurmurHash

//! Implementation of FNV-1a with autodetect of sizeof(size_t).
//! The default value for the seed is optimal for general cases at a certain hash size.
namespace FNVHash
{
uint32_t FNVHash1A(const void* theKey, int theLen, uint32_t theSeed) noexcept;
uint64_t FNVHash64A(const void* theKey, int theLen, uint64_t theSeed) noexcept;

template <typename T1, typename T = size_t>
static typename std::enable_if<sizeof(T) == 8, uint64_t>::type hash_combine(
  const T1& theValue,
  const int theLen  = sizeof(T1),
  const T   theSeed = 14695981039346656037ULL) noexcept
{
  return FNVHash::FNVHash64A(&theValue, theLen, theSeed);
}

template <typename T1, typename T = size_t>
static typename std::enable_if<sizeof(T) != 8, T>::type hash_combine(
  const T1& theValue,
  const int theLen  = sizeof(T1),
  const T   theSeed = 2166136261U) noexcept
{
  return static_cast<T>(FNVHash::FNVHash1A(&theValue, theLen, theSeed));
}

template <typename T = size_t>
constexpr T optimalSeed() noexcept
{
  return sizeof(T) == 8 ? static_cast<T>(14695981039346656037ULL) : static_cast<T>(2166136261U);
}
}; // namespace FNVHash

//! Hashes an object's stored bytes, including padding. This is not a portable serialization.
template <typename T1, typename T = size_t>
T hash(const T1& theValue) noexcept
{
  return opencascade::MurmurHash::hash_combine<T1, T>(theValue);
}

//! Hashes the first theLen bytes of the input buffer.
//! @param[in] theKey input buffer, which may be null for zero bytes
//! @param[in] theLen non-negative byte count
//! @return hash of type T (size_t by default)
template <typename T1, typename T = size_t>
T hashBytes(const T1* theKey, int theLen) noexcept
{
  if constexpr (sizeof(T) == 8)
  {
    return static_cast<T>(MurmurHash::MurmurHash64A(theKey, theLen, MurmurHash::optimalSeed<T>()));
  }
  else
  {
    return static_cast<T>(MurmurHash::MurmurHash2A(theKey, theLen, MurmurHash::optimalSeed<T>()));
  }
}

template <typename T1, typename T = size_t>
T hash_combine(const T1& theValue, const int theLen, const T theSeed) noexcept
{
  return opencascade::MurmurHash::hash_combine<T1, T>(theValue, theLen, theSeed);
}
} // namespace opencascade

#include <Standard_HashUtils.lxx>

#endif
