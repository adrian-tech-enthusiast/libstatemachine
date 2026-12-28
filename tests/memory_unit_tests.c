/**
 * @file memory_unit_tests.c
 * @brief The tests of the question whether a block shares a byte with a machine.
 */

#include <limits.h>
#include <stddef.h>
#include <test.h>
#include "../src/memory.h"
#include "memory_unit_tests.h"

/**
 * Check a machine without a list of ends, but with a large number of them: a list that
 * isn't there has no byte, so it doesn't begin at the address 0 either.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_missing_list(void) {
  const struct state_machine_transition transition = {1, 0};
  const struct state_machine machine = {&transition, 1, 1, 1, NULL, INT_MAX};
  int is_shared = state_machine_internal_shares_memory(&machine, NULL, 1);
  return unit_test_report("state_machine_internal_shares_memory()", is_shared == 0, "a list of ends that isn't there has no byte");
}

/** {@inheritdoc} */
int run_memory_unit_tests(void) {
  return check_missing_list();
}
