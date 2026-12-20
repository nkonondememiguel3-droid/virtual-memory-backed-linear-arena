/*
  Author: NKONO NDEME Miguel
 */

#ifndef arrayStack_h
#define arrayStack_h

#include "vmbla.h"
#include <stdbool.h>
#include <stdint.h>

#define DEFAULT_COUNT ((size_t)1024)

typedef struct
{
  arena_t stackArena; // the arena managing the memory for this container.
  void *a;            // this is the underlying backing array.
  size_t n;           // used indicate how many elements are actually stored.
  size_t elemSize;    // the size of an element in the container.
  size_t capacity;    // the capacity of the container.
} arrayStack_t;

bool arrayStackInit (arrayStack_t *aStack, size_t elemSize, size_t align, size_t capacity);
void arrayStackDestroy (arrayStack_t *aStack);

#endif // arrayStack_h