/**
 * @file random_numbers.c
 * @brief Picks random numbers for the tests.
 */

#include <stdint.h>
#include "random_numbers.h"

/** {@inheritdoc} */
int pick_number(struct prng *prng, int first, int last) {
  return first + (int)prng_next_below(prng, (uint64_t)(last - first + 1));
}
