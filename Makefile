CC = gcc

ifeq ($(USE_CLANG), 1)
	CC = clang
endif

CFLAGS = -Wall -Wextra -std=gnu11 -g
EXEC = ifj26

SRCS = src/main.c src/scanner.c src/symtable.c src/stack.c src/ast.c src/parser.c src/semantic.c src/codegen.c src/optimizer.c
OBJS = $(SRCS:.c=.o)

build: $(EXEC)

all: build

$(EXEC): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(EXEC)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

check:
	$(CC) $(CFLAGS) -fsyntax-only $(SRCS)

build-check: check build

clean:
	rm -f $(OBJS) $(EXEC)

.PHONY: build all check build-check clean
