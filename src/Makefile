# Makefile pre testy ast.c
#   mingw32-make test        (Windows, PowerShell)
#   make test                (Linux / WSL)
#   make test SAN=1          (+ AddressSanitizer/UBSan; funguje na Linuxe/WSL/Merline,
#                             vacsinou nie na Windows MinGW)
#   make clean

# Test je AI generated, pouzite len na overenie funkcionality
# Neni zarucena spravnost, prompt: make test 

CC     ?= gcc
CFLAGS  = -std=gnu11 -Wall -Wextra -g
ifeq ($(SAN),1)
CFLAGS += -fsanitize=address,undefined
endif

ifeq ($(OS),Windows_NT)
EXE = .exe
RUN = .\test_ast$(EXE)
RM  = del /Q /F
else
EXE =
RUN = ./test_ast$(EXE)
RM  = rm -f
endif

.PHONY: test clean

test: test_ast$(EXE)
	$(RUN)

test_ast$(EXE): test_ast.c ast.c ast.h
	$(CC) $(CFLAGS) test_ast.c ast.c -o $@

clean:
	-$(RM) test_ast$(EXE)
