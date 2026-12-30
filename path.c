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

	_memcpy(copy, str, len + 1);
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

	_memcpy(full_path, dir, dir_len);
	full_path[dir_len] = '/';
	_memcpy(full_path + dir_len + 1, cmd, cmd_len + 1);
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
		_memcpy(directory, start, len);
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
