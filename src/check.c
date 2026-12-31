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

#include <stdbool.h>
#include <stddef.h>
#include "memory.h"
#include "reach.h"
#include "table.h"

/**
 * Tell whether a machine has an end, and each one is a state of the table.
 *
 * More ends than states are refused before the first one is read. A -1 becomes such a number, and
 * no list is that long.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return bool
 *   True when they are right.
 */
static bool has_right_ends(const struct state_machine *machine) {
  if (machine->end_states == NULL || machine->end_count == 0) {
    return false;
  }
  if (machine->end_count > machine->state_count) {
    return false;
  }
  for (size_t i = 0; i < machine->end_count; i++) {
    if (!state_machine_internal_table_has_state(machine, machine->end_states[i])) {
      return false;
    }
  }
  return true;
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
 * @return bool
 *   True when there is.
 */
static bool has_marks_for_states(const struct state_machine *machine, const unsigned char *marks, size_t mark_count) {
  if (marks == NULL || mark_count < machine->state_count) {
    return false;
  }
  return !state_machine_internal_shares_memory(machine, marks, machine->state_count);
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_check(const struct state_machine *machine, unsigned char *marks, size_t mark_count) {
  struct state_machine_finding finding = {.status = STATE_MACHINE_BAD_ARGUMENT, .state = STATE_MACHINE_NONE, .event = STATE_MACHINE_NONE};
  if (!state_machine_internal_is_usable(machine) || !has_right_ends(machine)) {
    return finding;
  }
  if (!has_marks_for_states(machine, marks, mark_count)) {
    return finding;
  }
  finding = state_machine_internal_table_find_problem(machine);
  if (finding.status != STATE_MACHINE_OK) {
    return finding;
  }
  return state_machine_internal_find_state_problem(machine, marks);
}
