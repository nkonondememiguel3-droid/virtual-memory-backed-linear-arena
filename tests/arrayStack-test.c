#include "arrayStack.h"
#include "unity.h"

static arrayStack_t aStack = { 0 };

void
setUp (void)
{
  TEST_ASSERT_TRUE (arrayStackInit (&aStack, sizeof (int), ARENA_ALIGNOF (int), 100));
}

void
tearDown (void)
{
  arrayStackDestroy (&aStack);
}

void
testCapacityIsAtLeastWhatWasAsked (void)
{
  TEST_ASSERT_GREATER_OR_EQUAL_size_t (100, aStack.capacity);
}

void
testZeroCapacityUseDefault (void)
{
  arrayStack_t s = { 0 };
  TEST_ASSERT_TRUE (arrayStackInit (&s, sizeof (int), ARENA_ALIGNOF (int), 0));
  TEST_ASSERT_GREATER_OR_EQUAL_size_t (DEFAULT_COUNT, s.capacity);
  arrayStackDestroy (&s);
}

void
testInitializeShouldWork (void)
{
  TEST_ASSERT_EQUAL_size_t (0, aStack.n);
  TEST_ASSERT_NOT_NULL (aStack.a);
}

int
main (int argc, char **argv)
{
  UNITY_BEGIN ();

  RUN_TEST (testInitializeShouldWork);
  RUN_TEST (testCapacityIsAtLeastWhatWasAsked);
  RUN_TEST (testZeroCapacityUseDefault);

  return UNITY_END ();
}
