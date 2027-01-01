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
 * @file table_unit_tests.h
 * @brief The tests of the functions that read a table as it is written.
 */

#ifndef TABLE_UNIT_TESTS_H
#define TABLE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Check the functions that read a table as it is written, src/table.h: the public ones
 * check again what these refuse, so a mistake here wouldn't be seen through them.
 *
 * @return size_t
 *   The number of checks that failed.
 */
size_t run_table_unit_tests(void);

#endif // TABLE_UNIT_TESTS_H
