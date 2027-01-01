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
 * @file main.c
 * @brief The test program: it runs every group of tests.
 */

#include <stddef.h>
#include <test.h>
#include "check_unit_tests.h"
#include "random_table_unit_tests.h"
#include "random_unit_tests.h"
#include "status_unit_tests.h"
#include "step_unit_tests.h"
#include "table_unit_tests.h"
#include "trial_unit_tests.h"

/**
 * Run every group of tests.
 *
 * @return int
 *   EXIT_SUCCESS when all of them passed; otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"the search and the step", run_step_unit_tests, NULL},
    {"steps through random tables", run_random_unit_tests, NULL},
    {"a table as it is written", run_table_unit_tests, NULL},
    {"the check", run_check_unit_tests, NULL},
    {"the sentences of the answers", run_status_unit_tests, NULL},
    {"the changes", run_trial_unit_tests, NULL},
    {"the check and the changes of random tables", run_random_table_unit_tests, NULL},
  };

  // The library allocates nothing, so there are no blocks to count.
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
