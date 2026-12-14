#include "vmbla.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef VMBLA_SOURCE_DIR
    #define VMBLA_SOURCE_DIR "."
#endif

static int failures = 0;

#define CHECK(cond)                                                                                                    \
  do                                                                                                                   \
    {                                                                                                                  \
      if (!(cond))                                                                                                     \
        {                                                                                                              \
          fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                             \
          failures++;                                                                                                  \
        }                                                                                                              \
    }                                                                                                                  \
  while (0)

// reads a whole file into the arena as a NUL-terminated string; returns NULL on any failure.
static char *
read_file (arena_t *arena, const char *path, size_t *out_size)
{
  FILE *fp = fopen (path, "rb");
  if (fp == NULL)
    {
      fprintf (stderr, "cannot open '%s'.\n", path);
      return NULL;
    }

  char *content = NULL;
  long end = -1;
  if (fseek (fp, 0, SEEK_END) == 0)
    end = ftell (fp);

  if (end >= 0 && fseek (fp, 0, SEEK_SET) == 0)
    {
      size_t size = (size_t)end;
      content = ARENA_PUSH_N (arena, char, size + 1);
      if (content != NULL)
        {
          size_t nread = fread (content, 1, size, fp);
          content[nread] = '\0';
          if (out_size != NULL)
            *out_size = nread;
        }
    }

  fclose (fp);
  return content;
}

int
main (void)
{
  arena_t arena = { 0 };
  if (arena_init (&arena, (size_t)1 << 30) == false)
    {
      fprintf (stderr, "failed to initialize the arena.\n");
      return EXIT_FAILURE;
    }

  // file reading through the arena.
  size_t size = 0;
  char *cmake = read_file (&arena, VMBLA_SOURCE_DIR "/CMakeLists.txt", &size);
  CHECK (cmake != NULL);
  if (cmake != NULL)
    printf ("CMakeLists.txt: %zu bytes\n", size);

  char *src = read_file (&arena, VMBLA_SOURCE_DIR "/vmbla.c", &size);
  CHECK (src != NULL);
  if (src != NULL)
    printf ("vmbla.c: %zu bytes\n", size);
  printf ("used=%zu committed=%zu reserved=%zu\n", arena.used, arena.committed, arena.reserved);

  // mark / restore must return exactly to the marked position.
  size_t mark = arena_mark (&arena);
  CHECK (mark == arena.used);

  int *small = ARENA_PUSH_N (&arena, int, 25);
  CHECK (small != NULL);
  arena_restore (&arena, mark);
  CHECK (arena.used == mark);

  char *big = ARENA_PUSH_N (&arena, char, 1 << 20);
  CHECK (big != NULL);
  if (big != NULL)
    big[(1 << 20) - 1] = 'x'; // touch the last byte: must be committed.
  arena_restore (&arena, mark);
  CHECK (arena.used == mark);

  // trim gives back the pages above the used region, and allocation still works afterwards.
  size_t before = arena.committed;
  arena_trim (&arena);
  CHECK (arena.committed < before);
  CHECK (arena.committed >= arena.used);
  char *again = ARENA_PUSH_N (&arena, char, 1 << 20);
  CHECK (again != NULL);
  if (again != NULL)
    again[(1 << 20) - 1] = 'y';

  // restore rejects positions past used and reports it.
  size_t here = arena_mark (&arena);
  CHECK (arena_restore (&arena, here + 1) == false);
  CHECK (arena.used == here);
  CHECK (arena_restore (&arena, here) == true);

  // zeroed allocations really are zero, even when they reuse memory freed by a restore.
  size_t zmark = arena_mark (&arena);
  unsigned char *junk = ARENA_PUSH_N (&arena, unsigned char, 3000);
  CHECK (junk != NULL);
  if (junk != NULL)
    memset (junk, 0xAB, 3000);
  CHECK (arena_restore (&arena, zmark));
  unsigned char *zero = ARENA_PUSH_N_ZERO (&arena, unsigned char, 5000); // 3000 reused + 2000 fresh
  CHECK (zero != NULL);
  if (zero != NULL)
    {
      int allZero = 1;
      for (size_t i = 0; i < 5000; i++)
        allZero &= zero[i] == 0;
      CHECK (allZero);
    }
  double *d = ARENA_PUSH_ZERO (&arena, double);
  CHECK (d != NULL && *d == 0.0);

  // a second init on a live arena is refused instead of leaking the first reservation.
  uint8_t *oldBase = arena.base;
  CHECK (arena_init (&arena, 4096) == false);
  CHECK (arena.base == oldBase);

  // bad inputs are rejected, not crashed on.
  CHECK (arena_allocate (&arena, 16, 3) == NULL);                  // non power-of-two alignment
  CHECK (arena_allocate (&arena, arena.reserved, 1) == NULL);      // larger than what is left
  CHECK (arena_allocate_array (&arena, SIZE_MAX, 2, 1) == NULL);   // count * size overflows

  arena_destroy (&arena);
  CHECK (arena.base == NULL && arena.reserved == 0);
  arena_destroy (&arena); // destroying twice is harmless.

  // alignments larger than a page must give an aligned address, not just an aligned offset.
  // small reservations land on plain page boundaries, which is where the old code failed.
  for (int i = 0; i < 8; i++)
    {
      arena_t tiny = { 0 };
      CHECK (arena_init (&tiny, (size_t)256 * 1024));
      CHECK (arena_allocate (&tiny, 10, 1) != NULL);
      void *a64k = arena_allocate (&tiny, 64, 65536);
      CHECK (a64k != NULL && (uintptr_t)a64k % 65536 == 0);
      void *a8k = arena_allocate (&tiny, 64, 8192);
      CHECK (a8k != NULL && (uintptr_t)a8k % 8192 == 0);
      arena_destroy (&tiny);
    }

  if (failures != 0)
    {
      fprintf (stderr, "%d check(s) failed.\n", failures);
      return EXIT_FAILURE;
    }

  printf ("all checks passed.\n");
  return EXIT_SUCCESS;
}
