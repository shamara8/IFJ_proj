#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include "ast.h"

/**
 * @brief Enum used to declare the operand type
 */
typedef enum {
    OP_VAR,         /**< Variable operand */
    OP_INT,         /**< Integer operand */
    OP_FLOAT,       /**< Float operand */
    OP_STRING,      /**< String operand */
    OP_BOOL,        /**< Boolean operand */
    OP_NIL,         /**< Nil operand */
    OP_LABEL,       /**< Label operand (JUMP, CALL...) */
    OP_TYPE,        
    OP_NONE,        /**< No operand */
} OperandType;

/**
 * @brief Enum used to declare the instruction type
 */
typedef enum {
    INST_MOVE, INST_CREATEFRAME, INST_PUSHFRAME, INST_POPFRAME, INST_DEFVAR, INST_CALL, INST_RETURN,
    INST_PUSHS, INST_POPS, INST_CLEARS, 
    INST_ADD, INST_SUB, INST_MUL, INST_DIV, INST_IDIV,
    INST_LT, INST_GT, INST_EQ,
    INST_LTS, INST_GTS, INST_EQS,
    INST_AND, INST_OR, INST_NOT,
    INST_ADDS, INST_ORS, INST_NOTS,
    INST_INT2FLOAT, INST_FLOAT2INT, INST_INT2CHAR, INST_STRI2INT, INST_FLOAT2STR, INST_INT2STR,
    INST_INT2FLOATS, INST_FLOAT2INTS, INST_INT2CHARS, INST_STRI2INTS, INST_FLOAT2STRS, INST_INT2STRS,
    INST_READ, INST_WRITE, INST_CONCAT, INST_STRLEN, INST_GETCHAR, INST_SETCHAR,
    INST_NEWARRAY, INST_ARRAYGET, INST_ARRAYSET,
    INST_TYPE, INST_ISINT,
    INST_TYPES, INST_ISINTS,
    INST_LABEL, INST_JUMP, INST_JUMPIFEQ, INST_JUMPIFNEQ, INST_EXIT,
    INST_JUMPIFEQS, INST_JUMPIFNEQS, 
    INST_BREAK, INST_DPRINT,
} InstructionType;

/**
 * @brief Operand structure that holds data about operand
 */
typedef struct {
    OperandType type;
    union {
        char* name;         /**< Variable name */
        long long intValue; /**< Integer value */
        double floatValue;  /**< Float value */
        char* stringValue;  /**< String value */
        bool boolValue;     /**< Boolean value */
    } value;
} Operand;

/**
 * @brief Instruction structure that holds data about instruction
 */
typedef struct {
    InstructionType type;   /**< Instruction type */
    Operand dst;            /**< Destination operand */
    Operand src1;           /**< Source 1 operand */
    Operand src2;           /**< Source 2 operand */
} Instruction;

/**
 * @brief Codegen structure used as a main data structure for code generation. 
 * It contains an InstructiionList, label count and variable count and a function name
 */
typedef struct {
    InstructionList list;
    int labelCount;
    int varCount;
    char *function;
} Codegen;

/**
 * @brief Data structure containing a list of instructions with count and capacity
 */
typedef struct {
    Instruction* instructions;  /**< Array of all instructions */
    int count;                  /**< Count of instructions */
    int capacity;               /**< Capacity of the instructions array */
} InstructionList;

typedef struct {

} instructionAssign;

/**
 * @brief Initialize an InstructionList structure
 * 
 * @param list Pointer to the InstructionList structure to initialize
 */
void InstructionListInit(InstructionList* list);   

/**
 * @brief Add an instruction to the InstructionList
 * 
 * @param list Pointer to the InstructionList structure
 * @param inst The instruction to add
 */
void InstructionListAdd(InstructionList* list, Instruction inst);

/**
 * @brief Free the memory allocated for the InstructionList
 * 
 * @param list Pointer to the InstructionList structure to free
 */
void InstructionListFree(InstructionList *list);

/**
 * @brief Constructor for the Codegen structure
 */
Codegen *codegenCtor(void);

/**
 * @brief Destructor for the codegen structure
 * 
 * @param codegen Pointer to the Codegen structure that is going to be destroyed
 */
void codegenDtor(Codegen *codegen);

/**
 * @brief Function to append an instruction to the codegen's instruction list
 * 
 * @param codegen Pointer to the Codegen structure
 * @param type Type of the instruction to append
 */
void append(Codegen *codegen, Instruction inst);

/**
 * @brief Function to create an operand of type variable (OP_VAR)
 */
Operand opVar(char *name);

/**
 * @brief Function to create an operand of type integer (OP_INT)
 */
Operand opInt(long long val);

/**
 * @brief Function to create an operand of type float (OP_FLOAT)
 */
Operand opFloat(double val);

/**
 * @brief Function to create an operand of type string (OP_STRING)
 */
Operand opString(char *val);

/**
 * @brief Function to create an operand of type boolean (OP_BOOL)
 */
Operand opBool(bool val);

/**
 * @brief Function to create an operand of type nil (OP_NIL)
 */
Operand opNil(void);

/**
 * @brief Function to create an operand of type label (OP_LABEL)
 */
Operand opLabel(char *name);

/**
 * @brief Function to create an operand of type type (OP_TYPE)
 */
Operand opType(char *typeName);

/**
 * @brief Function to create an operand of type none (OP_NONE)
 */
Operand opNone(void);

/**
 * @brief Function that generates code for a program and fills the InstructionList of the codegen structure
 * 
 * @param codegen Pointer to the codegen structure
 * @param root Pointer to the root of the AST
 */
void genCode(Codegen *codegen, ASTNode *root);

/**
 * @brief Function that generates code for a statement and fills the InstructionList of the codegen structure
 * 
 * @param codegen Pointer to the codegen structure
 * @param node Pointer to the statement node in the AST
 */
void genStatement(Codegen *codegen, ASTNode *node);

/**
 * @brief Function that generates code for an expression and fills the InstructionList of the codegen structure
 * 
 * @param codegen Pointer to the codegen structure
 * @param node Pointer to the expression node in the AST
 * @return Operand as a result of the expression
 */
Operand genExpression(Codegen *codegen, ASTNode *node);

/**
 * @brief Helper function that fills an instruction and appends it to the InstructionList of the codegen structure
 * 
 * @param codegen Pointer to the codegen structure
 * @param type Type of the instruction to fill
 * @param dst Destination operand
 * @param src1 First source operand
 * @param src2 Second source operand
 */
void fillInstruction(Codegen *codegen, InstructionType type, Operand dst, Operand src1, Operand src2);

/**
 * @brief Prints the given operand to the standard output
 * 
 * @param op The operand to print
 */
void printOperand(Operand op);

/**
 * @brief Prints all the instructions in the codegen's instruction list to the standard output
 * 
 * @param codegen Pointer to the codegen structure
 */
void printInstructions(Codegen* codegen);

#endif