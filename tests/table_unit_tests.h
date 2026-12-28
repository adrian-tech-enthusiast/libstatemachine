/**
 * @file table_unit_tests.h
 * @brief The tests of the functions that read a table as it is written.
 */

#ifndef TABLE_UNIT_TESTS_H
#define TABLE_UNIT_TESTS_H

/**
 * Check the functions that read a table as it is written, src/table.h: the public ones
 * check again what these refuse, so a mistake here wouldn't be seen through them.
 *
 * @return int
 *   The number of checks that failed.
 */
int run_table_unit_tests(void);

#endif // TABLE_UNIT_TESTS_H
