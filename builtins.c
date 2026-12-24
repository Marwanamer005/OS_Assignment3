/*
 * builtins.c
 *   cd [dir]  change directory (no dir -> $HOME)
 *   pwd       print the current directory
 *   exit [n]  leave minishell with status n (default: last status)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include "builtins.h"
#include "env.h"

void shell_cleanup(void);   /* defined in main.c */

int is_builtin(const char *name)
{
    return strcmp(name, "cd") == 0 || strcmp(name, "pwd") == 0 || strcmp(name, "exit") == 0;
}

static int builtin_cd(SimpleCmd *c)
{
    const char *dir = c->argc > 1 ? c->argv[1] : getenv("HOME");
    if (c->argc > 2) {
        fprintf(stderr, "minishell: cd: too many arguments\n");
        return 1;
    }
    if (!dir) {
        fprintf(stderr, "minishell: cd: no directory given and HOME is not set\n");
        return 1;
    }
    if (chdir(dir) != 0) {
        fprintf(stderr, "minishell: cd: %s: %s\n", dir, strerror(errno));
        return 1;
    }
    /* keep PWD in sync so $PWD and child programs see the new directory */
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof cwd)) setenv("PWD", cwd, 1);
    return 0;
}

static int builtin_pwd(void)
{
    char cwd[PATH_MAX];
    if (!getcwd(cwd, sizeof cwd)) {
        perror("minishell: pwd");
        return 1;
    }
    printf("%s\n", cwd);
    fflush(stdout);
    return 0;
}

static int builtin_exit(SimpleCmd *c)
{
    int code = last_status;
    if (c->argc > 1) code = atoi(c->argv[1]);
    shell_cleanup();        /* free the current line and lexer buffers */
    exit(code);
}

int run_builtin(SimpleCmd *c)
{
    const char *name = c->argv[0];
    if (strcmp(name, "cd") == 0)  return builtin_cd(c);
    if (strcmp(name, "pwd") == 0) return builtin_pwd();
    return builtin_exit(c);
}
