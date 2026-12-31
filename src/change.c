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
 * @file change.c
 * @brief Count the changes of a table, and make one of them in a copy, so that the tests of a
 *   program can show that they notice it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include "memory.h"
#include "table.h"

/**
 * The entry that a change is about, and which of its own changes it is.
 */
struct chosen_entry {

  /**
   * The number of the entry.
   *
   * @var size_t entry.
   */
  size_t entry;

  /**
   * The number of the change among those of the entry, from 0. make_transition() has their
   * order.
   *
   * @var size_t own_change.
   */
  size_t own_change;
};

/**
 * Count the changes of one entry.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param size_t entry
 *   The number of the entry.
 *
 * @return size_t
 *   Their number.
 */
static size_t count_entry_changes(const struct state_machine *machine, size_t entry) {
  struct state_machine_transition transition = state_machine_internal_table_read(machine, entry);
  if (transition.action == STATE_MACHINE_REFUSED) {
    return (size_t)machine->last_action;
  }

  // It is missing, or has another action, or goes to another state.
  size_t other_action_count = (size_t)machine->last_action - 1;
  size_t other_state_count = machine->state_count - 1;
  return 1 + other_action_count + other_state_count;
}

/**
 * Tell whether a size_t can hold the number of all changes.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return bool
 *   True when it can.
 */
static bool changes_fit_into_size(const struct state_machine *machine) {
  // No entry has more changes than this.
  size_t most_changes = (size_t)machine->last_action + machine->state_count;
  size_t entry_count = state_machine_internal_table_count_entries(machine);
  return entry_count <= SIZE_MAX / most_changes;
}

/**
 * Tell whether every entry of a table is right.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return bool
 *   True when it is.
 */
static bool has_right_entries(const struct state_machine *machine) {
  struct state_machine_finding finding = state_machine_internal_table_find_problem(machine);
  return finding.status == STATE_MACHINE_OK;
}

/**
 * Find the entry that a change is about.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param size_t number
 *   The number of the change in the whole table, below the number of all changes.
 *
 * @return struct chosen_entry
 *   The entry, and the number of the change among its own.
 */
static struct chosen_entry find_chosen_entry(const struct state_machine *machine, size_t number) {
  struct chosen_entry chosen = {.entry = 0, .own_change = number};
  size_t own_count = count_entry_changes(machine, chosen.entry);
  while (chosen.own_change >= own_count) {
    chosen.own_change -= own_count;
    chosen.entry++;
    own_count = count_entry_changes(machine, chosen.entry);
  }
  return chosen;
}

/**
 * Give one of the numbers that an entry doesn't have.
 *
 * @param size_t number
 *   Which one, counted without the entry's own number.
 * @param size_t own_number
 *   The number that the entry has.
 *
 * @return size_t
 *   The number, never the entry's own.
 */
static size_t skip_own_number(size_t number, size_t own_number) {
  return (number < own_number) ? number : (number + 1);
}

/**
 * Make what an entry says after its change.
 *
 * The changes of an entry that accepts have this order:
 * - 0: it is missing.
 * - 1 to last_action - 1: it has each other action, from the smallest one up.
 * - last_action and above: it goes to each other state, from the smallest one up.
 *
 * An event that is refused on purpose gets each action, from 1 up, and the state stays the
 * same.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param const struct chosen_entry *chosen
 *   The entry and its change.
 *
 * @return struct state_machine_transition
 *   The changed entry.
 */
static struct state_machine_transition make_transition(const struct state_machine *machine, const struct chosen_entry *chosen) {
  struct state_machine_transition transition = state_machine_internal_table_read(machine, chosen->entry);
  size_t last_action = (size_t)machine->last_action;
  if (transition.action == STATE_MACHINE_REFUSED) {
    struct state_machine_internal_place place = state_machine_internal_table_find_place(machine, chosen->entry);
    transition.action = (int)chosen->own_change + 1;
    transition.next_state = place.state;
  } else if (chosen->own_change == 0) {
    transition.action = STATE_MACHINE_MISSING;
    transition.next_state = 0;
  } else if (chosen->own_change < last_action) {
    size_t action = skip_own_number(chosen->own_change, (size_t)transition.action);
    transition.action = (int)action;
  } else {
    size_t number = chosen->own_change - last_action;
    transition.next_state = skip_own_number(number, transition.next_state);
  }
  return transition;
}

/**
 * Tell whether a room can take a copy of a table.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param const struct state_machine_room *room
 *   The room, or NULL.
 *
 * @return bool
 *   True when it can; false also when the copy would be written over the machine, its table, its
 *   ends or the struct of the room.
 */
static bool room_can_take_table(const struct state_machine *machine, const struct state_machine_room *room) {
  if (room == NULL || room->entries == NULL) {
    return false;
  }
  if (room->entry_count < state_machine_internal_table_count_entries(machine)) {
    return false;
  }
  size_t table_size = state_machine_internal_table_size(machine);
  if (allocator_blocks_overlap(room->entries, table_size, room, sizeof(*room)) != 0) {
    return false;
  }
  return !state_machine_internal_shares_memory(machine, room->entries, table_size);
}

/**
 * Tell whether a change can be written without destroying the machine, its table, its
 * ends, the struct of the room or the copy.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param const struct state_machine_room *room
 *   The room, which can take the table.
 * @param const struct state_machine_change *change
 *   The change, or NULL.
 *
 * @return bool
 *   True when it can.
 */
static bool change_can_be_written(const struct state_machine *machine, const struct state_machine_room *room, const struct state_machine_change *change) {
  if (change == NULL || state_machine_internal_shares_memory(machine, change, sizeof(*change))) {
    return false;
  }
  if (allocator_blocks_overlap(change, sizeof(*change), room, sizeof(*room)) != 0) {
    return false;
  }
  size_t table_size = state_machine_internal_table_size(machine);
  return allocator_blocks_overlap(change, sizeof(*change), room->entries, table_size) == 0;
}

/** {@inheritdoc} */
size_t state_machine_count_changes(const struct state_machine *machine) {
  if (!state_machine_internal_is_usable(machine) || !changes_fit_into_size(machine) || !has_right_entries(machine)) {
    return 0;
  }
  size_t change_count = 0;
  size_t entry_count = state_machine_internal_table_count_entries(machine);
  for (size_t entry = 0; entry < entry_count; entry++) {
    change_count += count_entry_changes(machine, entry);
  }
  return change_count;
}

/** {@inheritdoc} */
enum state_machine_status state_machine_make_change(const struct state_machine *machine, size_t number, const struct state_machine_room *room, struct state_machine_change *change_out) {
  size_t change_count = state_machine_count_changes(machine);
  if (number >= change_count || !room_can_take_table(machine, room) || !change_can_be_written(machine, room, change_out)) {
    return STATE_MACHINE_BAD_ARGUMENT;
  }
  size_t table_size = state_machine_internal_table_size(machine);
  memcpy(room->entries, machine->table, table_size);
  change_out->machine = *machine;
  change_out->machine.table = room->entries;

  struct chosen_entry chosen = find_chosen_entry(machine, number);
  struct state_machine_internal_place place = state_machine_internal_table_find_place(machine, chosen.entry);
  change_out->state = place.state;
  change_out->event = place.event;
  change_out->transition = make_transition(machine, &chosen);
  room->entries[chosen.entry] = change_out->transition;
  return STATE_MACHINE_OK;
}
