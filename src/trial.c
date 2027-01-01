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
 * @file trial.c
 * @brief Change one entry of a table after the other, and see whether the test of the program
 *   notices it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator_overlap.h>
#include "../include/state_machine_check.h"
#include "table.h"

/**
 * Count the changes of one entry.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param size_t entry
 *   The number of the entry.
 *
 * @return size_t
 *   Their number, which is never 0.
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
 * Make what an entry says after one of its changes.
 *
 * The changes of an entry that accepts have this order:
 * - 0: it is missing.
 * - 1 to last_action - 1: it has each other action, from the smallest one up.
 * - last_action and above: it goes to each other state, from the smallest one up.
 *
 * An event that is refused on purpose gets each action, from 1 up, and the state stays the same.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param size_t entry
 *   The number of the entry.
 * @param size_t number
 *   The number of the change, below count_entry_changes().
 *
 * @return struct state_machine_transition
 *   The changed entry.
 */
static struct state_machine_transition make_transition(const struct state_machine *machine, size_t entry, size_t number) {
  struct state_machine_transition transition = state_machine_internal_table_read(machine, entry);
  size_t last_action = (size_t)machine->last_action;
  if (transition.action == STATE_MACHINE_REFUSED) {
    transition.action = (int)number + 1;
    transition.next_state = entry / machine->event_count;
  } else if (number == 0) {
    transition.action = STATE_MACHINE_MISSING;
    transition.next_state = 0;
  } else if (number < last_action) {
    size_t action = skip_own_number(number, (size_t)transition.action);
    transition.action = (int)action;
  } else {
    transition.next_state = skip_own_number(number - last_action, transition.next_state);
  }
  return transition;
}

/**
 * Make a finding about one change.
 *
 * @param enum state_machine_status status
 *   What is wrong with it.
 * @param const struct state_machine_change *change
 *   The change.
 *
 * @return struct state_machine_finding
 *   The finding.
 */
static struct state_machine_finding make_change_finding(enum state_machine_status status, const struct state_machine_change *change) {
  struct state_machine_finding finding = {.status = status, .state = change->state, .event = change->event, .transition = change->transition};
  return finding;
}

/**
 * Tell whether two entries say the same.
 *
 * @param const struct state_machine_transition *first
 *   The one.
 * @param const struct state_machine_transition *second
 *   The other.
 *
 * @return bool
 *   True when they do.
 */
static bool is_same_transition(const struct state_machine_transition *first, const struct state_machine_transition *second) {
  return first->action == second->action && first->next_state == second->next_state;
}

/**
 * Tell whether a change of the program's list is one that can be made to the table.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param const struct state_machine_change *change
 *   The change.
 *
 * @return bool
 *   True when it is.
 */
static bool is_change_of_table(const struct state_machine *machine, const struct state_machine_change *change) {
  if (change->state >= machine->state_count || change->event >= machine->event_count) {
    return false;
  }
  size_t entry = (change->state * machine->event_count) + change->event;
  size_t change_count = count_entry_changes(machine, entry);
  for (size_t i = 0; i < change_count; i++) {
    struct state_machine_transition transition = make_transition(machine, entry, i);
    if (is_same_transition(&transition, &change->transition)) {
      return true;
    }
  }
  return false;
}

/**
 * Find the first change of the program's list that is none of the table. Nobody would try it, so
 * the list would say something that isn't true any more.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param const struct state_machine_trial *trial
 *   The trial with the list.
 *
 * @return struct state_machine_finding
 *   STATE_MACHINE_CHANGE_NOT_QUIET with the change, or STATE_MACHINE_OK.
 */
static struct state_machine_finding find_strange_change(const struct state_machine *machine, const struct state_machine_trial *trial) {
  for (size_t i = 0; i < trial->quiet_count; i++) {
    if (!is_change_of_table(machine, &trial->quiet_changes[i])) {
      return make_change_finding(STATE_MACHINE_CHANGE_NOT_QUIET, &trial->quiet_changes[i]);
    }
  }
  return state_machine_internal_make_finding(STATE_MACHINE_OK);
}

/**
 * Tell whether a change is in the program's list.
 *
 * @param const struct state_machine_trial *trial
 *   The trial with the list.
 * @param const struct state_machine_change *change
 *   The change.
 *
 * @return bool
 *   True when it is.
 */
static bool is_quiet(const struct state_machine_trial *trial, const struct state_machine_change *change) {
  for (size_t i = 0; i < trial->quiet_count; i++) {
    const struct state_machine_change *quiet = &trial->quiet_changes[i];
    bool is_same_entry = quiet->state == change->state && quiet->event == change->event;
    if (is_same_entry && is_same_transition(&quiet->transition, &change->transition)) {
      return true;
    }
  }
  return false;
}

/**
 * Run the test of the program with one change, and compare what it says with the list.
 *
 * @param const struct state_machine *changed
 *   The machine with the changed table.
 * @param const struct state_machine_trial *trial
 *   The test and the list.
 * @param const struct state_machine_change *change
 *   The change.
 *
 * @return enum state_machine_status
 *   STATE_MACHINE_OK when the test notices the change, or passes and the change is in the list.
 *   Otherwise what is wrong.
 */
static enum state_machine_status try_change(const struct state_machine *changed, const struct state_machine_trial *trial, const struct state_machine_change *change) {
  bool is_unnoticed = trial->passes(changed, trial->context);
  bool is_expected = is_quiet(trial, change);
  if (is_unnoticed == is_expected) {
    return STATE_MACHINE_OK;
  }
  return is_unnoticed ? STATE_MACHINE_CHANGE_UNNOTICED : STATE_MACHINE_CHANGE_NOT_QUIET;
}

/**
 * Try every change of one entry, and put the entry back.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param const struct state_machine_trial *trial
 *   The test and the list.
 * @param struct state_machine_transition *room
 *   A copy of the table.
 * @param size_t entry
 *   The number of the entry.
 *
 * @return struct state_machine_finding
 *   The first problem, or STATE_MACHINE_OK.
 */
static struct state_machine_finding try_entry(const struct state_machine *machine, const struct state_machine_trial *trial, struct state_machine_transition *room, size_t entry) {
  struct state_machine changed = *machine;
  changed.first = room;
  struct state_machine_change change = {.state = entry / machine->event_count, .event = entry % machine->event_count};
  size_t change_count = count_entry_changes(machine, entry);
  for (size_t i = 0; i < change_count; i++) {
    change.transition = make_transition(machine, entry, i);
    room[entry] = change.transition;
    enum state_machine_status status = try_change(&changed, trial, &change);
    if (status != STATE_MACHINE_OK) {
      return make_change_finding(status, &change);
    }
  }
  room[entry] = state_machine_internal_table_read(machine, entry);
  return state_machine_internal_make_finding(STATE_MACHINE_OK);
}

/**
 * Run the test with the table as it is, then with each change of each entry, and once more with the
 * table as it is.
 *
 * @param const struct state_machine *machine
 *   The machine, whose table is right.
 * @param const struct state_machine_trial *trial
 *   The test and the list.
 * @param struct state_machine_transition *room
 *   A copy of the table.
 *
 * @return struct state_machine_finding
 *   The first problem, or STATE_MACHINE_OK.
 */
static struct state_machine_finding try_entries(const struct state_machine *machine, const struct state_machine_trial *trial, struct state_machine_transition *room) {
  if (!trial->passes(machine, trial->context)) {
    return state_machine_internal_make_finding(STATE_MACHINE_TEST_FAILS);
  }
  struct state_machine_finding finding = state_machine_internal_make_finding(STATE_MACHINE_OK);
  size_t entry_count = state_machine_internal_table_count_entries(machine);
  for (size_t entry = 0; entry < entry_count && finding.status == STATE_MACHINE_OK; entry++) {
    finding = try_entry(machine, trial, room, entry);
  }

  // A test that leaves something behind can fail in every later call, and "notice" each change.
  if (finding.status == STATE_MACHINE_OK && !trial->passes(machine, trial->context)) {
    return state_machine_internal_make_finding(STATE_MACHINE_TEST_FAILS);
  }
  return finding;
}

/**
 * Tell whether a trial can be used: it has a test, and a list for its number of quiet changes, and
 * neither the trial nor the list lies where the copy of the table is written.
 *
 * @param const struct state_machine_trial *trial
 *   The trial, or NULL.
 * @param const struct state_machine_transition *room
 *   The room for the copy.
 * @param size_t table_size
 *   The bytes of the copy.
 *
 * @return bool
 *   True when it can.
 */
static bool is_usable_trial(const struct state_machine_trial *trial, const struct state_machine_transition *room, size_t table_size) {
  if (trial == NULL || trial->passes == NULL) {
    return false;
  }
  if (trial->quiet_changes == NULL && trial->quiet_count > 0) {
    return false;
  }
  const struct allocator_block blocks[] = {
    allocator_written_items(room, table_size, 1),
    allocator_read_items(trial, 1, sizeof(*trial)),
    allocator_read_items(trial->quiet_changes, trial->quiet_count, sizeof(*trial->quiet_changes)),
  };
  return allocator_are_apart(blocks, sizeof(blocks) / sizeof(blocks[0]));
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_try_changes(const struct state_machine *machine, const struct state_machine_trial *trial, struct state_machine_transition *room, size_t room_size) {
  // The trial comes before the check, which already writes into the room.
  enum state_machine_status status = state_machine_internal_check_numbers(machine);
  if (status != STATE_MACHINE_OK) {
    return state_machine_internal_make_finding(status);
  }
  if (!is_usable_trial(trial, room, machine->table_size)) {
    return state_machine_internal_make_finding(STATE_MACHINE_BAD_ARGUMENT);
  }
  struct state_machine_finding finding = state_machine_check(machine, room, room_size);
  if (finding.status == STATE_MACHINE_OK) {
    finding = find_strange_change(machine, trial);
  }
  if (finding.status != STATE_MACHINE_OK) {
    return finding;
  }
  memcpy(room, machine->first, machine->table_size);
  return try_entries(machine, trial, room);
}
