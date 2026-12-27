/**
 * @file main.c
 * @brief The test program: it runs every group of tests.
 */

#include <stddef.h>
#include <test.h>
#include "change_unit_tests.h"
#include "check_unit_tests.h"
#include "memory_unit_tests.h"
#include "random_table_unit_tests.h"
#include "random_unit_tests.h"
#include "step_unit_tests.h"
#include "table_unit_tests.h"

/**
 * Run every group of tests.
 *
 * @return int
 *   EXIT_SUCCESS when all of them passed; otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"the search and the step", run_step_unit_tests},
    {"steps through random tables", run_random_unit_tests},
    {"a table as it is written", run_table_unit_tests},
    {"memory that a call may not write to", run_memory_unit_tests},
    {"the check", run_check_unit_tests},
    {"the changes", run_change_unit_tests},
    {"the check and the changes of random tables", run_random_table_unit_tests},
  };

  // The library allocates nothing, so there are no blocks to count.
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]), NULL, NULL);
}
