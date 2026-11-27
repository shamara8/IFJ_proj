/**
 * @file symtable.c
 * @brief Implementation of Symtable functions
 * @author Kristian Dlhos (xdlhosk00), Monika Kanova (xkanovm00)
 */
#include "symtable.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Symtable *tableInit(int capacity) {
    Symtable *table = malloc(sizeof(Symtable));
    if (table == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(99);
    }
    TableItem *item = malloc(capacity * sizeof(TableItem));
    if (item == NULL) {
        free(table);
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(99);
    }
    /** Setting every item in the array of items to base values */
    for (int i = 0; i < capacity; ++i) {
        item[i].key = NULL;
        item[i].isEmpty = true;
        item[i].isDeleted = false;
        item[i].data = NULL;
    }
    /** Setting the symtable itself to base values */
    table->capacity = capacity;
    table->size = 0;
    table->parent = NULL;
    table->items = item;
    return table;
}

void tableDtor(Symtable *table) {
    if (table == NULL)
        return;
    for (int i = 0; i < table->capacity; ++i) {
        /** check to see if the item isnt empty and isnt deleted */
        if (!table->items[i].isEmpty && !table->items[i].isDeleted) {
            free(table->items[i].key);
            // freeing the symbol data if it exists
            if (table->items[i].data != NULL) {
                // freeing parameters for a function if they exist
                if (table->items[i].data->symbolType == symbolFunc &&
                    table->items[i].data->funcData.paramType != NULL) {
                    free(table->items[i].data->funcData.paramType);
                }
                free(table->items[i].data);
            }
        }
    }
    free(table->items);
    free(table);
}

void tableResize(Symtable *table) {
    /** saving the old capacity and items array */
    int oldCap = table->capacity;
    TableItem *oldItems = table->items;
    /** increasing capacity */
    int newCap = oldCap * 2 + 1;
    table->items = malloc(newCap * sizeof(TableItem));
    /** setting every space to empty */
    for (int i = 0; i < newCap; ++i) {
        table->items[i].isEmpty = true;
        table->items[i].isDeleted = false;
    }
    /** assigning the new capacity */
    table->capacity = newCap;
    for (int i = 0; i < oldCap; ++i) {
        /** reshashing items that were in the old array */
        if (!oldItems[i].isEmpty && !oldItems[i].isDeleted) {
            unsigned long hashIndex = hash(table, oldItems[i].key);
            while (!table->items[hashIndex].isEmpty) {
                hashIndex = (hashIndex + 1) % table->capacity;
            }
            table->items[hashIndex] = oldItems[i];
        }
    }
    free(oldItems);
}

/** using the DJB map/hash function from the lecture */
unsigned long hash(Symtable *table, const char *key) {
    unsigned long hash = 5381;
    int c = 0;
    while ((c = (unsigned char)*key++) != '\0') {
        hash = ((hash << 5) + hash) + c;
    }
    /** setting the index in the table capacity */
    return hash % table->capacity;
}

TableItem *tableSearch(Symtable *table, const char *key) {
    unsigned long hashIndex = hash(table, key);
    unsigned long startIndex = hashIndex;
    if (table->size > 0) {
        /** looping until the first empty space */
        while (!table->items[hashIndex].isEmpty) {
            /** if the item isnt deleted and it matches returns the whole item with all of its data */
            if (!table->items[hashIndex].isDeleted && strcmp(table->items[hashIndex].key, key) == 0) {
                return &table->items[hashIndex];
            }
            hashIndex = (hashIndex + 1) % table->capacity;
            /** if it loops back to the starting index the item wasnt found */
            if (hashIndex == startIndex)
                break;
        }
    }
    return NULL;
}

TableItem *tableSearchScope(Symtable *table, const char *key) {
    if (table == NULL || key == NULL)
        return NULL;
    TableItem *item = tableSearch(table, key);
    if (item != NULL)
        return item;
    if (table->parent != NULL) {
        return tableSearchScope(table->parent, key);
    }
    return NULL;
}

void tableInsert(Symtable *table, const char *key, SymbolData *data) {
    /** if the key is already anywhere in the table nothing happens */
    if (tableSearch(table, key) != NULL) {
        return;
    }
    if (table->size >= table->capacity * 0.7) {
        tableResize(table);
    }
    /** trying to find an empty space */
    unsigned long hashIndex = hash(table, key);
    while (!table->items[hashIndex].isEmpty && !table->items[hashIndex].isDeleted) {
        hashIndex = (hashIndex + 1) % table->capacity;
    }
    /** duplicating the data from the inserted item to the table and increassing table size */
    table->items[hashIndex].key = strdup(key);
    table->items[hashIndex].isDeleted = false;
    table->items[hashIndex].isEmpty = false;
    table->items[hashIndex].data = data;
    table->size++;
}

void tableDelete(Symtable *table, char *key) {
    /** if the item exists */
    TableItem *item = tableSearch(table, key);
    if (item != NULL) {
        free(item->key);
        item->isDeleted = true;
        item->key = NULL;
        table->size--;
    }
    return;
}
