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

/**
 * @brief Compiler struct
 */
typedef struct {
    char *inputBuffer;          /**< Input buffer */
    Scanner *scanner;           /**< Scanner */
    Parser parser;              /**< Parser */
    bool parserInicialized;     /**< Parser initialized */
    ASTNode *root;              /**< Root of AST */
    Codegen *codegen;           /**< Code generator */
} Compiler;

/**
 * @brief Function used to get compiler instance
 * @return Compiler instance
 */
static Compiler *getCompiler(void) {
    static Compiler compiler = {0};
    return &compiler;
}

/**
 * @brief Function used to cleanup compiler
 */
static void cleanup(void) {
    Compiler *compiler = getCompiler();
    // freeing codegen if it exists
    if (compiler->codegen != NULL) {
        codegenDtor(compiler->codegen);
        compiler->codegen = NULL;
    }
    while (currentTable != NULL) {
        exitScope();
    }
    globalTable = NULL;

    // freeing AST root
    if (compiler->root != NULL) {
        NodeFree(compiler->root);
        compiler->root = NULL;
    } else if (compiler->parser.root != NULL){
        NodeFree(compiler->parser.root);
        compiler->parser.root = NULL;
    }

    // freeing parser if it exists
    if (compiler->parserInicialized) {
        parserFree(&compiler->parser);
        compiler->parserInicialized = false;
    }

    // freeing scanner if it exists
    if (compiler->scanner != NULL) {
        scannerDtor(compiler->scanner);
        compiler->scanner = NULL;
    }

    // freeing input buffer if it exists
    if (compiler->inputBuffer != NULL) {
        free(compiler->inputBuffer);
        compiler->inputBuffer = NULL;
    }
}

/**
 * @brief Function used to read input from stdin
 * @return Input buffer
 */
static char *readStdin(void) {
    // initial allocation of buffer
    size_t capacity = 1024;
    size_t lenght = 0;
    char *buf = malloc(capacity);
    if (buf == NULL) {
        exit(99);
    }

    // reading input and reallocating buffer if needed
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
        // adding char to buffer
        buf[lenght++] = (char)c;
    }
    // adding null terminator and returning the whole buffer
    buf[lenght] = '\0';
    return buf;
}

/**
 * @brief Main function used to call all the necessary funtions
 * @return Return 0 if ok, else something uses exit
 */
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