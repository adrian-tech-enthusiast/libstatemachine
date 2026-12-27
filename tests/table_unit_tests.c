/**
 * @file table_unit_tests.c
 * @brief The tests of the functions that read a table as it is written.
 */

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <test.h>
#include "../src/table.h"
#include "table_unit_tests.h"

/**
 * What the checks of the size are about.
 */
#define USABLE "state_machine_internal_table_is_usable()"

/**
 * A table with one state and two events.
 */
static const struct state_machine_transition transitions[1][2] = {{{1, 0}, {STATE_MACHINE_REFUSED, 0}}};

/**
 * Check one size.
 *
 * @param int state_count
 *   The number of states.
 * @param int event_count
 *   The number of events.
 * @param int last_action
 *   The largest action.
 * @param int expected
 *   1 when a table can have this size; otherwise 0.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_size(int state_count, int event_count, int last_action, int expected, const char *name) {
  // Only the numbers are read, so the table needn't be as large as they say.
  const struct state_machine machine = {.table = &transitions, .state_count = state_count, .event_count = event_count, .last_action = last_action};
  int is_usable = state_machine_internal_table_is_usable(&machine);
  return unit_test_report(USABLE, is_usable == expected, name);
}

/**
 * Check the smallest and the largest sizes.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_sizes(void) {
  int failures = check_size(1, 1, 1, 1, "1 state, 1 event and 1 action");
  failures += check_size(0, 1, 1, 0, "0 states");
  failures += check_size(1, 0, 1, 0, "0 events");
  failures += check_size(1, 1, 0, 0, "0 actions");
  failures += check_size(-1, 1, 1, 0, "-1 states");
  failures += check_size(1, -1, 1, 0, "-1 events");
  failures += check_size(1, 1, -1, 0, "-1 actions");

  // So many events that the most states are a number that an int can hold.
  int event_count = (SIZE_MAX > UINT32_MAX) ? INT_MAX : (1 << 20);
  size_t most_states = SIZE_MAX / sizeof(struct state_machine_transition) / (size_t)event_count;
  failures += check_size((int)most_states, event_count, 1, 1, "as many bytes as a size_t can hold");
  failures += check_size((int)most_states + 1, event_count, 1, 0, "one state more than that");
  return failures;
}

/**
 * Check what is said about a table without a problem.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_right_entries(void) {
  const struct state_machine machine = {.table = &transitions, .state_count = 1, .event_count = 2, .last_action = 1};
  struct state_machine_finding finding = state_machine_internal_table_find_problem(&machine);
  int is_right = finding.problem == STATE_MACHINE_NO_PROBLEM && finding.state == -1 && finding.event == -1;
  return unit_test_report("state_machine_internal_table_find_problem()", is_right, "right entries have no problem and no place");
}

/**
 * Check a machine without a list of ends, but with a large number of them: a list that
 * isn't there has no byte, so it doesn't begin at the address 0 either.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_missing_list(void) {
  const struct state_machine machine = {&transitions, 1, 2, 1, NULL, INT_MAX};
  int is_shared = state_machine_internal_shares_memory(&machine, NULL, 1);
  return unit_test_report("state_machine_internal_shares_memory()", is_shared == 0, "a list of ends that isn't there has no byte");
}

/** {@inheritdoc} */
int run_table_unit_tests(void) {
  int failures = check_sizes();
  failures += check_right_entries();
  failures += check_missing_list();
  return failures;
}
