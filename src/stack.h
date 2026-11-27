/**
 * @file stack.h
 * @brief Stack header file
 * @author Kristian Dlhos (xdlhosk00)
 */
#ifndef STACK_H
#define STACK_H
/**
 * @file Header file for a stack used in the precedence analysis
 */

#include "ast.h"
#define STACK_MAX_SIZE 1024

/**
 * @brief Enum used to determine the type of item on the stack
 */
typedef enum {
    terminal,    /**< The item ia a terminal */
    nonTerminal, /**< The item is a non terminal */
    shift        /**< The item a is a shift operator ('<') */
} itemType;

/**
 * @brief Struct for the item on the stack
 */
typedef struct StackItem {
    itemType type; /**< The type of item */
    int tokenType; /**< The type of token  */
    ASTNode *node; /**< A generic pointer to the item */
} StackItem;

/**
 * @brief Struct for the stack
 */
typedef struct Stack {
    StackItem items[STACK_MAX_SIZE]; /**< An array of all the items */
    int top;                         /**< Number to define the top, -1 if empty */
    int size;                        /**< Current size of the stack */
} Stack;

/**
 * @brief Ctor for the stack
 *
 * @param stack Stack to inicialized
 * @return Returns the inicialized stack
 */
Stack *stackCtor();

/**
 * @brief Dtor for the stack
 *
 * @param stack Stack to be destroyed
 */
void stackDtor(Stack *stack);

/**
 * @brief Function used to push items on to the stack
 *
 * @param stack Stack to be pushed onto
 * @param item Item to be pushed
 */
void push(Stack *stack, StackItem item);

/**
 * @brief Function used to pop and return item on the top of the stack
 *
 * @param stack Stack to be popped from
 * @return Returns the item on the top of the stack
 */
StackItem pop(Stack *stack);

/**
 * @brief Function used to get the top most terminal on the stack
 *
 * @param stack Stack to get the terminal from
 */
StackItem *getTopTerminal(Stack *stack);

/**
 * @brief Function used to insert the shift operator onto the stack
 *
 * @param stack Stack to be inserted onto
 */
void insertShift(Stack *stack);

#endif // STACK_H
