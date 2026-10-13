#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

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
    free(table->items);
    // table = NULL;
    return;
}

void tableResize(symtable* table, int size){
    if (size <= table->capacity) return;
    table->items = realloc(table->items, size);
    table->capacity = size;
}
