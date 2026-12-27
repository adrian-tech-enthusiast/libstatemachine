/**
 * @file block.h
 * @brief Tell whether two blocks of memory share a byte.
 */
#ifndef BLOCK_H
#define BLOCK_H

#include <stddef.h>

/**
 * Tell whether two blocks share a byte. Then writing to one of them changes the other,
 * also when they begin at different addresses. A block without a byte shares none.
 *
 * @param const void *first
 *   The one block.
 * @param size_t first_size
 *   Its bytes.
 * @param const void *second
 *   The other one.
 * @param size_t second_size
 *   Its bytes.
 *
 * @return int
 *   1 when they do; otherwise 0.
 */
int state_machine_internal_blocks_overlap(const void *first, size_t first_size, const void *second, size_t second_size);

#endif // BLOCK_H
