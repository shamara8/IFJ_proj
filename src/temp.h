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
 // TODO 
typedef struct funcData{
        int parCount;
        dataType* paramType;
    } funcData;

/**
 * @brief Data structure for storing symbol data
 */
typedef struct symbolData{
    symbolType symbolType; /**< Symbol type (variable/function)*/
    dataType dataType; /**< Data type of the variable/function*/
    funcData* funcData; // TODO 
} symbolData;