#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <test.h>
#include "../include/state_machine.h"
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
 * A byte that no mark is.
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
   * @var int end_states[2].
   */
  int end_states[2];

  /**
   * Their number.
   *
   * @var int end_count.
   */
  int end_count;

  /**
   * What the check should find.
   *
   * @var struct state_machine_finding expected.
   */
  struct state_machine_finding expected;
};

/**
 * Compare two findings.
 *
 * @param struct state_machine_finding finding
 *   The one.
 * @param struct state_machine_finding expected
 *   The other.
 *
 * @return int
 *   1 when they are the same; otherwise 0.
 */
static int is_same_finding(struct state_machine_finding finding, struct state_machine_finding expected) {
  return (finding.problem == expected.problem) && (finding.state == expected.state) && (finding.event == expected.event);
}

/**
 * Check right tables, and one for each problem.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_problems(void) {
  static const struct check_case cases[] = {
    {"a right table", {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NO_PROBLEM, -1, -1}},
    {"a right table with two ends", {{{1, 1}, {1, 2}}, {REFUSED, REFUSED}, {REFUSED, REFUSED}}, {2, 1}, 2, {STATE_MACHINE_NO_PROBLEM, -1, -1}},
    {"a machine that runs for ever", {{{1, 2}, REFUSED}, {{1, 0}, REFUSED}, {{2, 1}, {2, 2}}}, {0, 0}, 1, {STATE_MACHINE_NO_PROBLEM, -1, -1}},
    {"a wrong next state that nothing reads", {{{1, 1}, {STATE_MACHINE_REFUSED, 9}}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NO_PROBLEM, -1, -1}},
    {"the first entry is missing", {{{0, 0}, {1, 1}}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_ENTRY_MISSING, 0, 0}},
    {"the last entry is missing", {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, {0, 2}}}, {2, 0}, 1, {STATE_MACHINE_ENTRY_MISSING, 2, 1}},
    {"an action above the last one", {{{1, 1}, REFUSED}, {{3, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_ACTION_OUTSIDE, 1, 0}},
    {"the largest action", {{{1, 1}, REFUSED}, {{2, 2}, {INT_MAX, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_ACTION_OUTSIDE, 1, 1}},
    {"an action of -2", {{{1, 1}, {-2, 0}}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_ACTION_OUTSIDE, 0, 1}},
    {"the smallest action", {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {{INT_MIN, 0}, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_ACTION_OUTSIDE, 2, 0}},
    {"a next state above the last one", {{{1, 1}, REFUSED}, {{2, 3}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NEXT_STATE_OUTSIDE, 1, 0}},
    {"a next state of -1", {{{1, 1}, REFUSED}, {{2, 2}, {1, -1}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NEXT_STATE_OUTSIDE, 1, 1}},
    {"a state that is never reached", {{{1, 2}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NEVER_REACHED, 1, -1}},
    {"an end that is never reached", {{{1, 1}, REFUSED}, {{2, 1}, {1, 0}}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NEVER_REACHED, 2, -1}},
    {"a state without a way to an end", {{{1, 1}, {1, 2}}, {{2, 1}, REFUSED}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NO_WAY_TO_AN_END, 1, -1}},
    {"an end that leads on to another state", {{{1, 0}, {1, 1}}, {{2, 2}, REFUSED}, {{1, 1}, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NO_PROBLEM, -1, -1}},
    {"a machine that can't get back to its start", {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {{1, 2}, REFUSED}}, {0, 0}, 1, {STATE_MACHINE_NO_WAY_TO_AN_END, 2, -1}},
    {"two wrong entries: the first one counts", {{{1, 1}, REFUSED}, {{2, 3}, {0, 0}}, {{3, 0}, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NEXT_STATE_OUTSIDE, 1, 0}},
    {"an entry comes before a state", {{{1, 2}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, {0, 0}}}, {2, 0}, 1, {STATE_MACHINE_ENTRY_MISSING, 2, 1}},
    {"never reached comes before no way to an end", {{{1, 1}, REFUSED}, {{2, 1}, REFUSED}, {REFUSED, REFUSED}}, {2, 0}, 1, {STATE_MACHINE_NEVER_REACHED, 2, -1}},
  };
  int failures = 0;
  for (size_t i = 0; i < (sizeof(cases) / sizeof(cases[0])); i++) {
    const struct state_machine machine = {.table = &cases[i].transitions, .state_count = STATE_COUNT, .event_count = EVENT_COUNT, .last_action = LAST_ACTION};
    unsigned char room[STATE_COUNT + 1] = {UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED};
    struct state_machine_finding finding = state_machine_check(&machine, cases[i].end_states, cases[i].end_count, room, STATE_COUNT);
    int is_right = is_same_finding(finding, cases[i].expected) && (room[STATE_COUNT] == UNTOUCHED);
    failures += unit_test_report(SUBJECT, is_right, cases[i].name);
  }
  return failures;
}

/**
 * Check a chain of states that goes against the order of the table, so that each
 * round over the table gets one state further.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_long_ways(void) {
  // 0 leads to 5, 5 to 4, and so on down to 1.
  const struct state_machine_transition falling[6][1] = {{{1, 5}}, {REFUSED}, {{1, 1}}, {{1, 2}}, {{1, 3}}, {{1, 4}}};
  struct state_machine machine = {.table = &falling, .state_count = 6, .event_count = 1, .last_action = 1};
  const struct state_machine_finding nothing = {STATE_MACHINE_NO_PROBLEM, -1, -1};
  unsigned char room[6];
  int end_state = 1;
  struct state_machine_finding finding = state_machine_check(&machine, &end_state, 1, room, sizeof(room));
  int is_right = is_same_finding(finding, nothing);
  int failures = unit_test_report(SUBJECT, is_right, "a long way against the order of the table");

  // 0 leads to 1, 1 to 2, and so on up to 5.
  const struct state_machine_transition rising[6][1] = {{{1, 1}}, {{1, 2}}, {{1, 3}}, {{1, 4}}, {{1, 5}}, {REFUSED}};
  machine.table = &rising;
  end_state = 5;
  finding = state_machine_check(&machine, &end_state, 1, room, sizeof(room));
  is_right = is_same_finding(finding, nothing);
  return failures + unit_test_report(SUBJECT, is_right, "a long way back against the order of the table");
}

/**
 * Check that a call with a wrong argument looks at nothing.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const int *end_states
 *   The ends.
 * @param int end_count
 *   Their number.
 * @param size_t room_size
 *   The size of the room.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_refusal(const struct state_machine *machine, const int *end_states, int end_count, size_t room_size, const char *name) {
  const struct state_machine_finding refusal = {STATE_MACHINE_NOT_CHECKED, -1, -1};
  unsigned char room[STATE_COUNT] = {UNTOUCHED, UNTOUCHED, UNTOUCHED};
  struct state_machine_finding finding = state_machine_check(machine, end_states, end_count, room, room_size);
  int is_untouched = (room[0] == UNTOUCHED) && (room[1] == UNTOUCHED) && (room[2] == UNTOUCHED);
  int is_right = is_same_finding(finding, refusal) && (is_untouched != 0);
  return unit_test_report(SUBJECT, is_right, name);
}

/**
 * Check every argument that is refused.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refusals(void) {
  static const struct state_machine_transition transitions[STATE_COUNT][EVENT_COUNT] = {{{1, 1}, REFUSED}, {{2, 2}, {1, 0}}, {REFUSED, REFUSED}};
  const struct state_machine right = {.table = &transitions, .state_count = STATE_COUNT, .event_count = EVENT_COUNT, .last_action = LAST_ACTION};
  const int ends[] = {2, -1, STATE_COUNT};
  int failures = check_refusal(NULL, ends, 1, STATE_COUNT, "no machine");
  struct state_machine wrong = right;
  wrong.table = NULL;
  failures += check_refusal(&wrong, ends, 1, STATE_COUNT, "no table");
  wrong = right;
  wrong.state_count = 0;
  failures += check_refusal(&wrong, ends, 1, STATE_COUNT, "no state");
  wrong = right;
  wrong.event_count = 0;
  failures += check_refusal(&wrong, ends, 1, STATE_COUNT, "no event");
  wrong = right;
  wrong.last_action = 0;
  failures += check_refusal(&wrong, ends, 1, STATE_COUNT, "no action");
  wrong = right;
  wrong.state_count = INT_MAX;
  wrong.event_count = INT_MAX;
  failures += check_refusal(&wrong, ends, 1, SIZE_MAX, "more bytes than a size_t can hold");

  failures += check_refusal(&right, NULL, 1, STATE_COUNT, "no list of ends");
  failures += check_refusal(&right, ends, 0, STATE_COUNT, "no end");
  failures += check_refusal(&right, &ends[1], 1, STATE_COUNT, "an end of -1");
  failures += check_refusal(&right, &ends[2], 1, STATE_COUNT, "an end above the last state");
  failures += check_refusal(&right, ends, 2, STATE_COUNT, "a wrong end behind a right one");
  failures += check_refusal(&right, ends, 1, STATE_COUNT - 1, "a room that is one byte too small");
  struct state_machine_finding finding = state_machine_check(&right, ends, 1, NULL, STATE_COUNT);
  return failures + unit_test_report(SUBJECT, (finding.problem == STATE_MACHINE_NOT_CHECKED), "no room");
}

/** {@inheritdoc} */
int run_check_unit_tests(void) {
  int failures = check_problems();
  failures += check_long_ways();
  failures += check_refusals();
  return failures;
}
