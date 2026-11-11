#ifndef PARSER_H
#define PARSER_H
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
    bool hasProlog;
    bool hasMainFunc; /**< true if the program already has a main func, false otherwise */
} Parser;

/**
 * @brief Global symtable
 */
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
void parseProgram(Parser* p);

/**
 * @brief Parse function for the optional semicolon
 * 
 * @param p Parser to be used
 */
void parseOptSemicolon(Parser* p);

/**
 * @brief Function to determine if current token is a newline
 * 
 * @param p Parser to be used
 */
void isNewline(Parser* p);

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
void parseMain(Parser* p);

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

/**
 * @brief Parsing for the retun type of a function
 * 
 * @param p Parser to be used
 */
void parseFunctionReturnType(Parser* p);

/**
 * @brief Parsing for the function parameters
 * 
 * @param p Parser to be used
 */
void parseParamList(Parser* p);

/**
 * @brief Parsing for the next function parameter if it exists
 * 
 * @param p Parser to be used
 */
void parseParamNext(Parser* p);

/** *****************
 * Statements
 ***************** */

/**
 * @brief Parsing function for multiple statements
 * 
 * @param p Parser to be used
 */
void parseStatementList(Parser* p);

/**
 * @brief Parsing function for the individual statements
 * 
 * @param p Parser to be used
 */
void parseStatement(Parser* p);

/**
 * @brief Parsing for while loops
 * 
 * @param p Parser to be used
 */
void parseWhile(Parser* p);

/**
 * @brief Parsing for the body of a while loop
 * 
 * @param p Parser to be used
 */
void parseWhileBody(Parser* p);

/**
 * @brief Parsing for for loops
 * 
 * @param p Parser to be used
 */
void parseFor(Parser* p);

/**
 * @brief Parsing for the different for loop condition types
 * 
 * @param p Parser to be used
 */
void parseForControl(Parser* p);

/**
 * @brief Parsing for the specific for loop condition
 * 
 * @param p Parser to be used
 */
void parseGenerator(Parser* p);

/**
 * @brief Parsing for the range operator (to / until)
 * 
 * @param p Parser to be used
 */
void parseRangeOp(Parser* p);

/**
 * @brief Parsing fo the optional by condition
 * 
 * @param p Parser to be used
 */
void parseOptBy(Parser* p);

/**
 * @brief Parsing for the for loop guards
 * 
 * @param p Parser to be used 
 * 
 * Guards are separate if statements that further limit the condition
 */
void parseGuards(Parser* p);

/**
 * @brief Parsing for the for loop body
 * 
 * @param p Parser to be used
 */
void parseForBody(Parser* p);

/**
 * @brief Parsing for the return statement
 * 
 * @param p Parser to be used
 */
void parseReturnStatement(Parser* p);

/**
 * @brief Parsing for the return value of a function
 * 
 * @param p Parser to be used 
 * 
 * Either return value is used, if no return the last line / statement of a function is the return value
 */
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

/**
 * @brief Parsing for the variables
 * 
 * @param p Parser to be used
 */
void parseVariable(Parser* p);

/**
 * @brief Parsing for the variable tail
 * 
 * @param p Parser to be used
 * 
 * The variable can be assigned a type or a value right away
 */
void parseVarTail(Parser* p);

/**
 * @brief Parsing for the value type if type is present
 * 
 * @param p Parser to be used
 * 
 * The value type is optional except when defining functions
 */
void parseValueType(Parser* p);

/**
 * @brief Parsing for the different value types
 * 
 * @param p Parser to be used
 * 
 * The value types: Int, Double, String, Boolean, Unit
 */
void parseType(Parser* p);

/**
 * @brief Parsing for the variable value
 * 
 * @param p Parser to be used
 * 
 * The variable value can either be set as an expression or as an if statement
 */
void parseVarValue(Parser* p);

/**
 * @brief Parsing for the if statement as a variable value
 * 
 * @param p Parser to be used
 */
void parseIfControlExt(Parser* p);

/**
 * @brief Parsing for the identificators
 * 
 * @param p Parser to be used
 */
void parseId(Parser* p);

/**
 * @brief Parsing for the identificator tail
 * 
 * @param p Parser to be used
 * 
 * The id can either be a function or a variable
 */
void parseIdTail(Parser* p);

/**
 * @brief Parsing for the arguments of a called function
 * 
 * @param p Parser to be used
 */
void parseArguments(Parser* p);

/**
 * @brief Parsing for the next argument of a called function if needed
 * 
 * @param p Parser to be used
 */
void parseNextArgument(Parser* p);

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

#endif // PARSER_H
