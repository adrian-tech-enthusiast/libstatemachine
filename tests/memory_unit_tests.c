/**
 * @file memory_unit_tests.c
 * @brief The tests of the two questions about memory: whether two blocks share a byte, and
 *   whether a block shares one with a machine.
 */

#include <limits.h>
#include <stddef.h>
#include <test.h>
#include "../src/memory.h"
#include "memory_unit_tests.h"

/**
 * Two parts of one array of 8 bytes, and whether they share a byte.
 */
struct block_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Where the first part begins.
   *
   * @var size_t first_start.
   */
  size_t first_start;

  /**
   * Its bytes.
   *
   * @var size_t first_size.
   */
  size_t first_size;

  /**
   * Where the second part begins.
   *
   * @var size_t second_start.
   */
  size_t second_start;

  /**
   * Its bytes.
   *
   * @var size_t second_size.
   */
  size_t second_size;

  /**
   * 1 when they share a byte; otherwise 0.
   *
   * @var int expected.
   */
  int expected;
};

/**
 * The parts.
 */
static const struct block_case block_cases[] = {
  {"the same block", 0, 4, 0, 4, 1},
  {"the second right behind the first", 0, 4, 4, 4, 0},
  {"the second right before the first", 4, 4, 0, 4, 0},
  {"the last byte of the first", 0, 4, 3, 4, 1},
  {"the last byte of the second", 3, 4, 0, 4, 1},
  {"the second inside the first", 0, 8, 3, 1, 1},
  {"the first inside the second", 3, 1, 0, 8, 1},
  {"an empty one inside the first", 0, 8, 3, 0, 0},
  {"an empty one inside the second", 3, 0, 0, 8, 0},
  {"two empty ones at the same place", 3, 0, 3, 0, 0},
};

/**
 * Check each pair of parts.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_blocks(void) {
  const char bytes[8] = {0};
  int failures = 0;
  for (size_t i = 0; i < sizeof(block_cases) / sizeof(block_cases[0]); i++) {
    const struct block_case *test = &block_cases[i];
    int is_shared = state_machine_internal_blocks_overlap(&bytes[test->first_start], test->first_size, &bytes[test->second_start], test->second_size);
    failures += unit_test_report("state_machine_internal_blocks_overlap()", is_shared == test->expected, test->name);
  }
  return failures;
}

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
  int failures = check_blocks();
  return failures + check_missing_list();
}
