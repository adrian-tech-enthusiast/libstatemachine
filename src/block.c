/**
 * @file block.c
 * @brief Tell whether two blocks of memory share a byte.
 */

#include <stdint.h>
#include "block.h"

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
