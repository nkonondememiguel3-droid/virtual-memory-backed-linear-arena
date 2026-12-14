#include "vmbla.h"
#include <stdio.h>
#include <stdlib.h>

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

  // bad inputs are rejected, not crashed on.
  CHECK (arena_allocate (&arena, 16, 3) == NULL);                  // non power-of-two alignment
  CHECK (arena_allocate (&arena, arena.reserved, 1) == NULL);      // larger than what is left
  CHECK (arena_allocate_array (&arena, SIZE_MAX, 2, 1) == NULL);   // count * size overflows

  arena_destroy (&arena);
  CHECK (arena.base == NULL && arena.reserved == 0);
  arena_destroy (&arena); // destroying twice is harmless.

  if (failures != 0)
    {
      fprintf (stderr, "%d check(s) failed.\n", failures);
      return EXIT_FAILURE;
    }

  printf ("all checks passed.\n");
  return EXIT_SUCCESS;
}
