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
#define NUMBERS "state_machine_internal_check_numbers()"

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
   * The size of the table.
   *
   * @var size_t table_size.
   */
  size_t table_size;

  /**
   * What the check of the numbers should answer.
   *
   * @var enum state_machine_status expected.
   */
  enum state_machine_status expected;
};

/**
 * The bytes of one entry.
 */
#define ENTRY_SIZE sizeof(struct state_machine_transition)

/**
 * The most entries whose bytes a size_t can hold, and which three events divide.
 */
#define MOST_ENTRIES (SIZE_MAX / ENTRY_SIZE / 3 * 3)

/**
 * The smallest and the largest numbers, and wrong ones.
 */
static const struct size_case size_cases[] = {
  {"1 state, 1 event and 1 action", 1, 1, 1, ENTRY_SIZE, STATE_MACHINE_OK},
  {"0 states", 0, 1, 1, ENTRY_SIZE, STATE_MACHINE_BAD_ARGUMENT},
  {"0 events", 1, 0, 1, ENTRY_SIZE, STATE_MACHINE_BAD_ARGUMENT},
  {"0 actions", 1, 1, 0, ENTRY_SIZE, STATE_MACHINE_BAD_ARGUMENT},
  {"-1 actions", 1, 1, -1, ENTRY_SIZE, STATE_MACHINE_BAD_ARGUMENT},
  {"2 states and 3 events", 2, 3, 1, 6 * ENTRY_SIZE, STATE_MACHINE_OK},
  {"a size of 0", 2, 3, 1, 0, STATE_MACHINE_SIZE_WRONG},
  {"the number of entries as the size", 2, 3, 1, 6, STATE_MACHINE_SIZE_WRONG},
  {"a size that is one byte too small", 2, 3, 1, 6 * ENTRY_SIZE - 1, STATE_MACHINE_SIZE_WRONG},
  {"a size that is one byte too large", 2, 3, 1, 6 * ENTRY_SIZE + 1, STATE_MACHINE_SIZE_WRONG},
  {"a size that is one entry too large", 2, 3, 1, 7 * ENTRY_SIZE, STATE_MACHINE_SIZE_WRONG},
  {"a size that is one row too small", 2, 3, 1, 3 * ENTRY_SIZE, STATE_MACHINE_SIZE_WRONG},
  {"a size that is one row too large", 2, 3, 1, 9 * ENTRY_SIZE, STATE_MACHINE_SIZE_WRONG},
  {"the largest number of states", SIZE_MAX, 1, 1, ENTRY_SIZE, STATE_MACHINE_SIZE_WRONG},
  {"the largest number of events", 1, SIZE_MAX, 1, ENTRY_SIZE, STATE_MACHINE_SIZE_WRONG},
  {"a product that goes round to the right one", SIZE_MAX / 2 + 2, 2, 1, 2 * ENTRY_SIZE, STATE_MACHINE_SIZE_WRONG},
  {"as many bytes as a size_t can hold", MOST_ENTRIES / 3, 3, 1, MOST_ENTRIES * ENTRY_SIZE, STATE_MACHINE_OK},
};

/**
 * Check the smallest and the largest numbers, and wrong ones.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_sizes(void) {
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(size_cases) / sizeof(size_cases[0]); i++) {
    const struct size_case *test = &size_cases[i];

    // Only the numbers are read, so the table needn't be as large as they say.
    const struct state_machine machine = {.first = &transitions[0][0], .table_size = test->table_size, .state_count = test->state_count, .event_count = test->event_count, .last_action = test->last_action};
    enum state_machine_status status = state_machine_internal_check_numbers(&machine);
    failures += unit_test_report(NUMBERS, test->name, status == test->expected);
  }
  return failures;
}

/**
 * Check what is said about a table without a problem.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_right_entries(void) {
  const struct state_machine machine = {.first = &transitions[0][0], .table_size = sizeof(transitions), .state_count = 1, .event_count = 2, .last_action = 1};
  struct state_machine_finding finding = state_machine_internal_table_find_problem(&machine);
  bool has_no_place = finding.state == STATE_MACHINE_NONE && finding.event == STATE_MACHINE_NONE;
  bool has_no_entry = finding.transition.action == STATE_MACHINE_MISSING && finding.transition.next_state == STATE_MACHINE_NONE;
  bool is_right = finding.status == STATE_MACHINE_OK && has_no_place && has_no_entry;
  return unit_test_report("state_machine_internal_table_find_problem()", "right entries have no problem and no place", is_right);
}

/** {@inheritdoc} */
size_t run_table_unit_tests(void) {
  size_t failures = check_sizes();
  return failures + check_right_entries();
}
