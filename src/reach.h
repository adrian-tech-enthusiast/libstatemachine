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
