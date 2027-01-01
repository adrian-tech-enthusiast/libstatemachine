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
 * @file check_unit_tests.c
 * @brief The tests of the check, with a table for each problem, and with wrong arguments.
 */

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <test.h>
#include "../include/state_machine_check.h"
#include "check_unit_tests.h"

/**
 * What the checks are about.
 */
#define SUBJECT "state_machine_check()"

/**
 * An event that a state of the tables below refuses on purpose.
 */
#define REFUSED {STATE_MACHINE_REFUSED, 0}

/**
 * The states of each table.
 */
#define STATE_COUNT 3

/**
 * The events of each table.
 */
#define EVENT_COUNT 2

/**
 * The largest action of each table.
 */
#define LAST_ACTION 2

/**
 * The entries of each table.
 */
#define ENTRY_COUNT (STATE_COUNT * EVENT_COUNT)

/**
 * A number that the check never writes.
 */
#define UNTOUCHED 170

/**
 * A table, and what is wrong with it.
 */
struct check_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The table.
   *
   * @var struct state_machine_transition transitions[STATE_COUNT][EVENT_COUNT].
   */
  struct state_machine_transition transitions[STATE_COUNT][EVENT_COUNT];

  /**
   * The ends.
   *
   * @var size_t end_states[2].
   */
  size_t end_states[2];

  /**
   * Their number.
   *
   * @var size_t end_count.
   */
  size_t end_count;

  /**
   * What the check should answer.
   *
   * @var enum state_machine_status status.
   */
  enum state_machine_status status;

  /**
   * The state that it should name.
   *
   * @var size_t state.
   */
  size_t state;

  /**
   * The event that it should name.
   *
   * @var size_t event.
   */
  size_t event;
};

/**
 * Compare a finding with what it should be. Its entry is the one of the table at its place, and
 * none when it names no event.
 *
 * @param const struct state_machine_finding *finding
 *   The finding.
 * @param const struct check_case *test
 *   The table, and what is wrong with it.
 *
 * @return bool
 *   True when each field is right.
 */
static bool is_expected_finding(const struct state_machine_finding *finding, const struct check_case *test) {
  struct state_machine_transition entry = {STATE_MACHINE_MISSING, STATE_MACHINE_NONE};
  if (test->event != STATE_MACHINE_NONE) {
    entry = test->transitions[test->state][test->event];
  }
  bool is_same_place = finding->state == test->state && finding->event == test->event;
  bool is_same_entry = finding->transition.action == entry.action && finding->transition.next_state == entry.next_state;
  return finding->status == test->status && is_same_place && is_same_entry;
}

/**
 * Tell whether a finding names no place and no entry.
 *
 * @param const struct state_machine_finding *finding
 *   The finding.
 * @param enum state_machine_status status
 *   What it should answer.
 *
 * @return bool
 *   True when each field is right.
 */
static bool is_finding_without_place(const struct state_machine_finding *finding, enum state_machine_status status) {
  bool has_no_place = finding->state == STATE_MACHINE_NONE && finding->event == STATE_MACHINE_NONE;
  bool has_no_entry = finding->transition.action == STATE_MACHINE_MISSING && finding->transition.next_state == STATE_MACHINE_NONE;
  return finding->status == status && has_no_place && has_no_entry;
}

/**
 * Right tables, and one for each problem.
 */
static const struct check_case problem_cases[] = {
  {"a right table", {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_OK, STATE_MACHINE_NONE, STATE_MACHINE_NONE},
  {"a right table with two ends", {{{1, 1}, {1, 2}}, {REFUSED, REFUSED}, {REFUSED, REFUSED}}, {2, 1}, 2, STATE_MACHINE_OK, STATE_MACHINE_NONE, STATE_MACHINE_NONE},
  {"a machine that runs for ever", {{{1, 2}, REFUSED}, {{1, 0}, REFUSED}, {{2, 1}, {2, 2}}}, {0, 0}, 1, STATE_MACHINE_OK, STATE_MACHINE_NONE, STATE_MACHINE_NONE},
  {"a wrong next state that nothing reads", {{{1, 1}, {STATE_MACHINE_REFUSED, 9}}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_OK, STATE_MACHINE_NONE, STATE_MACHINE_NONE},
  {"the first entry is missing", {{{0, 0}, {1, 1}}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_ENTRY_MISSING, 0, 0},
  {"the last entry is missing", {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, {0, 2}}}, {2, 0}, 1, STATE_MACHINE_ENTRY_MISSING, 2, 1},
  {"an action above the last one", {{{1, 1}, REFUSED}, {{3, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_ACTION_OUTSIDE, 1, 0},
  {"the largest action", {{{1, 1}, REFUSED}, {{2, 2}, {INT_MAX, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_ACTION_OUTSIDE, 1, 1},
  {"an action of -2", {{{1, 1}, {-2, 0}}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_ACTION_OUTSIDE, 0, 1},
  {"the smallest action", {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {{INT_MIN, 0}, REFUSED}}, {2, 0}, 1, STATE_MACHINE_ACTION_OUTSIDE, 2, 0},
  {"a next state above the last one", {{{1, 1}, REFUSED}, {{2, 3}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_NEXT_STATE_OUTSIDE, 1, 0},
  {"the largest next state", {{{1, 1}, REFUSED}, {{2, 2}, {1, SIZE_MAX}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_NEXT_STATE_OUTSIDE, 1, 1},
  {"a state that is never reached", {{{1, 2}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_NEVER_REACHED, 1, STATE_MACHINE_NONE},
  {"an end that is never reached", {{{1, 1}, REFUSED}, {{2, 1}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_NEVER_REACHED, 2, STATE_MACHINE_NONE},
  {"a state without a way to an end", {{{1, 1}, {1, 2}}, {{2, 1}, REFUSED}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_NO_WAY_TO_AN_END, 1, STATE_MACHINE_NONE},
  {"an end that leads on to another state", {{{1, 0}, {1, 1}}, {{2, 2}, REFUSED}, {{1, 1}, REFUSED}}, {2, 0}, 1, STATE_MACHINE_OK, STATE_MACHINE_NONE, STATE_MACHINE_NONE},
  {"a machine that can't get back to its start", {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {{1, 2}, REFUSED}}, {0, 0}, 1, STATE_MACHINE_NO_WAY_TO_AN_END, 2, STATE_MACHINE_NONE},
  {"a wrong action comes before a wrong next state", {{{1, 1}, REFUSED}, {{3, 3}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_ACTION_OUTSIDE, 1, 0},
  {"two wrong entries: the first one counts", {{{1, 1}, REFUSED}, {{2, 3}, {0, 0}}, {{3, 0}, REFUSED}}, {2, 0}, 1, STATE_MACHINE_NEXT_STATE_OUTSIDE, 1, 0},
  {"an entry comes before a state", {{{1, 2}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, {0, 0}}}, {2, 0}, 1, STATE_MACHINE_ENTRY_MISSING, 2, 1},
  {"never reached comes before no way to an end", {{{1, 1}, REFUSED}, {{2, 1}, REFUSED}, {REFUSED, REFUSED}}, {2, 0}, 1, STATE_MACHINE_NEVER_REACHED, 2, STATE_MACHINE_NONE},
};

/**
 * Check one table.
 *
 * @param const struct check_case *test
 *   The table, and what is wrong with it.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_problem(const struct check_case *test) {
  const struct state_machine machine = {
    .first = &test->transitions[0][0],
    .table_size = sizeof(test->transitions),
    .state_count = STATE_COUNT,
    .event_count = EVENT_COUNT,
    .last_action = LAST_ACTION,
    .end_states = test->end_states,
    .end_count = test->end_count,
  };
  struct state_machine_transition room[ENTRY_COUNT + 1] = {[ENTRY_COUNT] = {UNTOUCHED, UNTOUCHED}};
  struct state_machine_finding finding = state_machine_check(&machine, room, sizeof(room));
  bool is_untouched = room[ENTRY_COUNT].action == UNTOUCHED && room[ENTRY_COUNT].next_state == UNTOUCHED;
  bool is_right = is_expected_finding(&finding, test) && is_untouched;
  return unit_test_report(SUBJECT, test->name, is_right);
}

/**
 * Check every table of the list above.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_problems(void) {
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(problem_cases) / sizeof(problem_cases[0]); i++) {
    failures += check_problem(&problem_cases[i]);
  }
  return failures;
}

/**
 * Check a chain of states that goes against the order of the table, so that each
 * round over the table gets one state further.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_long_ways(void) {
  // 0 leads to 5, 5 to 4, and so on down to 1.
  const struct state_machine_transition falling[6][1] = {{{1, 5}}, {REFUSED}, {{1, 1}}, {{1, 2}}, {{1, 3}}, {{1, 4}}};
  size_t end_state = 1;
  struct state_machine machine = {.first = &falling[0][0], .table_size = sizeof(falling), .state_count = 6, .event_count = 1, .last_action = 1, .end_states = &end_state, .end_count = 1};
  struct state_machine_transition room[6];
  struct state_machine_finding finding = state_machine_check(&machine, room, sizeof(room));
  bool is_right = is_finding_without_place(&finding, STATE_MACHINE_OK);
  size_t failures = unit_test_report(SUBJECT, "a long way against the order of the table", is_right);

  // 0 leads to 1, 1 to 2, and so on up to 5.
  const struct state_machine_transition rising[6][1] = {{{1, 1}}, {{1, 2}}, {{1, 3}}, {{1, 4}}, {{1, 5}}, {REFUSED}};
  machine.first = &rising[0][0];
  end_state = 5;
  finding = state_machine_check(&machine, room, sizeof(room));
  is_right = is_finding_without_place(&finding, STATE_MACHINE_OK);
  return failures + unit_test_report(SUBJECT, "a long way back against the order of the table", is_right);
}

/**
 * Check that a call with a wrong argument looks at nothing.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param size_t room_size
 *   The bytes of the room.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_refusal(const struct state_machine *machine, size_t room_size, const char *name) {
  struct state_machine_transition room[ENTRY_COUNT];
  for (size_t i = 0; i < ENTRY_COUNT; i++) {
    room[i] = (struct state_machine_transition){UNTOUCHED, UNTOUCHED};
  }
  struct state_machine_finding finding = state_machine_check(machine, room, room_size);
  size_t written_count = 0;
  for (size_t i = 0; i < ENTRY_COUNT; i++) {
    written_count += (room[i].action == UNTOUCHED && room[i].next_state == UNTOUCHED) ? 0 : 1;
  }
  bool is_right = is_finding_without_place(&finding, STATE_MACHINE_BAD_ARGUMENT) && written_count == 0;
  return unit_test_report(SUBJECT, name, is_right);
}

/**
 * A right table, for the calls with one wrong argument.
 */
static const struct state_machine_transition right_transitions[STATE_COUNT][EVENT_COUNT] = {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}};

/**
 * A right end, the largest number, and the state above the last one.
 */
static const size_t ends[] = {2, SIZE_MAX, STATE_COUNT};

/**
 * A right end, once more than there are states.
 */
static const size_t repeated_ends[STATE_COUNT + 1] = {2, 2, 2, 2};

/**
 * The machine that is right.
 */
static const struct state_machine right_machine = {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, ends, 1};

/**
 * A machine that is refused.
 */
struct refusal_case {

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
   * The bytes of the room.
   *
   * @var size_t room_size.
   */
  size_t room_size;
};

/**
 * The machine above, each time with one wrong part, or with too small a room.
 */
static const struct refusal_case refusal_cases[] = {
  {"no table", {NULL, sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, ends, 1}, sizeof(right_transitions)},
  {"no state", {&right_transitions[0][0], sizeof(right_transitions), 0, EVENT_COUNT, LAST_ACTION, ends, 1}, sizeof(right_transitions)},
  {"no event", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, 0, LAST_ACTION, ends, 1}, sizeof(right_transitions)},
  {"no action", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, 0, ends, 1}, sizeof(right_transitions)},
  {"no list of ends", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, NULL, 1}, sizeof(right_transitions)},
  {"no end", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, ends, 0}, sizeof(right_transitions)},
  {"more ends than states", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, repeated_ends, STATE_COUNT + 1}, sizeof(right_transitions)},
  {"a wrong end behind a right one", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, ends, 2}, sizeof(right_transitions)},
  {"the largest end", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, &ends[1], 1}, sizeof(right_transitions)},
  {"an end above the last state", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, &ends[2], 1}, sizeof(right_transitions)},
  {"a room that is one byte too small", {&right_transitions[0][0], sizeof(right_transitions), STATE_COUNT, EVENT_COUNT, LAST_ACTION, ends, 1}, sizeof(right_transitions) - 1},
};

/**
 * Check every argument that is refused.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refusals(void) {
  size_t failures = check_refusal(NULL, sizeof(right_transitions), "no machine");
  for (size_t i = 0; i < sizeof(refusal_cases) / sizeof(refusal_cases[0]); i++) {
    const struct refusal_case *test = &refusal_cases[i];
    failures += check_refusal(&test->machine, test->room_size, test->name);
  }
  struct state_machine_finding finding = state_machine_check(&right_machine, NULL, sizeof(right_transitions));
  return failures + unit_test_report(SUBJECT, "no room", finding.status == STATE_MACHINE_BAD_ARGUMENT);
}

/**
 * Check a room at one place.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param void *place
 *   Where the room begins. It is as large as the table.
 * @param enum state_machine_status expected
 *   What the check should answer.
 * @param const char *name
 *   The name of the check.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_room_at(const struct state_machine *machine, void *place, enum state_machine_status expected, const char *name) {
  struct state_machine_finding finding = state_machine_check(machine, place, sizeof(right_transitions));
  return unit_test_report(SUBJECT, name, finding.status == expected);
}

/**
 * Tell whether two tables have the same entries. A struct is compared field by field, never with
 * memcmp(): the bytes between its fields are never set.
 *
 * @param const struct state_machine_transition *first
 *   The one.
 * @param const struct state_machine_transition *second
 *   The other.
 *
 * @return bool
 *   True when they have.
 */
static bool is_same_table(const struct state_machine_transition *first, const struct state_machine_transition *second) {
  for (size_t i = 0; i < ENTRY_COUNT; i++) {
    if (first[i].action != second[i].action || first[i].next_state != second[i].next_state) {
      return false;
    }
  }
  return true;
}

/**
 * Check rooms around the table, and rooms that would be written into it.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_rooms_around_table(void) {
  // The table lies in the middle, with as many entries on each side.
  struct state_machine_transition entries[3 * ENTRY_COUNT];
  struct state_machine_transition *table = &entries[ENTRY_COUNT];
  memcpy(table, right_transitions, sizeof(right_transitions));
  struct state_machine machine = right_machine;
  machine.first = table;
  size_t failures = check_room_at(&machine, entries, STATE_MACHINE_OK, "a room right before the table");
  failures += check_room_at(&machine, &entries[2 * ENTRY_COUNT], STATE_MACHINE_OK, "a room right behind the table");
  failures += check_room_at(&machine, &entries[1], STATE_MACHINE_BAD_ARGUMENT, "a room that ends in the first entry of the table");
  failures += check_room_at(&machine, &entries[2 * ENTRY_COUNT - 1], STATE_MACHINE_BAD_ARGUMENT, "a room that begins in the last entry of the table");

  // The entries before the table are used, and the others are the table itself.
  struct state_machine_finding finding = state_machine_check(&machine, entries, sizeof(entries));
  failures += unit_test_report(SUBJECT, "a room whose unused end is the table", finding.status == STATE_MACHINE_OK);
  bool is_same = is_same_table(table, &right_transitions[0][0]);
  return failures + unit_test_report(SUBJECT, "the table is as it was", is_same);
}

/**
 * Check rooms that would be written into the machine or its ends.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_rooms_in_machine(void) {
  struct state_machine machine = right_machine;
  size_t failures = check_room_at(&machine, &machine, STATE_MACHINE_BAD_ARGUMENT, "a room in the machine itself");
  failures += check_room_at(&machine, &machine.end_count, STATE_MACHINE_BAD_ARGUMENT, "a room in the last field of the machine");

  // The room would destroy the second end before it is read.
  size_t two_ends[] = {2, 2};
  machine.end_states = two_ends;
  machine.end_count = 2;
  return failures + check_room_at(&machine, &two_ends[1], STATE_MACHINE_BAD_ARGUMENT, "a room in the list of ends");
}

/**
 * Check a table whose size is wrong. It is told before the ends and the room are looked at.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_wrong_size(void) {
  struct state_machine machine = right_machine;
  machine.table_size--;
  machine.end_count = 0;
  struct state_machine_finding finding = state_machine_check(&machine, NULL, 0);
  bool is_right = is_finding_without_place(&finding, STATE_MACHINE_SIZE_WRONG);
  return unit_test_report(SUBJECT, "a wrong size comes before a wrong end and a missing room", is_right);
}

/**
 * Check two right tables whose counts are swapped. The size is the same, and the next states tell.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_swapped_counts(void) {
  // Two states and three events, read as three states: no next state is the largest of them.
  size_t first_state = 0;
  const struct state_machine_transition wide[2][3] = {{{1, 1}, {1, 0}, REFUSED}, {{1, 0}, {2, 1}, {2, 0}}};
  struct state_machine_transition room[6];
  struct state_machine machine = {.first = &wide[0][0], .table_size = sizeof(wide), .state_count = 2, .event_count = 3, .last_action = 2, .end_states = &first_state, .end_count = 1};
  struct state_machine_finding finding = state_machine_check(&machine, room, sizeof(room));
  bool was_right = (finding.status == STATE_MACHINE_OK);
  machine.state_count = 3;
  machine.event_count = 2;
  finding = state_machine_check(&machine, room, sizeof(room));
  bool is_told = finding.status == STATE_MACHINE_NEVER_REACHED && finding.state == 2;
  size_t failures = unit_test_report(SUBJECT, "swapped counts of a table with more events than states", was_right && is_told);

  // Three states and two events, read as two states: the largest state is somebody's next one.
  const struct state_machine_transition tall[3][2] = {{{1, 1}, {1, 0}}, {{1, 2}, REFUSED}, {{1, 0}, {2, 1}}};
  machine.first = &tall[0][0];
  finding = state_machine_check(&machine, room, sizeof(room));
  was_right = (finding.status == STATE_MACHINE_OK);
  machine.state_count = 2;
  machine.event_count = 3;
  finding = state_machine_check(&machine, room, sizeof(room));
  is_told = finding.status == STATE_MACHINE_NEXT_STATE_OUTSIDE && finding.transition.next_state == 2;
  return failures + unit_test_report(SUBJECT, "swapped counts of a table with more states than events", was_right && is_told);
}

/** {@inheritdoc} */
size_t run_check_unit_tests(void) {
  size_t failures = check_problems();
  failures += check_long_ways();
  failures += check_refusals();
  failures += check_rooms_around_table();
  failures += check_rooms_in_machine();
  failures += check_wrong_size();
  failures += check_swapped_counts();
  return failures;
}
