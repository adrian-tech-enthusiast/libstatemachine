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

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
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
   * @var size_t state.
   */
  size_t state;

  /**
   * The event that it is for.
   *
   * @var size_t event.
   */
  size_t event;

  /**
   * What to do.
   *
   * @var int action.
   */
  int action;

  /**
   * The state after it.
   *
   * @var size_t next_state.
   */
  size_t next_state;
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
   * @var size_t rule_count.
   */
  size_t rule_count;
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
 * @param size_t state_count
 *   The number of states.
 *
 * @return struct state_machine_transition
 *   The entry.
 */
static struct state_machine_transition pick_transition(struct prng *prng, size_t state_count) {
  bool is_outside = (pick_number(prng, 1, 10) == 1);
  struct state_machine_transition transition;
  transition.next_state = pick_size(prng, 0, state_count - 1);
  if (is_outside) {
    transition.next_state = (pick_number(prng, 0, 1) == 0) ? SIZE_MAX : state_count;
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
  size_t entry_count = machine->state_count * machine->event_count;
  for (size_t i = entry_count; i > 0; i--) {
    size_t entry = i - 1;
    struct state_machine_transition transition = pick_transition(prng, machine->state_count);
    transitions[entry] = transition;
    if (transition.action > 0) {
      struct rule rule = {entry / machine->event_count, entry % machine->event_count, transition.action, transition.next_state};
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
 * @param size_t event
 *   The event.
 * @param size_t *state
 *   The state, which becomes the next one.
 *
 * @return int
 *   The action, or STATE_MACHINE_REFUSED when there is no rule for it.
 */
static int follow_rules(const struct rule_list *list, size_t event, size_t *state) {
  for (size_t i = 0; i < list->rule_count; i++) {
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
 * @param size_t state
 *   The state.
 * @param struct step_tally *tally
 *   What the steps gave so far.
 *
 * @return size_t
 *   The state after it. After a refused event, that is any one, also outside of the
 *   table.
 */
static size_t compare_step(struct prng *prng, const struct state_machine *machine, const struct rule_list *list, size_t state, struct step_tally *tally) {
  size_t event = pick_size(prng, 0, machine->event_count + 1);
  size_t other_state = state;
  int action = state_machine_step(machine, event, &state);
  int other_action = follow_rules(list, event, &other_state);
  if (action != other_action || state != other_state) {
    tally->difference_count++;
  }
  if (other_action == STATE_MACHINE_REFUSED) {
    return pick_size(prng, 0, machine->state_count + 1);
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
  struct state_machine machine = {.first = transitions};
  machine.state_count = pick_size(prng, 1, MAX_STATE_COUNT);
  machine.event_count = pick_size(prng, 1, MAX_EVENT_COUNT);
  machine.table_size = machine.state_count * machine.event_count * sizeof(transitions[0]);
  struct rule_list list;
  write_random_table(prng, transitions, &machine, &list);

  size_t state = 0;
  for (size_t i = 0; i < STEP_COUNT; i++) {
    state = compare_step(prng, &machine, &list, state, tally);
  }
}

/** {@inheritdoc} */
size_t run_random_unit_tests(void) {
  struct prng *prng = prng_create(SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", "there is memory for the random numbers", false);
  }
  struct step_tally tally = {0, 0};
  for (size_t i = 0; i < TABLE_COUNT; i++) {
    compare_table(prng, &tally);
  }
  prng_destroy(prng);
  size_t accepted_count = tally.accepted_count;
  size_t refused_count = ((size_t)TABLE_COUNT * STEP_COUNT) - accepted_count;
  printf("Of the steps through %d random tables, %zu are accepted and %zu are refused.\n", TABLE_COUNT, accepted_count, refused_count);
  size_t failures = unit_test_report("state_machine_step()", "random tables do the same as a list of rules", tally.difference_count == 0);
  bool is_both_sided = accepted_count >= MIN_STEP_COUNT && refused_count >= MIN_STEP_COUNT;
  return failures + unit_test_report("state_machine_step()", "enough random steps of each kind", is_both_sided);
}
