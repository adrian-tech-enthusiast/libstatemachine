/**
 * @file block_unit_tests.h
 * @brief The tests of the question whether two blocks share a byte.
 */

#ifndef BLOCK_UNIT_TESTS_H
#define BLOCK_UNIT_TESTS_H

/**
 * Check the function of src/block.h: no public call hands it an empty first block, so a
 * mistake there wouldn't be seen through them.
 *
 * @return int
 *   The number of checks that failed.
 */
int run_block_unit_tests(void);

#endif // BLOCK_UNIT_TESTS_H
