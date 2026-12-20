/*
  Author: NKONO NDEME Miguel
 */

#ifndef arrayStack_h
#define arrayStack_h

#include "vmbla.h"
#include <stdbool.h>
#include <stdint.h>

#define DEFAULT_COUNT 20

typedef struct
{
  arena_t *stackArena; // the arena managing the memory for this container.
  void *a;             // this is the underlying backing array.
  uint8_t n;           // used indicate how many elements are actually stored.
} arrayStack_t;

bool arrayStackInit (arrayStack_t *aStack, size_t elemSize);

#endif // arrayStack_h