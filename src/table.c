#include <stdint.h>
#include <string.h>
#include "table.h"

/** {@inheritdoc} */
int state_machine_table_is_usable(const struct state_machine *machine) {
  if ((machine == NULL) || (machine->table == NULL)) {
    return 0;
  }
  if ((machine->state_count < 1) || (machine->event_count < 1) || (machine->last_action < 1)) {
    return 0;
  }
  size_t largest_state_count = SIZE_MAX / sizeof(struct state_machine_transition) / (size_t)machine->event_count;
  return (size_t)machine->state_count <= largest_state_count;
}

/** {@inheritdoc} */
size_t state_machine_table_count_entries(const struct state_machine *machine) {
  return (size_t)machine->state_count * (size_t)machine->event_count;
}

/** {@inheritdoc} */
struct state_machine_transition state_machine_table_read(const struct state_machine *machine, size_t entry) {
  struct state_machine_transition transition;
  const unsigned char *bytes = machine->table;
  memcpy(&transition, bytes + (entry * sizeof(transition)), sizeof(transition));
  return transition;
}

/**
 * Tell what is wrong with an entry.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param struct state_machine_transition transition
 *   The entry.
 *
 * @return enum state_machine_problem
 *   The problem, or STATE_MACHINE_NO_PROBLEM.
 */
static enum state_machine_problem find_entry_problem(const struct state_machine *machine, struct state_machine_transition transition) {
  if (transition.action == STATE_MACHINE_MISSING) {
    return STATE_MACHINE_ENTRY_MISSING;
  }
  if (transition.action == STATE_MACHINE_REFUSED) {
    return STATE_MACHINE_NO_PROBLEM;
  }
  if ((transition.action < 0) || (transition.action > machine->last_action)) {
    return STATE_MACHINE_ACTION_OUTSIDE;
  }
  if ((transition.next_state < 0) || (transition.next_state >= machine->state_count)) {
    return STATE_MACHINE_NEXT_STATE_OUTSIDE;
  }
  return STATE_MACHINE_NO_PROBLEM;
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_table_find_problem(const struct state_machine *machine) {
  struct state_machine_finding finding = {STATE_MACHINE_NO_PROBLEM, -1, -1};
  size_t entry_count = state_machine_table_count_entries(machine);
  for (size_t entry = 0; entry < entry_count; entry++) {
    struct state_machine_transition transition = state_machine_table_read(machine, entry);
    finding.problem = find_entry_problem(machine, transition);
    if (finding.problem != STATE_MACHINE_NO_PROBLEM) {
      finding.state = (int)(entry / (size_t)machine->event_count);
      finding.event = (int)(entry % (size_t)machine->event_count);
      return finding;
    }
  }
  return finding;
}
