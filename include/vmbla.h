/*
  Author: NKONO NDEME Miguel
 */

#ifndef vmbla_h
#define vmbla_h

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#if defined(_MSC_VER)
    #define ARENA_ALIGNOF(T) __alignof (T)
#else
    #define ARENA_ALIGNOF(T) __alignof__ (T)
#endif

#define ARENA_COMMIT_CHUNK ((size_t)64 * 1024) // commit in 64kb steps, not page by page.

  // Not thread-safe: use one arena per thread, or guard it with a lock.
  typedef struct arena_s
  {
    uint8_t *base;     // the beginning of the virtual allocated area.
    size_t reserved;   // the entire virtual memory reserved.
    size_t committed;  // the memory already committed to the physical RAM.
    size_t used;       // the memory used in the committed memory.
    size_t high_water; // nothing at or above this offset has been handed out since it was committed,
                       // so it still reads as zero (lets arena_allocate_zeroed skip the memset).
  } arena_t;

  // `arena` must be zero-initialized (arena_t a = { 0 };) or destroyed. Returns false if it is
  // already initialized, so an existing reservation can't be leaked by a second call.
  extern bool arena_init (arena_t *arena, size_t reserve_size);

  // `align` must be a power of two. Any power of two works, including ones larger than a page:
  // the returned address itself is aligned, not just its offset from base. Returns NULL on failure.
  extern void *arena_allocate (arena_t *arena, size_t size, size_t align);
  extern void *arena_allocate_array (arena_t *arena, size_t count, size_t elem_size, size_t align);

  // Same as above, but the memory is guaranteed to be zero. Memory reused after arena_restore holds
  // old data in plain arena_allocate; these clear it (skipping bytes that are still fresh from the OS).
  extern void *arena_allocate_zeroed (arena_t *arena, size_t size, size_t align);
  extern void *arena_allocate_array_zeroed (arena_t *arena, size_t count, size_t elem_size, size_t align);

  extern void arena_trim (arena_t *arena);

  // Returns the current position; pass it to arena_restore to free everything allocated after it.
  extern size_t arena_mark (arena_t *arena);

  // Rewinds to `marked`. Returns false and changes nothing if the arena isn't initialized or `marked`
  // is past the current position (for example a mark taken after an earlier restore point).
  // Freed bytes are poisoned under AddressSanitizer and filled with 0xDD when built with VMBLA_DEBUG,
  // so use-after-restore bugs show up instead of silently reading old data.
  extern bool arena_restore (arena_t *arena, size_t marked);

  extern void arena_destroy (arena_t *arena);

#define ARENA_PUSH(a, T) ((T *)arena_allocate ((a), sizeof (T), ARENA_ALIGNOF (T)))
#define ARENA_PUSH_N(a, T, n) ((T *)arena_allocate_array ((a), (n), sizeof (T), ARENA_ALIGNOF (T)))
#define ARENA_PUSH_ZERO(a, T) ((T *)arena_allocate_zeroed ((a), sizeof (T), ARENA_ALIGNOF (T)))
#define ARENA_PUSH_N_ZERO(a, T, n) ((T *)arena_allocate_array_zeroed ((a), (n), sizeof (T), ARENA_ALIGNOF (T)))

#ifdef __cplusplus
}
#endif

#endif // vmbla_h
