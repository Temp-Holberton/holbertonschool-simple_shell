#include "main.h"

/**
 * execute_argv - forks and executes a command vector using execve
 * @argv: NULL-terminated argument vector
 * @prog_name: argv[0] of the shell
 * @line_no: 1-based input line counter
 *
 * Return: exit status of child process, or 127 on exec failure
 */
int execute_argv(char **argv, const char *prog_name, unsigned long line_no)
{
	pid_t pid;
	int status = 0;

	if (argv == NULL || argv[0] == NULL)
		return (0);
	pid = fork();
	if (pid < 0)
	{
		perror(prog_name != NULL ? prog_name : "hsh");
		return (1);
	}
	if (pid == 0)
	{
		execve(argv[0], argv, environ);
		print_not_found(prog_name, line_no, argv[0]);
		_exit(127);
	}
	if (wait(&status) < 0)
		return (1);
	if (WIFEXITED(status))
		return (WEXITSTATUS(status));
	return (1);
}

/**
 * shell_loop - reads single-word commands and executes them
 * @prog_name: argv[0] of the shell
 *
 * Return: last command status
 */
int shell_loop(const char *prog_name)
{
	char *line = NULL, *start, *end;
	size_t cap = 0;
	ssize_t nread;
	char *argv[2];
	unsigned long line_no = 0;
	int interactive = isatty(STDIN_FILENO), last_status = 0;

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
		start = line;
		while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n')
			start++;
		end = start;
		while (*end != '\0' && *end != ' ' && *end != '\t' && *end != '\r' && *end != '\n')
			end++;
		*end = '\0';
		if (*start != '\0')
		{
			argv[0] = start;
			argv[1] = NULL;
			last_status = execute_argv(argv, prog_name, line_no);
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
