# Simple Shell (`hsh`) — Comprehensive Learning Manual

This manual explains how a UNIX command-line interpreter (`hsh`) works from the ground up, documents every core system call used in the project, and walks through the complete source code and flowchart for each file in the repository.

---

## 1. The Big Picture: How Does a UNIX Shell Work?

A **shell** (like `bash`, `sh`, or `hsh`) is a C program that runs in a loop called a **REPL** (**R**ead, **E**val, **P**rint, **L**oop):

1. **PROMPT:** If a human is typing in a terminal, print `($) `.
2. **READ:** Wait for the user to type a line and press Enter (`getline`). If `Ctrl+D` (`EOF`) is received, stop the loop cleanly.
3. **PARSE (SPLIT):** Cut that line into separate words (`strtok`).
   - Input string: `"/bin/ls -la\n"`
   - Output array (`argv`): `["/bin/ls", "-la", NULL]`
4. **DECIDE & RUN:**
   - If the command is a **built-in** (`exit`, `env`), the shell handles it directly inside the parent process.
   - If the command is an **external program** (`/bin/ls`, `ls`, `./hbtn_ls`), resolve its executable path via `PATH` if needed, then execute it with `fork()` + `execve()` + `wait()`.
5. **CLEAN UP:** Free dynamically allocated memory for the line's argument vector and repeat from Step 1.

---

## 2. Core Concepts (Plain English)

### A. Interactive vs. Non-Interactive Mode (`isatty`)
- **Interactive mode:** Running `./hsh` directly in a terminal. `isatty(STDIN_FILENO)` returns `1`, so `($) ` is printed.
- **Non-interactive mode:** Piped input like `echo "/bin/ls" | ./hsh`. `isatty(STDIN_FILENO)` returns `0`, so no prompt is printed.

### B. Processes: PID & PPID
- Every running program is a **process** with a unique **PID** (Process ID).
- Every process (except the initial kernel process) was created by a parent process (**PPID**).
- When `hsh` runs `/bin/ls`, `hsh` is the **parent** and `/bin/ls` is the **child**.

### C. Why `fork()`, `execve()`, and `wait()` Work Together

| System Call | What It Does | Why It Is Needed |
| :--- | :--- | :--- |
| **`fork()`** | Clones the current process into **parent** (gets `child_pid > 0`) and **child** (gets `0`). | Without `fork()`, calling `execve()` would overwrite the shell itself. |
| **`execve(path, argv, environ)`** | Replaces the current process's memory image with a new program. **On success, it never returns.** | Starts another executable and passes `environ` so it inherits variables like `PATH`, `HOME`, and `USER`. |
| **`wait(&status)`** | Pauses the parent until the child terminates. | Prevents prompt/output interleaving and reaps the child to avoid zombie processes. |

### D. The Environment (`environ`)
Every process inherits a `NULL`-terminated array of `"KEY=VALUE"` strings named `environ` (declared in `main.h` as `extern char **environ;`). It is passed to `execve()`, scanned for `PATH=` during command lookup, and printed by the `env` built-in.

### E. Exit Status (`0`, `1`, `127`)
- `0` = command succeeded.
- `127` = command not found (standard POSIX shell convention).
- `WIFEXITED(status)` checks normal termination, and `WEXITSTATUS(status)` extracts the child's exit code.

---

## 3. Repository Structure & Build Rules

```text
holbertonschool-simple_shell/
├── .gitignore                   # Ignores compiled `hsh`, `*.o`, `*.swp`, `.DS_Store`
├── AUTHORS                      # Contributor names and emails
├── README.md                    # Project overview, build & usage
├── man_1_simple_shell           # UNIX manual page (man ./man_1_simple_shell)
├── main.h                       # Include guards, headers, extern environ, prototypes
├── error.c                      # str_len(), write_ulong(), print_not_found()
├── shell.c                      # main(), shell_loop(), execute_argv(), print_environment()
├── parser.c                     # tokenize_line(), free_argv()
├── path.c                       # copy_string(), join_path(), search_path_entry(), search_path(), find_command_path()
└── docs/
    ├── LEARNING_MANUAL.md       # This comprehensive learning manual
    ├── SHELL_DEEP_DIVE.md       # Comprehensive master reference
    └── assets/                  # Draw.io sources and PNG flowcharts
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

### Hard Rules
- **Compiler & Standard:** `gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh`
- **Style:** Betty compliant (`betty *.c *.h`), max **5 functions per `.c` file**.
- **Memory:** Free every `malloc`, `realloc`, and `getline` buffer before exiting.

---

## 4. Overall Architecture Flowchart

<p align="center">
  <img src="assets/shell_architecture.png" alt="hsh Architecture Flow">
</p>

- Source diagram: [`docs/assets/shell_architecture.drawio`](assets/shell_architecture.drawio)

---

## 5. Module-by-Module Code & Flowcharts

### 5.1 Shared Header (`main.h`)

Declares standard system headers, the global `environ` array, and all function prototypes shared across `parser.c`, `error.c`, `path.c`, and `shell.c`.

```c
#ifndef MAIN_H
#define MAIN_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

/* parser.c */
char **tokenize_line(char *line);
void free_argv(char **argv);

/* error.c */
int str_len(const char *s);
void print_not_found(const char *prog_name, unsigned long line_no,
		     const char *cmd);

/* shell.c */
int execute_argv(char **argv, const char *prog_name, unsigned long line_no);
int shell_loop(const char *prog_name);
char *find_command_path(const char *cmd);
#endif /* MAIN_H */
```

---

### 5.2 Core Shell Loop & Execution (`shell.c`)

<p align="center">
  <img src="assets/shell_flow.png" alt="shell.c Control Flow">
</p>

- Source diagram: [`docs/assets/shell_flow.drawio`](assets/shell_flow.drawio)

`shell.c` manages the REPL loop, handles built-ins (`exit` and `env`) before `fork()`, resolves external command paths via `find_command_path()`, spawns child processes with `fork()` + `execve()`, and waits for completion with `wait()`.

```c
#include "main.h"

/**
 * execute_argv - resolves and executes a command
 * @argv: NULL-terminated argument vector
 * @prog_name: argv[0] of the shell
 * @line_no: 1-based input line counter
 *
 * Return: exit status of child process, or 127 if not found
 */
int execute_argv(char **argv, const char *prog_name, unsigned long line_no)
{
	pid_t pid;
	int status = 0;
	char *command_path;

	if (argv == NULL || argv[0] == NULL)
		return (0);

	command_path = find_command_path(argv[0]);
	if (command_path == NULL)
	{
		print_not_found(prog_name, line_no, argv[0]);
		return (127);
	}

	pid = fork();
	if (pid < 0)
	{
		perror(prog_name != NULL ? prog_name : "hsh");
		free(command_path);
		return (1);
	}
	if (pid == 0)
	{
		execve(command_path, argv, environ);
		print_not_found(prog_name, line_no, argv[0]);
		_exit(127);
	}

	if (wait(&status) < 0)
	{
		free(command_path);
		return (1);
	}

	free(command_path);

	if (WIFEXITED(status))
		return (WEXITSTATUS(status));

	return (1);
}

/**
 * print_environment - prints all environment variables
 */
static void print_environment(void)
{
	char **env;

	for (env = environ; *env != NULL; env++)
		printf("%s\n", *env);
}

/**
 * shell_loop - reads lines, tokenizes arguments, and executes commands
 * @prog_name: argv[0] of the shell
 *
 * Return: last command status
 */
int shell_loop(const char *prog_name)
{
	char *line = NULL;
	size_t cap = 0;
	ssize_t nread;
	char **argv;
	unsigned long line_no = 0;
	int interactive = isatty(STDIN_FILENO);
	int last_status = 0;

	while (1)
	{
		if (interactive)
			write(STDOUT_FILENO, "($) ", 4);

		nread = getline(&line, &cap, stdin);
		if (nread == -1)
		{
			if (interactive)
				write(STDOUT_FILENO, "\n", 1);
			break;
		}

		line_no++;
		argv = tokenize_line(line);

		if (argv != NULL)
		{
			if (strcmp(argv[0], "exit") == 0)
			{
				free_argv(argv);
				break;
			}

			if (strcmp(argv[0], "env") == 0)
			{
				print_environment();
				free_argv(argv);
				continue;
			}

			last_status = execute_argv(argv, prog_name, line_no);
			free_argv(argv);
		}
	}

	free(line);
	return (last_status);
}

/**
 * main - entry point for hsh
 * @argc: argument count
 * @argv: argument vector
 *
 * Return: exit status of shell_loop
 */
int main(int argc, char **argv)
{
	(void)argc;
	return (shell_loop(argv[0]));
}
```

---

### 5.3 Input Tokenizer & Memory Cleanup (`parser.c`)

<p align="center">
  <img src="assets/parser_flow.png" alt="parser.c Control Flow">
</p>

- Source diagram: [`docs/assets/parser_flow.drawio`](assets/parser_flow.drawio)

`parser.c` splits an input line on whitespace (`" \t\r\n"`) using `strtok()`, duplicates each token into a dynamically resized `NULL`-terminated `argv` array, and provides `free_argv()` to release all memory.

```c
#include "main.h"

/**
 * free_argv - frees a NULL-terminated argument vector
 * @argv: argument array to free
 */
void free_argv(char **argv)
{
	size_t i = 0;

	if (argv == NULL)
		return;
	while (argv[i] != NULL)
	{
		free(argv[i]);
		i++;
	}
	free(argv);
}

/**
 * tokenize_line - splits a command line into an argv array
 * @line: mutable input buffer
 *
 * Return: NULL-terminated array of duplicated tokens, or NULL on failure/empty
 */
char **tokenize_line(char *line)
{
	char **argv = NULL;
	char **tmp;
	char *token;
	size_t count = 0;
	size_t cap = 8;

	if (line == NULL)
		return (NULL);
	argv = malloc(sizeof(char *) * cap);
	if (argv == NULL)
		return (NULL);
	token = strtok(line, " \t\r\n");
	while (token != NULL)
	{
		if (count + 1 >= cap)
		{
			cap *= 2;
			tmp = realloc(argv, sizeof(char *) * cap);
			if (tmp == NULL)
			{
				argv[count] = NULL;
				free_argv(argv);
				return (NULL);
			}
			argv = tmp;
		}
		argv[count] = malloc((size_t)str_len(token) + 1);
		if (argv[count] == NULL)
		{
			free_argv(argv);
			return (NULL);
		}
		memcpy(argv[count], token, (size_t)str_len(token) + 1);
		count++;
		token = strtok(NULL, " \t\r\n");
	}
	if (count == 0)
	{
		free(argv);
		return (NULL);
	}
	argv[count] = NULL;
	return (argv);
}
```

---

### 5.4 `PATH` Resolution (`path.c`)

<p align="center">
  <img src="assets/path_flow.png" alt="path.c Control Flow">
</p>

- Source diagram: [`docs/assets/path_flow.drawio`](assets/path_flow.drawio)

`path.c` resolves commands before `fork()`. If a command contains `'/'` (e.g., `/bin/ls` or `./hbtn_ls`), it checks `access(cmd, X_OK)` directly. Otherwise, it scans `environ` for `PATH=` and checks each colon-separated directory without mutating `environ`.

```c
#include "main.h"

/**
 * copy_string - duplicates a string
 * @str: string to duplicate
 *
 * Return: allocated copy, or NULL on failure
 */
static char *copy_string(const char *str)
{
	char *copy;
	int len;

	len = str_len(str);
	copy = malloc(len + 1);
	if (copy == NULL)
		return (NULL);

	memcpy(copy, str, len + 1);
	return (copy);
}

/**
 * join_path - joins a directory and a command
 * @dir: directory from PATH
 * @cmd: command name
 *
 * Return: allocated full path, or NULL on failure
 */
static char *join_path(const char *dir, const char *cmd)
{
	char *full_path;
	int dir_len, cmd_len;

	dir_len = str_len(dir);
	cmd_len = str_len(cmd);
	full_path = malloc(dir_len + cmd_len + 2);
	if (full_path == NULL)
		return (NULL);

	memcpy(full_path, dir, dir_len);
	full_path[dir_len] = '/';
	memcpy(full_path + dir_len + 1, cmd, cmd_len + 1);
	return (full_path);
}

/**
 * search_path_entry - checks one directory in PATH
 * @start: beginning of directory name
 * @len: length of directory name
 * @cmd: command to find
 *
 * Return: allocated command path, or NULL if not found
 */
static char *search_path_entry(const char *start, size_t len,
			       const char *cmd)
{
	char *directory;
	char *candidate;

	if (len == 0)
		directory = ".";
	else
	{
		directory = malloc(len + 1);
		if (directory == NULL)
			return (NULL);
		memcpy(directory, start, len);
		directory[len] = '\0';
	}

	candidate = join_path(directory, cmd);
	if (len != 0)
		free(directory);
	if (candidate == NULL)
		return (NULL);

	if (access(candidate, X_OK) == 0)
		return (candidate);

	free(candidate);
	return (NULL);
}

/**
 * search_path - searches all directories in PATH
 * @path: PATH environment value
 * @cmd: command to find
 *
 * Return: allocated command path, or NULL if not found
 */
static char *search_path(const char *path, const char *cmd)
{
	const char *start;
	const char *end;
	char *candidate;
	size_t len;

	start = path;
	while (1)
	{
		end = start;
		while (*end != ':' && *end != '\0')
			end++;

		len = end - start;
		candidate = search_path_entry(start, len, cmd);
		if (candidate != NULL)
			return (candidate);

		if (*end == '\0')
			break;
		start = end + 1;
	}
	return (NULL);
}

/**
 * find_command_path - finds the executable path of a command
 * @cmd: command to search for
 *
 * Return: allocated executable path, or NULL if not found
 */
char *find_command_path(const char *cmd)
{
	char **env;
	char *path;
	int i;

	if (cmd == NULL || cmd[0] == '\0')
		return (NULL);

	for (i = 0; cmd[i] != '\0'; i++)
	{
		if (cmd[i] == '/')
		{
			if (access(cmd, X_OK) == 0)
				return (copy_string(cmd));
			return (NULL);
		}
	}

	path = NULL;
	for (env = environ; *env != NULL; env++)
	{
		if (strncmp(*env, "PATH=", 5) == 0)
		{
			path = *env + 5;
			break;
		}
	}

	if (path == NULL)
		return (NULL);

	return (search_path(path, cmd));
}
```

---

### 5.5 Error Reporting (`error.c`)

<p align="center">
  <img src="assets/error_flow.png" alt="error.c Control Flow">
</p>

- Source diagram: [`docs/assets/error_flow.drawio`](assets/error_flow.drawio)

`error.c` computes string lengths, prints the 1-based line number recursively using `write()`, and formats `/bin/sh`-compatible `<prog_name>: <line_no>: <cmd>: not found\n` messages on `STDERR_FILENO`.

```c
#include "main.h"

/**
 * str_len - computes the length of a NUL-terminated string
 * @s: input string
 *
 * Return: number of bytes before NUL terminator
 */
int str_len(const char *s)
{
	int len = 0;

	if (s == NULL)
		return (0);
	while (s[len] != '\0')
		len++;
	return (len);
}

/**
 * write_ulong - writes an unsigned long in base 10 to stderr
 * @n: number to write
 */
static void write_ulong(unsigned long n)
{
	char c;

	if (n >= 10)
		write_ulong(n / 10);
	c = (char)('0' + (n % 10));
	write(STDERR_FILENO, &c, 1);
}

/**
 * print_not_found - prints sh-style command not found error to stderr
 * @prog_name: argv[0] of the shell
 * @line_no: 1-based input line counter
 * @cmd: command name that failed
 */
void print_not_found(const char *prog_name, unsigned long line_no,
		     const char *cmd)
{
	const char *prefix = (prog_name != NULL) ? prog_name : "hsh";

	write(STDERR_FILENO, prefix, str_len(prefix));
	write(STDERR_FILENO, ": ", 2);
	write_ulong(line_no);
	write(STDERR_FILENO, ": ", 2);
	if (cmd != NULL)
		write(STDERR_FILENO, cmd, str_len(cmd));
	write(STDERR_FILENO, ": not found\n", 12);
}
```

---

## 6. Verification & Testing Checklist

```bash
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 *.c -o hsh
betty *.c *.h
printf "/bin/ls\n/bin/ls -la\n     \n" | ./hsh
echo "qwerty" | ./hsh
echo "qwerty" | /bin/sh
printf "ls\nenv\nexit\n" | ./hsh
printf "/bin/ls -l\n" | valgrind --leak-check=full --show-leak-kinds=all ./hsh
```