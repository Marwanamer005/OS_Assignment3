/*
 * executor.c
 *
 * How one line is run:
 *
 *   assignment (NAME=value)      -> setenv in the shell itself
 *   single builtin (cd/pwd/exit) -> run in the shell process, with any
 *                                   redirection applied and then undone
 *   anything else                -> for each command:
 *                                     fork()
 *                                     child: connect pipe ends with dup2,
 *                                            apply < > >> with open+dup2,
 *                                            close every extra fd,
 *                                            execvp(argv[0], argv)
 *                                   parent: close all pipe fds,
 *                                           waitpid() for every child
 *                                           (unless the line ended in &)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include "executor.h"
#include "builtins.h"
#include "env.h"

/*
 * Apply the < > >> redirections of one command to fd 0 / fd 1.
 * Returns 0 on success, -1 (after printing an error) if a file can't be opened.
 */
static int apply_redirections(SimpleCmd *c)
{
    if (c->in_file) {
        int fd = open(c->in_file, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "minishell: %s: %s\n", c->in_file, strerror(errno));
            return -1;
        }
        dup2(fd, STDIN_FILENO);     /* stdin now reads from the file */
        close(fd);                  /* the copy on fd 0 is enough */
    }
    if (c->out_file) {
        int flags = O_WRONLY | O_CREAT | (c->append ? O_APPEND : O_TRUNC);
        int fd = open(c->out_file, flags, 0644);
        if (fd < 0) {
            fprintf(stderr, "minishell: %s: %s\n", c->out_file, strerror(errno));
            return -1;
        }
        dup2(fd, STDOUT_FILENO);    /* stdout now writes to the file */
        close(fd);
    }
    return 0;
}

/* Builtin without a pipe: redirect, run, then put stdin/stdout back. */
static int run_builtin_in_shell(SimpleCmd *c)
{
    int saved_in  = dup(STDIN_FILENO);
    int saved_out = dup(STDOUT_FILENO);
    int status;

    if (apply_redirections(c) < 0) {
        status = 1;
    } else {
        status = run_builtin(c);
        fflush(stdout);
    }
    dup2(saved_in, STDIN_FILENO);
    dup2(saved_out, STDOUT_FILENO);
    close(saved_in);
    close(saved_out);
    return status;
}

/* Turn a waitpid() status into a shell exit code (128+signal if killed). */
static int decode_status(int wstatus)
{
    if (WIFEXITED(wstatus))   return WEXITSTATUS(wstatus);
    if (WIFSIGNALED(wstatus)) return 128 + WTERMSIG(wstatus);
    return 1;
}

int execute_line(Pipeline *p)
{
    if (p->assign) return do_assignment(p->assign);

    int n = p->ncmds;

    /* cd / pwd / exit alone on the line must change the shell itself */
    if (n == 1 && !p->background && is_builtin(p->cmds[0]->argv[0]))
        return run_builtin_in_shell(p->cmds[0]);

    /* n commands need n-1 pipes; pipes[i] connects cmd i to cmd i+1 */
    int (*pipes)[2] = n > 1 ? malloc((n - 1) * sizeof *pipes) : NULL;
    for (int i = 0; i < n - 1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("minishell: pipe");
            for (int j = 0; j < i; j++) { close(pipes[j][0]); close(pipes[j][1]); }
            free(pipes);
            return 1;
        }
    }

    pid_t *pids = malloc(n * sizeof(pid_t));
    int started = 0;

    for (int i = 0; i < n; i++) {
        SimpleCmd *c = p->cmds[i];
        pid_t pid = fork();

        if (pid < 0) {
            perror("minishell: fork");
            break;
        }

        if (pid == 0) {
            /* ---------- child ---------- */
            signal(SIGINT, SIG_DFL);          /* Ctrl-C should stop the program */

            if (i > 0)     dup2(pipes[i - 1][0], STDIN_FILENO);  /* read from previous cmd */
            if (i < n - 1) dup2(pipes[i][1], STDOUT_FILENO);     /* write to next cmd */
            for (int j = 0; j < n - 1; j++) {                    /* close ALL pipe fds, or */
                close(pipes[j][0]);                              /* the reader never sees EOF */
                close(pipes[j][1]);
            }

            /* file redirection comes after the pipe, so "cmd > f | x" writes to f */
            if (apply_redirections(c) < 0) _exit(1);

            if (is_builtin(c->argv[0])) {     /* e.g. pwd | wc -c */
                int st = run_builtin(c);
                fflush(stdout);
                _exit(st);
            }

            execvp(c->argv[0], c->argv);      /* searches PATH when there is no '/' */

            /* only reached if exec failed */
            if (errno == ENOENT)
                fprintf(stderr, "minishell: %s: command not found\n", c->argv[0]);
            else
                fprintf(stderr, "minishell: %s: %s\n", c->argv[0], strerror(errno));
            _exit(errno == ENOENT ? 127 : 126);
        }

        /* ---------- parent ---------- */
        pids[started++] = pid;
    }

    /* the parent doesn't use the pipes: close them so EOF can reach readers */
    for (int j = 0; j < n - 1; j++) {
        close(pipes[j][0]);
        close(pipes[j][1]);
    }
    free(pipes);

    int status = 0;
    if (p->background) {
        printf("[bg] %d\n", pids[started - 1]);
    } else {
        for (int i = 0; i < started; i++) {   /* wait for EVERY child */
            int ws;
            if (waitpid(pids[i], &ws, 0) > 0 && i == started - 1)
                status = decode_status(ws);   /* status of the last command, like bash */
        }
        if (started < n) status = 1;
    }
    free(pids);
    return status;
}

void reap_background(void)
{
    int ws;
    pid_t pid;
    while ((pid = waitpid(-1, &ws, WNOHANG)) > 0)
        printf("[bg] %d done (status %d)\n", pid, decode_status(ws));
}
