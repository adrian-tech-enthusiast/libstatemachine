/**
 * @file random_numbers.h
 * @brief Picks random numbers for the tests.
 */

#ifndef RANDOM_NUMBERS_H
#define RANDOM_NUMBERS_H

#include <prng.h>

/**
 * Pick a random number.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param int first
 *   The smallest one.
 * @param int last
 *   The largest one.
 *
 * @return int
 *   The number.
 */
int pick_number(struct prng *prng, int first, int last);

#endif // RANDOM_NUMBERS_H
