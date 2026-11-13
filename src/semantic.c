#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "semantic.h"

symtable* globalTable = NULL;
symtable* currentTable = NULL;
ASTNode* currentFunction = NULL;

void enterScope() {
    symtable* newTable = tableInit(50);
    newTable->parent = currentTable; // Prepojenie na rodiča
    currentTable = newTable;        // Posunieme aktuálny kontext
}

void exitScope() {
    if (currentTable == NULL) return;
    symtable* parentTable = currentTable->parent;
    tableDtor(currentTable);         // Znic lokalnu pamat
    currentTable = parentTable;
}

void printFuncInsert(){
    SymbolData* printFunc = malloc(sizeof(SymbolData));
    printFunc->symbolType = symbolFunc;
    printFunc->dataType = typeUnit;
    printFunc->funcData.paramCount = 1;
    printFunc->funcData.paramType = malloc(1 * sizeof(dataType));
    printFunc->funcData.paramType[0] = typeAny;
    tableInsert(globalTable, "print", printFunc);
}

void readLineFuncInsert(){
    SymbolData* readLine = malloc(sizeof(SymbolData));
    readLine->symbolType = symbolFunc;
    readLine->dataType = typeString;
    readLine->funcData.paramCount = 0;
    readLine->funcData.paramType = NULL;
    tableInsert(globalTable, "readLine", readLine);
}

void readIntFuncInsert(){
    SymbolData* readInt = malloc(sizeof(SymbolData));
    readInt->symbolType = symbolFunc;
    readInt->dataType = typeInt;
    readInt->funcData.paramCount = 0;
    readInt->funcData.paramType = NULL;
    tableInsert(globalTable, "readInt", readInt);
}

void readDoubleFuncInsert(){
    SymbolData* readDouble = malloc(sizeof(SymbolData));
    readDouble->symbolType = symbolFunc;
    readDouble->dataType = typeDouble;
    readDouble->funcData.paramCount = 0;
    readDouble->funcData.paramType = NULL;
    tableInsert(globalTable, "readDouble", readDouble);
}

void toStrFuncInsert(){
    SymbolData* toStr = malloc(sizeof(SymbolData));
    toStr->symbolType = symbolFunc;
    toStr->dataType = typeString;
    toStr->funcData.paramCount = 1;
    toStr->funcData.paramType = malloc(1 * sizeof(dataType));
    toStr->funcData.paramType[0] = typeAny;
    tableInsert(globalTable, "toStr", toStr);
}

void toIntFuncInsert(){
    SymbolData* toInt = malloc(sizeof(SymbolData));
    toInt->symbolType = symbolFunc;
    toInt->dataType = typeInt;
    toInt->funcData.paramCount = 1;
    toInt->funcData.paramType = malloc(1 * sizeof(dataType));
    toInt->funcData.paramType[0] = typeDouble;
    tableInsert(globalTable, "toInt", toInt);
}

void strLengthFuncInsert(){
    SymbolData* strLength = malloc(sizeof(SymbolData));
    strLength->symbolType = symbolFunc;
    strLength->dataType = typeInt;
    strLength->funcData.paramCount = 1;
    strLength->funcData.paramType = malloc(1 * sizeof(dataType));
    strLength->funcData.paramType[0] = typeString;
    tableInsert(globalTable, "strLength", strLength);
}

void subStrFuncInsert(){
    SymbolData* subStr = malloc(sizeof(SymbolData));
    subStr->symbolType = symbolFunc;
    subStr->dataType = typeString;
    subStr->funcData.paramCount = 3;
    subStr->funcData.paramType = malloc(3 * sizeof(dataType));
    subStr->funcData.paramType[0] = typeString;
    subStr->funcData.paramType[1] = typeInt;
    subStr->funcData.paramType[2] = typeInt;
    tableInsert(globalTable, "subStr", subStr);
}

void ordFuncInsert(){
    SymbolData* ord = malloc(sizeof(SymbolData));
    ord->symbolType = symbolFunc;
    ord->dataType = typeInt;
    ord->funcData.paramCount = 2;
    ord->funcData.paramType = malloc(2 * sizeof(dataType));
    ord->funcData.paramType[0] = typeString;
    ord->funcData.paramType[1] = typeInt;
    tableInsert(globalTable, "ord", ord);
}

void chrFuncInsert(){
    SymbolData* chr = malloc(sizeof(SymbolData));
    chr->symbolType = symbolFunc;
    chr->dataType = typeString;
    chr->funcData.paramCount = 1;
    chr->funcData.paramType = malloc(1 * sizeof(dataType));
    chr->funcData.paramType[0] = typeInt;
    tableInsert(globalTable, "chr", chr);
}

void readBooleanFuncInsert(){
    SymbolData* readBool = malloc(sizeof(SymbolData));
    readBool->symbolType = symbolFunc;
    readBool->dataType = typeBool;
    readBool->funcData.paramCount = 0;
    readBool->funcData.paramType = NULL;
    tableInsert(globalTable, "readBoolean", readBool);
}

void builtInFuncInsert(){
    printFuncInsert();
    readLineFuncInsert();
    readIntFuncInsert();
    readDoubleFuncInsert();
    toStrFuncInsert();
    toIntFuncInsert();
    strLengthFuncInsert();
    subStrFuncInsert();
    ordFuncInsert();
    chrFuncInsert();
    readBooleanFuncInsert();
}

void firstCheck(ASTNode* root, Parser* p){
    for (int i = 0; i < root->data.program.funcs.count; i++){
        ASTNode* func = root->data.program.funcs.items[i];
        if (tableSearch(globalTable, func->data.func.name)){
            fprintf(stderr, "Error, function already defined\n");
            exit(4);
        }
        if (func->data.func.isMain == true){
            if (p->hasMainFunc == true){
                fprintf(stderr, "Error, the program can only have one main function\n");
                exit(4);
            }
            if (func->data.func.params.count > 0){
                fprintf(stderr, "Error, the main function can't have parameters\n");
                exit(5);
            }
            if (!func->data.func.hasRetType || func->data.func.retType != typeUnit){
                fprintf(stderr, "Error, the main function has to return type Unit\n");
                exit(6);
            }
            p->hasMainFunc = true;
        }
        SymbolData* symbolFunction = malloc(sizeof(SymbolData));
        symbolFunction->symbolType = symbolFunc;
        symbolFunction->dataType = func->data.func.retType;
        symbolFunction->funcData.paramCount = func->data.func.params.count;
        symbolFunction->funcData.paramType = malloc(func->data.func.params.count * sizeof(dataType));
        for (int param = 0; param < func->data.func.params.count; param++){
            symbolFunction->funcData.paramType[param] = func->data.func.params.items[param]->exprType;
        }
        tableInsert(globalTable, func->data.func.name, symbolFunction);
    }
    if (!p->hasMainFunc){
        fprintf(stderr, "Error, program has no main function\n");
        exit(3);
    }
}

void secondCheck(ASTNode* root, Parser* p){
    builtInFuncInsert();
    firstCheck(root, p);
    for (int i = 0; i < root->data.program.funcs.count; i++){
        ASTNode* function = root->data.program.funcs.items[i];
        enterScope();
        checkFunction(function);
    }
}

void checkFunction(ASTNode* function){
    currentFunction = function;
    for (int j = 0; j < function->data.func.params.count; j++){
        ASTNode* parameter = function->data.func.params.items[j];
        char* parameterName = parameter->data.ident.name;
        if (tableSearch(currentTable, parameterName)){
            fprintf(stderr, "Error, parameters can't have the same name\n");
            exit(4);
        }
        SymbolData* paramData = malloc(sizeof(SymbolData));
        paramData->symbolType = symbolVar;
        paramData->dataType = parameter->exprType;
        paramData->varData.isMutable = false;
        tableInsert(currentTable, parameterName, paramData);
    }
    ASTNode* funcBody = function->data.func.body;
    dataType bodyType = typeUnit;
    if (function->data.func.body->type == nodeBlock){
        int stmtCount = function->data.func.body->data.block.stmts.count;
        for (int k = 0; k < stmtCount; k++){
            bodyType = checkStmt(funcBody->data.block.stmts.items[k]);
        }
    } else {
        bodyType = checkStmt(funcBody);
    }
    if (function->data.func.hasRetType){
        dataType expRet = function->data.func.retType;
        if (expRet != typeUnit && expRet != bodyType && 
            !(expRet == typeDouble && bodyType == typeInt)){
                fprintf(stderr, "Error, incompatible function return type\n");
                exit(6);
            }
    } else {
        function->data.func.retType = bodyType;
        tableItem* item = tableSearch(globalTable, function->data.func.name);
        if (item != NULL){
            item->data->dataType = bodyType;
        }
    }
    exitScope();
    currentFunction = NULL;
}

dataType checkBlock(ASTNode* block){
    enterScope();
    dataType lastType = typeUnit;
    for (int i = 0; i < block->data.block.stmts.count; i++){
        lastType = checkStmt(block->data.block.stmts.items[i]);
    }
    exitScope();
    return lastType;
}

dataType checkStmt(ASTNode* statement){
    switch(statement->type){
        case nodeBlock:
            return checkBlock(statement);
        case nodeVar: {
            dataType valueType = checkExpr(statement->data.var.init);
            if (tableSearch(currentTable, statement->data.var.name)){
                fprintf(stderr, "Error, variable already defined\n");
                exit(4);
            }
            if (statement->data.var.hasDeclType){
                dataType declType = statement->data.var.declType;
                if ((declType != valueType) && !(declType == typeDouble && valueType == typeInt)){
                    fprintf(stderr, "Error, declared variable type and actual type don't match\n");
                    exit(6);
                }
            }
            SymbolData* variableData = malloc(sizeof(SymbolData));
            variableData->symbolType = symbolVar;
            if (statement->data.var.hasDeclType){
                variableData->dataType = statement->data.var.declType;
            } else {
                variableData->dataType = valueType;
            }
            variableData->varData.isMutable = statement->data.var.isMutable;
            tableInsert(currentTable, statement->data.var.name, variableData);
            return typeUnit;
        }
        case nodeAssign: {
            tableItem* item = tableSearchScope(currentTable, statement->data.assign.name);
            if (item == NULL || item->data->symbolType != symbolVar){
                fprintf(stderr, "Error, value doesn't exist\n");
                exit(3);
            }
            if (!item->data->varData.isMutable){
                fprintf(stderr, "Error, a value cannot be modified\n");
                exit(7);
            }
            dataType valueType = checkExpr(statement->data.assign.value);
            dataType varType = item->data->dataType;
            if (valueType != varType && !(varType == typeDouble && valueType == typeInt)){
                fprintf(stderr, "Error, incompatible type in assignment\n");
                exit(6);
            }
            statement->data.assign.sym = item->data;
            return typeUnit;
        }
        case nodeIf: {
            dataType returnType = checkExpr(statement->data.ifn.cond);
            if (returnType != typeBool){
                fprintf(stderr, "Error, the if condition is not a boolean expression\n");
                exit(6);
            }
            dataType thenType = checkStmt(statement->data.ifn.thenB);
            dataType elseType = typeUnit;
            if (statement->data.ifn.elseB != NULL){
                elseType = checkStmt(statement->data.ifn.elseB);
            }
            if (statement->data.ifn.isExpression){
                if (statement->data.ifn.elseB == NULL){
                    fprintf(stderr, "Error, else branch is mandatory when if is used as an expression\n");
                    exit(2);
                }
                if (thenType == elseType) {
                    statement->exprType = thenType;
                    return thenType;
                } else if ((thenType == typeInt && elseType == typeDouble) 
                        || (thenType == typeDouble && elseType == typeInt)){
                            statement->exprType = typeDouble;
                            return typeDouble;
                } else {
                    fprintf(stderr, "Error, then branch and else branch return types don't match\n");
                    exit(6);
                }
            }
            return typeUnit;
        }
        case nodeWhile: {
            dataType condition = checkExpr(statement->data.whilen.cond);
            if (condition != typeBool){
                fprintf(stderr, "Error, the while condition is not a boolean expression\n");
                exit(6);
            }
            checkStmt(statement->data.whilen.body);
            return typeUnit;
        }
        case nodeFor: {
            dataType fromType = checkExpr(statement->data.forn.from);
            dataType toType = checkExpr(statement->data.forn.to);
            dataType typeStep = typeUnit;
            if (statement->data.forn.step){
                typeStep = checkExpr(statement->data.forn.step);
                if (typeStep != typeInt){
                    fprintf(stderr, "Error, wrong step type\n");
                    exit(6);
                }
                // ak je step 0 tak chyba 40 dorobit
            }
            if (fromType != typeInt || toType != typeInt){
                fprintf(stderr, "Error, wrong type usage in for loop condition\n");
                exit(6);
            }
            enterScope();
            SymbolData* conditionData = malloc(sizeof(SymbolData));
            conditionData->dataType = typeInt;
            conditionData->symbolType = symbolVar;
            conditionData->varData.isMutable = false;
            tableInsert(currentTable, statement->data.forn.var, conditionData);
            for (int i = 0; i < statement->data.forn.guards.count; i++){
                dataType guardType = checkExpr(statement->data.forn.guards.items[i]);
                if (guardType != typeBool){
                    fprintf(stderr, "Error, guards must of type boolean\n");
                    exit(6);
                }
            }
            checkStmt(statement->data.forn.body);
            exitScope();
            return typeUnit;
        }
        case nodeReturn: {
            if (!currentFunction->data.func.hasRetType){
                fprintf(stderr, "Error, function doesn't have a return type\n");
                exit(6);
            }
            if (statement->data.ret.value == NULL){
                if (currentFunction->data.func.retType != typeUnit){
                    fprintf(stderr, "Error, return by itself can only be used in Unit functions\n");
                    exit(6);
                }
            } else {
                dataType retValType = checkExpr(statement->data.ret.value);
                if (currentFunction->data.func.retType != typeUnit 
                    && (retValType != currentFunction->data.func.retType)
                    && !(retValType == typeInt && currentFunction->data.func.retType == typeDouble)){
                        fprintf(stderr, "Error, returned value has to match the functions return value\n");
                        exit(6);
                    }
            }
            return currentFunction->data.func.retType;
        }
        case nodeCall: case nodeBinOp: case nodeUnOp:
        case nodeLiteral: case nodeIdent: {
            return checkExpr(statement);
        }
    }
    return typeUnit;
}

dataType checkExpr(ASTNode* expr){
    if (expr == NULL) return typeUnit;

    switch(expr->type){
        case nodeLiteral: {
            return expr->exprType;
        }

        case nodeIdent: {
            tableItem* item = tableSearchScope(currentTable, expr->data.ident.name);
            if (!item || item->data->symbolType != symbolVar){
                fprintf(stderr, "Error, not a variable\n");
                exit(3);
            }
            expr->data.ident.sym = item->data;
            expr->exprType = item->data->dataType;
            return expr->exprType;
        }

        case nodeIf: {
            return checkStmt(expr);
        }

        case nodeCall: {
            tableItem* item = tableSearch(globalTable, expr->data.call.name);
            if (!item || item->data->symbolType != symbolFunc){
                fprintf(stderr, "Error, not a function\n");
                exit(3);
            }
            if (expr->data.call.args.count != item->data->funcData.paramCount){
                fprintf(stderr, "Error, wrong number of arguments\n");
                exit(5);
            }
            for (int i = 0; i < expr->data.call.args.count; i++){
                dataType expType = item->data->funcData.paramType[i];
                dataType argType = checkExpr(expr->data.call.args.items[i]);
                if ((expType != typeAny) && (expType != argType) &&
                    !(expType == typeDouble && argType == typeInt)){
                        fprintf(stderr, "Error, wrong parameter type\n");
                        exit(5);
                }
            }
            expr->exprType = item->data->dataType;
            return item->data->dataType;
        }

        case nodeUnOp: {
            dataType opType = checkExpr(expr->data.un.operand);
            if (expr->data.un.op == TOK_NOT){
                if (opType != typeBool){
                    fprintf(stderr, "Error, not cannot be used on non boolean expressions\n");
                    exit(6);
                } else {
                    expr->exprType = typeBool;
                    return typeBool;
                }
            } else if (expr->data.un.op == TOK_UNARY_PLUS || expr->data.un.op == TOK_UNARY_MINUS){
                if (opType != typeInt && opType != typeDouble){
                    fprintf(stderr, "Error, unary +/- can only be used on int or double\n");
                    exit(6);
                } else {
                    expr->exprType = opType;
                    return opType;
                }
            }
        }

        case nodeBinOp: {
            if (expr->data.bin.op == TOK_DOT){
                dataType leftType = checkExpr(expr->data.bin.left);
                char* method = expr->data.bin.right->data.ident.name;
                if (strcmp(method, "toString") == 0){
                    expr->exprType = typeString;
                    return typeString;
                } else if (strcmp(method, "toInt") == 0){
                    if (leftType != typeDouble){
                        fprintf(stderr, "Error, wrong operant for function 'toInt'\n");
                        exit(6);
                    } else {
                        expr->exprType = typeInt;
                        return typeInt;
                    }
                } else if (strcmp(method, "floor") == 0){
                    if (leftType != typeDouble){
                        fprintf(stderr, "Error, wrong operand for function 'floor'\n");
                        exit(6);
                    } else {
                        expr->exprType = typeDouble;
                        return typeDouble;
                    }
                } else if (strcmp(method, "length") == 0){
                    if (leftType != typeString){
                        fprintf(stderr, "Error, length can only be used on a string\n");
                        exit(6);
                    } else {
                        expr->exprType = typeInt;
                        return typeInt;
                    }
                } else {
                    fprintf(stderr, "Error, method doesn't exist\n");
                    exit(6);
                }
            } else {
                dataType left = checkExpr(expr->data.bin.left);
                dataType right = checkExpr(expr->data.bin.right);
                if (expr->data.bin.op == TOK_PLUS){
                    if (left == typeString && right == typeString) {
                        expr->exprType = typeString;
                        return typeString;
                    } else if ((left == typeInt || left == typeDouble) 
                        && (right == typeInt || right == typeDouble)){
                            if (left == typeInt && right == typeInt){
                                expr->exprType = typeInt;
                                return typeInt;
                            } else {
                                expr->exprType = typeDouble;
                                return typeDouble;
                            }
                    } else {
                        fprintf(stderr, "Error, wrong operands used in addition\n");
                        exit(6);
                    }
                } else if (expr->data.bin.op == TOK_MINUS 
                    || expr->data.bin.op == TOK_MUL 
                    || expr->data.bin.op == TOK_DIV){
                        if ((left == typeInt || left == typeDouble) 
                            && (right == typeInt || right == typeDouble)){
                            if (left == typeInt && right == typeInt){
                                expr->exprType = typeInt;
                                return typeInt;
                            } else {
                                expr->exprType = typeDouble;
                                return typeDouble;
                            }
                        } else {
                            fprintf(stderr, "Error, must use numbers in multiplication, division or subtraction\n");
                            exit(6);
                        }
                } else if (expr->data.bin.op == TOK_LT 
                    || expr->data.bin.op == TOK_LE
                    || expr->data.bin.op == TOK_GT
                    || expr->data.bin.op == TOK_GE){
                        if (left == typeString && right == typeString){
                            expr->exprType = typeBool;
                            return typeBool;
                        } else if ((left == typeInt || left == typeDouble)
                            && (right == typeInt || right == typeDouble)){
                                expr->exprType = typeBool;
                                return typeBool;
                        } else {
                            fprintf(stderr, "Error, wrong operands in relation operation\n");
                            exit(6);
                        }
                } else if (expr->data.bin.op == TOK_EQ || expr->data.bin.op == TOK_NEQ){
                    if ((left == typeInt || left == typeDouble) 
                        && (right == typeInt || right == typeDouble)){
                            expr->exprType = typeBool;
                            return typeBool;
                    } else if (left == right){
                        expr->exprType = typeBool;
                        return typeBool;
                    } else {
                        fprintf(stderr, "Error, wrong operandss in equality operations\n");
                        exit(6);
                    }
                } else if (expr->data.bin.op == TOK_AND || expr->data.bin.op == TOK_OR){
                    if (left == typeBool && right == typeBool){
                        expr->exprType = typeBool;
                        return typeBool;
                    } else {
                        fprintf(stderr, "Error, wrong operands in logic operations\n");
                        exit(6);
                    }
                }
            }
        }
    }
    return typeUnit;
}

// int main(void){
//     Parser* p;
//     Scanner* s;
//     nlRule rule;
//     parserInit(p, s, rule);
//     globalTable = tableInit(100);
//     currentTable = globalTable;
//     tableDtor(globalTable);
//     return 0;
// }