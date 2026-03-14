# Project 7 - Apocalypse Shell

A custom Unix shell implementation in C with a linked-list-based process table for tracking and managing processes.

## Files

### `process_table.h`

Header file defining the core data structures and function prototypes used across the project.

**Defines:**
- `MAX_NAME_LENGTH` (20) — max characters for a process name
- `RUNNING` (0) / `GHOUL` (1) — process state constants

**Data Structures:**
- `pcb` — Process Control Block storing a process's `name`, `pid`, `state`, and whether it runs in the `background`
- `node` — Singly linked list node wrapping a `pcb` with a `next` pointer
- `process_table` — Linked list container holding a `head` node pointer

**Function Prototypes:**
- `init_table` — Initialize the table with the shell process as the first entry
- `add_process` — Append a process to the table
- `make_process_ghoul` — Mark a process as `GHOUL` by PID
- `smite_ghouls` — Remove all `GHOUL` processes from the table and free their memory
- `print_table` — Print all processes with their PID, state, background flag, and name
- `free_table` — Free all nodes in the table to prevent memory leaks

---

### `process_table.c`

Implements all functions declared in `process_table.h`.

| Function | Description |
|---|---|
| `init_table` | Creates a `pcb` for the shell itself (using `getpid()`) and adds it as the first entry |
| `add_process` | Walks to the tail of the linked list and appends a new node |
| `make_process_ghoul` | Searches by PID and sets `state = GHOUL`; prints a message if the process was a background process |
| `smite_ghouls` | Traverses the list with a previous-pointer pattern to unlink and free all `GHOUL` nodes |
| `print_table` | Prints a formatted table with columns: `PID`, `STATE`, `BG`, `NAME` |
| `free_table` | Walks the list freeing every node and nulls out `head` |

---

### `shell.c`

The main shell loop. Displays the `Apocalypse >` prompt, reads user input, parses it, and dispatches built-in or external commands.

**Helper Functions:**

| Function | Description |
|---|---|
| `gather_command_line_arguments` | Tokenizes input by whitespace into a null-terminated `char**` array, doubling capacity as needed |
| `command_line_args_count` | Returns the number of arguments in a null-terminated `char**` |
| `free_command_line_args` | Frees each argument string and then the array itself |
| `is_background` | Returns `true` if the last argument is `&`, removing it from the array |
| `handle_pcb_built_in_commands` | Builds a `pcb` for built-in commands (state: `GHOUL`, uses an internal counter for PID) |
| `handle_pcb_external` | Builds a `pcb` for external commands using the real `fork`ed PID |
| `handler` | `SIGCHLD` signal handler — reaps all finished child processes with `waitpid(WNOHANG)` and marks them as ghouls |

**Built-in Commands:**

| Command | Behavior |
|---|---|
| `exit` | Prints a goodbye message, frees resources, and exits the shell |
| `ps` | Adds itself to the process table, then prints the full table |
| `smite` | Adds itself to the process table, then removes all `GHOUL` entries |

**External Commands:**

Any other input is executed via `fork` + `execvp`. Foreground processes are waited on with `waitpid`; background processes (ending with `&`) print their name and PID and continue running independently. `SIGCHLD` is caught by `handler` to reap background children automatically.

## How to Build and Run

```bash
gcc -o shell shell.c process_table.c
./shell
```

## Example Session

```
Apocalypse > ls
...

Apocalypse > sleep 5 &
[sleep in background with pid 12345]

Apocalypse > ps
PID        STATE      BG    NAME
-----------------------------------------
98765      RUNNING    no    shell
1          GHOUL      no    ps
12345      RUNNING    yes   sleep

Apocalypse > smite

Apocalypse > exit
The apocalypse is ending...
```
