#include <stdbool.h>

/**
 * @brief Data types supported by the compiler
 *
 * Enum used for all the different types of variables
 */
typedef enum{
    typeInt, /**< 32bit whole number (int) */
    typeDouble, /**< 64bit, floating point number (double/float) */
    typeString, /**< String data type*/
    typeBool /**< Boolean (true/false) data type */
} dataType;

/**
 * @brief Enum used to define if the symbol is a variable or a function
 */
typedef enum{
    symbolVar, /**< Variable */
    symbolFunc /**< Function */
} symbolType;

/**
 * @brief Data structure for storing symbol data
 */
typedef struct{
    symbolType symbolType; /**< Symbol type (variable or function)*/
    dataType dataType; /**< Data type of the variable/function*/
} symbolData;

/**
 * @brief Data structure for storing symbol table items
 */
typedef struct{
    char* key; /**< Symbol key (name)*/
    bool isEmpty; /**< True if the symbol is empty, false otherwise*/
    symbolData* data; /**< Pointer to the symbol data*/
} tableItem;

/**
 * @brief Data structure for storing the symbol table
 */
typedef struct{
    tableItem* items; /**< Pointer to the table items*/
    int capacity; /**< Maximum number of items in the table*/
    int size; /**< Current number of items in the table*/
} symtable;