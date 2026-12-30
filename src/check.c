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
 * @file check.c
 * @brief Check a machine for the program: what it was given, then each entry by itself, which
 *   table.c knows, and then each state by its place, which reach.c knows.
 */

#include "memory.h"
#include "reach.h"
#include "table.h"

/**
 * Tell whether a machine has an end, and each one is a state of the table.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return int
 *   1 when they are right; otherwise 0.
 */
static int has_right_ends(const struct state_machine *machine) {
  if (machine->end_states == NULL || machine->end_count < 1) {
    return 0;
  }
  for (int i = 0; i < machine->end_count; i++) {
    if (!state_machine_internal_table_has_state(machine, machine->end_states[i])) {
      return 0;
    }
  }
  return 1;
}

/**
 * Tell whether there is a mark for each state, outside of the machine, its table and its ends.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param const unsigned char *marks
 *   The marks, or NULL.
 * @param size_t mark_count
 *   Their number.
 *
 * @return int
 *   1 when there is; otherwise 0.
 */
static int has_marks_for_states(const struct state_machine *machine, const unsigned char *marks, size_t mark_count) {
  size_t state_count = (size_t)machine->state_count;
  if (marks == NULL || mark_count < state_count) {
    return 0;
  }
  return !state_machine_internal_shares_memory(machine, marks, state_count);
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_check(const struct state_machine *machine, unsigned char *marks, size_t mark_count) {
  struct state_machine_finding finding = {.problem = STATE_MACHINE_NOT_CHECKED, .state = STATE_MACHINE_NONE, .event = STATE_MACHINE_NONE};
  if (!state_machine_internal_is_usable(machine) || !has_right_ends(machine)) {
    return finding;
  }
  if (!has_marks_for_states(machine, marks, mark_count)) {
    return finding;
  }
  finding = state_machine_internal_table_find_problem(machine);
  if (finding.problem != STATE_MACHINE_NO_PROBLEM) {
    return finding;
  }
  return state_machine_internal_find_state_problem(machine, marks);
}
