/**
 * @file memory.h
 * @brief What check.c and change.c ask before they write to memory of the program.
 */

#ifndef MEMORY_H
#define MEMORY_H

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
 * @return int
 *   1 when it does; otherwise 0.
 */
int state_machine_internal_shares_memory(const struct state_machine *machine, const void *block, size_t size);

#endif // MEMORY_H
