/**
 * @file optimizer.h
 * @brief Optimization header file
 * @author Kristian Dlhos (xdlhosk00)
 */
#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "codegen.h"

/**
 * @brief Optimizes the code by removing unnecessary instructions and simplifying the instruction list.
 * @param codegen Pointer to the codegen structure containing the instruction list to be optimized
 */
void optimize(Codegen *codegen);

#endif // OPTIMIZER_H