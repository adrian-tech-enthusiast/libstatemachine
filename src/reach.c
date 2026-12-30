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
 * @file reach.c
 * @brief Find a state that events never reach from state 0, or one from which no events lead to
 *   an end. check.c asks it when each entry is right by itself.
 *
 * Both walks work with a mark for each state. On the way forwards, a mark says that events lead
 * from state 0 to this state, and on the way backwards, that events lead from it to an end. Each
 * round goes through all states, from 0 up, and marks what is one step further. A mark is never
 * taken away during a walk, so the walk ends with the first round that sets no new one.
 */

#include "reach.h"

/**
 * Mark the states that come next after one state.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param int state
 *   The state.
 * @param unsigned char *marks
 *   A byte for each state: 1 when it is marked, otherwise 0.
 *
 * @return int
 *   How many marks are new.
 */
static int mark_next_states(const struct state_machine *machine, int state, unsigned char *marks) {
  int new_count = 0;
  for (int event = 0; event < machine->event_count; event++) {
    const struct state_machine_transition *transition = state_machine_find(machine, state, event);
    if (transition != NULL && marks[transition->next_state] == 0) {
      marks[transition->next_state] = 1;
      new_count++;
    }
  }
  return new_count;
}

/**
 * Mark what comes next after each marked state.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param unsigned char *marks
 *   The marks.
 *
 * @return int
 *   How many marks are new.
 */
static int mark_one_step_forwards(const struct state_machine *machine, unsigned char *marks) {
  int new_count = 0;
  for (int state = 0; state < machine->state_count; state++) {
    if (marks[state] == 1) {
      new_count += mark_next_states(machine, state, marks);
    }
  }
  return new_count;
}

/**
 * Tell whether a marked state comes next after a state.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param int state
 *   The state.
 * @param const unsigned char *marks
 *   The marks.
 *
 * @return int
 *   1 when one does; otherwise 0.
 */
static int leads_to_marked_state(const struct state_machine *machine, int state, const unsigned char *marks) {
  for (int event = 0; event < machine->event_count; event++) {
    const struct state_machine_transition *transition = state_machine_find(machine, state, event);
    if (transition != NULL && marks[transition->next_state] == 1) {
      return 1;
    }
  }
  return 0;
}

/**
 * Mark each state that leads to a marked one.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param unsigned char *marks
 *   The marks.
 *
 * @return int
 *   How many marks are new.
 */
static int mark_one_step_backwards(const struct state_machine *machine, unsigned char *marks) {
  int new_count = 0;
  for (int state = 0; state < machine->state_count; state++) {
    if (marks[state] == 0 && leads_to_marked_state(machine, state, marks)) {
      marks[state] = 1;
      new_count++;
    }
  }
  return new_count;
}

/**
 * Find a state without a mark.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const unsigned char *marks
 *   The marks.
 *
 * @return int
 *   The first one, or STATE_MACHINE_NONE when all are marked.
 */
static int find_unmarked_state(const struct state_machine *machine, const unsigned char *marks) {
  for (int state = 0; state < machine->state_count; state++) {
    if (marks[state] == 0) {
      return state;
    }
  }
  return STATE_MACHINE_NONE;
}

/**
 * Take the mark away from each state.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param unsigned char *marks
 *   Room for a byte for each state. Each becomes 0.
 */
static void clear_marks(const struct state_machine *machine, unsigned char *marks) {
  for (int state = 0; state < machine->state_count; state++) {
    marks[state] = 0;
  }
}

/**
 * Find a state to which no events lead from state 0.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param unsigned char *marks
 *   Room for a byte for each state.
 *
 * @return int
 *   The first one, or STATE_MACHINE_NONE when all are reached.
 */
static int find_state_never_reached(const struct state_machine *machine, unsigned char *marks) {
  clear_marks(machine, marks);
  marks[0] = 1;
  int new_count = 0;
  do {
    new_count = mark_one_step_forwards(machine, marks);
  } while (new_count > 0);
  return find_unmarked_state(machine, marks);
}

/**
 * Find a state from which no events lead to an end.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries and ends are right.
 * @param unsigned char *marks
 *   Room for a byte for each state.
 *
 * @return int
 *   The first one, or STATE_MACHINE_NONE when each leads to an end.
 */
static int find_state_without_end(const struct state_machine *machine, unsigned char *marks) {
  clear_marks(machine, marks);
  for (int i = 0; i < machine->end_count; i++) {
    int end_state = machine->end_states[i];
    marks[end_state] = 1;
  }
  int new_count = 0;
  do {
    new_count = mark_one_step_backwards(machine, marks);
  } while (new_count > 0);
  return find_unmarked_state(machine, marks);
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_internal_find_state_problem(const struct state_machine *machine, unsigned char *marks) {
  struct state_machine_finding finding = {.problem = STATE_MACHINE_NO_PROBLEM, .state = STATE_MACHINE_NONE, .event = STATE_MACHINE_NONE};
  finding.state = find_state_never_reached(machine, marks);
  if (finding.state != STATE_MACHINE_NONE) {
    finding.problem = STATE_MACHINE_NEVER_REACHED;
    return finding;
  }
  finding.state = find_state_without_end(machine, marks);
  if (finding.state != STATE_MACHINE_NONE) {
    finding.problem = STATE_MACHINE_NO_WAY_TO_AN_END;
  }
  return finding;
}
