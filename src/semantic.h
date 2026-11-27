/**
 * @file semantic.h
 * @brief Header file for the semantic check implementation
 * @author Kristian Dlhos (xdlhosk00), Monika Kanova (xkanovm00)
 */
#ifndef SEMANTIC_H /**< guard to not include files twice */
#define SEMANTIC_H

#include "parser.h"

/**
 * @brief A symtable used for the global scope
 */
extern Symtable *globalTable;

/**
 * @brief A symtable for the current scope
 */
extern Symtable *currentTable;

/**
 * @brief Pointer to the current function being checked
 */
extern ASTNode *currentFunction;

/**
 * @brief Function used to enter a new block scope
 */
void enterScope();

/**
 * @brief Function used to exit the current block scope
 */
void exitScope();

/**
 * @brief Function to insert the print built-in function
 */
void printFuncInsert();

/**
 * @brief Function to insert the readLine built-in function
 */
void readLineFuncInsert();

/**
 * @brief Function to insert the readInt built-in function
 */
void readIntFuncInsert();

/**
 * @brief Function to insert the readDouble built-in function
 */
void readDoubleFuncInsert();

/**
 * @brief Function to insert the toStr built-in function
 */
void toStrFuncInsert();

/**
 * @brief Function to insert the toInt built-in function
 */
void toIntFuncInsert();

/**
 * @brief Function to insert the strLength built-in function
 */
void strLengthFuncInsert();

/**
 * @brief Function to insert the subStr built-in function
 */
void subStrFuncInsert();

/**
 * @brief Function to insert the ord built-in function
 */
void ordFuncInsert();

/**
 * @brief Function to insert the chr built-in function
 */
void chrFuncInsert();

/**
 * @brief Function to insert the readBoolean built-in function
 */
void readBooleanFuncInsert();

/**
 * @brief Function used to call all the insert functions
 */
void builtInFuncInsert();

/**
 * @brief Function used for the first semantic check
 *
 * @param root Pointer to the ast tree root
 * @param p Pointer to the current parser being used
 */
void firstCheck(ASTNode *root, Parser *p);

/**
 * @brief Function used for the second semantic check
 *
 * @param root Pointer to the ast tree root
 * @param p Pointer to the current parser being used
 */
void secondCheck(ASTNode *root, Parser *p);

/**
 * @brief Function used for the semantic check of a function
 *
 * @param function Pointer to the function node being checked
 */
void checkFunction(ASTNode *function);

/**
 * @brief Function used for the semantic check of a statement block
 *
 * @param block Pointer to the statement block being checked
 */
dataType checkBlock(ASTNode *block);

/**
 * @brief Function used for the semantic check of individual statements
 *
 * @param statement Statement to be checked
 */
dataType checkStmt(ASTNode *statement);

/**
 * @brief Function used for the semantic check of expressions
 *
 * @param expr Expression to be checked
 */
dataType checkExpr(ASTNode *expr);

#endif // SEMANTIC_H