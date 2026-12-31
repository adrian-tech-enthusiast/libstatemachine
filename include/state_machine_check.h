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
 * @file state_machine_check.h
 * @brief Test a table itself: whether it is right, and whether your tests would notice a wrong
 *   entry.
 *
 * It is for the tests of a program. state_machine_try_changes() does both in one call:
 *
 *   static bool passes_checks(const struct state_machine *machine, void *context);
 *
 *   struct state_machine_transition room[STATE_COUNT][EVENT_COUNT];
 *   const struct state_machine_trial trial = {.passes = passes_checks};
 *   struct state_machine_finding finding;
 *   finding = state_machine_try_changes(&door, &trial, &room[0][0], sizeof(room));
 *   const char *text = state_machine_status_text(finding.status);
 *   printf("State %zu, event %zu: %s\n", finding.state, finding.event, text);
 *
 * The machine needs all of its fields here, also last_action and the end states.
 */

#ifndef STATE_MACHINE_CHECK_H
#define STATE_MACHINE_CHECK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "state_machine.h"
#include "state_machine_status_codes.h"

/**
 * What a finding has in place of a state or an event when there is none.
 */
#define STATE_MACHINE_NONE SIZE_MAX

/**
 * A change of one entry, for the list of a trial.
 */
struct state_machine_change {

  /**
   * The state of the entry.
   *
   * @var size_t state.
   */
  size_t state;

  /**
   * Its event.
   *
   * @var size_t event.
   */
  size_t event;

  /**
   * What the entry says after the change. A missing one has 0 as its next state.
   *
   * @var struct state_machine_transition transition.
   */
  struct state_machine_transition transition;
};

/**
 * The first problem, and where it is.
 */
struct state_machine_finding {

  /**
   * The problem, or STATE_MACHINE_OK.
   *
   * @var enum state_machine_status status.
   */
  enum state_machine_status status;

  /**
   * The state that it is about; STATE_MACHINE_NONE when it is about none.
   *
   * @var size_t state.
   */
  size_t state;

  /**
   * The event that it is about; STATE_MACHINE_NONE when it is about none, or about the whole state.
   *
   * @var size_t event.
   */
  size_t event;

  /**
   * What the entry says. For STATE_MACHINE_CHANGE_UNNOTICED and STATE_MACHINE_CHANGE_NOT_QUIET, it
   * is what the entry says after the change. When it is about no entry, the action is
   * STATE_MACHINE_MISSING, and the next state is STATE_MACHINE_NONE.
   *
   * @var struct state_machine_transition transition.
   */
  struct state_machine_transition transition;
};

/**
 * Tell whether a machine does what the program expects, with a test of the program.
 *
 * @param const struct state_machine *machine
 *   The machine, as it is or with one entry changed.
 * @param void *context
 *   What the program gave in the trial.
 *
 * @return bool
 *   True when every check of the test passes.
 */
typedef bool (*state_machine_passes_function)(const struct state_machine *machine, void *context);

/**
 * A test, and the changes that it can't notice.
 */
struct state_machine_trial {

  /**
   * The test.
   *
   * @var state_machine_passes_function passes.
   */
  state_machine_passes_function passes;

  /**
   * Handed to the test as it is.
   *
   * @var void *context.
   */
  void *context;

  /**
   * The changes that no user of the program can see, such as another next state behind a run that
   * is over. NULL when there is none.
   *
   * @var const struct state_machine_change *quiet_changes.
   */
  const struct state_machine_change *quiet_changes;

  /**
   * How many there are.
   *
   * @var size_t quiet_count.
   */
  size_t quiet_count;
};

/**
 * Check a table: every entry, whether state 0 leads to each state, and whether each state leads to
 * an end. It stops at the first problem.
 *
 * The size comes first. Then come the entries, state by state and event by event, and in each of
 * them the action before the next state. Then come the states that are never reached, and then
 * those without a way to an end.
 *
 * Two counts that are swapped are always found, although the size stays the same: a next state is
 * outside then, or a state is never reached.
 *
 * @param const struct state_machine *machine
 *   The machine, with all of its fields.
 * @param struct state_machine_transition *room
 *   Room to work in, as large as the table: &room[0][0] of a second array of the same type. What it
 *   holds afterwards means nothing.
 * @param size_t room_size
 *   Its size in bytes: sizeof(room).
 *
 * @return struct state_machine_finding
 *   The first problem, or STATE_MACHINE_OK. STATE_MACHINE_BAD_ARGUMENT when a pointer is NULL, a
 *   number of the machine is below 1, an end isn't one of the states, there are more ends than
 *   states, the room is smaller than the table, or it shares memory with the machine, its table or
 *   its ends.
 */
struct state_machine_finding state_machine_check(const struct state_machine *machine, struct state_machine_transition *room, size_t room_size);

/**
 * Check a table, and then change one entry after the other, and see whether the test of the program
 * notices it. It stops at the first problem.
 *
 * - An entry that accepts is missing once, and has each other action, and goes to each other state.
 * - An event that is refused on purpose gets each action, and the state stays the same. It isn't
 *   made a missing one, because both refuse.
 *
 * The test runs once with the table as it is, and has to pass. Then it runs once for each change,
 * and has to fail, but for the changes in the list of the trial. A right table has at least one
 * change, so a test that passes was really tried. At the end it runs once more with the table as it
 * is, and has to pass again: a test that leaves something behind in its context can fail in every
 * later call, and would "notice" each change.
 *
 * @see https://doi.org/10.1109/C-M.1978.218136 DeMillo, Lipton and Sayward, "Hints on Test Data
 *   Selection: Help for the Practicing Programmer", 1978: mutation testing.
 *
 * @param const struct state_machine *machine
 *   The machine, with all of its fields. It stays as it is: the changes are made in the room.
 * @param const struct state_machine_trial *trial
 *   The test, and the changes that it can't notice.
 * @param struct state_machine_transition *room
 *   Room for a copy of the table, as for state_machine_check().
 * @param size_t room_size
 *   Its size in bytes.
 *
 * @return struct state_machine_finding
 *   The first problem, or STATE_MACHINE_OK. STATE_MACHINE_BAD_ARGUMENT also when there is no test,
 *   when the list of quiet changes is NULL and its count isn't 0, or when the room shares memory
 *   with the trial or its list.
 */
struct state_machine_finding state_machine_try_changes(const struct state_machine *machine, const struct state_machine_trial *trial, struct state_machine_transition *room, size_t room_size);

#endif // STATE_MACHINE_CHECK_H
