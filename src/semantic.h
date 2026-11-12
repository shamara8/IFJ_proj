#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "parser.h"

void enterScope();

void exitScope();

void printFuncInsert();

void readLineFuncInsert();

void readIntFuncInsert();

void readDoubleFuncInsert();

void toStrFuncInsert();

void toIntFuncInsert();

void strLengthFuncInsert();

void subStrFuncInsert();

void ordFuncInsert();

void chrFuncInsert();

void readBooleanFuncInsert();

void builtInFuncInsert();

void firstCheck(ASTNode* root, Parser* p);

void secondCheck(ASTNode* root, Parser* p);

void checkFunction(ASTNode* function);

dataType checkBlock(ASTNode* block);

dataType checkStmt(ASTNode* statement);

dataType checkExpr();

#endif // SEMANTIC_H