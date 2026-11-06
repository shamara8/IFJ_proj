#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "symtable.h"

// Inicialize parser
void parser_init(Parser *p, Scanner *s, nlRule rule)
{
    p->scanner = s;
    p->current_token = getNext(s, rule);
    p->next_token = getNext(s, rule);
    p->has_main_func = false;
}

// Destructs current token, gets next to current
void parser_advance(Parser *p, nlRule rule) 
{
    if (p->current_token.type == TOK_EOF)
        return;

    tokenDtor(&(p->current_token));
    
    p->current_token = p->next_token;
    
    if (p->current_token.type != TOK_EOF)
    {
        p->next_token = getNext(p->scanner, rule);
    }

}

// Controls token type and returns error
void parser_consume(Parser *p, tokenType expected_type, nlRule rule) 
{
    if (p->current_token.type == expected_type) {
        parser_advance(p, rule);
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
void parse_value(Parser *p, nlRule rule)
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
            parser_advance(p, rule);
            break;
            
        default:
            fprintf(stderr, "Syntax err on line %d: Expected value or identifier.\n", 
                    p->current_token.pos.line);
            exit(2);
    }
}

// Parser for data type
void parse_type(Parser *p, nlRule rule)
{
    switch (p->current_token.type) 
    {
        case TOK_KW_INT:
        case TOK_KW_DOUBLE:
        case TOK_KW_STRING:
        case TOK_KW_BOOL:
        case TOK_KW_UNIT:
            parser_advance(p, rule);
            break;
            
        default:
            fprintf(stderr, "Syntax err on line %d: Expected data type (Int, Double, String, Boolean, Unit).\n", 
                    p->current_token.pos.line);
            exit(2);
    }
}

void parse_program(Parser* p, nlRule rule){
    parser_consume(p, TOK_KW_IMPORT, NL_FORBIDDEN);
    // parser_consume(p, TOK_KW_IFJ26, NL_REQUIRED) tento token zatial neni ten sa dorobi
    parse_opt_semicolon(p);
    parse_globalElementList(p);
    parser_consume(p, TOK_EOF, NL_FORBIDDEN);
}

void parse_optSemicolon(Parser* p){
    if (p->current_token.type == TOK_SEMICOLON){
        parser_consume(p, TOK_SEMICOLON, NL_OPTIONAL);
    }
}

void parse_globalElementList(Parser* p){
    //check to see if the 
    if (p->current_token.type == TOK_KW_DEF){
        parse_function(p, NL_REQUIRED);
        parse_globalElementList(p);
    } else if (p->current_token.type == TOK_KW_MAIN){
        parse_main(p, NL_REQUIRED);
        parse_globalElementList(p);
    } else if (p->current_token.type == TOK_EOF){
        return ;
    } else {
        fprintf(stderr, "Syntax err on line %d, col %d: Expected function definition or EOF.\n", 
                p->current_token.pos.line, p->current_token.pos.col);
        exit(2);
    }
}

void parse_main(Parser* p, nlRule rule){
    parser_consume(p, TOK_KW_MAIN, NL_OPTIONAL);
    parser_consume(p, TOK_KW_DEF, NL_FORBIDDEN);
    /*
    * treba free keby nieco zle to potom do jednej funckie
    */
    char* main_func_id = strdup(p->current_token.value.str);
    parser_consume(p, TOK_ID, NL_FORBIDDEN);
    //check if the function isnt already defined
    if (tableSearch(global_table, main_func_id) != NULL){
        fprintf(stderr, "Error, function: %s already defined\n", main_func_id);
        exit(4);
    }
    //check if there isnt a main already
    if (p->has_main_func == true){
        fprintf(stderr, "Error, program can only have one main function'\n");
        exit(4);
    }
    //allocating data for the main function
    SymbolData* main_data = malloc(sizeof(SymbolData));
        main_data->symbolType = symbolFunc;
        main_data->dataType = typeUnit;
        main_data->funcData.paramCount = 0;
    tableInsert(global_table, main_func_id, main_data);
    p->has_main_func = true;
    free(main_func_id);
    //parsing the rest of the function definition
    parser_consume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
    parser_consume(p, TOK_R_PARENTHESES, NL_FORBIDDEN);
    parser_consume(p, TOK_COLON, NL_FORBIDDEN);
    parser_consume(p, TOK_KW_UNIT, NL_FORBIDDEN);
    parser_consume(p, TOK_ASSIGN, NL_REQUIRED);
    parse_functionBody(p);
}

void parse_function(Parser* p, nlRule rule){
    parser_consume(p, TOK_KW_DEF, NL_FORBIDDEN);
    parser_consume(p, TOK_ID, NL_FORBIDDEN);
}

// Treba najprv spravit funkcie na precedencnu analyzu, nech mame zaklad pre ostatne funkcie
// tu precedencnu tabulku spravim dnes hadam (6.10 piatok)



// Parser for if statement

int main(int argc, char** argv){
    // atexit(free_all); tato funkcia sa dorobi nech neni mem leak
    tableInit(global_table);
    tableDtor(global_table);
    return 0;
}