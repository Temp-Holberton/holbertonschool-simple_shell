# `holbertonschool-simple_shell` — Custom UNIX Shell (`hsh`)

A custom UNIX command-line interpreter (`hsh`) written in **GNU89 C** for Ubuntu 20.04 LTS, compliant with the **Betty** coding and documentation standards.

## Current Status
- **Tasks 0–3 (Completed — Layal Abdullah):**
  - Project files: `README.md`, `AUTHORS`, `man_1_simple_shell`.
  - Core shell: Betty-compliant `main.h` and `error.c`, `shell.c` (`fork`/`execve`/`wait`/`EOF`), and `parser.c` (`tokenize_line`/`free_argv`).
- **Tasks 4–6 (Completed — Ibtisam Alzuayr):**
  - `PATH` resolution (`path.c`).
  - `exit` built-in (`shell.c`).
  - `env` built-in (`shell.c`).
- **Tasks 9–13 (Completed — Layal Abdullah):**
  - **Task 9:** Custom buffered `_getline()` (`getline.c`) using `read()` and `static` state.
  - **Task 10:** Custom tokenizer without `strtok` (`parser.c`).
  - **Task 11:** `exit [status]` built-in with `sh`-style illegal number error handling (`shell.c`).
  - **Task 12:** `Ctrl+C` (`SIGINT`) handling via `signal()` so the shell stays alive when the user presses `^C` (`shell.c`, `main.h`).
  - **Task 13:** `setenv` and `unsetenv` built-ins with heap-managed `environ` and clean teardown (`env_builtins.c`, `main.h`, `shell.c`).
  - `ltrace`-safe helpers: `_strcmp`, `_memcpy`, and `malloc`/`free`-based resizing.

## Complete Reference Documentation
- **[`docs/LEARNING_MANUAL.md`](docs/LEARNING_MANUAL.md)** — Complete learning manual with plain-English explanations, full source code blocks (`main.h`, `shell.c`, `parser.c`, `path.c`, `error.c`), and per-file flowchart references under `docs/assets/`.

## Repository Structure
```text
holbertonschool-simple_shell/
├── .gitignore                     # Ignores compiled `hsh`, `*.o`, `*.swp`, `.DS_Store`
├── AUTHORS                        # [Task 0] Contributor names and emails
├── README.md                      # [Task 0] Project overview, build, usage & project details
├── man_1_simple_shell             # [Task 0] UNIX manual page (man ./man_1_simple_shell)
├── main.h                         # Include guards, headers (<signal.h>), extern environ, prototypes
├── error.c                        # str_len(), _strcmp(), _memcpy(), write_ulong(), print_not_found()
├── getline.c                      # [Task 9] ensure_line_capacity(), _getline()
├── env_builtins.c                 # [Task 13] free_env_array(), free_shell_env(), build_env_entry(), find_env_index(), builtin_setenv(), builtin_unsetenv()
├── shell.c                        # [Tasks 11-13] handle_sigint(), parse_exit_status(), print_illegal_exit(), execute_argv(), shell_loop(), main()
├── parser.c                       # [Task 10] is_delim(), free_argv(), resize_argv(), tokenize_line()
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
2. Core OS/shell concepts (`PID`/`PPID`, `isatty`, `_getline`, tokenization, `execve`, `fork`, `wait`, zombie processes, `access`, `environ`, `PATH`, `signal`).
3. Link to the editable draw.io flowchart ([`docs/assets/shell_architecture.drawio`](docs/assets/shell_architecture.drawio)) and ASCII execution trace.
4. Code-block explanations for all completed modules (`shell.c`, `parser.c`, `error.c`, `path.c`, `env_builtins.c`, `main.h`).
5. Verification checklist covering compilation, Betty style, `ltrace` allowed functions, error parity, and Valgrind.

### 1. Project Requirements & Rules

- **Compiler & Standard:** `gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh` on Ubuntu 20.04 LTS.
- **Style:** Strict Betty style (`betty *.c *.h`), max **5 functions per `.c` file**, include-guarded `main.h`.
- **No extra `.c` files in root:** `*.c` compiles every `.c` file in the root directory.
- **Zero memory leaks:** Every `malloc()`, `_getline()`, and heap-allocated `environ` buffer must be freed.
- **Allowed functions (`ltrace`):** Avoid `getline`, `strtok`, `memcpy`, `strcmp`, `realloc`, `setenv`, and `unsetenv`—use custom equivalents (`_getline`, `tokenize_line`, `_memcpy`, `_strcmp`, `malloc`/`_memcpy`/`free` resizing, `builtin_setenv`, and `builtin_unsetenv`).
- **Error format:** Match `/bin/sh`:
  - Command not found: `<prog_name>: <line_no>: <cmd>: not found\n` on `stderr`.
  - Invalid `exit` status: `<prog_name>: <line_no>: exit: Illegal number: <arg>\n` on `stderr`.

### 2. How a UNIX Shell Works (REPL Loop)

A shell is an ordinary C program running in a loop (**Read, Eval, Print, Loop**):

```text
+-------------------------------------------------------------------+
|                        YOUR TERMINAL (bash)                       |
|                                                                   |
|  1. Prompt  -->  If isatty(STDIN_FILENO): write "($) "            |
|  2. Signal  -->  signal(SIGINT, handle_sigint) keeps hsh alive    |
|  3. Read    -->  _getline(&line, &cap, STDIN_FILENO); -1 -> exit |
|  4. Split   -->  argv = tokenize_line(line) (no strtok)          |
|  5. Builtin?-->  exit/env/setenv/unsetenv run BEFORE fork         |
|  6. PATH?   -->  find_command_path(argv[0]) via access() (Task 4) |
|  7. Run     -->  fork() -> child: execve() -> parent: wait()      |
|  8. Cleanup -->  free_argv(argv), loop back to step 1             |
+-------------------------------------------------------------------+
```

#### Interactive vs. Non-Interactive Mode (`isatty`)
- **Interactive:** `isatty(STDIN_FILENO)` returns `1` -> print `($) ` and install the `SIGINT` handler.
- **Non-interactive:** `echo "/bin/ls" | ./hsh` -> `isatty(STDIN_FILENO)` returns `0` -> **do not** print `($) `.

### 3. Core OS Concepts & System Calls

- **Processes, PID & PPID:**
  - Every running program is a process with a unique **PID** (`getpid()`) and parent **PPID** (`getppid()`).
- **Reading Lines Safely (`_getline` & `EOF`):**
  - `_getline(&line, &cap, STDIN_FILENO)` reads in `READ_BUF_SIZE` chunks via `read()` and grows `line` with `malloc` + `_memcpy` + `free`.
  - Returns bytes read on success (including `\n`), or **`-1`** on **EOF** (`Ctrl+D`) / error.
- **Splitting Input into `argv` (Custom Tokenizer):**
  - `tokenize_line()` scans spans delimited by `' '`, `'\t'`, `'\r'`, and `'\n'` without mutating the buffer via `strtok()`.
  - Each token is copied into a heap buffer inside a `NULL`-terminated `char **argv` array.
- **Executing Programs (`execve`), `fork()`, & `wait()`:**
  - `fork()` clones the shell; the child restores `SIGINT` to `SIG_DFL` and calls `execve(command_path, argv, environ)`.
  - If `execve()` fails, the child prints the error and calls **`_exit(127)`**.
  - The parent calls `wait(&status)` to reap the child and read `WEXITSTATUS(status)`.
- **Environment (`environ`), `access()`, & `PATH`:**
  - `extern char **environ;` is a `NULL`-terminated array of `KEY=VALUE` strings.
  - For commands without `/`, scan `environ` for `PATH=`, test each `<dir>/<cmd>` candidate with `access(candidate, X_OK)`, and return `127` + `print_not_found()` **without calling `fork()`** if not found.
- **Signal Handling (`signal` & `SIGINT`):**
  - Installing `signal(SIGINT, handle_sigint)` in interactive mode catches `Ctrl+C`, writes `"\n($) "`, and keeps `hsh` running.

### 4. Code Block Explanations (Advanced Tasks)

- **`getline.c` — Custom Buffered `_getline` (Task 9 — Completed by Layal Abdullah):**
  - **`ensure_line_capacity()`:** Grows `*lineptr` using `malloc()`, `_memcpy()`, and `free()` (avoiding `realloc` for `ltrace` compliance and preserving the old pointer on failure).
  - **`_getline()`:** Maintains a `static` `1024`-byte read buffer (`buf`, `pos`, `len`), refills via `read(fd, buf, READ_BUF_SIZE)` only when exhausted, copies until `\n` or EOF, and NUL-terminates the result.
- **`parser.c` — Tokenizer Without `strtok` (Task 10 — Completed by Layal Abdullah):**
  - **`is_delim()`:** Identifies `' '`, `'\t'`, `'\r'`, and `'\n'`.
  - **`resize_argv()`:** Reallocates the `argv` pointer array using `malloc()`, `_memcpy()`, and `free()` while preserving the `NULL` sentinel for safe cleanup.
  - **`tokenize_line()`:** Advances `start`/`i` index pairs across tokens and duplicates each slice with `_memcpy()`, removing `strtok()` completely.
- **`shell.c` — `exit [status]` Built-in (Task 11 — Completed by Layal Abdullah):**
  - **`parse_exit_status()`:** Parses a non-negative integer argument without calling `atoi()` and returns `val % 256`.
  - **`print_illegal_exit()`:** Prints `<prog_name>: <line_no>: exit: Illegal number: <arg>\n` to `STDERR_FILENO` and sets exit status to `2` when an invalid argument (e.g., `-98` or `abc`) is passed.
- **`shell.c` & `main.h` — `Ctrl+C` (`SIGINT`) Handling (Task 12 — Completed by Layal Abdullah):**
  - **`handle_sigint()`:** Writes `"\n($) "` on `SIGINT` so `hsh` does not quit when the user presses `Ctrl+C`.
  - **`shell_loop()`:** Calls `signal(SIGINT, handle_sigint)` when running interactively.
  - **`execute_argv()`:** Restores `signal(SIGINT, SIG_DFL)` in the child before `execve()` so foreground commands can still be interrupted with `Ctrl+C`.
- **`env_builtins.c` — `setenv` & `unsetenv` Built-ins (Task 13 — Completed by Layal Abdullah):**
  - **`builtin_setenv()`:**
    - Syntax: `setenv VARIABLE VALUE`.
    - Creates or updates `NAME=VALUE` in a heap-allocated copy of `environ`.
    - Treats missing arguments as a no-op returning `0`; prints usage/name errors to `stderr` for extra args or `'='` in the variable name.
  - **`builtin_unsetenv()`:**
    - Syntax: `unsetenv VARIABLE`.
    - Removes the matching variable by rebuilding `environ` on the heap.
    - Treats zero arguments or a missing variable as a no-op returning `0`; prints usage errors to `stderr` for invalid invocations.
  - **`free_shell_env()`:** Frees `environ` on exit only when `env_on_heap` is set, preventing Valgrind leaks.

### 5. Verification Checklist
```bash
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh
betty *.c *.h
printf "/bin/ls\n/bin/ls -la\n     \n" | ./hsh
echo "qwerty" | ./hsh
echo "exit -98" | ./hsh 2>&1; echo "status=$?"
printf "setenv FOO bar\nenv\nunsetenv FOO\nenv\n" | ./hsh | grep FOO
printf "ls\nenv\nexit 98\n" | ./hsh; echo $?
printf "/bin/ls -l\n" | valgrind --leak-check=full --show-leak-kinds=all ./hsh
```

## Additional Reference
- [PLD - Everything you need to code your own shell - execve, fork, wait (Code with Mart)](https://youtu.be/87HcvFpH71w)