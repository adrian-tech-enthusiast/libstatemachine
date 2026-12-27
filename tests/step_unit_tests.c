/**
 * @file step_unit_tests.c
 * @brief The tests of the search and the step, with tables that are written by hand.
 */

#include <limits.h>
#include <stddef.h>
#include <test.h>
#include "../include/state_machine.h"
#include "step_unit_tests.h"

/**
 * The header a second time, on purpose: it may say nothing new then.
 */
#include "../include/state_machine.h"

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
  DOOR_STATE_COUNT
};

/**
 * What can happen to a door.
 */
enum door_event {
  DOOR_PUSH,
  DOOR_TURN_KEY,
  DOOR_EVENT_COUNT
};

/**
 * What the door does.
 */
enum door_action {
  DOOR_SWING = 1,
  DOOR_CLICK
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
  .table = &door_transitions,
  .state_count = DOOR_STATE_COUNT,
  .event_count = DOOR_EVENT_COUNT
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
   * @var int state.
   */
  int state;

  /**
   * The event.
   *
   * @var int event.
   */
  int event;

  /**
   * The action that it gives.
   *
   * @var int expected_action.
   */
  int expected_action;

  /**
   * The state after it.
   *
   * @var int expected_state.
   */
  int expected_state;
};

/**
 * Check one step, and that the search gives the same.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const struct step_case *step
 *   The step.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_step(const struct state_machine *machine, const struct step_case *step) {
  int state = step->state;
  int action = state_machine_step(machine, &state, step->event);
  int failures = unit_test_report(STEP, action == step->expected_action && state == step->expected_state, step->name);

  const struct state_machine_transition *transition = state_machine_find(machine, step->state, step->event);
  int is_right = (transition == NULL);
  if (step->expected_action > 0) {
    is_right = transition != NULL && transition->action == step->expected_action && transition->next_state == step->expected_state;
  }
  return failures + unit_test_report(FIND, is_right, step->name);
}

/**
 * Check every entry of the door, and every number around its table.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_door(void) {
  const struct step_case steps[] = {
    {"the first entry", DOOR_CLOSED, DOOR_PUSH, DOOR_SWING, DOOR_OPEN},
    {"the last entry of a row", DOOR_CLOSED, DOOR_TURN_KEY, DOOR_CLICK, DOOR_LOCKED},
    {"the first entry of the second row", DOOR_OPEN, DOOR_PUSH, DOOR_SWING, DOOR_CLOSED},
    {"an event that is refused on purpose", DOOR_OPEN, DOOR_TURN_KEY, STATE_MACHINE_REFUSED, DOOR_OPEN},
    {"an entry that nobody wrote", DOOR_LOCKED, DOOR_PUSH, STATE_MACHINE_REFUSED, DOOR_LOCKED},
    {"the last entry", DOOR_LOCKED, DOOR_TURN_KEY, DOOR_CLICK, DOOR_CLOSED},
    {"the state below the first one", -1, DOOR_PUSH, STATE_MACHINE_REFUSED, -1},
    {"the state above the last one", DOOR_STATE_COUNT, DOOR_PUSH, STATE_MACHINE_REFUSED, DOOR_STATE_COUNT},
    {"the smallest state", INT_MIN, DOOR_PUSH, STATE_MACHINE_REFUSED, INT_MIN},
    {"the largest state", INT_MAX, DOOR_PUSH, STATE_MACHINE_REFUSED, INT_MAX},
    {"the event below the first one", DOOR_OPEN, -1, STATE_MACHINE_REFUSED, DOOR_OPEN},
    {"the event above the last one", DOOR_CLOSED, DOOR_EVENT_COUNT, STATE_MACHINE_REFUSED, DOOR_CLOSED},
    {"the smallest event", DOOR_CLOSED, INT_MIN, STATE_MACHINE_REFUSED, DOOR_CLOSED},
    {"the largest event", DOOR_CLOSED, INT_MAX, STATE_MACHINE_REFUSED, DOOR_CLOSED},
  };
  int failures = 0;
  for (size_t i = 0; i < (sizeof(steps) / sizeof(steps[0])); i++) {
    failures += check_step(&door, &steps[i]);
  }
  return failures;
}

/**
 * Check a machine that is missing, whole or in part.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_parts(void) {
  const struct step_case step = {"no machine", DOOR_CLOSED, DOOR_PUSH, STATE_MACHINE_REFUSED, DOOR_CLOSED};
  int failures = check_step(NULL, &step);

  const struct state_machine without_table = {.table = NULL, .state_count = DOOR_STATE_COUNT, .event_count = DOOR_EVENT_COUNT};
  const struct step_case table_step = {"no table", DOOR_CLOSED, DOOR_PUSH, STATE_MACHINE_REFUSED, DOOR_CLOSED};
  failures += check_step(&without_table, &table_step);

  int action = state_machine_step(&door, NULL, DOOR_PUSH);
  return failures + unit_test_report(STEP, (action == STATE_MACHINE_REFUSED), "no state");
}

/**
 * Check a small table that lies inside a larger one, whose other entries all accept.
 * An answer from outside would be seen.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_small_tables(void) {
  struct state_machine_transition room[3][1] = {{{7, 0}}, {{5, 0}}, {{7, 0}}};
  struct state_machine small = {.table = &room[1], .state_count = 1, .event_count = 1};
  const struct step_case steps[] = {
    {"a table with one entry", 0, 0, 5, 0},
    {"the state below a table with one entry", -1, 0, STATE_MACHINE_REFUSED, -1},
    {"the state above a table with one entry", 1, 0, STATE_MACHINE_REFUSED, 1},
    {"the event below a table with one entry", 0, -1, STATE_MACHINE_REFUSED, 0},
    {"the event above a table with one entry", 0, 1, STATE_MACHINE_REFUSED, 0},
  };
  int failures = 0;
  for (size_t i = 0; i < (sizeof(steps) / sizeof(steps[0])); i++) {
    failures += check_step(&small, &steps[i]);
  }

  small.state_count = 0;
  const struct step_case stateless_step = {"a table without a state", 0, 0, STATE_MACHINE_REFUSED, 0};
  failures += check_step(&small, &stateless_step);
  small.state_count = 1;
  small.event_count = 0;
  const struct step_case eventless_step = {"a table without an event", 0, 0, STATE_MACHINE_REFUSED, 0};
  failures += check_step(&small, &eventless_step);
  small.state_count = -1;
  small.event_count = -1;
  const struct step_case negative_step = {"a table with a negative size", 0, 0, STATE_MACHINE_REFUSED, 0};
  return failures + check_step(&small, &negative_step);
}

/**
 * Check the numbers that an entry can hold.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_entries(void) {
  const struct state_machine_transition transitions[1][6] = {{{-7, 0}, {INT_MIN, 0}, {1, 0}, {INT_MAX, 0}, {2, 1}, {2, INT_MIN}}};
  const struct state_machine machine = {.table = &transitions, .state_count = 1, .event_count = 6};
  const struct step_case steps[] = {
    {"an action of -7", 0, 0, STATE_MACHINE_REFUSED, 0},
    {"the smallest action", 0, 1, STATE_MACHINE_REFUSED, 0},
    {"the action 1", 0, 2, 1, 0},
    {"the largest action", 0, 3, INT_MAX, 0},
    {"a next state above the table", 0, 4, 2, 1},
    {"a next state below the table", 0, 5, 2, INT_MIN},
    {"an event after a next state above the table", 1, 2, STATE_MACHINE_REFUSED, 1},
    {"an event after a next state below the table", INT_MIN, 2, STATE_MACHINE_REFUSED, INT_MIN},
  };
  int failures = 0;
  for (size_t i = 0; i < (sizeof(steps) / sizeof(steps[0])); i++) {
    failures += check_step(&machine, &steps[i]);
  }
  return failures;
}

/** {@inheritdoc} */
int run_step_unit_tests(void) {
  int failures = check_door();
  failures += check_missing_parts();
  failures += check_small_tables();
  failures += check_entries();
  return failures;
}
