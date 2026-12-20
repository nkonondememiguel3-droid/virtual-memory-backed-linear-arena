#include "arrayStack.h"

// TODO: we'll need to manage errors reports better.
bool
arrayStackInit (arrayStack_t *aStack, size_t elemSize)
{
  if (aStack == NULL || elemSize == 0)
    return false;

  if (arena_init (aStack->stackArena, DEFAULT_COUNT) == false)
    return false;

  void *a = arena_allocate_array (aStack->stackArena, DEFAULT_COUNT, elemSize, elemSize);
  if (a == NULL)
    return false;

  aStack->a = a;
  aStack->n = 0;

  return true;
}
