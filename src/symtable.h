/**
 * @file symtable.h
 * @brief Header file for symtable functions
 */

#include "temp.h"

/**
 * @brief Data structure for a single item in the symtable
 */
typedef struct tableItem{
    char* key; /**< Symbol key (name)*/
    bool isEmpty; /**< True if the symbol is empty, false otherwise*/
    bool isDeleted; /**< True if the symbol is deleted, false otherwise*/
    symbolData* data; /**< Pointer to the symbol data*/
} tableItem;

/**
 * @brief Data structure for storing the symtable
 */
typedef struct symtable{
    tableItem* items; /**< Pointer to the table items*/
    int capacity; /**< Maximum number of items in the table*/
    int size; /**< Current number of items in the table*/
    struct symtable* parent; /**< Pointer to the parent table to simulate a stack*/
} symtable;

/**
 * @brief Initializes a symtable with a given capacity.
 *
 * @param capacity The initial capacity of the symtable
 * @return Pointer to the initialized symtable
 */
symtable* tableInit(int capacity);

/**
 * @brief Destroys a symtable.
 *
 * @param table Pointer to the symtable to be destroyed
 */
void tableDtor(symtable* table);

/**
 * @brief Resizes a symtable.
 *
 * @param table Pointer to the symtable to be resized
 */
void tableResize(symtable* table);

/**
 * @brief Calculates the hash index for a given key.
 *
 * @param table Pointer to the symtable
 * @param key The key to be hashed
 * @return The hash index
 */
unsigned long hash(symtable* table,const char* key);

/**
 * @brief Searches for a symbol in the symtable.
 *
 * @param table Pointer to the symtable
 * @param key The key to be searched for
 * @return Pointer to the symtable item if found, NULL otherwise
 */
tableItem* tableSearch(symtable* table, const char* key);

/**
 * @brief Inserts a symbol into the symtable.
 *
 * @param table Pointer to the symtable
 * @param key The key to be inserted
 * @param data Pointer to the symbol data
 */
void tableInsert(symtable* table, const char* key, symbolData* data);

/**
 * @brief Deletes a symbol from the symtable.
 *
 * @param table Pointer to the symtable
 * @param key The key to be deleted
 */
void tableDelete(symtable* table, const char* key);
