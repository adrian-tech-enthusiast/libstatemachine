/**
 * @file check.c
 * @brief Check a table: its entries, whether each state is reached, and whether each
 *   one leads to an end.
 */

#include "table.h"

/**
 * What stands for "no state" in a finding.
 */
#define NO_STATE (-1)

/**
 * Tell whether a machine has an end, and each one is a state of the table.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return int
 *   1 when they are right; otherwise 0.
 */
static int has_right_ends(const struct state_machine *machine) {
  if (machine->end_states == NULL || machine->end_count < 1) {
    return 0;
  }
  for (int i = 0; i < machine->end_count; i++) {
    if (!state_machine_internal_table_has_state(machine, machine->end_states[i])) {
      return 0;
    }
  }
  return 1;
}

/**
 * Tell whether there is a mark for each state, outside of the machine and its table.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param const unsigned char *marks
 *   The marks, or NULL.
 * @param size_t mark_count
 *   Their number.
 *
 * @return int
 *   1 when there is; otherwise 0.
 */
static int has_marks_for_states(const struct state_machine *machine, const unsigned char *marks, size_t mark_count) {
  size_t state_count = (size_t)machine->state_count;
  if (marks == NULL || mark_count < state_count) {
    return 0;
  }
  return !state_machine_internal_shares_memory(machine, marks, state_count);
}

/**
 * Mark the states that come next after one state.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param int state
 *   The state.
 * @param unsigned char *marks
 *   A byte for each state: 1 when it is marked, otherwise 0.
 *
 * @return int
 *   How many marks are new.
 */
static int mark_next_states(const struct state_machine *machine, int state, unsigned char *marks) {
  int new_count = 0;
  for (int event = 0; event < machine->event_count; event++) {
    const struct state_machine_transition *transition = state_machine_find(machine, state, event);
    if (transition != NULL && marks[transition->next_state] == 0) {
      marks[transition->next_state] = 1;
      new_count++;
    }
  }
  return new_count;
}

/**
 * Mark what comes next after each marked state.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param unsigned char *marks
 *   The marks.
 *
 * @return int
 *   How many marks are new.
 */
static int mark_one_step_forwards(const struct state_machine *machine, unsigned char *marks) {
  int new_count = 0;
  for (int state = 0; state < machine->state_count; state++) {
    if (marks[state] == 1) {
      new_count += mark_next_states(machine, state, marks);
    }
  }
  return new_count;
}

/**
 * Tell whether a marked state comes next after a state.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param int state
 *   The state.
 * @param const unsigned char *marks
 *   The marks.
 *
 * @return int
 *   1 when one does; otherwise 0.
 */
static int leads_to_marked_state(const struct state_machine *machine, int state, const unsigned char *marks) {
  for (int event = 0; event < machine->event_count; event++) {
    const struct state_machine_transition *transition = state_machine_find(machine, state, event);
    if (transition != NULL && marks[transition->next_state] == 1) {
      return 1;
    }
  }
  return 0;
}

/**
 * Mark each state that leads to a marked one.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param unsigned char *marks
 *   The marks.
 *
 * @return int
 *   How many marks are new.
 */
static int mark_one_step_backwards(const struct state_machine *machine, unsigned char *marks) {
  int new_count = 0;
  for (int state = 0; state < machine->state_count; state++) {
    if (marks[state] == 0 && leads_to_marked_state(machine, state, marks)) {
      marks[state] = 1;
      new_count++;
    }
  }
  return new_count;
}

/**
 * Find a state without a mark.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const unsigned char *marks
 *   The marks.
 *
 * @return int
 *   The first one, or NO_STATE when all are marked.
 */
static int find_unmarked_state(const struct state_machine *machine, const unsigned char *marks) {
  for (int state = 0; state < machine->state_count; state++) {
    if (marks[state] == 0) {
      return state;
    }
  }
  return NO_STATE;
}

/**
 * Take the mark away from each state.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param unsigned char *marks
 *   Room for a byte for each state. Each becomes 0.
 */
static void clear_marks(const struct state_machine *machine, unsigned char *marks) {
  for (int state = 0; state < machine->state_count; state++) {
    marks[state] = 0;
  }
}

/**
 * Find a state to which no events lead from state 0.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param unsigned char *marks
 *   Room for a byte for each state.
 *
 * @return int
 *   The first one, or NO_STATE when all are reached.
 */
static int find_state_never_reached(const struct state_machine *machine, unsigned char *marks) {
  clear_marks(machine, marks);
  marks[0] = 1;
  int new_count = 0;
  do {
    new_count = mark_one_step_forwards(machine, marks);
  } while (new_count > 0);
  return find_unmarked_state(machine, marks);
}

/**
 * Find a state from which no events lead to an end.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries and ends are right.
 * @param unsigned char *marks
 *   Room for a byte for each state.
 *
 * @return int
 *   The first one, or NO_STATE when each leads to an end.
 */
static int find_state_without_end(const struct state_machine *machine, unsigned char *marks) {
  clear_marks(machine, marks);
  for (int i = 0; i < machine->end_count; i++) {
    int end_state = machine->end_states[i];
    marks[end_state] = 1;
  }
  int new_count = 0;
  do {
    new_count = mark_one_step_backwards(machine, marks);
  } while (new_count > 0);
  return find_unmarked_state(machine, marks);
}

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
static struct state_machine_finding find_state_problem(const struct state_machine *machine, unsigned char *marks) {
  struct state_machine_finding finding = {.problem = STATE_MACHINE_NO_PROBLEM, .state = NO_STATE, .event = -1};
  finding.state = find_state_never_reached(machine, marks);
  if (finding.state != NO_STATE) {
    finding.problem = STATE_MACHINE_NEVER_REACHED;
    return finding;
  }
  finding.state = find_state_without_end(machine, marks);
  if (finding.state != NO_STATE) {
    finding.problem = STATE_MACHINE_NO_WAY_TO_AN_END;
  }
  return finding;
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_check(const struct state_machine *machine, unsigned char *marks, size_t mark_count) {
  struct state_machine_finding finding = {.problem = STATE_MACHINE_NOT_CHECKED, .state = NO_STATE, .event = -1};
  if (!state_machine_internal_table_is_usable(machine) || !has_right_ends(machine)) {
    return finding;
  }
  if (!has_marks_for_states(machine, marks, mark_count)) {
    return finding;
  }
  finding = state_machine_internal_table_find_problem(machine);
  if (finding.problem != STATE_MACHINE_NO_PROBLEM) {
    return finding;
  }
  return find_state_problem(machine, marks);
}
