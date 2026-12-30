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
