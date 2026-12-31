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
 * @brief A finite-state machine as a table: a state and an event say what to do, and which state
 *   comes next.
 *
 * The program writes the table and does what each action says. The library finds the entry, and
 * knows the states, the events and the actions as numbers only.
 *
 * - What the table doesn't allow is refused. C fills an entry that the initializer of a table
 *   leaves out with zeros, and zeros refuse.
 * - A machine holds no state. The state is a variable of the program. So a machine can be const,
 *   and many runs and threads can share it.
 * - Nothing is allocated, and nothing is printed.
 * - Every function here is static inline, so a program that only steps doesn't link the library.
 * - state_machine_check.h tests a table itself. Your tests need it, and your program doesn't.
 *
 * The program numbers its states and events from 0, and its actions from 1, best with an enum for
 * each.
 *
 * @see https://doi.org/10.1002/j.1538-7305.1955.tb03788.x George H. Mealy, "A Method for
 *   Synthesizing Sequential Circuits", 1955: the state and the event together give the output,
 *   which is the action here, and the next state.
 */

#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stddef.h>

/**
 * The action of an entry that the table doesn't have, which refuses the event.
 *
 * It is 0, so C gives it to each entry that the initializer of a table leaves out, and to every
 * entry of a table with static storage that has no initializer. Other memory holds anything at
 * first: a program that fills its table there sets the memory to 0 before.
 */
#define STATE_MACHINE_MISSING 0

/**
 * The action of an event that is refused on purpose.
 */
#define STATE_MACHINE_REFUSED (-1)

/**
 * An entry of the table: what a state does with an event.
 */
struct state_machine_transition {

  /**
   * An action of the program, from 1. With STATE_MACHINE_MISSING, STATE_MACHINE_REFUSED or any
   * other number below 1, the event is refused.
   *
   * @var int action.
   */
  int action;

  /**
   * The state that comes next. Nothing reads it when the event is refused.
   *
   * @var size_t next_state.
   */
  size_t next_state;
};

/**
 * A machine: a table and its size. A program that only steps needs the first four fields, and the
 * last three are for state_machine_check.h.
 */
struct state_machine {

  /**
   * The first entry of the table: &transitions[0][0] for an array
   * struct state_machine_transition transitions[STATE_COUNT][EVENT_COUNT].
   *
   * @var const struct state_machine_transition *first.
   */
  const struct state_machine_transition *first;

  /**
   * The size of the whole table in bytes: sizeof(transitions). Nothing behind it is read, whatever
   * the two counts say.
   *
   * @var size_t table_size.
   */
  size_t table_size;

  /**
   * The number of states. They are 0 to state_count - 1, and a machine starts in state 0.
   *
   * @var size_t state_count.
   */
  size_t state_count;

  /**
   * The number of events. They are 0 to event_count - 1.
   *
   * @var size_t event_count.
   */
  size_t event_count;

  /**
   * The largest action. They are 1 to last_action.
   *
   * The library can't know that this number is too large: two tables can share the actions of one
   * enum. state_machine_try_changes() then tries actions that no entry can have.
   *
   * @var int last_action.
   */
  int last_action;

  /**
   * The states in which a run may end. A machine that runs for ever names state 0: the check then
   * says whether it can always get back to its start.
   *
   * @var const size_t *end_states.
   */
  const size_t *end_states;

  /**
   * How many there are: from 1 to state_count.
   *
   * @var size_t end_count.
   */
  size_t end_count;
};

/**
 * Find what a state does with an event. The state comes first, in the order of the table:
 * transitions[state][event]. Both are a size_t, so no compiler tells when they are swapped.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param size_t state
 *   The state.
 * @param size_t event
 *   The event.
 *
 * @return const struct state_machine_transition*
 *   The entry of the table. NULL when it refuses the event, when the state or the event is outside
 *   of the table, or when there is no machine or no table.
 */
static inline const struct state_machine_transition* state_machine_find(const struct state_machine *machine, size_t state, size_t event) {
  if (machine == NULL || machine->first == NULL) {
    return NULL;
  }
  if (state >= machine->state_count || event >= machine->event_count) {
    return NULL;
  }

  // The two counts can be wrong, and the size of the table isn't.
  size_t position = (state * machine->event_count) + event;
  if (position >= machine->table_size / sizeof(struct state_machine_transition)) {
    return NULL;
  }

  // C lets no pointer to an entry go on from one row into the next. The bytes of the whole table
  // can be counted through, so the place is found with them.
  const unsigned char *bytes = (const unsigned char*)machine->first;
  const void *place = bytes + (position * sizeof(struct state_machine_transition));
  const struct state_machine_transition *transition = place;
  return (transition->action < 1) ? NULL : transition;
}

/**
 * Take an event: go to the next state, and tell what to do.
 *
 * The next state is taken from the table as it is. When it is outside of the table, every later
 * event is refused, and nothing outside is read. But a program that uses the state as an index of
 * its own array would read outside of that one. So check your table once, in your tests.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param size_t event
 *   The event.
 * @param size_t *state
 *   The state, which becomes the next one. It stays when the event is refused.
 *
 * @return int
 *   The action, from 1; or STATE_MACHINE_REFUSED when state_machine_find() gives NULL, or the state
 *   is NULL.
 */
static inline int state_machine_step(const struct state_machine *machine, size_t event, size_t *state) {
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

#endif // STATE_MACHINE_H
