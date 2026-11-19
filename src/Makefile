CC = gcc

ifeq ($(USE_CLANG), 1)
	CC = clang
endif

CFLAGS = -Wall -Wextra -std=gnu11 -g
EXEC = ifj26

SRCS = main.c scanner.c symtable.c stack.c ast.c parser.c semantic.c codegen.c optimizer.c
OBJS = $(SRCS:.c=.o)

all: $(EXEC)

$(EXEC): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(EXEC)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(EXEC)

.PHONY: all clean
