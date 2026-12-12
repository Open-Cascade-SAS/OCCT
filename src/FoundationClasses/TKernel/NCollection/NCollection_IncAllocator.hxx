// Copyright (c) 2002-2023 OPEN CASCADE SAS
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

#ifndef NCollection_IncAllocator_HeaderFile
#define NCollection_IncAllocator_HeaderFile

#include <NCollection_BaseAllocator.hxx>
#include <NCollection_OccAllocator.hxx>
#include <NCollection_Allocator.hxx>
#include <Standard_MemoryUtils.hxx>

#include <atomic>
#include <cstddef>
#include <memory>
#include <shared_mutex>
#include <utility>

/**
 *  Class NCollection_IncAllocator - incremental memory  allocator. This class
 *  allocates  memory  on  request  returning  the  pointer  to  an  allocated
 *  block. This memory is never returned  to the system until the allocator is
 *  destroyed.
 *
 *  By comparison with  the standard new() and malloc()  calls, this method is
 *  faster and consumes very small additional memory to maintain the heap.
 *
 *  It is not recommended  to use memory blocks  larger than 16KB  on  Windows
 *  platform  for the repeated operations  because  Low Fragmentation Heap  is
 *  not going to be  used  for  these  allocations  which  may lead  to memory
 *  fragmentation and the general performance slow down.
 *
 *  Note that this allocator is most suitable for single-threaded algorithms
 *  (consider creating dedicated allocators per working thread),
 *  and thread-safety of allocations is DISABLED by default (see SetThreadSafe()).
 */
class NCollection_IncAllocator : public NCollection_BaseAllocator
{
public:
  //! Creates an allocator with thread safety disabled.
  //! @param[in] theBlockSize initial block size in bytes. Values below THE_MINIMUM_BLOCK_SIZE
  //! select THE_DEFAULT_BLOCK_SIZE.
  Standard_EXPORT NCollection_IncAllocator(const size_t theBlockSize = THE_DEFAULT_BLOCK_SIZE);

  //! Setup mutex for thread-safe allocations.
  //! @warning Must not be called concurrently with Allocate/AllocateOptimal/Reset/clean
  //!          on the same allocator instance; toggling the mutex while another thread
  //!          holds a shared_lock on the fast path is undefined behaviour.
  Standard_EXPORT void SetThreadSafe(const bool theIsThreadSafe = true);

  //! Allocates storage aligned to alignof(std::max_align_t).
  //! @param[in] size number of bytes to allocate
  //! @return aligned storage. A zero-byte request consumes no space in the block.
  //! @throws Standard_OutOfMemory if allocation fails or its size cannot be represented
  Standard_EXPORT void* Allocate(const size_t size) override;

  //! Allocates aligned storage with the same size and failure rules as Allocate().
  Standard_EXPORT void* AllocateOptimal(const size_t size) override;

  //! Free a previously allocated memory. Does nothing
  void Free(void*) override
  {
    // Do nothing
  }

  //! Destructor (calls Clean() internally)
  Standard_EXPORT ~NCollection_IncAllocator() override;

  //! Re-initialize the allocator so that the next Allocate call should
  //! start allocating in the very beginning as though the allocator is just
  //! constructed. Warning: make sure that all previously allocated data are
  //! no more used in your code!
  //! @param theReleaseMemory
  //!   True - release all previously allocated memory, False - preserve it
  //!   for future allocations.
  Standard_EXPORT void Reset(const bool theReleaseMemory = false);

private:
  // Prohibited methods
  NCollection_IncAllocator(const NCollection_IncAllocator&)            = delete;
  NCollection_IncAllocator& operator=(const NCollection_IncAllocator&) = delete;

public:
  //! Forward list to keep multi-time allocated pointers.
  //! On Reset operation objects will be reused.
  struct alignas(std::max_align_t) IBlock
  {
    IBlock(void* thePointer, const size_t theSize);

    std::atomic<char*>  CurPointer;    //!< Atomic for lock-free bump under shared lock
    std::atomic<size_t> AvailableSize; //!< Atomic for CAS-based space reservation under shared lock
    IBlock*             NextBlock        = nullptr; //!< Pointer to next sorted block
    IBlock*             NextOrderedBlock = nullptr; //!< Pointer to next ordered block
  };

  //! Growth factors for each block size range.
  enum class IBlockSizeLevel : unsigned short
  {
    Min = 0, // x8 growing
    Small,   // x4 growing
    Medium,  // x2 growing
    Large,   // x1.5 growing
    Max      // no growing
  };

protected:
  //! Slow-path allocation: allocates a new block if needed, performs
  //! bump allocation, and reorders the block list. Must be called
  //! under mutex (when thread-safe) or without lock (when non-thread-safe).
  void* allocateSlow(const size_t theSize);

  //! Advances the default block size to its next growth step.
  void increaseBlockSize();

  //! Resets available size and CurPointer field
  void resetBlock(IBlock* theBlock) const;

  //! Flush all previously allocated data. All pointers returned by
  //! Allocate() become invalid -- be very careful with this
  void clean();

public:
  static constexpr size_t THE_DEFAULT_BLOCK_SIZE = 1024 * 12;

  static constexpr size_t THE_MINIMUM_BLOCK_SIZE = 1024 * 2;

private:
  size_t                             myBlockSize;                //!< Data bytes per new block.
  unsigned int                       myBlockCount = 0;           //!< Number of allocated blocks.
  std::unique_ptr<std::shared_mutex> myMutex;                    //!< Optional allocation lock.
  IBlock*                            myAllocationHeap = nullptr; //!< Allocation candidate blocks.
  IBlock*                            myUsedHeap       = nullptr; //!< Blocks without usable space.
  IBlock*                            myOrderedBlocks  = nullptr; //!< All blocks, newest first.

public:
  // Declaration of CASCADE RTTI
  DEFINE_STANDARD_RTTIEXT(NCollection_IncAllocator, NCollection_BaseAllocator)
};

// Definition of HANDLE object using Standard_DefineHandle.hxx
#endif
