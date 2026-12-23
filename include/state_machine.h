/**
 * @file state_machine.h
 * @brief A finite-state machine as a table: a state and an event say what to do,
 *   and which state comes next.
 *
 * The program writes the table and does what each action says. The library finds
 * the entry, and knows the states, the events and the actions as numbers only.
 *
 * - **What the table doesn't allow is refused.** C fills an entry that somebody
 *   forgot with zeros, and zeros refuse.
 * - **A machine holds no state.** The state is a variable of the program. So a
 *   machine can be const, and many runs and threads can share it.
 * - **Nothing is allocated, and nothing is printed.**
 *
 * The program numbers its states and events from 0, and its actions from 1, best
 * with an enum for each.
 */
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stddef.h>

/**
 * The action of an entry that the table doesn't have, which refuses the event. C
 * gives it to each entry that nobody wrote.
 */
#define STATE_MACHINE_MISSING 0

/**
 * The action of an event that is refused on purpose.
 */
#define STATE_MACHINE_REFUSED (-1)

/**
 * An entry of the table: what a state does with an event.
 */
struct state_machine_transition {

  /**
   * An action of the program, from 1. With STATE_MACHINE_MISSING,
   * STATE_MACHINE_REFUSED or any other number below 1, the event is refused.
   *
   * @var int action.
   */
  int action;

  /**
   * The state that comes next. Nothing reads it when the event is refused.
   *
   * @var int next_state.
   */
  int next_state;
};

/**
 * A machine: a table and its size.
 */
struct state_machine {

  /**
   * The address of the whole table: &transitions for an array
   * struct state_machine_transition transitions[STATE_COUNT][EVENT_COUNT].
   *
   * The compiler takes any other address too, and then the machine reads what is
   * there.
   *
   * @var const void *table.
   */
  const void *table;

  /**
   * The number of states. They are 0 to state_count - 1, and a machine starts in
   * state 0.
   *
   * @var int state_count.
   */
  int state_count;

  /**
   * The number of events. They are 0 to event_count - 1.
   *
   * @var int event_count.
   */
  int event_count;
};

/**
 * Find what a state does with an event.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param int state
 *   The state.
 * @param int event
 *   The event.
 *
 * @return const struct state_machine_transition*
 *   The entry of the table. NULL when it refuses the event, when the state or the
 *   event is outside of the table, or when there is no machine or no table.
 */
static inline const struct state_machine_transition *state_machine_find(const struct state_machine *machine, int state, int event) {
  if ((machine == NULL) || (machine->table == NULL)) {
    return NULL;
  }
  if ((state < 0) || (state >= machine->state_count)) {
    return NULL;
  }
  if ((event < 0) || (event >= machine->event_count)) {
    return NULL;
  }

  // C lets no pointer to an entry go on from one row into the next. The bytes of
  // the whole table can be counted through, so the place is found with them.
  size_t position = ((size_t)state * (size_t)machine->event_count) + (size_t)event;
  const unsigned char *bytes = machine->table;
  const void *place = bytes + (position * sizeof(struct state_machine_transition));
  const struct state_machine_transition *transition = place;
  if (transition->action < 1) {
    return NULL;
  }
  return transition;
}

/**
 * Take an event: go to the next state, and tell what to do.
 *
 * The next state is taken from the table as it is. When it is outside of the table,
 * every later event is refused, and nothing outside is read. But a program that uses
 * the state as an index of its own array would read outside of that one. So check
 * your table once, in your tests.
 *
 * @param const struct state_machine *machine
 *   The machine.
 * @param int *state
 *   The state, which becomes the next one. It stays when the event is refused.
 * @param int event
 *   The event.
 *
 * @return int
 *   The action, from 1; or STATE_MACHINE_REFUSED when state_machine_find() gives
 *   NULL, or the state is NULL.
 */
static inline int state_machine_step(const struct state_machine *machine, int *state, int event) {
  if (state == NULL) {
    return STATE_MACHINE_REFUSED;
  }
  const struct state_machine_transition *transition = state_machine_find(machine, *state, event);
  if (transition == NULL) {
    return STATE_MACHINE_REFUSED;
  }
  *state = transition->next_state;
  return transition->action;
}

#endif // STATE_MACHINE_H
