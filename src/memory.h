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
 * @file memory.h
 * @brief What check.c and change.c ask before they write to memory of the program.
 */

#ifndef MEMORY_H
#define MEMORY_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/state_machine.h"

/**
 * Tell whether a block of memory shares a byte with a machine, its table or its list of
 * ends. Writing to the block would change them then.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param const void *block
 *   The block.
 * @param size_t size
 *   Its bytes.
 *
 * @return bool
 *   True when it does.
 */
bool state_machine_internal_shares_memory(const struct state_machine *machine, const void *block, size_t size);

#endif // MEMORY_H
