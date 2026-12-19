# vmbla

Virtual Memory Backed Linear Arena.

A virtual-memory-backed linear arena is a memory allocator that reserves a massive, contiguous block of virtual address space up front from the operating system (often several gigabytes), while only mapping actual physical RAM pages as your program uses them.

It solves the biggest limitation of a standard fixed-buffer arena—running out of space—without needing linked lists of disconnected memory chunks.

## usage

```c
#include <vmbla.h>

arena_t arena = { 0 };                 // must start zeroed
arena_init (&arena, (size_t)1 << 30);  // reserve 1 GiB of address space, no RAM yet

int *ids = ARENA_PUSH_N (&arena, int, 100);        // uninitialized
double *acc = ARENA_PUSH_ZERO (&arena, double);    // zeroed

size_t mark = arena_mark (&arena);
char *scratch = ARENA_PUSH_N (&arena, char, 4096);
arena_restore (&arena, mark);          // frees scratch (and anything after the mark)

arena_trim (&arena);                   // optional: give unused committed memory back to the OS
arena_destroy (&arena);
```

An arena is not thread-safe: use one per thread, or guard it with a lock.

## resources

[untangling-lifetimes-the-arena-allocator](https://www.dgtlgrove.com/p/untangling-lifetimes-the-arena-allocator)

[VirtualAlloc function documentation](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualalloc#parameters)
