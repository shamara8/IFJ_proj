#include "scanner.h"
#include "symtable.h"

typedef struct {
    Scanner *scanner;       
    Token current_token;    
    Token next_token;   
    bool has_main_func;
} Parser;

symtable* global_table;

/**
 * @brief Inicialize parser and get current and next token
 * 
 * @param p Parser to be inicialized
 * @param scanner Scanner to be used for the parser
 * @param rule Newline rule to be applied when neccessary
 */
void parser_init(Parser *p, Scanner *scanner, nlRule rule);

/**
 * @brief Destructs current token, gets next to current
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be used
 */
void parser_advance(Parser *p, nlRule rule);

/**
 * @brief Controls token type and returns error
 * 
 * @param p Parser to be used
 * @param expected_type Expected token type
 * @param rule Newline rule to be used
 */
void parser_consume(Parser *p, tokenType expected_type, nlRule rule);

/**
 * @brief Free memory
 * 
 * @param p Parser to be freed
 */
void parser_free(Parser *p);

/**
 * @brief Parse function for the whole program
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be used
 */
void parse_program(Parser* p, nlRule rule);

/**
 * @brief Parse function for the optional semicolon
 * 
 * @param p Parser to be used
 */
void parse_optSemicolon(Parser* p);

/**
 * @brief Parse function for the global elem list (functions/main function)
 * 
 * @param p Parser to be used
 */
void parse_globalElementList(Parser* p);

/**
 * @brief Parse function for the main function of the parsed program
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be used
 */
void parse_main(Parser* p, nlRule rule);

/**
 * @brief Parse function for the functions of the parsed program
 * 
 * @param p Parser to be used
 * @param rule Newline rule to be used
 */
void parse_function(Parser* p, nlRule rule);