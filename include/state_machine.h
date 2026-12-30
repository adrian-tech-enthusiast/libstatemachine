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
 * @file state_machine.h
 * @brief A finite-state machine as a table: a state and an event say what to do,
 *   and which state comes next.
 *
 * The program writes the table and does what each action says. The library finds
 * the entry, and knows the states, the events and the actions as numbers only.
 *
 * - **What the table doesn't allow is refused.** C fills an entry that the initializer
 *   of a table leaves out with zeros, and zeros refuse.
 * - **A machine holds no state.** The state is a variable of the program. So a
 *   machine can be const, and many runs and threads can share it.
 * - **Nothing is allocated, and nothing is printed.**
 * - **A table can be tested itself.** state_machine_check() finds what is wrong with
 *   it, and state_machine_make_change() makes copies with one wrong entry each: a
 *   test that notices none of them doesn't look at that entry.
 *
 * The program numbers its states and events from 0, and its actions from 1, best
 * with an enum for each.
 *
 * @see https://doi.org/10.1002/j.1538-7305.1955.tb03788.x George H. Mealy, "A Method
 *   for Synthesizing Sequential Circuits", 1955: the state and the event together
 *   give the output, which is the action here, and the next state.
 */

#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stddef.h>

/**
 * The action of an entry that the table doesn't have, which refuses the event.
 *
 * It is 0, so C gives it to each entry that the initializer of a table leaves out, and to
 * every entry of a table with static storage that has no initializer. Other memory holds
 * anything at first: a program that fills its table there sets the memory to 0 before.
 */
#define STATE_MACHINE_MISSING 0

/**
 * The action of an event that is refused on purpose.
 */
#define STATE_MACHINE_REFUSED (-1)

/**
 * What a finding has in place of a state or an event when there is none.
 */
#define STATE_MACHINE_NONE (-1)

/**
 * An entry of the table: what a state does with an event.
 */
struct state_machine_transition {

  /**
   * An action of the program, from 1. With STATE_MACHINE_MISSING,
   * STATE_MACHINE_REFUSED or any other number below 1, the event is refused.
   *
   * @var int action.
   */
  int action;

  /**
   * The state that comes next. Nothing reads it when the event is refused.
   *
   * @var int next_state.
   */
  int next_state;
};

/**
 * A machine: a table and its size.
 */
struct state_machine {

  /**
   * The address of the whole table: &transitions for an array
   * struct state_machine_transition transitions[STATE_COUNT][EVENT_COUNT].
   *
   * The compiler takes any other address too, and then the machine reads what is
   * there.
   *
   * @var const void *table.
   */
  const void *table;

  /**
   * The number of states. They are 0 to state_count - 1, and a machine starts in
   * state 0.
   *
   * @var int state_count.
   */
  int state_count;

  /**
   * The number of events. They are 0 to event_count - 1.
   *
   * @var int event_count.
   */
  int event_count;

  /**
   * The largest action. They are 1 to last_action. Only the check and the changes
   * read it. A program that only steps can leave it out, and then it is 0: those
   * refuse the machine, as they do with every count below 1.
   *
   * The library can't know that this number is too large: two tables can share the
   * actions of one enum. The changes then try actions that no entry can have.
   *
   * @var int last_action.
   */
  int last_action;

  /**
   * The states in which a run may end. A machine that runs for ever names state 0:
   * the check then says whether it can always get back to its start.
   *
   * Only the check reads them, and it refuses a machine without one. A program that
   * only steps can leave them out.
   *
   * @var const int *end_states.
   */
  const int *end_states;

  /**
   * How many there are.
   *
   * @var int end_count.
   */
  int end_count;
};

/**
 * What can be wrong with a table.
 */
enum state_machine_problem {

  /**
   * Nothing.
   */
  STATE_MACHINE_NO_PROBLEM = 0,

  /**
   * An argument is wrong, so nothing was looked at. state_machine_check() names each cause.
   */
  STATE_MACHINE_NOT_CHECKED = 1,

  /**
   * Nobody wrote the entry: its action is STATE_MACHINE_MISSING.
   */
  STATE_MACHINE_ENTRY_MISSING = 2,

  /**
   * The action is above last_action, or a number below 0 that isn't
   * STATE_MACHINE_REFUSED.
   */
  STATE_MACHINE_ACTION_OUTSIDE = 3,

  /**
   * The next state isn't one of the table.
   */
  STATE_MACHINE_NEXT_STATE_OUTSIDE = 4,

  /**
   * No events lead from state 0 to this state.
   */
  STATE_MACHINE_NEVER_REACHED = 5,

  /**
   * No events lead from this state to an end.
   */
  STATE_MACHINE_NO_WAY_TO_AN_END = 6,
};

/**
 * The first problem of a table, and where it is.
 */
struct state_machine_finding {

  /**
   * The problem.
   *
   * @var enum state_machine_problem problem.
   */
  enum state_machine_problem problem;

  /**
   * The state it is about, or STATE_MACHINE_NONE.
   *
   * @var int state.
   */
  int state;

  /**
   * The event it is about, or STATE_MACHINE_NONE, also when the whole state is meant.
   *
   * @var int event.
   */
  int event;
};

/**
 * Room for the copy of a table.
 */
struct state_machine_room {

  /**
   * The entries. A copy goes into the first state_count * event_count of them, and the
   * others stay as they are.
   *
   * @var struct state_machine_transition *entries.
   */
  struct state_machine_transition *entries;

  /**
   * How many there are.
   *
   * @var size_t entry_count.
   */
  size_t entry_count;
};

/**
 * A copy of a machine with one entry changed.
 */
struct state_machine_change {

  /**
   * The machine. Its table is in the room that the caller gave.
   *
   * @var struct state_machine machine.
   */
  struct state_machine machine;

  /**
   * The state of the entry that is changed.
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
   * What the entry says now.
   *
   * @var struct state_machine_transition transition.
   */
  struct state_machine_transition transition;
};

/**
 * Find what a state does with an event. The state comes first, in the order of the
 * table: transitions[state][event]. Both are an int, so no compiler tells when they are
 * swapped.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param int state
 *   The state.
 * @param int event
 *   The event.
 *
 * @return const struct state_machine_transition*
 *   The entry of the table. NULL when it refuses the event, when the state or the
 *   event is outside of the table, or when there is no machine or no table.
 */
static inline const struct state_machine_transition* state_machine_find(const struct state_machine *machine, int state, int event) {
  if (machine == NULL || machine->table == NULL) {
    return NULL;
  }
  if (state < 0 || state >= machine->state_count) {
    return NULL;
  }
  if (event < 0 || event >= machine->event_count) {
    return NULL;
  }

  // C lets no pointer to an entry go on from one row into the next. The bytes of
  // the whole table can be counted through, so the place is found with them.
  size_t position = ((size_t)state * (size_t)machine->event_count) + (size_t)event;
  const unsigned char *bytes = machine->table;
  const void *place = bytes + (position * sizeof(struct state_machine_transition));
  const struct state_machine_transition *transition = place;
  if (transition->action < 1) {
    return NULL;
  }
  return transition;
}

/**
 * Take an event: go to the next state, and tell what to do.
 *
 * The next state is taken from the table as it is. When it is outside of the table,
 * every later event is refused, and nothing outside is read. But a program that uses
 * the state as an index of its own array would read outside of that one. So check
 * your table once, in your tests.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param int *state
 *   The state, which becomes the next one. It stays when the event is refused.
 * @param int event
 *   The event.
 *
 * @return int
 *   The action, from 1; or STATE_MACHINE_REFUSED when state_machine_find() gives
 *   NULL, or the state is NULL.
 */
static inline int state_machine_step(const struct state_machine *machine, int *state, int event) {
  if (state == NULL) {
    return STATE_MACHINE_REFUSED;
  }
  const struct state_machine_transition *transition = state_machine_find(machine, *state, event);
  if (transition == NULL) {
    return STATE_MACHINE_REFUSED;
  }
  *state = transition->next_state;
  return transition->action;
}

/**
 * Check a table: every entry, whether state 0 leads to each state, and whether each
 * state leads to an end. It is for a program's tests, and stops at the first problem.
 *
 * The entries come first, state by state and event by event, and in each of them the
 * action before the next state. Then come the states that are never reached, and then
 * those without a way to an end.
 *
 * @param const struct state_machine *machine
 *   The machine, with its last_action and its end_states.
 * @param unsigned char *marks
 *   Room for one mark per state, which the function writes to.
 * @param size_t mark_count
 *   How many marks fit, at least state_count. The function uses only the first
 *   state_count of them.
 *
 * @return struct state_machine_finding
 *   The first problem, or STATE_MACHINE_NO_PROBLEM. STATE_MACHINE_NOT_CHECKED when a
 *   pointer is NULL, a number of the machine is below 1, a size_t can't hold the bytes
 *   of the table, an end is outside of the table, there are too few marks, or the marks
 *   that it uses share memory with the machine, its table or its ends.
 */
struct state_machine_finding state_machine_check(const struct state_machine *machine, unsigned char *marks, size_t mark_count);

/**
 * Count the changes that can be made to a table, one at a time.
 *
 * - An entry that accepts can be missing, have each other action, or go to each
 *   other state.
 * - An event that is refused on purpose can have each action, and the state stays the
 *   same. It isn't made a missing one, because both refuse.
 *
 * @param const struct state_machine *machine
 *   The machine.
 *
 * @return size_t
 *   The number of changes. 0 when the machine is NULL or has no table, one of its three
 *   counts for states, events and actions is below 1, an entry is wrong, or a size_t
 *   can't hold what the table needs.
 *
 *   A right table has at least one change, so 0 always means that the machine was
 *   refused. Look at it before a loop over the changes: a loop that never runs tests
 *   nothing, and passes.
 */
size_t state_machine_count_changes(const struct state_machine *machine);

/**
 * Copy a machine, and make one of the changes to its table. The machine itself stays
 * as it is.
 *
 * @see https://doi.org/10.1109/C-M.1978.218136 DeMillo, Lipton and Sayward, "Hints on
 *   Test Data Selection: Help for the Practicing Programmer", 1978: mutation testing.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param size_t number
 *   The number of the change, from 0. It has to be below what
 *   state_machine_count_changes() gives.
 * @param const struct state_machine_room *room
 *   Room for the copy of the table. The changed machine is valid until the room is
 *   used again.
 * @param struct state_machine_change *change
 *   Receives the machine, and which entry is changed.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the number is too large, the room is too
 *   small, or the table has no changes. Also 1 when the call would destroy something: when
 *   the copy or the change shares memory with the machine, its table, its ends, the struct
 *   of the room or the other one. The entries of the room behind the copy may lie anywhere.
 *   After a 1 nothing is written.
 */
int state_machine_make_change(const struct state_machine *machine, size_t number, const struct state_machine_room *room, struct state_machine_change *change);

#endif // STATE_MACHINE_H
