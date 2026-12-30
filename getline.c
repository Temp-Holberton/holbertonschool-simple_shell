#include "main.h"

#define READ_BUF_SIZE 1024

/**
 * ensure_line_capacity - grows *lineptr if needed to hold min_cap bytes
 * @lineptr: address of dynamically allocated line buffer
 * @n: current allocated capacity
 * @min_cap: minimum required capacity including NUL terminator
 *
 * Return: 0 on success, -1 on allocation failure
 */
static int ensure_line_capacity(char **lineptr, size_t *n, size_t min_cap)
{
	char *resized;
	size_t new_cap;
	size_t copy_len;

	if (*lineptr != NULL && *n >= min_cap)
		return (0);

	new_cap = (*n == 0) ? 128 : *n;
	while (new_cap < min_cap)
		new_cap *= 2;

	resized = malloc(new_cap);
	if (resized == NULL)
		return (-1);

	if (*lineptr != NULL)
	{
		copy_len = *n;
		if (copy_len > new_cap)
			copy_len = new_cap;
		_memcpy(resized, *lineptr, copy_len);
		free(*lineptr);
	}

	*lineptr = resized;
	*n = new_cap;
	return (0);
}

/**
 * _getline - reads a line from a file descriptor using a static read buffer
 * @lineptr: address of buffer receiving the line (allocated/grown as needed)
 * @n: capacity of *lineptr
 * @fd: file descriptor to read from (e.g., STDIN_FILENO)
 *
 * Return: number of bytes read (including '\n'), or -1 on EOF or error
 */
ssize_t _getline(char **lineptr, size_t *n, int fd)
{
	static char buf[READ_BUF_SIZE];
	static size_t pos;
	static size_t len;
	size_t out_len = 0;
	ssize_t nread;

	if (lineptr == NULL || n == NULL || fd < 0)
		return (-1);

	while (1)
	{
		if (pos >= len)
		{
			nread = read(fd, buf, READ_BUF_SIZE);
			if (nread < 0)
				return (-1);
			if (nread == 0)
			{
				if (out_len == 0)
					return (-1);
				break;
			}
			pos = 0;
			len = (size_t)nread;
		}

		if (ensure_line_capacity(lineptr, n, out_len + 2) != 0)
			return (-1);

		(*lineptr)[out_len++] = buf[pos++];
		if ((*lineptr)[out_len - 1] == '\n')
			break;
	}

	if (ensure_line_capacity(lineptr, n, out_len + 1) != 0)
		return (-1);

	(*lineptr)[out_len] = '\0';
	return ((ssize_t)out_len);
}
