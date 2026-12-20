#include "arrayStack.h"
#include <stdio.h>
#include <string.h>

// TODO: we'll need to manage errors reports better.
bool
arrayStackInit (arrayStack_t *aStack, size_t elemSize, size_t align, size_t capacity)
{
  if (aStack == NULL || elemSize == 0 || align == 0 || (align & (align - 1)) != 0)
    return false;

  if (capacity == 0)
    capacity = DEFAULT_COUNT;

  size_t reserveSize = capacity * elemSize + (align - 1);
  if (arena_init (&aStack->stackArena, reserveSize) == false)
    return false;

  void *a = arena_allocate (&aStack->stackArena, 0, align);
  if (a == NULL)
    {
      arena_destroy (&aStack->stackArena);
      return false;
    }

  aStack->a = a;
  aStack->elemSize = elemSize;
  aStack->n = 0;
  aStack->capacity = (aStack->stackArena.reserved - aStack->stackArena.used) / elemSize;

  return true;
}

void
arrayStackDestroy (arrayStack_t *aStack)
{
  if (aStack == NULL)
    return;
  arena_destroy (&aStack->stackArena);
  memset (aStack, 0, sizeof *aStack);
}
