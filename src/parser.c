#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

// Inicialize parser
void parser_init(Parser *p, Scanner *s)
{
    p->scanner = s;
    p->current_token = getNext(s);
    p->next_token = getNext(s);
}

// Destructs current token, gets next to current
void parser_advance(Parser *p) 
{
    if (p->current_token.type == TOK_EOF)
        return;

    tokenDtor(&(p->current_token));
    
    p->current_token = p->next_token;
    
    if (p->current_token.type != TOK_EOF)
    {
        p->next_token = getNext(p->scanner);
    }

}

// Controls token type and returns error
void parser_consume(Parser *p, tokenType expected_type) 
{
    if (p->current_token.type == expected_type) {
        parser_advance(p);
    } else {
        fprintf(stderr, "Syntax err on line %d, col %d!\n", 
                p->current_token.pos.line, p->current_token.pos.col);
        
        exit(2);
    }
}

// Free memory
void parser_free(Parser *p) 
{
    tokenDtor(&(p->current_token));
    tokenDtor(&(p->next_token));
}

// Functions for parsing

// Value parser
void parse_value(Parser *p)
{
    switch (p->current_token.type) 
    {
        case TOK_INT:
        case TOK_DOUBLE:
        case TOK_ID:

        // Tymto si nie som ista:
        case TOK_KW_TRUE:
        case TOK_KW_FALSE:
        //

        case TOK_STRING:
            parser_advance(p);
            break;
            
        default:
            fprintf(stderr, "Syntax err on line %d: Expected value or identifier.\n", 
                    p->current_token.pos.line);
            exit(2);
    }
}

// Parser for data type
void parse_type(Parser *p)
{
    switch (p->current_token.type) 
    {
        case TOK_KW_INT:
        case TOK_KW_DOUBLE:
        case TOK_KW_STRING:
        case TOK_KW_BOOL:
        case TOK_KW_UNIT:
            parser_advance(p);
            break;
            
        default:
            fprintf(stderr, "Syntax err on line %d: Expected data type (Int, Double, String, Boolean, Unit).\n", 
                    p->current_token.pos.line);
            exit(2);
    }
}

// Treba najprv spravit funkcie na precedencnu analyzu, nech mame zaklad pre ostatne funkcie



// Parser for if statement
