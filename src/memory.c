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
 * @file memory.c
 * @brief Tell whether a call may write to memory that the program gives. check.c asks for the
 *   marks, and change.c for the room and the change: none may lie in what the call reads.
 */

#include <stdbool.h>
#include <allocator.h>
#include <allocator_size.h>
#include "memory.h"
#include "table.h"

/**
 * Give the size of the list of ends.
 *
 * @param const struct state_machine *machine
 *   The machine.
 *
 * @return size_t
 *   The size in bytes; 0 when there is no end. SIZE_MAX when no size_t can hold it: such a list
 *   goes on up to the end of the memory.
 */
static size_t end_list_size(const struct state_machine *machine) {
  return allocator_size_multiply(machine->end_count, sizeof(*machine->end_states));
}

/** {@inheritdoc} */
bool state_machine_internal_shares_memory(const struct state_machine *machine, const void *block, size_t size) {
  if (allocator_blocks_overlap(block, size, machine, sizeof(*machine)) != 0) {
    return true;
  }

  // Only the check needs the ends, so a program can leave the list out and still give a
  // number. The question below takes care of that: NULL shares nothing, whatever its size is.
  size_t end_size = end_list_size(machine);
  if (allocator_blocks_overlap(block, size, machine->end_states, end_size) != 0) {
    return true;
  }
  size_t table_size = state_machine_internal_table_size(machine);
  return allocator_blocks_overlap(block, size, machine->table, table_size) != 0;
}
