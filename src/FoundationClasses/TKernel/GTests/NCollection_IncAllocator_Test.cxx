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

#include <NCollection_IncAllocator.hxx>
#include <NCollection_LinearVector.hxx>
#include <NCollection_List.hxx>
#include <NCollection_OccAllocator.hxx>
#include <Standard_OutOfMemory.hxx>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <thread>

namespace
{
constexpr size_t THE_ALIGNMENT    = alignof(std::max_align_t);
constexpr size_t THE_THREAD_COUNT = 8;

struct Allocation
{
  char*         Pointer = nullptr; //!< Start of the allocated range
  size_t        Size    = 0;       //!< Requested size in bytes
  unsigned char Pattern = 0;       //!< Byte used to check stored data
};

//==================================================================================================

size_t roundedSize(const size_t theSize)
{
  return (theSize + THE_ALIGNMENT - 1) & ~(THE_ALIGNMENT - 1);
}

//==================================================================================================

void checkRanges(NCollection_LinearVector<Allocation>& theAllocations)
{
  std::sort(theAllocations.begin(),
            theAllocations.end(),
            [](const Allocation& theLeft, const Allocation& theRight) {
              return reinterpret_cast<uintptr_t>(theLeft.Pointer)
                     < reinterpret_cast<uintptr_t>(theRight.Pointer);
            });
  uintptr_t anEnd = 0;
  for (const Allocation& anAllocation : theAllocations)
  {
    ASSERT_NE(anAllocation.Pointer, nullptr);
    const uintptr_t anAddress = reinterpret_cast<uintptr_t>(anAllocation.Pointer);
    EXPECT_EQ(anAddress % THE_ALIGNMENT, size_t(0));
    if (anAllocation.Size != 0)
    {
      EXPECT_GE(anAddress, anEnd);
      anEnd = anAddress + roundedSize(anAllocation.Size);
    }
  }
}

//==================================================================================================

void checkContents(const NCollection_LinearVector<Allocation>& theAllocations)
{
  for (const Allocation& anAllocation : theAllocations)
  {
    for (size_t anIndex = 0; anIndex < anAllocation.Size; ++anIndex)
    {
      ASSERT_EQ(static_cast<unsigned char>(anAllocation.Pointer[anIndex]), anAllocation.Pattern)
        << "Byte " << anIndex << " of allocation size " << anAllocation.Size;
    }
  }
}
} // namespace

//==================================================================================================

TEST(NCollection_IncAllocatorTest, Allocate_MixedOddSizes_AlignedAndDisjoint)
{
  const std::array<size_t, 10> aSizes =
    {0, 1, 3, 7, THE_ALIGNMENT - 1, THE_ALIGNMENT, THE_ALIGNMENT + 1, 2047, 2049, 4097};
  NCollection_LinearVector<Allocation> anAllocations;
  anAllocations.Reserve(aSizes.size() * 8);
  for (const bool aThreadSafe : std::array<bool, 2>{false, true})
  {
    occ::handle<NCollection_IncAllocator> anAllocator = new NCollection_IncAllocator(2049);
    anAllocator->SetThreadSafe(aThreadSafe);
    anAllocations.Clear(false);
    for (size_t anIndex = 0; anIndex < aSizes.size() * 8; ++anIndex)
    {
      const size_t aSize = aSizes[anIndex % aSizes.size()];
      void*        aPointer =
        anIndex % 2 == 0 ? anAllocator->Allocate(aSize) : anAllocator->AllocateOptimal(aSize);
      ASSERT_NE(aPointer, nullptr);
      ASSERT_EQ(reinterpret_cast<uintptr_t>(aPointer) % THE_ALIGNMENT, size_t(0));
      const unsigned char aPattern = static_cast<unsigned char>(anIndex + 1);
      anAllocations.Append(Allocation{static_cast<char*>(aPointer), aSize, aPattern});
      std::memset(aPointer, aPattern, aSize);
    }
    checkRanges(anAllocations);
    checkContents(anAllocations);

    occ::handle<NCollection_IncAllocator> aTailAllocator = new NCollection_IncAllocator(
      NCollection_IncAllocator::THE_MINIMUM_BLOCK_SIZE + THE_ALIGNMENT);
    aTailAllocator->SetThreadSafe(aThreadSafe);
    char* aPrefix = static_cast<char*>(
      aTailAllocator->Allocate(NCollection_IncAllocator::THE_MINIMUM_BLOCK_SIZE));
    EXPECT_EQ(aTailAllocator->AllocateOptimal(THE_ALIGNMENT),
              aPrefix + NCollection_IncAllocator::THE_MINIMUM_BLOCK_SIZE);
  }
}

//==================================================================================================

TEST(NCollection_IncAllocatorTest, Allocate_ConcurrentMixedSizes_NoOverlap)
{
  constexpr size_t            anAllocationCount = 512;
  const std::array<size_t, 8> aSizes = {1, 3, 7, THE_ALIGNMENT + 1, 257, 2049, 4097, 8193};
  occ::handle<NCollection_IncAllocator> anAllocator = new NCollection_IncAllocator(2049);
  anAllocator->SetThreadSafe(true);
  NCollection_LinearVector<Allocation> anAllocations;
  anAllocations.Resize(THE_THREAD_COUNT * anAllocationCount);
  std::array<std::thread, THE_THREAD_COUNT> aThreads;
  std::atomic<bool>                         aStart{false};
  for (size_t aThreadIndex = 0; aThreadIndex < THE_THREAD_COUNT; ++aThreadIndex)
  {
    aThreads[aThreadIndex] = std::thread([&, aThreadIndex]() {
      while (!aStart.load(std::memory_order_acquire))
      {
        std::this_thread::yield();
      }
      for (size_t anIndex = 0; anIndex < anAllocationCount; ++anIndex)
      {
        const size_t aSize = aSizes[(anIndex + aThreadIndex) % aSizes.size()];
        void*        aPointer =
          anIndex % 2 == 0 ? anAllocator->Allocate(aSize) : anAllocator->AllocateOptimal(aSize);
        anAllocations[aThreadIndex * anAllocationCount + anIndex] =
          Allocation{static_cast<char*>(aPointer),
                     aSize,
                     static_cast<unsigned char>(1 + (aThreadIndex + anIndex) % 255)};
      }
    });
  }
  aStart.store(true, std::memory_order_release);
  for (std::thread& aThread : aThreads)
  {
    aThread.join();
  }
  checkRanges(anAllocations);
  ASSERT_FALSE(testing::Test::HasFailure());
  for (const Allocation& anAllocation : anAllocations)
  {
    std::memset(anAllocation.Pointer, anAllocation.Pattern, anAllocation.Size);
  }
  checkContents(anAllocations);
}

//==================================================================================================

TEST(NCollection_IncAllocatorTest, Allocate_CollectionNodesAfterOddRequest_Aligned)
{
  for (const bool aThreadSafe : std::array<bool, 2>{false, true})
  {
    occ::handle<NCollection_IncAllocator> anAllocator = new NCollection_IncAllocator(2049);
    anAllocator->SetThreadSafe(aThreadSafe);
    anAllocator->Allocate(1);
    NCollection_OccAllocator<long double> aTypedAllocator(anAllocator);
    long double*                          aBuffer = aTypedAllocator.allocate(1);
    ASSERT_NE(aBuffer, nullptr);
    ASSERT_EQ(reinterpret_cast<uintptr_t>(aBuffer) % alignof(long double), size_t(0));
    long double* aValue = new (aBuffer) long double(1.25L);
    EXPECT_EQ(*aValue, 1.25L);
    aTypedAllocator.deallocate(aBuffer, 1);

    anAllocator->AllocateOptimal(3);
    NCollection_List<double> aValues(anAllocator);
    aValues.Append(1.25);
    aValues.Append(2.5);
    EXPECT_DOUBLE_EQ(aValues.First(), 1.25);
    EXPECT_DOUBLE_EQ(aValues.Last(), 2.5);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(&aValues.First()) % alignof(double), size_t(0));
  }
}

//==================================================================================================

TEST(NCollection_IncAllocatorTest, Allocate_ConcurrentKnownBlocks_WithinBounds)
{
  constexpr size_t anAllocationCount = 128;
  constexpr size_t aBlockSize = (THE_THREAD_COUNT * anAllocationCount * 2 + 1) * THE_ALIGNMENT;
  occ::handle<NCollection_IncAllocator> anAllocator = new NCollection_IncAllocator(aBlockSize);
  anAllocator->SetThreadSafe(true);
  NCollection_LinearVector<Allocation> anAllocations;
  anAllocations.Resize(THE_THREAD_COUNT * anAllocationCount + 2);
  NCollection_LinearVector<Allocation> aBlocks;
  aBlocks.Reserve(4);
  std::array<std::thread, THE_THREAD_COUNT> aThreads;
  // Block growth starts with the fifth allocation of a new block.
  for (size_t aRound = 0; aRound < 4; ++aRound)
  {
    char* aBlockStart = static_cast<char*>(anAllocator->Allocate(1));
    ASSERT_NE(aBlockStart, nullptr);
    const uintptr_t aBegin = reinterpret_cast<uintptr_t>(aBlockStart);
    const uintptr_t anEnd  = aBegin + aBlockSize;
    anAllocations[0]       = Allocation{aBlockStart, 1, 0};
    std::atomic<bool> aStart{false};
    for (size_t aThreadIndex = 0; aThreadIndex < THE_THREAD_COUNT; ++aThreadIndex)
    {
      aThreads[aThreadIndex] = std::thread([&, aThreadIndex]() {
        while (!aStart.load(std::memory_order_acquire))
        {
          std::this_thread::yield();
        }
        for (size_t anIndex = 0; anIndex < anAllocationCount; ++anIndex)
        {
          const size_t aSize =
            (anIndex + aThreadIndex) % 2 == 0 ? THE_ALIGNMENT - 1 : THE_ALIGNMENT + 1;
          void* aPointer = anAllocator->AllocateOptimal(aSize);
          anAllocations[1 + aThreadIndex * anAllocationCount + anIndex] =
            Allocation{static_cast<char*>(aPointer), aSize, 0};
        }
      });
    }
    aStart.store(true, std::memory_order_release);
    for (std::thread& aThread : aThreads)
    {
      aThread.join();
    }
    const size_t aConsumed  = (1 + THE_THREAD_COUNT * anAllocationCount * 3 / 2) * THE_ALIGNMENT;
    const size_t aRemaining = aBlockSize - aConsumed;
    char*        aTail      = static_cast<char*>(anAllocator->Allocate(aRemaining));
    ASSERT_EQ(reinterpret_cast<uintptr_t>(aTail), aBegin + aConsumed);
    anAllocations[anAllocations.Size() - 1] = Allocation{aTail, aRemaining, 0};
    checkRanges(anAllocations);
    for (const Allocation& anAllocation : anAllocations)
    {
      const uintptr_t anAddress = reinterpret_cast<uintptr_t>(anAllocation.Pointer);
      EXPECT_GE(anAddress, aBegin);
      EXPECT_LE(anAddress + roundedSize(anAllocation.Size), anEnd);
    }
    ASSERT_FALSE(testing::Test::HasFailure());
    const unsigned char aPattern = static_cast<unsigned char>(aRound + 1);
    std::memset(aBlockStart, aPattern, aBlockSize);
    aBlocks.Append(Allocation{aBlockStart, aBlockSize, aPattern});
  }
  checkRanges(aBlocks);
  checkContents(aBlocks);
}

//==================================================================================================

TEST(NCollection_IncAllocatorTest, Reset_RetainedBlocks_ReuseAlignedStorage)
{
  constexpr size_t                     aBlockSize = 4097;
  constexpr size_t                     aFullSize  = aBlockSize - aBlockSize % THE_ALIGNMENT;
  NCollection_LinearVector<Allocation> aBlocks;
  aBlocks.Reserve(4);
  for (const bool aThreadSafe : std::array<bool, 2>{false, true})
  {
    occ::handle<NCollection_IncAllocator> anAllocator = new NCollection_IncAllocator(aBlockSize);
    anAllocator->SetThreadSafe(aThreadSafe);
    aBlocks.Clear(false);
    for (size_t anIndex = 0; anIndex < 4; ++anIndex)
    {
      char* aPointer = static_cast<char*>(anAllocator->Allocate(aFullSize));
      ASSERT_NE(aPointer, nullptr);
      aBlocks.Append(Allocation{aPointer, aFullSize, 0});
    }
    for (size_t aRound = 0; aRound < 3; ++aRound)
    {
      anAllocator->SetThreadSafe(aThreadSafe);
      anAllocator->Reset(false);
      char* aPointer = static_cast<char*>(anAllocator->Allocate(1));
      EXPECT_EQ(aPointer, aBlocks.Last().Pointer);
      EXPECT_EQ(reinterpret_cast<uintptr_t>(aPointer) % THE_ALIGNMENT, size_t(0));
      // Check all retained blocks through the slow path after a partial fast allocation.
      anAllocator->Reset(false);
      anAllocator->SetThreadSafe(false);
      for (size_t anIndex = 0; anIndex < aBlocks.Size(); ++anIndex)
      {
        EXPECT_EQ(anAllocator->Allocate(aFullSize), aBlocks[aBlocks.Size() - 1 - anIndex].Pointer);
      }
    }
    anAllocator->SetThreadSafe(aThreadSafe);
    anAllocator->Reset(true);
    char* aPointer = static_cast<char*>(anAllocator->Allocate(3));
    ASSERT_NE(aPointer, nullptr);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(aPointer) % THE_ALIGNMENT, size_t(0));
    std::memset(aPointer, 0x5a, 3);
  }
}

//==================================================================================================

TEST(NCollection_IncAllocatorTest, UnrepresentableAllocationDoesNotConsumeStorage)
{
  for (const bool isThreadSafe : std::array<bool, 2>{false, true})
  {
    occ::handle<NCollection_IncAllocator> anAllocator = new NCollection_IncAllocator;
    anAllocator->SetThreadSafe(isThreadSafe);
    char* aFirst = static_cast<char*>(anAllocator->Allocate(1));
    ASSERT_NE(aFirst, nullptr);
    EXPECT_THROW(anAllocator->Allocate(std::numeric_limits<size_t>::max()), Standard_OutOfMemory);
    EXPECT_THROW(
      anAllocator->AllocateOptimal(std::numeric_limits<size_t>::max() - THE_ALIGNMENT + 1),
      Standard_OutOfMemory);
    char* aNext = static_cast<char*>(anAllocator->Allocate(1));
    ASSERT_NE(aNext, nullptr);
    EXPECT_EQ(aNext, aFirst + THE_ALIGNMENT);
    EXPECT_NO_THROW(anAllocator->Allocate(2 * NCollection_IncAllocator::THE_DEFAULT_BLOCK_SIZE));
  }
}
