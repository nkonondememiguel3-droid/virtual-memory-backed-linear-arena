#include "vmbla.h"
#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
    #include <Windows.h>
#else
    #include <sys/mman.h>
    #include <unistd.h>
#endif

#include <stdio.h>
#include <string.h>

static inline size_t
arena_align_up (size_t mem_size, size_t align)
{
  // align must a power of two.
  return (mem_size + (align - 1)) & ~(align - 1);
}

bool
arena_init (arena_t *arena, size_t reserve_size)
{
  if (arena == NULL)
    return false;

  size_t pageSize = 0;

#if defined(_WIN32)
  SYSTEM_INFO sSysInfo;
  GetSystemInfo (&sSysInfo);
  pageSize = (size_t)sSysInfo.dwPageSize;

#elif defined(__unix__) || defined(__APPLE__)
  long sysPage = sysconf (_SC_PAGE_SIZE);
  if (sysPage <= 0)
    return false;

  pageSize = (size_t)sysPage;
#endif // if defined

  if (reserve_size == 0)
    reserve_size = pageSize;
  else
    reserve_size = arena_align_up (reserve_size, pageSize);

  void *base;
#if defined(_WIN32)
  base = VirtualAlloc (NULL, reserve_size, MEM_RESERVE, PAGE_NOACCESS);
  if (base == NULL)
    return false;
#elif defined(__unix__) || defined(__APPLE__)
  base = mmap (NULL, reserve_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (base == MAP_FAILED)
    return false;
#endif

  arena->base = (uint8_t *)base;
  arena->reserved = reserve_size;
  arena->committed = 0;
  arena->used = 0;

  return true;
}

void *
arena_allocate (arena_t *arena, size_t objSize, size_t align)
{
  if (arena == NULL || align == 0 || (align & (align - 1)) != 0)
    return NULL;

  if (arena->used > SIZE_MAX - (align - 1)) // check before aligning to prevent wrap around.
    return NULL;

  size_t startAllocSize = arena_align_up (arena->used, align);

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
      if (VirtualAlloc (arena->base + arena->committed, nCommit - arena->committed, MEM_COMMIT, PAGE_READWRITE) == NULL)
        return NULL;

#elif defined(__unix__) || defined(__APPLE__)
      if (mprotect (commitAddr, commitSize, PROT_READ | PROT_WRITE) != 0)
        return NULL;
#endif

      arena->committed = nCommit;
    }

  arena->used = endAllocSize;
  return arena->base + startAllocSize;
}

void *
arena_allocate_array (arena_t *arena, size_t elem_size, size_t count, size_t align)
{
  if (elem_size != 0 && count > SIZE_MAX / elem_size)
    return NULL;

  return arena_allocate (arena, elem_size * count, align);
}

void
arena_trim (arena_t *arena)
{
  size_t keep = arena_align_up (arena->used, ARENA_COMMIT_CHUNK);
  if (keep < arena->committed)
    {
      VirtualFree (arena->base + keep, arena->committed - keep, MEM_DECOMMIT);
      arena->committed = keep;
    }
}

size_t
arena_mark (arena_t *arena)
{
  return arena_align_up (arena->used, ARENA_COMMIT_CHUNK);
}

void
arena_restore (arena_t *arena, size_t marked)
{
  if (marked <= arena->used)
    arena->used = marked;
}

void
arena_destroy (arena_t *arena)
{
  VirtualFree (arena->base, 0, MEM_RELEASE);
  memset (arena, 0, sizeof *arena);
}
