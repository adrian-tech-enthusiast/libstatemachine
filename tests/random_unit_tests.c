#include <stddef.h>
#include <stdio.h>
#include <prng.h>
#include <test.h>
#include "../include/state_machine.h"
#include "random_unit_tests.h"

/**
 * Where the random numbers start: a fixed number makes every run the same.
 */
#define SEED 20261223

/**
 * The number of random tables.
 */
#define TABLE_COUNT 5000

/**
 * The events that each table gets, one after another.
 */
#define STEP_COUNT 40

/**
 * The most states of a table.
 */
#define MAX_STATE_COUNT 6

/**
 * The most events of a table.
 */
#define MAX_EVENT_COUNT 5

/**
 * The fewest steps that must be accepted, and that must be refused: less would mean
 * that they test only one side.
 */
#define MIN_STEP_COUNT 20000

/**
 * A rule of the second version, which stands alone and has no place in a table.
 */
struct rule {

  /**
   * The state that it is for.
   *
   * @var int state.
   */
  int state;

  /**
   * The event that it is for.
   *
   * @var int event.
   */
  int event;

  /**
   * What to do.
   *
   * @var int action.
   */
  int action;

  /**
   * The state after it.
   *
   * @var int next_state.
   */
  int next_state;
};

/**
 * The second version of a machine: a list of rules in any order.
 */
struct rule_list {

  /**
   * The rules.
   *
   * @var struct rule rules[MAX_STATE_COUNT * MAX_EVENT_COUNT].
   */
  struct rule rules[MAX_STATE_COUNT * MAX_EVENT_COUNT];

  /**
   * Their number.
   *
   * @var int rule_count.
   */
  int rule_count;
};

/**
 * Pick a random number.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param int first
 *   The smallest one.
 * @param int last
 *   The largest one.
 *
 * @return int
 *   The number.
 */
static int pick(struct prng *prng, int first, int last) {
  return first + (int)prng_next_below(prng, (uint64_t)(last - first + 1));
}

/**
 * Write a random table, and only the rules that accept into the list, the last one
 * first.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param struct state_machine_transition *transitions
 *   The table, one row after another.
 * @param const struct state_machine *machine
 *   The machine, which has the size of the table.
 * @param struct rule_list *list
 *   The list.
 */
static void write_random_table(struct prng *prng, struct state_machine_transition *transitions, const struct state_machine *machine, struct rule_list *list) {
  list->rule_count = 0;
  int entry_count = machine->state_count * machine->event_count;
  for (int i = entry_count - 1; i >= 0; i--) {
    // One next state in ten is outside of the table.
    int is_outside = (pick(prng, 1, 10) == 1);
    int next_state = pick(prng, 0, machine->state_count - 1);
    if (is_outside != 0) {
      next_state = (pick(prng, 0, 1) == 0) ? -1 : machine->state_count;
    }
    struct state_machine_transition transition = {pick(prng, -2, 6), next_state};
    transitions[i] = transition;
    if (transition.action > 0) {
      struct rule rule = {i / machine->event_count, i % machine->event_count, transition.action, next_state};
      list->rules[list->rule_count] = rule;
      list->rule_count++;
    }
  }
}

/**
 * Take an event with the second version.
 *
 * @param const struct rule_list *list
 *   The rules.
 * @param int *state
 *   The state, which becomes the next one.
 * @param int event
 *   The event.
 *
 * @return int
 *   The action, or STATE_MACHINE_REFUSED when there is no rule for it.
 */
static int follow_rules(const struct rule_list *list, int *state, int event) {
  for (int i = 0; i < list->rule_count; i++) {
    const struct rule *rule = &list->rules[i];
    if ((rule->state == *state) && (rule->event == event)) {
      *state = rule->next_state;
      return rule->action;
    }
  }
  return STATE_MACHINE_REFUSED;
}

/**
 * Give one table random events, some of them outside of it, and compare each step
 * with the second version. After a refused event, another state is picked.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param size_t *accepted_count
 *   Is made larger by the number of steps that both versions accept.
 *
 * @return size_t
 *   The number of steps in which they differ.
 */
static size_t compare_one_table(struct prng *prng, size_t *accepted_count) {
  struct state_machine_transition transitions[MAX_STATE_COUNT * MAX_EVENT_COUNT];
  struct state_machine machine = {.table = &transitions};
  machine.state_count = pick(prng, 1, MAX_STATE_COUNT);
  machine.event_count = pick(prng, 1, MAX_EVENT_COUNT);
  struct rule_list list;
  write_random_table(prng, transitions, &machine, &list);

  size_t difference_count = 0;
  int state = 0;
  for (int i = 0; i < STEP_COUNT; i++) {
    int event = pick(prng, -1, machine.event_count);
    int other_state = state;
    int action = state_machine_step(&machine, &state, event);
    int other_action = follow_rules(&list, &other_state, event);
    difference_count += (action != other_action) || (state != other_state);
    if (other_action == STATE_MACHINE_REFUSED) {
      state = pick(prng, -1, machine.state_count);
    } else {
      (*accepted_count)++;
    }
  }
  return difference_count;
}

/** {@inheritdoc} */
int run_random_unit_tests(void) {
  struct prng prng;
  prng_seed(&prng, SEED);
  size_t accepted_count = 0;
  size_t difference_count = 0;
  for (int i = 0; i < TABLE_COUNT; i++) {
    difference_count += compare_one_table(&prng, &accepted_count);
  }
  size_t refused_count = ((size_t)TABLE_COUNT * STEP_COUNT) - accepted_count;
  printf("Of the steps through %d random tables, %zu are accepted and %zu are refused.\n", TABLE_COUNT, accepted_count, refused_count);
  int failures = unit_test_report("state_machine_step()", (difference_count == 0), "random tables do the same as a list of rules");
  int is_both_sided = (accepted_count >= MIN_STEP_COUNT) && (refused_count >= MIN_STEP_COUNT);
  return failures + unit_test_report("state_machine_step()", is_both_sided, "enough random steps of each kind");
}
