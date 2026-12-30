#ifndef MAIN_H
#define MAIN_H

#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

/* parser.c */
char **tokenize_line(char *line);
void free_argv(char **argv);

/* error.c */
int str_len(const char *s);
int _strcmp(const char *s1, const char *s2);
char *_memcpy(char *dest, const char *src, size_t n);
void print_not_found(const char *prog_name, unsigned long line_no,
		     const char *cmd);

/* getline.c */
ssize_t _getline(char **lineptr, size_t *n, int fd);

/* env_builtins.c */
void free_shell_env(void);
int builtin_setenv(char **argv);
int builtin_unsetenv(char **argv);

/* shell.c */
int execute_argv(char **argv, const char *prog_name, unsigned long line_no);
int shell_loop(const char *prog_name);
char *find_command_path(const char *cmd);
#endif /* MAIN_H */
