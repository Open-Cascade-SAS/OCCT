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

#include <NCollection_Array1.hxx>
#include <Standard_Integer.hxx>
#include <Standard_OutOfMemory.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <random>
#include <vector>

TEST(NCollection_Array1Test, DefaultConstructor)
{
  NCollection_Array1<int> anArray;

  EXPECT_EQ(0, anArray.Length());
  EXPECT_TRUE(anArray.IsEmpty());
  EXPECT_EQ(1, anArray.Lower());
  EXPECT_EQ(0, anArray.Upper());
}

TEST(NCollection_Array1Test, EmptyRangesAndDefaultIterators)
{
  NCollection_Array1<int> anArray;

  EXPECT_EQ(anArray.begin(), anArray.end());
  EXPECT_EQ(anArray.cbegin(), anArray.cend());

  int aCount = 0;
  for (const int aValue : anArray)
  {
    (void)aValue;
    ++aCount;
  }
  EXPECT_EQ(0, aCount);

  NCollection_Array1<int>::Iterator      anIterator;
  NCollection_Array1<int>::ConstIterator aConstIterator;
  EXPECT_FALSE(anIterator.More());
  EXPECT_FALSE(aConstIterator.More());
}

TEST(NCollection_Array1Test, ConstructorWithBounds)
{
  // Test constructor with explicit bounds
  NCollection_Array1<int> anArray(1, 5);
  EXPECT_EQ(5, anArray.Size());
  EXPECT_EQ(1, anArray.Lower());
  EXPECT_EQ(5, anArray.Upper());
}

TEST(NCollection_Array1Test, ConstructorWithSizeTUpperUsesBounds)
{
  const size_t            anUpper = 3;
  NCollection_Array1<int> anArray(1, anUpper);

  EXPECT_TRUE(anArray.IsDeletable());
  EXPECT_EQ(3u, anArray.Size());
  EXPECT_EQ(1, anArray.Lower());
  EXPECT_EQ(3, anArray.Upper());

  anArray.ChangeValue(1) = 10;
  anArray.ChangeValue(2) = 20;
  anArray.ChangeValue(3) = 30;

  EXPECT_EQ(10, anArray.Value(1));
  EXPECT_EQ(20, anArray.Value(2));
  EXPECT_EQ(30, anArray.Value(3));
}

TEST(NCollection_Array1Test, ReferenceSizeConstructorRequiresExplicitBufferPolicy)
{
  int aBuffer[3] = {1, 2, 3};

  NCollection_Array1<int> aView(aBuffer[0], size_t(3), true);
  EXPECT_FALSE(aView.IsDeletable());
  EXPECT_EQ(0, aView.Lower());
  EXPECT_EQ(2, aView.Upper());
  EXPECT_EQ(aBuffer, &aView.ChangeFirst());
  aView.ChangeAt(1) = 20;
  EXPECT_EQ(20, aBuffer[1]);

  NCollection_Array1<int> anOwned(aBuffer[0], size_t(3), false);
  EXPECT_TRUE(anOwned.IsDeletable());
  EXPECT_EQ(0, anOwned.Lower());
  EXPECT_EQ(2, anOwned.Upper());
  EXPECT_NE(aBuffer, &anOwned.ChangeFirst());
}

TEST(NCollection_Array1Test, ConstructorWithNegativeBounds)
{
  // Test constructor with negative bounds
  NCollection_Array1<int> anArray(-3, 2);
  EXPECT_EQ(6, anArray.Size());
  EXPECT_EQ(-3, anArray.Lower());
  EXPECT_EQ(2, anArray.Upper());
}

TEST(NCollection_Array1Test, AssignmentValue)
{
  NCollection_Array1<int> anArray(1, 5);

  // Initialize array
  for (int i = anArray.Lower(); i <= anArray.Upper(); i++)
  {
    anArray(i) = i * 10;
  }

  // Verify values
  for (int i = anArray.Lower(); i <= anArray.Upper(); i++)
  {
    EXPECT_EQ(i * 10, anArray(i));
  }

  // Test Value vs operator()
  for (int i = anArray.Lower(); i <= anArray.Upper(); i++)
  {
    EXPECT_EQ(anArray.Value(i), anArray(i));
  }
}

TEST(NCollection_Array1Test, CopyConstructor)
{
  NCollection_Array1<int> anArray1(1, 5);

  // Initialize array
  for (int i = anArray1.Lower(); i <= anArray1.Upper(); i++)
  {
    anArray1(i) = i * 10;
  }

  // Copy construct
  NCollection_Array1<int> anArray2(anArray1);

  // Verify copy
  EXPECT_EQ(anArray1.Length(), anArray2.Length());
  EXPECT_EQ(anArray1.Lower(), anArray2.Lower());
  EXPECT_EQ(anArray1.Upper(), anArray2.Upper());

  for (int i = anArray1.Lower(); i <= anArray1.Upper(); i++)
  {
    EXPECT_EQ(anArray1(i), anArray2(i));
  }

  // Modify original to ensure deep copy
  anArray1(3) = 999;
  EXPECT_NE(anArray1(3), anArray2(3));
}

TEST(NCollection_Array1Test, ValueAccess)
{
  NCollection_Array1<int> anArray(1, 5);

  // Set values
  for (int i = 1; i <= 5; i++)
  {
    anArray.SetValue(i, i * 10);
  }

  // Check values
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10, anArray.Value(i));
    EXPECT_EQ(i * 10, anArray(i)); // Using operator()
  }
}

TEST(NCollection_Array1Test, ChangeValueAccess)
{
  NCollection_Array1<int> anArray(1, 5);

  // Set values using ChangeValue
  for (int i = 1; i <= 5; i++)
  {
    anArray.ChangeValue(i) = i * 10;
  }

  // Check values
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10, anArray(i));
  }

  // Modify values through references
  for (int i = 1; i <= 5; i++)
  {
    anArray.ChangeValue(i) += 5;
  }

  // Check modified values
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10 + 5, anArray(i));
  }
}

TEST(NCollection_Array1Test, AssignmentOperator)
{
  NCollection_Array1<int> anArray1(1, 5);

  // Initialize array
  for (int i = anArray1.Lower(); i <= anArray1.Upper(); i++)
  {
    anArray1(i) = i * 10;
  }

  // Test assignment
  NCollection_Array1<int> anArray2(11, 15);
  anArray2 = anArray1;

  // Verify assignment result
  EXPECT_EQ(anArray1.Length(), anArray2.Length());
  EXPECT_EQ(anArray1.Lower(), anArray2.Lower());
  EXPECT_EQ(anArray1.Upper(), anArray2.Upper());

  for (int i = anArray1.Lower(); i <= anArray1.Upper(); i++)
  {
    EXPECT_EQ(anArray1(i), anArray2(i));
  }
}

TEST(NCollection_Array1Test, AssignmentOperatorDifferentSize)
{
  NCollection_Array1<int> anArray1(5, 8);
  for (int anIndex = anArray1.Lower(); anIndex <= anArray1.Upper(); ++anIndex)
  {
    anArray1(anIndex) = anIndex * 10;
  }

  NCollection_Array1<int> anArray2(1, 2);
  anArray2 = anArray1;

  EXPECT_EQ(4, anArray2.Length());
  EXPECT_EQ(5, anArray2.Lower());
  EXPECT_EQ(8, anArray2.Upper());
  for (int anIndex = anArray1.Lower(); anIndex <= anArray1.Upper(); ++anIndex)
  {
    EXPECT_EQ(anArray1(anIndex), anArray2(anIndex));
  }
}

TEST(NCollection_Array1Test, AssignmentOperatorReusesSameSizeOwnedStorage)
{
  NCollection_Array1<int> anArray(1, 6);
  int*                    anInitialPointer = &anArray.ChangeFirst();

  NCollection_Array1<int> aSource(20, 25);
  for (int anIndex = aSource.Lower(); anIndex <= aSource.Upper(); ++anIndex)
  {
    aSource(anIndex) = anIndex * 10;
  }

  anArray = aSource;

  EXPECT_EQ(anInitialPointer, &anArray.ChangeFirst());
  EXPECT_EQ(20, anArray.Lower());
  EXPECT_EQ(25, anArray.Upper());
  for (int anIndex = aSource.Lower(); anIndex <= aSource.Upper(); ++anIndex)
  {
    EXPECT_EQ(aSource(anIndex), anArray(anIndex));
  }
}

TEST(NCollection_Array1Test, AssignmentOperatorReusesSameSizeExternalBuffer)
{
  int aBuffer[3] = {0, 0, 0};

  NCollection_Array1<int> anArray(aBuffer, 3);
  NCollection_Array1<int> aSource(7, 9);
  for (int anIndex = aSource.Lower(); anIndex <= aSource.Upper(); ++anIndex)
  {
    aSource(anIndex) = anIndex * 10;
  }

  anArray = aSource;

  EXPECT_FALSE(anArray.IsDeletable());
  EXPECT_EQ(7, anArray.Lower());
  EXPECT_EQ(9, anArray.Upper());
  EXPECT_EQ(70, aBuffer[0]);
  EXPECT_EQ(80, aBuffer[1]);
  EXPECT_EQ(90, aBuffer[2]);
}

TEST(NCollection_Array1Test, AssignmentOperatorDetachesDifferentSizeExternalBuffer)
{
  int aBuffer[3] = {1, 2, 3};

  NCollection_Array1<int> anArray(aBuffer, 3);
  NCollection_Array1<int> aSource(7, 10);
  for (int anIndex = aSource.Lower(); anIndex <= aSource.Upper(); ++anIndex)
  {
    aSource(anIndex) = anIndex * 10;
  }

  anArray = aSource;

  EXPECT_TRUE(anArray.IsDeletable());
  EXPECT_NE(aBuffer, &anArray.ChangeFirst());
  EXPECT_EQ(7, anArray.Lower());
  EXPECT_EQ(10, anArray.Upper());
  EXPECT_EQ(1, aBuffer[0]);
  EXPECT_EQ(2, aBuffer[1]);
  EXPECT_EQ(3, aBuffer[2]);
  for (int anIndex = aSource.Lower(); anIndex <= aSource.Upper(); ++anIndex)
  {
    EXPECT_EQ(aSource(anIndex), anArray(anIndex));
  }
}

TEST(NCollection_Array1Test, AssignmentOperatorEmptySource)
{
  NCollection_Array1<int> anArray(1, 5);
  NCollection_Array1<int> anEmpty;

  anArray = anEmpty;

  EXPECT_EQ(0, anArray.Length());
  EXPECT_EQ(1, anArray.Lower());
  EXPECT_TRUE(anArray.IsEmpty());
}

TEST(NCollection_Array1Test, CopyValuesPreservesBounds)
{
  NCollection_Array1<int> aSource(1, 5);
  for (int anIndex = aSource.Lower(); anIndex <= aSource.Upper(); ++anIndex)
  {
    aSource(anIndex) = anIndex * 10;
  }

  NCollection_Array1<int> anArray(11, 15);
  anArray.CopyValues(aSource);

  EXPECT_EQ(11, anArray.Lower());
  EXPECT_EQ(15, anArray.Upper());
  for (int anIndex = 0; anIndex < anArray.Length(); ++anIndex)
  {
    EXPECT_EQ(aSource(aSource.Lower() + anIndex), anArray(anArray.Lower() + anIndex));
  }
}

TEST(NCollection_Array1Test, CopyValuesDifferentSize)
{
  [[maybe_unused]] NCollection_Array1<int> anArray(1, 5);
  [[maybe_unused]] NCollection_Array1<int> aSource(1, 4);
#ifndef No_Exception
  EXPECT_THROW(anArray.CopyValues(aSource), Standard_DimensionMismatch);
#endif
}

TEST(NCollection_Array1Test, Move)
{
  NCollection_Array1<int> anArray1(1, 5);

  // Initialize array
  for (int i = anArray1.Lower(); i <= anArray1.Upper(); i++)
  {
    anArray1(i) = i * 10;
  }

  // Test Move method
  NCollection_Array1<int> anArray2(11, 15);
  anArray2.Move(anArray1);

  // Verify move result
  EXPECT_EQ(5, anArray2.Length());
  EXPECT_EQ(1, anArray2.Lower());
  EXPECT_EQ(5, anArray2.Upper());

  // Original array is not keep referencing the same data
  EXPECT_EQ(anArray1.Length(), 0);
  EXPECT_EQ(anArray1.Lower(), 1);
}

TEST(NCollection_Array1Test, Init)
{
  NCollection_Array1<int> anArray(1, 5);

  // Test Init method
  anArray.Init(42);

  // Verify all values initialized
  for (int i = anArray.Lower(); i <= anArray.Upper(); i++)
  {
    EXPECT_EQ(42, anArray(i));
  }
}

TEST(NCollection_Array1Test, SetValue)
{
  NCollection_Array1<int> anArray(1, 5);

  // Test SetValue method
  anArray.SetValue(3, 123);

  // Verify value set
  EXPECT_EQ(123, anArray(3));
}

TEST(NCollection_Array1Test, FirstLast)
{
  NCollection_Array1<int> anArray(5, 10);

  anArray(5)  = 55;
  anArray(10) = 1010;

  // Test First and Last methods
  EXPECT_EQ(55, anArray.First());
  EXPECT_EQ(1010, anArray.Last());

  // Change First and Last
  anArray.ChangeFirst() = 555;
  anArray.ChangeLast()  = 10101;

  EXPECT_EQ(555, anArray.First());
  EXPECT_EQ(10101, anArray.Last());
}

TEST(NCollection_Array1Test, STLIteration)
{
  NCollection_Array1<int> anArray(1, 5);
  for (int i = anArray.Lower(); i <= anArray.Upper(); i++)
  {
    anArray(i) = i * 10;
  }

  // Test STL-style iteration
  int index = 1;
  for (const auto& val : anArray)
  {
    EXPECT_EQ(index * 10, val);
    index++;
  }

  const NCollection_Array1<int>& aConstArray = anArray;
  EXPECT_EQ(aConstArray.begin(), aConstArray.cbegin());
  EXPECT_EQ(aConstArray.end(), aConstArray.cend());

  const auto aFound = std::find(aConstArray.cbegin(), aConstArray.cend(), 30);
  ASSERT_NE(aConstArray.cend(), aFound);
  EXPECT_EQ(30, *aFound);
}

TEST(NCollection_Array1Test, Resize)
{
  NCollection_Array1<int> anArray(1, 5);
  for (int i = anArray.Lower(); i <= anArray.Upper(); i++)
  {
    anArray(i) = i * 10;
  }

  // Test Resize method - increasing size
  anArray.Resize(1, 10, true);

  // Check new size
  EXPECT_EQ(10, anArray.Length());
  EXPECT_EQ(1, anArray.Lower());
  EXPECT_EQ(10, anArray.Upper());

  // Verify original data preserved
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10, anArray(i));
  }

  // Test Resize method - decreasing size
  NCollection_Array1<int> anArray2(1, 10);
  for (int i = anArray2.Lower(); i <= anArray2.Upper(); i++)
  {
    anArray2(i) = i * 10;
  }

  anArray2.Resize(1, 5, true);

  // Check new size
  EXPECT_EQ(5, anArray2.Length());
  EXPECT_EQ(1, anArray2.Lower());
  EXPECT_EQ(5, anArray2.Upper());

  // Verify original data preserved
  for (int i = 1; i <= 5; i++)
  {
    EXPECT_EQ(i * 10, anArray2(i));
  }
}

TEST(NCollection_Array1Test, ChangeValue)
{
  NCollection_Array1<int> anArray(1, 5);
  anArray.Init(42);

  // Test ChangeValue method
  anArray.ChangeValue(3) = 123;

  // Verify value changed
  EXPECT_EQ(123, anArray(3));

  // Verify other values unchanged
  EXPECT_EQ(42, anArray(1));
  EXPECT_EQ(42, anArray(2));
  EXPECT_EQ(42, anArray(4));
  EXPECT_EQ(42, anArray(5));
}

TEST(NCollection_Array1Test, IteratorAccess)
{
  NCollection_Array1<int> anArray(1, 5);
  for (int i = 1; i <= 5; i++)
  {
    anArray(i) = i * 10;
  }

  // Test iteration using STL-compatible iterators
  int index = 1;
  for (auto it = anArray.begin(); it != anArray.end(); ++it, ++index)
  {
    EXPECT_EQ(index * 10, *it);
  }

  // Test range-based for loop
  index = 1;
  for (const auto& value : anArray)
  {
    EXPECT_EQ(index * 10, value);
    index++;
  }
}

TEST(NCollection_Array1Test, STLAlgorithmCompatibility_MinMax)
{
  const int               size = 100;
  NCollection_Array1<int> anArray(1, size);
  std::vector<int>        aVector;

  std::mt19937                       aGenerator(1); // Fixed seed for reproducible tests
  std::uniform_int_distribution<int> aDistribution(0, RAND_MAX);
  for (int anIdx = 1; anIdx <= size; ++anIdx)
  {
    int aVal       = aDistribution(aGenerator);
    anArray(anIdx) = aVal;
    aVector.push_back(aVal);
  }

  auto aMinOCCT = std::min_element(anArray.begin(), anArray.end());
  auto aMinStd  = std::min_element(aVector.begin(), aVector.end());

  auto aMaxOCCT = std::max_element(anArray.begin(), anArray.end());
  auto aMaxStd  = std::max_element(aVector.begin(), aVector.end());

  EXPECT_EQ(*aMinOCCT, *aMinStd);
  EXPECT_EQ(*aMaxOCCT, *aMaxStd);
}

TEST(NCollection_Array1Test, STLAlgorithmCompatibility_Replace)
{
  const int               size = 100;
  NCollection_Array1<int> anArray(1, size);
  std::vector<int>        aVector;

  std::mt19937                       aGenerator(1); // Fixed seed for reproducible tests
  std::uniform_int_distribution<int> aDistribution(0, RAND_MAX);
  for (int anIdx = 1; anIdx <= size; ++anIdx)
  {
    int aVal       = aDistribution(aGenerator);
    anArray(anIdx) = aVal;
    aVector.push_back(aVal);
  }

  int aTargetValue = aVector.back();
  int aNewValue    = -1;

  std::replace(anArray.begin(), anArray.end(), aTargetValue, aNewValue);
  std::replace(aVector.begin(), aVector.end(), aTargetValue, aNewValue);

  EXPECT_TRUE(std::equal(anArray.begin(), anArray.end(), aVector.begin()));
}

TEST(NCollection_Array1Test, STLAlgorithmCompatibility_Sort)
{
  const int               size = 100;
  NCollection_Array1<int> anArray(1, size);
  std::vector<int>        aVector;

  std::mt19937                       aGenerator(1); // Fixed seed for reproducible tests
  std::uniform_int_distribution<int> aDistribution(0, RAND_MAX);
  for (int anIdx = 1; anIdx <= size; ++anIdx)
  {
    int aVal       = aDistribution(aGenerator);
    anArray(anIdx) = aVal;
    aVector.push_back(aVal);
  }

  std::sort(anArray.begin(), anArray.end());
  std::sort(aVector.begin(), aVector.end());

  EXPECT_TRUE(std::equal(anArray.begin(), anArray.end(), aVector.begin()));
}

// Helper struct for testing in-place construction with multiple arguments
struct Array1MultiArgType
{
  int    myA;
  double myB;

  Array1MultiArgType()
      : myA(0),
        myB(0.0)
  {
  }

  Array1MultiArgType(int theA, double theB)
      : myA(theA),
        myB(theB)
  {
  }
};

TEST(NCollection_Array1Test, EmplaceValue)
{
  NCollection_Array1<Array1MultiArgType> anArray(1, 5);

  // Test EmplaceValue with multiple constructor arguments
  Array1MultiArgType& aRef1 = anArray.EmplaceValue(1, 42, 3.14);
  EXPECT_EQ(42, aRef1.myA);
  EXPECT_NEAR(3.14, aRef1.myB, 1e-10);

  Array1MultiArgType& aRef2 = anArray.EmplaceValue(3, 100, 2.71);
  EXPECT_EQ(100, aRef2.myA);
  EXPECT_NEAR(2.71, aRef2.myB, 1e-10);

  // Verify the values are in the array
  EXPECT_EQ(42, anArray(1).myA);
  EXPECT_EQ(100, anArray(3).myA);

  // Verify other elements are default-constructed
  EXPECT_EQ(0, anArray(2).myA);
  EXPECT_EQ(0, anArray(4).myA);
  EXPECT_EQ(0, anArray(5).myA);
}

TEST(NCollection_Array1Test, EmplaceValue_ReplacesExisting)
{
  NCollection_Array1<Array1MultiArgType> anArray(1, 3);

  // Set initial values
  anArray.EmplaceValue(1, 10, 1.0);
  anArray.EmplaceValue(2, 20, 2.0);
  anArray.EmplaceValue(3, 30, 3.0);

  // Replace value at index 2
  Array1MultiArgType& aRef = anArray.EmplaceValue(2, 200, 20.0);
  EXPECT_EQ(200, aRef.myA);
  EXPECT_NEAR(20.0, aRef.myB, 1e-10);

  // Verify other values unchanged
  EXPECT_EQ(10, anArray(1).myA);
  EXPECT_EQ(200, anArray(2).myA);
  EXPECT_EQ(30, anArray(3).myA);
}

// ============================================================================
// Zero-based (size_t) construction mode tests
// ============================================================================

TEST(NCollection_Array1Test, SizeConstructor_AllocatesCorrectly)
{
  const size_t            aSize = 10;
  NCollection_Array1<int> anArray(aSize);

  EXPECT_EQ(aSize, anArray.Size());
  EXPECT_EQ(0, anArray.Lower());
  EXPECT_EQ(static_cast<int>(aSize) - 1, anArray.Upper());
  EXPECT_FALSE(anArray.IsEmpty());
  EXPECT_TRUE(anArray.IsDeletable());
}

TEST(NCollection_Array1Test, SizeConstructor_ZeroSize)
{
  NCollection_Array1<int> anArray(static_cast<size_t>(0));

  EXPECT_EQ(0u, anArray.Size());
  EXPECT_TRUE(anArray.IsEmpty());
}

TEST(NCollection_Array1Test, SizeConstructor_AtAccess)
{
  const size_t            aSize = 5;
  NCollection_Array1<int> anArray(aSize);

  for (size_t i = 0; i < aSize; ++i)
  {
    anArray.ChangeAt(i) = static_cast<int>(i * 10);
  }

  for (size_t i = 0; i < aSize; ++i)
  {
    EXPECT_EQ(static_cast<int>(i * 10), anArray.At(i));
  }
}

TEST(NCollection_Array1Test, SizeConstructor_IteratorAccess)
{
  const size_t            aSize = 6;
  NCollection_Array1<int> anArray(aSize);

  int aFill = 0;
  for (auto& aVal : anArray)
  {
    aVal = aFill++;
  }

  int aCheck = 0;
  for (const auto& aVal : anArray)
  {
    EXPECT_EQ(aCheck++, aVal);
  }
  EXPECT_EQ(static_cast<int>(aSize), aCheck);
}

TEST(NCollection_Array1Test, SizeConstructor_LegacyValueOperator)
{
  // When lower==0, operator[](i) should also work 0-based
  const size_t            aSize = 4;
  NCollection_Array1<int> anArray(aSize);
  for (size_t i = 0; i < aSize; ++i)
  {
    anArray[static_cast<int>(i)] = static_cast<int>(i + 100);
  }
  for (size_t i = 0; i < aSize; ++i)
  {
    EXPECT_EQ(static_cast<int>(i + 100), anArray[static_cast<int>(i)]);
  }
}

TEST(NCollection_Array1Test, SizeConstructor_BufferReuse_NotOwner)
{
  int                     aBuf[8] = {10, 20, 30, 40, 50, 60, 70, 80};
  NCollection_Array1<int> anArray(aBuf, 8);

  EXPECT_FALSE(anArray.IsDeletable());
  EXPECT_EQ(8u, anArray.Size());
  EXPECT_EQ(0, anArray.Lower());
  EXPECT_EQ(7, anArray.Upper());
}

TEST(NCollection_Array1Test, SizeConstructor_BufferReuse_DataPreserved)
{
  int                     aBuf[5] = {1, 2, 3, 4, 5};
  NCollection_Array1<int> anArray(aBuf, 5);

  for (size_t i = 0; i < 5; ++i)
  {
    EXPECT_EQ(static_cast<int>(i + 1), anArray.At(i));
  }
}

TEST(NCollection_Array1Test, SizeConstructor_BufferReuse_WritesGoToBuffer)
{
  int aBuf[4] = {0, 0, 0, 0};
  {
    NCollection_Array1<int> anArray(aBuf, 4);
    for (size_t i = 0; i < 4; ++i)
    {
      anArray.ChangeAt(i) = static_cast<int>(i + 7);
    }
  }
  // After array goes out of scope, buffer should still hold written values
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_EQ(i + 7, aBuf[i]);
  }
}

TEST(NCollection_Array1Test, SizeConstructor_StdVectorBufferReuse)
{
  std::vector<int>        aVector = {1, 2, 3, 4};
  NCollection_Array1<int> anArray(aVector.data(), aVector.size());

  EXPECT_FALSE(anArray.IsDeletable());
  EXPECT_EQ(aVector.size(), anArray.Size());
  anArray.ChangeAt(2) = 30;
  EXPECT_EQ(30, aVector[2]);
}

TEST(NCollection_Array1Test, SizeConstructor_Resize_Grow)
{
  NCollection_Array1<int> anArray(static_cast<size_t>(3));
  anArray.ChangeAt(0) = 10;
  anArray.ChangeAt(1) = 20;
  anArray.ChangeAt(2) = 30;

  anArray.Resize(static_cast<size_t>(5), true);

  EXPECT_EQ(5u, anArray.Size());
  EXPECT_EQ(10, anArray.At(0));
  EXPECT_EQ(20, anArray.At(1));
  EXPECT_EQ(30, anArray.At(2));
}

TEST(NCollection_Array1Test, SizeConstructor_Resize_Shrink)
{
  NCollection_Array1<int> anArray(static_cast<size_t>(5));
  for (size_t i = 0; i < 5; ++i)
  {
    anArray.ChangeAt(i) = static_cast<int>(i);
  }

  anArray.Resize(static_cast<size_t>(3), true);

  EXPECT_EQ(3u, anArray.Size());
  EXPECT_EQ(0, anArray.At(0));
  EXPECT_EQ(1, anArray.At(1));
  EXPECT_EQ(2, anArray.At(2));
}

TEST(NCollection_Array1Test, SizeConstructor_Resize_NoData)
{
  NCollection_Array1<int> anArray(static_cast<size_t>(4));
  anArray.ChangeAt(0) = 99;

  anArray.Resize(static_cast<size_t>(6), false);

  EXPECT_EQ(6u, anArray.Size());
  EXPECT_TRUE(anArray.IsDeletable());
}

TEST(NCollection_Array1Test, SizeConstructor_MoveSemantics)
{
  NCollection_Array1<int> anSrc(static_cast<size_t>(3));
  anSrc.ChangeAt(0) = 1;
  anSrc.ChangeAt(1) = 2;
  anSrc.ChangeAt(2) = 3;

  NCollection_Array1<int> anDst(std::move(anSrc));

  EXPECT_EQ(3u, anDst.Size());
  EXPECT_EQ(1, anDst.At(0));
  EXPECT_EQ(2, anDst.At(1));
  EXPECT_EQ(3, anDst.At(2));
  EXPECT_EQ(0u, anSrc.Size());
  EXPECT_TRUE(anSrc.IsEmpty());
}

//==================================================================================================

TEST(NCollection_Array1Test, Resize_AllocationFailure_ThrowsAndKeepsArray)
{
  // Half of the address space can never be allocated
  const size_t aTooManyItems = std::numeric_limits<size_t>::max() / (2 * sizeof(int));

  NCollection_Array1<int> anArray(1, 3);
  anArray.Init(7);

  ASSERT_THROW(anArray.Resize(aTooManyItems, false), Standard_OutOfMemory);
  EXPECT_EQ(anArray.Size(), size_t(3));
  EXPECT_EQ(anArray.Value(3), 7);
}

//==================================================================================================

TEST(NCollection_ArrayRangeTest, InclusiveIntegerBounds)
{
  const int aMin = std::numeric_limits<int>::min();
  const int aMax = std::numeric_limits<int>::max();
  EXPECT_EQ(NCollection_Array1<int>::RangeSize(aMin, aMin + 2), size_t(3));
  EXPECT_EQ(NCollection_Array1<int>::RangeSize(aMax - 2, aMax), size_t(3));
  EXPECT_EQ(NCollection_Array1<int>::RangeSize(-2, 2), size_t(5));
  EXPECT_EQ(NCollection_Array1<int>::RangeSize(5, 4), size_t(0));
}
