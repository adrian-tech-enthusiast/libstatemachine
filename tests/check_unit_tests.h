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
 * @file check_unit_tests.h
 * @brief The tests of the check.
 */

#ifndef CHECK_UNIT_TESTS_H
#define CHECK_UNIT_TESTS_H

#include <stddef.h>

/**
 * Check state_machine_check() with a table for each problem, and with wrong arguments.
 *
 * @return size_t
 *   The number of checks that failed.
 */
size_t run_check_unit_tests(void);

#endif // CHECK_UNIT_TESTS_H
