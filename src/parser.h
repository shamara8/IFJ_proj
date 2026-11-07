#include "scanner.h"
#include "symtable.h"

typedef struct {
    Scanner *scanner;       
    Token currentToken;    
    Token nextToken;   
    bool hasMainFunc;
} Parser;

symtable* globalTable;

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

const char precedenceTable[countOfInd][countOfInd] = {
//  |'.' |'*' |'+' |'>' | == | && |'||'|'U' |'(' |')' |'i' |'#'     '#' - end symbol
    {'>', '>', '>', '>', '>', '>', '>', '>', '-', '>', '<', '>'}, // '.'
    {'<', '>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // '*'
    {'<', '<', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // '+.-'
    {'<', '<', '<', '-', '>', '>', '>', '<', '<', '>', '<', '>'}, // '<>='
    {'<', '<', '<', '-', '-', '>', '>', '<', '<', '>', '<', '>'}, // '==,!='
    {'<', '<', '<', '<', '<', '>', '>', '<', '<', '>', '<', '>'}, // '&&'
    {'<', '<', '<', '<', '<', '<', '>', '<', '<', '>', '<', '>'}, // '||'
    {'<', '>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // unary +,-,!
    {'<', '<', '<', '<', '<', '<', '<', '<', '<', '>', '<', '>'}, // '('
    {'>', '>', '>', '>', '>', '>', '>', '>', '-', '>', '-', '>'}, // ')'
    {'<', '>', '>', '>', '>', '>', '>', '-', '-', '>', '-', '>'}, // 'i'
    {'<', '<', '<', '<', '<', '<', '<', '<', '<', '-', '<', '#'} // '#' - start symbol
}