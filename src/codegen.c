#include "codegen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    o.value.stringValue = type;
    return o;
}

Operand opNone(void) {
    Operand o;
    o.type = OP_NONE;
    return o;
}

void fillInstruction(Codegen *codegen, InstructionType type, Operand dst, Operand src1, Operand src2) {
    Instruction inst;

    inst.type = type;
    inst.dst = dst;
    inst.src1 = src1;
    inst.src2 = src2;
    append(codegen, inst);
}

void genCode(Codegen *codegen, ASTNode *root) {
    Instruction inst;

    for (int i = 0; i < root->data.program.funcs.count; i++) {
        ASTNode *function = root->data.program.funcs.items[i];

        if (function->data.func.isMain) {
            //If the function is main, create a label
            fillInstruction(codegen, INST_LABEL, opLabel("$main"), opNone(), opNone());

            //Create new frame and push on the stack
            fillInstruction(codegen, INST_CREATEFRAME, opNone(), opNone(), opNone());
            fillInstruction(codegen, INST_PUSHFRAME, opNone(), opNone(), opNone());

            //Reset variable count and set the current function name
            codegen->varCount = 0;
            codegen->function = function->data.func.name;
            if (function->data.func.body != NULL) genStatement(codegen, function->data.func.body);

            //Pop the frame and exit the program
            fillInstruction(codegen, INST_POPFRAME, opNone(), opNone(), opNone());
            fillInstruction(codegen, INST_EXIT, opInt(0), opNone(), opNone());
        }
    }

    for (int i = 0; i < root->data.program.funcs.count; i++) {
        ASTNode *function = root->data.program.funcs.items[i];

        char label[128];
        if (function->data.func.isMain) {
            continue;
        }
        //For every other function than main, create label and push frame
        else {
            sprintf(label, "$%s", function->data.func.name);
            fillInstruction(codegen, INST_LABEL, opLabel(label), opNone(), opNone());
            fillInstruction(codegen, INST_PUSHFRAME, opNone(), opNone(), opNone());

            codegen->varCount = 0;
            codegen->function = function->data.func.name;

            //If the function has return type, create a variable for the return value
            if (function->data.func.hasRetType) {
                fillInstruction(codegen, INST_DEFVAR, opVar("LF@$retval"), opNone(), opNone());
            }
            // For every parameter of the function, create a variable
            for (int p = 0; p < function->data.func.params.count; p++) {
                ASTNode *param = function->data.func.params.items[p];
                char paramName[128];
                char paramSlot[128];
                sprintf(paramName, "LF@%s", param->data.var.name);
                sprintf(paramSlot, "LF@$%d", p);

                fillInstruction(codegen, INST_DEFVAR, opVar(paramName), opNone(), opNone());
                fillInstruction(codegen, INST_MOVE, opVar(paramName), opVar(paramSlot), opNone());
            }

            // If the function has a body, generate code for it
            if (function->data.func.body != NULL) {
                genStatement(codegen, function->data.func.body);
            }

            // Pop the frame and return from the function
            fillInstruction(codegen, INST_POPFRAME, opNone(), opNone(), opNone());
            fillInstruction(codegen, INST_RETURN, opNone(), opNone(), opNone());
        }
    }
}

