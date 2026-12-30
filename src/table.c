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
 * @file table.c
 * @brief Read a table as it is written, and find the first entry that is wrong by
 *   itself. memory.c, check.c and change.c ask this file, and it asks none of them.
 */

#include <stdint.h>
#include "table.h"

/** {@inheritdoc} */
int state_machine_internal_is_usable(const struct state_machine *machine) {
  if (machine == NULL || machine->table == NULL) {
    return 0;
  }
  if (machine->state_count < 1 || machine->event_count < 1 || machine->last_action < 1) {
    return 0;
  }
  size_t largest_state_count = SIZE_MAX / sizeof(struct state_machine_transition) / (size_t)machine->event_count;
  return (size_t)machine->state_count <= largest_state_count;
}

/** {@inheritdoc} */
size_t state_machine_internal_table_count_entries(const struct state_machine *machine) {
  return (size_t)machine->state_count * (size_t)machine->event_count;
}

/** {@inheritdoc} */
size_t state_machine_internal_table_size(const struct state_machine *machine) {
  return state_machine_internal_table_count_entries(machine) * sizeof(struct state_machine_transition);
}

/** {@inheritdoc} */
int state_machine_internal_table_has_state(const struct state_machine *machine, int state) {
  return state >= 0 && state < machine->state_count;
}

/** {@inheritdoc} */
struct state_machine_internal_place state_machine_internal_table_find_place(const struct state_machine *machine, size_t entry) {
  size_t event_count = (size_t)machine->event_count;
  struct state_machine_internal_place place = {.state = (int)(entry / event_count), .event = (int)(entry % event_count)};
  return place;
}

/** {@inheritdoc} */
struct state_machine_transition state_machine_internal_table_read(const struct state_machine *machine, size_t entry) {
  // The place is counted in bytes, for the reason that state_machine_find() gives.
  const unsigned char *bytes = machine->table;
  const void *place = bytes + (entry * sizeof(struct state_machine_transition));
  const struct state_machine_transition *transition = place;
  return *transition;
}

/**
 * Tell what is wrong with an entry.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param struct state_machine_transition transition
 *   The entry.
 *
 * @return enum state_machine_problem
 *   The problem, or STATE_MACHINE_NO_PROBLEM.
 */
static enum state_machine_problem find_entry_problem(const struct state_machine *machine, struct state_machine_transition transition) {
  if (transition.action == STATE_MACHINE_MISSING) {
    return STATE_MACHINE_ENTRY_MISSING;
  }
  if (transition.action == STATE_MACHINE_REFUSED) {
    return STATE_MACHINE_NO_PROBLEM;
  }
  if (transition.action < 0 || transition.action > machine->last_action) {
    return STATE_MACHINE_ACTION_OUTSIDE;
  }
  if (!state_machine_internal_table_has_state(machine, transition.next_state)) {
    return STATE_MACHINE_NEXT_STATE_OUTSIDE;
  }
  return STATE_MACHINE_NO_PROBLEM;
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_internal_table_find_problem(const struct state_machine *machine) {
  struct state_machine_finding finding = {.problem = STATE_MACHINE_NO_PROBLEM, .state = STATE_MACHINE_NONE, .event = STATE_MACHINE_NONE};
  size_t entry_count = state_machine_internal_table_count_entries(machine);
  for (size_t entry = 0; entry < entry_count; entry++) {
    struct state_machine_transition transition = state_machine_internal_table_read(machine, entry);
    finding.problem = find_entry_problem(machine, transition);
    if (finding.problem != STATE_MACHINE_NO_PROBLEM) {
      struct state_machine_internal_place place = state_machine_internal_table_find_place(machine, entry);
      finding.state = place.state;
      finding.event = place.event;
      return finding;
    }
  }
  return finding;
}
