/**
 * @file parser.h
 * @brief Parser header file
 * @author Kristian Dlhos (xdlhosk00), Monika Kanova (xkanovm00)
 */
#ifndef PARSER_H
#define PARSER_H
#include "ast.h"
#include "scanner.h"
#include "stack.h"
#include "symtable.h"

/**
 * @brief Struct for the parser
 */
typedef struct {
    Scanner *scanner;   /**< scanner used for the parser */
    Token currentToken; /**< current token */
    Token nextToken;    /**< next token */
    bool hasProlog;     /**< true if the program already has a prolog, false otherwise */
    bool hasMainFunc;   /**< true if the program already has a main func, false otherwise */
    ASTNode* root;
    Stack* activeStack;
} Parser;

/**
 * @brief Boolean to check if the file starts at an indent
 */
extern bool fileIndented;

/**
 * @brief Temprorary token used to check is nextToken in parser is empty or not
 */
extern Token tokIgnore;


// Parser main functionality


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
 * @return Returns a program root node
 */
ASTNode *parseProgram(Parser *p);

/**
 * @brief Parse function for the optional semicolon
 *
 * @param p Parser to be used
 */
void parseOptSemicolon(Parser *p);

/**
 * @brief Function to determine if current token is a newline
 *
 * @param p Parser to be used
 */
void isNewline(Parser *p);

/**
 * @brief Parse function for the global elem list (functions/main function)
 *
 * @param p Parser to be used
 * @param programNode Node of the main program
 */
void parseGlobalElementList(Parser *p, ASTNode *programNode);


// Function parsing


/**
 * @brief Parse function for the main function of the parsed program
 *
 * @param p Parser to be used
 * @param rule Newline rule to be used
 * @return Returns a main function node
 */
ASTNode *parseMain(Parser *p);

/**
 * @brief Parse function for the functions of the parsed program
 *
 * @param p Parser to be used
 * @param rule Newline rule to be used
 * @return Returns a function node
 */
ASTNode *parseFunction(Parser *p, nlRule rule);

/**
 * @brief Function for parsing the body of a function
 *
 * @param p Parser to be used
 * @return Returns a function body node
 */
ASTNode *parseFunctionBody(Parser *p);

/**
 * @brief Parsing for the retun type of a function
 *
 * @param p Parser to be used
 * @return Returns the return type of the function
 */
dataType parseFunctionReturnType(Parser *p);

/**
 * @brief Parsing for the function parameters
 *
 * @param p Parser to be used
 * @param funcNode Node of the function
 */
void parseParamList(Parser *p, ASTNode *funcNode);

/**
 * @brief Parsing for the next function parameter if it exists
 *
 * @param p Parser to be used
 * @param funcNode Node of the function
 */
void parseParamNext(Parser *p, ASTNode *funcNode);


// Statements


/**
 * @brief Parsing function for multiple statements
 *
 * @param p Parser to be used
 * @return Returns a statement list node
 */
ASTNode *parseStatementList(Parser *p);

/**
 * @brief Parsing function for the individual statements
 *
 * @param p Parser to be used
 * @return Returns a statement node
 */
ASTNode *parseStatement(Parser *p);

/** ****************
 * While loops
 **************** */
/**
 * @brief Parsing for while loops
 *
 * @param p Parser to be used
 * @return Returns a while loop node
 */
ASTNode *parseWhile(Parser *p);

/**
 * @brief Parsing for the body of a while loop
 *
 * @param p Parser to be used
 * @return Returns a while loop body node
 */
ASTNode *parseWhileBody(Parser *p);


// For loops


/**
 * @brief Parsing for for loops
 *
 * @param p Parser to be used
 * @return Returns a for loop node
 */
ASTNode *parseFor(Parser *p);

/**
 * @brief Parsing for the different for loop condition types
 *
 * @param p Parser to be used
 * @param n Node of the for loop
 * @return Returns a for loop control node
 */
void parseForControl(Parser *p, ASTNode *n);

/**
 * @brief Parsing for the specific for loop condition
 *
 * @param p Parser to be used
 * @param n Node of the for loop
 */
void parseGenerator(Parser *p, ASTNode *n);

/**
 * @brief Parsing for the range operator (to / until)
 *
 * @param p Parser to be used
 * @param n Node of the for loop
 */
void parseRangeOp(Parser *p, ASTNode *n);

/**
 * @brief Parsing fo the optional by condition
 *
 * @param p Parser to be used
 * @param n Node of the for loop
 * @return Returns an optional by node
 */
ASTNode *parseOptBy(Parser *p);

/**
 * @brief Parsing for the for loop guards
 *
 * @param p Parser to be used
 * @param n Node of the for loop
 *
 * Guards are separate if statements that further limit the condition
 */
void parseGuards(Parser *p, ASTNode *n);

/**
 * @brief Parsing for the for loop body
 *
 * @param p Parser to be used
 * @return Returns a for loop body node
 */
ASTNode *parseForBody(Parser *p);


// Returns


/**
 * @brief Parsing for the return statement
 *
 * @param p Parser to be used
 * @return Returns a return statement node
 */
ASTNode *parseReturnStatement(Parser *p);

/**
 * @brief Parsing for the return value of a function
 *
 * @param p Parser to be used
 * @return Returns a return value node
 *
 * Either return value is used, if no return the last line / statement of a function is the return value
 */
ASTNode *parseReturnValue(Parser *p);


// If parsing


/**
 * @brief Parsing function for if statements
 *
 * @param p Parser to be used
 * @return Returns an if statement node
 */
ASTNode *parseIf(Parser *p);

/**
 * @brief Parsing function for else statements
 *
 * @param p Parser to be used
 * @return Returns an else statement node
 */
ASTNode *parseElse(Parser *p);

/**
 * @brief Parsing function for the body of an else statement
 *
 * @param p Parser to be used
 * @return Returns an else body node
 */
ASTNode *parseElseBody(Parser *p);

/**
 * @brief Parsing function for expression blocks (in else etc.)
 *
 * @param p Parser to be used
 * @return Returns an expression block node
 */
ASTNode *parseExpBlock(Parser *p);


// Variable parsing


/**
 * @brief Parsing for the variables
 *
 * @param p Parser to be used
 * @return Returns a variable node
 */
ASTNode *parseVariable(Parser *p);

/**
 * @brief Parsing for the variable tail
 *
 * @param p Parser to be used
 * @param block Node of the block
 *
 * The variable can be assigned a type or a value right away
 */
void parseVarTail(Parser *p, ASTNode *block);

/**
 * @brief Parsing for the value type if type is present
 *
 * @param p Parser to be used
 * @return Returns a data type
 *
 * The value type is optional except when defining functions
 */
dataType parseValueType(Parser *p);

/**
 * @brief Parsing for the different value types
 *
 * @param p Parser to be used
 * @return Returns a data type
 *
 * The value types: Int, Double, String, Boolean, Unit
 */
dataType parseType(Parser *p);

/**
 * @brief Parsing for the variable value
 *
 * @param p Parser to be used
 * @return Returns a data type
 *
 * The variable value can either be set as an expression or as an if statement
 */
ASTNode *parseVarValue(Parser *p);

/**
 * @brief Parsing for the if statement as a variable value
 *
 * @param p Parser to be used
 * @return Returns an if statement node
 */
ASTNode *parseIfControlExt(Parser *p);


// ID parsing


/**
 * @brief Parsing for the identificators
 *
 * @param p Parser to be used
 * @return Returns an id node
 */
ASTNode *parseId(Parser *p);

/**
 * @brief Parsing for the identificator tail
 *
 * @param p Parser to be used
 * @param name Name of the id
 * @param line Line of the id
 * @param col Column of the id
 * @return Returns an id tail node
 *
 * The id can either be a function or a variable
 */
ASTNode *parseIdTail(Parser *p, char *name, int line, int col);

/**
 * @brief Parsing for the arguments of a called function
 *
 * @param p Parser to be used
 * @param callNode Node of the called function
 */
void parseArguments(Parser *p, ASTNode *callNode);

/**
 * @brief Parsing for the next argument of a called function if needed
 *
 * @param p Parser to be used
 * @param callNode Node of the called function
 */
void parseNextArgument(Parser *p, ASTNode *callNode);


// Precedence analysis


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
void reduceRule(Stack *stack);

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
 * @return Returns an expression node
 */
ASTNode *parseExpression(Parser *p, nlRule rule);


// Helper functions


/**
 * @brief Checks if the current token is of type TOK_ERR and if so prints the error and exits the program
 * 
 * @param t Token to be checked
 */
void checkTokErr(Token t);

#endif // PARSER_H
