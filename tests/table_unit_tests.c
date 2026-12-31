/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file table_unit_tests.c
 * @brief The tests of the functions that read a table as it is written.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <test.h>
#include "../src/table.h"
#include "table_unit_tests.h"

/**
 * What the checks of the size are about.
 */
#define USABLE "state_machine_internal_is_usable()"

/**
 * A table with one state and two events.
 */
static const struct state_machine_transition transitions[1][2] = {{{1, 0}, {STATE_MACHINE_REFUSED, 0}}};

/**
 * The size of a table, and whether a table can have it.
 */
struct size_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number of states.
   *
   * @var size_t state_count.
   */
  size_t state_count;

  /**
   * The number of events.
   *
   * @var size_t event_count.
   */
  size_t event_count;

  /**
   * The largest action.
   *
   * @var int last_action.
   */
  int last_action;

  /**
   * True when a table can have this size.
   *
   * @var bool is_expected.
   */
  bool is_expected;
};

/**
 * The most states of a table with three events.
 */
#define MOST_STATES (SIZE_MAX / sizeof(struct state_machine_transition) / 3)

/**
 * The smallest and the largest sizes.
 */
static const struct size_case size_cases[] = {
  {"1 state, 1 event and 1 action", 1, 1, 1, true},
  {"0 states", 0, 1, 1, false},
  {"0 events", 1, 0, 1, false},
  {"0 actions", 1, 1, 0, false},
  {"-1 actions", 1, 1, -1, false},
  {"the largest number of states", SIZE_MAX, 1, 1, false},
  {"the largest number of events", 1, SIZE_MAX, 1, false},
  {"as many bytes as a size_t can hold", MOST_STATES, 3, 1, true},
  {"one state more than that", MOST_STATES + 1, 3, 1, false},
};

/**
 * Check the smallest and the largest sizes.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_sizes(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(size_cases) / sizeof(size_cases[0]); i++) {
    const struct size_case *test = &size_cases[i];

    // Only the numbers are read, so the table needn't be as large as they say.
    const struct state_machine machine = {.table = &transitions, .state_count = test->state_count, .event_count = test->event_count, .last_action = test->last_action};
    bool is_usable = state_machine_internal_is_usable(&machine);
    failures += unit_test_report(USABLE, is_usable == test->is_expected, test->name);
  }
  return failures;
}

/**
 * Check what is said about a table without a problem.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_right_entries(void) {
  const struct state_machine machine = {.table = &transitions, .state_count = 1, .event_count = 2, .last_action = 1};
  struct state_machine_finding finding = state_machine_internal_table_find_problem(&machine);
  bool has_no_place = finding.state == STATE_MACHINE_NONE && finding.event == STATE_MACHINE_NONE;
  bool has_no_entry = finding.transition.action == STATE_MACHINE_MISSING && finding.transition.next_state == STATE_MACHINE_NONE;
  bool is_right = finding.status == STATE_MACHINE_OK && has_no_place && has_no_entry;
  return unit_test_report("state_machine_internal_table_find_problem()", is_right, "right entries have no problem and no place");
}

/** {@inheritdoc} */
int run_table_unit_tests(void) {
  int failures = check_sizes();
  return failures + check_right_entries();
}
