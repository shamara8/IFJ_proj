#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

// Inicialize parser
void parserInit(Parser *p, Scanner *s, nlRule rule)
{
    p->scanner = s;
    p->currentToken = getNext(s, rule);
    p->nextToken = getNext(s, rule);
    p->hasMainFunc = false;
}

// Destructs current token, gets next to current
void parserAdvance(Parser *p, nlRule rule) 
{
    if (p->currentToken.type == TOK_EOF)
        return;

    tokenDtor(&(p->currentToken));
    
    p->currentToken = p->nextToken;
    
    if (p->currentToken.type != TOK_EOF)
    {
        p->nextToken = getNext(p->scanner, rule);
    }

}

// Controls token type and returns error
void parserConsume(Parser *p, tokenType expectedType, nlRule rule) 
{
    if (p->currentToken.type == expectedType) {
        parserAdvance(p, rule);
    } else {
        fprintf(stderr, "Syntax err on line %d, col %d!\n", 
                p->currentToken.pos.line, p->currentToken.pos.col);
        
        exit(2);
    }
}

// Free memory
void parserFree(Parser *p) 
{
    tokenDtor(&(p->currentToken));
    tokenDtor(&(p->nextToken));
}

// Functions for parsing

// Value parser
void parseValue(Parser *p, nlRule rule)
{
    switch (p->currentToken.type) 
    {
        case TOK_INT:
        case TOK_DOUBLE:
        case TOK_ID:
            break;
        // Tymto si nie som ista:
        case TOK_KW_TRUE:
        case TOK_KW_FALSE:
            break;
        case TOK_STRING:
            parserAdvance(p, rule);
            break;
            
        default:
            fprintf(stderr, "Syntax err on line %d: Expected value or identifier.\n", 
                    p->currentToken.pos.line);
            exit(2);
    }
}

// Parser for data type
void parseType(Parser *p, nlRule rule)
{
    switch (p->currentToken.type) 
    {
        case TOK_KW_INT:
        case TOK_KW_DOUBLE:
        case TOK_KW_STRING:
        case TOK_KW_BOOL:
        case TOK_KW_UNIT:
            parserAdvance(p, rule);
            break;
            
        default:
            fprintf(stderr, "Syntax err on line %d: Expected data type (Int, Double, String, Boolean, Unit).\n", 
                    p->currentToken.pos.line);
            exit(2);
    }
}

void parseProgram(Parser* p, nlRule rule){
    parserConsume(p, TOK_KW_IMPORT, NL_FORBIDDEN);
    // parserConsume(p, TOK_KW_IFJ26, NL_REQUIRED) tento token zatial neni ten sa dorobi
    parseOptSemicolon(p);
    parseGlobalElementList(p);
    parserConsume(p, TOK_EOF, NL_FORBIDDEN);
}

void parseOptSemicolon(Parser* p){
    if (p->currentToken.type == TOK_SEMICOLON){
        parserConsume(p, TOK_SEMICOLON, NL_OPTIONAL);
    }
}

void parseGlobalElementList(Parser* p){
    //check to see if the 
    if (p->currentToken.type == TOK_KW_DEF){
        parseFunction(p, NL_REQUIRED);
        parseGlobalElementList(p);
    } else if (p->currentToken.type == TOK_KW_MAIN){
        parseMain(p, NL_REQUIRED);
        parseGlobalElementList(p);
    } else if (p->currentToken.type == TOK_EOF){
        return ;
    } else {
        fprintf(stderr, "Syntax err on line %d, col %d: Expected function definition or EOF.\n", 
                p->currentToken.pos.line, p->currentToken.pos.col);
        exit(2);
    }
}

void parseMain(Parser* p, nlRule rule){
    parserConsume(p, TOK_KW_MAIN, NL_OPTIONAL);
    parserConsume(p, TOK_KW_DEF, NL_FORBIDDEN);
    /*
    * treba free keby nieco zle to potom do jednej funckie
    */
    char* mainFuncId = strdup(p->currentToken.value.str);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    //check if the function isnt already defined
    if (tableSearch(globalTable, mainFuncId) != NULL){
        fprintf(stderr, "Error, function: %s already defined\n", mainFuncId);
        exit(4);
    }
    //check if there isnt a main already
    if (p->hasMainFunc == true){
        fprintf(stderr, "Error, program can only have one main function'\n");
        exit(4);
    }
    //allocating data for the main function
    SymbolData* mainData = malloc(sizeof(SymbolData));
        mainData->symbolType = symbolFunc;
        mainData->dataType = typeUnit;
        mainData->funcData.paramCount = 0;
    tableInsert(globalTable, mainFuncId, mainData);
    p->hasMainFunc = true;
    free(mainFuncId);
    //parsing the rest of the function definition
    parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
    parserConsume(p, TOK_R_PARENTHESES, NL_FORBIDDEN);
    parserConsume(p, TOK_COLON, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_UNIT, NL_FORBIDDEN);
    parserConsume(p, TOK_ASSIGN, NL_REQUIRED);
    // parseFunctionBody(p);
}

void parseFunction(Parser* p, nlRule rule){
    parserConsume(p, TOK_KW_DEF, NL_FORBIDDEN);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    //
}

void parseExpression(Parser* p, nlRule rule){
 // TODO urobit zmena op na unarny ked treba
}

int getPrecedenceIndex(tokenType type){
    switch (type){
        // case TOK_DOT:
        //     return indDot; TODO spravit token na '.'
        case TOK_MUL: case TOK_DIV:
            return indMulDiv;
        case TOK_PLUS: case TOK_MINUS:
            return indPlusMinus;
        case TOK_LT: case TOK_LE: case TOK_GT: case TOK_GE:
            return indRel;
        case TOK_EQ: case TOK_NEQ:
            return indEqNoteq;
        // case TOK_AND:
        //     return indAnd; TODO token na and
        // case TOK_OR:
        //     return indOr; TODO token na or
        case TOK_UNARY_PLUS: case TOK_UNARY_MINUS: case TOK_UNARY_NOT:
            return indUnary;
        case TOK_L_PARENTHESES:
            return indLPara;
        case TOK_R_PARENTHESES:
            return indRPara;
        case TOK_ID: case TOK_INT: case TOK_DOUBLE: 
        case TOK_STRING: case TOK_KW_TRUE: case TOK_KW_FALSE:
            return indIdVal;
        default:
            return indEnd;
    }
}

bool isOperator(tokenType type){
    switch (type){
        case TOK_PLUS: case TOK_MINUS: case TOK_MUL:
        case TOK_DIV: case TOK_LT: case TOK_LE:
        case TOK_GT: case TOK_GE: case TOK_EQ:
        case TOK_NEQ: case TOK_AND: case TOK_OR:
            return true;
        default:
            return false;
    }
}

void reduceRule(Stack* stack){
    StackItem items[STACK_MAX_SIZE];
    int count = 0;
    while (stack->top >= 0 && stack->items[stack->top].type != shift){
        items[count++] = pop(stack);
    }
    if (stack->top >= 0 && stack->items[stack->top].type == shift){
        pop(stack);
    }
    if (count == 1){
        StackItem item = items[0];
        if (item.token_type == TOK_ID || item.token_type == TOK_INT || 
        item.token_type == TOK_DOUBLE || item.token_type == TOK_STRING ||
        item.token_type == TOK_KW_TRUE || item.token_type == TOK_KW_FALSE){
            StackItem E;
            E.node = NULL;
            E.token_type = 0;
            E.type = nonTerminal;
            push(stack, E);
            return;
        }
    } else if (count == 2){
        StackItem op = items[1];
        StackItem item = items[0];
        if ((op.token_type == TOK_UNARY_NOT && item.type == nonTerminal) || 
            (op.token_type == TOK_UNARY_PLUS && item.type == nonTerminal) ||
            (op.token_type == TOK_UNARY_MINUS && item.type == nonTerminal)){
                StackItem E;
                E.type = nonTerminal;
                E.node = NULL;
                E.token_type = 0;
                push(stack, E);
                return;
        } else {
            fprintf(stderr, "Error, wrong unary expression");
            exit(2);
        }
    } else if (count == 3){
        StackItem item1 = items[0];
        StackItem item2 = items[1];
        StackItem item3 = items[2];
        if (item3.token_type == TOK_L_PARENTHESES && 
            item2.type == nonTerminal && 
            item1.token_type == TOK_R_PARENTHESES){
                StackItem E;
                E.node = NULL;
                E.token_type = 0;
                E.type = nonTerminal;
                push(stack, E);
        } else if (item1.type == nonTerminal && 
                item2.token_type == TOK_DOT && 
                item3.token_type == TOK_ID){
                    StackItem E;
                    E.node = NULL;
                    E.token_type = 0;
                    E.type = nonTerminal;
                    push(stack, E);
        } else if (item1.type == nonTerminal && isOperator(item2.token_type) && 
                item3.type == nonTerminal) {
                    StackItem E;
                    E.node = NULL;
                    E.token_type = 0;
                    E.type = nonTerminal;
                    push(stack, E);
        } else {
            fprintf(stderr, "Error, wrong syntax");
            exit(2);
        }
    } else {
        fprintf(stderr, "Error, wrong syntax");
        exit(2);
    }
}

int main(int argc, char** argv){
    // atexit(free_all); tato funkcia sa dorobi nech neni mem leak
    globalTable = tableInit(100);
    tableDtor(globalTable);
    return 0;
}
