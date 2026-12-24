%{
/*
 * shell.l  -  Flex scanner for minishell
 *
 * Turns one command line into tokens for the parser:
 *   WORD     command names and arguments ($VAR is expanded here)
 *   ASSIGN   NAME=value at the start of a line (the '=' operator)
 *   PIPE |   LT <   GT >   GTGT >>   AMP &
 *   NEWLINE  end of the command line
 * Spaces and tabs are skipped. '#' starts a comment up to end of line.
 *
 * Start conditions:
 *   INITIAL  = we are at the first word of the line, so NAME=value is an
 *              assignment
 *   ARGS     = any later word, where '=' is just a normal character
 *              (so "make CC=gcc" still works)
 */
#include <stdlib.h>
#include <string.h>
#include "command.h"
#include "env.h"
#include "shell.tab.h"
%}

%option noyywrap nounput noinput
%s ARGS

NAME      [A-Za-z_][A-Za-z0-9_]*
WORDCHAR  [^ \t\n|<>&#]

%%

<INITIAL>{NAME}=[^ \t\n|<>&]*  { yylval.str = expand_vars(yytext); BEGIN(ARGS); return ASSIGN; }

[ \t]+        { /* ignore whitespace between tokens */ }
"#"[^\n]*     { /* comment: ignore the rest of the line */ }

">>"          { BEGIN(ARGS); return GTGT; }
">"           { BEGIN(ARGS); return GT; }
"<"           { BEGIN(ARGS); return LT; }
"|"           { BEGIN(ARGS); return PIPE; }
"&"           { BEGIN(ARGS); return AMP; }
\n            { BEGIN(INITIAL); return NEWLINE; }

{WORDCHAR}[^ \t\n|<>&]*  { yylval.str = expand_vars(yytext); BEGIN(ARGS); return WORD; }

%%

/* Called by main before every new line so the scanner starts fresh. */
void lexer_reset(void)
{
    BEGIN(INITIAL);
}
