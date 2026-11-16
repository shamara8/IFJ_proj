#include "codegen.h"
#include <stdio.h>
#include <stdlib.h>

void InstructionListInit(InstructionList* list) {
    list->count = 0;
    list->capacity = 64;
    list->instructions = malloc(list->capacity * sizeof(Instruction));
    if (list->instructions == NULL) {
        fprintf(stderr, "InstructionList memory allocation failed\n");
        exit(99);
    }
}

void InstructionListAdd(InstructionList *list, Instruction inst) {
    if (list->count >= list->capacity) {
        list->capacity *= 2;
        list->instructions = realloc(list->instructions, list->capacity * sizeof(Instruction));
        if (list->instructions == NULL) {
            fprintf(stderr, "InstructionList memory reallocation failed\n");
            exit(99);
        }
    }
    list->instructions[list->count++] = inst;
}

void InstructionListFree(InstructionList *list) {
    free(list->instructions);
    list->instructions = NULL;
    list->count = 0;
    list->capacity = 0;
}

Codegen *codegenCtor(void) {
    Codegen *codegen = malloc(sizeof(Codegen));
    if (codegen == NULL) {
        fprintf(stderr, "Codegen memory allocation failed\n");
        exit(99);
    }
    InstructionListInit(&codegen->list);
    codegen->labelCount = 0;
    codegen->varCount = 0;
    codegen->function = NULL;
    return codegen;
}

void codegenDtor(Codegen *codegen) {
    if (codegen == NULL) return;
    InstructionListFree(&codegen->list);
    free(codegen);
}

void append(Codegen *codegen, Instruction inst) {
    InstructionListAdd(&codegen->list, inst);
}

Operand opVar(char *name) {
    Operand o;
    o.type = OP_VAR;
    o.value.name = name;
    return o;
}

Operand opInt(long long value) {
    Operand o;
    o.type = OP_INT;
    o.value.intValue = value;
    return o;
}

Operand opFloat(double value) {
    Operand o;
    o.type = OP_FLOAT;
    o.value.floatValue = value;
    return o;
}

Operand opString(char *value) {
    Operand o;
    o.type = OP_STRING;
    o.value.stringValue = value;
    return o;
}

Operand opBool(bool value) {
    Operand o;
    o.type = OP_BOOL;
    o.value.boolValue = value;
    return o;
}

Operand opNil(void) {
    Operand o;
    o.type = OP_NIL;
    return o;
}

Operand opLabel(char *name) {
    Operand o;
    o.type = OP_LABEL;
    o.value.name = name;
    return o;
}

Operand opType(char *type) {
    Operand o;
    o.type = OP_TYPE;
    o.value.name = type;
    return o;
}

Operand opNone(void) {
    Operand o;
    o.type = OP_NONE;
    return o;
}

