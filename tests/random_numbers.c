/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file random_numbers.c
 * @brief Picks random numbers for the tests.
 */

#include <stddef.h>
#include <stdint.h>
#include "random_numbers.h"

/** {@inheritdoc} */
int pick_number(struct prng *prng, int first, int last) {
  return first + (int)prng_next_below(prng, (uint64_t)(last - first + 1));
}

/** {@inheritdoc} */
size_t pick_size(struct prng *prng, size_t first, size_t last) {
  return first + (size_t)prng_next_below(prng, last - first + 1);
}
