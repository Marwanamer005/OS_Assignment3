/*
 * env.h
 * Basic environment-variable support: $VAR expansion and NAME=value.
 */
#ifndef ENV_H
#define ENV_H

extern int last_status;               /* exit status of the last command, used for $? */

char *expand_vars(const char *word);  /* returns a new heap string with $VAR replaced */
int   do_assignment(const char *text);/* text is "NAME=value"; sets it in the environment */

#endif
