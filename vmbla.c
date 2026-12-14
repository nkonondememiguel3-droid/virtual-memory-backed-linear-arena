/*
  Author: NKONO NDEME Miguel
 */

// MAP_ANONYMOUS and madvise are hidden by glibc under strict -std=c99.
#if !defined(_WIN32) && !defined(_DEFAULT_SOURCE)
    #define _DEFAULT_SOURCE
#endif

#include "vmbla.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
    #include <sys/mman.h>
    #include <unistd.h>
#else
    #error "vmbla: unsupported platform (need Windows or a POSIX system with mmap)."
#endif

// Under AddressSanitizer, memory released by arena_restore is poisoned so a stale pointer
// into it is reported instead of silently reading old data.
#if defined(__has_feature)
    #if __has_feature(address_sanitizer)
        #define VMBLA_ASAN 1
    #endif
#endif
#if defined(__SANITIZE_ADDRESS__) && !defined(VMBLA_ASAN)
    #define VMBLA_ASAN 1
#endif

#if defined(VMBLA_ASAN)
    #include <sanitizer/asan_interface.h>
    #define VMBLA_POISON(p, n) ASAN_POISON_MEMORY_REGION ((p), (n))
    #define VMBLA_UNPOISON(p, n) ASAN_UNPOISON_MEMORY_REGION ((p), (n))
#else
    #define VMBLA_POISON(p, n) ((void)(p), (void)(n))
    #define VMBLA_UNPOISON(p, n) ((void)(p), (void)(n))
#endif

static inline size_t
arena_align_up (size_t mem_size, size_t align)
{
  // align must be a power of two.
  return (mem_size + (align - 1)) & ~(align - 1);
}

bool
arena_init (arena_t *arena, size_t reserve_size)
{
  // a non-NULL base means this arena already owns a reservation; re-initializing would leak it.
  if (arena == NULL || arena->base != NULL)
    return false;

  size_t pageSize = 0;

#if defined(_WIN32)
  SYSTEM_INFO sSysInfo;
  GetSystemInfo (&sSysInfo);
  pageSize = (size_t)sSysInfo.dwPageSize;
#else
  long sysPage = sysconf (_SC_PAGE_SIZE);
  if (sysPage <= 0)
    return false;

  pageSize = (size_t)sysPage;
#endif

  if (reserve_size == 0)
    reserve_size = pageSize;
  else if (reserve_size > SIZE_MAX - (pageSize - 1))
    return false;
  else
    reserve_size = arena_align_up (reserve_size, pageSize);

  void *base;
#if defined(_WIN32)
  base = VirtualAlloc (NULL, reserve_size, MEM_RESERVE, PAGE_NOACCESS);
  if (base == NULL)
    return false;
#else
  base = mmap (NULL, reserve_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (base == MAP_FAILED)
    return false;
#endif

  arena->base = (uint8_t *)base;
  arena->reserved = reserve_size;
  arena->committed = 0;
  arena->used = 0;
  arena->high_water = 0;

  return true;
}

void *
arena_allocate (arena_t *arena, size_t objSize, size_t align)
{
  if (arena == NULL || arena->base == NULL || align == 0 || (align & (align - 1)) != 0)
    return NULL;

  // align the actual address, not the offset: base is only page-aligned (64 KiB on Windows),
  // so aligning the offset alone gives a misaligned pointer for larger alignments.
  uintptr_t baseAddr = (uintptr_t)arena->base;
  uintptr_t curAddr = baseAddr + arena->used;
  if (curAddr > UINTPTR_MAX - (align - 1)) // check before aligning to prevent wrap around.
    return NULL;

  uintptr_t alignedAddr = (curAddr + (uintptr_t)(align - 1)) & ~(uintptr_t)(align - 1);
  size_t startAllocSize = (size_t)(alignedAddr - baseAddr);

  // overflow-safe bounds checks.
  if (startAllocSize > arena->reserved || objSize > arena->reserved - startAllocSize)
    return NULL;

  size_t endAllocSize = startAllocSize + objSize;
  if (endAllocSize > arena->committed)
    {
      size_t nCommit = endAllocSize;
      if (nCommit <= SIZE_MAX - (ARENA_COMMIT_CHUNK - 1))
        nCommit = arena_align_up (endAllocSize, ARENA_COMMIT_CHUNK);

      if (nCommit > arena->reserved)
        nCommit = arena->reserved;

      size_t commitSize = nCommit - arena->committed;
      uint8_t *commitAddr = arena->base + arena->committed;

#if defined(_WIN32)
      if (VirtualAlloc (commitAddr, commitSize, MEM_COMMIT, PAGE_READWRITE) == NULL)
        return NULL;
#else
      if (mprotect (commitAddr, commitSize, PROT_READ | PROT_WRITE) != 0)
        return NULL;
#endif

      arena->committed = nCommit;
    }

  arena->used = endAllocSize;
  if (endAllocSize > arena->high_water)
    arena->high_water = endAllocSize;

  VMBLA_UNPOISON (arena->base + startAllocSize, objSize);
  return arena->base + startAllocSize;
}

void *
arena_allocate_array (arena_t *arena, size_t count, size_t elem_size, size_t align)
{
  if (elem_size != 0 && count > SIZE_MAX / elem_size)
    return NULL;

  return arena_allocate (arena, count * elem_size, align);
}

void *
arena_allocate_zeroed (arena_t *arena, size_t size, size_t align)
{
  if (arena == NULL)
    return NULL;

  // bytes at or above high_water were never handed out since they were committed,
  // so the OS still guarantees them to be zero; only the part below it needs clearing.
  size_t dirtyEnd = arena->high_water;

  uint8_t *ptr = (uint8_t *)arena_allocate (arena, size, align);
  if (ptr == NULL)
    return NULL;

  size_t start = (size_t)(ptr - arena->base);
  if (start < dirtyEnd)
    {
      size_t dirty = dirtyEnd - start;
      memset (ptr, 0, dirty < size ? dirty : size);
    }

  return ptr;
}

void *
arena_allocate_array_zeroed (arena_t *arena, size_t count, size_t elem_size, size_t align)
{
  if (elem_size != 0 && count > SIZE_MAX / elem_size)
    return NULL;

  return arena_allocate_zeroed (arena, count * elem_size, align);
}

void
arena_trim (arena_t *arena)
{
  if (arena == NULL || arena->base == NULL)
    return;

  // reserved is only page-aligned, so rounding up to a chunk can overshoot it.
  size_t keep = arena_align_up (arena->used, ARENA_COMMIT_CHUNK);
  if (keep > arena->reserved)
    keep = arena->reserved;

  if (keep < arena->committed)
    {
      uint8_t *addr = arena->base + keep;
      size_t len = arena->committed - keep;

      VMBLA_UNPOISON (addr, len); // released pages must not keep stale poison for when they come back.

#if defined(_WIN32)
      if (VirtualFree (addr, len, MEM_DECOMMIT) == 0)
        return;
#else
      // give the physical pages back, then make the range inaccessible again
      // so stray accesses fault just like on Windows.
      if (madvise (addr, len, MADV_DONTNEED) != 0)
        return;
      if (mprotect (addr, len, PROT_NONE) != 0)
        return;
#endif

      arena->committed = keep;
      // decommitted pages come back zero-filled, so they count as fresh again.
      if (arena->high_water > keep)
        arena->high_water = keep;
    }
}

size_t
arena_mark (arena_t *arena)
{
  if (arena == NULL)
    return 0;

  return arena->used;
}

bool
arena_restore (arena_t *arena, size_t marked)
{
  if (arena == NULL || arena->base == NULL || marked > arena->used)
    return false;

  size_t freed = arena->used - marked;
  if (freed != 0)
    {
#if defined(VMBLA_DEBUG)
      memset (arena->base + marked, 0xDD, freed); // makes reads of freed memory easy to spot.
#endif
      VMBLA_POISON (arena->base + marked, freed);
    }

  arena->used = marked;
  return true;
}

void
arena_destroy (arena_t *arena)
{
  if (arena == NULL)
    return;

  if (arena->base != NULL)
    {
      VMBLA_UNPOISON (arena->base, arena->committed);
#if defined(_WIN32)
      VirtualFree (arena->base, 0, MEM_RELEASE);
#else
      munmap (arena->base, arena->reserved);
#endif
    }

  memset (arena, 0, sizeof *arena);
}
