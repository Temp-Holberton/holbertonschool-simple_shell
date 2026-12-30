#include "main.h"

/**
 * handle_sigint - handles Ctrl+C (SIGINT) without exiting the shell
 * @sig: signal number (unused)
 */
static void handle_sigint(int sig)
{
	(void)sig;
	write(STDOUT_FILENO, "\n($) ", 5);
}

/**
 * parse_exit_status - parses a non-negative integer status for exit
 * @arg: status argument string
 * @status: pointer to store parsed exit code
 *
 * Return: 0 on success, -1 if arg is invalid
 */
static int parse_exit_status(const char *arg, int *status)
{
	unsigned long val = 0;
	int i = 0;

	if (arg == NULL || arg[0] == '\0')
		return (-1);

	while (arg[i] != '\0')
	{
		if (arg[i] < '0' || arg[i] > '9')
			return (-1);
		val = (val * 10) + (unsigned long)(arg[i] - '0');
		if (val > 2147483647UL)
			return (-1);
		i++;
	}

	*status = (int)(val % 256);
	return (0);
}

/**
 * print_illegal_exit - prints sh-style illegal exit argument error to stderr
 * @prog_name: argv[0] of the shell
 * @line_no: 1-based input line counter
 * @arg: invalid exit argument
 */
static void print_illegal_exit(const char *prog_name, unsigned long line_no,
			       const char *arg)
{
	const char *prefix = (prog_name != NULL) ? prog_name : "hsh";
	char buf[32];
	char rev[32];
	int len = 0, r = 0;

	write(STDERR_FILENO, prefix, str_len(prefix));
	write(STDERR_FILENO, ": ", 2);
	if (line_no == 0)
		buf[len++] = '0';
	else
	{
		while (line_no > 0)
		{
			rev[r++] = (char)('0' + (line_no % 10));
			line_no /= 10;
		}
		while (r > 0)
			buf[len++] = rev[--r];
	}
	write(STDERR_FILENO, buf, len);
	write(STDERR_FILENO, ": exit: Illegal number: ", 24);
	if (arg != NULL)
		write(STDERR_FILENO, arg, str_len(arg));
	write(STDERR_FILENO, "\n", 1);
}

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
		signal(SIGINT, SIG_DFL);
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
 * shell_loop - reads lines, tokenizes arguments, and executes commands
 * @prog_name: argv[0] of the shell
 *
 * Return: last command status
 */
int shell_loop(const char *prog_name)
{
	char *line = NULL, **argv, **env;
	size_t cap = 0;
	ssize_t nread;
	unsigned long line_no = 0;
	int interactive = isatty(STDIN_FILENO), last_status = 0, exit_code;

	if (interactive)
		signal(SIGINT, handle_sigint);
	while (1)
	{
		if (interactive)
			write(STDOUT_FILENO, "($) ", 4);
		nread = _getline(&line, &cap, STDIN_FILENO);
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
			if (_strcmp(argv[0], "exit") == 0)
			{
				if (argv[1] != NULL)
				{
					if (parse_exit_status(argv[1], &exit_code) == 0)
						last_status = exit_code;
					else
					{
						print_illegal_exit(prog_name, line_no, argv[1]);
						last_status = 2;
					}
				}
				free_argv(argv);
				break;
			}
			if (_strcmp(argv[0], "env") == 0)
			{
				for (env = environ; *env != NULL; env++)
					printf("%s\n", *env);
				free_argv(argv);
				continue;
			}
			if (_strcmp(argv[0], "setenv") == 0)
			{
				last_status = builtin_setenv(argv);
				free_argv(argv);
				continue;
			}
			if (_strcmp(argv[0], "unsetenv") == 0)
			{
				last_status = builtin_unsetenv(argv);
				free_argv(argv);
				continue;
			}
			last_status = execute_argv(argv, prog_name, line_no);
			free_argv(argv);
		}
	}
	free(line);
	free_shell_env();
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
