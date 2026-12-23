# libstatemachine

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libstatemachine/actions/workflows/unit-tests.yml) |

A C library for finite-state machines. You write a table that says what each state does with each
event. The library takes the step, and refuses what the table doesn't name.

It is in development, with no release yet.

## What a state machine is

An order in a shop is new, paid, sent or cancelled: these are its **states**. Somebody pays it, sends
it or cancels it: these are the **events**. The state decides what an event does. A paid order can be
sent, and a new one can't. What the program does then, such as printing a label, is the **action**.
An entry of the table, the action together with the next state, is a **transition**.

Parsers, network protocols and the menus of a device work in the same way.

### When a table is better than `if`

- **Take a table** when the answer depends on what happened before, and there are three states or
  more. Every case stands on one screen, and an empty place is easy to see.
- **Stay with `if`** when there are two states and two events, or when each case needs a condition of
  its own, such as "only on weekdays".

## Features

- **A forgotten entry refuses.** C fills it with zeros. In a table of your own, zeros often mean "do
  the first action, and go to the first state". Here they refuse the event.
- **Nothing is read outside of the table,** whatever number comes in as a state or an event.
- **It costs nothing:** the two functions stand in the header, and the compiler puts them into your
  loop. There is nothing to link.
- **One table for many:** a machine holds no state. A thousand orders, or a thousand threads, can use
  the same one.
- **No memory and no output:** the library allocates nothing and prints nothing.

## Requirements

You need a C11 compiler, such as `gcc` or `clang`, and nothing else.

## Usage

### Example: an order

```c
#include <stdio.h>
#include <state_machine.h>

enum order_state { STATE_NEW, STATE_PAID, STATE_SENT, STATE_CANCELLED, STATE_COUNT };
enum order_event { ON_PAY, ON_SEND, ON_CANCEL, ON_COUNT };

// The actions start at 1, because 0 is an entry that is missing.
enum order_action { ACTION_THANK = 1, ACTION_PRINT_LABEL, ACTION_GIVE_BACK_MONEY, ACTION_CLOSE };

// What each state does with each event.
static const struct state_machine_transition transitions[STATE_COUNT][ON_COUNT] = {
  [STATE_NEW] = {
    [ON_PAY] = {ACTION_THANK, STATE_PAID},
    [ON_SEND] = {STATE_MACHINE_REFUSED, 0},
    [ON_CANCEL] = {ACTION_CLOSE, STATE_CANCELLED},
  },
  [STATE_PAID] = {
    [ON_PAY] = {STATE_MACHINE_REFUSED, 0},
    [ON_SEND] = {ACTION_PRINT_LABEL, STATE_SENT},
    [ON_CANCEL] = {ACTION_GIVE_BACK_MONEY, STATE_CANCELLED},
  },
  [STATE_SENT] = {
    [ON_PAY] = {STATE_MACHINE_REFUSED, 0},
    [ON_SEND] = {STATE_MACHINE_REFUSED, 0},
    [ON_CANCEL] = {STATE_MACHINE_REFUSED, 0},
  },
  [STATE_CANCELLED] = {
    [ON_PAY] = {STATE_MACHINE_REFUSED, 0},
    [ON_SEND] = {STATE_MACHINE_REFUSED, 0},
    [ON_CANCEL] = {STATE_MACHINE_REFUSED, 0},
  },
};

static const struct state_machine order_machine = {
  .table = &transitions,
  .state_count = STATE_COUNT,
  .event_count = ON_COUNT
};

static void take_event(int *state, int event) {
  int action = state_machine_step(&order_machine, state, event);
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
  int state = STATE_NEW;
  take_event(&state, ON_SEND);
  take_event(&state, ON_PAY);
  take_event(&state, ON_SEND);
  take_event(&state, ON_CANCEL);
  return 0;
}
```

It prints:

```
That isn't possible now.
Thank you for your payment.
The label is printed.
That isn't possible now.
```

### Good to know

- **The state is an `int`,** also when you have an enum for it, because `state_machine_step()` writes
  the next one into it. State 0 is where a machine starts.
- **Refuse on purpose:** write `STATE_MACHINE_REFUSED` for an event that a state doesn't take. It
  does the same as an entry that is missing, and shows a reader that nobody forgot it.
- **Give the address of the whole table,** `&transitions`. The compiler takes any address there, so
  it can't warn about a wrong one.
- **Check the next states once, in a test.** One that is outside of the table is taken over as it is,
  and every later event is then refused. A program that uses the state as an index of its own array,
  such as a list of names, would read outside of that array.
- **Look before you step:** `state_machine_find()` gives the entry and changes nothing. It is for a
  program that has to do something else before it goes on, or that asks which events are possible now.

## API

Each function is described in [`include/state_machine.h`](include/state_machine.h):

| Name | What it is |
|---|---|
| `struct state_machine_transition` | an entry of the table: an action, and the next state |
| `struct state_machine` | the address of a table, and the numbers of its states and events |
| `state_machine_step()` | goes to the next state, and gives the action |
| `state_machine_find()` | gives the entry for a state and an event, or `NULL` when it is refused |

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the tests and runs
   them.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
