/*
 * env.c
 * The shell inherits its environment from the parent automatically
 * (every process gets a copy of its parent's environ). Here we only:
 *   - expand $NAME (and $?) inside a word, undefined names become ""
 *   - handle NAME=value by calling setenv(), so child processes see it too
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "env.h"

int last_status = 0;

/* Simple growable string used while building the expanded word. */
typedef struct { char *s; size_t len, cap; } Buf;

static void buf_add(Buf *b, const char *text, size_t n)
{
    if (b->len + n + 1 > b->cap) {
        while (b->len + n + 1 > b->cap) b->cap = b->cap ? b->cap * 2 : 32;
        b->s = realloc(b->s, b->cap);
    }
    memcpy(b->s + b->len, text, n);
    b->len += n;
    b->s[b->len] = '\0';
}

char *expand_vars(const char *word)
{
    Buf b = {0};
    buf_add(&b, "", 0);

    for (const char *p = word; *p; ) {
        if (*p != '$') {                       /* ordinary character: copy it */
            buf_add(&b, p, 1);
            p++;
            continue;
        }
        p++;                                   /* skip the '$' */
        if (*p == '?') {                       /* $? = last exit status */
            char num[16];
            snprintf(num, sizeof num, "%d", last_status);
            buf_add(&b, num, strlen(num));
            p++;
        } else if (isalpha((unsigned char)*p) || *p == '_') {
            const char *start = p;             /* read the variable name */
            while (isalnum((unsigned char)*p) || *p == '_') p++;
            char name[256];
            size_t n = (size_t)(p - start) < sizeof name - 1 ? (size_t)(p - start) : sizeof name - 1;
            memcpy(name, start, n);
            name[n] = '\0';
            const char *val = getenv(name);    /* undefined -> empty string */
            if (val) buf_add(&b, val, strlen(val));
        } else {
            buf_add(&b, "$", 1);               /* a lone '$' stays as it is */
        }
    }
    return b.s;
}

int do_assignment(const char *text)
{
    const char *eq = strchr(text, '=');
    char name[256];
    size_t n = (size_t)(eq - text);
    if (n >= sizeof name) n = sizeof name - 1;
    memcpy(name, text, n);
    name[n] = '\0';

    if (setenv(name, eq + 1, 1) != 0) {
        perror("minishell: setenv");
        return 1;
    }
    return 0;
}
