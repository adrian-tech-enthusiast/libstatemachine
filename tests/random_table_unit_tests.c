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

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <test.h>
#include "../include/state_machine_check.h"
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
 * The number of problems, together with STATE_MACHINE_OK.
 */
#define PROBLEM_COUNT (STATE_MACHINE_NO_WAY_TO_AN_END + 1)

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
   * @var size_t entry_count.
   */
  size_t entry_count;

  /**
   * The ends, which can be the same one.
   *
   * @var size_t end_states[2].
   */
  size_t end_states[2];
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

  /**
   * The machine whose table is changed.
   *
   * @var const struct random_machine *random.
   */
  const struct random_machine *random;

  /**
   * How many machines came so far, also the one as it is.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * How often the machine came as it is.
   *
   * @var size_t whole_count.
   */
  size_t whole_count;

  /**
   * How many of them had no change, more than one, or one that came before.
   *
   * @var size_t wrong_count.
   */
  size_t wrong_count;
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
  transition.next_state = pick_size(prng, 0, machine->state_count + 1);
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
    transition.next_state = pick_size(prng, 0, machine->state_count - 1);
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
  machine->first = random->transitions;
  machine->state_count = pick_size(prng, 1, MAX_STATE_COUNT);
  machine->event_count = pick_size(prng, 1, MAX_EVENT_COUNT);
  machine->last_action = pick_number(prng, 1, MAX_LAST_ACTION);
  machine->end_states = random->end_states;
  machine->end_count = (machine->state_count == 1) ? 1 : pick_size(prng, 1, 2);
  random->end_states[0] = pick_size(prng, 0, machine->state_count - 1);
  random->end_states[1] = pick_size(prng, 0, machine->state_count - 1);

  random->entry_count = machine->state_count * machine->event_count;
  machine->table_size = random->entry_count * sizeof(random->transitions[0]);
  bool is_any = (pick_number(prng, 1, 3) == 1);
  for (size_t i = 0; i < random->entry_count; i++) {
    random->transitions[i] = is_any ? pick_any_entry(prng, machine) : pick_right_entry(prng, machine);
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
 * @return enum state_machine_status
 *   The problem, or STATE_MACHINE_OK.
 */
static enum state_machine_status find_entry_problem(const struct state_machine *machine, struct state_machine_transition transition) {
  if (transition.action >= 1 && transition.action <= machine->last_action) {
    bool is_state = (transition.next_state < machine->state_count);
    return is_state ? STATE_MACHINE_OK : STATE_MACHINE_NEXT_STATE_OUTSIDE;
  }
  if (transition.action == STATE_MACHINE_MISSING) {
    return STATE_MACHINE_ENTRY_MISSING;
  }
  return (transition.action == STATE_MACHINE_REFUSED) ? STATE_MACHINE_OK : STATE_MACHINE_ACTION_OUTSIDE;
}

/**
 * Find the first wrong entry.
 *
 * @param const struct random_machine *random
 *   The machine.
 *
 * @return struct state_machine_finding
 *   The problem, or STATE_MACHINE_OK.
 */
static struct state_machine_finding find_wrong_entry(const struct random_machine *random) {
  struct state_machine_finding finding = {.status = STATE_MACHINE_OK, .state = STATE_MACHINE_NONE, .event = STATE_MACHINE_NONE};
  size_t event_count = random->machine.event_count;

  // From the last entry to the first one, so that the first one counts.
  for (size_t i = random->entry_count; i > 0; i--) {
    size_t entry = i - 1;
    enum state_machine_status problem = find_entry_problem(&random->machine, random->transitions[entry]);
    if (problem != STATE_MACHINE_OK) {
      finding = (struct state_machine_finding){.status = problem, .state = entry / event_count, .event = entry % event_count};
    }
  }
  return finding;
}

/**
 * Join the ways that go through one state: from any state to it, and on from it.
 *
 * @param bool ways[MAX_STATE_COUNT][MAX_STATE_COUNT]
 *   True where a way leads from the first state to the second.
 * @param size_t middle
 *   The state.
 */
static void join_ways(bool ways[MAX_STATE_COUNT][MAX_STATE_COUNT], size_t middle) {
  for (size_t from = 0; from < MAX_STATE_COUNT; from++) {
    for (size_t to = 0; to < MAX_STATE_COUNT; to++) {
      if (ways[from][middle] && ways[middle][to]) {
        ways[from][to] = true;
      }
    }
  }
}

/**
 * Find all ways between two states, over any number of steps.
 *
 * @param const struct random_machine *random
 *   The machine, whose entries are right.
 * @param bool ways[MAX_STATE_COUNT][MAX_STATE_COUNT]
 *   Is set to true where a way leads from the first state to the second. It must be false
 *   everywhere before.
 */
static void find_ways(const struct random_machine *random, bool ways[MAX_STATE_COUNT][MAX_STATE_COUNT]) {
  for (size_t i = 0; i < MAX_STATE_COUNT; i++) {
    ways[i][i] = true;
  }
  for (size_t i = 0; i < random->entry_count; i++) {
    if (random->transitions[i].action > 0) {
      ways[i / random->machine.event_count][random->transitions[i].next_state] = true;
    }
  }
  for (size_t middle = 0; middle < MAX_STATE_COUNT; middle++) {
    join_ways(ways, middle);
  }
}

/**
 * Tell whether a way leads from a state to an end.
 *
 * @param const struct random_machine *random
 *   The machine.
 * @param const bool *ways
 *   The row of the state: true for each state that it leads to.
 *
 * @return bool
 *   True when one does.
 */
static bool leads_to_end(const struct random_machine *random, const bool *ways) {
  if (ways[random->end_states[0]]) {
    return true;
  }
  return random->machine.end_count == 2 && ways[random->end_states[1]];
}

/**
 * Find the first problem, with a square of all ways between two states.
 *
 * @param const struct random_machine *random
 *   The machine.
 *
 * @return struct state_machine_finding
 *   The problem, or STATE_MACHINE_OK.
 */
static struct state_machine_finding find_problem(const struct random_machine *random) {
  struct state_machine_finding finding = find_wrong_entry(random);
  if (finding.status != STATE_MACHINE_OK) {
    return finding;
  }
  bool ways[MAX_STATE_COUNT][MAX_STATE_COUNT] = {{false}};
  find_ways(random, ways);

  // The last look counts, so the states that are never reached come after the others.
  for (size_t i = random->machine.state_count; i > 0; i--) {
    if (!leads_to_end(random, ways[i - 1])) {
      finding = (struct state_machine_finding){.status = STATE_MACHINE_NO_WAY_TO_AN_END, .state = i - 1, .event = STATE_MACHINE_NONE};
    }
  }
  for (size_t i = random->machine.state_count; i > 0; i--) {
    if (!ways[0][i - 1]) {
      finding = (struct state_machine_finding){.status = STATE_MACHINE_NEVER_REACHED, .state = i - 1, .event = STATE_MACHINE_NONE};
    }
  }
  return finding;
}

/**
 * Tell whether an entry with these numbers is one of the changes.
 *
 * @param const struct random_machine *random
 *   The machine.
 * @param size_t entry
 *   The number of the entry.
 * @param int action
 *   The action after the change.
 * @param size_t next_state
 *   The next state after it.
 *
 * @return bool
 *   True when it is.
 */
static bool is_change(const struct random_machine *random, size_t entry, int action, size_t next_state) {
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
 * @param size_t changed_entry
 *   The number of the entry.
 *
 * @return bool
 *   True when it does.
 */
static bool differs_only_at(const struct random_machine *random, const struct state_machine_transition *entries, size_t changed_entry) {
  for (size_t i = 0; i < random->entry_count; i++) {
    struct state_machine_transition before = random->transitions[i];
    bool is_different = entries[i].action != before.action || entries[i].next_state != before.next_state;
    bool is_changed = (i == changed_entry);
    if (is_different != is_changed) {
      return false;
    }
  }
  return true;
}

/**
 * Find the one entry in which a copy of the table differs.
 *
 * @param const struct random_machine *random
 *   The machine with the table.
 * @param const struct state_machine_transition *entries
 *   The copy.
 *
 * @return size_t
 *   The number of the entry, or SIZE_MAX when none differs, or more than one.
 */
static size_t find_changed_entry(const struct random_machine *random, const struct state_machine_transition *entries) {
  for (size_t i = 0; i < random->entry_count; i++) {
    if (differs_only_at(random, entries, i)) {
      return i;
    }
  }
  return SIZE_MAX;
}

/**
 * Mark the change that a machine has, and say that it is noticed.
 *
 * @param const struct state_machine *machine
 *   The machine, first as it is, and then with one change after the other.
 * @param void *context
 *   The changes so far.
 *
 * @return bool
 *   True for the machine as it is.
 */
static bool mark_change(const struct state_machine *machine, void *context) {
  struct change_marks *made = context;
  made->call_count++;
  if (machine->first == made->random->machine.first) {
    made->whole_count++;
    return true;
  }
  const struct state_machine_transition *entries = machine->first;
  size_t entry = find_changed_entry(made->random, entries);
  if (entry == SIZE_MAX) {
    made->wrong_count++;
    return false;
  }
  unsigned char *mark = &made->marks[entry][entries[entry].action][entries[entry].next_state];
  if (*mark != 0) {
    made->wrong_count++;
  }
  *mark = 1;
  return false;
}

/**
 * Tell whether the marked changes are all that there are.
 *
 * @param const struct random_machine *random
 *   The machine.
 * @param const struct change_marks *made
 *   The marks.
 *
 * @return bool
 *   True when none is left out, and none is there that is no change.
 */
static bool has_every_change(const struct random_machine *random, const struct change_marks *made) {
  size_t action_count = (size_t)random->machine.last_action + 1;
  size_t state_count = random->machine.state_count;
  size_t choice_count = random->entry_count * action_count * state_count;
  for (size_t i = 0; i < choice_count; i++) {
    size_t next_state = i % state_count;
    size_t action = (i / state_count) % action_count;
    size_t entry = i / state_count / action_count;
    bool is_made = (made->marks[entry][action][next_state] != 0);
    bool is_expected = is_change(random, entry, (int)action, next_state);
    if (is_made != is_expected) {
      return false;
    }
  }
  return true;
}

/**
 * Make every change of a table, and compare them with all that there are.
 *
 * @param const struct random_machine *random
 *   The machine.
 * @param enum state_machine_status status
 *   What is wrong with it. With a problem, no change may be made.
 *
 * @return bool
 *   True when none is wrong, none comes twice, and none is left out.
 */
static bool has_right_changes(const struct random_machine *random, enum state_machine_status status) {
  struct change_marks made = {.random = random};
  struct state_machine_transition room[MAX_ENTRY_COUNT];
  const struct state_machine_trial trial = {.passes = mark_change, .context = &made};
  struct state_machine_finding finding = state_machine_try_changes(&random->machine, &trial, room, sizeof(room));
  if (finding.status != status || made.wrong_count > 0) {
    return false;
  }
  if (status != STATE_MACHINE_OK) {
    return made.call_count == 0;
  }
  return made.whole_count == 2 && has_every_change(random, &made);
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
  struct state_machine_transition room[MAX_ENTRY_COUNT];
  struct state_machine_finding finding = state_machine_check(&random.machine, room, sizeof(room));
  struct state_machine_finding expected = find_problem(&random);
  tally->problem_counts[expected.status]++;
  if (finding.status != expected.status || finding.state != expected.state || finding.event != expected.event) {
    tally->wrong_finding_count++;
  }
  if (!has_right_changes(&random, expected.status)) {
    tally->wrong_change_count++;
  }
}

/**
 * Print how many tables have each problem, and check that they are enough.
 *
 * @param const struct table_tally *tally
 *   What the tables gave.
 *
 * @return size_t
 *   0 when the check passed, otherwise 1.
 */
static size_t check_problem_counts(const struct table_tally *tally) {
  bool is_each_there = true;
  printf("Of %d random tables, this many have the problems 0 to %d:", TABLE_COUNT, PROBLEM_COUNT - 1);
  for (size_t i = 0; i < PROBLEM_COUNT; i++) {
    printf(" %zu", tally->problem_counts[i]);
    bool is_about_call = i == STATE_MACHINE_BAD_ARGUMENT || i == STATE_MACHINE_SIZE_WRONG;
    if (!is_about_call && tally->problem_counts[i] < MIN_TABLE_COUNT) {
      is_each_there = false;
    }
  }
  printf("\n");
  return unit_test_report("state_machine_check()", "enough random tables with each problem", is_each_there);
}

/** {@inheritdoc} */
size_t run_random_table_unit_tests(void) {
  struct prng *prng = prng_create(SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", "there is memory for the random numbers", false);
  }
  struct table_tally tally = {.wrong_finding_count = 0, .wrong_change_count = 0};
  for (size_t i = 0; i < TABLE_COUNT; i++) {
    try_random_table(prng, &tally);
  }
  prng_destroy(prng);
  size_t failures = unit_test_report("state_machine_check()", "random tables have the problem that a square of ways finds", tally.wrong_finding_count == 0);
  failures += unit_test_report("state_machine_try_changes()", "random tables have every change once, and no other", tally.wrong_change_count == 0);
  return failures + check_problem_counts(&tally);
}
