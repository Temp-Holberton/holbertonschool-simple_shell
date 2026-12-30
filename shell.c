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
				free_argv(argv);
				break;
			}

			if (_strcmp(argv[0], "env") == 0)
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
