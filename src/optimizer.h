#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "codegen.h"

static bool isLocalDefvar(Instruction inst);

static bool alreadyDefined(Instruction *arr, int count, const char* varName);

static void hoistDefvar(InstructionList* list);

void optimize(Codegen *codegen);

#endif // OPTIMIZER_H