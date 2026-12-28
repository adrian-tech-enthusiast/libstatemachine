/**
 * @file step_unit_tests.h
 * @brief The tests of the search and the step.
 */

#ifndef STEP_UNIT_TESTS_H
#define STEP_UNIT_TESTS_H

/**
 * Check state_machine_find() and state_machine_step() with tables that are written
 * by hand.
 *
 * @return int
 *   The number of checks that failed.
 */
int run_step_unit_tests(void);

#endif // STEP_UNIT_TESTS_H
