/**
 * @file optimizer.c
 * @brief Optimization implementation
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codegen.h"

static bool isLocalDefvar(Instruction inst) {
    return (inst.type == INST_DEFVAR && inst.dst.type == OP_VAR &&
            inst.dst.value.name != NULL && strncmp(inst.dst.value.name, "LF@", 3) == 0);
}

static bool alreadyDefined(Instruction *arr, int count, const char *varName) {
    for (int i = 0; i < count; i++) {
        if (isLocalDefvar(arr[i]) && strcmp(arr[i].dst.value.name, varName) == 0) {
            return true;
        }
    }
    return false;
}

static void hoistDefvar(InstructionList *list) {
    if (list->count == 0)
        return;
    // make a new array of instructions
    Instruction *newInsts = malloc(list->capacity * sizeof(Instruction));
    if (newInsts == NULL) {
        exit(99);
    }
    // make a separete count for the new array
    int newCount = 0;
    int i = 0;
    while (i < list->count) {
        if (list->instructions[i].type == INST_PUSHFRAME) {
            // copy the push frame
            newInsts[newCount++] = list->instructions[i];
            int funcStart = i + 1;
            // find the end of the function (pushframe or program end)
            int funcEnd = funcStart;
            while (funcEnd < list->count && list->instructions[funcEnd].type != INST_PUSHFRAME) {
                funcEnd++;
            }

            int defvarInsertStart = newCount;
            // going through the function and getting all defvars
            for (int j = funcStart; j < funcEnd; j++) {
                if (isLocalDefvar(list->instructions[j])) {
                    const char *name = list->instructions[j].dst.value.name;
                    // only adding if defvar with this var name is not already added
                    if (!alreadyDefined(&newInsts[defvarInsertStart], newCount - defvarInsertStart, name)) {
                        newInsts[newCount++] = list->instructions[j];
                    } else {
                        free(list->instructions[j].dst.value.name);
                        list->instructions[j].dst.value.name = NULL;
                    }
                }
            }

            // going through the function again to get the rest of the instructions
            for (int j = funcStart; j < funcEnd; j++) {
                if (isLocalDefvar(list->instructions[j])) continue;
                if (list->instructions[j].type == INST_DEFVAR &&
                    list->instructions[j].dst.value.name == NULL){
                        continue;
                }
                newInsts[newCount++] = list->instructions[j];
            }
            // move to the next function
            i = funcEnd;
        } else {
            // copying the instructions before the first pushframe
            newInsts[newCount++] = list->instructions[i];
            i++;
        }
    }
    // replacing the old instructions with the new array
    free(list->instructions);
    list->instructions = newInsts;
    list->count = newCount;
}

// TODO toto sa dorobi do normalneho odovzdania
// static bool isTempVar(Operand op){
//     return (op.type == OP_VAR && strncmp(op.value.name, "LF@$tmp", 7) == 0);
// }

// static bool isVarNamed(Operand op, const char* name){
//     return (op.type == OP_VAR && strcmp(op.value.name, name) == 0);
// }

// static void freeOperand(Operand *op){
//     switch(op->type){
//         case OP_VAR:
//         case OP_LABEL: {
//             if (op->value.name != NULL){
//                 free(op->value.name);
//             }
//             break;
//         }
//         case OP_TYPE:
//         case OP_STRING: {
//             if (op->value.stringValue != NULL){
//                 free(op->value.stringValue);
//             }
//             break;
//         }
//         default: {
//             break;
//         }
//     }
//     op->type = OP_NONE;
// }

// static Operand cloneOperand(Operand op){
//     Operand newOp = op;
//     switch(op.type){
//         case OP_VAR:
//         case OP_LABEL: {
//             if (op.value.name != NULL){
//                 newOp.value.name = strdup(op.value.name);
//                 return newOp;
//             }
//         }
//         case OP_TYPE:
//         case OP_STRING: {
//             if (op.value.stringValue != NULL){
//                 newOp.value.stringValue = strdup(op.value.stringValue);
//                 return newOp;
//             }
//         }
//         default: {
//             break;
//         }
//     }
//     return newOp;
// }

// static int countVarUses(InstructionList* list, int start, int end, const char* varName){
//     int count = 0;
//     for (int i = start; i < end; i++){
//         if (list->instructions[i].type == INST_DEFVAR) continue;
//         if (isVarNamed(list->instructions[i].dst, varName)) count++;
//         if (isVarNamed(list->instructions[i].src1, varName)) count++;
//         if (isVarNamed(list->instructions[i].src2, varName)) count++;
//     }
//     return count;
// }

// static void propagateTempMoves(InstructionList* list){

// }

void optimize(Codegen *codegen) {
    InstructionList *list = &codegen->list;
    hoistDefvar(list);
}