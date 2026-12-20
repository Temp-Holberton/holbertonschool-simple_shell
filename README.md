# holbertonschool-simple_shell

A custom UNIX command interpreter (`hsh`) written in GNU89 C for Ubuntu 20.04 LTS, targeting Betty style compliance and zero memory leaks.

## Ownership & Scope

- **Tasks 0–3 (Layal Abdullah):** Documentation (`README.md`, `man_1_simple_shell`, `AUTHORS`), Betty style compliance, core execution loop (`fork`, `execve`, `wait`, `EOF` handling), and argument tokenization.
- **Tasks 4–6 (Ibtisam Alzuayr):** Assignment descriptions only in this draft; implementation details (`PATH` resolution, `exit` built-in, `env` built-in) are owned by Ibtisam.

## Compilation

    gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh

## Usage

Interactive mode:

    ./hsh

Non-interactive mode:

    echo "/bin/ls" | ./hsh

## Task Overview

- **Task 0:** `README.md`, `man_1_simple_shell`, `AUTHORS`
- **Task 1:** Betty-compliant C code and documentation
- **Task 2:** Simple shell 0.1 (single-word commands, prompt, `EOF`, `execve` with `environ`)
- **Task 3:** Simple shell 0.2 (command-line arguments via tokenization)
- **Task 4:** Simple shell 0.3 (`PATH` lookup before `fork`)
- **Task 5:** Simple shell 0.4 (`exit` built-in)
- **Task 6:** Simple shell 1.0 (`env` built-in)
