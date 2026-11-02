#include "scanner.h"

typedef struct {
    Scanner *scanner;       
    Token current_token;    
    Token next_token;   
} Parser;

/**
 * @brief Inicialize parser and get current and next token
 */
void parser_init(Parser *p, Scanner *scanner);

/**
 * @brief Destructs current token, gets next to current
 */
void parser_advance(Parser *p);

/**
 * @brief Controls token type and returns error
 */
void parser_consume(Parser *p, tokenType expected_type);

/**
 * @brief Free memory
 */
void parser_free(Parser *p);