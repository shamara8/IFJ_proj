/**
 * @file stack.c
 * @brief Stack implementation
 * @author Kristian Dlhos (xdlhosk00)
 */
#include "stack.h"
#include <stdio.h>
#include <stdlib.h>

Stack *stackCtor() {
    Stack *stack = malloc(sizeof(Stack));
    // check for the allocation
    if (stack == NULL) {
        fprintf(stderr, "Error while allocating stack memory\n");
        exit(99);
    }
    // setting the base values
    stack->top = -1;
    stack->size = 0;
    return stack;
}

void stackDtor(Stack *stack) {
    if (stack != NULL) {
        free(stack);
    }
}

void push(Stack *stack, StackItem item) {
    // check if the stack isn't full
    if (stack->size == STACK_MAX_SIZE) {
        fprintf(stderr, "Error, stack full\n");
        exit(99);
    }
    stack->top++;
    stack->size++;
    stack->items[stack->top] = item;
}

StackItem pop(Stack *stack) {
    // check if there is something on the stack
    if (stack->top < 0) {
        fprintf(stderr, "Error, stack empty nothing to pop\n");
        exit(99);
    }
    StackItem tmp = stack->items[stack->top];
    stack->top--;
    stack->size--;
    return tmp;
}

StackItem *getTopTerminal(Stack *stack) {
    if (stack->top < 0)
        return NULL;
    // if the item on the top of the stack is a non terminal (E) the terminal is right after
    if (stack->items[stack->top].type == nonTerminal) {
        if (stack->top - 1 < 0) {
            return NULL;
        }
        return &(stack->items[stack->top - 1]);
    }
    // if the top isn't a non terminal then the top is a terminal
    return &(stack->items[stack->top]);
}

void insertShift(Stack *stack) {
    if (stack->size == STACK_MAX_SIZE) {
        fprintf(stderr, "Error, stack full\n");
        exit(99);
    }
    StackItem tmp = {shift, 0, NULL};
    // if the item on the top is a non terminal it inserts before it
    if (stack->top >= 0 && stack->items[stack->top].type == nonTerminal) {
        stack->items[stack->top + 1] = stack->items[stack->top];
        stack->items[stack->top] = tmp;
        stack->top++;
        stack->size++;
    } else {
        // else it inserts on the top
        push(stack, tmp);
    }
}
