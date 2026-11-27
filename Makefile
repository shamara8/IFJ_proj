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

docs:
	rm -rf docs
	( echo "PROJECT_NAME = \"IFJ26 Compiler\""; \
	  echo "OUTPUT_DIRECTORY = docs"; \
	  echo "INPUT = src"; \
	  echo "EXCLUDE = build"; \
	  echo "FILE_PATTERNS = *.c *.h"; \
	  echo "OPTIMIZE_OUTPUT_FOR_C = YES"; \
	  echo "EXTRACT_ALL = YES"; \
	  echo "EXTRACT_STATIC = YES"; \
	  echo "GENERATE_HTML = YES"; \
	  echo "GENERATE_LATEX = NO"; ) | doxygen -

clean:
	rm -rf $(OBJS) $(EXEC) docs

zip:
	zip -r xhamars00.zip rozdeleni rozsireni dokumentace.pdf src/*.c src/*.h Makefile

valgrind:
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./ifj26 < src/program.scala

.PHONY: build all check build-check docs clean
