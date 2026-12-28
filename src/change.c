/**
 * @file change.c
 * @brief Count the changes of a table, and make one of them in a copy, so that the tests of a
 *   program can show that they notice it.
 */

#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include "memory.h"
#include "table.h"

/**
 * A change, by the entry that it is about.
 */
struct entry_change {

  /**
   * The number of the entry.
   *
   * @var size_t entry.
   */
  size_t entry;

  /**
   * The number of the change among those of the entry, from 0.
   *
   * - An entry that accepts: 0 makes it missing. The next last_action - 1 numbers give it
   *   each other action, and the last state_count - 1 each other next state, both from
   *   the smallest one up.
   * - An event that is refused on purpose: the number n gives it the action n + 1, up to
   *   last_action, and the state stays the same.
   *
   * @var size_t number.
   */
  size_t number;
};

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
  struct state_machine_transition transition = state_machine_internal_table_read(machine, entry);
  if (transition.action == STATE_MACHINE_REFUSED) {
    return (size_t)machine->last_action;
  }

  // It is missing, or has another action, or goes to another state.
  size_t other_action_count = (size_t)machine->last_action - 1;
  size_t other_state_count = (size_t)machine->state_count - 1;
  return 1 + other_action_count + other_state_count;
}

/**
 * Tell whether a size_t can hold the number of all changes.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
static int changes_fit_into_size(const struct state_machine *machine) {
  // No entry has more changes than this.
  size_t most_changes = (size_t)machine->last_action + (size_t)machine->state_count;
  size_t entry_count = state_machine_internal_table_count_entries(machine);
  return entry_count <= SIZE_MAX / most_changes;
}

/**
 * Tell whether every entry of a table is right.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int has_right_entries(const struct state_machine *machine) {
  struct state_machine_finding finding = state_machine_internal_table_find_problem(machine);
  return finding.problem == STATE_MACHINE_NO_PROBLEM;
}

/**
 * Find the entry that a change is about.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param size_t number
 *   The number of the change in the whole table, below the number of all changes.
 *
 * @return struct entry_change
 *   The entry, and the number of the change among its own.
 */
static struct entry_change find_entry_change(const struct state_machine *machine, size_t number) {
  struct entry_change change = {.entry = 0, .number = number};
  size_t own_count = count_entry_changes(machine, change.entry);
  while (change.number >= own_count) {
    change.number -= own_count;
    change.entry++;
    own_count = count_entry_changes(machine, change.entry);
  }
  return change;
}

/**
 * Give one of the numbers that an entry doesn't have.
 *
 * @param int number
 *   Which one, counted without the entry's own number.
 * @param int own_number
 *   The number that the entry has.
 *
 * @return int
 *   The number, never the entry's own.
 */
static int skip_own_number(int number, int own_number) {
  return (number < own_number) ? number : (number + 1);
}

/**
 * Change an entry in one way.
 *
 * @param const struct state_machine *machine
 *   The machine, whose entries are right.
 * @param const struct entry_change *change
 *   The change.
 *
 * @return struct state_machine_transition
 *   The changed entry.
 */
static struct state_machine_transition change_entry(const struct state_machine *machine, const struct entry_change *change) {
  struct state_machine_transition transition = state_machine_internal_table_read(machine, change->entry);
  size_t last_action = (size_t)machine->last_action;
  if (transition.action == STATE_MACHINE_REFUSED) {
    struct state_machine_place place = state_machine_internal_table_find_place(machine, change->entry);
    transition.action = (int)change->number + 1;
    transition.next_state = place.state;
  } else if (change->number == 0) {
    transition.action = STATE_MACHINE_MISSING;
    transition.next_state = 0;
  } else if (change->number < last_action) {
    transition.action = skip_own_number((int)change->number, transition.action);
  } else {
    int number = (int)(change->number - last_action);
    transition.next_state = skip_own_number(number, transition.next_state);
  }
  return transition;
}

/**
 * Tell whether a room can take a copy of a table.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param const struct state_machine_room *room
 *   The room, or NULL.
 *
 * @return int
 *   1 when it can; otherwise 0, also when it shares memory with the machine, its
 *   table or its ends.
 */
static int room_can_take_table(const struct state_machine *machine, const struct state_machine_room *room) {
  if (room == NULL || room->entries == NULL) {
    return 0;
  }
  if (room->entry_count < state_machine_internal_table_count_entries(machine)) {
    return 0;
  }
  size_t table_size = state_machine_internal_table_size(machine);
  return !state_machine_internal_shares_memory(machine, room->entries, table_size);
}

/**
 * Tell whether a change can be written without destroying the machine, its table, its
 * ends or the copy.
 *
 * @param const struct state_machine *machine
 *   A machine that is usable.
 * @param const struct state_machine_room *room
 *   The room, which can take the table.
 * @param const struct state_machine_change *change
 *   The change, or NULL.
 *
 * @return int
 *   1 when it can; otherwise 0.
 */
static int change_can_be_written(const struct state_machine *machine, const struct state_machine_room *room, const struct state_machine_change *change) {
  if (change == NULL || state_machine_internal_shares_memory(machine, change, sizeof(*change))) {
    return 0;
  }
  size_t table_size = state_machine_internal_table_size(machine);
  return !allocator_blocks_overlap(change, sizeof(*change), room->entries, table_size);
}

/** {@inheritdoc} */
size_t state_machine_count_changes(const struct state_machine *machine) {
  if (!state_machine_internal_table_is_usable(machine) || !changes_fit_into_size(machine) || !has_right_entries(machine)) {
    return 0;
  }
  size_t change_count = 0;
  size_t entry_count = state_machine_internal_table_count_entries(machine);
  for (size_t entry = 0; entry < entry_count; entry++) {
    change_count += count_entry_changes(machine, entry);
  }
  return change_count;
}

/** {@inheritdoc} */
int state_machine_make_change(const struct state_machine *machine, size_t number, const struct state_machine_room *room, struct state_machine_change *change) {
  size_t change_count = state_machine_count_changes(machine);
  if (number >= change_count || !room_can_take_table(machine, room) || !change_can_be_written(machine, room, change)) {
    return 1;
  }
  struct entry_change entry_change = find_entry_change(machine, number);
  struct state_machine_place place = state_machine_internal_table_find_place(machine, entry_change.entry);
  struct state_machine_transition changed = change_entry(machine, &entry_change);

  // The struct of the room can itself lie in the entries. The copy then writes over it,
  // so the address of the entries is read before.
  struct state_machine_transition *entries = room->entries;
  size_t table_size = state_machine_internal_table_size(machine);
  memcpy(entries, machine->table, table_size);
  entries[entry_change.entry] = changed;
  change->machine = *machine;
  change->machine.table = entries;
  change->state = place.state;
  change->event = place.event;
  change->transition = changed;
  return 0;
}
