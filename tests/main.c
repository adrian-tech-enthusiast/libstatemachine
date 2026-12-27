/**
 * @file main.c
 * @brief Runs every group of tests.
 */

#include <stdio.h>
#include <stdlib.h>
#include "block_unit_tests.h"
#include "change_unit_tests.h"
#include "check_unit_tests.h"
#include "random_table_unit_tests.h"
#include "random_unit_tests.h"
#include "step_unit_tests.h"
#include "table_unit_tests.h"

/**
 * Run every unit test.
 *
 * @return int
 *   EXIT_SUCCESS when all of them pass; otherwise EXIT_FAILURE.
 */
int main(void) {
  int failures = run_step_unit_tests();
  failures += run_random_unit_tests();
  failures += run_table_unit_tests();
  failures += run_block_unit_tests();
  failures += run_check_unit_tests();
  failures += run_change_unit_tests();
  failures += run_random_table_unit_tests();
  if (failures > 0) {
    printf("%d checks failed.\n", failures);
    return EXIT_FAILURE;
  }
  printf("Every check passed.\n");
  return EXIT_SUCCESS;
}
