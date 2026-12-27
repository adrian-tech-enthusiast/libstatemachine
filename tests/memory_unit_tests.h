/**
 * @file memory_unit_tests.h
 * @brief The tests of the two questions about memory.
 */

#ifndef MEMORY_UNIT_TESTS_H
#define MEMORY_UNIT_TESTS_H

/**
 * Check the functions of src/memory.h. No public call hands them an empty block, or a machine
 * whose list of ends is missing and has a number, so a mistake there wouldn't be seen.
 *
 * @return int
 *   The number of checks that failed.
 */
int run_memory_unit_tests(void);

#endif // MEMORY_UNIT_TESTS_H
