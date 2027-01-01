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
 * @file random_numbers.h
 * @brief Picks random numbers for the tests.
 */

#ifndef RANDOM_NUMBERS_H
#define RANDOM_NUMBERS_H

#include <stddef.h>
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

/**
 * Pick a random count, or a random state or event.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param size_t first
 *   The smallest one.
 * @param size_t last
 *   The largest one.
 *
 * @return size_t
 *   The number.
 */
size_t pick_size(struct prng *prng, size_t first, size_t last);

#endif // RANDOM_NUMBERS_H
