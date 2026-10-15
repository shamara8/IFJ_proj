// /**
//  * @brief Data types supported by the compiler
//  *
//  * Enum used for all the different types of variables
//  */
// typedef enum dataType{
//     typeInt, /**< 32bit whole number (int) */
//     typeDouble, /**< 64bit, floating point number (double/float) */
//     typeString, /**< String data type*/
//     typeBool, /**< Boolean (true/false) data type */
//     typeUnit // TODO 
// } dataType;

// /**
//  * @brief Enum used to define if the symbol is a variable or a function
//  */
// typedef enum symbolType{
//     symbolVar, /**< Variable */
//     symbolFunc /**< Function */
// } symbolType;

// typedef struct funcData{
//         int parCount;
//         dataType* paramType;
//     } funcData;

// /**
//  * @brief Data structure for storing symbol data
//  */
// typedef struct symbolData{
//     symbolType symbolType; /**< Symbol type (variable/function)*/
//     dataType dataType; /**< Data type of the variable/function*/
//     funcData* funcData; // TODO 
// } symbolData;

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
    struct symtable* parent; // TODO 
} symtable;

/**
 *  TODO: okomentovat funkcie
 */
symtable* tableInit(int capacity);

void tableDtor(symtable* table);

void tableResize(symtable* table);

unsigned long hash(symtable* table,const char* key);

tableItem* tableSearch(symtable* table, const char* key);

void tableInsert(symtable* table, const char* key, symbolData* data);

void tableDelete(symtable* table, char* key);
