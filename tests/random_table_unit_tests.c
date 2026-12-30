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
 * @file random_table_unit_tests.c
 * @brief The check and the changes of random tables, against second versions that are written in
 *   another way.
 */

#include <stddef.h>
#include <stdio.h>
#include <test.h>
#include "../include/state_machine.h"
#include "random_numbers.h"
#include "random_table_unit_tests.h"

/**
 * Where the random numbers start: a fixed number makes every run the same.
 */
#define SEED 20261224

/**
 * The number of random tables.
 */
#define TABLE_COUNT 12000

/**
 * The most states of a table.
 */
#define MAX_STATE_COUNT 5

/**
 * The most events of a table.
 */
#define MAX_EVENT_COUNT 4

/**
 * The most entries of a table.
 */
#define MAX_ENTRY_COUNT (MAX_STATE_COUNT * MAX_EVENT_COUNT)

/**
 * The largest action of a table.
 */
#define MAX_LAST_ACTION 3

/**
 * The number of problems, together with STATE_MACHINE_NO_PROBLEM.
 */
#define PROBLEM_COUNT 7

/**
 * The fewest tables that must have each problem, and that must have none.
 */
#define MIN_TABLE_COUNT 200

/**
 * A random machine with its table and its ends.
 */
struct random_machine {

  /**
   * The table, one row after another.
   *
   * @var struct state_machine_transition transitions[MAX_ENTRY_COUNT].
   */
  struct state_machine_transition transitions[MAX_ENTRY_COUNT];

  /**
   * The machine.
   *
   * @var struct state_machine machine.
   */
  struct state_machine machine;

  /**
   * The number of entries.
   *
   * @var int entry_count.
   */
  int entry_count;

  /**
   * The ends, which can be the same one.
   *
   * @var int end_states[2].
   */
  int end_states[2];
};

/**
 * Which changes of a table there are: a 1 for each entry, action and next state.
 */
struct change_marks {

  /**
   * The marks.
   *
   * @var unsigned char marks[MAX_ENTRY_COUNT][MAX_LAST_ACTION + 1][MAX_STATE_COUNT].
   */
  unsigned char marks[MAX_ENTRY_COUNT][MAX_LAST_ACTION + 1][MAX_STATE_COUNT];
};

/**
 * What the random tables gave.
 */
struct table_tally {

  /**
   * How many tables have each problem.
   *
   * @var size_t problem_counts[PROBLEM_COUNT].
   */
  size_t problem_counts[PROBLEM_COUNT];

  /**
   * The tables in which the check finds something else.
   *
   * @var size_t wrong_finding_count.
   */
  size_t wrong_finding_count;

  /**
   * The tables whose changes are wrong.
   *
   * @var size_t wrong_change_count.
   */
  size_t wrong_change_count;
};

/**
 * Pick an entry with any numbers, also wrong ones.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param const struct state_machine *machine
 *   The machine, with its numbers.
 *
 * @return struct state_machine_transition
 *   The entry.
 */
static struct state_machine_transition pick_any_entry(struct prng *prng, const struct state_machine *machine) {
  struct state_machine_transition transition;
  transition.action = pick_number(prng, -2, machine->last_action + 1);
  transition.next_state = pick_number(prng, -1, machine->state_count);
  return transition;
}

/**
 * Pick a right entry. One in six refuses.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param const struct state_machine *machine
 *   The machine, with its numbers.
 *
 * @return struct state_machine_transition
 *   The entry.
 */
static struct state_machine_transition pick_right_entry(struct prng *prng, const struct state_machine *machine) {
  struct state_machine_transition transition = {STATE_MACHINE_REFUSED, 0};
  if (pick_number(prng, 1, 6) > 1) {
    transition.action = pick_number(prng, 1, machine->last_action);
    transition.next_state = pick_number(prng, 0, machine->state_count - 1);
  }
  return transition;
}

/**
 * Fill a machine with random numbers. One table in three has any numbers in its
 * entries, and the others only right ones.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param struct random_machine *random
 *   The machine, which must stay where it is.
 */
static void fill_machine(struct prng *prng, struct random_machine *random) {
  struct state_machine *machine = &random->machine;
  machine->table = &random->transitions;
  machine->state_count = pick_number(prng, 1, MAX_STATE_COUNT);
  machine->event_count = pick_number(prng, 1, MAX_EVENT_COUNT);
  machine->last_action = pick_number(prng, 1, MAX_LAST_ACTION);
  machine->end_states = random->end_states;
  machine->end_count = pick_number(prng, 1, 2);
  random->end_states[0] = pick_number(prng, 0, machine->state_count - 1);
  random->end_states[1] = pick_number(prng, 0, machine->state_count - 1);

  random->entry_count = machine->state_count * machine->event_count;
  int is_any = (pick_number(prng, 1, 3) == 1);
  for (int i = 0; i < random->entry_count; i++) {
    random->transitions[i] = (is_any != 0) ? pick_any_entry(prng, machine) : pick_right_entry(prng, machine);
  }
}

/**
 * Find what is wrong with one entry, with the rules in another order than the library
 * has them.
 *
 * @param const struct state_machine *machine
 *   The machine, with its numbers.
 * @param struct state_machine_transition transition
 *   The entry.
 *
 * @return enum state_machine_problem
 *   The problem, or STATE_MACHINE_NO_PROBLEM.
 */
static enum state_machine_problem find_entry_problem(const struct state_machine *machine, struct state_machine_transition transition) {
  if (transition.action >= 1 && transition.action <= machine->last_action) {
    int is_state = transition.next_state >= 0 && transition.next_state < machine->state_count;
    return (is_state != 0) ? STATE_MACHINE_NO_PROBLEM : STATE_MACHINE_NEXT_STATE_OUTSIDE;
  }
  if (transition.action == STATE_MACHINE_MISSING) {
    return STATE_MACHINE_ENTRY_MISSING;
  }
  return (transition.action == STATE_MACHINE_REFUSED) ? STATE_MACHINE_NO_PROBLEM : STATE_MACHINE_ACTION_OUTSIDE;
}

/**
 * Find the first wrong entry.
 *
 * @param const struct random_machine *random
 *   The machine.
 *
 * @return struct state_machine_finding
 *   The problem, or STATE_MACHINE_NO_PROBLEM.
 */
static struct state_machine_finding find_wrong_entry(const struct random_machine *random) {
  struct state_machine_finding finding = {STATE_MACHINE_NO_PROBLEM, -1, -1};
  int event_count = random->machine.event_count;

  // From the last entry to the first one, so that the first one counts.
  for (int i = random->entry_count - 1; i >= 0; i--) {
    enum state_machine_problem problem = find_entry_problem(&random->machine, random->transitions[i]);
    if (problem != STATE_MACHINE_NO_PROBLEM) {
      finding = (struct state_machine_finding){problem, i / event_count, i % event_count};
    }
  }
  return finding;
}

/**
 * Join the ways that go through one state: from any state to it, and on from it.
 *
 * @param int ways[MAX_STATE_COUNT][MAX_STATE_COUNT]
 *   1 where a way leads from the first state to the second.
 * @param int middle
 *   The state.
 */
static void join_ways(int ways[MAX_STATE_COUNT][MAX_STATE_COUNT], int middle) {
  for (int from = 0; from < MAX_STATE_COUNT; from++) {
    for (int to = 0; to < MAX_STATE_COUNT; to++) {
      if (ways[from][middle] == 1 && ways[middle][to] == 1) {
        ways[from][to] = 1;
      }
    }
  }
}

/**
 * Find all ways between two states, over any number of steps.
 *
 * @param const struct random_machine *random
 *   The machine, whose entries are right.
 * @param int ways[MAX_STATE_COUNT][MAX_STATE_COUNT]
 *   Is set to 1 where a way leads from the first state to the second. It must be 0
 *   everywhere before.
 */
static void find_ways(const struct random_machine *random, int ways[MAX_STATE_COUNT][MAX_STATE_COUNT]) {
  for (int i = 0; i < MAX_STATE_COUNT; i++) {
    ways[i][i] = 1;
  }
  for (int i = 0; i < random->entry_count; i++) {
    if (random->transitions[i].action > 0) {
      ways[i / random->machine.event_count][random->transitions[i].next_state] = 1;
    }
  }
  for (int middle = 0; middle < MAX_STATE_COUNT; middle++) {
    join_ways(ways, middle);
  }
}

/**
 * Tell whether a way leads from a state to an end.
 *
 * @param const struct random_machine *random
 *   The machine.
 * @param const int *ways
 *   The row of the state: 1 for each state that it leads to.
 *
 * @return int
 *   1 when one does; otherwise 0.
 */
static int leads_to_end(const struct random_machine *random, const int *ways) {
  if (ways[random->end_states[0]] == 1) {
    return 1;
  }
  return random->machine.end_count == 2 && ways[random->end_states[1]] == 1;
}

/**
 * Find the first problem, with a square of all ways between two states.
 *
 * @param const struct random_machine *random
 *   The machine.
 *
 * @return struct state_machine_finding
 *   The problem, or STATE_MACHINE_NO_PROBLEM.
 */
static struct state_machine_finding find_problem(const struct random_machine *random) {
  struct state_machine_finding finding = find_wrong_entry(random);
  if (finding.problem != STATE_MACHINE_NO_PROBLEM) {
    return finding;
  }
  int ways[MAX_STATE_COUNT][MAX_STATE_COUNT] = {{0}};
  find_ways(random, ways);

  // The last look counts, so the states that are never reached come after the others.
  for (int i = random->machine.state_count - 1; i >= 0; i--) {
    if (!leads_to_end(random, ways[i])) {
      finding = (struct state_machine_finding){STATE_MACHINE_NO_WAY_TO_AN_END, i, -1};
    }
  }
  for (int i = random->machine.state_count - 1; i >= 0; i--) {
    if (ways[0][i] == 0) {
      finding = (struct state_machine_finding){STATE_MACHINE_NEVER_REACHED, i, -1};
    }
  }
  return finding;
}

/**
 * Tell whether an entry with these numbers is one of the changes.
 *
 * @param const struct random_machine *random
 *   The machine.
 * @param int entry
 *   The number of the entry.
 * @param int action
 *   The action after the change.
 * @param int next_state
 *   The next state after it.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_change(const struct random_machine *random, int entry, int action, int next_state) {
  struct state_machine_transition transition = random->transitions[entry];
  if (transition.action == STATE_MACHINE_REFUSED) {
    return action > 0 && next_state == (entry / random->machine.event_count);
  }
  if (action == STATE_MACHINE_MISSING) {
    return next_state == 0;
  }

  // Exactly one of the two is another one.
  return (action != transition.action) != (next_state != transition.next_state);
}

/**
 * Tell whether a copy of the table differs from it in one entry, and only there.
 *
 * @param const struct random_machine *random
 *   The machine with the table.
 * @param const struct state_machine_transition *entries
 *   The copy.
 * @param int changed_entry
 *   The number of the entry.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
static int differs_only_at(const struct random_machine *random, const struct state_machine_transition *entries, int changed_entry) {
  for (int i = 0; i < random->entry_count; i++) {
    struct state_machine_transition before = random->transitions[i];
    int is_different = entries[i].action != before.action || entries[i].next_state != before.next_state;
    int is_changed = (i == changed_entry);
    if (is_different != is_changed) {
      return 0;
    }
  }
  return 1;
}

/**
 * Make one change, and mark it.
 *
 * @param const struct random_machine *random
 *   The machine.
 * @param size_t number
 *   The number of the change.
 * @param struct change_marks *made
 *   The changes that are made so far.
 *
 * @return int
 *   1 when exactly the entry that it names is another one, and the change is new;
 *   otherwise 0.
 */
static int mark_change(const struct random_machine *random, size_t number, struct change_marks *made) {
  struct state_machine_transition entries[MAX_ENTRY_COUNT];
  const struct state_machine_room room = {.entries = entries, .entry_count = MAX_ENTRY_COUNT};
  struct state_machine_change change;
  int status = state_machine_make_change(&random->machine, number, &room, &change);
  if (status != 0) {
    return 0;
  }
  int entry = (change.state * random->machine.event_count) + change.event;
  if (!differs_only_at(random, entries, entry)) {
    return 0;
  }
  unsigned char *mark = &made->marks[entry][entries[entry].action][entries[entry].next_state];
  int is_new = (*mark == 0);
  *mark = 1;
  return is_new;
}

/**
 * Tell whether the marked changes are all that there are.
 *
 * @param const struct random_machine *random
 *   The machine.
 * @param const struct change_marks *made
 *   The marks.
 *
 * @return int
 *   1 when none is left out, and none is there that is no change; otherwise 0.
 */
static int has_every_change(const struct random_machine *random, const struct change_marks *made) {
  int action_count = random->machine.last_action + 1;
  int state_count = random->machine.state_count;
  int choice_count = random->entry_count * action_count * state_count;
  for (int i = 0; i < choice_count; i++) {
    int next_state = i % state_count;
    int action = (i / state_count) % action_count;
    int entry = i / state_count / action_count;
    int is_expected = is_change(random, entry, action, next_state);
    if (made->marks[entry][action][next_state] != is_expected) {
      return 0;
    }
  }
  return 1;
}

/**
 * Make every change of a table, and compare them with all that there are.
 *
 * @param const struct random_machine *random
 *   The machine. When an entry of it is wrong, it should have no changes.
 *
 * @return int
 *   1 when none is wrong, none comes twice, and none is left out; otherwise 0.
 */
static int has_right_changes(const struct random_machine *random) {
  size_t change_count = state_machine_count_changes(&random->machine);
  struct state_machine_finding wrong_entry = find_wrong_entry(random);
  if (wrong_entry.problem != STATE_MACHINE_NO_PROBLEM) {
    return change_count == 0;
  }
  struct change_marks made = {{{{0}}}};
  for (size_t i = 0; i < change_count; i++) {
    if (!mark_change(random, i, &made)) {
      return 0;
    }
  }
  return has_every_change(random, &made);
}

/**
 * Check one random table and its changes.
 *
 * @param struct prng *prng
 *   The random numbers.
 * @param struct table_tally *tally
 *   What the tables gave so far.
 */
static void try_random_table(struct prng *prng, struct table_tally *tally) {
  struct random_machine random;
  fill_machine(prng, &random);
  unsigned char marks[MAX_STATE_COUNT];
  struct state_machine_finding finding = state_machine_check(&random.machine, marks, sizeof(marks));
  struct state_machine_finding expected = find_problem(&random);
  tally->problem_counts[expected.problem]++;
  if (finding.problem != expected.problem || finding.state != expected.state || finding.event != expected.event) {
    tally->wrong_finding_count++;
  }
  if (!has_right_changes(&random)) {
    tally->wrong_change_count++;
  }
}

/**
 * Print how many tables have each problem, and check that they are enough.
 *
 * @param const struct table_tally *tally
 *   What the tables gave.
 *
 * @return int
 *   0 when the check passed, otherwise 1.
 */
static int check_problem_counts(const struct table_tally *tally) {
  int is_each_there = 1;
  printf("Of %d random tables, this many have the problems 0 to %d:", TABLE_COUNT, PROBLEM_COUNT - 1);
  for (int i = 0; i < PROBLEM_COUNT; i++) {
    printf(" %zu", tally->problem_counts[i]);
    if (i != STATE_MACHINE_NOT_CHECKED && tally->problem_counts[i] < MIN_TABLE_COUNT) {
      is_each_there = 0;
    }
  }
  printf("\n");
  return unit_test_report("state_machine_check()", is_each_there, "enough random tables with each problem");
}

/** {@inheritdoc} */
int run_random_table_unit_tests(void) {
  struct prng *prng = prng_create(SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", 0, "there is memory for the random numbers");
  }
  struct table_tally tally = {.wrong_finding_count = 0, .wrong_change_count = 0};
  for (int i = 0; i < TABLE_COUNT; i++) {
    try_random_table(prng, &tally);
  }
  prng_destroy(prng);
  int failures = unit_test_report("state_machine_check()", tally.wrong_finding_count == 0, "random tables have the problem that a square of ways finds");
  failures += unit_test_report("state_machine_make_change()", tally.wrong_change_count == 0, "random tables have every change once, and no other");
  return failures + check_problem_counts(&tally);
}
