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
 * _strcmp - compares two NUL-terminated strings
 * @s1: first string
 * @s2: second string
 *
 * Return: 0 if equal, difference of first mismatched bytes otherwise
 */
int _strcmp(const char *s1, const char *s2)
{
	while (*s1 != '\0' && *s1 == *s2)
	{
		s1++;
		s2++;
	}
	return ((unsigned char)*s1 - (unsigned char)*s2);
}

/**
 * _memcpy - copies n bytes from src to dest
 * @dest: destination buffer
 * @src: source buffer
 * @n: number of bytes to copy
 *
 * Return: pointer to dest
 */
char *_memcpy(char *dest, const char *src, size_t n)
{
	size_t i;

	for (i = 0; i < n; i++)
		dest[i] = src[i];
	return (dest);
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
