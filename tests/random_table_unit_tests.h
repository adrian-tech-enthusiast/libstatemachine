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
 * @file random_table_unit_tests.h
 * @brief The tests of the check and the changes with random tables.
 */

#ifndef RANDOM_TABLE_UNIT_TESTS_H
#define RANDOM_TABLE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Compare the check and the changes of random tables with second versions, which are
 * written in another way. Every run makes the same tables.
 *
 * @return size_t
 *   The number of checks that failed.
 */
size_t run_random_table_unit_tests(void);

#endif // RANDOM_TABLE_UNIT_TESTS_H
