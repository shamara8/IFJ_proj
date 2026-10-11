#include <stdbool.h>

/**
 * @brief Data types supported by the compiler
 *
 * Enum used for all the different types of variables
 */
typedef enum dataType{
    typeInt, /**< 32bit whole number (int) */
    typeDouble, /**< 64bit, floating point number (double/float) */
    typeString, /**< String data type*/
    typeBool, /**< Boolean (true/false) data type */
    typeUnit // TODO 
} dataType;

/**
 * @brief Enum used to define if the symbol is a variable or a function
 */
typedef enum symbolType{
    symbolVar, /**< Variable */
    symbolFunc /**< Function */
} symbolType;

/**
 * @brief Data structure for storing symbol data
 */
typedef struct symbolData{
    symbolType symbolType; /**< Symbol type (variable/function)*/
    dataType dataType; /**< Data type of the variable/function*/

    union{ // TODO: okomentovat 
        struct{
            int parCount;
            dataType* paramType;
        } funcData;
    } specifiedData;
} symbolData;

/**
 * @brief Data structure for storing symbol table items
 */
typedef struct tableItem{
    char* key; /**< Symbol key (name)*/
    bool isEmpty; /**< True if the symbol is empty, false otherwise*/
    bool isDeleted; // TODO 
    symbolData* data; /**< Pointer to the symbol data*/
} tableItem;

/**
 * @brief Data structure for storing the symbol table
 */
typedef struct symtable{
    tableItem* items; /**< Pointer to the table items*/
    int capacity; /**< Maximum number of items in the table*/
    int size; /**< Current number of items in the table*/
    symtable* parent; // TODO 
} symtable;

/**
 *  TODO: okomentovat funkcie
 */
symtable* tableInnit(int capacity);

void tableDtor(symtable* table);

unsigned long hash(symtable* table, char* key);

tableItem* hashSearch(symtable* table, const char* key);

void hashInsert(symtable* table, const char* key);

void hashDelete(symtable* table, char* key);