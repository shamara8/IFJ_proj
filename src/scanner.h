/**
 * @file scanner.h
 * @brief Scanner header file
 */
#ifndef SCANNER_H
#define SCANNER_H

#include <stdbool.h>
// clang-format off
/**
 * @brief Enum used to define the state of the scanner
 */
typedef enum scannerState {
    start,

    waitEq,         /**< After getting "=", waiting for another "=" */
    waitEx,         /**< After getting "!", waiting for "=" */
    waitLess,       /**< After getting "<", waiting for "=" or "-" */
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

    numberLoop,                 /**< After getting a digit or '.',    waiting for digit, '_', '.' or 'e/E' */
    numberLoopAfterUnderscore,  /**< After getting a '_',            waiting for digit, '.', or 'e/E' */
    expStart,                   /**< After getting 'e/E',             waiting for digit or '+', '-' or a digit */
    expSign,                    /**< After getting '+' or '-',        waiting for digit */
    expLoop,                    /**< After getting 'e/E' and a digit, waiting for digit or '_' */
    expLoopAfterUnderscore,     /**< After getting 'e/E' and a '_',   waiting for digit */

    zeroWait,           /**< After getting '0', waiting for '.' or 'e/E' */

    idLoop,             /**< After getting a letter or '_', waiting for a letter, digit or '_' */

    waitIndent      /**< After getting a newline, waiting for indentation or dedentation */

} scannerState;

/**
 * @brief Enum used to define token types
 */
typedef enum tokenType {
    TOK_EOF,    /**< End of file */
    TOK_ERR,    /**< Error token */
    TOK_IGNORE, /**< Dummy token for parser */

    // keyword definitions
    TOK_KW_DEF, TOK_KW_DO, TOK_KW_DOUBLE, TOK_KW_ELSE, 
    TOK_KW_IF, TOK_KW_IMPORT, TOK_KW_INT, TOK_KW_RETURN,
    TOK_KW_STRING, TOK_KW_THEN, TOK_KW_UNIT, TOK_KW_VAL,
    TOK_KW_VAR, TOK_KW_WHILE, TOK_KW_BOOL, 
    TOK_KW_NOT, TOK_KW_AND, TOK_KW_OR,
    TOK_KW_FOR, TOK_KW_TO, TOK_KW_UNTIL, TOK_KW_BY,
    TOK_KW_TRUE, TOK_KW_FALSE, TOK_KW_MAIN, TOK_KW_IFJ26,

    // data types
    TOK_STRING, TOK_INT, TOK_DOUBLE,
    TOK_ID,

    // operators and symbols
    TOK_EQ, TOK_NEQ, TOK_LT, TOK_GT, TOK_LE, TOK_GE,
    TOK_PLUS, TOK_UNARY_PLUS, TOK_MINUS, TOK_UNARY_MINUS,
    TOK_MUL, TOK_DIV,TOK_POW, TOK_POUND,
    TOK_ASSIGN, TOK_NOT, TOK_AND, TOK_OR,
    TOK_AT, TOK_COLON, TOK_SEMICOLON, TOK_PERCENT,
    TOK_COMMA, TOK_DOT,
    TOK_FOR_ASSIGN,

    TOK_L_PARENTHESES, TOK_R_PARENTHESES,   /**< Left and right parentheses () */
    TOK_L_BRACKET, TOK_R_BRACKET,           /**< Left and right brackets [] */
    TOK_L_BRACES, TOK_R_BRACES,             /**< Left and right braces {} */

    TOK_INDENT, TOK_DEDENT, TOK_NEWLINE,    /**< Indentation tokens */

    TOK_START, TOK_END, TOK_E,      /**< Special tokens for the parser */

} tokenType;

/**
 * @brief Enum used to define newline rules
 */
typedef enum nlrule{
    NL_REQUIRED,    /**< Newline is required by parser */
    NL_OPTIONAL,    /**< Newline is optional (but allowed) by parser */
    NL_FORBIDDEN,   /**< Newline is forbidden by parser */
} nlRule;

/**
 * @brief Data structure for tracking current position in the input file
 */
typedef struct{
    int line, col;
} CurPos;

/**
 * @brief Data structure for tracking indentation levels
 */
typedef struct{
    int current[128]; /**< Stack keeping current indentation level */
    int currentCount; /**< Current count of indentation levels */
    int lineStartCount; /**< Number of whitespaces at the beginning of the line */
    bool lineStart; /**< Flag indicating if the scanner is at the beginning of a line */
    int pendingDedents; /**< Number of pending dedent tokens to be returned */
} Indent;

/**
 * @brief Data structure for storing temporary token data
 */
typedef struct{
    char* val; /**< Temporary token for processing */
    int count; /**< Number of characters in the temporary token */
    int maxCount; /**< Number of characters in the current token */
}TempToken;

/**
 * @brief Data structure for storing scanner data
 */
typedef struct{
    scannerState state;

    char* in;  /**< Input string */
    int inPos; /**< Current position in the input string */
    char cur;  /**< Current character being processed */
    char next;  /**< Current unprocessed character */
    bool advance; /**< Flag indicating if the scanner should advance to the next character */

    CurPos curPos; /**< Current position in the input string */
    CurPos tokenPos; /**< Position of the current token */

    TempToken tempToken; /**< Temporary token for processing */

    Indent indent; /**< Indentation tracking */
    int parenDepth; /**< Depth of parentheses, brackets and braces */
    
    int commentDepth; /**< Depth of nested block comments */
    bool commentNewline; /**< Flag indicating if a newline was encountered inside a comment */
    
    int doubleLength; /**< Length of the double (-1 if not a double, 0 if '.' accepted but no number after it, > 0 if a number follows the decimal point) */

} Scanner;



/**
 * @brief Data structure for storing token data
 */
typedef struct{
    tokenType type;

    CurPos pos; /**< Line and column of the token */

    union {
        char* str;
        int numI;
        double numD;
    } value; /**< Token value */

} Token;

/**
 * @brief Data structure for assigning token types to keywords and symbols
 */
typedef struct tokenAssign{
    char* name;
    tokenType type;
} TokenAssign;


/**
 * @brief Array of keywords and their corresponding token types
 */
static const TokenAssign keywords[] = {
    {"def", TOK_KW_DEF},
    {"do", TOK_KW_DO},
    {"Double", TOK_KW_DOUBLE},
    {"else", TOK_KW_ELSE},
    {"if", TOK_KW_IF},
    {"import", TOK_KW_IMPORT},
    {"Int", TOK_KW_INT},
    {"return", TOK_KW_RETURN},
    {"String", TOK_KW_STRING},
    {"then", TOK_KW_THEN},
    {"Unit", TOK_KW_UNIT},
    {"val", TOK_KW_VAL},
    {"var", TOK_KW_VAR},
    {"while", TOK_KW_WHILE},
    {"Boolean", TOK_KW_BOOL},
    {"not", TOK_KW_NOT},
    {"and", TOK_KW_AND},
    {"or", TOK_KW_OR},
    {"for", TOK_KW_FOR},
    {"to", TOK_KW_TO},
    {"until", TOK_KW_UNTIL},
    {"by", TOK_KW_BY},
    {"true", TOK_KW_TRUE},
    {"false", TOK_KW_FALSE},
    {"@main", TOK_KW_MAIN},
    {"ifj26.*", TOK_KW_IFJ26},
};

/**
 * @brief Array of symbols and their corresponding token types
 */
static const TokenAssign symbols[] = {
    {"==", TOK_EQ},
    {"!=", TOK_NEQ},
    {"<", TOK_LT},
    {">", TOK_GT},
    {"<=", TOK_LE},
    {">=", TOK_GE},
    {"+", TOK_PLUS},
    {"-", TOK_MINUS},
    {"*", TOK_MUL},
    {"/", TOK_DIV},
    {"=", TOK_ASSIGN},
    {"&&", TOK_AND},
    {"||", TOK_OR},
    {"!", TOK_NOT},
    {"^", TOK_POW},
    {"#", TOK_POUND},
    {"@", TOK_AT},
    {":", TOK_COLON},
    {";", TOK_SEMICOLON},
    {"%", TOK_PERCENT},
    {",", TOK_COMMA},
    {".", TOK_DOT},
    {"<-", TOK_FOR_ASSIGN},

    {"(", TOK_L_PARENTHESES}, {")", TOK_R_PARENTHESES},
    {"[", TOK_L_BRACKET},     {"]", TOK_R_BRACKET},
    {"{", TOK_L_BRACES},      {"}", TOK_R_BRACES}
};
// clang-format on

/**
 * @brief Constructor for the Scanner struct
 * @param in The input string to scan
 * @return A pointer to the initialized Scanner struct
 */
Scanner *scannerCtor(char *in);

/**
 * @brief Destructor for the Scanner struct
 * @param scanner The Scanner struct to destroy
 */
void scannerDtor(Scanner *scanner);

/**
 * @brief Destructor for the Token struct
 * @param token The Token struct to destroy
 */
void tokenDtor(Token *token);

/**
 * @brief Processes the current token and returns a Token data structure
 * @param scanner Pointer to the scanner data structure
 * @param type Type of the token to be processed
 * @return Token data structure
 * @warning !!!DANGER!!!: If the token is a string or identifier, this function creates a copy of the temporary token, therefore new allocated memory is created. This memory must be freed after use to avoid memory leaks.
 */
Token processToken(Scanner *scanner, tokenType type, nlRule rule);

/**
 * @brief Returns the token type of the given symbol
 * @param token Symbol to be checked
 * @return Token type of the symbol
 */
tokenType getSymbolTokenType(char *token);

/**
 * @brief Returns the token type of the given identifier or keyword
 * @param token Identifier or keyword to be checked
 * @return Token type of the identifier or keyword
 */
tokenType getIdTokenType(char *token);

/**
 * @brief Checks if the given identifier or keyword is valid (is not just underscores)
 * @param token Identifier or keyword to be checked
 * @param len Length of the token
 * @return true if the token is valid, false otherwise
 */
bool checkIdUnderscore(char *token, int len);

/**
 * @brief Checks if the next character is part of a comment
 * @param scanner Pointer to the scanner data structure
 * @return true if the next character is part of a comment, false otherwise
 */
bool commentNext(Scanner *scanner);

/**
 * @brief Returns the next character from the input string and updates the scanner state
 * @param scanner Pointer to the scanner data structure
 * @return Next character from the input string
 */
char getNextChar(Scanner *scanner);

/**
 * @brief Adds the current character to the temporary token
 * @param scanner Pointer to the scanner data structure
 * @param cur Current character to be added
 */
void addCurToTempToken(Scanner *scanner);

/**
 * @brief Processes a number token (integer or double) and returns a Token data structure
 * @param scanner Pointer to the scanner data structure
 * @param rule Newline rule to be applied
 * @return Token data structure of the number token, or an error token if the number is invalid(e.g., no digits after a decimal point)
 */
Token processNumToken(Scanner *scanner, nlRule rule);

/**
 * @brief Main scanner function, processes the next token from the input
 * @param scanner Pointer to the scanner data structure
 * @param rule Newline rule to be applied
 * @return Token data structure of the next token
 * @warning Do not forget to call tokenDtor on the returned token
 */
Token getNext(Scanner *scanner, nlRule rule);
#endif // SCANNER_H
