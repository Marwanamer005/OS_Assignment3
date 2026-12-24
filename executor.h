/*
 * executor.h
 * Runs a parsed Pipeline: builtins, external programs, redirection, pipes.
 */
#ifndef EXECUTOR_H
#define EXECUTOR_H
#include "command.h"

int  execute_line(Pipeline *p);    /* returns the exit status */
void reap_background(void);        /* collect finished '&' jobs (no zombies) */

#endif
