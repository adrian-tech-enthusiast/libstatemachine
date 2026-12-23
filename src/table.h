/**
 * @file table.h
 * @brief Read a table as it is written, also the entries that refuse.
 */
#ifndef TABLE_H
#define TABLE_H

#include "../include/state_machine.h"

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
int state_machine_table_is_usable(const struct state_machine *machine);

/**
 * Give the number of entries.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return size_t
 *   The number.
 */
size_t state_machine_table_count_entries(const struct state_machine *machine);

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
struct state_machine_transition state_machine_table_read(const struct state_machine *machine, size_t entry);

/**
 * Find the first entry that is wrong by itself.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return struct state_machine_finding
 *   The problem and its place, or STATE_MACHINE_NO_PROBLEM.
 */
struct state_machine_finding state_machine_table_find_problem(const struct state_machine *machine);

#endif // TABLE_H
