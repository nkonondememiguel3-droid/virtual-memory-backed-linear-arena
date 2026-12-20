#include "arrayStack.h"
#include "unity.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static arrayStack_t aStack = { 0 };

void
setUp (void)
{
  if (arrayStackInit (&aStack, sizeof (int)) == false)
    {
      fprintf (stderr, "failed to initialize the arrayStack container.\n");
      exit (EXIT_FAILURE);
    }
}

void
tearDown (void)
{
  // ...
}

void
testInitializeShouldWork ()
{
  TEST_ASSERT_EQUAL_INT8 (0, aStack.n);
}

int
main (int argc, char **argv)
{
  UNITY_BEGIN ();

  RUN_TEST (testInitializeShouldWork);

  return UNITY_END ();
}
