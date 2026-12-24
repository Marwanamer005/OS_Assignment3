/*
 * main.c  -  minishell entry point
 *
 * Loop:
 *   1. print the prompt "minishell> "
 *   2. read one full line with getline()   (Ctrl-D / EOF -> exit cleanly)
 *   3. hand the line to Flex (yy_scan_string) and run yyparse()
 *      -> the parser fills parsed_line (a Pipeline struct)
 *   4. run it with execute_line(), save the status for $?
 *   5. free everything and go back to 1
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include "command.h"
#include "executor.h"
#include "env.h"

/* from the Flex / Bison generated code */
typedef struct yy_buffer_state *YY_BUFFER_STATE;
YY_BUFFER_STATE yy_scan_string(const char *str);
void yy_delete_buffer(YY_BUFFER_STATE b);
int  yylex_destroy(void);
int  yyparse(void);
void lexer_reset(void);
extern Pipeline *parsed_line;

static char *line = NULL;            /* current input line (getline buffer) */
static YY_BUFFER_STATE buffer = NULL;

/* Release everything; also called by the exit builtin. */
void shell_cleanup(void)
{
    pipeline_free(parsed_line);
    parsed_line = NULL;
    if (buffer) { yy_delete_buffer(buffer); buffer = NULL; }
    yylex_destroy();
    free(line);
    line = NULL;
}

int main(void)
{
    size_t cap = 0;
    int interactive = isatty(STDIN_FILENO);

    /* The shell itself ignores Ctrl-C so it isn't killed; children reset it. */
    signal(SIGINT, SIG_IGN);

    for (;;) {
        reap_background();

        if (interactive) {
            printf("minishell> ");
            fflush(stdout);
        }

        ssize_t len = getline(&line, &cap, stdin);
        if (len < 0) {                       /* Ctrl-D or end of a script */
            if (interactive) printf("exit\n");
            break;
        }
        if (len == 0 || line[len - 1] != '\n') {
            /* last line of a file without '\n': add one so the grammar sees NEWLINE */
            line = realloc(line, len + 2);
            cap = len + 2;
            line[len] = '\n';
            line[len + 1] = '\0';
        }

        /* Lex + Yacc: every line goes through the scanner and the parser */
        lexer_reset();
        buffer = yy_scan_string(line);
        parsed_line = NULL;
        int parse_failed = yyparse();
        yy_delete_buffer(buffer);
        buffer = NULL;

        if (parse_failed) {                  /* syntax error already printed */
            last_status = 2;
            pipeline_free(parsed_line);
            parsed_line = NULL;
            continue;
        }
        if (!parsed_line) continue;          /* empty or whitespace-only line */

        last_status = execute_line(parsed_line);
        pipeline_free(parsed_line);
        parsed_line = NULL;
    }

    shell_cleanup();
    return last_status;
}
