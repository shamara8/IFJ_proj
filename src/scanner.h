#include "temp.h"


/**
 * @brief Enum used to define the state of the scanner
 */
typedef enum scannerState {
    start,

    waitEq,         /**< After getting "=", waiting for another "=" */
    waitEx,         /**< After getting "!", waiting for "=" */
    waitLT,         /**< After getting "<", waiting for "=" */
    waitGT,         /**< After getting ">", waiting for "=" */

    stringWait,             /**< After getting '"', waiting for string or another '"' */
    stringLoop,             /**< After getting string, waiting for string or another '"' */
    stringLoopMultiline,    /**< After getting string, waiting for string or another '"""' */
    stringEscSeq,           /**< After getting '\', waiting for escape sequence */

    commentWait,                /**< After getting '/',  waiting for '/' or '*' */
    commentLoop,                /**< After getting '//', waiting for comment or newline */
    commentBlockLoop,           /**< After getting '/'and'*', waiting for comment or '*'and'/', supports nested comments */
    commentBlockWaitAsterisk,   /**< After getting '*',  waiting for '/' */
    commentBlockWaitSlash,      /**< After getting '/',  waiting for '*' */

    integerLoop,        /**< After getting a digit,           waiting for digit, '_', '.' or 'e/E' */
    doubleLoop,         /**< After getting '.', waiting for digit, '_' or 'e/E' */
    expStart,           /**< After getting 'e/E',             waiting for digit or '+', '-' or a digit */
    expSign,            /**< After getting '+' or '-',        waiting for digit */
    expLoop,            /**< After getting 'e/E' and a digit, waiting for digit or '_' */
    
    zeroWait,           /**< After getting '0', waiting for '.' or 'e/E' */

    idLoop              /**< After getting a letter or '_', waiting for a letter, digit or '_' */

} scannerState;

/**
 * @brief Enum used to define token types
 */
typedef enum tokenType {
    TOK_EOF,
    TOK_ERR,

    // keyword definitions
    TOK_KW_DEF, TOK_KW_DO, TOK_KW_DOUBLE, TOK_KW_ELSE, 
    TOK_KW_IF, TOK_KW_IMPORT, TOK_KW_INT, TOK_KW_RETURN,
    TOK_KW_STRING, TOK_KW_THEN, TOK_KW_UNIT, TOK_KW_VAL,
    TOK_KW_VAR, TOK_KW_WHILE, TOK_KW_BOOL, TOK_KW_FOR,
    
    // data types
    TOK_STRING,
    TOK_INT,
    TOK_DOUBLE,

    // operators and symbols
    TOK_EQ, TOK_NEQ, TOK_LT, TOK_GT, TOK_LE, TOK_GE,
    TOK_PLUS, TOK_MINUS, TOK_MUL, TOK_DIV,
    TOK_ASSIGN, TOK_AMPERSAND, TOK_POW, TOK_POUND,
    TOK_AT, TOK_COLON, TOK_SEMICOLON, TOK_PERCENT,

    TOK_L_PARENTHESES, TOK_R_PARENTHESES,   /**< Left and right parentheses () */
    TOK_L_BRACKET, TOK_R_BRACKET,           /**< Left and right brackets [] */
    TOK_L_BRACES, TOK_R_BRACES              /**< Left and right braces {} */

} tokenType;

/**
 * @brief Data structure for storing current position in the input string
 */
typedef struct curPos{
    int line, col;
} curPos;

/**
 * @brief Data structure for storing scanner data
 */
typedef struct Scanner{
    scannerState state;

    char* in;  /**< Input string */
    int inPos; /**< Current position in the input string */
    char next;  /**< Current unprocessed character */

    curPos pos; /**< Current position in the input string */

    char* tempToken; /**< Temporary token for processing */
    int tempTokenCount; /**< Number of characters in the temporary token */
    int tokenMaxCount; /**< Number of characters in the current token */

} Scanner;

/**
 * @brief Data structure for storing token data
 */
typedef struct Token{
    tokenType type;

    curPos pos; /**< Line and column of the token */

    union {
        char* str;
        int numI;
        double numD;
    } value; /**< Token value */

} Token;

/**
 * @brief Constructor for the Scanner struct
 * @param in The input string to scan
 * @return A pointer to the initialized Scanner struct
 */
Scanner* scannerCtor(char* in);

/**
 * @brief Destructor for the Scanner struct
 * @param scanner The Scanner struct to destroy
 */
void scannerDtor(Scanner* scanner);
