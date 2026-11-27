/**
 * @file codegen.c
 * @brief Code generation implementation
 * @author Frederik Remen (xremenf00), Stefan Hamara (xhamars00)
 */
#include "codegen.h"
#include "ast.h"
#include "optimizer.h"
#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_SIZE 128

static ASTNode *currentFunction = NULL;

void InstructionListInit(InstructionList *list) {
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
        Instruction *newInst = realloc(list->instructions, list->capacity * sizeof(Instruction));
        if (newInst == NULL) {
            fprintf(stderr, "InstructionList memory reallocation failed\n");
            exit(99);
        }
        list->instructions = newInst;
    }
    list->instructions[list->count++] = inst;
}

/**
 * @brief Checks if the operand has an allocated string

 * @param op The operand to check
 * @return true if the operand has an allocated string, false otherwise
 */
static bool hasAllocatedString(Operand op) {
    return (op.type == OP_VAR || op.type == OP_LABEL ||
            op.type == OP_STRING || op.type == OP_TYPE);
}

/**
 * @brief Frees the memory allocated for an operand

 * @param list The instruction list
 * @param startIdx The index to start searching from
 * @param op The operand to free
 */
static void freeOperand(InstructionList *list, int startIdx, Operand *op) {
    if (!hasAllocatedString(*op) || op->value.name == NULL)
        return;
    // get name of operand and check if it is used in any instruction
    char *target = op->value.name;
    for (int i = startIdx; i < list->count; i++) {
        if (hasAllocatedString(list->instructions[i].dst) &&
            list->instructions[i].dst.value.name == target) {
            list->instructions[i].dst.value.name = NULL;
        }
        if (hasAllocatedString(list->instructions[i].src1) &&
            list->instructions[i].src1.value.name == target) {
            list->instructions[i].src1.value.name = NULL;
        }
        if (hasAllocatedString(list->instructions[i].src2) &&
            list->instructions[i].src2.value.name == target) {
            list->instructions[i].src2.value.name = NULL;
        }
    }
    free(target);
}

void InstructionListFree(InstructionList *list) {
    if (list == NULL || list->instructions == NULL)
        return;
    // freeing each operand in each instruction
    for (int i = 0; i < list->count; i++) {
        freeOperand(list, i, &list->instructions[i].dst);
        freeOperand(list, i, &list->instructions[i].src1);
        freeOperand(list, i, &list->instructions[i].src2);
    }
    // free the list itself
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
    if (codegen == NULL)
        return;
    InstructionListFree(&codegen->list);
    free(codegen);
}

void append(Codegen *codegen, Instruction inst) {
    InstructionListAdd(&codegen->list, inst);
}

Operand opVar(char *name) {
    Operand o;
    o.type = OP_VAR;
    o.value.name = strdup(name);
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
    o.value.stringValue = strdup(value);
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
    o.value.name = strdup(name);
    return o;
}

Operand opType(char *type) {
    Operand o;
    o.type = OP_TYPE;
    o.value.stringValue = strdup(type);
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

Operand tempVar(Codegen *codegen) {
    char tmp[DEFAULT_SIZE];
    sprintf(tmp, "LF@$tmp%d", codegen->varCount++);
    return opVar(tmp);
}

void genCode(Codegen *codegen, ASTNode *root) {
    // Create frame and call main function, then exit
    fillInstruction(codegen, INST_CREATEFRAME, opNone(), opNone(), opNone());
    fillInstruction(codegen, INST_CALL, opLabel("$main"), opNone(), opNone());
    fillInstruction(codegen, INST_EXIT, opInt(0), opNone(), opNone());

    // For all functions
    for (int i = 0; i < root->data.program.funcs.count; i++) {
        ASTNode *function = root->data.program.funcs.items[i];
        currentFunction = function;

        char label[DEFAULT_SIZE];
        if (function->data.func.isMain) {
            sprintf(label, "$main");
        } else {
            sprintf(label, "$%s", function->data.func.name);
        }

        // Create label and push frame
        fillInstruction(codegen, INST_LABEL, opLabel(label), opNone(), opNone());
        fillInstruction(codegen, INST_PUSHFRAME, opNone(), opNone(), opNone());

        codegen->varCount = 0;

        // Create a variable for the return value and set it to nil
        fillInstruction(codegen, INST_DEFVAR, opVar("LF@$retval"), opNone(), opNone());
        fillInstruction(codegen, INST_MOVE, opVar("LF@$retval"), opNil(), opNone());

        // For every parameter of the function, create a variable
        for (int p = 0; p < function->data.func.params.count; p++) {
            ASTNode *param = function->data.func.params.items[p];
            char paramName[DEFAULT_SIZE];
            char paramSlot[DEFAULT_SIZE];
            sprintf(paramName, "LF@%s", param->data.ident.name);
            sprintf(paramSlot, "LF@$%d", p);

            fillInstruction(codegen, INST_DEFVAR, opVar(paramName), opNone(), opNone());
            fillInstruction(codegen, INST_MOVE, opVar(paramName), opVar(paramSlot), opNone());
        }

        // If the function has a body, generate code for it
        if (function->data.func.body != NULL) {
            Operand tmp = genStatement(codegen, function->data.func.body);

            if (currentFunction->data.func.retType != typeUnit && tmp.type != OP_NONE) {
                // Convert to float if needed
                if (currentFunction->data.func.retType == typeDouble && currentFunction->data.func.body->exprType == typeInt) {
                    Operand conv = tempVar(codegen);
                    fillInstruction(codegen, INST_DEFVAR, conv, opNone(), opNone());
                    fillInstruction(codegen, INST_INT2FLOAT, conv, tmp, opNone());
                    tmp = conv;
                }
                fillInstruction(codegen, INST_MOVE, opVar("LF@$retval"), tmp, opNone());
            }
        }

        // Pop frame and return from the function
        fillInstruction(codegen, INST_POPFRAME, opNone(), opNone(), opNone());
        fillInstruction(codegen, INST_RETURN, opNone(), opNone(), opNone());
    }
    currentFunction = NULL;
    optimize(codegen);

    printInstructions(codegen);
}

// Helper function to generate code for statements
Operand genStatement(Codegen *codegen, ASTNode *node) {
    char varName[DEFAULT_SIZE];

    if (node == NULL)
        return opNone();

    switch (node->type) {
    case nodeBlock: {
        Operand tmp = opNone();
        // For each statement in the block, generate code for it
        for (int i = 0; i < node->data.block.stmts.count; i++) {
            tmp = genStatement(codegen, node->data.block.stmts.items[i]);
        }
        return tmp;
    }

    case nodeVar: {
        // Create a variable in the locl frame
        sprintf(varName, "LF@%s", node->data.var.name);
        fillInstruction(codegen, INST_DEFVAR, opVar(varName), opNone(), opNone());

        // If the variable has an initial value, generate code for it and assign it to the variable
        if (node->data.var.init != NULL) {
            Operand initResult = genExpression(codegen, node->data.var.init);
            if (node->data.var.declType == typeDouble && node->data.var.init->exprType == typeInt) {
                Operand conv = tempVar(codegen);
                fillInstruction(codegen, INST_DEFVAR, conv, opNone(), opNone());
                fillInstruction(codegen, INST_INT2FLOAT, conv, initResult, opNone());
                initResult = conv;
            }
            fillInstruction(codegen, INST_MOVE, opVar(varName), initResult, opNone());
        }
        return opNone();
    }

    case nodeAssign: {
        // Generate code for the expression right side (x = 4)
        sprintf(varName, "LF@%s", node->data.assign.name);
        Operand assignResult = genExpression(codegen, node->data.assign.value);
        if (node->exprType == typeDouble && node->data.assign.value->exprType == typeInt) {
            Operand conv = tempVar(codegen);
            fillInstruction(codegen, INST_DEFVAR, conv, opNone(), opNone());
            fillInstruction(codegen, INST_INT2FLOAT, conv, assignResult, opNone());
            assignResult = conv;
        }
        fillInstruction(codegen, INST_MOVE, opVar(varName), assignResult, opNone());
        return opNone();
    }

    case nodeIf: {
        // If it is expression, or has no body and returns a value, use expression logic
        if (node->data.ifn.isExpression || (node->data.ifn.elseB != NULL && node->exprType != typeUnit)) {
            return genExpression(codegen, node);
        }

        // Generate unique labels for the else and end of the if statement
        int ifId = codegen->labelCount++;
        char elseLabel[DEFAULT_SIZE];
        char ifEndLabel[DEFAULT_SIZE];
        sprintf(elseLabel, "$ifElse%d", ifId);
        sprintf(ifEndLabel, "$ifEnd%d", ifId);
        Operand elseOp = opLabel(elseLabel);
        Operand ifEndOp = opLabel(ifEndLabel);

        // Generate code for the condition expression and jump to else if false
        Operand condResult = genExpression(codegen, node->data.ifn.cond);
        fillInstruction(codegen, INST_JUMPIFEQ, elseOp, condResult, opBool(false));

        // Generate code for the then body and jump to end of if statement
        genStatement(codegen, node->data.ifn.thenB);
        fillInstruction(codegen, INST_JUMP, ifEndOp, opNone(), opNone());

        // Generate code for the else body if it exists
        fillInstruction(codegen, INST_LABEL, elseOp, opNone(), opNone());
        if (node->data.ifn.elseB != NULL) {
            genStatement(codegen, node->data.ifn.elseB);
        }

        // Create a label for the end of the if statement
        fillInstruction(codegen, INST_LABEL, ifEndOp, opNone(), opNone());
        return opNone();
    }

    case nodeReturn: {
        // If the return statement has a value, generate code for it and move it to the return value variable
        if (node->data.ret.value != NULL) {
            Operand op = genExpression(codegen, node->data.ret.value);
            // Convert to float if needed
            if (currentFunction != NULL) {
                if (currentFunction->data.func.retType == typeDouble && node->data.ret.value->exprType == typeInt) {
                    Operand conv = tempVar(codegen);
                    fillInstruction(codegen, INST_DEFVAR, conv, opNone(), opNone());
                    fillInstruction(codegen, INST_INT2FLOAT, conv, op, opNone());
                    op = conv;
                }
                fillInstruction(codegen, INST_MOVE, opVar("LF@$retval"), op, opNone());
            }
        }
        fillInstruction(codegen, INST_POPFRAME, opNone(), opNone(), opNone());
        fillInstruction(codegen, INST_RETURN, opNone(), opNone(), opNone());
        return opNone();
    }

    // Generate code for a for loop
    case nodeFor: {
        // Create a variable for the iteration variable
        char i[DEFAULT_SIZE];
        sprintf(i, "LF@%s", node->data.forn.var);
        Operand iOp = opVar(i);
        fillInstruction(codegen, INST_DEFVAR, opVar(i), opNone(), opNone());

        Operand from = genExpression(codegen, node->data.forn.from);
        fillInstruction(codegen, INST_MOVE, iOp, from, opNone());
        Operand to = tempVar(codegen);
        fillInstruction(codegen, INST_DEFVAR, to, opNone(), opNone());
        fillInstruction(codegen, INST_MOVE, to, genExpression(codegen, node->data.forn.to), opNone());

        // If the loop has a custom step, generate code for it, else use a default of 1
        Operand step = tempVar(codegen);
        fillInstruction(codegen, INST_DEFVAR, step, opNone(), opNone());
        if (node->data.forn.step == NULL) {
            fillInstruction(codegen, INST_MOVE, step, opInt(1), opNone());
        } else {
            fillInstruction(codegen, INST_MOVE, step, genExpression(codegen, node->data.forn.step), opNone());
        }

        // Generate unique labels for the start, end, step, and next iteration of the for loop
        int forId = codegen->labelCount++;
        char forStartLabel[DEFAULT_SIZE];
        char forEndLabel[DEFAULT_SIZE];
        char forNextLabel[DEFAULT_SIZE];
        char forStepLabel[DEFAULT_SIZE];
        sprintf(forStartLabel, "$forStart%d", forId);
        sprintf(forEndLabel, "$forEnd%d", forId);
        sprintf(forNextLabel, "$forNext%d", forId);
        sprintf(forStepLabel, "$forStep%d", forId);
        Operand forStartOp = opLabel(forStartLabel);
        Operand forEndOp = opLabel(forEndLabel);
        Operand forNextOp = opLabel(forNextLabel);
        Operand forStepOp = opLabel(forStepLabel);

        // Exit with 40 if step is 0
        fillInstruction(codegen, INST_JUMPIFNEQ, forStepOp, step, opInt(0));
        fillInstruction(codegen, INST_EXIT, opInt(40), opNone(), opNone());
        fillInstruction(codegen, INST_LABEL, forStepOp, opNone(), opNone());

        // Generate temporary variables for comparison
        Operand neg = tempVar(codegen);
        Operand tmp = tempVar(codegen);
        Operand eq = tempVar(codegen);
        fillInstruction(codegen, INST_DEFVAR, neg, opNone(), opNone());
        fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());
        fillInstruction(codegen, INST_DEFVAR, eq, opNone(), opNone());

        // If step is negative set neg to true
        fillInstruction(codegen, INST_LT, neg, step, opInt(0));

        // Start of the for loop
        fillInstruction(codegen, INST_LABEL, forStartOp, opNone(), opNone());

        // Check if i is less than to
        fillInstruction(codegen, INST_LT, tmp, iOp, to);

        // If i equals to and  continue cycle
        fillInstruction(codegen, INST_EQ, eq, iOp, to);

        // Check if i >= to or i < to
        fillInstruction(codegen, INST_EQ, tmp, tmp, neg);

        // Check if the loop is inclusive (to or until)
        if (node->data.forn.isInclusive) {
            fillInstruction(codegen, INST_NOT, eq, eq, opNone());
            fillInstruction(codegen, INST_AND, tmp, tmp, eq);
        } else {
            fillInstruction(codegen, INST_OR, tmp, tmp, eq);
        }
        fillInstruction(codegen, INST_JUMPIFEQ, forEndOp, tmp, opBool(true));

        // Chcek for the guards, jump if any guard is false
        for (int i = 0; i < node->data.forn.guards.count; i++) {
            Operand guard = genExpression(codegen, node->data.forn.guards.items[i]);
            fillInstruction(codegen, INST_JUMPIFEQ, forNextOp, guard, opBool(false));
        }

        // Generate code for the body of the loop, then jump to the next iteration and increment the iteration variable
        genStatement(codegen, node->data.forn.body);
        fillInstruction(codegen, INST_LABEL, forNextOp, opNone(), opNone());
        fillInstruction(codegen, INST_ADD, iOp, iOp, step);
        fillInstruction(codegen, INST_JUMP, forStartOp, opNone(), opNone());

        // Create a label for the end of the loop
        fillInstruction(codegen, INST_LABEL, forEndOp, opNone(), opNone());
        return opNone();
    }

    // Generate code for a while loop
    case nodeWhile: {
        // Generate unique labels for the start and the end of the while loop
        int whileId = codegen->labelCount++;
        char whileStartLabel[DEFAULT_SIZE];
        char whileEndLabel[DEFAULT_SIZE];
        sprintf(whileStartLabel, "$whileStart%d", whileId);
        sprintf(whileEndLabel, "$whileEnd%d", whileId);
        Operand whileStartOp = opLabel(whileStartLabel);
        Operand whileEndOp = opLabel(whileEndLabel);

        // Start of the loop, generate code for the condition and jump to the end if the condition is false
        fillInstruction(codegen, INST_LABEL, whileStartOp, opNone(), opNone());
        Operand cond = genExpression(codegen, node->data.whilen.cond);
        fillInstruction(codegen, INST_JUMPIFEQ, whileEndOp, cond, opBool(false));
        // Generate code for the body of the loop, then jump back to the start of the loop
        genStatement(codegen, node->data.whilen.body);
        fillInstruction(codegen, INST_JUMP, whileStartOp, opNone(), opNone());
        // Create a label for the end of the loop
        fillInstruction(codegen, INST_LABEL, whileEndOp, opNone(), opNone());
        return opNone();
    }

    default: {
        return genExpression(codegen, node);
    }
    }
}

Operand genExpression(Codegen *codegen, ASTNode *node) {
    if (node == NULL)
        return opNone();

    switch (node->type) {
    case nodeLiteral: {
        Operand tmp = tempVar(codegen);
        fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());

        // Create an operand for the literal value based on its type
        Operand literal;
        switch (node->exprType) {
        case typeInt:
            literal = opInt(node->data.lit.intVal);
            break;
        case typeDouble:
            literal = opFloat(node->data.lit.doubleVal);
            break;
        case typeBool:
            literal = opBool(node->data.lit.boolVal);
            break;
        case typeString:
            literal = opString(node->data.lit.strVal);
            break;
        default:
            literal = opNil();
            break;
        }

        fillInstruction(codegen, INST_MOVE, tmp, literal, opNone());
        return tmp;
    }

    // Return an operand for the variable name in the local frame
    case nodeIdent: {
        char varName[DEFAULT_SIZE];
        sprintf(varName, "LF@%s", node->data.ident.name);
        return opVar(varName);
    }

    // Generate code for a function call
    case nodeCall: {
        Operand tmp = tempVar(codegen);
        fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());

        // All built-in functions, selecting based on the function name
        if (strcmp(node->data.call.name, "readInt") == 0) {
            fillInstruction(codegen, INST_READ, tmp, opType("int"), opNone());
        } else if ((strcmp(node->data.call.name, "readDouble") == 0)) {
            fillInstruction(codegen, INST_READ, tmp, opType("float"), opNone());
        } else if ((strcmp(node->data.call.name, "readLine") == 0)) {
            fillInstruction(codegen, INST_READ, tmp, opType("string"), opNone());
        } else if ((strcmp(node->data.call.name, "readBoolean") == 0)) {
            fillInstruction(codegen, INST_READ, tmp, opType("bool"), opNone());
        } else if (strcmp(node->data.call.name, "toStr") == 0) {
            Operand arg = genExpression(codegen, node->data.call.args.items[0]);
            if (node->data.call.args.items[0]->exprType == typeInt) {
                fillInstruction(codegen, INST_INT2STR, tmp, arg, opNone());
            } else if (node->data.call.args.items[0]->exprType == typeDouble) {
                fillInstruction(codegen, INST_FLOAT2STR, tmp, arg, opNone());
            } else if (node->data.call.args.items[0]->exprType == typeString) {
                fillInstruction(codegen, INST_MOVE, tmp, arg, opNone());
            } else if (node->data.call.args.items[0]->exprType == typeBool) {
                // no conversion from bool to string so we convert it manually
                int bId = codegen->labelCount++; // unique number for the labels
                char fLbl[DEFAULT_SIZE], eLbl[DEFAULT_SIZE];
                sprintf(fLbl, "bStrF%d", bId); // false label
                sprintf(eLbl, "bStrE%d", bId); // end label
                fillInstruction(codegen, INST_JUMPIFEQ, opLabel(fLbl), arg, opBool(false));
                fillInstruction(codegen, INST_MOVE, tmp, opString("true"), opNone());
                fillInstruction(codegen, INST_JUMP, opLabel(eLbl), opNone(), opNone());
                fillInstruction(codegen, INST_LABEL, opLabel(fLbl), opNone(), opNone());
                fillInstruction(codegen, INST_MOVE, tmp, opString("false"), opNone());
                fillInstruction(codegen, INST_LABEL, opLabel(eLbl), opNone(), opNone());
            } else {
                fillInstruction(codegen, INST_MOVE, tmp, opString("()"), opNone());
            }
        } else if (strcmp(node->data.call.name, "toInt") == 0) {
            Operand arg = genExpression(codegen, node->data.call.args.items[0]);
            fillInstruction(codegen, INST_FLOAT2INT, tmp, arg, opNone());
        } else if (strcmp(node->data.call.name, "strLength") == 0) {
            Operand arg = genExpression(codegen, node->data.call.args.items[0]);
            fillInstruction(codegen, INST_STRLEN, tmp, arg, opNone());
        }
        else if (strcmp(node->data.call.name, "subStr") == 0) {
            Operand strOp = genExpression(codegen, node->data.call.args.items[0]);
            Operand op1   = genExpression(codegen, node->data.call.args.items[1]);
            Operand op2   = genExpression(codegen, node->data.call.args.items[2]);

            Operand idx = tempVar(codegen);
            Operand len = tempVar(codegen);
            Operand ch  = tempVar(codegen);
            Operand cmp = tempVar(codegen);
            fillInstruction(codegen, INST_DEFVAR, idx, opNone(), opNone());
            fillInstruction(codegen, INST_DEFVAR, len, opNone(), opNone());
            fillInstruction(codegen, INST_DEFVAR, ch , opNone(), opNone());
            fillInstruction(codegen, INST_DEFVAR, cmp, opNone(), opNone());

            int subId = codegen->labelCount++;
            char errLabel[DEFAULT_SIZE], loopLabel[DEFAULT_SIZE], endLabel[DEFAULT_SIZE];
            sprintf(errLabel,  "$subErr%d",  subId);
            sprintf(loopLabel, "$subLoop%d", subId);
            sprintf(endLabel,  "$subEnd%d",  subId);
            
            // if op1 < 0 then err
            fillInstruction(codegen, INST_LT,       cmp,               op1, opInt(0)    );
            fillInstruction(codegen, INST_JUMPIFEQ, opLabel(errLabel), cmp, opBool(true));
            // if op2 < 0 then err
            fillInstruction(codegen, INST_LT,       cmp,               op2, opInt(0));
            fillInstruction(codegen, INST_JUMPIFEQ, opLabel(errLabel), cmp, opBool(true));
            // if op1 > op2 then err
            fillInstruction(codegen, INST_GT,       cmp,               op1, op2);
            fillInstruction(codegen, INST_JUMPIFEQ, opLabel(errLabel), cmp, opBool(true));

            fillInstruction(codegen, INST_STRLEN, len, strOp, opNone());
            // if i >=len then err
            fillInstruction(codegen, INST_LT,       cmp,               op1, len);
            fillInstruction(codegen, INST_JUMPIFEQ, opLabel(errLabel), cmp, opBool(false));
            // if j > len then err
            fillInstruction(codegen, INST_GT,       cmp,               op2, len);
            fillInstruction(codegen, INST_JUMPIFEQ, opLabel(errLabel), cmp, opBool(true));
            // Character copying cycle
            fillInstruction(codegen, INST_MOVE,     tmp,                opString(""), opNone());
            fillInstruction(codegen, INST_MOVE,     idx,                op1,          opNone());
            fillInstruction(codegen, INST_LABEL,    opLabel(loopLabel), opNone(),     opNone());
            fillInstruction(codegen, INST_LT,       cmp,                idx,          op2);
            fillInstruction(codegen, INST_JUMPIFEQ, opLabel(endLabel),  cmp,          opBool(false));
            fillInstruction(codegen, INST_GETCHAR,  ch,                 strOp,        idx);
            fillInstruction(codegen, INST_CONCAT,   tmp,                tmp,          ch);
            fillInstruction(codegen, INST_ADD,      idx,                idx,          opInt(1));
            fillInstruction(codegen, INST_JUMP,     opLabel(loopLabel), opNone(),     opNone());
            // Error case
            fillInstruction(codegen, INST_LABEL, opLabel(errLabel), opNone(), opNone());
            fillInstruction(codegen, INST_EXIT,  opInt(40),         opNone(), opNone());
            // End of cycle
            fillInstruction(codegen, INST_LABEL, opLabel(endLabel), opNone(), opNone());
        }
        else if (strcmp(node->data.call.name, "ord") == 0) {
            Operand arg0 = genExpression(codegen, node->data.call.args.items[0]);
            Operand arg1 = genExpression(codegen, node->data.call.args.items[1]);
            fillInstruction(codegen, INST_STRI2INT, tmp, arg0, arg1);
        } else if (strcmp(node->data.call.name, "chr") == 0) {
            Operand arg = genExpression(codegen, node->data.call.args.items[0]);
            fillInstruction(codegen, INST_INT2CHAR, tmp, arg, opNone());
        } else if (strcmp(node->data.call.name, "print") == 0) {
            Operand arg = genExpression(codegen, node->data.call.args.items[0]);
            fillInstruction(codegen, INST_WRITE, arg, opNone(), opNone());
            fillInstruction(codegen, INST_MOVE, tmp, opNil(), opNone());
        }
        // Create new frame for non-built-in functions and push it to stack, get args and call the function
        else {
            // All arguments of a function are stored in array before calling the function
            int argCount = node->data.call.args.count;
            SymbolData *sym = node->data.call.sym;
            Operand *args = NULL;
            if (argCount > 0) {
                args = malloc(argCount * sizeof(Operand));
                if (args == NULL) {
                    exit(99);
                }
                for (int i = 0; i < argCount; i++) {
                    // Convert argument from int to float if needed
                    args[i] = genExpression(codegen, node->data.call.args.items[i]);
                    if (sym != NULL && i < sym->funcData.paramCount) {
                        dataType paramType = sym->funcData.paramType[i];
                        dataType argType = node->data.call.args.items[i]->exprType;
                        if (paramType == typeDouble && argType == typeInt) {
                            Operand conv = tempVar(codegen);
                            fillInstruction(codegen, INST_DEFVAR, conv, opNone(), opNone());
                            fillInstruction(codegen, INST_INT2FLOAT, conv, args[i], opNone());
                            args[i] = conv;
                        }
                    }
                }
            }

            // Create new frame for function and add arguments to it
            fillInstruction(codegen, INST_CREATEFRAME, opNone(), opNone(), opNone());
            for (int i = 0; i < argCount; i++) {
                char paramSlot[DEFAULT_SIZE];
                sprintf(paramSlot, "TF@$%d", i);

                fillInstruction(codegen, INST_DEFVAR, opVar(paramSlot), opNone(), opNone());
                fillInstruction(codegen, INST_MOVE, opVar(paramSlot), args[i], opNone());
            }

            if (args != NULL) {
                free(args);
            }

            // Call function and get return value
            char funcLabel[DEFAULT_SIZE];
            sprintf(funcLabel, "$%s", node->data.call.name);
            fillInstruction(codegen, INST_CALL, opLabel(funcLabel), opNone(), opNone());
            fillInstruction(codegen, INST_MOVE, tmp, opVar("TF@$retval"), opNone());
        }
        return tmp;
    }

    // Generate code for a unary operation
    case nodeUnOp: {
        Operand op = genExpression(codegen, node->data.un.operand);
        Operand tmp;

        // Unary NOT operation
        if (node->data.un.op == TOK_NOT) {
            tmp = tempVar(codegen);
            fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());
            fillInstruction(codegen, INST_NOT, tmp, op, opNone());
        }
        // Unary PLUS operation, just return the operand
        else if (node->data.un.op == TOK_UNARY_PLUS) {
            return op;
        }
        // Unary MINUS operation, create a temporary variable and subtract the operand from 0 based on its type
        else if (node->data.un.op == TOK_UNARY_MINUS) {
            tmp = tempVar(codegen);
            fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());
            if (node->data.un.operand->exprType == typeInt) {
                fillInstruction(codegen, INST_SUB, tmp, opInt(0), op);
            } else if (node->data.un.operand->exprType == typeDouble) {
                fillInstruction(codegen, INST_SUB, tmp, opFloat(0.0), op);
            }
        }
        // Return the operand if the unary operation is not recognized
        else {
            return op;
        }
        return tmp;
    }

    // Generate code for a binary operations
    case nodeBinOp: {
        // If it is a dot operation, check the right side for the function name and generate code
        if (node->data.bin.op == TOK_DOT) {
            Operand left = genExpression(codegen, node->data.bin.left);
            Operand tmp = tempVar(codegen);
            fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());
            if (strcmp(node->data.bin.right->data.ident.name, "toString") == 0) {
                if (node->data.bin.left->exprType == typeInt) {
                    fillInstruction(codegen, INST_INT2STR, tmp, left, opNone());
                } else if (node->data.bin.left->exprType == typeDouble) {
                    fillInstruction(codegen, INST_FLOAT2STR, tmp, left, opNone());
                } else if (node->data.bin.left->exprType == typeString) {
                    fillInstruction(codegen, INST_MOVE, tmp, left, opNone());
                } else if (node->data.bin.left->exprType == typeBool){
                    int bId = codegen->labelCount++; // unique number for the labels
                    char fLbl[DEFAULT_SIZE], eLbl[DEFAULT_SIZE];
                    sprintf(fLbl, "bStrF%d", bId); // false label
                    sprintf(eLbl, "bStrE%d", bId); // end label
                    fillInstruction(codegen, INST_JUMPIFEQ, opLabel(fLbl), left, opBool(false));
                    fillInstruction(codegen, INST_MOVE, tmp, opString("true"), opNone());
                    fillInstruction(codegen, INST_JUMP, opLabel(eLbl), opNone(), opNone());
                    fillInstruction(codegen, INST_LABEL, opLabel(fLbl), opNone(), opNone());
                    fillInstruction(codegen, INST_MOVE, tmp, opString("false"), opNone());
                    fillInstruction(codegen, INST_LABEL, opLabel(eLbl), opNone(), opNone());
                } else {
                    fillInstruction(codegen, INST_MOVE, tmp, opString("()"), opNone());
                }
            } else if (strcmp(node->data.bin.right->data.ident.name, "toInt") == 0) {
                fillInstruction(codegen, INST_FLOAT2INT, tmp, left, opNone());
            } else if (strcmp(node->data.bin.right->data.ident.name, "length") == 0) {
                fillInstruction(codegen, INST_STRLEN, tmp, left, opNone());
            } else if (strcmp(node->data.bin.right->data.ident.name, "floor") == 0) {
                // Convert float to int and back to get the floor value
                fillInstruction(codegen, INST_FLOAT2INT, tmp, left, opNone());
                fillInstruction(codegen, INST_INT2FLOAT, tmp, tmp, opNone());

                // Check if the original value was negative, if yes subtract 1 to get the correct value
                Operand boolOp = tempVar(codegen);
                fillInstruction(codegen, INST_DEFVAR, boolOp, opNone(), opNone());
                fillInstruction(codegen, INST_GT, boolOp, tmp, left);

                int floorId = codegen->labelCount++;
                char floorLabel[DEFAULT_SIZE];
                sprintf(floorLabel, "$floorEnd%d", floorId);
                Operand floorLabelOp = opLabel(floorLabel);

                // Only jump if the value was negative
                fillInstruction(codegen, INST_JUMPIFEQ, floorLabelOp, boolOp, opBool(false));
                fillInstruction(codegen, INST_FLOAT2INT, tmp, left, opNone());
                fillInstruction(codegen, INST_SUB, tmp, tmp, opInt(1));
                fillInstruction(codegen, INST_INT2FLOAT, tmp, tmp, opNone());

                fillInstruction(codegen, INST_LABEL, floorLabelOp, opNone(), opNone());
            }
            return tmp;
        }

        if(node->data.bin.op == TOK_AND || node->data.bin.op == TOK_OR){
            int logicId = codegen->labelCount++;
            char endLabel[DEFAULT_SIZE];
            sprintf(endLabel, "$logicEnd%d", logicId);

            Operand tmp = tempVar(codegen);
            fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());

            Operand left = genExpression(codegen, node->data.bin.left);
            bool isAnd = (node->data.bin.op == TOK_AND);

            fillInstruction(codegen, INST_MOVE, tmp, opBool(!isAnd), opNone());
            // If the left side is false for AND or true for OR, jump to the end of the expression
            fillInstruction(codegen, INST_JUMPIFEQ, opLabel(endLabel), left, opBool(!isAnd));
            
            Operand right = genExpression(codegen, node->data.bin.right);

            fillInstruction(codegen, INST_MOVE, tmp, right, opNone());
            fillInstruction(codegen, INST_LABEL, opLabel(endLabel), opNone(), opNone());
            
            return tmp;
        }

        // Convert the types of the operand if they are different, to make sure that both are the same type
        Operand left = genExpression(codegen, node->data.bin.left);
        Operand right = genExpression(codegen, node->data.bin.right);
        if (node->data.bin.left->exprType == typeInt && node->data.bin.right->exprType == typeDouble) {
            Operand convert = tempVar(codegen);
            fillInstruction(codegen, INST_DEFVAR, convert, opNone(), opNone());
            fillInstruction(codegen, INST_INT2FLOAT, convert, left, opNone());
            left = convert;
        } else if (node->data.bin.left->exprType == typeDouble && node->data.bin.right->exprType == typeInt) {
            Operand convert = tempVar(codegen);
            fillInstruction(codegen, INST_DEFVAR, convert, opNone(), opNone());
            fillInstruction(codegen, INST_INT2FLOAT, convert, right, opNone());
            right = convert;
        }
        Operand tmp = tempVar(codegen);
        fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());

        // If it is binary plus, check the type
        if (node->data.bin.op == TOK_PLUS) {
            // If it is int or float, use instruction ADD
            if (node->exprType == typeInt || node->exprType == typeDouble) {
                fillInstruction(codegen, INST_ADD, tmp, left, right);
            }
            // If it is string use instruction CONCAT
            else if (node->exprType == typeString) {
                fillInstruction(codegen, INST_CONCAT, tmp, left, right);
            }
        } else if (node->data.bin.op == TOK_MINUS) {
            fillInstruction(codegen, INST_SUB, tmp, left, right);
        } else if (node->data.bin.op == TOK_MUL) {
            fillInstruction(codegen, INST_MUL, tmp, left, right);
        }
        // If it is dividion, check type
        else if (node->data.bin.op == TOK_DIV) {
            // if the type is double, use DIV instruction, else use IDIV
            if (node->exprType == typeDouble) {
                fillInstruction(codegen, INST_DIV, tmp, left, right);
            } else {
                fillInstruction(codegen, INST_IDIV, tmp, left, right);
            }
        } else if (node->data.bin.op == TOK_LT) {
            fillInstruction(codegen, INST_LT, tmp, left, right);
        } else if (node->data.bin.op == TOK_GT) {
            fillInstruction(codegen, INST_GT, tmp, left, right);
        } else if (node->data.bin.op == TOK_EQ) {
            fillInstruction(codegen, INST_EQ, tmp, left, right);
        }
        // No instruction for NEQ so first do EQ and then NOT which is the same thing as NEQ
        else if (node->data.bin.op == TOK_NEQ) {
            fillInstruction(codegen, INST_EQ, tmp, left, right);
            fillInstruction(codegen, INST_NOT, tmp, tmp, opNone());
        }
        // No instruction for LE, do GT and NOT which has the same result
        else if (node->data.bin.op == TOK_LE) {
            fillInstruction(codegen, INST_GT, tmp, left, right);
            fillInstruction(codegen, INST_NOT, tmp, tmp, opNone());
        }
        // No instruction for GE, do LT and NOT which has the same result
        else if (node->data.bin.op == TOK_GE) {
            fillInstruction(codegen, INST_LT, tmp, left, right);
            fillInstruction(codegen, INST_NOT, tmp, tmp, opNone());
        } else {
            return opNone();
        }
        return tmp;
    }

    case nodeIf: {
        // If it is statement or expression that will return unit, use statement logic
        if (!node->data.ifn.isExpression && !(node->data.ifn.elseB != NULL && node->exprType != typeUnit)) {
            return genStatement(codegen, node);
        }
        // Generate unique labels for the else and end of the if statement
        int ifId = codegen->labelCount++;
        char elseLabel[DEFAULT_SIZE];
        char ifEndLabel[DEFAULT_SIZE];
        sprintf(elseLabel, "$ifElse%d", ifId);
        sprintf(ifEndLabel, "$ifEnd%d", ifId);
        Operand elseLabelOp = opLabel(elseLabel);
        Operand ifEndLabelOp = opLabel(ifEndLabel);

        Operand tmp = tempVar(codegen);
        fillInstruction(codegen, INST_DEFVAR, tmp, opNone(), opNone());
        fillInstruction(codegen, INST_MOVE, tmp, opNil(), opNone());

        // Generate code for the condition expression and jump to else if false
        Operand condResult = genExpression(codegen, node->data.ifn.cond);
        fillInstruction(codegen, INST_JUMPIFEQ, elseLabelOp, condResult, opBool(false));

        // Generate code for the then body and jump to end of if statement
        Operand thenOp = genStatement(codegen, node->data.ifn.thenB);
        // Convert to float if needed
        if (thenOp.type != OP_NONE) {
            if (node->exprType == typeDouble && node->data.ifn.thenB->exprType == typeInt) {
                Operand conv = tempVar(codegen);
                fillInstruction(codegen, INST_DEFVAR, conv, opNone(), opNone());
                fillInstruction(codegen, INST_INT2FLOAT, conv, thenOp, opNone());
                thenOp = conv;
            }
            fillInstruction(codegen, INST_MOVE, tmp, thenOp, opNone());
        }
        fillInstruction(codegen, INST_JUMP, ifEndLabelOp, opNone(), opNone());

        // Generate code for the else body if it exists
        fillInstruction(codegen, INST_LABEL, elseLabelOp, opNone(), opNone());
        if (node->data.ifn.elseB != NULL) {
            Operand elseOp = genStatement(codegen, node->data.ifn.elseB);
            // Convert to float if needed
            if (elseOp.type != OP_NONE) {
                if (node->exprType == typeDouble && node->data.ifn.elseB->exprType == typeInt) {
                    Operand conv = tempVar(codegen);
                    fillInstruction(codegen, INST_DEFVAR, conv, opNone(), opNone());
                    fillInstruction(codegen, INST_INT2FLOAT, conv, elseOp, opNone());
                    elseOp = conv;
                }
                fillInstruction(codegen, INST_MOVE, tmp, elseOp, opNone());
            }
        }

        // Create a label for the end of the if statement
        fillInstruction(codegen, INST_LABEL, ifEndLabelOp, opNone(), opNone());
        return tmp;
    }
    default:
        return opNone();
    }
}

void printStringOperand(char *str) {
    printf("string@");
    for (int i = 0; str[i] != '\0'; i++) {
        unsigned char c = (unsigned char)str[i];
        if (c <= 32 || c == '#' || c == '\\') {
            printf("\\%03d", c);
        } else {
            printf("%c", c);
        }
    }
}

void printOperand(Operand op) {
    switch (op.type) {
    case OP_VAR:
        printf("%s", op.value.name);
        break;
    case OP_INT:
        printf("int@%lld", op.value.intValue);
        break;
    case OP_FLOAT:
        printf("float@%a", op.value.floatValue);
        break;
    case OP_STRING:
        printStringOperand(op.value.stringValue);
        break;
    case OP_BOOL:
        printf("bool@%s", op.value.boolValue == true ? "true" : "false");
        break;
    case OP_NIL:
        printf("nil@nil");
        break;
    case OP_LABEL:
        printf("%s", op.value.name);
        break;
    case OP_TYPE:
        printf("%s", op.value.stringValue);
        break;
    case OP_NONE:
    default:
        break;
    }
}

char *getInstructionName(InstructionType type) {
    for (long unsigned int i = 0; i < sizeof(instructions) / sizeof(instructions[0]); i++) {
        if (instructions[i].type == type) {
            return instructions[i].name;
        }
    }
    return "UNKNOWN";
}

void printInstructions(Codegen *codegen) {
    printf(".IFJcode26\n");
    for (int i = 0; i < codegen->list.count; i++) {
        Instruction inst = codegen->list.instructions[i];

        printf("%s", getInstructionName(inst.type));

        if (inst.dst.type != OP_NONE) {
            printf(" ");
            printOperand(inst.dst);
        }
        if (inst.src1.type != OP_NONE) {
            printf(" ");
            printOperand(inst.src1);
        }
        if (inst.src2.type != OP_NONE) {
            printf(" ");
            printOperand(inst.src2);
        }
        printf("\n");
    }
}