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
 * resize_argv - grows a NULL-terminated argv array using malloc/_memcpy/free
 * @argv: existing argument array
 * @old_cap: current element capacity
 * @new_cap: target element capacity
 *
 * Return: newly allocated array, or NULL on failure (frees argv on failure)
 */
static char **resize_argv(char **argv, size_t old_cap, size_t new_cap)
{
	char **tmp;

	tmp = malloc(sizeof(char *) * new_cap);
	if (tmp == NULL)
	{
		free_argv(argv);
		return (NULL);
	}
	_memcpy((char *)tmp, (char *)argv, sizeof(char *) * old_cap);
	free(argv);
	return (tmp);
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
			argv[count] = NULL;
			tmp = resize_argv(argv, count + 1, cap * 2);
			if (tmp == NULL)
				return (NULL);
			argv = tmp;
			cap *= 2;
		}
		argv[count] = malloc((size_t)str_len(token) + 1);
		if (argv[count] == NULL)
		{
			free_argv(argv);
			return (NULL);
		}
		_memcpy(argv[count], token, (size_t)str_len(token) + 1);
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
