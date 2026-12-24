# Assignment 3 - Mini Shell: Theory

CSE233 Operating Systems

## 1. How a Unix shell runs a command

A shell is an ordinary user program that loops: print a prompt, read a line, parse it, run it, wait, repeat.
To run an external program it uses three system calls:

1. **fork()** makes a copy of the shell process. It returns 0 in the child and the child's PID in the parent.
2. In the child, **execvp(argv[0], argv)** replaces the copied shell with the new program. If the name has no `/`,
   execvp searches each directory in `PATH`. If exec returns at all, it failed (for example the command does not exist),
   so the child prints an error and calls `_exit()`.
3. The parent calls **waitpid()** to sleep until the child ends and to read its exit status. Without wait, finished
   children would stay as zombies.

Fork and exec are separate so that the child can change its own setup (stdin, stdout, signals) *after* fork and
*before* exec, without touching the shell.

## 2. Why some commands must be built-ins

`cd`, `exit` (and `pwd` here) run inside the shell process. The current directory and the process's life belong to
each process. If `cd` ran in a child, only the child's directory would change, and the child would end immediately,
so the shell would stay where it was. The same is true for `exit`: a child's exit only ends the child.

## 3. File descriptors and redirection

Every process has a table of file descriptors: 0 = standard input, 1 = standard output, 2 = standard error.
Programs just read fd 0 and write fd 1; they don't know where these point.

- `cmd < file`: in the child, `fd = open(file, O_RDONLY)`, then `dup2(fd, 0)`, then `close(fd)`.
- `cmd > file`: `open(file, O_WRONLY|O_CREAT|O_TRUNC, 0644)`, `dup2(fd, 1)`, `close(fd)`.
- `cmd >> file`: the same with `O_APPEND` instead of `O_TRUNC`.

`dup2(old, new)` makes `new` refer to the same open file as `old`. After that the original fd is no longer needed,
so it is closed to avoid descriptor leaks. File descriptors survive `exec`, so the new program writes into the file
without knowing it.

## 4. Pipes

`pipe(fds)` creates a one-way kernel buffer: `fds[1]` is the write end, `fds[0]` the read end.
For `cmd1 | cmd2` the shell:

1. creates the pipe, then forks two children;
2. child 1: `dup2(fds[1], 1)` so its stdout goes into the pipe;
3. child 2: `dup2(fds[0], 0)` so its stdin comes from the pipe;
4. every process (both children and the parent) closes the pipe fds it does not use;
5. the parent waits for both children.

Step 4 matters: the reader only gets end-of-file when **every** write end is closed. If the parent or the reader
keeps a write end open, `cmd2` (for example `sort` or `wc`) waits forever.

## 5. Environment variables

Each process has an environment (a list of `NAME=value` strings). fork copies it and exec keeps it, so children
inherit the shell's environment automatically. `NAME=value` in minishell calls `setenv()`, so later children see the
new value. `$NAME` is replaced with `getenv("NAME")`, or with an empty string if it is not set.

## 6. Lex and Yacc

Parsing is split in two stages:

- **Lex/Flex (scanner)** reads characters and groups them into **tokens** using regular expressions: WORD, `|`,
  `<`, `>`, `>>`, `&`, ASSIGN, NEWLINE. It throws away spaces, tabs and comments.
- **Yacc/Bison (parser)** reads tokens and checks them against a **grammar** (rules such as
  `command : command WORD | command GT WORD`). Each rule has an action that builds part of a data structure.
  Bison generates an LR parser: it shifts tokens onto a stack and reduces them when the top of the stack matches
  a rule.

The two are connected by `%token` declarations: Bison writes the token numbers into `shell.tab.h`, and the
scanner returns those numbers. Values such as the text of a WORD are passed in `yylval` (the `%union`).

The parser only builds a `Pipeline` structure; execution happens afterwards. This keeps "what the user typed"
separate from "how to run it", makes errors easy to catch before anything runs, and lets the same structure be
used for pipes, redirection and background jobs.

When the input does not match the grammar (for example `| ls` or `ls >`), Bison calls `yyerror()`. minishell prints
a message, frees the partial structure, and returns to the prompt instead of exiting.

## 7. Process states during a command

While the shell waits in `waitpid()` it is **blocked (waiting)**. The child moves new -> ready -> running, may block
on I/O (for example reading a pipe), and ends as **terminated**. Until the shell calls `waitpid()`, the finished child
is a **zombie**: its PCB stays so the parent can read the exit status. For background jobs (`&`) minishell does not
wait immediately, so it calls `waitpid(-1, ..., WNOHANG)` before each prompt to collect them.
