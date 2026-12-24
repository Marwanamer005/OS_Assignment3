# Makefile for minishell
#   make        build ./minishell
#   make run    build and start it
#   make clean  remove everything that was generated

CC      = gcc
CFLAGS  = -Wall -Wextra -g
TARGET  = minishell

OBJS = shell.tab.o lex.yy.o command.o env.o builtins.o executor.o main.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# Bison: shell.y -> shell.tab.c + shell.tab.h (token numbers for the scanner)
shell.tab.c shell.tab.h: shell.y
	bison -d shell.y

# Flex: shell.l -> lex.yy.c (needs the token numbers from shell.tab.h)
lex.yy.c: shell.l shell.tab.h
	flex shell.l

# generated code triggers harmless warnings, so build it without -Wextra
shell.tab.o: shell.tab.c command.h
	$(CC) -g -c shell.tab.c
lex.yy.o: lex.yy.c shell.tab.h command.h env.h
	$(CC) -g -c lex.yy.c

%.o: %.c command.h env.h builtins.h executor.h
	$(CC) $(CFLAGS) -c $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(OBJS) shell.tab.c shell.tab.h lex.yy.c

.PHONY: all run clean
