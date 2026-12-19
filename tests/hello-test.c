#include "unity.h"
#include <stdio.h>

void
setUp (void)
{
  printf ("hello unity.\n");
}

void
tearDown (void)
{
  printf ("buy unity.\n");
}

void
testAdditionShouldWork (void)
{
  TEST_ASSERT_EQUAL_INT (4, 2 + 6);
}

int
main (int argc, char *argv[])
{

  UNITY_BEGIN ();

  return UNITY_END ();
}
