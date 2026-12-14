# vmbla

Virtual Memory Backed Linear Arena.

A virtual-memory-backed linear arena is a memory allocator that reserves a massive, contiguous block of virtual address space up front from the operating system (often several gigabytes), while only mapping actual physical RAM pages as your program uses them.

It solves the biggest limitation of a standard fixed-buffer arena—running out of space—without needing linked lists of disconnected memory chunks.

## resources

[untangling-lifetimes-the-arena-allocator](https://www.dgtlgrove.com/p/untangling-lifetimes-the-arena-allocator)

[VirtualAlloc function documentation](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualalloc#parameters)
