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
 * @file step_unit_tests.c
 * @brief The tests of the search and the step, with tables that are written by hand.
 */

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <test.h>
#include "../include/state_machine.h"
#include "step_unit_tests.h"

/**
 * What the checks of the search are about.
 */
#define FIND "state_machine_find()"

/**
 * What the checks of the step are about.
 */
#define STEP "state_machine_step()"

/**
 * The states of a door.
 */
enum door_state {
  DOOR_CLOSED,
  DOOR_OPEN,
  DOOR_LOCKED,
  DOOR_STATE_COUNT,
};

/**
 * What can happen to a door.
 */
enum door_event {
  DOOR_PUSH,
  DOOR_TURN_KEY,
  DOOR_EVENT_COUNT,
};

/**
 * What the door does.
 */
enum door_action {
  DOOR_SWING = 1,
  DOOR_CLICK,
};

/**
 * The door: it can't be locked while it is open, and nobody wrote what a push at
 * the locked one does.
 */
static const struct state_machine_transition door_transitions[DOOR_STATE_COUNT][DOOR_EVENT_COUNT] = {
  [DOOR_CLOSED] = {
    [DOOR_PUSH] = {DOOR_SWING, DOOR_OPEN},
    [DOOR_TURN_KEY] = {DOOR_CLICK, DOOR_LOCKED},
  },
  [DOOR_OPEN] = {
    [DOOR_PUSH] = {DOOR_SWING, DOOR_CLOSED},
    [DOOR_TURN_KEY] = {STATE_MACHINE_REFUSED, DOOR_LOCKED},
  },
  [DOOR_LOCKED] = {
    [DOOR_TURN_KEY] = {DOOR_CLICK, DOOR_CLOSED},
  },
};

/**
 * The machine of the door.
 */
static const struct state_machine door = {
  .first = &door_transitions[0][0],
  .table_size = sizeof(door_transitions),
  .state_count = DOOR_STATE_COUNT,
  .event_count = DOOR_EVENT_COUNT,
};

/**
 * A step, and what it should do.
 */
struct step_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The state before it.
   *
   * @var size_t state.
   */
  size_t state;

  /**
   * The event.
   *
   * @var size_t event.
   */
  size_t event;

  /**
   * The action that it gives.
   *
   * @var int expected_action.
   */
  int expected_action;

  /**
   * The state after it.
   *
   * @var size_t expected_state.
   */
  size_t expected_state;
};

/**
 * Check one step, and that the search gives the same.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const struct step_case *step
 *   The step.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_step(const struct state_machine *machine, const struct step_case *step) {
  size_t state = step->state;
  int action = state_machine_step(machine, step->event, &state);
  size_t failures = unit_test_report(STEP, step->name, action == step->expected_action && state == step->expected_state);

  const struct state_machine_transition *transition = state_machine_find(machine, step->state, step->event);
  bool is_right = (transition == NULL);
  if (step->expected_action > 0) {
    is_right = transition != NULL && transition->action == step->expected_action && transition->next_state == step->expected_state;
  }
  return failures + unit_test_report(FIND, step->name, is_right);
}

/**
 * Check several steps of one machine.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const struct step_case *steps
 *   The steps.
 * @param size_t step_count
 *   Their number.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_steps(const struct state_machine *machine, const struct step_case *steps, size_t step_count) {
  size_t failures = 0;
  for (size_t i = 0; i < step_count; i++) {
    failures += check_step(machine, &steps[i]);
  }
  return failures;
}

/**
 * A state so large that a size_t can't hold its place in the table: the product goes round to 0.
 */
#define ROUND_STATE (SIZE_MAX / DOOR_EVENT_COUNT + 1)

/**
 * Every entry of the door, and the numbers behind its table.
 */
static const struct step_case door_steps[] = {
  {"the first entry", DOOR_CLOSED, DOOR_PUSH, DOOR_SWING, DOOR_OPEN},
  {"the last entry of a row", DOOR_CLOSED, DOOR_TURN_KEY, DOOR_CLICK, DOOR_LOCKED},
  {"the first entry of the second row", DOOR_OPEN, DOOR_PUSH, DOOR_SWING, DOOR_CLOSED},
  {"an event that is refused on purpose", DOOR_OPEN, DOOR_TURN_KEY, STATE_MACHINE_REFUSED, DOOR_OPEN},
  {"an entry that nobody wrote", DOOR_LOCKED, DOOR_PUSH, STATE_MACHINE_REFUSED, DOOR_LOCKED},
  {"the last entry", DOOR_LOCKED, DOOR_TURN_KEY, DOOR_CLICK, DOOR_CLOSED},
  {"the state above the last one", DOOR_STATE_COUNT, DOOR_PUSH, STATE_MACHINE_REFUSED, DOOR_STATE_COUNT},
  {"the largest state", SIZE_MAX, DOOR_PUSH, STATE_MACHINE_REFUSED, SIZE_MAX},
  {"a state whose place goes round to the first entry", ROUND_STATE, DOOR_PUSH, STATE_MACHINE_REFUSED, ROUND_STATE},
  {"the event above the last one", DOOR_CLOSED, DOOR_EVENT_COUNT, STATE_MACHINE_REFUSED, DOOR_CLOSED},
  {"the largest event, whose place goes round to an earlier entry", DOOR_OPEN, SIZE_MAX, STATE_MACHINE_REFUSED, DOOR_OPEN},
};

/**
 * Check a machine that is missing, whole or in part.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_parts(void) {
  const struct step_case machine_step = {"no machine", DOOR_CLOSED, DOOR_PUSH, STATE_MACHINE_REFUSED, DOOR_CLOSED};
  size_t failures = check_step(NULL, &machine_step);

  const struct state_machine without_table = {.first = NULL, .table_size = sizeof(door_transitions), .state_count = DOOR_STATE_COUNT, .event_count = DOOR_EVENT_COUNT};
  const struct step_case table_step = {"no table", DOOR_CLOSED, DOOR_PUSH, STATE_MACHINE_REFUSED, DOOR_CLOSED};
  failures += check_step(&without_table, &table_step);

  int action = state_machine_step(&door, DOOR_PUSH, NULL);
  return failures + unit_test_report(STEP, "no state", action == STATE_MACHINE_REFUSED);
}

/**
 * Three entries that all accept. The small tables below are the one in the middle, so an
 * answer from outside of them would be seen.
 */
static const struct state_machine_transition accepting_entries[3][1] = {{{7, 0}}, {{5, 0}}, {{7, 0}}};

/**
 * The entry in the middle, and the numbers that lead to the entries beside it.
 */
static const struct step_case small_steps[] = {
  {"a table with one entry", 0, 0, 5, 0},
  {"the state above a table with one entry", 1, 0, STATE_MACHINE_REFUSED, 1},
  {"the largest state and a table with one entry", SIZE_MAX, 0, STATE_MACHINE_REFUSED, SIZE_MAX},
  {"the event above a table with one entry", 0, 1, STATE_MACHINE_REFUSED, 0},
  {"the largest event and a table with one entry", 0, SIZE_MAX, STATE_MACHINE_REFUSED, 0},
};

/**
 * Check a table with one entry.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_small_table(void) {
  const struct state_machine small = {.first = &accepting_entries[1][0], .table_size = sizeof(accepting_entries[1]), .state_count = 1, .event_count = 1};
  return check_steps(&small, small_steps, sizeof(small_steps) / sizeof(small_steps[0]));
}

/**
 * Check a table without an entry.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_empty_tables(void) {
  struct state_machine empty = {.first = &accepting_entries[1][0], .table_size = sizeof(accepting_entries[1]), .state_count = 0, .event_count = 1};
  const struct step_case stateless_step = {"a table without a state", 0, 0, STATE_MACHINE_REFUSED, 0};
  size_t failures = check_step(&empty, &stateless_step);
  empty.state_count = 1;
  empty.event_count = 0;
  const struct step_case eventless_step = {"a table without an event", 0, 0, STATE_MACHINE_REFUSED, 0};
  failures += check_step(&empty, &eventless_step);
  empty.state_count = 0;
  const struct step_case empty_step = {"a table without both", 0, 0, STATE_MACHINE_REFUSED, 0};
  return failures + check_step(&empty, &empty_step);
}

/**
 * Check a machine whose counts say more than its table has. The entries behind the table would
 * accept.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_wrong_counts(void) {
  struct state_machine machine = {.first = &accepting_entries[0][0], .table_size = 2 * sizeof(accepting_entries[0]), .state_count = 3, .event_count = 1};
  const struct step_case last_step = {"the last entry of the size, with a state too many", 1, 0, 5, 0};
  size_t failures = check_step(&machine, &last_step);
  const struct step_case state_step = {"a state behind the size", 2, 0, STATE_MACHINE_REFUSED, 2};
  failures += check_step(&machine, &state_step);
  machine.state_count = 1;
  machine.event_count = 3;
  const struct step_case event_step = {"an event behind the size", 0, 2, STATE_MACHINE_REFUSED, 0};
  failures += check_step(&machine, &event_step);

  // An entry of which one byte is missing isn't read.
  machine.table_size--;
  const struct step_case part_step = {"an entry that the size cuts off", 0, 1, STATE_MACHINE_REFUSED, 0};
  failures += check_step(&machine, &part_step);
  machine.table_size = 0;
  const struct step_case sizeless_step = {"a size that nobody set", 0, 0, STATE_MACHINE_REFUSED, 0};
  return failures + check_step(&machine, &sizeless_step);
}

/**
 * The numbers that an entry can hold.
 */
static const struct state_machine_transition number_entries[1][6] = {{{-7, 0}, {INT_MIN, 0}, {1, 0}, {INT_MAX, 0}, {2, 1}, {2, SIZE_MAX}}};

/**
 * A step for each of them.
 */
static const struct step_case number_steps[] = {
  {"an action of -7", 0, 0, STATE_MACHINE_REFUSED, 0},
  {"the smallest action", 0, 1, STATE_MACHINE_REFUSED, 0},
  {"the action 1", 0, 2, 1, 0},
  {"the largest action", 0, 3, INT_MAX, 0},
  {"a next state above the table", 0, 4, 2, 1},
  {"the largest next state", 0, 5, 2, SIZE_MAX},
  {"an event after a next state above the table", 1, 2, STATE_MACHINE_REFUSED, 1},
  {"an event after the largest next state", SIZE_MAX, 2, STATE_MACHINE_REFUSED, SIZE_MAX},
};

/**
 * Check the numbers that an entry can hold.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_numbers(void) {
  const struct state_machine machine = {.first = &number_entries[0][0], .table_size = sizeof(number_entries), .state_count = 1, .event_count = 6};
  return check_steps(&machine, number_steps, sizeof(number_steps) / sizeof(number_steps[0]));
}

/** {@inheritdoc} */
size_t run_step_unit_tests(void) {
  size_t failures = check_steps(&door, door_steps, sizeof(door_steps) / sizeof(door_steps[0]));
  failures += check_missing_parts();
  failures += check_small_table();
  failures += check_empty_tables();
  failures += check_wrong_counts();
  failures += check_numbers();
  return failures;
}
