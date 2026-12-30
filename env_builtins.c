#include "main.h"

static int env_on_heap;

/**
 * free_env_array - frees a NULL-terminated heap-allocated environment array
 * @env: array to free
 */
static void free_env_array(char **env)
{
	size_t i = 0;

	if (env == NULL)
		return;
	while (env[i] != NULL)
	{
		free(env[i]);
		i++;
	}
	free(env);
}

/**
 * free_shell_env - frees environ if it was duplicated onto the heap
 */
void free_shell_env(void)
{
	if (env_on_heap)
	{
		free_env_array(environ);
		environ = NULL;
		env_on_heap = 0;
	}
}

/**
 * build_env_entry - allocates a "NAME=VALUE" string
 * @name: variable name
 * @value: variable value
 *
 * Return: newly allocated entry, or NULL on failure
 */
static char *build_env_entry(const char *name, const char *value)
{
	char *entry;
	int name_len = str_len(name);
	int val_len = str_len(value);

	entry = malloc((size_t)name_len + (size_t)val_len + 2);
	if (entry == NULL)
		return (NULL);
	_memcpy(entry, name, (size_t)name_len);
	entry[name_len] = '=';
	_memcpy(entry + name_len + 1, value, (size_t)val_len + 1);
	return (entry);
}

/**
 * find_env_index - locates an environment variable index by name
 * @name: variable name to search for
 * @count: optional output pointer for total env entries
 *
 * Return: index if found, or -1 if not found
 */
static int find_env_index(const char *name, size_t *count)
{
	size_t i = 0;
	int nlen = str_len(name);
	int found = -1;

	while (environ != NULL && environ[i] != NULL)
	{
		if (found == -1 && _strcmp(environ[i], name) != 0)
		{
			int j = 0;

			while (j < nlen && environ[i][j] == name[j])
				j++;
			if (j == nlen && environ[i][j] == '=')
				found = (int)i;
		}
		i++;
	}
	if (count != NULL)
		*count = i;
	return (found);
}

/**
 * builtin_setenv - sets or updates an environment variable
 * @argv: argument vector (setenv VARIABLE VALUE)
 *
 * Return: 0 on success, 1 on failure
 */
int builtin_setenv(char **argv)
{
	size_t count = 0, i;
	int idx;
	char *entry, **new_env;

	if (argv[1] == NULL || argv[2] == NULL)
		return (0);
	if (argv[3] != NULL || argv[1][0] == '\0')
	{
		write(STDERR_FILENO, "setenv: usage: setenv VARIABLE VALUE\n", 37);
		return (1);
	}
	for (i = 0; argv[1][i] != '\0'; i++)
	{
		if (argv[1][i] == '=')
		{
			write(STDERR_FILENO, "setenv: invalid variable name\n", 30);
			return (1);
		}
	}
	entry = build_env_entry(argv[1], argv[2]);
	if (entry == NULL)
		return (1);
	idx = find_env_index(argv[1], &count);
	new_env = malloc(sizeof(char *) * (count + (idx == -1 ? 2 : 1)));
	if (new_env == NULL)
	{
		free(entry);
		return (1);
	}
	for (i = 0; i < count; i++)
	{
		if ((int)i == idx)
			new_env[i] = entry;
		else
		{
			new_env[i] = malloc((size_t)str_len(environ[i]) + 1);
			if (new_env[i] == NULL)
			{
				if (idx == -1 || (int)i < idx)
					free(entry);
				free_env_array(new_env);
				return (1);
			}
			_memcpy(new_env[i], environ[i], (size_t)str_len(environ[i]) + 1);
		}
	}
	if (idx == -1)
		new_env[count++] = entry;
	new_env[count] = NULL;
	if (env_on_heap)
		free_env_array(environ);
	environ = new_env;
	env_on_heap = 1;
	return (0);
}

/**
 * builtin_unsetenv - removes an environment variable
 * @argv: argument vector (unsetenv VARIABLE)
 *
 * Return: 0 on success, 1 on failure
 */
int builtin_unsetenv(char **argv)
{
	size_t count = 0, i, j = 0;
	int idx;
	char **new_env;

	if (argv[1] == NULL)
		return (0);
	if (argv[2] != NULL || argv[1][0] == '\0')
	{
		write(STDERR_FILENO, "unsetenv: usage: unsetenv VARIABLE\n", 35);
		return (1);
	}
	idx = find_env_index(argv[1], &count);
	if (idx == -1)
		return (0);
	new_env = malloc(sizeof(char *) * count);
	if (new_env == NULL)
		return (1);
	for (i = 0; i < count; i++)
	{
		if ((int)i == idx)
			continue;
		new_env[j] = malloc((size_t)str_len(environ[i]) + 1);
		if (new_env[j] == NULL)
		{
			new_env[j] = NULL;
			free_env_array(new_env);
			return (1);
		}
		_memcpy(new_env[j], environ[i], (size_t)str_len(environ[i]) + 1);
		j++;
	}
	new_env[j] = NULL;
	if (env_on_heap)
		free_env_array(environ);
	environ = new_env;
	env_on_heap = 1;
	return (0);
}
