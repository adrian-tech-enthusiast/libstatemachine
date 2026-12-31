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
#include <allocator.h>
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
 * Tell whether a room is as large as the table, and shares no memory with the machine, its table
 * and its ends.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable, with right ends.
 * @param const struct state_machine_transition *room
 *   The room, or NULL.
 * @param size_t room_size
 *   Its size in bytes.
 *
 * @return bool
 *   True when it is.
 */
static bool is_usable_room(const struct state_machine *machine, const struct state_machine_transition *room, size_t room_size) {
  size_t table_size = machine->table_size;
  if (room == NULL || room_size < table_size) {
    return false;
  }
  if (allocator_blocks_overlap(room, table_size, machine, sizeof(*machine)) != 0) {
    return false;
  }
  size_t end_size = machine->end_count * sizeof(*machine->end_states);
  if (allocator_blocks_overlap(room, table_size, machine->end_states, end_size) != 0) {
    return false;
  }
  return allocator_blocks_overlap(room, table_size, machine->first, table_size) == 0;
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_check(const struct state_machine *machine, struct state_machine_transition *room, size_t room_size) {
  enum state_machine_status status = state_machine_internal_check_numbers(machine);
  if (status != STATE_MACHINE_OK) {
    return state_machine_internal_make_finding(status);
  }
  if (!has_right_ends(machine) || !is_usable_room(machine, room, room_size)) {
    return state_machine_internal_make_finding(STATE_MACHINE_BAD_ARGUMENT);
  }
  struct state_machine_finding finding = state_machine_internal_table_find_problem(machine);
  if (finding.status != STATE_MACHINE_OK) {
    return finding;
  }

  // One byte is a mark, and a room for the whole table has more bytes than the table has states.
  unsigned char *marks = (unsigned char*)room;
  return state_machine_internal_find_state_problem(machine, marks);
}
