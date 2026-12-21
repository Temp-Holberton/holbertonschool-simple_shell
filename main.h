#ifndef MAIN_H
#define MAIN_H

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
void print_not_found(const char *prog_name, unsigned long line_no,
		     const char *cmd);

/* shell.c */
int execute_argv(char **argv, const char *prog_name, unsigned long line_no);
int shell_loop(const char *prog_name);
char *find_command_path(const char *cmd);
#endif /* MAIN_H */
