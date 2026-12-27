/**
 * @file memory.c
 * @brief Tell whether a call may write to memory that the program gives. check.c asks for the
 *   marks, and change.c for the room and the change: none may lie in what the call reads.
 */

#include <stdint.h>
#include "memory.h"
#include "table.h"

/**
 * Tell whether a block has a byte at an address.
 *
 * C lets < and > compare two addresses only inside one array. So this compares the numbers
 * that stand for them.
 *
 * @param const void *block
 *   The block.
 * @param size_t size
 *   Its bytes.
 * @param const void *address
 *   The address.
 *
 * @return int
 *   1 when it has; otherwise 0.
 */
static int block_holds_address(const void *block, size_t size, const void *address) {
  // Below the start, the difference wraps around to a very large number.
  uintptr_t distance = (uintptr_t)address - (uintptr_t)block;
  return distance < size;
}

/** {@inheritdoc} */
int state_machine_internal_blocks_overlap(const void *first, size_t first_size, const void *second, size_t second_size) {
  if (first_size == 0 || second_size == 0) {
    return 0;
  }

  // The one that begins later begins inside the other.
  return block_holds_address(first, first_size, second) || block_holds_address(second, second_size, first);
}

/**
 * Give the size of the list of ends.
 *
 * @param const struct state_machine *machine
 *   The machine.
 *
 * @return size_t
 *   The size in bytes; 0 when the program has left the list out.
 */
static size_t end_list_size(const struct state_machine *machine) {
  if (machine->end_states == NULL || machine->end_count < 1) {
    return 0;
  }
  return (size_t)machine->end_count * sizeof(*machine->end_states);
}

/** {@inheritdoc} */
int state_machine_internal_shares_memory(const struct state_machine *machine, const void *block, size_t size) {
  if (state_machine_internal_blocks_overlap(block, size, machine, sizeof(*machine))) {
    return 1;
  }
  size_t end_size = end_list_size(machine);
  if (state_machine_internal_blocks_overlap(block, size, machine->end_states, end_size)) {
    return 1;
  }
  size_t table_size = state_machine_internal_table_size(machine);
  return state_machine_internal_blocks_overlap(block, size, machine->table, table_size);
}
