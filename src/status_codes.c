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
 * @file status_codes.c
 * @brief One sentence for each answer of the library.
 */

#include "../include/state_machine_status_codes.h"

/** {@inheritdoc} */
const char* state_machine_status_text(enum state_machine_status status) {
  switch (status) {
    case STATE_MACHINE_OK:
      return "Nothing is wrong.";
    case STATE_MACHINE_BAD_ARGUMENT:
      return "The call is wrong: something is missing, a number of the machine is below 1, its ends aren't states of it or are too many, or the room is too small or shares memory with what is read.";
    case STATE_MACHINE_SIZE_WRONG:
      return "The size of the table isn't that of its states and events.";
    case STATE_MACHINE_ENTRY_MISSING:
      return "Nobody wrote this entry of the table.";
    case STATE_MACHINE_ACTION_OUTSIDE:
      return "The action of this entry isn't one of the machine.";
    case STATE_MACHINE_NEXT_STATE_OUTSIDE:
      return "The next state of this entry isn't one of the table.";
    case STATE_MACHINE_NEVER_REACHED:
      return "No events lead from state 0 to this state.";
    case STATE_MACHINE_NO_WAY_TO_AN_END:
      return "No events lead from this state to an end.";
    case STATE_MACHINE_TEST_FAILS:
      return "The test doesn't pass with the table as it is.";
    case STATE_MACHINE_CHANGE_UNNOTICED:
      return "The test doesn't notice this change of the entry.";
    case STATE_MACHINE_CHANGE_NOT_QUIET:
      return "This change is in the list of quiet changes, but it is noticed, or the table has no such change.";
    default:
      return "This number is no status of libstatemachine.";
  }
}
