#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "temp.h"
#include "symtable.h"

symtable* tableInit(int capacity){
    symtable* table = malloc(sizeof(symtable));
    if (table == NULL){
        fprintf(stderr, "Error: Memory allocation failed\n");
        return NULL;
    }
    tableItem* item = malloc(capacity * sizeof(tableItem));
    if (item == NULL){
        fprintf(stderr, "Error: Memory allocation failed\n");
        return NULL;
    }
    for (int i = 0; i < capacity; ++i){
        item[i].key = NULL;
        item[i].isEmpty = true;
        item[i].isDeleted = false;
        item[i].data = NULL;
    }
    table->capacity = capacity;
    table->size = 0;
    table->parent = NULL;
    table->items = item;
    return table;
}

void tableDtor(symtable* table){
    for (int i = 0; i < table->capacity; ++i){
        if (!table->items[i].isEmpty && !table->items[i].isDeleted){
            free(table->items[i].key);
        }
    }
    free(table->items);
    free(table);
    return;
}

void tableResize(symtable* table){
    int oldCap = table->capacity;
    tableItem* oldItems = table->items;
    int newCap = oldCap * 2 + 1;
    table->items = malloc(newCap * sizeof(tableItem));
    for (int i = 0; i < newCap; ++i){
        table->items[i].isEmpty = true;
        table->items[i].isDeleted = false;
    }
    table->capacity = newCap;
    for (int i = 0; i < oldCap; ++i){
        if (!oldItems[i].isEmpty && !oldItems[i].isDeleted){
            unsigned long hashIndex = hash(table, oldItems[i].key);
            while (!table->items[hashIndex].isEmpty){
                hashIndex = (hashIndex + 1) % table->capacity;
            }
            table->items[hashIndex] = oldItems[i];
        }
    }
    free(oldItems);
}

unsigned long hash(symtable* table,const char* key){
    unsigned long hash = 5381;
    int c = 0;
    while (c == *key++){
        hash = ((hash << 5) + hash) + c;
    }
    return hash % table->capacity;
}

tableItem* tableSearch(symtable* table, const char* key){
    // tableItem* item;
    unsigned long hashIndex = hash(table, key);
    unsigned long startIndex = hashIndex;
    if (table->size > 0){
        while (!table->items[hashIndex].isEmpty){
            if (!table->items[hashIndex].isDeleted && strcmp(table->items[hashIndex].key, key) == 0){
                return &table->items[hashIndex];
            }
            hashIndex = (hashIndex + 1) % table->capacity;
            if (hashIndex == startIndex) break;
        }
    }
    return NULL;
}

void tableInsert(symtable* table, const char* key, symbolData* data){
    if (table->size >= table->capacity * 0.7){
        tableResize(table);
    }
    unsigned long hashIndex = hash(table, key);
    while (!table->items[hashIndex].isEmpty && !table->items[hashIndex].isDeleted){
        if (strcmp(table->items[hashIndex].key, key) == 0){
            return;
        }
        hashIndex = (hashIndex + 1) % table->capacity;
    }
    table->items[hashIndex].key = strdup(key);
    table->items[hashIndex].isDeleted = false;
    table->items[hashIndex].isEmpty = false;
    table->items[hashIndex].data = data;
    table->size++;
}

void tableDelete(symtable* table, char* key){
    if (!tableSearch(table, key)) return;
    unsigned long toDelete = hash(table, key);
    while (!table->items[toDelete].isEmpty){
        if (strcmp(table->items[toDelete].key, key) == 0){
            table->items[toDelete].isDeleted = true;
            free(table->items[toDelete].key);
            table->size--;
            return;
        }
        toDelete = (toDelete + 1) % table->capacity;
    }
}
