/**
 * @file main.c
 * @brief Main file for the compiler
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "codegen.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include "symtable.h"

typedef struct {
    char *inputBuffer;
    Scanner *scanner;
    Parser parser;
    bool parserInicialized;
    ASTNode *root;
    Codegen *codegen;
} Compiler;

static Compiler *getCompiler(void) {
    static Compiler compiler = {0};
    return &compiler;
}

static void cleanup(void) {
    Compiler *compiler = getCompiler();
    if (compiler->codegen != NULL) {
        codegenDtor(compiler->codegen);
        compiler->codegen = NULL;
    }
    while (currentTable != NULL) {
        exitScope();
    }
    globalTable = NULL;

    if (compiler->root != NULL) {
        NodeFree(compiler->root);
        compiler->root = NULL;
    } else if (compiler->parser.root != NULL){
        NodeFree(compiler->parser.root);
        compiler->parser.root = NULL;
    }

    if (compiler->parserInicialized) {
        parserFree(&compiler->parser);
        compiler->parserInicialized = false;
    }

    if (compiler->scanner != NULL) {
        scannerDtor(compiler->scanner);
        compiler->scanner = NULL;
    }

    if (compiler->inputBuffer != NULL) {
        free(compiler->inputBuffer);
        compiler->inputBuffer = NULL;
    }
}

static char *readStdin(void) {
    size_t capacity = 1024;
    size_t lenght = 0;
    char *buf = malloc(capacity);
    if (buf == NULL) {
        exit(99);
    }

    int c;
    while ((c = getchar()) != EOF) {
        if (lenght + 1 >= capacity) {
            capacity *= 2;
            char *newBuf = realloc(buf, capacity);
            if (newBuf == NULL) {
                free(buf);
                exit(99);
            }
            buf = newBuf;
        }
        buf[lenght++] = (char)c;
    }
    buf[lenght] = '\0';
    return buf;
}

int main(void) {
    atexit(cleanup);
    Compiler *compiler = getCompiler();

    compiler->inputBuffer = readStdin();
    compiler->scanner = scannerCtor(compiler->inputBuffer);

    parserInit(&compiler->parser, compiler->scanner, NL_OPTIONAL);
    compiler->parserInicialized = true;
    compiler->root = parseProgram(&compiler->parser);

    globalTable = tableInit(100);
    currentTable = globalTable;
    secondCheck(compiler->root, &compiler->parser);

    compiler->codegen = codegenCtor();
    genCode(compiler->codegen, compiler->root);
    return 0;
}