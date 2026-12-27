/**
 * @file table.c
 * @brief Read a table as it is written, and find the first entry that is wrong by
 *   itself.
 */

#include <stdint.h>
#include <string.h>
#include "block.h"
#include "table.h"

/** {@inheritdoc} */
int state_machine_internal_table_is_usable(const struct state_machine *machine) {
  if (machine == NULL || machine->table == NULL) {
    return 0;
  }
  if (machine->state_count < 1 || machine->event_count < 1 || machine->last_action < 1) {
    return 0;
  }
  size_t largest_state_count = SIZE_MAX / sizeof(struct state_machine_transition) / (size_t)machine->event_count;
  return (size_t)machine->state_count <= largest_state_count;
}

/** {@inheritdoc} */
size_t state_machine_internal_table_count_entries(const struct state_machine *machine) {
  return (size_t)machine->state_count * (size_t)machine->event_count;
}

/** {@inheritdoc} */
size_t state_machine_internal_table_size(const struct state_machine *machine) {
  return state_machine_internal_table_count_entries(machine) * sizeof(struct state_machine_transition);
}

/** {@inheritdoc} */
int state_machine_internal_table_has_state(const struct state_machine *machine, int state) {
  return state >= 0 && state < machine->state_count;
}

/** {@inheritdoc} */
struct state_machine_place state_machine_internal_table_find_place(const struct state_machine *machine, size_t entry) {
  size_t event_count = (size_t)machine->event_count;
  struct state_machine_place place = {.state = (int)(entry / event_count), .event = (int)(entry % event_count)};
  return place;
}

/** {@inheritdoc} */
struct state_machine_transition state_machine_internal_table_read(const struct state_machine *machine, size_t entry) {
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
  if (transition.action < 0 || transition.action > machine->last_action) {
    return STATE_MACHINE_ACTION_OUTSIDE;
  }
  if (!state_machine_internal_table_has_state(machine, transition.next_state)) {
    return STATE_MACHINE_NEXT_STATE_OUTSIDE;
  }
  return STATE_MACHINE_NO_PROBLEM;
}

/** {@inheritdoc} */
struct state_machine_finding state_machine_internal_table_find_problem(const struct state_machine *machine) {
  struct state_machine_finding finding = {.problem = STATE_MACHINE_NO_PROBLEM, .state = -1, .event = -1};
  size_t entry_count = state_machine_internal_table_count_entries(machine);
  for (size_t entry = 0; entry < entry_count; entry++) {
    struct state_machine_transition transition = state_machine_internal_table_read(machine, entry);
    finding.problem = find_entry_problem(machine, transition);
    if (finding.problem != STATE_MACHINE_NO_PROBLEM) {
      struct state_machine_place place = state_machine_internal_table_find_place(machine, entry);
      finding.state = place.state;
      finding.event = place.event;
      return finding;
    }
  }
  return finding;
}

/**
 * Give the size of the list of ends.
 *
 * @param const struct state_machine *machine
 *   The machine.
 *
 * @return size_t
 *   The size in bytes; 0 when the program has left the list out.
 */
static size_t end_list_size(const struct state_machine *machine) {
  if (machine->end_states == NULL || machine->end_count < 1) {
    return 0;
  }
  return (size_t)machine->end_count * sizeof(*machine->end_states);
}

/** {@inheritdoc} */
int state_machine_internal_shares_memory(const struct state_machine *machine, const void *block, size_t size) {
  if (state_machine_internal_blocks_overlap(block, size, machine, sizeof(*machine))) {
    return 1;
  }
  size_t end_size = end_list_size(machine);
  if (state_machine_internal_blocks_overlap(block, size, machine->end_states, end_size)) {
    return 1;
  }
  size_t table_size = state_machine_internal_table_size(machine);
  return state_machine_internal_blocks_overlap(block, size, machine->table, table_size);
}
