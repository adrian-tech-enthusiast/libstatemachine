#include <stdint.h>
#include <string.h>
#include "table.h"

/**
 * Count the changes of one entry.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param size_t entry
 *   The number of the entry.
 *
 * @return size_t
 *   Their number.
 */
static size_t count_entry_changes(const struct state_machine *machine, size_t entry) {
  struct state_machine_transition transition = state_machine_table_read(machine, entry);
  if (transition.action == STATE_MACHINE_REFUSED) {
    return (size_t)machine->last_action;
  }
  // It is missing, or has another action, or goes to another state.
  size_t other_action_count = (size_t)machine->last_action - 1;
  size_t other_state_count = (size_t)machine->state_count - 1;
  return 1 + other_action_count + other_state_count;
}

/**
 * Find the entry that a change is about.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param size_t *number
 *   The number of the change in the whole table, which becomes its number among those
 *   of the entry.
 *
 * @return size_t
 *   The number of the entry.
 */
static size_t find_entry(const struct state_machine *machine, size_t *number) {
  size_t entry = 0;
  size_t entry_change_count = count_entry_changes(machine, entry);
  while (*number >= entry_change_count) {
    *number -= entry_change_count;
    entry++;
    entry_change_count = count_entry_changes(machine, entry);
  }
  return entry;
}

/**
 * Change an entry in one way.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param int state
 *   The state of the entry.
 * @param struct state_machine_transition transition
 *   The entry, which is right.
 * @param size_t number
 *   The number of the change, below what count_entry_changes() gives.
 *
 * @return struct state_machine_transition
 *   The changed entry.
 */
static struct state_machine_transition change_entry(const struct state_machine *machine, int state, struct state_machine_transition transition, size_t number) {
  if (transition.action == STATE_MACHINE_REFUSED) {
    struct state_machine_transition accepted = {(int)number + 1, state};
    return accepted;
  }
  if (number == 0) {
    struct state_machine_transition missing = {STATE_MACHINE_MISSING, 0};
    return missing;
  }

  // The numbers from 1 to last_action - 1 are the other actions, and those from
  // last_action on the other states. The entry's own one is left out of each.
  if (number < (size_t)machine->last_action) {
    int action = (int)number;
    transition.action = (action < transition.action) ? action : (action + 1);
    return transition;
  }
  int next_state = (int)(number - (size_t)machine->last_action);
  transition.next_state = (next_state < transition.next_state) ? next_state : (next_state + 1);
  return transition;
}

/** {@inheritdoc} */
size_t state_machine_count_changes(const struct state_machine *machine) {
  if (state_machine_table_is_usable(machine) == 0) {
    return 0;
  }
  // No entry has more changes than this. So the sum below can't go round.
  size_t entry_count = state_machine_table_count_entries(machine);
  size_t most_changes = (size_t)machine->last_action + (size_t)machine->state_count;
  if (entry_count > (SIZE_MAX / most_changes)) {
    return 0;
  }
  struct state_machine_finding finding = state_machine_table_find_problem(machine);
  if (finding.problem != STATE_MACHINE_NO_PROBLEM) {
    return 0;
  }
  size_t change_count = 0;
  for (size_t entry = 0; entry < entry_count; entry++) {
    change_count += count_entry_changes(machine, entry);
  }
  return change_count;
}

/** {@inheritdoc} */
int state_machine_make_change(const struct state_machine *machine, size_t number, struct state_machine_transition *room, size_t room_count, struct state_machine_change *change) {
  size_t change_count = state_machine_count_changes(machine);
  if ((number >= change_count) || (room == NULL) || (change == NULL)) {
    return 1;
  }
  size_t entry_count = state_machine_table_count_entries(machine);
  if ((room_count < entry_count) || (room == machine->table)) {
    return 1;
  }

  size_t entry_number = number;
  size_t entry = find_entry(machine, &entry_number);
  int state = (int)(entry / (size_t)machine->event_count);
  int event = (int)(entry % (size_t)machine->event_count);
  struct state_machine_transition transition = state_machine_table_read(machine, entry);
  struct state_machine_transition changed = change_entry(machine, state, transition, entry_number);

  memcpy(room, machine->table, entry_count * sizeof(struct state_machine_transition));
  room[entry] = changed;
  change->machine = *machine;
  change->machine.table = room;
  change->state = state;
  change->event = event;
  change->transition = changed;
  return 0;
}
