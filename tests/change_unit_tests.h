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
 * @file change_unit_tests.h
 * @brief The tests of the changes.
 */

#ifndef CHANGE_UNIT_TESTS_H
#define CHANGE_UNIT_TESTS_H

/**
 * Check state_machine_count_changes() and state_machine_make_change() with lists that are
 * written by hand, and with wrong arguments.
 *
 * @return int
 *   The number of checks that failed.
 */
int run_change_unit_tests(void);

#endif // CHANGE_UNIT_TESTS_H
