/*
 * command.h
 * The internal representation the parser builds for one command line.
 *
 *   SimpleCmd  = one program and its arguments, plus its own redirections
 *                e.g.  sort -r < in.txt > out.txt
 *   Pipeline   = one or more SimpleCmds joined by '|', plus line-level info
 *                (run in background? is it a NAME=value assignment?)
 *
 * The parser (shell.y) only FILLS these structs. Nothing is executed inside
 * the parser; executor.c runs them afterwards.
 */
#ifndef COMMAND_H
#define COMMAND_H

typedef struct {
    char **argv;      /* NULL-terminated, ready for execvp() */
    int    argc;
    int    cap;       /* allocated slots in argv */
    char  *in_file;   /* "< file"  or NULL */
    char  *out_file;  /* "> file" / ">> file" or NULL */
    int    append;    /* 1 if ">>" was used */
} SimpleCmd;

typedef struct {
    SimpleCmd **cmds; /* cmds[0] | cmds[1] | ... */
    int    ncmds;
    int    cap;
    int    background;  /* line ended with '&' */
    char  *assign;      /* "NAME=value" when the line is an assignment */
} Pipeline;

SimpleCmd *cmd_new(void);
void       cmd_add_arg(SimpleCmd *c, char *word);
void       cmd_set_input(SimpleCmd *c, char *file);
void       cmd_set_output(SimpleCmd *c, char *file, int append);
void       cmd_free(SimpleCmd *c);

Pipeline  *pipeline_new(SimpleCmd *first);
void       pipeline_add(Pipeline *p, SimpleCmd *c);
void       pipeline_free(Pipeline *p);

#endif
