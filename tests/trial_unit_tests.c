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
 * @file trial_unit_tests.c
 * @brief The tests of the changes that are made to a table, with lists that are written by hand,
 *   and with wrong arguments.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <test.h>
#include "../include/state_machine_check.h"
#include "trial_unit_tests.h"

/**
 * What the checks are about.
 */
#define SUBJECT "state_machine_try_changes()"

/**
 * The most entries of a table here.
 */
#define MAX_ENTRY_COUNT 6

/**
 * An event that a state refuses on purpose. The next state is a wrong one, because nothing may read
 * it.
 */
#define REFUSED {STATE_MACHINE_REFUSED, 77}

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
 * A machine, and all of its changes, written by hand in the order in which they are made.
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
   * @var const struct state_machine_change *changes.
   */
  const struct state_machine_change *changes;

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
static const struct state_machine_change accepting_changes[] = {{0, 0, {0, 0}}};

/**
 * A table with one entry that refuses.
 */
static const struct state_machine_transition refusing_table[] = {REFUSED};

/**
 * Its changes, when there are two actions.
 */
static const struct state_machine_change refusing_changes[] = {{0, 0, {1, 0}}, {0, 0, {2, 0}}};

/**
 * A table with two states and two events.
 */
static const struct state_machine_transition square_table[] = {{1, 1}, REFUSED, REFUSED, {2, 1}};

/**
 * Its changes, when there are two actions.
 */
static const struct state_machine_change square_changes[] = {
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
static const struct state_machine_change column_changes[] = {
  {0, 0, {0, 0}}, {0, 0, {1, 1}}, {0, 0, {3, 1}}, {0, 0, {2, 0}}, {0, 0, {2, 2}},
  {1, 0, {0, 0}}, {1, 0, {2, 2}}, {1, 0, {3, 2}}, {1, 0, {1, 0}}, {1, 0, {1, 1}},
  {2, 0, {0, 0}}, {2, 0, {1, 0}}, {2, 0, {2, 0}}, {2, 0, {3, 1}}, {2, 0, {3, 2}},
};

/**
 * The ends of the machines: state 0, and state 1.
 */
static const size_t ends[] = {0, 1};

/**
 * The four tables with their changes.
 */
static const struct change_list change_lists[] = {
  {"one entry that accepts", {accepting_table, sizeof(accepting_table), 1, 1, 1, ends, 1}, accepting_changes, 1},
  {"one entry that refuses", {refusing_table, sizeof(refusing_table), 1, 1, 2, ends, 1}, refusing_changes, 2},
  {"two states and two events", {square_table, sizeof(square_table), 2, 2, 2, &ends[1], 1}, square_changes, 10},
  {"three states and three actions", {column_table, sizeof(column_table), 3, 1, 3, ends, 1}, column_changes, 15},
};

/**
 * What a test of a program is called with, and which of its calls pass. It stands in for the test
 * of a real program.
 */
struct recorder {

  /**
   * The machine and its changes.
   *
   * @var const struct change_list *list.
   */
  const struct change_list *list;

  /**
   * The number of the change that nobody notices, or SIZE_MAX.
   *
   * @var size_t unnoticed.
   */
  size_t unnoticed;

  /**
   * How often the test was called.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * How many calls had another machine than they should have.
   *
   * @var size_t wrong_count.
   */
  size_t wrong_count;
};

/**
 * Tell whether a machine is the one of a list with one entry changed.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const struct change_list *list
 *   The list.
 * @param const struct state_machine_change *change
 *   The change, or NULL for none.
 *
 * @return bool
 *   True when each entry and each field is right.
 */
static bool is_changed_machine(const struct state_machine *machine, const struct change_list *list, const struct state_machine_change *change) {
  const struct state_machine *right = &list->machine;
  bool has_same_size = machine->table_size == right->table_size && machine->state_count == right->state_count && machine->event_count == right->event_count;
  bool has_same_ends = machine->end_states == right->end_states && machine->end_count == right->end_count;
  if (!has_same_size || !has_same_ends || machine->last_action != right->last_action) {
    return false;
  }
  const struct state_machine_transition *entries = machine->first;
  const struct state_machine_transition *right_entries = right->first;
  for (size_t i = 0; i < right->state_count * right->event_count; i++) {
    bool is_changed = change != NULL && i == (change->state * right->event_count) + change->event;
    struct state_machine_transition expected = is_changed ? change->transition : right_entries[i];
    if (!is_same_entry(entries[i], expected)) {
      return false;
    }
  }
  return true;
}

/**
 * Stand in for the test of a program: look at the machine, and say that every change is noticed but
 * one.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param void *context
 *   The recorder.
 *
 * @return bool
 *   True for the calls with the table as it is, and for the change that nobody notices.
 */
static bool record_call(const struct state_machine *machine, void *context) {
  struct recorder *recorder = context;
  size_t call = recorder->call_count;
  recorder->call_count++;

  // The first call and the last one have the table as it is.
  bool is_whole = call == 0 || call > recorder->list->change_count;
  const struct state_machine_change *change = is_whole ? NULL : &recorder->list->changes[call - 1];
  if (!is_changed_machine(machine, recorder->list, change)) {
    recorder->wrong_count++;
  }
  return is_whole || call - 1 == recorder->unnoticed;
}

/**
 * Compare a finding with what it should be.
 *
 * @param const struct state_machine_finding *finding
 *   The finding.
 * @param enum state_machine_status status
 *   The answer.
 * @param const struct state_machine_change *change
 *   The change that it names, or NULL when it names none.
 *
 * @return bool
 *   True when each field is right.
 */
static bool is_finding(const struct state_machine_finding *finding, enum state_machine_status status, const struct state_machine_change *change) {
  const struct state_machine_change no_change = {STATE_MACHINE_NONE, STATE_MACHINE_NONE, {STATE_MACHINE_MISSING, STATE_MACHINE_NONE}};
  const struct state_machine_change *expected = (change == NULL) ? &no_change : change;
  bool is_same_place = finding->state == expected->state && finding->event == expected->event;
  return finding->status == status && is_same_place && is_same_entry(finding->transition, expected->transition);
}

/**
 * Let one change pass, with and without its place in the list of quiet changes, and let it be
 * noticed although it is in the list.
 *
 * @param const struct change_list *list
 *   The machine and its changes.
 * @param size_t number
 *   The number of the change.
 *
 * @return bool
 *   True when each of the three answers is right, and the test is called no longer than up to the
 *   first problem.
 */
static bool is_change_right(const struct change_list *list, size_t number) {
  struct state_machine_transition room[MAX_ENTRY_COUNT];
  const struct state_machine_change *change = &list->changes[number];
  struct recorder unnoticed = {.list = list, .unnoticed = number};
  struct state_machine_trial trial = {.passes = record_call, .context = &unnoticed};
  struct state_machine_finding finding = state_machine_try_changes(&list->machine, &trial, room, sizeof(room));
  bool is_found = is_finding(&finding, STATE_MACHINE_CHANGE_UNNOTICED, change) && unnoticed.call_count == number + 2 && unnoticed.wrong_count == 0;

  struct recorder quiet = {.list = list, .unnoticed = number};
  trial = (struct state_machine_trial){.passes = record_call, .context = &quiet, .quiet_changes = change, .quiet_count = 1};
  finding = state_machine_try_changes(&list->machine, &trial, room, sizeof(room));
  bool is_quiet = is_finding(&finding, STATE_MACHINE_OK, NULL) && quiet.call_count == list->change_count + 2 && quiet.wrong_count == 0;

  struct recorder noticed = {.list = list, .unnoticed = SIZE_MAX};
  trial.context = &noticed;
  finding = state_machine_try_changes(&list->machine, &trial, room, sizeof(room));
  bool is_loud = is_finding(&finding, STATE_MACHINE_CHANGE_NOT_QUIET, change) && noticed.call_count == number + 2 && noticed.wrong_count == 0;
  return is_found && is_quiet && is_loud;
}

/**
 * Check every list above: all of its changes are made, in their order, and each one is told.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_lists(void) {
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(change_lists) / sizeof(change_lists[0]); i++) {
    const struct change_list *list = &change_lists[i];
    struct state_machine_transition room[MAX_ENTRY_COUNT];
    struct recorder recorder = {.list = list, .unnoticed = SIZE_MAX};
    const struct state_machine_trial trial = {.passes = record_call, .context = &recorder};
    struct state_machine_finding finding = state_machine_try_changes(&list->machine, &trial, room, sizeof(room));
    bool is_right = is_finding(&finding, STATE_MACHINE_OK, NULL) && recorder.call_count == list->change_count + 2 && recorder.wrong_count == 0;
    failures += unit_test_report(SUBJECT, list->name, is_right);
    size_t wrong_count = 0;
    for (size_t number = 0; number < list->change_count; number++) {
      wrong_count += is_change_right(list, number) ? 0 : 1;
    }
    failures += unit_test_report("each change is told, or is quiet", list->name, wrong_count == 0);
  }
  return failures;
}

/**
 * Check a list with two quiet changes that nobody notices.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param void *context
 *   The number of the calls.
 *
 * @return bool
 *   True for a machine that has the right table, or whose first entry has another next state or
 *   another action.
 */
static bool forgets_first_entry(const struct state_machine *machine, void *context) {
  size_t *call_count = context;
  (*call_count)++;
  const struct state_machine_transition *entries = machine->first;
  return machine->first == square_table || (entries[0].action > 0 && !is_same_entry(entries[0], square_table[0]));
}

/**
 * Check that each entry of a longer list counts, in any order.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_longer_list(void) {
  const struct state_machine_change quiet_changes[] = {{0, 0, {1, 0}}, {0, 0, {2, 1}}};
  struct state_machine_transition room[4];
  size_t call_count = 0;
  const struct state_machine_trial trial = {.passes = forgets_first_entry, .context = &call_count, .quiet_changes = quiet_changes, .quiet_count = 2};
  struct state_machine_finding finding = state_machine_try_changes(&change_lists[2].machine, &trial, room, sizeof(room));
  bool is_right = is_finding(&finding, STATE_MACHINE_OK, NULL) && call_count == 12;
  return unit_test_report(SUBJECT, "a list with two quiet changes, in another order", is_right);
}

/**
 * Count the calls, and say that the test never passes.
 *
 * @param const struct state_machine *machine
 *   Not used.
 * @param void *context
 *   The number of the calls.
 *
 * @return bool
 *   False.
 */
static bool never_passes(const struct state_machine *machine, void *context) {
  (void)machine;
  size_t *call_count = context;
  (*call_count)++;
  return false;
}

/**
 * Check a test that fails with the right table. It would "notice" every change.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_failing_test(void) {
  struct state_machine_transition room[4];
  size_t call_count = 0;
  const struct state_machine_trial trial = {.passes = never_passes, .context = &call_count};
  struct state_machine_finding finding = state_machine_try_changes(&change_lists[2].machine, &trial, room, sizeof(room));
  bool is_right = is_finding(&finding, STATE_MACHINE_TEST_FAILS, NULL) && call_count == 1;
  return unit_test_report(SUBJECT, "a test that never passes is told, and isn't called again", is_right);
}

/**
 * Pass only in the first call, whatever the table is: a test that leaves something behind.
 *
 * @param const struct state_machine *machine
 *   Not used.
 * @param void *context
 *   The number of the calls.
 *
 * @return bool
 *   True for the first call.
 */
static bool passes_once(const struct state_machine *machine, void *context) {
  (void)machine;
  size_t *call_count = context;
  (*call_count)++;
  return *call_count == 1;
}

/**
 * Check a test that fails in every call but the first one. It would "notice" every change, although
 * it never looks at the table.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_test_that_passes_once(void) {
  struct state_machine_transition room[4];
  size_t call_count = 0;
  const struct state_machine_trial trial = {.passes = passes_once, .context = &call_count};
  struct state_machine_finding finding = state_machine_try_changes(&change_lists[2].machine, &trial, room, sizeof(room));
  bool is_right = is_finding(&finding, STATE_MACHINE_TEST_FAILS, NULL) && call_count == 12;
  return unit_test_report(SUBJECT, "a test that passes only in its first call is told", is_right);
}

/**
 * A quiet change that the table doesn't have.
 */
struct strange_change {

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
};

/**
 * Changes that the table with two states and two events doesn't have.
 */
static const struct strange_change strange_changes[] = {
  {"a state above the last one", {2, 0, {0, 0}}},
  {"an event above the last one, with a change of the next state's first entry", {0, 2, {1, 1}}},
  {"a state whose place goes round to the first entry", {SIZE_MAX / 2 + 1, 0, {0, 0}}},
  {"what the entry says already", {0, 0, {1, 1}}},
  {"another action and another next state at once", {0, 0, {2, 0}}},
  {"an action above the last one", {0, 0, {3, 1}}},
  {"a next state above the last one", {0, 0, {1, 2}}},
  {"a missing entry with a next state", {0, 0, {0, 1}}},
  {"a missing entry where the event is refused on purpose", {0, 1, {0, 0}}},
  {"a refused event that goes to another state", {0, 1, {1, 1}}},
};

/**
 * Check a list whose second change is none of the table.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_strange_changes(void) {
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(strange_changes) / sizeof(strange_changes[0]); i++) {
    const struct state_machine_change quiet_changes[] = {{0, 0, {1, 0}}, strange_changes[i].change};
    struct state_machine_transition room[4];
    size_t call_count = 0;
    const struct state_machine_trial trial = {.passes = never_passes, .context = &call_count, .quiet_changes = quiet_changes, .quiet_count = 2};
    struct state_machine_finding finding = state_machine_try_changes(&change_lists[2].machine, &trial, room, sizeof(room));
    bool is_right = is_finding(&finding, STATE_MACHINE_CHANGE_NOT_QUIET, &quiet_changes[1]) && call_count == 0;
    failures += unit_test_report("a quiet change that the table doesn't have", strange_changes[i].name, is_right);
  }
  return failures;
}

/**
 * Check a table that is wrong itself: the test isn't called.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_wrong_table(void) {
  const struct state_machine_transition transitions[] = {{1, 1}, {1, 2}};
  const struct state_machine machine = {.first = transitions, .table_size = sizeof(transitions), .state_count = 2, .event_count = 1, .last_action = 1, .end_states = ends, .end_count = 1};
  struct state_machine_transition room[2];
  size_t call_count = 0;
  const struct state_machine_trial trial = {.passes = never_passes, .context = &call_count};
  struct state_machine_finding finding = state_machine_try_changes(&machine, &trial, room, sizeof(room));
  const struct state_machine_change wrong_entry = {1, 0, {1, 2}};
  bool is_right = is_finding(&finding, STATE_MACHINE_NEXT_STATE_OUTSIDE, &wrong_entry) && call_count == 0;
  return unit_test_report(SUBJECT, "a wrong entry comes before the test", is_right);
}

/**
 * Check a call that is refused: nothing is written, and the test isn't called.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const struct state_machine_trial *trial
 *   The trial. Its test counts its calls.
 * @param size_t room_size
 *   The bytes of the room.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_refusal(const struct state_machine *machine, const struct state_machine_trial *trial, size_t room_size, const char *name) {
  struct state_machine_transition room[MAX_ENTRY_COUNT];
  for (size_t i = 0; i < MAX_ENTRY_COUNT; i++) {
    room[i] = (struct state_machine_transition){99, 99};
  }
  struct state_machine_finding finding = state_machine_try_changes(machine, trial, room, room_size);
  size_t written_count = 0;
  for (size_t i = 0; i < MAX_ENTRY_COUNT; i++) {
    written_count += (room[i].action == 99 && room[i].next_state == 99) ? 0 : 1;
  }
  bool is_right = is_finding(&finding, STATE_MACHINE_BAD_ARGUMENT, NULL) && written_count == 0;
  return unit_test_report("state_machine_try_changes() refuses", name, is_right);
}

/**
 * Check every argument that is refused.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refusals(void) {
  const struct state_machine *machine = &change_lists[2].machine;
  size_t call_count = 0;
  const struct state_machine_trial trial = {.passes = never_passes, .context = &call_count};
  size_t table_size = 4 * sizeof(struct state_machine_transition);
  size_t failures = check_refusal(NULL, &trial, table_size, "no machine");
  struct state_machine without_ends = *machine;
  without_ends.end_count = 0;
  failures += check_refusal(&without_ends, &trial, table_size, "a machine without an end");
  failures += check_refusal(machine, &trial, table_size - 1, "a room that is one byte too small");
  struct state_machine larger = *machine;
  larger.state_count++;
  struct state_machine_finding finding = state_machine_try_changes(&larger, NULL, NULL, 0);
  bool is_told = is_finding(&finding, STATE_MACHINE_SIZE_WRONG, NULL);
  failures += unit_test_report(SUBJECT, "a wrong size comes before a missing trial", is_told);
  failures += check_refusal(machine, NULL, table_size, "no trial");
  const struct state_machine_trial without_test = {.passes = NULL, .context = &call_count};
  failures += check_refusal(machine, &without_test, table_size, "a trial without a test");
  const struct state_machine_trial without_list = {.passes = never_passes, .context = &call_count, .quiet_changes = NULL, .quiet_count = 1};
  failures += check_refusal(machine, &without_list, table_size, "a number of quiet changes without a list");
  finding = state_machine_try_changes(machine, &trial, NULL, table_size);
  bool is_right = is_finding(&finding, STATE_MACHINE_BAD_ARGUMENT, NULL);
  failures += unit_test_report("state_machine_try_changes() refuses", "no room", is_right);
  return failures + unit_test_report("state_machine_try_changes() refuses", "the test is never called", call_count == 0);
}

/**
 * Check a room that would be written over the trial, over the list of quiet changes, and over the
 * table.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_shared_rooms(void) {
  const struct state_machine *machine = &change_lists[0].machine;
  size_t call_count = 0;
  struct state_machine_trial trial = {.passes = never_passes, .context = &call_count};
  void *place = &trial.quiet_changes;
  struct state_machine_finding finding = state_machine_try_changes(machine, &trial, place, sizeof(struct state_machine_transition));
  bool is_right = is_finding(&finding, STATE_MACHINE_BAD_ARGUMENT, NULL) && trial.quiet_changes == NULL && trial.quiet_count == 0;
  size_t failures = unit_test_report(SUBJECT, "a room in the trial is refused", is_right);

  struct state_machine_change quiet_changes[] = {{0, 0, {0, 0}}, {0, 0, {0, 0}}};
  trial.quiet_changes = quiet_changes;
  trial.quiet_count = 2;
  finding = state_machine_try_changes(machine, &trial, &quiet_changes[1].transition, sizeof(struct state_machine_transition));
  is_right = is_finding(&finding, STATE_MACHINE_BAD_ARGUMENT, NULL);
  failures += unit_test_report(SUBJECT, "a room in the last quiet change is refused", is_right);

  trial = (struct state_machine_trial){.passes = never_passes, .context = &call_count};
  struct state_machine_transition entries[] = {{1, 0}};
  const struct state_machine in_room = {entries, sizeof(entries), 1, 1, 1, ends, 1};
  finding = state_machine_try_changes(&in_room, &trial, entries, sizeof(entries));
  is_right = is_finding(&finding, STATE_MACHINE_BAD_ARGUMENT, NULL) && entries[0].action == 1;
  failures += unit_test_report(SUBJECT, "a room that is the table is refused", is_right);
  return failures + unit_test_report(SUBJECT, "no test is called with a shared room", call_count == 0);
}

/**
 * Check a list of quiet changes whose bytes don't fit into a size_t. It goes on up to the end of
 * the memory, and the room lies in it.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_endless_list(void) {
  struct state_machine_change changes[3] = {{0, 0, {0, 0}}, {0, 0, {0, 0}}, {0, 0, {0, 0}}};
  size_t call_count = 0;
  size_t round_count = SIZE_MAX / sizeof(changes[0]) + 1;
  const struct state_machine_trial trial = {.passes = never_passes, .context = &call_count, .quiet_changes = changes, .quiet_count = round_count};
  struct state_machine_finding finding = state_machine_try_changes(&change_lists[0].machine, &trial, &changes[2].transition, sizeof(struct state_machine_transition));
  bool is_right = is_finding(&finding, STATE_MACHINE_BAD_ARGUMENT, NULL) && call_count == 0;
  return unit_test_report(SUBJECT, "a list whose size doesn't fit is refused", is_right);
}

/**
 * Check a room with one entry more than the table: the last one stays as it is. The table stays
 * too.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_larger_room(void) {
  struct state_machine_transition entries[4];
  memcpy(entries, square_table, sizeof(square_table));
  struct change_list list = change_lists[2];
  list.machine.first = entries;
  struct state_machine_transition room[5] = {[4] = {99, 99}};
  struct recorder recorder = {.list = &list, .unnoticed = SIZE_MAX};
  const struct state_machine_trial trial = {.passes = record_call, .context = &recorder};
  struct state_machine_finding finding = state_machine_try_changes(&list.machine, &trial, room, sizeof(room));
  bool is_right = is_finding(&finding, STATE_MACHINE_OK, NULL) && recorder.wrong_count == 0;
  size_t failures = unit_test_report(SUBJECT, "a room that is one entry too large keeps its last entry", is_right && room[4].action == 99 && room[4].next_state == 99);
  size_t changed_count = 0;
  for (size_t i = 0; i < 4; i++) {
    changed_count += is_same_entry(entries[i], square_table[i]) ? 0 : 1;
  }
  return failures + unit_test_report(SUBJECT, "the table is as it was", changed_count == 0);
}

/**
 * Run the checks of a program for its table, which forget one entry on purpose: nobody takes event
 * 1 in state 1.
 *
 * @param const struct state_machine *machine
 *   The machine, which may be changed.
 * @param void *context
 *   Not used.
 *
 * @return bool
 *   True when they pass.
 */
static bool passes_forgetful_checks(const struct state_machine *machine, void *context) {
  (void)context;
  const struct state_machine_change steps[] = {{0, 0, {1, 1}}, {0, 1, {STATE_MACHINE_REFUSED, 0}}, {1, 0, {2, 0}}};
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
 * Check that the changes find the entry which a program's checks forget.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_forgotten_entry(void) {
  const struct state_machine_transition transitions[2][2] = {{{1, 1}, REFUSED}, {{2, 0}, {3, 1}}};
  const struct state_machine machine = {.first = &transitions[0][0], .table_size = sizeof(transitions), .state_count = 2, .event_count = 2, .last_action = 3, .end_states = ends, .end_count = 1};
  struct state_machine_transition room[2][2];
  struct state_machine_trial trial = {.passes = passes_forgetful_checks};
  struct state_machine_finding finding = state_machine_try_changes(&machine, &trial, &room[0][0], sizeof(room));
  const struct state_machine_change first_change = {1, 1, {0, 0}};
  bool is_right = is_finding(&finding, STATE_MACHINE_CHANGE_UNNOTICED, &first_change);
  size_t failures = unit_test_report(SUBJECT, "the entry that the checks forget is told", is_right);

  // With all changes of this entry in the list, the others are noticed.
  const struct state_machine_change quiet_changes[] = {{1, 1, {0, 0}}, {1, 1, {1, 1}}, {1, 1, {2, 1}}, {1, 1, {3, 0}}};
  trial.quiet_changes = quiet_changes;
  trial.quiet_count = 4;
  finding = state_machine_try_changes(&machine, &trial, &room[0][0], sizeof(room));
  is_right = is_finding(&finding, STATE_MACHINE_OK, NULL);
  return failures + unit_test_report(SUBJECT, "no other entry is forgotten", is_right);
}

/** {@inheritdoc} */
size_t run_trial_unit_tests(void) {
  size_t failures = check_lists();
  failures += check_longer_list();
  failures += check_failing_test();
  failures += check_test_that_passes_once();
  failures += check_strange_changes();
  failures += check_wrong_table();
  failures += check_refusals();
  failures += check_shared_rooms();
  failures += check_endless_list();
  failures += check_larger_room();
  failures += check_forgotten_entry();
  return failures;
}
