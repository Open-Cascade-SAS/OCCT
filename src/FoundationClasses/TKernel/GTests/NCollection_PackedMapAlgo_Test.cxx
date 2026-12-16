// Copyright (c) 2025 OPEN CASCADE SAS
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

#include <NCollection_PackedMap.hxx>
#include <NCollection_PackedMapAlgo.hxx>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

namespace
{
// Typed tests for set operations on packed maps.
template <typename T>
class NCollection_PackedMapAlgoTypedTest : public testing::Test
{
protected:
  using MapType = NCollection_PackedMap<T>;
};

using TestedTypes = ::testing::Types<int, unsigned int, long, int64_t, size_t>;

TYPED_TEST_SUITE(NCollection_PackedMapAlgoTypedTest, TestedTypes);

//=================================================================================================
// Boolean Operations - Union
//=================================================================================================

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, Union)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(4));
  aMap2.Add(TypeParam(5));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Union(aResult, aMap1, aMap2);

  EXPECT_EQ(aResult.Extent(), 5);
  EXPECT_TRUE(aResult.Contains(TypeParam(1)));
  EXPECT_TRUE(aResult.Contains(TypeParam(2)));
  EXPECT_TRUE(aResult.Contains(TypeParam(3)));
  EXPECT_TRUE(aResult.Contains(TypeParam(4)));
  EXPECT_TRUE(aResult.Contains(TypeParam(5)));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, Unite)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(4));
  aMap2.Add(TypeParam(5));

  EXPECT_TRUE(NCollection_PackedMapAlgo::Unite(aMap1, aMap2));

  EXPECT_EQ(aMap1.Extent(), 5);
  EXPECT_TRUE(aMap1.Contains(TypeParam(1)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(2)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(3)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(4)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(5)));

  EXPECT_FALSE(NCollection_PackedMapAlgo::Unite(aMap1, aMap2));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, UniteInPlace)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));

  NCollection_PackedMapAlgo::Unite(aMap1, aMap2);

  EXPECT_EQ(aMap1.Extent(), 3);
  EXPECT_TRUE(aMap1.Contains(TypeParam(1)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(2)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(3)));
}

//=================================================================================================
// Boolean Operations - Intersection
//=================================================================================================

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, Intersection)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));
  aMap1.Add(TypeParam(4));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(5));
  aMap2.Add(TypeParam(6));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Intersection(aResult, aMap1, aMap2);

  EXPECT_EQ(aResult.Extent(), 2);
  EXPECT_TRUE(aResult.Contains(TypeParam(2)));
  EXPECT_TRUE(aResult.Contains(TypeParam(3)));
  EXPECT_FALSE(aResult.Contains(TypeParam(1)));
  EXPECT_FALSE(aResult.Contains(TypeParam(4)));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, Intersect)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));
  aMap1.Add(TypeParam(4));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(5));

  EXPECT_TRUE(NCollection_PackedMapAlgo::Intersect(aMap1, aMap2));

  EXPECT_EQ(aMap1.Extent(), 2);
  EXPECT_TRUE(aMap1.Contains(TypeParam(2)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(3)));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IntersectInPlace)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(4));

  NCollection_PackedMapAlgo::Intersect(aMap1, aMap2);

  EXPECT_EQ(aMap1.Extent(), 2);
  EXPECT_TRUE(aMap1.Contains(TypeParam(2)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(3)));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IntersectionDisjoint)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(4));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Intersection(aResult, aMap1, aMap2);

  EXPECT_TRUE(aResult.IsEmpty());
}

//=================================================================================================
// Boolean Operations - Subtraction
//=================================================================================================

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, Subtraction)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));
  aMap1.Add(TypeParam(4));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(5));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Subtraction(aResult, aMap1, aMap2);

  EXPECT_EQ(aResult.Extent(), 2);
  EXPECT_TRUE(aResult.Contains(TypeParam(1)));
  EXPECT_TRUE(aResult.Contains(TypeParam(4)));
  EXPECT_FALSE(aResult.Contains(TypeParam(2)));
  EXPECT_FALSE(aResult.Contains(TypeParam(3)));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, Subtract)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));
  aMap1.Add(TypeParam(4));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(5));

  EXPECT_TRUE(NCollection_PackedMapAlgo::Subtract(aMap1, aMap2));

  EXPECT_EQ(aMap1.Extent(), 2);
  EXPECT_TRUE(aMap1.Contains(TypeParam(1)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(4)));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, SubtractInPlace)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));

  NCollection_PackedMapAlgo::Subtract(aMap1, aMap2);

  EXPECT_EQ(aMap1.Extent(), 2);
  EXPECT_TRUE(aMap1.Contains(TypeParam(1)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(3)));
  EXPECT_FALSE(aMap1.Contains(TypeParam(2)));
}

//=================================================================================================
// Boolean Operations - Difference (XOR)
//=================================================================================================

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, Difference)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(4));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Difference(aResult, aMap1, aMap2);

  EXPECT_EQ(aResult.Extent(), 2);
  EXPECT_TRUE(aResult.Contains(TypeParam(1)));
  EXPECT_TRUE(aResult.Contains(TypeParam(4)));
  EXPECT_FALSE(aResult.Contains(TypeParam(2)));
  EXPECT_FALSE(aResult.Contains(TypeParam(3)));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, Differ)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(4));

  EXPECT_TRUE(NCollection_PackedMapAlgo::Differ(aMap1, aMap2));

  EXPECT_EQ(aMap1.Extent(), 2);
  EXPECT_TRUE(aMap1.Contains(TypeParam(1)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(4)));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, DifferInPlace)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));

  NCollection_PackedMapAlgo::Differ(aMap1, aMap2);

  EXPECT_EQ(aMap1.Extent(), 2);
  EXPECT_TRUE(aMap1.Contains(TypeParam(1)));
  EXPECT_TRUE(aMap1.Contains(TypeParam(3)));
  EXPECT_FALSE(aMap1.Contains(TypeParam(2)));
}

//=================================================================================================
// Comparison Operations
//=================================================================================================

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IsEqual)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(1));
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));

  EXPECT_TRUE(NCollection_PackedMapAlgo::IsEqual(aMap1, aMap2));

  aMap2.Add(TypeParam(4));
  EXPECT_FALSE(NCollection_PackedMapAlgo::IsEqual(aMap1, aMap2));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IsEqualEmpty)
{
  typename TestFixture::MapType aMap1;
  typename TestFixture::MapType aMap2;

  EXPECT_TRUE(NCollection_PackedMapAlgo::IsEqual(aMap1, aMap2));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IsSubset)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(1));
  aMap2.Add(TypeParam(2));
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(4));

  EXPECT_TRUE(NCollection_PackedMapAlgo::IsSubset(aMap1, aMap2));
  EXPECT_FALSE(NCollection_PackedMapAlgo::IsSubset(aMap2, aMap1));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IsSubsetSame)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(1));
  aMap2.Add(TypeParam(2));

  EXPECT_TRUE(NCollection_PackedMapAlgo::IsSubset(aMap1, aMap2));
  EXPECT_TRUE(NCollection_PackedMapAlgo::IsSubset(aMap2, aMap1));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IsSubsetEmpty)
{
  typename TestFixture::MapType aEmptyMap;
  typename TestFixture::MapType aMap;
  aMap.Add(TypeParam(1));

  EXPECT_TRUE(NCollection_PackedMapAlgo::IsSubset(aEmptyMap, aMap));
  EXPECT_TRUE(NCollection_PackedMapAlgo::IsSubset(aEmptyMap, aEmptyMap));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, HasIntersection)
{
  typename TestFixture::MapType aMap1;
  aMap1.Add(TypeParam(1));
  aMap1.Add(TypeParam(2));
  aMap1.Add(TypeParam(3));

  typename TestFixture::MapType aMap2;
  aMap2.Add(TypeParam(3));
  aMap2.Add(TypeParam(4));
  aMap2.Add(TypeParam(5));

  EXPECT_TRUE(NCollection_PackedMapAlgo::HasIntersection(aMap1, aMap2));

  typename TestFixture::MapType aMap3;
  aMap3.Add(TypeParam(10));
  aMap3.Add(TypeParam(20));

  EXPECT_FALSE(NCollection_PackedMapAlgo::HasIntersection(aMap1, aMap3));
}

//=================================================================================================
// Self-Operations Tests
//=================================================================================================

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, UnionWithSelf)
{
  typename TestFixture::MapType aMap;
  aMap.Add(TypeParam(1));
  aMap.Add(TypeParam(2));
  aMap.Add(TypeParam(3));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Union(aResult, aMap, aMap);

  EXPECT_EQ(aResult.Extent(), 3);
  EXPECT_TRUE(NCollection_PackedMapAlgo::IsEqual(aResult, aMap));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IntersectionWithSelf)
{
  typename TestFixture::MapType aMap;
  aMap.Add(TypeParam(1));
  aMap.Add(TypeParam(2));
  aMap.Add(TypeParam(3));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Intersection(aResult, aMap, aMap);

  EXPECT_EQ(aResult.Extent(), 3);
  EXPECT_TRUE(NCollection_PackedMapAlgo::IsEqual(aResult, aMap));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, SubtractionFromSelf)
{
  typename TestFixture::MapType aMap;
  aMap.Add(TypeParam(1));
  aMap.Add(TypeParam(2));
  aMap.Add(TypeParam(3));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Subtraction(aResult, aMap, aMap);

  EXPECT_TRUE(aResult.IsEmpty());
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, DifferenceWithSelf)
{
  typename TestFixture::MapType aMap;
  aMap.Add(TypeParam(1));
  aMap.Add(TypeParam(2));
  aMap.Add(TypeParam(3));

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Difference(aResult, aMap, aMap);

  EXPECT_TRUE(aResult.IsEmpty());
}

//=================================================================================================
// Empty Map Operations
//=================================================================================================

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, UnionWithEmpty)
{
  typename TestFixture::MapType aMap;
  aMap.Add(TypeParam(1));
  aMap.Add(TypeParam(2));

  typename TestFixture::MapType aEmpty;

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Union(aResult, aMap, aEmpty);

  EXPECT_TRUE(NCollection_PackedMapAlgo::IsEqual(aResult, aMap));
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, IntersectionWithEmpty)
{
  typename TestFixture::MapType aMap;
  aMap.Add(TypeParam(1));
  aMap.Add(TypeParam(2));

  typename TestFixture::MapType aEmpty;

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Intersection(aResult, aMap, aEmpty);

  EXPECT_TRUE(aResult.IsEmpty());
}

TYPED_TEST(NCollection_PackedMapAlgoTypedTest, SubtractionEmpty)
{
  typename TestFixture::MapType aMap;
  aMap.Add(TypeParam(1));
  aMap.Add(TypeParam(2));

  typename TestFixture::MapType aEmpty;

  typename TestFixture::MapType aResult;
  NCollection_PackedMapAlgo::Subtraction(aResult, aMap, aEmpty);

  EXPECT_TRUE(NCollection_PackedMapAlgo::IsEqual(aResult, aMap));

  typename TestFixture::MapType aResult2;
  NCollection_PackedMapAlgo::Subtraction(aResult2, aEmpty, aMap);

  EXPECT_TRUE(aResult2.IsEmpty());
}

} // namespace
