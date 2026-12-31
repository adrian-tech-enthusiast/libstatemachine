# libstatemachine

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libstatemachine/actions/workflows/unit-tests.yml) |

A C library for finite-state machines. You write a table that says what each state does with each
event. The library takes the step, and refuses what the table doesn't name. In your tests, it also
checks the table itself. The model is the machine that
[George H. Mealy](https://doi.org/10.1002/j.1538-7305.1955.tb03788.x) described in 1955: what to do
belongs to the transition.

## What a state machine is

An order in a shop is new, paid, sent or canceled: these are its **states**. Somebody pays it,
sends it or cancels it: these are the **events**. The state decides what an event does. A paid order
can be sent, and a new one can't. What the program does then, such as printing a label, is the
**action**. An entry of the table, the action together with the next state, is a **transition**.

Parsers, network protocols and the menus of a device work in the same way.

### When a table is better than `if`

- **Take a table** when the answer depends on what happened before, and there are three states or
  more. Every case stands on one screen, and an empty place is easy to see.
- **Stay with `if`** when there are two states and two events, or when each case needs a condition
  of its own, such as "only on weekdays".

## Features

- **A forgotten entry refuses.** C fills an entry that the initializer of your table leaves out with
  zeros. In a table of your own, zeros often mean "do the first action, and go to the first state".
  Here they refuse the event. When your program fills a table entry by entry, set its memory to 0
  first.
- **Nothing is read outside of the table,** whatever number comes in as a state or an event.
- **It costs next to nothing:** the step stands in the header, and the compiler puts it into your
  loop. A program that only steps links nothing.
- **It checks your table:** `state_machine_check()` finds an entry that is missing, a number that is
  wrong, a state that is never reached and one that leads to no end. `state_machine_status_text()`
  has a sentence for each.
- **It checks your tests:** `state_machine_make_change()` gives you copies of the table with one
  wrong entry each. When your tests still pass, they don't look at that entry.
- **One table for many:** a machine holds no state. A thousand orders, or a thousand threads, can
  use the same one.
- **No memory and no output:** the library allocates nothing and prints nothing.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| George H. Mealy, ["A Method for Synthesizing Sequential Circuits"](https://doi.org/10.1002/j.1538-7305.1955.tb03788.x), Bell System Technical Journal, 1955 | the machine: the state and the event together give the output, which is the action here, and the next state | `struct state_machine_transition`, `state_machine_step()` |
| Richard A. DeMillo, Richard J. Lipton and Frederick G. Sayward, ["Hints on Test Data Selection: Help for the Practicing Programmer"](https://doi.org/10.1109/C-M.1978.218136), Computer, 1978 | mutation testing: make one small mistake at a time, and see whether the tests notice | `state_machine_make_change()` |

What is different: a machine of this library may refuse an event, and the changes are made to the
table, not to the code of the program.

## Requirements

You need a C11 compiler, such as `gcc` or `clang`. A program that only steps needs nothing else. One
that calls the checks needs this library first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [3.3.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v3.3.0) or later | tells whether a call would write over the machine that it reads |

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program that
uses libstatemachine doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.9.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.9.0) or later | the build of liballocator needs it |

This library allocates nothing: a program gives the memory for the marks and for the changed table.

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest) and
[libprng](https://github.com/adrian-tech-enthusiast/libprng), and `.github/build.sh` fetches them.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libstatemachine/releases). These commands
install version 2.3.0:

1. Download the library and its header. A program that only steps needs the header alone:

   ```bash
   VERSION=v2.3.0
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libstatemachine/$VERSION/include/state_machine.h -o /usr/local/include/state_machine.h
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libstatemachine/releases/download/$VERSION/libstatemachine.so -o /usr/local/lib/libstatemachine.so
   ```

2. Tell the system where the library is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libstatemachine.so
   ```

To put the library into your program instead, link `libstatemachine.a` from the same release. To
build the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example: an order

```c
#include <stdio.h>
#include <state_machine.h>

enum order_state {STATE_NEW, STATE_PAID, STATE_SENT, STATE_CANCELED, STATE_COUNT};
enum order_event {ON_PAY, ON_SEND, ON_CANCEL, ON_COUNT};

// The actions start at 1, because 0 is an entry that is missing.
enum order_action {ACTION_THANK = 1, ACTION_PRINT_LABEL, ACTION_GIVE_BACK_MONEY, ACTION_CLOSE};

// What each state does with each event.
static const struct state_machine_transition transitions[STATE_COUNT][ON_COUNT] = {
  [STATE_NEW] = {
    [ON_PAY] = {ACTION_THANK, STATE_PAID},
    [ON_SEND] = {STATE_MACHINE_REFUSED, 0},
    [ON_CANCEL] = {ACTION_CLOSE, STATE_CANCELED},
  },
  [STATE_PAID] = {
    [ON_PAY] = {STATE_MACHINE_REFUSED, 0},
    [ON_SEND] = {ACTION_PRINT_LABEL, STATE_SENT},
    [ON_CANCEL] = {ACTION_GIVE_BACK_MONEY, STATE_CANCELED},
  },
  [STATE_SENT] = {
    [ON_PAY] = {STATE_MACHINE_REFUSED, 0},
    [ON_SEND] = {STATE_MACHINE_REFUSED, 0},
    [ON_CANCEL] = {STATE_MACHINE_REFUSED, 0},
  },
  [STATE_CANCELED] = {
    [ON_PAY] = {STATE_MACHINE_REFUSED, 0},
    [ON_SEND] = {STATE_MACHINE_REFUSED, 0},
    [ON_CANCEL] = {STATE_MACHINE_REFUSED, 0},
  },
};

static const struct state_machine order_machine = {
  .table = &transitions,
  .state_count = STATE_COUNT,
  .event_count = ON_COUNT,
};

static void take_event(enum order_event event, size_t *state) {
  int action = state_machine_step(&order_machine, event, state);
  switch (action) {
    case ACTION_THANK:
      printf("Thank you for your payment.\n");
      break;
    case ACTION_PRINT_LABEL:
      printf("The label is printed.\n");
      break;
    case ACTION_GIVE_BACK_MONEY:
      printf("The money goes back.\n");
      break;
    case ACTION_CLOSE:
      printf("The order is closed.\n");
      break;
    default:
      printf("That isn't possible now.\n");
  }
}

int main(void) {
  size_t state = STATE_NEW;
  take_event(ON_SEND, &state);
  take_event(ON_PAY, &state);
  take_event(ON_SEND, &state);
  take_event(ON_CANCEL, &state);
  return 0;
}
```

It prints:

```text
That isn't possible now.
Thank you for your payment.
The label is printed.
That isn't possible now.
```

### Good to know

- **The state is a `size_t`,** also when you have an enum for it, because `state_machine_step()`
  writes the next one into it. The ends are an array of `size_t` too. State 0 is where a machine
  starts.
- **Refuse on purpose:** write `STATE_MACHINE_REFUSED` for an event that a state doesn't take. It
  does the same as an entry that is missing, and shows a reader that nobody forgot it.
- **Give the address of the whole table,** `&transitions`. The compiler takes any address there, so
  it can't warn about a wrong one.
- **Check your table once, in a test.** A next state that is outside of it is taken over as it is,
  and every later event is then refused. A program that uses the state as an index of its own array,
  such as a list of names, would read outside of that array. `state_machine_check()` finds it.
- **A machine without its table refuses every event,** and gives no other sign. So a program that
  sets the address later, or takes the machine from somewhere else, looks at `table` itself first.
- **Look before you step:** `state_machine_find()` gives the entry and changes nothing. It is for a
  program that has to do something else before it goes on, or that asks which events are possible
  now.

### Example: test the table

A table that compiles can still be wrong. And a test that runs every line of a program doesn't show
that it looks at every entry of a table: an entry isn't a line of code. This test finds both. Its
machine is a ticket for a concert.

```c
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <state_machine.h>

enum ticket_state {TICKET_NEW, TICKET_USED, TICKET_EXPIRED, TICKET_STATE_COUNT};
enum ticket_event {ON_SCAN, ON_MIDNIGHT, ON_COUNT};
enum ticket_action {ACTION_OPEN_GATE = 1, ACTION_PUT_AWAY};

static const struct state_machine_transition transitions[TICKET_STATE_COUNT][ON_COUNT] = {
  [TICKET_NEW] = {
    [ON_SCAN] = {ACTION_OPEN_GATE, TICKET_USED},
    [ON_MIDNIGHT] = {ACTION_PUT_AWAY, TICKET_EXPIRED},
  },
  [TICKET_USED] = {
    [ON_SCAN] = {STATE_MACHINE_REFUSED, 0},
    [ON_MIDNIGHT] = {STATE_MACHINE_REFUSED, 0},
  },
  [TICKET_EXPIRED] = {
    [ON_SCAN] = {STATE_MACHINE_REFUSED, 0},
    [ON_MIDNIGHT] = {STATE_MACHINE_REFUSED, 0},
  },
};

static const size_t end_states[] = {TICKET_USED, TICKET_EXPIRED};

static const struct state_machine ticket_machine = {
  .table = &transitions,
  .state_count = TICKET_STATE_COUNT,
  .event_count = ON_COUNT,
  .last_action = ACTION_PUT_AWAY,
  .end_states = end_states,
  .end_count = 2,
};

// Your own checks: what a user sees after some events. They take the machine as an argument, so
// that they can run with a changed one.
static bool passes_checks(const struct state_machine *machine) {
  const size_t events[2][3] = {{ON_SCAN, ON_SCAN, ON_MIDNIGHT}, {ON_MIDNIGHT, ON_SCAN, ON_MIDNIGHT}};
  const int first_actions[2] = {ACTION_OPEN_GATE, ACTION_PUT_AWAY};
  for (int i = 0; i < 2; i++) {
    size_t state = TICKET_NEW;
    int first_action = state_machine_step(machine, events[i][0], &state);
    int second_action = state_machine_step(machine, events[i][1], &state);
    int third_action = state_machine_step(machine, events[i][2], &state);
    if (first_action != first_actions[i] || second_action > 0 || third_action > 0) {
      return false;
    }
  }
  return true;
}

// The changes that no user can notice: the entry, what it says after the change, and why.
struct harmless_change {
  size_t state;
  size_t event;
  int action;
  size_t next_state;
  const char *reason;
};

static const struct harmless_change harmless_changes[] = {
  {TICKET_NEW, ON_SCAN, ACTION_OPEN_GATE, TICKET_EXPIRED, "the two ends refuse the same events"},
  {TICKET_NEW, ON_MIDNIGHT, ACTION_PUT_AWAY, TICKET_USED, "the two ends refuse the same events"},
};

static bool is_harmless(const struct state_machine_change *change) {
  for (size_t i = 0; i < sizeof(harmless_changes) / sizeof(harmless_changes[0]); i++) {
    const struct harmless_change *harmless = &harmless_changes[i];
    bool is_same_entry = harmless->state == change->state && harmless->event == change->event;
    bool is_same_action = (harmless->action == change->transition.action);
    bool is_same_end = (harmless->next_state == change->transition.next_state);
    if (is_same_entry && is_same_action && is_same_end) {
      return true;
    }
  }
  return false;
}

// Is the table right by itself?
static bool is_table_right(void) {
  unsigned char marks[TICKET_STATE_COUNT];
  struct state_machine_finding finding = state_machine_check(&ticket_machine, marks, sizeof(marks));
  if (finding.status == STATE_MACHINE_OK) {
    return true;
  }
  const char *text = state_machine_status_text(finding.status);
  printf("State %zu, event %zu: %s\n", finding.state, finding.event, text);
  return false;
}

// Make one entry wrong. The checks have to notice it, unless it makes no difference.
static bool is_change_right(size_t number) {
  struct state_machine_transition entries[TICKET_STATE_COUNT * ON_COUNT];
  const struct state_machine_room room = {.entries = entries, .entry_count = TICKET_STATE_COUNT * ON_COUNT};
  struct state_machine_change change;
  enum state_machine_status status = state_machine_make_change(&ticket_machine, number, &room, &change);
  if (status != STATE_MACHINE_OK) {
    printf("Change %zu can't be made.\n", number);
    return false;
  }
  bool is_unnoticed = passes_checks(&change.machine);
  if (is_unnoticed == is_harmless(&change)) {
    return true;
  }
  const char *what = is_unnoticed ? "isn't noticed" : "is in the list, but it is noticed";
  printf("State %zu, event %zu, changed to ", change.state, change.event);
  printf("action %d and state %zu: ", change.transition.action, change.transition.next_state);
  printf("it %s.\n", what);
  return false;
}

int main(void) {
  if (!is_table_right() || !passes_checks(&ticket_machine)) {
    printf("The table is wrong, or the checks fail with the right one.\n");
    return EXIT_FAILURE;
  }

  // 0 changes: the machine was refused. The loop below would test nothing then, and pass.
  size_t change_count = state_machine_count_changes(&ticket_machine);
  if (change_count == 0) {
    printf("The machine has no changes.\n");
    return EXIT_FAILURE;
  }
  size_t wrong_count = 0;
  for (size_t i = 0; i < change_count; i++) {
    if (!is_change_right(i)) {
      wrong_count++;
    }
  }
  printf("%zu changes, %zu of them wrong.\n", change_count, wrong_count);
  return (wrong_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
16 changes, 0 of them wrong.
```

- **A change that nobody can notice** isn't a gap in the tests. Here, two states refuse the same
  events, so it makes no difference which of them comes next. The list names each one with its
  reason.
- **The list stays true:** a change that is in it and is noticed fails too.
- **Keep `state_machine_check()` out of the checks of the changes.** It finds each entry that is
  missing, so it notices one change of every entry that accepts, and says nothing about your tests.
- **The ends** are the states in which a run may stop, and the machine names them in `end_states`.
  One that runs for ever, such as a traffic light, names state 0. The check then says whether it can
  always get back to its start.
- **Give the check and the changes memory of their own.** Marks, a room or a change that share
  memory with what the call reads are refused: it would be destroyed. Marks and entries that are
  more than the machine needs aren't used, so they may lie anywhere.
- **It takes a moment for a large table:** all changes of a table with 1,000 entries copy it many
  thousand times.

### Compiling

A program that only steps needs the header, and links nothing. One that checks its table links the
library:

```bash
gcc -o my_test my_test.c -lstatemachine
```

With the static libraries, the test needs no other file when it runs:

```bash
gcc -o my_test my_test.c libstatemachine.a liballocator.a
```

## API

Each function is described in its header: the answers of a check in
[`state_machine_status_codes.h`](include/state_machine_status_codes.h), and everything else in
[`state_machine.h`](include/state_machine.h), which includes it:

| Name | What it is |
|---|---|
| `struct state_machine_transition` | an entry of the table: an action, and the next state |
| `struct state_machine` | the address of a table, the numbers of its states, events and actions, and its ends |
| `STATE_MACHINE_REFUSED`, `STATE_MACHINE_MISSING` | the action of an event that is refused on purpose, and of an entry that nobody wrote |
| `STATE_MACHINE_NONE` | what a finding gives for the state or the event when there is none |
| `state_machine_step()` | goes to the next state, and gives the action |
| `state_machine_find()` | gives the entry for a state and an event, or `NULL` when it is refused |
| `state_machine_check()` | finds the first problem of a table |
| `struct state_machine_finding` | what it found: the problem, and the state and the event of the place |
| `enum state_machine_status`, `state_machine_status_text()` | each problem that a table can have, and a sentence for it |
| `state_machine_count_changes()` | says how many wrong copies of a table there are, with one changed entry each |
| `state_machine_make_change()` | makes one of them |
| `struct state_machine_room` | the memory for the copy of the table |
| `struct state_machine_change` | the machine with the changed table, and which entry is changed |

## How it is built

`state_machine_step()` and `state_machine_find()` stand in the header, so that the compiler puts
them into the loop of a program. The rest is for tests, in six files. `status_codes.c`, `table.c`
and `reach.c` need none of the others, `memory.c` needs `table.c`, and nothing needs the last two:

| File | What it does |
|---|---|
| `status_codes.c` | has a sentence for each answer |
| `table.c` | tells whether a machine can be used, reads its table as it is written, and finds the first entry that is wrong by itself |
| `memory.c` | tells whether a call may write to the memory that the program gives |
| `reach.c` | walks from state to state: which one is never reached, and which one leads to no end? |
| `check.c` | `state_machine_check()`: asks the three above, one after the other |
| `change.c` | counts the changes of a table, and makes one of them in a copy |

So `state_machine_check()` first looks at what it was given: the numbers of the machine, its ends,
and the memory for the marks. Then `table.c` goes through the entries, and the first wrong one is
the answer. When all are right, `reach.c` marks each state that events reach from state 0, and then
each one from which they lead to an end. The first state without a mark is the answer.

## Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 2.3.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libstatemachine by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libstatemachine

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
