# `holbertonschool-simple_shell` — Custom UNIX Shell (`hsh`)

A custom UNIX command-line interpreter (`hsh`) written in **GNU89 C** for Ubuntu 20.04 LTS, compliant with the **Betty** coding and documentation standards.

## Current Status
- **Tasks 0–3 (Completed — Layal Abdullah):** `README.md`, `AUTHORS`, `man_1_simple_shell`, Betty-compliant `main.h` and `error.c`, `shell.c` (`fork`/`execve`/`wait`/`EOF`), and `parser.c` (`tokenize_line`/`free_argv`).
- **Tasks 4–6 (Completed — Ibtisam Alzuayr):** `PATH` resolution (`path.c`), `exit` built-in, and `env` built-in (`shell.c`).

## Complete Reference Documentation
- **[`docs/LEARNING_MANUAL.md`](docs/LEARNING_MANUAL.md)** — Complete learning manual with plain-English explanations, full source code blocks (`main.h`, `shell.c`, `parser.c`, `path.c`, `error.c`), and per-file flowchart references under `docs/assets/`.

## Repository Structure
```text
holbertonschool-simple_shell/
├── .gitignore                     # Ignores compiled `hsh`, `*.o`, `*.swp`, `.DS_Store`
├── AUTHORS                        # [Task 0] Contributor names and emails
├── README.md                      # [Task 0] Project overview, build, usage & project details
├── man_1_simple_shell             # [Task 0] UNIX manual page (man ./man_1_simple_shell)
├── main.h                         # Include guards, headers, extern environ, prototypes
├── error.c                        # str_len(), write_ulong(), print_not_found()
├── shell.c                        # main(), shell_loop(), execute_argv(), print_environment()
├── parser.c                       # tokenize_line(), free_argv()
├── path.c                         # copy_string(), join_path(), search_path_entry(), search_path(), find_command_path()
└── docs/
    ├── LEARNING_MANUAL.md         # Comprehensive learning manual (concepts, code blocks & flowcharts)
    └── assets/                    # Flowchart source (.drawio) and image (.png) files
        ├── shell_architecture.drawio
        ├── shell_architecture.png
        ├── shell_flow.drawio
        ├── shell_flow.png
        ├── parser_flow.drawio
        ├── parser_flow.png
        ├── path_flow.drawio
        ├── path_flow.png
        ├── error_flow.drawio
        └── error_flow.png
```

## Build, Style Check & Run
```bash
# Compile strictly (GNU89, zero warnings)
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh

# Check Betty style & documentation
betty *.c *.h

# Run interactively
./hsh

# Run non-interactively
echo "/bin/ls -la" | ./hsh
```

---

## Project Details & Comprehensive Reference

This section summarizes the full `holbertonschool-simple_shell` implementation:
1. Project requirements, compiler/style rules, and memory-safety constraints.
2. Core OS/shell concepts (`PID`/`PPID`, `isatty`, `getline`, `strtok`, `execve`, `fork`, `wait`, zombie processes, `stat`, `environ`, `PATH`).
3. Link to the editable draw.io flowchart ([`docs/assets/shell_architecture.drawio`](docs/assets/shell_architecture.drawio)) and ASCII execution trace.
4. Code-block explanations for all completed modules (`shell.c`, `parser.c`, `error.c`, `path.c`, `main.h`).
5. Verification checklist covering compilation, Betty style, error parity, and Valgrind.

### 1. Project Requirements & Rules

- **Compiler & Standard:** `gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh` on Ubuntu 20.04 LTS.
- **Style:** Strict Betty style (`betty *.c *.h`), max **5 functions per `.c` file**, include-guarded `main.h`.
- **No extra `.c` files in root:** `*.c` compiles every `.c` file in the root directory.
- **Zero memory leaks:** Every `malloc()`, `realloc()`, and `getline()` buffer must be freed.
- **Error format:** Match `/bin/sh` (`<prog_name>: <line_no>: <cmd>: not found\n` on `stderr`).

### 2. How a UNIX Shell Works (REPL Loop)

A shell is an ordinary C program running in a loop (**Read, Eval, Print, Loop**):

```text
+-------------------------------------------------------------------+
|                        YOUR TERMINAL (bash)                       |
|                                                                   |
|  1. Prompt  -->  If isatty(STDIN_FILENO): write "($) "            |
|  2. Read    -->  getline(&line, &cap, stdin); EOF (-1) -> exit    |
|  3. Split   -->  argv = tokenize_line(line) via strtok()          |
|  4. Builtin?-->  exit / env run in parent BEFORE fork (Tasks 5-6) |
|  5. PATH?   -->  find_command_path(argv[0]) via access() (Task 4) |
|  6. Run     -->  fork() -> child: execve() -> parent: wait()      |
|  7. Cleanup -->  free_argv(argv), loop back to step 1             |
+-------------------------------------------------------------------+
```

#### Interactive vs. Non-Interactive Mode (`isatty`)
- **Interactive:** `isatty(STDIN_FILENO)` returns `1` -> print `($) `.
- **Non-interactive:** `echo "/bin/ls" | ./hsh` -> `isatty(STDIN_FILENO)` returns `0` -> **do not** print `($) `.

### 3. Core OS Concepts & System Calls

#### A. Processes, PID, PPID & the Process Table
- Every running program is a **process** with a unique **PID** (`getpid()`) and a parent **PPID** (`getppid()`).
- The kernel tracks active processes in the **process table** (`PID`, `PPID`, state `R`/`S`/`Z`, exit status).

```c
#include <stdio.h>
#include <unistd.h>

int main(void)
{
	printf("My PID:     %u\n", getpid());
	printf("Parent PID: %u\n", getppid());
	return (0);
}
```
Running this multiple times in the same shell changes `My PID` every time, while `Parent PID` stays equal to `echo $$`.

#### B. Reading Lines Safely (`getline` & `EOF`)
`getline(&line, &cap, stdin)` allocates and grows `line` automatically.
- Initialize `char *line = NULL; size_t cap = 0;`.
- Returns bytes read on success (including `\n`), or **`-1`** on **EOF** (`Ctrl+D`) / error.
- Always call `free(line);` once after the loop ends.

#### C. Splitting Input into `argv` (`strtok`)
`execve()` requires a **`NULL`-terminated array of strings**: `{"/bin/ls", "-la", "/var", NULL}`.
- First call: `strtok(line, " \t\r\n")`
- Next calls: `strtok(NULL, " \t\r\n")`
- **Critical trap:** `strtok()` modifies the buffer in place by inserting `\0`. Never run `strtok()` directly on `environ` (copy `PATH` first).

#### D. Executing Programs (`execve`)
```c
int execve(const char *pathname, char *const argv[], char *const envp[]);
```
- Replaces the current process image (stack, heap, data) with `pathname`.
- **On success, it never returns.** Any code placed right after `execve()` only runs if launching **failed** (`-1`).
- Always pass `environ` as `envp` so child programs inherit environment variables.
- Always terminate `argv` with `NULL`, or `execve()` reads out of bounds.

#### E. Cloning Processes (`fork`)
```text
                pid = fork();
               /             \
   Parent Process           Child Process
   pid == child_pid (> 0)   pid == 0
   Calls wait(&status)      Calls execve(command_path, argv, environ)
   Stays alive as hsh!      Replaced by /bin/ls, then exits
```
- `fork()` returns `< 0` on error, `0` in the child, and `child_pid` (`> 0`) in the parent.

#### F. Zombie Processes & `wait()`
- A **zombie (defunct)** process (`Z+` in `ps aux`) is a finished child whose exit status has not been read by its parent.
- In an infinite shell loop, zombies accumulate until the system hits its process limit.
- `wait(&status)` pauses the parent, **reaps** the child from the process table, and records its exit status.
- Use `WIFEXITED(status)` and `WEXITSTATUS(status)` to read the exit code (`0`, `127`, etc.).
- In the child after a failed `execve()`, call **`_exit(127)`** (not `exit(127)`) to avoid flushing parent stdio buffers twice.

#### G. Environment (`environ`), `access()`, & `PATH`
- `extern char **environ;` is a `NULL`-terminated array of `KEY=VALUE` strings.
- For commands without `/`, scan `environ` for `PATH=`, test each `<dir>/<cmd>` candidate with `access(candidate, X_OK)`, and return `127` + `print_not_found()` **without calling `fork()`** if not found.

### 4. Code Block Explanations (Tasks 0–3)

#### `shell.c` — Main Loop & Process Execution
- **`main(int argc, char **argv)`:** Ignores `argc` and passes `argv[0]` (program name for error messages) to `shell_loop()`.
- **`shell_loop(const char *prog_name)`:**
  - Checks `isatty(STDIN_FILENO)` once before the loop.
  - Writes `"($) "` only in interactive mode.
  - Calls `getline(&line, &cap, stdin)`. On `-1`, writes `"\n"` if interactive and breaks cleanly.
  - Increments `line_no` for `/bin/sh`-style errors.
  - Calls `tokenize_line(line)` (Task 3). If non-`NULL`, calls `execute_argv()` and then `free_argv(argv)`.
  - Frees `line` before returning `last_status`.
- **`execute_argv(char **argv, const char *prog_name, unsigned long line_no)`:**
  - Calls `fork()`.
  - Child (`pid == 0`): calls `execve(command_path, argv, environ)`. If it returns, prints `<prog>: <line>: <cmd>: not found\n` and calls `_exit(127)`.
  - Parent (`pid > 0`): calls `wait(&status)` and returns `WEXITSTATUS(status)` if `WIFEXITED(status)`.

#### `parser.c` — Argument Splitting & Cleanup
- **`tokenize_line(char *line)`:** Splits `line` on `" \t\r\n"` using `strtok()`, duplicates tokens into a dynamically grown `char **argv` array, and appends the required `NULL` terminator.
- **`free_argv(char **argv)`:** Frees each duplicated token string and then frees the `argv` pointer array itself.

#### `error.c` — Error Reporting (No `printf`)
- **`str_len(const char *s)`:** Computes string length safely without `<string.h>` overhead.
- **`write_ulong(unsigned long n)`:** Writes the 1-based line number directly to `STDERR_FILENO` via `write()`.
- **`print_not_found(prog_name, line_no, cmd)`:** Formats `<prog_name>: <line_no>: <cmd>: not found\n` to `STDERR_FILENO`, matching `/bin/sh`.

#### `main.h` — Shared Header
- Uses `#ifndef MAIN_H` / `#define MAIN_H` / `#endif` include guards.
- Declares `extern char **environ;` and prototypes for all functions across `shell.c`, `parser.c`, `path.c`, and `error.c`.

### 5. Code Block Explanations (Tasks 4–6)

#### `path.c` — `PATH` Resolution (Task 4)
- **`copy_string(const char *str)`:** Duplicates a string into newly allocated memory.
- **`join_path(const char *dir, const char *cmd)`:** Allocates and builds `<dir>/<cmd>` from a `PATH` directory and command name.
- **`search_path_entry(const char *start, size_t len, const char *cmd)`:** Checks a single `PATH` entry (treating an empty entry as `"."`), builds the candidate path with `join_path()`, and tests executability with `access(candidate, X_OK)`.
- **`search_path(const char *path, const char *cmd)`:** Walks through colon-separated directories in `PATH` without mutating `environ` and returns the first executable match.
- **`find_command_path(const char *cmd)`:** If `cmd` contains `'/'`, checks `access(cmd, X_OK)` directly and returns a copy; otherwise locates `"PATH="` in `environ` and delegates to `search_path()`.

#### `shell.c` — Built-ins & Pre-Fork Resolution (Tasks 4–6)
- **`print_environment(void)` (Task 6):** Loops through `environ` and prints each `KEY=VALUE` entry followed by a newline.
- **Built-in checks in `shell_loop()` (Tasks 5 & 6):** Handles `"exit"` (frees `argv`, breaks to `free(line)`, and returns `last_status`) and `"env"` (calls `print_environment()`, frees `argv`, and continues) **before** `fork()`.
- **Path lookup in `execute_argv()` (Task 4):** Calls `find_command_path(argv[0])` **before** `fork()`. If `NULL`, calls `print_not_found()` and returns `127` without spawning a child process; otherwise frees `command_path` after `wait()` completes.

#### `main.h` — Updated Prototypes
- Adds the prototype for `char *find_command_path(const char *cmd);` so `shell.c` can call the `PATH` resolver implemented in `path.c`.

### 6. Verification Checklist
```bash
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh
betty *.c *.h
printf "/bin/ls\n/bin/ls -la\n     \n" | ./hsh
echo "qwerty" | ./hsh
echo "qwerty" | /bin/sh
printf "ls\nenv\nexit\n" | ./hsh
printf "/bin/ls -l\n" | valgrind --leak-check=full --show-leak-kinds=all ./hsh
```

## Additional Reference
- [PLD - Everything you need to code your own shell - execve, fork, wait (Code with Mart)](https://youtu.be/87HcvFpH71w)