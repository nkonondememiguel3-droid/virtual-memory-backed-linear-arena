#include "vmbla.h"
#include <stdio.h>
#include <stdlib.h>

int
main (void)
{
    arena_t arena = { 0 };
    if (arena_init (&arena, (size_t)1 << 30) == false)
        {
            fprintf (stderr, "failed to initialize the arena.\n");
            return EXIT_FAILURE;
        }

    // ...
    FILE *fp = fopen ("../../CMakeLists.txt", "r");
    fseek (fp, 0, SEEK_END);
    size_t fpSize = ftell (fp);
    rewind (fp);

    char *fpContent = ARENA_PUSH_N (&arena, char, fpSize + 1);
    size_t nread = fread (fpContent, 1, fpSize, fp);
    fpContent[nread] = '\0';
    printf ("file content (%zu bytes):\n'%s'\n", nread, fpContent);
    printf ("used=%zu committed=%zu reserved=%zu\n\n\n", arena.used, arena.committed, arena.reserved);

    fp = fopen ("../../vmbla.c", "r");
    fseek (fp, 0, SEEK_END);
    fpSize = ftell (fp);
    rewind (fp);

    char *fp1Content = ARENA_PUSH_N (&arena, char, fpSize + 1);
    nread = fread (fp1Content, 1, fpSize, fp);
    fp1Content[nread] = '\0';
    printf ("file content (%zu bytes):\n'%s'\n", nread, fp1Content);
    printf ("used=%zu committed=%zu reserved=%zu\n", arena.used, arena.committed, arena.reserved);

    fclose (fp);

    arena_destroy (&arena);

    return EXIT_SUCCESS;
}
