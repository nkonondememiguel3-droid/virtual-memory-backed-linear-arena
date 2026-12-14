/*
  Author: NKONO NDEME Miguel
 */

#ifndef vmbla_h
#define vmbla_h

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(_MSC_VER)
    #define ARENA_ALIGNOF(T) __alignof (T)
#else
    #define ARENA_ALIGNOF(T) __alignof__ (T)
#endif

#define ARENA_COMMIT_CHUNK ((size_t)64 * 1024) // commit in 64kb steps, not page by page.

typedef struct arena_s
{
  uint8_t *base;    // the beginning of the virtual allocated area.
  size_t reserved;  // the entire virtual memory reserved.
  size_t committed; // the memory already committed to the physical RAM.
  size_t used;      // the memory used in the committed memory.
} arena_t;

extern bool arena_init (arena_t *arena, size_t reserve_size);
extern void *arena_allocate (arena_t *arena, size_t size, size_t align);
extern void *arena_allocate_array (arena_t *arena, size_t count, size_t elem_size, size_t align);
extern void arena_trim (arena_t *arena);
// returns the current position; pass it to arena_restore to free everything allocated after it.
extern size_t arena_mark (arena_t *arena);
extern void arena_restore (arena_t *arena, size_t marked);
extern void arena_destroy (arena_t *arena);

#define ARENA_PUSH(a, T) ((T *)arena_allocate ((a), sizeof (T), ARENA_ALIGNOF (T)))
#define ARENA_PUSH_N(a, T, n) ((T *)arena_allocate_array ((a), (n), sizeof (T), ARENA_ALIGNOF (T)))

#endif // vmbla_h
