#include <limits.h>
#include <stddef.h>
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
   * @var int state.
   */
  int state;

  /**
   * Its event.
   *
   * @var int event.
   */
  int event;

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
 * @return int
 *   1 when they do; otherwise 0.
 */
static int is_same_entry(struct state_machine_transition first, struct state_machine_transition second) {
  return (first.action == second.action) && (first.next_state == second.next_state);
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
 * @return int
 *   1 when they do; otherwise 0.
 */
static int is_same_machine(struct state_machine first, struct state_machine second) {
  if (first.table != second.table) {
    return 0;
  }
  if (first.state_count != second.state_count) {
    return 0;
  }
  if (first.event_count != second.event_count) {
    return 0;
  }
  if (first.last_action != second.last_action) {
    return 0;
  }
  return 1;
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
 * @return int
 *   1 when they do; otherwise 0.
 */
static int is_same_change(struct state_machine_change first, struct state_machine_change second) {
  if (is_same_machine(first.machine, second.machine) == 0) {
    return 0;
  }
  if (first.state != second.state) {
    return 0;
  }
  if (first.event != second.event) {
    return 0;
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
 * @return int
 *   1 when they do; otherwise 0.
 */
static int is_same_room(const struct state_machine_transition *first, const struct state_machine_transition *second, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (is_same_entry(first[i], second[i]) == 0) {
      return 0;
    }
  }
  return 1;
}

/**
 * Check that is_same_machine() notices each field it compares, so a refusal that
 * writes one field is seen. It replaces a memcmp() of a whole struct, whose
 * padding bytes are never set.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_same_machines(void) {
  const struct state_machine_transition entries[] = {{1, 0}, {2, 1}};
  struct state_machine machine = {.table = entries, .state_count = 2, .event_count = 1, .last_action = 2};
  struct state_machine other = machine;
  int is_same = is_same_machine(machine, other);
  int failures = unit_test_report(CHANGE, (is_same != 0), "the same machine");
  other.table = NULL;
  is_same = is_same_machine(machine, other);
  failures += unit_test_report(CHANGE, (is_same == 0), "a machine with no table");
  other = machine;
  other.state_count = 3;
  is_same = is_same_machine(machine, other);
  failures += unit_test_report(CHANGE, (is_same == 0), "a machine with another state count");
  other = machine;
  other.event_count = 2;
  is_same = is_same_machine(machine, other);
  failures += unit_test_report(CHANGE, (is_same == 0), "a machine with another event count");
  other = machine;
  other.last_action = 3;
  is_same = is_same_machine(machine, other);
  return failures + unit_test_report(CHANGE, (is_same == 0), "a machine with another last action");
}

/**
 * Check that is_same_change() notices each field it compares, so a refusal that
 * writes one field is seen.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_same_changes(void) {
  const struct state_machine_transition entries[] = {{1, 0}, {2, 1}};
  struct state_machine machine = {.table = entries, .state_count = 2, .event_count = 1, .last_action = 2};
  struct state_machine_change change = {.machine = machine, .state = 0, .event = 0, .transition = {1, 0}};
  struct state_machine_change change_other = change;
  int is_same = is_same_change(change, change_other);
  int failures = unit_test_report(CHANGE, (is_same != 0), "the same change");
  change_other.machine.state_count = 3;
  is_same = is_same_change(change, change_other);
  failures += unit_test_report(CHANGE, (is_same == 0), "a change with another machine");
  change_other = change;
  change_other.state = 1;
  is_same = is_same_change(change, change_other);
  failures += unit_test_report(CHANGE, (is_same == 0), "a change with another state");
  change_other = change;
  change_other.event = 1;
  is_same = is_same_change(change, change_other);
  failures += unit_test_report(CHANGE, (is_same == 0), "a change with another event");
  change_other = change;
  change_other.transition.action = 2;
  is_same = is_same_change(change, change_other);
  return failures + unit_test_report(CHANGE, (is_same == 0), "a change with another transition");
}

/**
 * Check that is_same_room() notices a difference in each entry, so a refusal that
 * writes one entry is seen.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_same_rooms(void) {
  struct state_machine_transition room_first[] = {{1, 0}, {2, 1}};
  struct state_machine_transition room_second[] = {{1, 0}, {2, 1}};
  int is_same = is_same_room(room_first, room_second, 2);
  int failures = unit_test_report(CHANGE, (is_same != 0), "the same room");
  room_second[1].next_state = 0;
  is_same = is_same_room(room_first, room_second, 2);
  failures += unit_test_report(CHANGE, (is_same == 0), "a room with another last entry");
  room_second[1].next_state = 1;
  room_second[0].action = 9;
  is_same = is_same_room(room_first, room_second, 2);
  return failures + unit_test_report(CHANGE, (is_same == 0), "a room with another first entry");
}

/**
 * Make one change, and compare everything that it gives.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const struct state_machine_transition *transitions
 *   Its table, one row after another.
 * @param size_t number
 *   The number of the change.
 * @param const struct expected_change *expected
 *   What it should be.
 *
 * @return int
 *   1 when it is right; otherwise 0.
 */
static int is_right_change(const struct state_machine *machine, const struct state_machine_transition *transitions, size_t number, const struct expected_change *expected) {
  struct state_machine_transition room[MAX_ENTRY_COUNT + 1];
  memset(room, 99, sizeof(room));
  const struct state_machine_transition untouched = room[0];
  size_t entry_count = (size_t)(machine->state_count * machine->event_count);
  struct state_machine_change change;
  int status = state_machine_make_change(machine, number, room, entry_count, &change);
  if ((status != 0) || (change.state != expected->state) || (change.event != expected->event)) {
    return 0;
  }
  int is_right = is_same_entry(change.transition, expected->transition) && is_same_entry(room[entry_count], untouched);
  const struct state_machine changed = change.machine;
  is_right = (is_right != 0) && (changed.table == room) && (changed.state_count == machine->state_count);
  is_right = (is_right != 0) && (changed.event_count == machine->event_count) && (changed.last_action == machine->last_action);
  size_t changed_entry = (size_t)((expected->state * machine->event_count) + expected->event);
  for (size_t i = 0; i < entry_count; i++) {
    struct state_machine_transition expected_entry = (i == changed_entry) ? expected->transition : transitions[i];
    is_right = (is_right != 0) && is_same_entry(room[i], expected_entry);
  }
  return is_right;
}

/**
 * Check all changes of a table against a list that is written by hand.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const struct state_machine_transition *transitions
 *   Its table, one row after another.
 * @param const struct expected_change *list
 *   The list.
 * @param size_t list_count
 *   The number of changes in it.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_list(const struct state_machine *machine, const struct state_machine_transition *transitions, const struct expected_change *list, size_t list_count, const char *name) {
  size_t change_count = state_machine_count_changes(machine);
  int failures = unit_test_report(COUNT, (change_count == list_count), name);
  int is_right = 1;
  for (size_t i = 0; i < list_count; i++) {
    if (is_right_change(machine, transitions, i, &list[i]) == 0) {
      printf("The change %zu of the table is wrong.\n", i);
      is_right = 0;
    }
  }
  return failures + unit_test_report(CHANGE, is_right, name);
}

/**
 * Check the whole list of changes of four small tables.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_lists(void) {
  const struct state_machine_transition accepting[] = {{1, 0}};
  const struct state_machine smallest = {.table = &accepting, .state_count = 1, .event_count = 1, .last_action = 1};
  const struct expected_change missing[] = {{0, 0, {0, 0}}};
  int failures = check_list(&smallest, accepting, missing, 1, "one entry that accepts");

  const struct state_machine_transition refusing[] = {REFUSED};
  const struct state_machine closed = {.table = &refusing, .state_count = 1, .event_count = 1, .last_action = 2};
  const struct expected_change accepted[] = {{0, 0, {1, 0}}, {0, 0, {2, 0}}};
  failures += check_list(&closed, refusing, accepted, 2, "one entry that refuses");

  const struct state_machine_transition square[] = {{1, 1}, REFUSED, REFUSED, {2, 1}};
  const struct state_machine two_states = {.table = &square, .state_count = 2, .event_count = 2, .last_action = 2};
  const struct expected_change square_list[] = {
    {0, 0, {0, 0}}, {0, 0, {2, 1}}, {0, 0, {1, 0}},
    {0, 1, {1, 0}}, {0, 1, {2, 0}},
    {1, 0, {1, 1}}, {1, 0, {2, 1}},
    {1, 1, {0, 0}}, {1, 1, {1, 1}}, {1, 1, {2, 0}},
  };
  failures += check_list(&two_states, square, square_list, 10, "two states and two events");

  const struct state_machine_transition column[] = {{2, 1}, {1, 2}, {3, 0}};
  const struct state_machine three_states = {.table = &column, .state_count = 3, .event_count = 1, .last_action = 3};
  const struct expected_change column_list[] = {
    {0, 0, {0, 0}}, {0, 0, {1, 1}}, {0, 0, {3, 1}}, {0, 0, {2, 0}}, {0, 0, {2, 2}},
    {1, 0, {0, 0}}, {1, 0, {2, 2}}, {1, 0, {3, 2}}, {1, 0, {1, 0}}, {1, 0, {1, 1}},
    {2, 0, {0, 0}}, {2, 0, {1, 0}}, {2, 0, {2, 0}}, {2, 0, {3, 1}}, {2, 0, {3, 2}},
  };
  return failures + check_list(&three_states, column, column_list, 15, "three states and three actions");
}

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
  struct state_machine_transition room[MAX_ENTRY_COUNT];
  struct state_machine_transition room_before[MAX_ENTRY_COUNT];
  struct state_machine_change change;
  struct state_machine_change change_before;
  memset(room, 99, sizeof(room));
  memset(room_before, 99, sizeof(room_before));
  memset(&change, 99, sizeof(change));
  memset(&change_before, 99, sizeof(change_before));
  int status = state_machine_make_change(machine, number, room, room_count, &change);
  int is_room_untouched = is_same_room(room, room_before, MAX_ENTRY_COUNT);
  int is_change_untouched = is_same_change(change, change_before);
  int is_untouched = (is_room_untouched != 0) && (is_change_untouched != 0);
  return unit_test_report(CHANGE, (status == 1) && (is_untouched != 0), name);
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
  int failures = unit_test_report(COUNT, (change_count == 0), name);
  return failures + check_refusal(machine, 0, MAX_ENTRY_COUNT, name);
}

/**
 * Check every machine and every argument that is refused.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refusals(void) {
  struct state_machine_transition transitions[2][1] = {{{1, 1}}, {{1, 0}}};
  const struct state_machine right = {.table = &transitions, .state_count = 2, .event_count = 1, .last_action = 1};
  int failures = check_no_changes(NULL, "no machine");
  struct state_machine wrong = right;
  wrong.last_action = 0;
  failures += check_no_changes(&wrong, "no action");
  wrong.last_action = INT_MAX;
  wrong.state_count = INT_MAX;
  wrong.event_count = INT_MAX;
  failures += check_no_changes(&wrong, "more bytes than a size_t can hold");
  wrong.state_count = 1 << 30;
  wrong.event_count = 1 << 30;
  failures += check_no_changes(&wrong, "more changes than a size_t can hold");

  // Each entry has two changes: it is missing, or it goes to the other state.
  failures += check_refusal(&right, 4, MAX_ENTRY_COUNT, "the number behind the last change");
  failures += check_refusal(&right, 0, 1, "a room that is one entry too small");
  struct state_machine_transition room[2];
  int status = state_machine_make_change(&right, 0, room, 2, NULL);
  failures += unit_test_report(CHANGE, (status == 1), "no place for the change");
  struct state_machine_change change;
  status = state_machine_make_change(&right, 0, NULL, 2, &change);
  failures += unit_test_report(CHANGE, (status == 1), "no room");
  status = state_machine_make_change(&right, 0, &transitions[0][0], 2, &change);
  int is_untouched = (transitions[0][0].action == 1) && (transitions[0][0].next_state == 1);
  failures += unit_test_report(CHANGE, (status == 1) && (is_untouched != 0), "a room that is the table itself");

  transitions[1][0].action = STATE_MACHINE_MISSING;
  return failures + check_no_changes(&right, "a table with a missing entry");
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
  int failures = unit_test_report(COUNT, (change_count == (2 * (size_t)INT_MAX)), "the largest action");
  const struct expected_change last_action = {0, 0, {INT_MAX - 1, 0}};
  const struct expected_change last_change = {0, 1, {INT_MAX, 0}};
  int is_right = is_right_change(&machine, transitions, (size_t)INT_MAX - 1, &last_action);
  is_right = (is_right != 0) && is_right_change(&machine, transitions, (2 * (size_t)INT_MAX) - 1, &last_change);
  return failures + unit_test_report(CHANGE, is_right, "the largest action");
}

/**
 * The checks of a program for its table, which forget one entry on purpose: nobody
 * takes event 1 in state 1.
 *
 * @param const struct state_machine *machine
 *   The machine, which may be changed.
 *
 * @return int
 *   1 when they pass; otherwise 0.
 */
static int passes_forgetful_checks(const struct state_machine *machine) {
  // Each row is a state, an event, the action and the next state.
  const int steps[][4] = {{0, 0, 1, 1}, {0, 1, STATE_MACHINE_REFUSED, 0}, {1, 0, 2, 0}};
  for (size_t i = 0; i < (sizeof(steps) / sizeof(steps[0])); i++) {
    int state = steps[i][0];
    int action = state_machine_step(machine, &state, steps[i][1]);
    if ((action != steps[i][2]) || (state != steps[i][3])) {
      return 0;
    }
  }
  return 1;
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
  size_t passed_count = 0;
  int is_right = 1;
  for (size_t i = 0; i < change_count; i++) {
    struct state_machine_transition room[4];
    struct state_machine_change change;
    int status = state_machine_make_change(&machine, i, room, 4, &change);
    int has_passed = passes_forgetful_checks(&change.machine);
    int is_forgotten = (change.state == 1) && (change.event == 1);
    is_right = (is_right != 0) && (status == 0) && (has_passed == is_forgotten);
    passed_count += (has_passed != 0);
  }
  // It can be missing, have one of two other actions, or go to the other state.
  return unit_test_report(CHANGE, (is_right != 0) && (passed_count == 4), "exactly the changes of a forgotten entry pass");
}

/** {@inheritdoc} */
int run_change_unit_tests(void) {
  int failures = check_same_machines();
  failures += check_same_changes();
  failures += check_same_rooms();
  failures += check_lists();
  failures += check_refusals();
  failures += check_largest_action();
  failures += check_forgotten_entry();
  return failures;
}
