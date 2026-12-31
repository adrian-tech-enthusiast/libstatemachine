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
 *   itself. The other files of src/ ask this one, and it asks none of them.
 */

#include <stdbool.h>
#include "table.h"

/** {@inheritdoc} */
struct state_machine_finding state_machine_internal_make_finding(enum state_machine_status status) {
  const struct state_machine_transition no_transition = {.action = STATE_MACHINE_MISSING, .next_state = STATE_MACHINE_NONE};
  struct state_machine_finding finding = {.status = status, .state = STATE_MACHINE_NONE, .event = STATE_MACHINE_NONE, .transition = no_transition};
  return finding;
}

/** {@inheritdoc} */
enum state_machine_status state_machine_internal_check_numbers(const struct state_machine *machine) {
  if (machine == NULL || machine->first == NULL) {
    return STATE_MACHINE_BAD_ARGUMENT;
  }
  if (machine->state_count == 0 || machine->event_count == 0 || machine->last_action < 1) {
    return STATE_MACHINE_BAD_ARGUMENT;
  }

  // Divisions, because the product of two wrong counts can be more than a size_t holds.
  size_t entry_count = machine->table_size / sizeof(struct state_machine_transition);
  size_t entry_rest = machine->table_size % sizeof(struct state_machine_transition);
  size_t row_rest = entry_count % machine->event_count;
  bool is_right = entry_rest == 0 && row_rest == 0 && entry_count / machine->event_count == machine->state_count;
  return is_right ? STATE_MACHINE_OK : STATE_MACHINE_SIZE_WRONG;
}

/** {@inheritdoc} */
size_t state_machine_internal_table_count_entries(const struct state_machine *machine) {
  return machine->state_count * machine->event_count;
}

/** {@inheritdoc} */
bool state_machine_internal_table_has_state(const struct state_machine *machine, size_t state) {
  return state < machine->state_count;
}

/** {@inheritdoc} */
struct state_machine_transition state_machine_internal_table_read(const struct state_machine *machine, size_t entry) {
  // The place is counted in bytes, for the reason that state_machine_find() gives.
  const unsigned char *bytes = (const unsigned char*)machine->first;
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
 * @return enum state_machine_status
 *   The problem, or STATE_MACHINE_OK.
 */
static enum state_machine_status find_entry_problem(const struct state_machine *machine, struct state_machine_transition transition) {
  if (transition.action == STATE_MACHINE_MISSING) {
    return STATE_MACHINE_ENTRY_MISSING;
  }
  if (transition.action == STATE_MACHINE_REFUSED) {
    return STATE_MACHINE_OK;
  }
  if (transition.action < 0 || transition.action > machine->last_action) {
    return STATE_MACHINE_ACTION_OUTSIDE;
  }
  if (!state_machine_internal_table_has_state(machine, transition.next_state)) {
    return STATE_MACHINE_NEXT_STATE_OUTSIDE;
  }
  return STATE_MACHINE_OK;
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_internal_table_find_problem(const struct state_machine *machine) {
  struct state_machine_finding finding = state_machine_internal_make_finding(STATE_MACHINE_OK);
  size_t entry_count = state_machine_internal_table_count_entries(machine);
  for (size_t entry = 0; entry < entry_count; entry++) {
    struct state_machine_transition transition = state_machine_internal_table_read(machine, entry);
    finding.status = find_entry_problem(machine, transition);
    if (finding.status != STATE_MACHINE_OK) {
      finding.state = entry / machine->event_count;
      finding.event = entry % machine->event_count;
      finding.transition = transition;
      return finding;
    }
  }
  return finding;
}
