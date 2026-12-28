/**
 * @file random_unit_tests.h
 * @brief The tests of the step with random tables.
 */

#ifndef RANDOM_UNIT_TESTS_H
#define RANDOM_UNIT_TESTS_H

/**
 * Compare random tables with a second version of the rules, a list that is searched
 * with if. Every run makes the same tables.
 *
 * @return int
 *   The number of checks that failed.
 */
int run_random_unit_tests(void);

#endif // RANDOM_UNIT_TESTS_H
