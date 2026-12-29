# Upgrading libstatemachine

What a program has to change for each new major version of libstatemachine, with the newest first.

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
