/**
 * @file symtable.h
 * @brief Symtable header file
 */
#ifndef SYMTABLE_H
#define SYMTABLE_H
#include <stdbool.h>
/**
 * @brief Data types supported by the compiler
 *
 * Enum used for all the different types of variables
 */
typedef enum dataType {
    typeInt,    /**< 32bit whole number (int) */
    typeDouble, /**< 64bit, floating point number (double/float) */
    typeString, /**< String data type*/
    typeBool,   /**< Boolean (true/false) data type */
    typeUnit,   /**< empty data type */
    typeAny
} dataType;

/**
 * @brief Enum used to define if the symbol is a variable or a function
 */
typedef enum symbolType {
    symbolVar, /**< Variable */
    symbolFunc /**< Function */
} symbolType;

/**
 * @brief Data structure for storing symbol data
 */
typedef struct SymbolData {
    symbolType symbolType; /**< Symbol type (variable/function)*/
    dataType dataType;     /**< Data type of the variable/function*/
    union {
        struct {
            int paramCount;
            dataType *paramType;
            // more later
        } funcData;
        struct {
            bool isMutable;
        } varData;
    };
} SymbolData;

/**
 * @brief Data structure for storing symbol table items
 */
typedef struct tableItem {
    char *key;        /**< Symbol key (name)*/
    bool isEmpty;     /**< True if the symbol is empty, false otherwise*/
    bool isDeleted;   /**< True if the symbol is deleted, false otherwise*/
    SymbolData *data; /**< Pointer to the symbol data*/
} tableItem;

/**
 * @brief Data structure for storing the symbol table
 */
typedef struct symtable {
    tableItem *items;        /**< Pointer to the table items*/
    int capacity;            /**< Maximum number of items in the table*/
    int size;                /**< Current number of items in the table*/
    struct symtable *parent; /**< Pointer to the parent symtable*/
} symtable;

/**
 * @brief Initializes a new symtable
 *
 * @param capacity The capacity of the new symtable
 * @return Pointer to the new symtable
 */
symtable *tableInit(int capacity);

/**
 * @brief Destroys a symtable
 *
 * @param table The symtable to be destroyed
 */
void tableDtor(symtable *table);

/**
 * @brief Resizes a symtable
 *
 * @param table The symtable to be resized
 */
void tableResize(symtable *table);

/**
 * @brief Computes the hash of a key
 *
 * @param table The symtable to be hashed
 * @param key The key to be hashed
 * @return The hash index
 */
unsigned long hash(symtable *table, const char *key);

/**
 * @brief Searches for a key in the symtable
 *
 * @param table The symtable to be searched
 * @param key The key to be searched
 * @return Pointer to the table item if found, NULL otherwise
 */
tableItem *tableSearch(symtable *table, const char *key);

/**
 * @brief Searches for a key in the symtable and its parents
 *
 * @param table The symtable to be searched
 * @param key The key to be searched
 * @return Pointer to the table item if found, NULL otherwise
 */
tableItem *tableSearchScope(symtable *table, const char *key);

/**
 * @brief Inserts a key into the symtable
 *
 * @param table The symtable to be inserted into
 * @param key The key to be inserted
 * @param data The data to be inserted
 */
void tableInsert(symtable *table, const char *key, SymbolData *data);

/**
 * @brief Deletes a key from the symtable
 *
 * @param table The symtable to be deleted from
 * @param key The key to be deleted
 */
void tableDelete(symtable *table, char *key);
#endif // SYMTABLE_H
