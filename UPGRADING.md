# Upgrading libstatemachine

What a program has to change for each new major version of libstatemachine, with the newest first.

## From version 2 to version 3

A right table gives the same actions, the same next states and the same findings as before. The types
say more, and the compiler reports each of these calls:

| Version 2 | Version 3 |
|---|---|
| A state, an event and each count is an `int` | It is a `size_t`: the variable of the state, the array of the ends, and the fields of the structs. An action stays an `int` |
| `state_machine_step(&machine, &state, event)` | `state_machine_step(&machine, event, &state)` |
| `.table = &transitions` | `.first = &transitions[0][0], .table_size = sizeof(transitions)` |
| `finding.problem`, `enum state_machine_problem` | `finding.status`, `enum state_machine_status` |
| `STATE_MACHINE_NO_PROBLEM`, `STATE_MACHINE_NOT_CHECKED` | `STATE_MACHINE_OK`, `STATE_MACHINE_BAD_ARGUMENT` |
| `state_machine_check(&machine, marks, sizeof(marks))` | `state_machine_check(&machine, &room[0][0], sizeof(room))`, with a second array of the type of the table |
| `state_machine_count_changes()`, `state_machine_make_change()` and your loop over the changes | `state_machine_try_changes(&machine, &trial, &room[0][0], sizeof(room))`, which runs the loop itself. Your checks are a function in the `struct state_machine_trial`, and so is your list of changes that nobody can notice |
| `struct state_machine_room` | the room is an array now |

The compiler says nothing about these:

- **`STATE_MACHINE_NONE` is `SIZE_MAX` now,** and was -1. A program that compares with the name works
  as before. One that prints the state or the event needs `%zu`.
- **The numbers of the answers have changed,** because `STATE_MACHINE_SIZE_WRONG` is new: the size of
  the table isn't that of its states and events. The names say what they said before.
- **More ends than states are refused.** Version 2 took a list that names one end several times.
- **The changes come after the check.** Version 2 also made them for a table with a state that is
  never reached, or that has no way to an end. Version 3 answers with that problem.

**No other library is needed any more.** Take `-lallocator`, or `liballocator.a`, away from the command
that links, unless your program uses it itself.

**The tools for tests stand in `state_machine_check.h`.** Your program includes `state_machine.h` as
before, and its test the new header. `state_machine_status_text()` is new, and has a sentence for
each answer.

## From version 1 to version 2

`state_machine_step()`, `state_machine_find()` and `state_machine_count_changes()` answer as before.
The compiler reports the other two:

| Version 1 | Version 2 |
|---|---|
| `state_machine_check(machine, end_states, end_count, room, room_size)` | `state_machine_check(machine, marks, mark_count)`; the ends are the fields `end_states` and `end_count` of `struct state_machine` |
| `state_machine_make_change(machine, number, room, room_count, change)` | `state_machine_make_change(machine, number, &room, change)`, with the entries and their number in a `struct state_machine_room` |

- **Both refuse memory that they would destroy.** Version 1 refused only a room that began where the
  table begins. With one that began inside the table, the copy was written over the table.
- **Compile your program again.** A machine has two fields more, so a program that was compiled with
  the header of version 1 can't use the library of version 2.
