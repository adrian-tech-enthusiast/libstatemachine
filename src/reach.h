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
 * @file reach.h
 * @brief What check.c asks about the way from state to state.
 */

#ifndef REACH_H
#define REACH_H

#include "../include/state_machine.h"

/**
 * Find a state that is wrong by its place in the machine.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries and ends are right.
 * @param unsigned char *marks
 *   Room for a byte for each state.
 *
 * @return struct state_machine_finding
 *   The first state that is never reached, or else the first one without a way to an
 *   end, or STATE_MACHINE_NO_PROBLEM.
 */
struct state_machine_finding state_machine_internal_find_state_problem(const struct state_machine *machine, unsigned char *marks);

#endif // REACH_H
