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

#include <NCollection_Array1.hxx>
#include <NCollection_DefaultHasher.hxx>
#include <NCollection_DataMap.hxx>
#include <NCollection_FlatDataMap.hxx>
#include <NCollection_FlatMap.hxx>
#include <NCollection_Primes.hxx>
#include <Standard_CStringHasher.hxx>
#include <Standard_Handle.hxx>
#include <Standard_Transient.hxx>
#include <TCollection_AsciiString.hxx>
#include <TCollection_ExtendedString.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>

namespace
{
struct CollisionHasher
{
  size_t operator()(int) const { return 7; }

  bool operator()(int theLeft, int theRight) const { return theLeft == theRight; }
};

enum class HasherEnum : uint64_t
{
  First  = UINT64_C(1) << 40,
  Second = UINT64_C(2) << 40
};

//==================================================================================================

template <typename Key>
void checkDistribution(const uint64_t theStride)
{
  std::array<bool, 1024>               aLowSlots{};
  std::array<bool, 1009>               aPrimeBuckets{};
  const NCollection_DefaultHasher<Key> aHasher;
  for (uint64_t anIndex = 0; anIndex < 4096; ++anIndex)
  {
    const size_t aHash          = aHasher(static_cast<Key>(anIndex * theStride));
    aLowSlots[aHash & 1023]     = true;
    aPrimeBuckets[aHash % 1009] = true;
  }
  EXPECT_GT(std::count(aLowSlots.begin(), aLowSlots.end(), true), 950);
  EXPECT_GT(std::count(aPrimeBuckets.begin(), aPrimeBuckets.end(), true), 930);
}

//==================================================================================================

template <typename Key>
void checkScalar()
{
  NCollection_DefaultHasher<Key> aHasher;
  EXPECT_TRUE(aHasher(static_cast<Key>(0), static_cast<Key>(0)));
  EXPECT_FALSE(aHasher(static_cast<Key>(0), static_cast<Key>(1)));
  EXPECT_EQ(aHasher(static_cast<Key>(1)), aHasher(static_cast<Key>(1)));
  EXPECT_NE(aHasher(static_cast<Key>(0)), aHasher(static_cast<Key>(1)));
}
} // namespace

TEST(NCollection_DefaultHasherTest, IntegerPatternsUseHashBitsAndPrimeBuckets)
{
  for (const uint64_t aStride : {UINT64_C(1), UINT64_C(4096), UINT64_C(1009), UINT64_C(1) << 32})
  {
    checkDistribution<uint64_t>(aStride);
  }
  checkDistribution<int>(4096);
  checkDistribution<HasherEnum>(4096);
}

TEST(NCollection_DefaultHasherTest, NativeScalarTypesKeepEquality)
{
  checkScalar<bool>();
  checkScalar<char>();
  checkScalar<signed char>();
  checkScalar<unsigned char>();
  checkScalar<wchar_t>();
  checkScalar<char16_t>();
  checkScalar<char32_t>();
  checkScalar<short>();
  checkScalar<unsigned short>();
  checkScalar<int>();
  checkScalar<unsigned int>();
  checkScalar<long>();
  checkScalar<unsigned long>();
  checkScalar<long long>();
  checkScalar<unsigned long long>();
  checkScalar<float>();
  checkScalar<double>();
  checkScalar<long double>();
  const NCollection_DefaultHasher<int> aHasher;
  EXPECT_NE(aHasher(-1), aHasher(1));
  const std::array<int64_t, 5>             aKeys = {INT64_MIN, -1, 0, 1, INT64_MAX};
  NCollection_DataMap<int64_t, size_t>     aNodeMap;
  NCollection_FlatDataMap<int64_t, size_t> aFlatMap;
  for (size_t anIndex = 0; anIndex < aKeys.size(); ++anIndex)
  {
    aNodeMap.Bind(aKeys[anIndex], anIndex);
    aFlatMap.Bind(aKeys[anIndex], anIndex);
  }
  for (size_t anIndex = 0; anIndex < aKeys.size(); ++anIndex)
  {
    EXPECT_EQ(aNodeMap.Find(aKeys[anIndex]), anIndex);
    EXPECT_EQ(aFlatMap.Find(aKeys[anIndex]), anIndex);
  }
}

TEST(NCollection_DefaultHasherTest, FloatingZeroHasOneHashAndOneEntry)
{
  EXPECT_EQ(NCollection_DefaultHasher<float>{}(0.0f), NCollection_DefaultHasher<float>{}(-0.0f));
  EXPECT_EQ(NCollection_DefaultHasher<double>{}(0.0), NCollection_DefaultHasher<double>{}(-0.0));
  EXPECT_EQ(NCollection_DefaultHasher<long double>{}(0.0L),
            NCollection_DefaultHasher<long double>{}(-0.0L));
  NCollection_DataMap<double, int>     aNodeMap;
  NCollection_FlatDataMap<double, int> aFlatMap;
  aNodeMap.Bind(0.0, 1);
  aFlatMap.Bind(0.0, 1);
  aNodeMap.Bind(-0.0, 2);
  aFlatMap.Bind(-0.0, 2);
  EXPECT_EQ(aNodeMap.Size(), 1u);
  EXPECT_EQ(aFlatMap.Size(), 1u);
  EXPECT_EQ(aNodeMap.Find(0.0), 2);
  EXPECT_EQ(aFlatMap.Find(0.0), 2);
}

TEST(NCollection_DefaultHasherTest, EvenlySpacedFloatsUseFlatMapBuckets)
{
  constexpr int                          THE_KEY_COUNT = 65536;
  std::array<bool, 2 * THE_KEY_COUNT>    aUsed{};
  const NCollection_DefaultHasher<float> aHasher;
  for (int anIndex = 0; anIndex < THE_KEY_COUNT; ++anIndex)
  {
    const float aKey                          = static_cast<float>(anIndex) * 0.125f - 127.5f;
    aUsed[aHasher(aKey) & (aUsed.size() - 1)] = true;
  }
  EXPECT_GT(std::count(aUsed.begin(), aUsed.end(), true), 3 * THE_KEY_COUNT / 4);
}

TEST(NCollection_DefaultHasherTest, StridedIntegersUseLargeFlatMapBuckets)
{
  constexpr size_t                     THE_KEY_COUNT    = 65536;
  constexpr size_t                     THE_BUCKET_COUNT = 524288;
  const NCollection_DefaultHasher<int> aHasher;
  for (const uint32_t aStride : {UINT32_C(256), UINT32_C(4096)})
  {
    NCollection_Array1<bool> aUsed(0, static_cast<int>(THE_BUCKET_COUNT - 1));
    aUsed.Init(false);
    size_t aDistinctBuckets = 0;
    for (size_t anIndex = 0; anIndex < THE_KEY_COUNT; ++anIndex)
    {
      const int    aKey    = static_cast<int>(static_cast<uint32_t>(anIndex) * aStride);
      const size_t aBucket = aHasher(aKey) & (THE_BUCKET_COUNT - 1);
      if (!aUsed.At(aBucket))
      {
        aUsed.ChangeAt(aBucket) = true;
        ++aDistinctBuckets;
      }
    }
    EXPECT_GT(aDistinctBuckets, THE_KEY_COUNT * 7 / 8);
  }
}

TEST(NCollection_DefaultHasherTest, PointersAndHandlesKeepIdentity)
{
  std::array<int, 4096>           aValues{};
  std::array<bool, 1024>          aUsed{};
  NCollection_DefaultHasher<int*> aHasher;
  for (int& aValue : aValues)
  {
    aUsed[aHasher(&aValue) & 1023] = true;
  }
  EXPECT_GT(std::count(aUsed.begin(), aUsed.end(), true), 950);
  EXPECT_TRUE(aHasher(&aValues[0], &aValues[0]));
  EXPECT_FALSE(aHasher(&aValues[0], &aValues[1]));
  EXPECT_TRUE(aHasher(nullptr, nullptr));
  EXPECT_EQ(aHasher(nullptr), aHasher(nullptr));
  const occ::handle<Standard_Transient>                            aHandle = new Standard_Transient;
  const occ::handle<Standard_Transient>                            aCopy   = aHandle;
  const occ::handle<Standard_Transient>                            aNull;
  const NCollection_DefaultHasher<occ::handle<Standard_Transient>> aHandleHasher;
  EXPECT_TRUE(aHandleHasher(aHandle, aCopy));
  EXPECT_FALSE(aHandleHasher(aHandle, aNull));
  EXPECT_EQ(aHandleHasher(aHandle), aHandleHasher(aCopy));
  EXPECT_EQ(aHandleHasher(aHandle),
            NCollection_DefaultHasher<Standard_Transient*>{}(aHandle.get()));
}

TEST(NCollection_DefaultHasherTest, ClassKeysUseTheirStdHash)
{
  const TCollection_AsciiString                            aFirst("OCCT_hash_key");
  const TCollection_AsciiString                            aCopy(aFirst);
  const TCollection_AsciiString                            aSecond("OCCT_other_key");
  const NCollection_DefaultHasher<TCollection_AsciiString> aHasher;
  EXPECT_EQ(aHasher(aFirst), std::hash<TCollection_AsciiString>{}(aFirst));
  EXPECT_EQ(aHasher(aFirst), aHasher(aCopy));
  EXPECT_TRUE(aHasher(aFirst, aCopy));
  EXPECT_FALSE(aHasher(aFirst, aSecond));
}

TEST(NCollection_DefaultHasherTest, PatternedKeysSurviveMapMutation)
{
  NCollection_DataMap<uint64_t, size_t>     aNodeMap;
  NCollection_FlatDataMap<uint64_t, size_t> aFlatMap;
  for (size_t anIndex = 0; anIndex < 512; ++anIndex)
  {
    const uint64_t aKey = static_cast<uint64_t>(anIndex) << 40;
    aNodeMap.Bind(aKey, anIndex);
    aFlatMap.Bind(aKey, anIndex);
  }
  aNodeMap.ReSize(2048);
  aFlatMap.Reserve(2048);
  const NCollection_DataMap<uint64_t, size_t>     aNodeCopy(aNodeMap);
  const NCollection_FlatDataMap<uint64_t, size_t> aFlatCopy(aFlatMap);
  for (size_t anIndex = 0; anIndex < 512; ++anIndex)
  {
    const uint64_t aKey = static_cast<uint64_t>(anIndex) << 40;
    EXPECT_EQ(aNodeCopy.Find(aKey), anIndex);
    EXPECT_EQ(aFlatCopy.Find(aKey), anIndex);
    if ((anIndex & 1) == 0)
    {
      EXPECT_TRUE(aNodeMap.UnBind(aKey));
      EXPECT_TRUE(aFlatMap.UnBind(aKey));
    }
  }
  for (size_t anIndex = 0; anIndex < 512; ++anIndex)
  {
    const uint64_t aKey = static_cast<uint64_t>(anIndex) << 40;
    EXPECT_EQ(aNodeMap.IsBound(aKey), (anIndex & 1) != 0);
    EXPECT_EQ(aFlatMap.IsBound(aKey), (anIndex & 1) != 0);
  }
}

TEST(NCollection_DefaultHasherTest, NarrowHashRetainsUpperIntegerBits)
{
  std::array<bool, 1024> aUsed{};
  for (uint64_t anIndex = 0; anIndex < 4096; ++anIndex)
  {
    const uint32_t aHash = opencascade::hashInteger<uint64_t, uint32_t>(anIndex << 32);
    aUsed[aHash & 1023]  = true;
  }
  EXPECT_GT(std::count(aUsed.begin(), aUsed.end(), true), 950);
  EXPECT_NE((opencascade::hashInteger<uint64_t, uint32_t>(1)),
            (opencascade::hashInteger<uint64_t, uint32_t>((UINT64_C(1) << 32) + 1)));
  constexpr uint32_t aHash32 = opencascade::hashInteger<uint32_t, uint32_t>(123);
  constexpr uint64_t aHash64 = opencascade::hashInteger<uint64_t, uint64_t>(123);
  EXPECT_EQ(aHash32, UINT32_C(0x853bc00c));
  EXPECT_EQ(aHash64, UINT64_C(0x7fcb4990c961f6a8));
  constexpr size_t aDefaultHash = NCollection_DefaultHasher<int>{}(123);
  EXPECT_EQ(aDefaultHash, opencascade::hashInteger(123));
  EXPECT_EQ(opencascade::hashInteger(uint64_t{123}),
            sizeof(size_t) == 8 ? aHash64 : static_cast<uint32_t>(aHash64 ^ (aHash64 >> 32)));
}

TEST(NCollection_DefaultHasherTest, FloatingKeysKeepExactEquality)
{
  const std::array<double, 6> aKeys =
    {-HUGE_VAL, -1.0, 0.0, 1.0, std::nextafter(1.0, 2.0), HUGE_VAL};
  NCollection_DataMap<double, size_t>     aNodeMap;
  NCollection_FlatDataMap<double, size_t> aFlatMap;
  for (size_t anIndex = 0; anIndex < aKeys.size(); ++anIndex)
  {
    aNodeMap.Bind(aKeys[anIndex], anIndex);
    aFlatMap.Bind(aKeys[anIndex], anIndex);
  }
  EXPECT_EQ(aNodeMap.Size(), aKeys.size());
  EXPECT_EQ(aFlatMap.Size(), aKeys.size());
  for (size_t anIndex = 0; anIndex < aKeys.size(); ++anIndex)
  {
    EXPECT_EQ(aNodeMap.Find(aKeys[anIndex]), anIndex);
    EXPECT_EQ(aFlatMap.Find(aKeys[anIndex]), anIndex);
  }
  EXPECT_FALSE(NCollection_DefaultHasher<double>{}(NAN, NAN));
}

TEST(NCollection_DefaultHasherTest, ConstantCustomHashKeepsEquality)
{
  NCollection_FlatMap<int, CollisionHasher>          aSet;
  NCollection_FlatDataMap<int, int, CollisionHasher> aMap;
  for (int anIndex = 0; anIndex < 80; ++anIndex)
  {
    aSet.Emplace(anIndex);
    aMap.TryEmplace(anIndex, anIndex + 1);
  }
  for (int anIndex = 0; anIndex < 80; ++anIndex)
  {
    EXPECT_TRUE(aSet.Contains(anIndex));
    EXPECT_EQ(aMap.Find(anIndex), anIndex + 1);
  }
  for (int anIndex = 0; anIndex < 80; anIndex += 2)
  {
    EXPECT_TRUE(aSet.Remove(anIndex));
    EXPECT_TRUE(aMap.UnBind(anIndex));
  }
  for (int anIndex = 1; anIndex < 80; anIndex += 2)
  {
    EXPECT_TRUE(aSet.Contains(anIndex));
    EXPECT_EQ(aMap.Find(anIndex), anIndex + 1);
  }
}

TEST(NCollection_DefaultHasherTest, StringHashersKeepShortAndEmptyKeys)
{
  const std::array<const char*, 6> aKeys{"", "a", "ab", "abc", "abcd", "OCCT_hash"};
  NCollection_DataMap<TCollection_AsciiString, size_t>        aNodeMap;
  NCollection_FlatDataMap<TCollection_AsciiString, size_t>    aFlatMap;
  NCollection_FlatDataMap<TCollection_ExtendedString, size_t> aWideMap;
  const Standard_CStringHasher                                aCStringHasher;
  for (size_t anIndex = 0; anIndex < aKeys.size(); ++anIndex)
  {
    const TCollection_AsciiString    aKey(aKeys[anIndex]);
    const TCollection_ExtendedString aWideKey(aKeys[anIndex]);
    EXPECT_EQ(std::hash<TCollection_AsciiString>{}(aKey), aCStringHasher(aKeys[anIndex]));
    EXPECT_TRUE(aNodeMap.Bind(aKey, anIndex));
    EXPECT_TRUE(aFlatMap.Bind(aKey, anIndex));
    EXPECT_TRUE(aWideMap.Bind(aWideKey, anIndex));
  }
  for (size_t anIndex = 0; anIndex < aKeys.size(); ++anIndex)
  {
    EXPECT_EQ(aNodeMap.Find(TCollection_AsciiString(aKeys[anIndex])), anIndex);
    EXPECT_EQ(aFlatMap.Find(TCollection_AsciiString(aKeys[anIndex])), anIndex);
    EXPECT_EQ(aWideMap.Find(TCollection_ExtendedString(aKeys[anIndex])), anIndex);
  }
}

TEST(NCollection_PrimesTest, BucketStepsArePrime)
{
  size_t aPrevious = 0;
  for (int aStep = 0; aStep < 24; ++aStep)
  {
    const size_t aPrime = NCollection_Primes::NextPrimeForMap(aPrevious);
    ASSERT_GT(aPrime, aPrevious);
    EXPECT_EQ(NCollection_Primes::NextPrimeForMap(aPrime - 1), aPrime);
    for (size_t aDivisor = 2; aDivisor <= aPrime / aDivisor; ++aDivisor)
    {
      ASSERT_NE(aPrime % aDivisor, 0u) << aPrime << " has factor " << aDivisor;
    }
    aPrevious = aPrime;
  }
  EXPECT_EQ(NCollection_Primes::NextPrimeForMap(aPrevious), aPrevious + 1);
}
