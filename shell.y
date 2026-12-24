%{
/*
 * shell.y  -  Bison grammar for minishell
 *
 * Grammar (one command line):
 *
 *   line      : NEWLINE                      empty / whitespace-only line
 *             | ASSIGN NEWLINE               NAME=value
 *             | pipeline NEWLINE
 *             | pipeline AMP NEWLINE         run in background
 *
 *   pipeline  : command
 *             | pipeline PIPE command        cmd1 | cmd2 (| cmd3 ...)
 *
 *   command   : WORD                         program name
 *             | command WORD                 one more argument
 *             | command LT WORD              < file
 *             | command GT WORD              > file
 *             | command GTGT WORD            >> file
 *
 * The actions only BUILD a Pipeline struct (see command.h). The finished
 * struct is handed to main through parsed_line; executor.c runs it.
 * On a syntax error yyerror() prints a message and yyparse() returns 1,
 * so main just shows the prompt again.
 */
#include <stdio.h>
#include <stdlib.h>
#include "command.h"

int  yylex(void);
void yyerror(const char *msg);

Pipeline *parsed_line = NULL;   /* result of the last successful parse */
%}

%union {
    char      *str;
    SimpleCmd *cmd;
    Pipeline  *pl;
}

%token <str> WORD ASSIGN
%token PIPE LT GT GTGT AMP NEWLINE

%type <cmd> command
%type <pl>  pipeline

/* free semantic values Bison throws away while recovering from an error */
%destructor { free($$); }          <str>
%destructor { cmd_free($$); }      <cmd>
%destructor { pipeline_free($$); } <pl>

%%

line
    : NEWLINE                 { parsed_line = NULL; }
    | ASSIGN NEWLINE          { parsed_line = pipeline_new(NULL); parsed_line->assign = $1; }
    | pipeline NEWLINE        { parsed_line = $1; }
    | pipeline AMP NEWLINE    { $1->background = 1; parsed_line = $1; }
    ;

pipeline
    : command                 { $$ = pipeline_new($1); }
    | pipeline PIPE command   { pipeline_add($1, $3); $$ = $1; }
    ;

command
    : WORD                    { $$ = cmd_new(); cmd_add_arg($$, $1); }
    | command WORD            { cmd_add_arg($1, $2); $$ = $1; }
    | command LT WORD         { cmd_set_input($1, $3); $$ = $1; }
    | command GT WORD         { cmd_set_output($1, $3, 0); $$ = $1; }
    | command GTGT WORD       { cmd_set_output($1, $3, 1); $$ = $1; }
    ;

%%

void yyerror(const char *msg)
{
    (void)msg;
    fprintf(stderr, "minishell: syntax error near unexpected token\n");
}
