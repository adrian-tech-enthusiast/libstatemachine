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
 * @file state_machine_status_codes.h
 * @brief Everything that the two functions of state_machine_check.h can answer, and a sentence for
 *   each answer.
 */

#ifndef STATE_MACHINE_STATUS_CODES_H
#define STATE_MACHINE_STATUS_CODES_H

/**
 * What can be wrong with a table, with its test, or with the call that looks at them.
 */
enum state_machine_status {

  /**
   * Nothing is wrong.
   */
  STATE_MACHINE_OK = 0,

  /**
   * The call is wrong, so nothing was looked at: something is missing, a number of the machine is
   * below 1, its ends aren't states of it or are too many, or the room is too small or shares
   * memory with what is read.
   */
  STATE_MACHINE_BAD_ARGUMENT = 1,

  /**
   * The size of the table isn't that of its states and events.
   */
  STATE_MACHINE_SIZE_WRONG = 2,

  /**
   * Nobody wrote the entry: its action is STATE_MACHINE_MISSING.
   */
  STATE_MACHINE_ENTRY_MISSING = 3,

  /**
   * The action is above last_action, or a number below 0 that isn't STATE_MACHINE_REFUSED.
   */
  STATE_MACHINE_ACTION_OUTSIDE = 4,

  /**
   * The next state isn't one of the table.
   */
  STATE_MACHINE_NEXT_STATE_OUTSIDE = 5,

  /**
   * No events lead from state 0 to this state.
   */
  STATE_MACHINE_NEVER_REACHED = 6,

  /**
   * No events lead from this state to an end.
   */
  STATE_MACHINE_NO_WAY_TO_AN_END = 7,

  /**
   * The test doesn't pass with the table as it is, before the changes or after them, so it can't
   * tell what a change does.
   */
  STATE_MACHINE_TEST_FAILS = 8,

  /**
   * The test passes with this change of the table, which isn't in the list of quiet changes.
   */
  STATE_MACHINE_CHANGE_UNNOTICED = 9,

  /**
   * This change is in the list of quiet changes, and the test notices it, or it is no change of
   * this table.
   */
  STATE_MACHINE_CHANGE_NOT_QUIET = 10,
};

/**
 * Give the sentence for a status, for the line of a test.
 *
 * @param enum state_machine_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that is
 *   no status has a sentence too, and never gives NULL.
 */
const char* state_machine_status_text(enum state_machine_status status);

#endif // STATE_MACHINE_STATUS_CODES_H
