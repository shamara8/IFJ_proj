#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "semantic.h"

symtable* globalTable = NULL; // setting the global tables and the function pointer to NULL
symtable* currentTable = NULL;
ASTNode* currentFunction = NULL;

void enterScope() {
    // creating a new table 
    symtable* newTable = tableInit(50);
    // connecting it to the parent
    newTable->parent = currentTable;
    // setting the curent table to the new table
    currentTable = newTable;
}

void exitScope() {
    if (currentTable == NULL) return;
    symtable* parentTable = currentTable->parent;
    // destroying the current table
    tableDtor(currentTable);
    // moving pointer to parent
    currentTable = parentTable;
}

/** ***********************************************************************
 * Functions only used to save the built-in functions and it's parameters
 *********************************************************************** */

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

// calling all the insert functions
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
/** ********************************
 * End of the insert functions
 ******************************** */

void firstCheck(ASTNode* root, Parser* p){
    // creating nodes for each defined function
    for (int i = 0; i < root->data.program.funcs.count; i++){
        ASTNode* func = root->data.program.funcs.items[i];
        // checking if the function isn't already defined
        if (tableSearch(globalTable, func->data.func.name)){
            fprintf(stderr, "Error, function already defined\n");
            exit(4);
        }
        // main function control
        if (func->data.func.isMain == true){
            // if the current function is a main function and a main function already exist then exit
            if (p->hasMainFunc == true){
                fprintf(stderr, "Error, the program can only have one main function\n");
                exit(4);
            }
            // if the main function has any parameters exit
            if (func->data.func.params.count > 0){
                fprintf(stderr, "Error, the main function can't have parameters\n");
                exit(5);
            }
            // if the main function doesn't have a return type or it's different than Unit exit
            if (!func->data.func.hasRetType || func->data.func.retType != typeUnit){
                fprintf(stderr, "Error, the main function has to return type Unit\n");
                exit(6);
            }
            p->hasMainFunc = true;
        }
        // saving the function to the global table
        SymbolData* symbolFunction = malloc(sizeof(SymbolData));
        symbolFunction->symbolType = symbolFunc;
        symbolFunction->dataType = func->data.func.retType;
        symbolFunction->funcData.paramCount = func->data.func.params.count;
        symbolFunction->funcData.paramType = malloc(func->data.func.params.count * sizeof(dataType));
        // saving all it's parameters
        for (int param = 0; param < func->data.func.params.count; param++){
            symbolFunction->funcData.paramType[param] = func->data.func.params.items[param]->exprType;
        }
        tableInsert(globalTable, func->data.func.name, symbolFunction);
    }
    // after the end if there isn't a main function exit
    if (!p->hasMainFunc){
        fprintf(stderr, "Error, program has no main function\n");
        exit(3);
    }
}

void secondCheck(ASTNode* root, Parser* p){
    // inserting all the functions at first
    builtInFuncInsert();
    // doing the first check
    firstCheck(root, p);
    // doing a separate semantic check for each function and it's body
    for (int i = 0; i < root->data.program.funcs.count; i++){
        ASTNode* function = root->data.program.funcs.items[i];
        // creating a separate scope for each function
        enterScope();
        checkFunction(function);
    }
}

void checkFunction(ASTNode* function){
    // saving the current function
    currentFunction = function;
    // controling all the parameters
    for (int j = 0; j < function->data.func.params.count; j++){
        ASTNode* parameter = function->data.func.params.items[j];
        char* parameterName = parameter->data.ident.name;
        // if two or more parameters have the same name exit
        if (tableSearch(currentTable, parameterName)){
            fprintf(stderr, "Error, parameters can't have the same name\n");
            exit(4);
        }
        // saving the parameter to the current table
        SymbolData* paramData = malloc(sizeof(SymbolData));
        paramData->symbolType = symbolVar;
        paramData->dataType = parameter->exprType;
        paramData->varData.isMutable = false;
        tableInsert(currentTable, parameterName, paramData);
    }
    // controling the function body
    ASTNode* funcBody = function->data.func.body;
    dataType bodyType = typeUnit;
    // if the function is a multi line function
    if (function->data.func.body->type == nodeBlock){
        int stmtCount = function->data.func.body->data.block.stmts.count;
        for (int k = 0; k < stmtCount; k++){
            // calling statement check for each statement
            bodyType = checkStmt(funcBody->data.block.stmts.items[k]);
        }
    } else {
        // if the function is declared on one line
        bodyType = checkStmt(funcBody);
    }
    // controling the function return type if declared
    if (function->data.func.hasRetType){
        dataType expRet = function->data.func.retType;
        // if the return type isn't Unit, equal to the expected type 
        // or if the return type isn't double and the body returns int exit
        if (expRet != typeUnit && expRet != bodyType && 
            !(expRet == typeDouble && bodyType == typeInt)){
                fprintf(stderr, "Error, incompatible function return type\n");
                exit(6);
            }
    } else {
        // saving the return type to the table if function is already saved in the table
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
    dataType lastType = typeUnit; // saving the type of the last statement
    // checking each statement
    for (int i = 0; i < block->data.block.stmts.count; i++){
        lastType = checkStmt(block->data.block.stmts.items[i]);
    }
    exitScope();
    return lastType; // returning the type of the last statement
}

dataType checkStmt(ASTNode* statement){
    // doing a diferent check based on the statement type
    switch(statement->type){
        // if it's a whole block call the checkBlock function
        case nodeBlock:
            return checkBlock(statement);
        case nodeVar: {
            // if it's a variable, save the type
            dataType valueType = checkExpr(statement->data.var.init);
            // if it already exist exit
            if (tableSearch(currentTable, statement->data.var.name)){
                fprintf(stderr, "Error, variable already defined\n");
                exit(4);
            }
            // if the variable has a declared type check if the expression matches the variable type
            if (statement->data.var.hasDeclType){
                dataType declType = statement->data.var.declType;
                if ((declType != valueType) && !(declType == typeDouble && valueType == typeInt)){
                    fprintf(stderr, "Error, declared variable type and actual type don't match\n");
                    exit(6);
                }
            }
            // saving the variable to the current table
            SymbolData* variableData = malloc(sizeof(SymbolData));
            variableData->symbolType = symbolVar;
            if (statement->data.var.hasDeclType){
                variableData->dataType = statement->data.var.declType;
            } else {
                // if no declared type the type is derived from the assigned expression
                variableData->dataType = valueType;
            }
            variableData->varData.isMutable = statement->data.var.isMutable;
            tableInsert(currentTable, statement->data.var.name, variableData);
            // returning typeUnit in case it's only 'x' on the last line for example
            return typeUnit;
        }
        case nodeAssign: {
            tableItem* item = tableSearchScope(currentTable, statement->data.assign.name);
            // if the item being assigned isn't a variable exit
            if (item == NULL || item->data->symbolType != symbolVar){
                fprintf(stderr, "Error, value doesn't exist\n");
                exit(3);
            }
            // if the variable beign assigned can't be changed exit
            if (!item->data->varData.isMutable){
                fprintf(stderr, "Error, a value cannot be modified\n");
                exit(7);
            }
            // check if the variable type and the type being assigned match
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
            // chceking the return type of the if statement
            dataType returnType = checkExpr(statement->data.ifn.cond);
            if (returnType != typeBool){
                fprintf(stderr, "Error, the if condition is not a boolean expression\n");
                exit(6);
            }
            // checking if the then and else blocks have the same return type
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
                    // if the types match then save it
                    statement->exprType = thenType;
                    return thenType;
                    // if one of them is double, save double
                } else if ((thenType == typeInt && elseType == typeDouble) 
                        || (thenType == typeDouble && elseType == typeInt)){
                            statement->exprType = typeDouble;
                            return typeDouble;
                } else {
                    fprintf(stderr, "Error, then branch and else branch return types don't match\n");
                    exit(6);
                }
            }
            if (statement->data.ifn.elseB != NULL){
                if (thenType == elseType){
                    return thenType;
                } else if ((thenType == typeInt && elseType == typeDouble) 
                        || (thenType == typeDouble && elseType == typeInt)){
                    return typeDouble;
                }
            }
            return typeUnit;
        }
        case nodeWhile: {
            dataType condition = checkExpr(statement->data.whilen.cond);
            // if the while condition isn't a bool exit
            if (condition != typeBool){
                fprintf(stderr, "Error, the while condition is not a boolean expression\n");
                exit(6);
            }
            // check the while body
            checkStmt(statement->data.whilen.body);
            return typeUnit;
        }
        case nodeFor: {
            dataType fromType = checkExpr(statement->data.forn.from);
            dataType toType = checkExpr(statement->data.forn.to);
            dataType typeStep = typeUnit;
            // if the step isn't an int exit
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
            // saving the condition variable
            SymbolData* conditionData = malloc(sizeof(SymbolData));
            conditionData->dataType = typeInt;
            conditionData->symbolType = symbolVar;
            conditionData->varData.isMutable = false;
            tableInsert(currentTable, statement->data.forn.var, conditionData);
            // checking all the guards if present
            for (int i = 0; i < statement->data.forn.guards.count; i++){
                dataType guardType = checkExpr(statement->data.forn.guards.items[i]);
                if (guardType != typeBool){
                    fprintf(stderr, "Error, guards must of type boolean\n");
                    exit(6);
                }
            }
            // checking the body
            checkStmt(statement->data.forn.body);
            exitScope();
            return typeUnit;
        }
        case nodeReturn: {
            // if a function doesn't have a declared return type
            if (!currentFunction->data.func.hasRetType){
                fprintf(stderr, "Error, function doesn't have a return type\n");
                exit(6);
            }
            // if the statement doesn't have a return value and the return type of the function ins't unit exit
            if (statement->data.ret.value == NULL){
                if (currentFunction->data.func.retType != typeUnit){
                    fprintf(stderr, "Error, return by itself can only be used in Unit functions\n");
                    exit(6);
                }
            } else {
                // check if the returned value match the function type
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
        // if the node is one of the bellow, call an expression check on it
        case nodeCall: case nodeBinOp: case nodeUnOp:
        case nodeLiteral: case nodeIdent: {
            return checkExpr(statement);
        }
        default:
            break;
    }
    return typeUnit;
}

dataType checkExpr(ASTNode* expr){
    if (expr == NULL) return typeUnit;

    // doing a check based on the expression type
    switch(expr->type){
        // if it's a literal return the type
        case nodeLiteral: {
            return expr->exprType;
        }

        case nodeIdent: {
            // find the identifier, exit if not a variable
            tableItem* item = tableSearchScope(currentTable, expr->data.ident.name);
            if (!item || item->data->symbolType != symbolVar){
                fprintf(stderr, "Error, not a variable\n");
                exit(3);
            }
            // save the identifier data, return the type
            expr->data.ident.sym = item->data;
            expr->exprType = item->data->dataType;
            return expr->exprType;
        }

        case nodeIf: {
            return checkStmt(expr);
        }

        case nodeCall: {
            // find the called function in the table, if not a function exit
            tableItem* item = tableSearch(globalTable, expr->data.call.name);
            if (!item || item->data->symbolType != symbolFunc){
                fprintf(stderr, "Error, not a function\n");
                exit(3);
            }
            if (currentFunction != NULL && !currentFunction->data.func.hasRetType &&
                strcmp(expr->data.call.name, currentFunction->data.func.name) == 0){
                fprintf(stderr, "Error, recursive function must have an explicit return type\n");
                exit(6);
            }
            // if the arguments used in the call don't match exit
            if (expr->data.call.args.count != item->data->funcData.paramCount){
                fprintf(stderr, "Error, wrong number of arguments\n");
                exit(5);
            }
            // control the types of used arguments
            for (int i = 0; i < expr->data.call.args.count; i++){
                dataType expType = item->data->funcData.paramType[i];
                dataType argType = checkExpr(expr->data.call.args.items[i]);
                if ((expType != typeAny) && (expType != argType) &&
                    !(expType == typeDouble && argType == typeInt)){
                        fprintf(stderr, "Error, wrong parameter type\n");
                        exit(5);
                }
            }
            // save the return type and return it
            expr->exprType = item->data->dataType;
            return item->data->dataType;
        }

        case nodeUnOp: {
            // get the operation data
            dataType opType = checkExpr(expr->data.un.operand);
            // if it's '!' the expression it's used on must be a boolean
            if (expr->data.un.op == TOK_NOT){
                if (opType != typeBool){
                    fprintf(stderr, "Error, not cannot be used on non boolean expressions\n");
                    exit(6);
                } else {
                    // if ok return bool
                    expr->exprType = typeBool;
                    return typeBool;
                }
            // if it's a unary +/- the operand has to be an int or double
            } else if (expr->data.un.op == TOK_UNARY_PLUS || expr->data.un.op == TOK_UNARY_MINUS){
                if (opType != typeInt && opType != typeDouble){
                    fprintf(stderr, "Error, unary +/- can only be used on int or double\n");
                    exit(6);
                } else {
                    // return the operand type
                    expr->exprType = opType;
                    return opType;
                }
            }
        }

        case nodeBinOp: {
            // the expression is 'id.method'
            // the methods can only be: toString, toInt, length, floor
            // if a different method is used exit else return the return type of the used method
            if (expr->data.bin.op == TOK_DOT){
                // save the left operand
                dataType leftType = checkExpr(expr->data.bin.left);
                char* method = expr->data.bin.right->data.ident.name;
                // toString can be used on anything
                if (strcmp(method, "toString") == 0){
                    expr->exprType = typeString;
                    return typeString;
                } else if (strcmp(method, "toInt") == 0){
                    // toInt left operand has to be double
                    if (leftType != typeDouble){
                        fprintf(stderr, "Error, wrong operant for function 'toInt'\n");
                        exit(6);
                    } else {
                        // returns Int
                        expr->exprType = typeInt;
                        return typeInt;
                    }
                } else if (strcmp(method, "floor") == 0){
                    // floor left operand has to be double
                    if (leftType != typeDouble){
                        fprintf(stderr, "Error, wrong operand for function 'floor'\n");
                        exit(6);
                    } else {
                        //return double
                        expr->exprType = typeDouble;
                        return typeDouble;
                    }
                } else if (strcmp(method, "length") == 0){
                    // length left operand has to be string
                    if (leftType != typeString){
                        fprintf(stderr, "Error, length can only be used on a string\n");
                        exit(6);
                    } else {
                        // return Int
                        expr->exprType = typeInt;
                        return typeInt;
                    }
                } else {
                    // if none of the allowed methods exit
                    fprintf(stderr, "Error, method doesn't exist\n");
                    exit(6);
                }
            } else {
                // if the operator is a binary or logic operator get the left and right operand
                dataType left = checkExpr(expr->data.bin.left);
                dataType right = checkExpr(expr->data.bin.right);
                // the operator is '+'
                if (expr->data.bin.op == TOK_PLUS){
                    // if left and right is a string return string
                    if (left == typeString && right == typeString) {
                        expr->exprType = typeString;
                        return typeString;
                    // if not strings, left and right have to be int or double
                    } else if ((left == typeInt || left == typeDouble) 
                        && (right == typeInt || right == typeDouble)){
                            if (left == typeInt && right == typeInt){
                                // if both int return int else return double
                                expr->exprType = typeInt;
                                return typeInt;
                            } else {
                                expr->exprType = typeDouble;
                                return typeDouble;
                            }
                    } else {
                        // if not string, int or double exit
                        fprintf(stderr, "Error, wrong operands used in addition\n");
                        exit(6);
                    }
                // the operator is *,/,-
                } else if (expr->data.bin.op == TOK_MINUS 
                    || expr->data.bin.op == TOK_MUL 
                    || expr->data.bin.op == TOK_DIV){
                        // left and right have to be int or double
                        if ((left == typeInt || left == typeDouble) 
                            && (right == typeInt || right == typeDouble)){
                            if (left == typeInt && right == typeInt){
                                // if both int return int else return double
                                expr->exprType = typeInt;
                                return typeInt;
                            } else {
                                expr->exprType = typeDouble;
                                return typeDouble;
                            }
                        } else {
                            // if not int or double exit
                            fprintf(stderr, "Error, must use numbers in multiplication, division or subtraction\n");
                            exit(6);
                        }
                // the operator is a relation operator <,<=,>,>=
                } else if (expr->data.bin.op == TOK_LT 
                    || expr->data.bin.op == TOK_LE
                    || expr->data.bin.op == TOK_GT
                    || expr->data.bin.op == TOK_GE){
                        // if both string return bool
                        if (left == typeString && right == typeString){
                            expr->exprType = typeBool;
                            return typeBool;
                        // if both int or double return bool
                        } else if ((left == typeInt || left == typeDouble)
                            && (right == typeInt || right == typeDouble)){
                                expr->exprType = typeBool;
                                return typeBool;
                        } else {
                            // if none of the above exit
                            fprintf(stderr, "Error, wrong operands in relation operation\n");
                            exit(6);
                        }
                // the operator is equal/not equal ==,!=
                } else if (expr->data.bin.op == TOK_EQ || expr->data.bin.op == TOK_NEQ){
                    // both are int or double return bool
                    if ((left == typeInt || left == typeDouble) 
                        && (right == typeInt || right == typeDouble)){
                            expr->exprType = typeBool;
                            return typeBool;
                    // both are the same return bool
                    } else if (left == right){
                        expr->exprType = typeBool;
                        return typeBool;
                    } else {
                        // none of the above exit
                        fprintf(stderr, "Error, wrong operandss in equality operations\n");
                        exit(6);
                    }
                // the operator is a logic expression and, op &&, ||
                } else if (expr->data.bin.op == TOK_AND || expr->data.bin.op == TOK_OR){
                    // both have to be bool
                    if (left == typeBool && right == typeBool){
                        expr->exprType = typeBool;
                        return typeBool;
                    } else {
                        // if not bool exit
                        fprintf(stderr, "Error, wrong operands in logic operations\n");
                        exit(6);
                    }
                }
            }
        }
        default:
            break;
    }
    // return unit if it's just the identifier as a function return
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