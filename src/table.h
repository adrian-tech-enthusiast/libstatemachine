/**
 * @file table.h
 * @brief Read a table as it is written, also the entries that refuse.
 */
#ifndef TABLE_H
#define TABLE_H

#include "../include/state_machine.h"

/**
 * The place of an entry in its table.
 */
struct state_machine_place {

  /**
   * The state, which is the row.
   *
   * @var int state.
   */
  int state;

  /**
   * The event, which is the column.
   *
   * @var int event.
   */
  int event;
};

/**
 * Tell whether the numbers of a machine describe a table.
 *
 * @param const struct state_machine *machine
 *   The machine, or NULL.
 *
 * @return int
 *   1 when there is a table, each number is at least 1, and a size_t can hold the
 *   size of the table in bytes; otherwise 0.
 */
int state_machine_internal_table_is_usable(const struct state_machine *machine);

/**
 * Give the number of entries.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return size_t
 *   The number.
 */
size_t state_machine_internal_table_count_entries(const struct state_machine *machine);

/**
 * Give the size of the table.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return size_t
 *   Its bytes.
 */
size_t state_machine_internal_table_size(const struct state_machine *machine);

/**
 * Tell whether a state is one of the table.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param int state
 *   The state.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
int state_machine_internal_table_has_state(const struct state_machine *machine, int state);

/**
 * Give the state and the event of an entry.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param size_t entry
 *   The number of the entry, from 0, state by state and event by event.
 *
 * @return struct state_machine_place
 *   Its place.
 */
struct state_machine_place state_machine_internal_table_find_place(const struct state_machine *machine, size_t entry);

/**
 * Give an entry as it is written.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param size_t entry
 *   The number of the entry, from 0, state by state and event by event.
 *
 * @return struct state_machine_transition
 *   The entry.
 */
struct state_machine_transition state_machine_internal_table_read(const struct state_machine *machine, size_t entry);

/**
 * Find the first entry that is wrong by itself.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return struct state_machine_finding
 *   The problem and its place, or STATE_MACHINE_NO_PROBLEM.
 */
struct state_machine_finding state_machine_internal_table_find_problem(const struct state_machine *machine);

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

#endif // TABLE_H
