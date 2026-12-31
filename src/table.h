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
 * @file table.h
 * @brief What memory.c, check.c and change.c ask: whether a machine can be used, the size of
 *   its table, its states, its entries as they are written, also those that refuse, and the
 *   first one that is wrong by itself.
 */

#ifndef TABLE_H
#define TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/state_machine.h"

/**
 * The place of an entry in its table.
 */
struct state_machine_internal_place {

  /**
   * The state, which is the row.
   *
   * @var size_t state.
   */
  size_t state;

  /**
   * The event, which is the column.
   *
   * @var size_t event.
   */
  size_t event;
};

/**
 * Tell whether the check and the changes can use a machine. They look at the ends
 * themselves.
 *
 * @param const struct state_machine *machine
 *   The machine, or NULL.
 *
 * @return bool
 *   True when there is a table, the numbers of its states, its events and its actions are at
 *   least 1, and a size_t can hold its size in bytes.
 */
bool state_machine_internal_is_usable(const struct state_machine *machine);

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
 * @param size_t state
 *   The state.
 *
 * @return bool
 *   True when it is.
 */
bool state_machine_internal_table_has_state(const struct state_machine *machine, size_t state);

/**
 * Give the state and the event of an entry.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param size_t entry
 *   The number of the entry, from 0, state by state and event by event.
 *
 * @return struct state_machine_internal_place
 *   Its place.
 */
struct state_machine_internal_place state_machine_internal_table_find_place(const struct state_machine *machine, size_t entry);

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
 *   The problem and its place, or STATE_MACHINE_OK.
 */
struct state_machine_finding state_machine_internal_table_find_problem(const struct state_machine *machine);

#endif // TABLE_H
