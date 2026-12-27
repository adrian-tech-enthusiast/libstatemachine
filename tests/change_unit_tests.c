/**
 * @file change_unit_tests.c
 * @brief The tests of the changes, with lists that are written by hand, and with wrong arguments.
 */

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
 * @return int
 *   1 when they do; otherwise 0.
 */
static int is_same_change(struct state_machine_change first, struct state_machine_change second) {
  if (!is_same_machine(first.machine, second.machine)) {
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
    if (!is_same_entry(first[i], second[i])) {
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
  failures += unit_test_report(CHANGE, is_same == 0, "a machine with another last action");
  other = machine;
  other.end_states = &other.end_count;
  is_same = is_same_machine(machine, other);
  failures += unit_test_report(CHANGE, is_same == 0, "a machine with other ends");
  other = machine;
  other.end_count = 1;
  is_same = is_same_machine(machine, other);
  return failures + unit_test_report(CHANGE, is_same == 0, "a machine with another number of ends");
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
  struct state_machine_transition entries[MAX_ENTRY_COUNT + 1];
  memset(entries, 99, sizeof(entries));
  const struct state_machine_transition untouched = entries[0];
  size_t entry_count = (size_t)(machine->state_count * machine->event_count);
  struct state_machine_change change;
  const struct state_machine_room room = {.entries = entries, .entry_count = entry_count};
  int status = state_machine_make_change(machine, number, &room, &change);
  if (status != 0 || change.state != expected->state || change.event != expected->event) {
    return 0;
  }
  int is_right = is_same_entry(change.transition, expected->transition) && is_same_entry(entries[entry_count], untouched);
  struct state_machine expected_machine = *machine;
  expected_machine.table = entries;
  is_right = is_right != 0 && is_same_machine(change.machine, expected_machine);
  size_t changed_entry = (size_t)((expected->state * machine->event_count) + expected->event);
  for (size_t i = 0; i < entry_count; i++) {
    struct state_machine_transition expected_entry = (i == changed_entry) ? expected->transition : transitions[i];
    is_right = is_right != 0 && is_same_entry(entries[i], expected_entry);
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
    if (!is_right_change(machine, transitions, i, &list[i])) {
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
  int end_state = 1;
  const struct state_machine two_states = {.table = &square, .state_count = 2, .event_count = 2, .last_action = 2, .end_states = &end_state, .end_count = 1};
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
  struct state_machine_transition entries[MAX_ENTRY_COUNT];
  struct state_machine_transition entries_before[MAX_ENTRY_COUNT];
  struct state_machine_change change;
  struct state_machine_change change_before;
  memset(entries, 99, sizeof(entries));
  memset(entries_before, 99, sizeof(entries_before));
  memset(&change, 99, sizeof(change));
  memset(&change_before, 99, sizeof(change_before));
  const struct state_machine_room room = {.entries = entries, .entry_count = room_count};
  int status = state_machine_make_change(machine, number, &room, &change);
  int is_room_untouched = is_same_room(entries, entries_before, MAX_ENTRY_COUNT);
  int is_change_untouched = is_same_change(change, change_before);
  int is_untouched = is_room_untouched != 0 && is_change_untouched != 0;
  return unit_test_report(CHANGE, status == 1 && is_untouched != 0, name);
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
  struct state_machine_transition entries[2];
  const struct state_machine_room room = {.entries = entries, .entry_count = 2};
  int status = state_machine_make_change(&right, 0, &room, NULL);
  failures += unit_test_report(CHANGE, status == 1, "no place for the change");
  struct state_machine_change change;
  status = state_machine_make_change(&right, 0, NULL, &change);
  failures += unit_test_report(CHANGE, status == 1, "no room");
  const struct state_machine_room without_entries = {.entries = NULL, .entry_count = 2};
  status = state_machine_make_change(&right, 0, &without_entries, &change);
  failures += unit_test_report(CHANGE, status == 1, "a room without entries");

  transitions[1][0].action = STATE_MACHINE_MISSING;
  return failures + check_no_changes(&right, "a table with a missing entry");
}

/**
 * How many entries the table below has.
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
 * @return int
 *   1 when a room that shares a byte with the table is refused, any other one is
 *   taken, and the table is as it was; otherwise 0.
 */
static int is_room_right(size_t start) {
  const struct state_machine_transition square[SQUARE_COUNT] = {{1, 1}, REFUSED, REFUSED, {2, 1}};
  struct state_machine_transition block[(3 * SQUARE_COUNT) + 2] = {{0, 0}};
  memcpy(&block[SQUARE_START], square, sizeof(square));
  const struct state_machine machine = {.table = &block[SQUARE_START], .state_count = 2, .event_count = 2, .last_action = 2};
  unsigned char *bytes = (unsigned char *)block;
  void *place = &bytes[start];
  const struct state_machine_room room = {.entries = place, .entry_count = SQUARE_COUNT};
  struct state_machine_change change;
  int status = state_machine_make_change(&machine, 0, &room, &change);
  size_t table_start = SQUARE_START * sizeof(square[0]);
  int is_apart = start + sizeof(square) <= table_start || start >= table_start + sizeof(square);
  int expected_status = (is_apart != 0) ? 0 : 1;
  return status == expected_status && is_same_room(&block[SQUARE_START], square, SQUARE_COUNT);
}

/**
 * Check a room at each place around the table: before it, over its first entry, over
 * all of it, over its last one and behind it. An int has 4 bytes, so a room can also
 * begin in the middle of an entry.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_shared_rooms(void) {
  int wrong_count = 0;
  size_t last_start = (2 * SQUARE_COUNT + 2) * sizeof(struct state_machine_transition);
  for (size_t start = 0; start <= last_start; start += sizeof(int)) {
    if (!is_room_right(start)) {
      wrong_count++;
    }
  }
  return unit_test_report(CHANGE, wrong_count == 0, "a room is refused exactly when it shares memory with the table");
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
  int status = state_machine_make_change(&machine, 0, &room, place);
  int failures = unit_test_report(CHANGE, status == 1 && row[0].action == 1, "a change in the table is refused");
  place = entries;
  status = state_machine_make_change(&machine, 0, &room, place);
  failures += unit_test_report(CHANGE, status == 1 && entries[0].action == 99, "a change in the room is refused");
  return failures;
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
  int first_status = state_machine_make_change(&machine, 0, &first_room, &change);
  const struct state_machine *changed = &change.machine;
  int second_status = state_machine_make_change(changed, 0, &second_room, &change);
  int is_right = first_status == 0 && second_status == 1 && changed->table == entries[0];
  return unit_test_report(CHANGE, is_right, "a change over the machine itself is refused");
}

/**
 * Check that a wrong number of ends changes nothing here, because only the check reads
 * the ends.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_wrong_ends(void) {
  const struct state_machine_transition accepting[] = {{1, 0}};
  const struct expected_change missing[] = {{0, 0, {0, 0}}};
  int end_state = 0;
  struct state_machine machine = {.table = &accepting, .state_count = 1, .event_count = 1, .last_action = 1, .end_states = &end_state, .end_count = -1};
  int failures = check_list(&machine, accepting, missing, 1, "a machine with -1 ends");
  machine.end_states = NULL;
  machine.end_count = 1;
  return failures + check_list(&machine, accepting, missing, 1, "a machine with an end, but no list of them");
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
  int status = state_machine_make_change(&machine, 0, &room, &change);
  int failures = unit_test_report(CHANGE, status == 1 && entries[0].action == 0, "a room over the list of ends is refused");
  machine.end_count = 0;
  status = state_machine_make_change(&machine, 0, &room, &change);
  return failures + unit_test_report(CHANGE, status == 0, "a list without an end is in nobody's way");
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
  is_right = is_right != 0 && is_right_change(&machine, transitions, (2 * (size_t)INT_MAX) - 1, &last_change);
  return failures + unit_test_report(CHANGE, is_right, "the largest action");
}

/**
 * Run the checks of a program for its table, which forget one entry on purpose: nobody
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
    if (action != steps[i][2] || state != steps[i][3]) {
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
    struct state_machine_transition entries[4];
    const struct state_machine_room room = {.entries = entries, .entry_count = 4};
    struct state_machine_change change;
    int status = state_machine_make_change(&machine, i, &room, &change);
    int has_passed = passes_forgetful_checks(&change.machine);
    int is_forgotten = change.state == 1 && change.event == 1;
    is_right = is_right != 0 && status == 0 && has_passed == is_forgotten;
    passed_count += (has_passed != 0);
  }
  // It can be missing, have one of two other actions, or go to the other state.
  return unit_test_report(CHANGE, is_right != 0 && passed_count == 4, "exactly the changes of a forgotten entry pass");
}

/** {@inheritdoc} */
int run_change_unit_tests(void) {
  int failures = check_same_machines();
  failures += check_same_changes();
  failures += check_same_rooms();
  failures += check_lists();
  failures += check_refusals();
  failures += check_shared_rooms();
  failures += check_shared_changes();
  failures += check_change_of_change();
  failures += check_room_over_ends();
  failures += check_wrong_ends();
  failures += check_largest_action();
  failures += check_forgotten_entry();
  return failures;
}
