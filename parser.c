#include "main.h"

/**
 * is_delim - checks whether a character is a whitespace delimiter
 * @c: character to inspect
 *
 * Return: 1 if delimiter, 0 otherwise
 */
static int is_delim(char c)
{
	return (c == ' ' || c == '\t' || c == '\r' || c == '\n');
}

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
 * tokenize_line - splits a command line into an argv array without strtok
 * @line: input command buffer
 *
 * Return: NULL-terminated array of duplicated tokens, or NULL on failure/empty
 */
char **tokenize_line(char *line)
{
	char **argv, **tmp;
	size_t i = 0, start, len, count = 0, cap = 8;

	if (line == NULL)
		return (NULL);
	argv = malloc(sizeof(char *) * cap);
	if (argv == NULL)
		return (NULL);
	while (line[i] != '\0')
	{
		while (line[i] != '\0' && is_delim(line[i]))
			i++;
		if (line[i] == '\0')
			break;
		start = i;
		while (line[i] != '\0' && !is_delim(line[i]))
			i++;
		len = i - start;
		if (count + 1 >= cap)
		{
			argv[count] = NULL;
			tmp = resize_argv(argv, count + 1, cap * 2);
			if (tmp == NULL)
				return (NULL);
			argv = tmp;
			cap *= 2;
		}
		argv[count] = malloc(len + 1);
		if (argv[count] == NULL)
		{
			free_argv(argv);
			return (NULL);
		}
		_memcpy(argv[count], line + start, len);
		argv[count][len] = '\0';
		count++;
	}
	if (count == 0)
	{
		free(argv);
		return (NULL);
	}
	argv[count] = NULL;
	return (argv);
}
