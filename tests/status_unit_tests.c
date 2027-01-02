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
 * @file status_unit_tests.c
 * @brief The tests of the sentences for the answers of the library.
 */

#include <stddef.h>
#include <test.h>
#include "../include/state_machine_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status, and what a test can print for it.
 */
struct status_case {

  /**
   * What is checked.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum state_machine_status status.
   */
  enum state_machine_status status;

  /**
   * Its sentence.
   *
   * @var const char *text.
   */
  const char *text;
};

/**
 * Every status, and the first number that is none.
 */
static const struct status_case status_cases[] = {
  {"the sentence of STATE_MACHINE_OK", STATE_MACHINE_OK, "Nothing is wrong."},
  {"the sentence of STATE_MACHINE_BAD_ARGUMENT", STATE_MACHINE_BAD_ARGUMENT, "The call is wrong: something is missing, a number of the machine is below 1, its ends aren't states of it or are too many, or the room is too small or shares memory with what is read."},
  {"the sentence of STATE_MACHINE_SIZE_WRONG", STATE_MACHINE_SIZE_WRONG, "The size of the table isn't that of its states and events."},
  {"the sentence of STATE_MACHINE_ENTRY_MISSING", STATE_MACHINE_ENTRY_MISSING, "Nobody wrote this entry of the table."},
  {"the sentence of STATE_MACHINE_ACTION_OUTSIDE", STATE_MACHINE_ACTION_OUTSIDE, "The action of this entry isn't one of the machine."},
  {"the sentence of STATE_MACHINE_NEXT_STATE_OUTSIDE", STATE_MACHINE_NEXT_STATE_OUTSIDE, "The next state of this entry isn't one of the table."},
  {"the sentence of STATE_MACHINE_NEVER_REACHED", STATE_MACHINE_NEVER_REACHED, "No events lead from state 0 to this state."},
  {"the sentence of STATE_MACHINE_NO_WAY_TO_AN_END", STATE_MACHINE_NO_WAY_TO_AN_END, "No events lead from this state to an end."},
  {"the sentence of STATE_MACHINE_TEST_FAILS", STATE_MACHINE_TEST_FAILS, "The test doesn't pass with the table as it is."},
  {"the sentence of STATE_MACHINE_CHANGE_UNNOTICED", STATE_MACHINE_CHANGE_UNNOTICED, "The test doesn't notice this change of the entry."},
  {"the sentence of STATE_MACHINE_CHANGE_NOT_QUIET", STATE_MACHINE_CHANGE_NOT_QUIET, "This change is in the list of quiet changes, but it is noticed, or the table has no such change."},
  {"the sentence of the number behind the last status", (enum state_machine_status)11, "This number is no status of libstatemachine."},
};

/** {@inheritdoc} */
size_t run_status_unit_tests(void) {
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(status_cases) / sizeof(status_cases[0]); i++) {
    const char *text = state_machine_status_text(status_cases[i].status);
    failures += unit_test_text(status_cases[i].name, text, status_cases[i].text);
  }
  return failures;
}
