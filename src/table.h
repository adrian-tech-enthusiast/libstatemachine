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
 * @brief What the other files of src/ ask: whether the numbers of a machine are right, its states,
 *   its entries as they are written, also those that refuse, and the first one that is wrong by
 *   itself.
 */

#ifndef TABLE_H
#define TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/state_machine_check.h"

/**
 * Make a finding that names no place.
 *
 * @param enum state_machine_status status
 *   The answer.
 *
 * @return struct state_machine_finding
 *   The finding, without a state, an event and an entry.
 */
struct state_machine_finding state_machine_internal_make_finding(enum state_machine_status status);

/**
 * Look at what a machine says about its table. check.c looks at its ends.
 *
 * @param const struct state_machine *machine
 *   The machine, or NULL.
 *
 * @return enum state_machine_status
 *   STATE_MACHINE_OK when its numbers are right: the machine is usable. STATE_MACHINE_BAD_ARGUMENT
 *   without a machine or a table, or when the number of its states, its events or its actions is
 *   below 1. STATE_MACHINE_SIZE_WRONG when the size isn't that of the states and events.
 */
enum state_machine_status state_machine_internal_check_numbers(const struct state_machine *machine);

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
