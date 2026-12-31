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
 * @file change_unit_tests.c
 * @brief The tests of the changes, with lists that are written by hand, and with wrong arguments.
 */

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "../include/state_machine.h"
#include "change_unit_tests.h"

/**
 * What the checks of the number are about.
 */
#define COUNT "state_machine_count_changes()"

/**
 * What the checks of a change are about.
 */
#define CHANGE "state_machine_make_change()"

/**
 * The most entries of a table here.
 */
#define MAX_ENTRY_COUNT 6

/**
 * An event that a state refuses on purpose. The next state is a wrong one, because
 * nothing may read it.
 */
#define REFUSED {STATE_MACHINE_REFUSED, 77}

/**
 * A change as it should be: the entry, and what it says.
 */
struct expected_change {

  /**
   * The state of the entry.
   *
   * @var size_t state.
   */
  size_t state;

  /**
   * Its event.
   *
   * @var size_t event.
   */
  size_t event;

  /**
   * What it says after the change.
   *
   * @var struct state_machine_transition transition.
   */
  struct state_machine_transition transition;
};

/**
 * Tell whether two entries say the same.
 *
 * @param struct state_machine_transition first
 *   The one.
 * @param struct state_machine_transition second
 *   The other.
 *
 * @return bool
 *   True when they do.
 */
static bool is_same_entry(struct state_machine_transition first, struct state_machine_transition second) {
  return first.action == second.action && first.next_state == second.next_state;
}

/**
 * Tell whether two machines say the same. A struct is compared field by field,
 * never with memcmp(): the bytes between its fields are never set.
 *
 * @param struct state_machine first
 *   The one.
 * @param struct state_machine second
 *   The other.
 *
 * @return bool
 *   True when they do.
 */
static bool is_same_machine(struct state_machine first, struct state_machine second) {
  if (first.table != second.table) {
    return false;
  }
  if (first.state_count != second.state_count) {
    return false;
  }
  if (first.event_count != second.event_count) {
    return false;
  }
  if (first.last_action != second.last_action) {
    return false;
  }
  return first.end_states == second.end_states && first.end_count == second.end_count;
}

/**
 * Tell whether two changes say the same. A struct is compared field by field,
 * never with memcmp(): the bytes between its fields are never set.
 *
 * @param struct state_machine_change first
 *   The one.
 * @param struct state_machine_change second
 *   The other.
 *
 * @return bool
 *   True when they do.
 */
static bool is_same_change(struct state_machine_change first, struct state_machine_change second) {
  if (!is_same_machine(first.machine, second.machine)) {
    return false;
  }
  if (first.state != second.state) {
    return false;
  }
  if (first.event != second.event) {
    return false;
  }
  return is_same_entry(first.transition, second.transition);
}

/**
 * Tell whether two rooms hold the same entries.
 *
 * @param const struct state_machine_transition *first
 *   The one.
 * @param const struct state_machine_transition *second
 *   The other.
 * @param size_t count
 *   The number of entries in each.
 *
 * @return bool
 *   True when they do.
 */
static bool is_same_room(const struct state_machine_transition *first, const struct state_machine_transition *second, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (!is_same_entry(first[i], second[i])) {
      return false;
    }
  }
  return true;
}

/**
 * A table for the machines below, which nothing reads.
 */
static const struct state_machine_transition any_entries[] = {{1, 0}, {2, 1}};

/**
 * An end for them.
 */
static const size_t any_end = 1;

/**
 * A machine beside the first one of the list, and whether it is the same.
 */
struct machine_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The machine.
   *
   * @var struct state_machine machine.
   */
  struct state_machine machine;

  /**
   * True when it is the same as the first one.
   *
   * @var bool is_expected.
   */
  bool is_expected;
};

/**
 * A machine, and one that differs from it in each field.
 */
static const struct machine_case machine_cases[] = {
  {"the same machine", {any_entries, 2, 1, 2, NULL, 0}, true},
  {"a machine with no table", {NULL, 2, 1, 2, NULL, 0}, false},
  {"a machine with another state count", {any_entries, 3, 1, 2, NULL, 0}, false},
  {"a machine with another event count", {any_entries, 2, 2, 2, NULL, 0}, false},
  {"a machine with another last action", {any_entries, 2, 1, 3, NULL, 0}, false},
  {"a machine with other ends", {any_entries, 2, 1, 2, &any_end, 0}, false},
  {"a machine with another number of ends", {any_entries, 2, 1, 2, NULL, 1}, false},
};

/**
 * Check that is_same_machine() notices each field, so a refusal that writes one is seen.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_same_machines(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(machine_cases) / sizeof(machine_cases[0]); i++) {
    bool is_same = is_same_machine(machine_cases[0].machine, machine_cases[i].machine);
    failures += unit_test_report(CHANGE, is_same == machine_cases[i].is_expected, machine_cases[i].name);
  }
  return failures;
}

/**
 * A change beside the first one of the list, and whether it is the same.
 */
struct change_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The change.
   *
   * @var struct state_machine_change change.
   */
  struct state_machine_change change;

  /**
   * True when it is the same as the first one.
   *
   * @var bool is_expected.
   */
  bool is_expected;
};

/**
 * A change, and one that differs from it in each field.
 */
static const struct change_case change_cases[] = {
  {"the same change", {.machine = {any_entries, 2, 1, 2, NULL, 0}, .state = 0, .event = 0, .transition = {1, 0}}, true},
  {"a change with another machine", {.machine = {any_entries, 3, 1, 2, NULL, 0}, .state = 0, .event = 0, .transition = {1, 0}}, false},
  {"a change with another state", {.machine = {any_entries, 2, 1, 2, NULL, 0}, .state = 1, .event = 0, .transition = {1, 0}}, false},
  {"a change with another event", {.machine = {any_entries, 2, 1, 2, NULL, 0}, .state = 0, .event = 1, .transition = {1, 0}}, false},
  {"a change with another transition", {.machine = {any_entries, 2, 1, 2, NULL, 0}, .state = 0, .event = 0, .transition = {2, 0}}, false},
};

/**
 * Check that is_same_change() notices each field, so a refusal that writes one is seen.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_same_changes(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(change_cases) / sizeof(change_cases[0]); i++) {
    bool is_same = is_same_change(change_cases[0].change, change_cases[i].change);
    failures += unit_test_report(CHANGE, is_same == change_cases[i].is_expected, change_cases[i].name);
  }
  return failures;
}

/**
 * Check that is_same_room() notices a difference in each entry, so a refusal that
 * writes one entry is seen.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_same_rooms(void) {
  const struct state_machine_transition room[] = {{1, 0}, {2, 1}};
  const struct state_machine_transition other_last[] = {{1, 0}, {2, 0}};
  const struct state_machine_transition other_first[] = {{9, 0}, {2, 1}};
  bool is_same = is_same_room(room, any_entries, 2);
  int failures = unit_test_report(CHANGE, is_same, "the same room");
  is_same = is_same_room(room, other_last, 2);
  failures += unit_test_report(CHANGE, !is_same, "a room with another last entry");
  is_same = is_same_room(room, other_first, 2);
  return failures + unit_test_report(CHANGE, !is_same, "a room with another first entry");
}

/**
 * Tell whether a room holds a copy of the table with one changed entry.
 *
 * @param const struct state_machine *machine
 *   The machine with the table.
 * @param const struct state_machine_transition *entries
 *   The room.
 * @param const struct expected_change *expected
 *   The change.
 *
 * @return bool
 *   True when it does.
 */
static bool is_changed_copy(const struct state_machine *machine, const struct state_machine_transition *entries, const struct expected_change *expected) {
  struct state_machine_transition copy[MAX_ENTRY_COUNT];
  size_t entry_count = machine->state_count * machine->event_count;
  memcpy(copy, machine->table, entry_count * sizeof(copy[0]));
  copy[(expected->state * machine->event_count) + expected->event] = expected->transition;
  return is_same_room(entries, copy, entry_count);
}

/**
 * Make one change, and compare everything that it gives.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param size_t number
 *   The number of the change.
 * @param const struct expected_change *expected
 *   What it should be.
 *
 * @return bool
 *   True when it is right.
 */
static bool is_right_change(const struct state_machine *machine, size_t number, const struct expected_change *expected) {
  struct state_machine_transition entries[MAX_ENTRY_COUNT + 1];
  memset(entries, 99, sizeof(entries));
  const struct state_machine_transition untouched = entries[0];
  size_t entry_count = machine->state_count * machine->event_count;
  const struct state_machine_room room = {.entries = entries, .entry_count = entry_count};
  struct state_machine_change change;
  enum state_machine_status status = state_machine_make_change(machine, number, &room, &change);
  if (status != STATE_MACHINE_OK) {
    return false;
  }

  struct state_machine_change expected_change = {*machine, expected->state, expected->event, expected->transition};
  expected_change.machine.table = entries;
  if (!is_same_change(change, expected_change)) {
    return false;
  }
  return is_changed_copy(machine, entries, expected) && is_same_entry(entries[entry_count], untouched);
}

/**
 * A machine, and all of its changes, written by hand.
 */
struct change_list {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The machine.
   *
   * @var struct state_machine machine.
   */
  struct state_machine machine;

  /**
   * Its changes.
   *
   * @var const struct expected_change *changes.
   */
  const struct expected_change *changes;

  /**
   * Their number.
   *
   * @var size_t change_count.
   */
  size_t change_count;
};

/**
 * A table with one entry that accepts.
 */
static const struct state_machine_transition accepting_table[] = {{1, 0}};

/**
 * Its change, when there is one action: the entry is missing.
 */
static const struct expected_change accepting_changes[] = {{0, 0, {0, 0}}};

/**
 * A table with one entry that refuses.
 */
static const struct state_machine_transition refusing_table[] = {REFUSED};

/**
 * Its changes, when there are two actions.
 */
static const struct expected_change refusing_changes[] = {{0, 0, {1, 0}}, {0, 0, {2, 0}}};

/**
 * A table with two states and two events.
 */
static const struct state_machine_transition square_table[] = {{1, 1}, REFUSED, REFUSED, {2, 1}};

/**
 * Its changes, when there are two actions.
 */
static const struct expected_change square_changes[] = {
  {0, 0, {0, 0}}, {0, 0, {2, 1}}, {0, 0, {1, 0}},
  {0, 1, {1, 0}}, {0, 1, {2, 0}},
  {1, 0, {1, 1}}, {1, 0, {2, 1}},
  {1, 1, {0, 0}}, {1, 1, {1, 1}}, {1, 1, {2, 0}},
};

/**
 * A table with three states and one event.
 */
static const struct state_machine_transition column_table[] = {{2, 1}, {1, 2}, {3, 0}};

/**
 * Its changes, when there are three actions.
 */
static const struct expected_change column_changes[] = {
  {0, 0, {0, 0}}, {0, 0, {1, 1}}, {0, 0, {3, 1}}, {0, 0, {2, 0}}, {0, 0, {2, 2}},
  {1, 0, {0, 0}}, {1, 0, {2, 2}}, {1, 0, {3, 2}}, {1, 0, {1, 0}}, {1, 0, {1, 1}},
  {2, 0, {0, 0}}, {2, 0, {1, 0}}, {2, 0, {2, 0}}, {2, 0, {3, 1}}, {2, 0, {3, 2}},
};

/**
 * The four tables with their changes, and a machine without a list of ends: only the check reads
 * the ends, so they change nothing here.
 */
static const struct change_list change_lists[] = {
  {"one entry that accepts", {accepting_table, 1, 1, 1, NULL, 0}, accepting_changes, 1},
  {"one entry that refuses", {refusing_table, 1, 1, 2, NULL, 0}, refusing_changes, 2},
  {"two states and two events", {square_table, 2, 2, 2, &any_end, 1}, square_changes, 10},
  {"three states and three actions", {column_table, 3, 1, 3, NULL, 0}, column_changes, 15},
  {"a machine with an end, but no list of them", {accepting_table, 1, 1, 1, NULL, 1}, accepting_changes, 1},
};

/**
 * Check all changes of one machine.
 *
 * @param const struct change_list *list
 *   The machine and its changes.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_list(const struct change_list *list) {
  size_t change_count = state_machine_count_changes(&list->machine);
  int failures = unit_test_report(COUNT, change_count == list->change_count, list->name);
  size_t wrong_count = 0;
  for (size_t i = 0; i < list->change_count; i++) {
    if (!is_right_change(&list->machine, i, &list->changes[i])) {
      printf("The change %zu of the table is wrong.\n", i);
      wrong_count++;
    }
  }
  return failures + unit_test_report(CHANGE, wrong_count == 0, list->name);
}

/**
 * Check every list above.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_lists(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(change_lists) / sizeof(change_lists[0]); i++) {
    failures += check_list(&change_lists[i]);
  }
  return failures;
}

/**
 * A change that no call gives: a refusal has to leave each of its fields as it is.
 */
static const struct state_machine_change untouched_change = {
  .machine = {.table = any_entries, .state_count = 99, .event_count = 99, .last_action = 99, .end_states = &any_end, .end_count = 99},
  .state = 99,
  .event = 99,
  .transition = {99, 99},
};

/**
 * Check a call that is refused: it gives 1, and writes nothing.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param size_t number
 *   The number of the change.
 * @param size_t room_count
 *   The entries that fit into the room.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_refusal(const struct state_machine *machine, size_t number, size_t room_count, const char *name) {
  struct state_machine_transition entries[MAX_ENTRY_COUNT];
  struct state_machine_transition entries_before[MAX_ENTRY_COUNT];
  struct state_machine_change change = untouched_change;
  memset(entries, 99, sizeof(entries));
  memset(entries_before, 99, sizeof(entries_before));
  const struct state_machine_room room = {.entries = entries, .entry_count = room_count};
  enum state_machine_status status = state_machine_make_change(machine, number, &room, &change);
  bool is_untouched = is_same_room(entries, entries_before, MAX_ENTRY_COUNT) && is_same_change(change, untouched_change);
  return unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT && is_untouched, name);
}

/**
 * Check a machine that has no changes.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_no_changes(const struct state_machine *machine, const char *name) {
  size_t change_count = state_machine_count_changes(machine);
  int failures = unit_test_report(COUNT, change_count == 0, name);
  return failures + check_refusal(machine, 0, MAX_ENTRY_COUNT, name);
}

/**
 * A machine with a name.
 */
struct named_machine {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The machine.
   *
   * @var struct state_machine machine.
   */
  struct state_machine machine;
};

/**
 * A right table: each entry has two changes, it is missing, or it goes to the other state.
 */
static const struct state_machine_transition right_table[] = {{1, 1}, {1, 0}};

/**
 * A table whose second entry is missing.
 */
static const struct state_machine_transition forgotten_table[] = {{1, 1}, {STATE_MACHINE_MISSING, 0}};

/**
 * The machine that is right.
 */
static const struct state_machine right_machine = {right_table, 2, 1, 1, NULL, 0};

/**
 * The machines that have no changes.
 */
static const struct named_machine wrong_machines[] = {
  {"no action", {right_table, 2, 1, 0, NULL, 0}},
  {"more bytes than a size_t can hold", {right_table, INT_MAX, INT_MAX, INT_MAX, NULL, 0}},
  {"more changes than a size_t can hold", {right_table, 1 << 30, 1 << 29, INT_MAX, NULL, 0}},
  {"few states with more changes than a size_t can hold", {right_table, 8, INT_MAX, INT_MAX, NULL, 0}},
  {"few actions with more changes than a size_t can hold", {right_table, 1 << 30, 1 << 29, 1, NULL, 0}},
  {"a table with a missing entry", {forgotten_table, 2, 1, 1, NULL, 0}},
};

/**
 * Check every machine that is refused, and the first number and room that are.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refusals(void) {
  int failures = check_no_changes(NULL, "no machine");
  for (size_t i = 0; i < sizeof(wrong_machines) / sizeof(wrong_machines[0]); i++) {
    failures += check_no_changes(&wrong_machines[i].machine, wrong_machines[i].name);
  }
  failures += check_refusal(&right_machine, 4, MAX_ENTRY_COUNT, "the number behind the last change");
  return failures + check_refusal(&right_machine, 0, 1, "a room that is one entry too small");
}

/**
 * Check calls without a room, without its entries, and without a place for the change.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_places(void) {
  struct state_machine_transition entries[2];
  const struct state_machine_room room = {.entries = entries, .entry_count = 2};
  enum state_machine_status status = state_machine_make_change(&right_machine, 0, &room, NULL);
  int failures = unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT, "no place for the change");
  struct state_machine_change change;
  status = state_machine_make_change(&right_machine, 0, NULL, &change);
  failures += unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT, "no room");
  const struct state_machine_room without_entries = {.entries = NULL, .entry_count = 2};
  status = state_machine_make_change(&right_machine, 0, &without_entries, &change);
  return failures + unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT, "a room without entries");
}

/**
 * How many entries the table with two states and two events has.
 */
#define SQUARE_COUNT 4

/**
 * Where the table lies in its block: entries of room are on both sides of it.
 */
#define SQUARE_START 5

/**
 * Make a change with a room that begins at each byte of a block, with the table in
 * its middle.
 *
 * @param size_t start
 *   The first byte of the room.
 *
 * @return bool
 *   True when a room that shares a byte with the table is refused, any other one is
 *   taken, and the table is as it was.
 */
static bool is_room_right(size_t start) {
  struct state_machine_transition block[(3 * SQUARE_COUNT) + 2] = {{0, 0}};
  memcpy(&block[SQUARE_START], square_table, sizeof(square_table));
  const struct state_machine machine = {.table = &block[SQUARE_START], .state_count = 2, .event_count = 2, .last_action = 2};
  unsigned char *bytes = (unsigned char *)block;
  void *place = &bytes[start];
  const struct state_machine_room room = {.entries = place, .entry_count = SQUARE_COUNT};
  struct state_machine_change change;
  enum state_machine_status status = state_machine_make_change(&machine, 0, &room, &change);
  size_t table_start = SQUARE_START * sizeof(block[0]);
  bool is_apart = start + sizeof(square_table) <= table_start || start >= table_start + sizeof(square_table);
  enum state_machine_status expected_status = is_apart ? STATE_MACHINE_OK : STATE_MACHINE_BAD_ARGUMENT;
  return status == expected_status && is_same_room(&block[SQUARE_START], square_table, SQUARE_COUNT);
}

/**
 * Check a room at each place around the table: before it, over its first entry, over all of it,
 * over its last one and behind it. An entry has two numbers, so a room can also begin in its
 * middle.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_shared_rooms(void) {
  size_t wrong_count = 0;
  size_t last_start = ((2 * SQUARE_COUNT) + 2) * sizeof(struct state_machine_transition);
  for (size_t start = 0; start <= last_start; start += _Alignof(struct state_machine_transition)) {
    if (!is_room_right(start)) {
      wrong_count++;
    }
  }
  return unit_test_report(CHANGE, wrong_count == 0, "a room is refused exactly when it shares memory with the table");
}

/**
 * Check a room with one entry more than the table: the copy leaves it as it is.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_larger_room(void) {
  struct state_machine_transition entries[SQUARE_COUNT + 1];
  memset(entries, 99, sizeof(entries));
  const struct state_machine_transition untouched = entries[SQUARE_COUNT];
  const struct state_machine machine = {.table = square_table, .state_count = 2, .event_count = 2, .last_action = 2};
  const struct state_machine_room room = {.entries = entries, .entry_count = SQUARE_COUNT + 1};
  struct state_machine_change change;
  enum state_machine_status status = state_machine_make_change(&machine, 0, &room, &change);
  bool is_right = status == STATE_MACHINE_OK && is_changed_copy(&machine, entries, &square_changes[0]) && is_same_entry(entries[SQUARE_COUNT], untouched);
  return unit_test_report(CHANGE, is_right, "a room that is one entry too large keeps its last entry");
}

/**
 * Check a room whose unused entries are the table itself, and one whose unused entries take
 * the change. No call writes to them, so both are taken.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_unused_entries(void) {
  _Alignas(max_align_t) struct state_machine_transition entries[SQUARE_COUNT + (sizeof(struct state_machine_change) / sizeof(struct state_machine_transition))];
  const struct state_machine_room room = {.entries = entries, .entry_count = sizeof(entries) / sizeof(entries[0])};
  struct state_machine machine = {.table = &entries[SQUARE_COUNT], .state_count = 2, .event_count = 2, .last_action = 2};
  memcpy(&entries[SQUARE_COUNT], square_table, sizeof(square_table));
  struct state_machine_change change;
  enum state_machine_status status = state_machine_make_change(&machine, 0, &room, &change);
  bool is_right = status == STATE_MACHINE_OK && is_changed_copy(&machine, entries, &square_changes[0]) && is_same_room(&entries[SQUARE_COUNT], square_table, SQUARE_COUNT);
  int failures = unit_test_report(CHANGE, is_right, "the unused entries of a room may be the table");

  machine.table = square_table;
  void *place = &entries[SQUARE_COUNT];
  status = state_machine_make_change(&machine, 0, &room, place);
  is_right = status == STATE_MACHINE_OK && is_changed_copy(&machine, entries, &square_changes[0]);
  return failures + unit_test_report(CHANGE, is_right, "the unused entries of a room may take the change");
}

/**
 * How many entries the row below has: they take more bytes than a change, so one can lie
 * inside.
 */
#define ROW_COUNT 20

/**
 * Check a change that would be written into the table or into the room.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_shared_changes(void) {
  _Alignas(max_align_t) struct state_machine_transition row[ROW_COUNT];
  _Alignas(max_align_t) struct state_machine_transition entries[ROW_COUNT];
  for (size_t i = 0; i < ROW_COUNT; i++) {
    row[i] = (struct state_machine_transition){1, 0};
    entries[i] = (struct state_machine_transition){99, 99};
  }
  const struct state_machine machine = {.table = row, .state_count = 1, .event_count = ROW_COUNT, .last_action = 1};
  const struct state_machine_room room = {.entries = entries, .entry_count = ROW_COUNT};
  void *place = row;
  enum state_machine_status status = state_machine_make_change(&machine, 0, &room, place);
  int failures = unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT && row[0].action == 1, "a change in the table is refused");
  place = entries;
  status = state_machine_make_change(&machine, 0, &room, place);
  return failures + unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT && entries[0].action == 99, "a change in the room is refused");
}

/**
 * The entries before the table, between the table and the room, and behind the room: a
 * change fits into each of these gaps.
 */
#define GAP_COUNT 10

/**
 * Where the table lies in the block.
 */
#define TABLE_START GAP_COUNT

/**
 * Where the room lies in the block.
 */
#define ROOM_START (TABLE_START + SQUARE_COUNT + GAP_COUNT)

/**
 * The entries of the block.
 */
#define BLOCK_COUNT (ROOM_START + SQUARE_COUNT + GAP_COUNT)

/**
 * Tell whether a change shares no byte with a table of four entries.
 *
 * @param size_t start
 *   The first byte of the change in its block.
 * @param size_t first_entry
 *   The first of the four entries in the same block.
 *
 * @return bool
 *   True when it shares none.
 */
static bool is_apart(size_t start, size_t first_entry) {
  size_t table_start = first_entry * sizeof(struct state_machine_transition);
  size_t table_end = table_start + sizeof(square_table);
  return start + sizeof(struct state_machine_change) <= table_start || start >= table_end;
}

/**
 * Make a change that is written to one place of a block with the table and the room in it.
 *
 * @param size_t start
 *   The first byte of the change, where one may begin.
 *
 * @return bool
 *   True when a change that shares a byte with the table or the room is refused, and any other
 *   one is made.
 */
static bool is_place_of_change_right(size_t start) {
  _Alignas(max_align_t) struct state_machine_transition block[BLOCK_COUNT] = {{0, 0}};
  memcpy(&block[TABLE_START], square_table, sizeof(square_table));
  const struct state_machine machine = {.table = &block[TABLE_START], .state_count = 2, .event_count = 2, .last_action = 2};
  const struct state_machine_room room = {.entries = &block[ROOM_START], .entry_count = SQUARE_COUNT};
  unsigned char *bytes = (unsigned char *)block;
  void *place = &bytes[start];
  enum state_machine_status status = state_machine_make_change(&machine, 0, &room, place);
  bool is_possible = is_apart(start, TABLE_START) && is_apart(start, ROOM_START);
  enum state_machine_status expected_status = is_possible ? STATE_MACHINE_OK : STATE_MACHINE_BAD_ARGUMENT;
  return status == expected_status && is_same_room(&block[TABLE_START], square_table, SQUARE_COUNT);
}

/**
 * Check a change at each place around the table and the room: before each of them, over its
 * first entry, over all of it, over its last one and behind it.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_places_of_change(void) {
  size_t wrong_count = 0;
  size_t last_start = (BLOCK_COUNT * sizeof(struct state_machine_transition)) - sizeof(struct state_machine_change);
  for (size_t start = 0; start <= last_start; start += _Alignof(struct state_machine_change)) {
    if (!is_place_of_change_right(start)) {
      wrong_count++;
    }
  }
  return unit_test_report(CHANGE, wrong_count == 0, "a change is refused exactly when it shares memory with the table or the room");
}

/**
 * Check a second change that would be written over the machine that it starts from.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_change_of_change(void) {
  const struct state_machine_transition transitions[] = {{1, 0}, {2, 0}};
  const struct state_machine machine = {.table = &transitions, .state_count = 1, .event_count = 2, .last_action = 2};
  struct state_machine_transition entries[2][2];
  const struct state_machine_room first_room = {.entries = entries[0], .entry_count = 2};
  const struct state_machine_room second_room = {.entries = entries[1], .entry_count = 2};
  struct state_machine_change change;
  enum state_machine_status first_status = state_machine_make_change(&machine, 0, &first_room, &change);
  const struct state_machine *changed = &change.machine;
  enum state_machine_status second_status = state_machine_make_change(changed, 0, &second_room, &change);
  bool is_right = first_status == STATE_MACHINE_OK && second_status == STATE_MACHINE_BAD_ARGUMENT && changed->table == entries[0];
  return unit_test_report(CHANGE, is_right, "a change over the machine itself is refused");
}

/**
 * Check a room that lies over the list of ends, and over a list without an end.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_room_over_ends(void) {
  const struct state_machine_transition transitions[] = {{1, 0}, {2, 0}};

  // The room has four numbers, and the last one is the end.
  struct state_machine_transition entries[2] = {{0, 0}, {0, 0}};
  struct state_machine machine = {.table = &transitions, .state_count = 1, .event_count = 2, .last_action = 2};
  machine.end_states = &entries[1].next_state;
  machine.end_count = 1;
  const struct state_machine_room room = {.entries = entries, .entry_count = 2};
  struct state_machine_change change;
  enum state_machine_status status = state_machine_make_change(&machine, 0, &room, &change);
  int failures = unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT && entries[0].action == 0, "a room over the list of ends is refused");
  machine.end_count = 0;
  status = state_machine_make_change(&machine, 0, &room, &change);
  failures += unit_test_report(CHANGE, status == STATE_MACHINE_OK, "a list without an end is in nobody's way");

  // So many ends that their bytes go round to 0 in a size_t. The list goes on up to the end of the
  // memory then, and the room lies in it.
  machine.end_states = &entries[0].next_state;
  machine.end_count = SIZE_MAX / sizeof(size_t) + 1;
  status = state_machine_make_change(&machine, 0, &room, &change);
  return failures + unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT, "a room in a list of ends whose size doesn't fit is refused");
}

/**
 * Check a room over the last field of the machine.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_room_over_machine(void) {
  struct state_machine machine = {accepting_table, 1, 1, 1, NULL, 0};
  void *place = &machine.end_count;
  const struct state_machine_room room = {.entries = place, .entry_count = 1};
  struct state_machine_change change;
  enum state_machine_status status = state_machine_make_change(&machine, 0, &room, &change);
  return unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT && machine.end_count == 0, "a room over the last field of the machine is refused");
}

/**
 * Make a change with a room whose struct lies at one place around the four entries that the
 * copy needs.
 *
 * @param size_t start
 *   The entry of the block where the struct begins. The room begins at ROOM_START and goes on
 *   up to the end of the block.
 *
 * @return bool
 *   True when a struct that shares a byte with the copy is refused and stays as it is, and any
 *   other one is taken.
 */
static bool is_place_of_struct_right(size_t start) {
  _Alignas(max_align_t) struct state_machine_transition block[BLOCK_COUNT] = {{0, 0}};
  const struct state_machine_room room = {.entries = &block[ROOM_START], .entry_count = SQUARE_COUNT + GAP_COUNT};
  memcpy(&block[start], &room, sizeof(room));
  const struct state_machine machine = {.table = square_table, .state_count = 2, .event_count = 2, .last_action = 2};
  struct state_machine_change change;
  const void *place = &block[start];
  enum state_machine_status status = state_machine_make_change(&machine, 0, place, &change);
  size_t struct_entries = sizeof(room) / sizeof(block[0]);
  bool is_struct_apart = start + struct_entries <= ROOM_START || start >= ROOM_START + SQUARE_COUNT;
  enum state_machine_status expected_status = is_struct_apart ? STATE_MACHINE_OK : STATE_MACHINE_BAD_ARGUMENT;
  int difference = memcmp(place, &room, sizeof(room));
  return status == expected_status && difference == 0;
}

/**
 * Check a room whose struct stands before its own entries, inside of those that the copy
 * needs, and inside of those behind the copy.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_places_of_struct(void) {
  size_t wrong_count = 0;
  for (size_t start = ROOM_START - 3; start <= ROOM_START + SQUARE_COUNT + 1; start++) {
    if (!is_place_of_struct_right(start)) {
      wrong_count++;
    }
  }
  return unit_test_report(CHANGE, wrong_count == 0, "a room is refused exactly when the copy would be written over its struct");
}

/**
 * Check a change that ends in the first field of the room's struct, and one that ends right
 * before it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_change_beside_struct(void) {
  _Alignas(max_align_t) unsigned char block[2 * sizeof(struct state_machine_change)];
  struct state_machine_transition entries[SQUARE_COUNT];
  const struct state_machine_room room = {.entries = entries, .entry_count = SQUARE_COUNT};
  const struct state_machine machine = {.table = square_table, .state_count = 2, .event_count = 2, .last_action = 2};
  void *change = block;
  unsigned char *change_end = &block[sizeof(struct state_machine_change)];
  void *place = change_end - sizeof(room.entries);
  memcpy(place, &room, sizeof(room));
  enum state_machine_status status = state_machine_make_change(&machine, 0, place, change);
  int difference = memcmp(place, &room, sizeof(room));
  int failures = unit_test_report(CHANGE, status == STATE_MACHINE_BAD_ARGUMENT && difference == 0, "a change over the struct of the room is refused");
  place = change_end;
  memcpy(place, &room, sizeof(room));
  status = state_machine_make_change(&machine, 0, place, change);
  difference = memcmp(place, &room, sizeof(room));
  return failures + unit_test_report(CHANGE, status == STATE_MACHINE_OK && difference == 0, "a change right before the struct of the room is made");
}

/**
 * Check the largest action: its changes are counted, and the last one is made.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_largest_action(void) {
  const struct state_machine_transition transitions[] = {{INT_MAX, 0}, REFUSED};
  const struct state_machine machine = {.table = &transitions, .state_count = 1, .event_count = 2, .last_action = INT_MAX};
  size_t change_count = state_machine_count_changes(&machine);
  int failures = unit_test_report(COUNT, change_count == 2 * (size_t)INT_MAX, "the largest action");
  const struct expected_change last_action = {0, 0, {INT_MAX - 1, 0}};
  const struct expected_change last_change = {0, 1, {INT_MAX, 0}};
  bool is_right = is_right_change(&machine, (size_t)INT_MAX - 1, &last_action) && is_right_change(&machine, (2 * (size_t)INT_MAX) - 1, &last_change);
  return failures + unit_test_report(CHANGE, is_right, "the largest action");
}

/**
 * Run the checks of a program for its table, which forget one entry on purpose: nobody
 * takes event 1 in state 1.
 *
 * @param const struct state_machine *machine
 *   The machine, which may be changed.
 *
 * @return bool
 *   True when they pass.
 */
static bool passes_forgetful_checks(const struct state_machine *machine) {
  const struct expected_change steps[] = {{0, 0, {1, 1}}, {0, 1, {STATE_MACHINE_REFUSED, 0}}, {1, 0, {2, 0}}};
  for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
    struct state_machine_transition taken = {.next_state = steps[i].state};
    taken.action = state_machine_step(machine, steps[i].event, &taken.next_state);
    if (!is_same_entry(taken, steps[i].transition)) {
      return false;
    }
  }
  return true;
}

/**
 * Tell whether the forgetful checks are wrong about one change: they should pass exactly
 * when it changes the entry that they forget.
 *
 * @param const struct state_machine *machine
 *   The machine, whose table has 4 entries.
 * @param size_t number
 *   The number of the change.
 *
 * @return bool
 *   True when they are, or when the change can't be made.
 */
static bool is_wrong_verdict(const struct state_machine *machine, size_t number) {
  struct state_machine_transition entries[4];
  const struct state_machine_room room = {.entries = entries, .entry_count = 4};
  struct state_machine_change change;
  enum state_machine_status status = state_machine_make_change(machine, number, &room, &change);
  if (status != STATE_MACHINE_OK) {
    return true;
  }
  bool is_forgotten = change.state == 1 && change.event == 1;
  bool has_passed = passes_forgetful_checks(&change.machine);
  return has_passed != is_forgotten;
}

/**
 * Check that the changes find the entry which a program's checks forget.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_forgotten_entry(void) {
  const struct state_machine_transition transitions[2][2] = {{{1, 1}, REFUSED}, {{2, 0}, {3, 1}}};
  const struct state_machine machine = {.table = &transitions, .state_count = 2, .event_count = 2, .last_action = 3};
  size_t change_count = state_machine_count_changes(&machine);
  size_t wrong_count = 0;
  for (size_t i = 0; i < change_count; i++) {
    wrong_count += is_wrong_verdict(&machine, i) ? 1 : 0;
  }

  // Three entries that accept have 4 changes each, and the one that refuses has 3.
  return unit_test_report(CHANGE, change_count == 15 && wrong_count == 0, "exactly the changes of a forgotten entry pass");
}

/** {@inheritdoc} */
int run_change_unit_tests(void) {
  int failures = check_same_machines();
  failures += check_same_changes();
  failures += check_same_rooms();
  failures += check_lists();
  failures += check_refusals();
  failures += check_missing_places();
  failures += check_shared_rooms();
  failures += check_larger_room();
  failures += check_unused_entries();
  failures += check_shared_changes();
  failures += check_places_of_change();
  failures += check_change_of_change();
  failures += check_room_over_ends();
  failures += check_room_over_machine();
  failures += check_places_of_struct();
  failures += check_change_beside_struct();
  failures += check_largest_action();
  failures += check_forgotten_entry();
  return failures;
}
