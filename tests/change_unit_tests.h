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
