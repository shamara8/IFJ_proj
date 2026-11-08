#include "scanner.h"
#include "symtable.h"
#include "stack.h" 

/**
 * @brief Struct for the parser
 */
typedef struct {
    Scanner *scanner; /**< scanner used for the parser */
    Token currentToken; /**< current token */
    Token nextToken; /**< next token */
    bool hasMainFunc; /**< true if the program already has a main func, false otherwise */
} Parser;

symtable* globalTable;

/** **************************
 * Parser main functionality
 ************************** */

/**
 * @brief Inicialize parser and get current and next token
 * 
 * @param p Parser to be inicialized
 * @param scanner Scanner to be used for the parser
 * @param rule Newline rule to be applied when neccessary
 */
void parserInit(Parser *p, Scanner *scanner, nlRule rule);

/**
 * @brief Destructs current token, gets next to current
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be used
 */
void parserAdvance(Parser *p, nlRule rule);

/**
 * @brief Controls token type and returns error
 * 
 * @param p Parser to be used
 * @param expectedType Expected token type
 * @param rule Newline rule to be used
 */
void parserConsume(Parser *p, tokenType expectedType, nlRule rule);

/**
 * @brief Free memory
 * 
 * @param p Parser to be freed
 */
void parserFree(Parser *p);

/**
 * @brief Parse function for the whole program
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be used
 */
void parseProgram(Parser* p, nlRule rule);

/**
 * @brief Parse function for the optional semicolon
 * 
 * @param p Parser to be used
 */
void parseOptSemicolon(Parser* p);

/**
 * @brief Parse function for the global elem list (functions/main function)
 * 
 * @param p Parser to be used
 */
void parseGlobalElementList(Parser* p);

/** ****************
 * Function parsing
 **************** */

/**
 * @brief Parse function for the main function of the parsed program
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be used
 */
void parseMain(Parser* p, nlRule rule);

/**
 * @brief Parse function for the functions of the parsed program
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be used
 */
void parseFunction(Parser* p, nlRule rule);

/**
 * @brief Function for parsing the body of a function
 * 
 * @param p Parser to be used
 */
void parseFunctionBody(Parser* p);

/** *****************
 * Statements
 ***************** */

/**
 * @brief Parsing function for multiple statements
 * 
 * @param p Parser to be used
 */
void parseStarementList(Parser* p);

void parseStatement(Parser* p);

void parseWhile(Parser* p);

void parseWhileBody(Parser* p);

void parseFor(Parser* p);

void parseReturnStatement(Parser* p);

void parseReturnValue(Parser* p);

/** *****************
 * If parsing
 ***************** */

/**
 * @brief Parsing function for if statements
 * 
 * @param p Parser to be used
 */
void parseIf(Parser* p);

/**
 * @brief Parsing function for else statements
 * 
 * @param p Parser to be used
 */
void parseElse(Parser* p);

/**
 * @brief Parsing function for the body of an else statement
 * 
 * @param p Parser to be used
 */
void parseElseBody(Parser* p);

/**
 * @brief Parsing function for expression blocks (in else etc.)
 * 
 * @param p Parser to be used
 */
void parseExpBlock(Parser* p);

/** ****************
 * Variable parsing
 **************** */

void parseVariable(Parser* p);

void parseId(Parser* p);

/** ********************
 * Precedence analysis
 ********************* */

/**
 * @brief Enum used for an index in the precedence table
 */
typedef enum {
    indDot = 0,
    indMulDiv,
    indPlusMinus,
    indRel,
    indEqNoteq,
    indAnd,
    indOr,
    indUnary,
    indLPara,
    indRPara,
    indIdVal,
    indEnd,
    countOfInd
} precedenceTableIndex;

/**
 * @brief Precedence table used for the precedence analysis of expressions
 */
extern const char precedenceTable[countOfInd][countOfInd];

/**
 * @brief Function used to determine if a token is an operator token
 * 
 * @param type Token to be checked
 */
bool isOperator(tokenType type);

/**
 * @brief Function used for teh reduce action in precedence analysis
 * 
 * @param stack Stack to be used in the analysis
 */
void reduceRule(Stack* stack);

/**
 * @brief Fynction used to get the correct index in the precedence table
 * 
 * @param type Token used to determine the correct index
 */
int getPrecedenceIndex(tokenType type);

/**
 * @brief Parsing for expressions using precedence analysis
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be applied
 */
void parseExpression(Parser* p, nlRule rule);
