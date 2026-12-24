/*
 * builtins.h
 * Commands that must run INSIDE the shell process, not in a child.
 * (A child's cd would only change the child's directory, and a child's
 *  exit would only end the child.)
 */
#ifndef BUILTINS_H
#define BUILTINS_H
#include "command.h"

int is_builtin(const char *name);
int run_builtin(SimpleCmd *c);   /* returns the exit status */

#endif
