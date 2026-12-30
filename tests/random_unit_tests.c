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
 * @file random_unit_tests.c
 * @brief Steps through random tables, against a list of rules.
 */

#include <stddef.h>
#include <stdio.h>
#include <prng.h>
#include <test.h>
#include "../include/state_machine.h"
#include "random_numbers.h"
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
 * What the random steps gave.
 */
struct step_tally {

  /**
   * The steps that both versions accept.
   *
   * @var size_t accepted_count.
   */
  size_t accepted_count;

  /**
   * The steps in which they differ.
   *
   * @var size_t difference_count.
   */
  size_t difference_count;
};

/**
 * Pick a random entry. One next state in ten is outside of the table.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param int state_count
 *   The number of states.
 *
 * @return struct state_machine_transition
 *   The entry.
 */
static struct state_machine_transition pick_transition(struct prng *prng, int state_count) {
  int is_outside = (pick_number(prng, 1, 10) == 1);
  struct state_machine_transition transition;
  transition.next_state = pick_number(prng, 0, state_count - 1);
  if (is_outside != 0) {
    transition.next_state = (pick_number(prng, 0, 1) == 0) ? -1 : state_count;
  }
  transition.action = pick_number(prng, -2, 6);
  return transition;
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
    struct state_machine_transition transition = pick_transition(prng, machine->state_count);
    transitions[i] = transition;
    if (transition.action > 0) {
      struct rule rule = {i / machine->event_count, i % machine->event_count, transition.action, transition.next_state};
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
    if (rule->state == *state && rule->event == event) {
      *state = rule->next_state;
      return rule->action;
    }
  }
  return STATE_MACHINE_REFUSED;
}

/**
 * Take one random event with both versions. It can be outside of the table.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param const struct state_machine *machine
 *   The machine.
 * @param const struct rule_list *list
 *   The same machine as a list of rules.
 * @param int state
 *   The state.
 * @param struct step_tally *tally
 *   What the steps gave so far.
 *
 * @return int
 *   The state after it. After a refused event, that is any one, also outside of the
 *   table.
 */
static int compare_step(struct prng *prng, const struct state_machine *machine, const struct rule_list *list, int state, struct step_tally *tally) {
  int event = pick_number(prng, -1, machine->event_count);
  int other_state = state;
  int action = state_machine_step(machine, &state, event);
  int other_action = follow_rules(list, &other_state, event);
  if (action != other_action || state != other_state) {
    tally->difference_count++;
  }
  if (other_action == STATE_MACHINE_REFUSED) {
    return pick_number(prng, -1, machine->state_count);
  }
  tally->accepted_count++;
  return state;
}

/**
 * Give one random table random events, one after another.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param struct step_tally *tally
 *   What the steps gave so far.
 */
static void compare_table(struct prng *prng, struct step_tally *tally) {
  struct state_machine_transition transitions[MAX_STATE_COUNT * MAX_EVENT_COUNT];
  struct state_machine machine = {.table = &transitions};
  machine.state_count = pick_number(prng, 1, MAX_STATE_COUNT);
  machine.event_count = pick_number(prng, 1, MAX_EVENT_COUNT);
  struct rule_list list;
  write_random_table(prng, transitions, &machine, &list);

  int state = 0;
  for (int i = 0; i < STEP_COUNT; i++) {
    state = compare_step(prng, &machine, &list, state, tally);
  }
}

/** {@inheritdoc} */
int run_random_unit_tests(void) {
  struct prng *prng = prng_create(SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", 0, "there is memory for the random numbers");
  }
  struct step_tally tally = {0, 0};
  for (int i = 0; i < TABLE_COUNT; i++) {
    compare_table(prng, &tally);
  }
  prng_destroy(prng);
  size_t accepted_count = tally.accepted_count;
  size_t refused_count = ((size_t)TABLE_COUNT * STEP_COUNT) - accepted_count;
  printf("Of the steps through %d random tables, %zu are accepted and %zu are refused.\n", TABLE_COUNT, accepted_count, refused_count);
  int failures = unit_test_report("state_machine_step()", tally.difference_count == 0, "random tables do the same as a list of rules");
  int is_both_sided = accepted_count >= MIN_STEP_COUNT && refused_count >= MIN_STEP_COUNT;
  return failures + unit_test_report("state_machine_step()", is_both_sided, "enough random steps of each kind");
}
