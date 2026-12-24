/*
 * command.c
 * Small helpers to build and free the SimpleCmd / Pipeline structures.
 * All strings stored here are heap copies owned by the struct, so
 * pipeline_free() releases everything a command line allocated.
 */
#include <stdlib.h>
#include <stdio.h>
#include "command.h"

SimpleCmd *cmd_new(void)
{
    SimpleCmd *c = calloc(1, sizeof(SimpleCmd));
    c->cap  = 4;
    c->argv = calloc(c->cap, sizeof(char *));
    return c;
}

/* Append one argument, growing argv when needed. argv stays NULL-terminated. */
void cmd_add_arg(SimpleCmd *c, char *word)
{
    if (c->argc + 1 >= c->cap) {
        c->cap *= 2;
        c->argv = realloc(c->argv, c->cap * sizeof(char *));
    }
    c->argv[c->argc++] = word;
    c->argv[c->argc]   = NULL;
}

/* If the same redirection is given twice (ls > a > b) the last one wins, like bash. */
void cmd_set_input(SimpleCmd *c, char *file)
{
    free(c->in_file);
    c->in_file = file;
}

void cmd_set_output(SimpleCmd *c, char *file, int append)
{
    free(c->out_file);
    c->out_file = file;
    c->append   = append;
}

void cmd_free(SimpleCmd *c)
{
    if (!c) return;
    for (int i = 0; i < c->argc; i++) free(c->argv[i]);
    free(c->argv);
    free(c->in_file);
    free(c->out_file);
    free(c);
}

Pipeline *pipeline_new(SimpleCmd *first)
{
    Pipeline *p = calloc(1, sizeof(Pipeline));
    p->cap  = 2;
    p->cmds = calloc(p->cap, sizeof(SimpleCmd *));
    if (first) pipeline_add(p, first);
    return p;
}

void pipeline_add(Pipeline *p, SimpleCmd *c)
{
    if (p->ncmds == p->cap) {
        p->cap *= 2;
        p->cmds = realloc(p->cmds, p->cap * sizeof(SimpleCmd *));
    }
    p->cmds[p->ncmds++] = c;
}

void pipeline_free(Pipeline *p)
{
    if (!p) return;
    for (int i = 0; i < p->ncmds; i++) cmd_free(p->cmds[i]);
    free(p->cmds);
    free(p->assign);
    free(p);
}
