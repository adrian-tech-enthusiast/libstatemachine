#include <string.h>
#include "table.h"

/**
 * Tell whether there is an end, and each one is a state of the table.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param const int *end_states
 *   The ends, or NULL.
 * @param int end_count
 *   Their number.
 *
 * @return int
 *   1 when they are right; otherwise 0.
 */
static int has_right_ends(const struct state_machine *machine, const int *end_states, int end_count) {
  if ((end_states == NULL) || (end_count < 1)) {
    return 0;
  }
  for (int i = 0; i < end_count; i++) {
    if ((end_states[i] < 0) || (end_states[i] >= machine->state_count)) {
      return 0;
    }
  }
  return 1;
}

/**
 * Mark the states that are one event further, forwards or backwards.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param int is_backwards
 *   0 to mark the next state of each marked one; 1 to mark each state whose next one
 *   is marked.
 * @param unsigned char *marks
 *   A byte for each state: 1 when it is marked.
 *
 * @return int
 *   1 when a new state is marked; otherwise 0.
 */
static int mark_further(const struct state_machine *machine, int is_backwards, unsigned char *marks) {
  int has_new_mark = 0;
  for (int state = 0; state < machine->state_count; state++) {
    for (int event = 0; event < machine->event_count; event++) {
      const struct state_machine_transition *transition = state_machine_find(machine, state, event);
      if (transition == NULL) {
        continue;
      }
      int from = (is_backwards != 0) ? transition->next_state : state;
      int to = (is_backwards != 0) ? state : transition->next_state;
      if ((marks[from] == 1) && (marks[to] == 0)) {
        marks[to] = 1;
        has_new_mark = 1;
      }
    }
  }
  return has_new_mark;
}

/**
 * Follow the events from some states as far as they lead, and find a state that
 * they don't reach.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param const int *first_states
 *   Where to begin.
 * @param int first_count
 *   Their number.
 * @param int is_backwards
 *   1 to follow the events from their next state back to their state.
 * @param unsigned char *marks
 *   Room for a byte for each state.
 *
 * @return int
 *   The first state that isn't reached, or -1 when all are.
 */
static int find_unreached_state(const struct state_machine *machine, const int *first_states, int first_count, int is_backwards, unsigned char *marks) {
  memset(marks, 0, (size_t)machine->state_count);
  for (int i = 0; i < first_count; i++) {
    marks[first_states[i]] = 1;
  }
  int has_new_mark = 1;
  while (has_new_mark == 1) {
    has_new_mark = mark_further(machine, is_backwards, marks);
  }
  for (int state = 0; state < machine->state_count; state++) {
    if (marks[state] == 0) {
      return state;
    }
  }
  return -1;
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_check(const struct state_machine *machine, const int *end_states, int end_count, unsigned char *room, size_t room_size) {
  struct state_machine_finding finding = {STATE_MACHINE_NOT_CHECKED, -1, -1};
  if ((state_machine_table_is_usable(machine) == 0) || (room == NULL) || (room_size < (size_t)machine->state_count)) {
    return finding;
  }
  if (has_right_ends(machine, end_states, end_count) == 0) {
    return finding;
  }

  finding = state_machine_table_find_problem(machine);
  if (finding.problem != STATE_MACHINE_NO_PROBLEM) {
    return finding;
  }
  const int first_state = 0;
  finding.state = find_unreached_state(machine, &first_state, 1, 0, room);
  if (finding.state != -1) {
    finding.problem = STATE_MACHINE_NEVER_REACHED;
    return finding;
  }
  finding.state = find_unreached_state(machine, end_states, end_count, 1, room);
  if (finding.state != -1) {
    finding.problem = STATE_MACHINE_NO_WAY_TO_AN_END;
  }
  return finding;
}
