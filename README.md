# minishell

A small Bash-like shell written in C for CSE233 Operating Systems (Assignment 3).
Command lines are tokenized with **Flex** (`shell.l`), parsed with **Bison** (`shell.y`)
into a command structure, and executed with POSIX system calls
(`fork`, `execvp`, `waitpid`, `pipe`, `dup2`, `open`, `close`).

## Build and run

Install the tools once (Ubuntu/Debian):

```
sudo apt install build-essential flex bison
```

Build and start:

```
make          # runs bison -d shell.y, flex shell.l, then gcc -> ./minishell
./minishell   # or: make run
make clean    # remove all generated files
```

Leave the shell with `exit` (or `exit N`) or press **Ctrl-D**.

## Screenshots

All tests were run in Ubuntu (VMware). The commands are listed in `tests.txt`.

### 1. Build with `make` (bison, flex, gcc) and the shell starting

![Build with `make` (bison, flex, gcc) and the shell starting](screenshots/Screenshot%202026-12-24%20182258.png)

### 2. External commands with arguments, `pwd`, and a failed `cd`

![External commands with arguments, `pwd`, and a failed `cd`](screenshots/Screenshot%202026-12-24%20182612.png)

### 3. `cd /tmp`, `cd` with no argument (goes to `$HOME`), empty and whitespace-only lines ignored

![`cd /tmp`, `cd` with no argument (goes to `$HOME`), empty and whitespace-only lines ignored](screenshots/Screenshot%202026-12-24%20182850.png)

### 4. Environment variables: `$HOME`, `$USER`, an unset variable, and `NAME=value`

![Environment variables: `$HOME`, `$USER`, an unset variable, and `NAME=value`](screenshots/Screenshot%202026-12-24%20183011.png)

### 5. Redirection: `>`, `>>`, `<`, and a missing input file

![Redirection: `>`, `>>`, `<`, and a missing input file](screenshots/Screenshot%202026-12-24%20183117.png)

### 6. Pipes: `ls -l | wc -l`, `cat | grep`, and a 3-command pipeline

![Pipes: `ls -l | wc -l`, `cat | grep`, and a 3-command pipeline](screenshots/Screenshot%202026-12-24%20183204.png)

### 7. Errors (`command not found`, `$?`, syntax errors), a background job, and Ctrl-D to exit

![Errors (`command not found`, `$?`, syntax errors), a background job, and Ctrl-D to exit](screenshots/Screenshot%202026-12-24%20183347.png)

## Files

| File | Purpose |
|---|---|
| `shell.l` | Flex scanner: WORD, ASSIGN, `\|`, `<`, `>`, `>>`, `&`, NEWLINE; skips spaces/tabs and `#` comments; expands `$VAR` |
| `shell.y` | Bison grammar: commands with arguments, redirections, pipelines, `&`; builds a `Pipeline` struct; `yyerror` for syntax errors |
| `command.h/.c` | The internal representation (`SimpleCmd`, `Pipeline`) and functions to build/free it |
| `executor.h/.c` | Runs a `Pipeline`: fork + execvp, dup2 for pipes and redirection, waitpid, background jobs |
| `builtins.h/.c` | `cd`, `pwd`, `exit`, run inside the shell process |
| `env.h/.c` | `$VAR` / `$?` expansion and `NAME=value` assignment |
| `main.c` | Prompt loop: read line, scan + parse, execute, free |
| `Makefile` | Builds everything into one `minishell` executable |

## Implemented features

- Prompt `minishell> ` and a read-parse-execute loop; Ctrl-D exits cleanly.
- Empty lines and whitespace-only lines are ignored.
- External programs with arguments (`ls -l /tmp`, `./prog 1 2 3`), searched in `PATH`
  by `execvp` when the name has no `/`.
- Unknown command: `minishell: name: command not found` (status 127), shell keeps running.
- Built-ins: `cd [dir]` (no dir -> `$HOME`; bad dir -> error message), `pwd`, `exit [n]`.
- Environment: inherited from the parent; `$VAR` expands to its value or to an empty
  string; `NAME=value` sets a variable (visible to child programs).
- Redirection: `cmd < file`, `cmd > file` (create/truncate), `cmd >> file` (append),
  done with `open` + `dup2` in the child; every extra file descriptor is closed.
- Pipeline `cmd1 | cmd2`: one `pipe`, two children, `dup2` connects them, the shell
  waits for both.
- Errors: clear messages for unknown commands, failed `cd`, unreadable/unwritable
  redirection files and syntax errors (`yyerror`); the shell never exits on bad input.
- Exit status of the last command is kept and available as `$?`.

## Extra features

- **Multiple pipelines:** `cmd1 | cmd2 | cmd3 | ...` (any length).
- **Background jobs:** `cmd &` runs without waiting; finished jobs are reaped before
  the next prompt (no zombies) and reported as `[bg] PID done`.
- **`$?`** expands to the last exit status.
- **Comments:** anything after `#` is ignored.
- **Ctrl-C** stops the running program but not the shell.
- Built-ins also work with redirection (`pwd > f.txt`) and inside pipes (`pwd | cat`).

## Known limitations

- No quoting or escaping: `'...'`, `"..."` and `\` are treated as normal characters,
  so an argument cannot contain spaces.
- No `~` (home folder shortcut): use `$HOME` instead, e.g. `cd $HOME/Downloads`.
- No `${VAR}` braces, globbing (`*.txt`), `2>`, `&&`, `||`, `;`, or job control
  (`fg`, `bg`, `jobs`).
- A redirection must come after the command name (`sort < f` works, `< f sort` does not).
- `NAME=value` only works alone on a line (not `NAME=value cmd`).
