#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

// Vynulujeme obe tabulky
// currentTable
symtable* globalTable = NULL;
symtable* currentTable = NULL;


// Napr na vnoreny blok ci funkciu
void enterScope() {
    symtable* newTable = tableInit(50);
    newTable->parent = currentTable; // Prepojenie na rodiča
    currentTable = newTable;        // Posunieme aktuálny kontext
}

// Zavoláš pri odchode z bloku / funkcie
void exitScope() {
    if (currentTable == NULL) return;
    symtable* parentTable = currentTable->parent;
    tableDtor(currentTable);         // Znic lokalnu pamat
    currentTable = parentTable;
}

//precedence table init
const char precedenceTable[countOfInd][countOfInd] = {
//  |'.' |'*' |'+' |'>' | == | && |'||'|'U' |'(' |')' |'i' |'$'     '$' - end symbol
    {'>', '>', '>', '>', '>', '>', '>', '>', '-', '>', '<', '>'}, // '.'
    {'<', '>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // '*'
    {'<', '<', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // '+.-'
    {'<', '<', '<', '-', '>', '>', '>', '<', '<', '>', '<', '>'}, // '<>='
    {'<', '<', '<', '-', '-', '>', '>', '<', '<', '>', '<', '>'}, // '==,!='
    {'<', '<', '<', '<', '<', '>', '>', '<', '<', '>', '<', '>'}, // '&&'
    {'<', '<', '<', '<', '<', '<', '>', '<', '<', '>', '<', '>'}, // '||'
    {'<', '>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // unary +,-,!
    {'<', '<', '<', '<', '<', '<', '<', '<', '<', '=', '<', '>'}, // '('
    {'>', '>', '>', '>', '>', '>', '>', '>', '-', '>', '-', '>'}, // ')'
    {'<', '>', '>', '>', '>', '>', '>', '-', '-', '>', '-', '>'}, // 'i'
    {'<', '<', '<', '<', '<', '<', '<', '<', '<', '-', '<', '$'}  // '$' - start symbol
};

// Inicialize parser
void parserInit(Parser *p, Scanner *s, nlRule rule)
{
    p->scanner = s;
    p->currentToken = getNext(s, rule);
    p->nextToken = getNext(s, rule);
    p->hasMainFunc = false;
}

// Destructs current token, gets next to current
//TODO check na newline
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

void parseProgram(Parser* p, nlRule rule){
    parserConsume(p, TOK_KW_IMPORT, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_IFJ26, NL_REQUIRED);
    // parseOptSemicolon(p);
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

void parseStatementList(Parser* p){
    while (p->currentToken.type != TOK_DEDENT && p->currentToken.type != TOK_EOF){
        parseStatement(p);
    }
}

void parseStatement(Parser* p){
    switch(p->currentToken.type){
        case TOK_KW_IF:
            parseIf(p);
            break;
        case TOK_KW_WHILE:
            parseWhile(p);
            break;
        case TOK_KW_FOR:
            parseFor(p);
            break;
        case TOK_KW_RETURN:
            parseReturnStatement(p);
            break;
        case TOK_KW_VAL: case TOK_KW_VAR:
            parseVariable(p);
            break;
        case TOK_ID:
            if (p->nextToken.type == TOK_L_PARENTHESES || p->nextToken.type == TOK_ASSIGN){
                parseId(p);
                break;
            } else {
                parseExpression(p, NL_OPTIONAL);
                break;
            }
        default:
        parseExpression(p, NL_OPTIONAL);
        break;
    }
}

void parseIf(Parser* p){
    parserConsume(p, TOK_KW_IF, NL_FORBIDDEN);
    parseExpression(p, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_THEN, NL_REQUIRED);
    parseExpBlock(p);
    parseElse(p);
}

void parseElse(Parser* p){
    if (p->currentToken.type == TOK_KW_ELSE){
        parserConsume(p, TOK_KW_ELSE, NL_OPTIONAL);
        parseElseBody(p);
    }
}

void parseElseBody(Parser* p){
    if (p->currentToken.type == TOK_KW_IF){
        parseIf(p);
    } else {
        parseExpBlock(p);
    }
}

void parseExpBlock(Parser* p){
    if (p->currentToken.type == TOK_INDENT){
        parserConsume(p, TOK_INDENT, NL_FORBIDDEN);
        parseStatementList(p);
        parserConsume(p, TOK_DEDENT, NL_REQUIRED);
    } else {
        parseExpression(p, NL_OPTIONAL);
    }
}

void parseWhile(Parser* p){
    parserConsume(p, TOK_KW_WHILE, NL_FORBIDDEN);
    parseExpression(p, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_DO, NL_REQUIRED);
    parseWhileBody(p);
}

void parseWhileBody(Parser* p){
    if (p->currentToken.type == TOK_INDENT){
        parseStarementList(p);
        parserConsume(p, TOK_DEDENT, NL_REQUIRED);
    } else {
        parseStatement(p);
    }
}

// void parseFor(Parser* p){

// }

void parseReturnStatement(Parser* p){
    parserConsume(p, TOK_KW_RETURN, NL_FORBIDDEN);
    parseReturnValue(p);
}

void parseReturnValue(Parser* p){
    if (p->currentToken.type == TOK_NEWLINE){
        return;
    } else {
        parseExpression(p, NL_REQUIRED);
    }
}

void parseVariable(Parser* p){
    bool isMutable;
    if (p->currentToken.type == TOK_KW_VAR){
        isMutable = true;
        parserConsume(p, TOK_KW_VAR, NL_FORBIDDEN);
    } else if (p->currentToken.type == TOK_KW_VAL){
        isMutable = false;
        parserConsume(p, TOK_KW_VAL, NL_FORBIDDEN);
    } else {
        fprintf(stderr, "Error, expected var or val\n");
        exit(2);
    }
    if (p->currentToken.type != TOK_ID){
        fprintf(stderr, "Error, expected identifier name\n");
        exit(2);
    }
    char* varName = p->currentToken.value.str;
    if (tableSearch(globalTable, varName) != NULL){
        fprintf(stderr, "Error, variable %s already defined\n", varName);
        exit(3);
    }
    //TODO toto este asi nebude cele
    SymbolData* data = malloc(sizeof(SymbolData));
    if (data == NULL) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(99);
    }
    data->varData.isMutable = isMutable;
    tableInsert(globalTable, varName, data);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    parseVarTail(p);
    free(varName);
}

void parseVarTail(Parser* p){
    if (p->currentToken.type == TOK_COLON){
        //TODO tento typ porovnat s tym za = ci su rovnake
        parseOptValueType(p);
    }
    parserConsume(p, TOK_ASSIGN, NL_FORBIDDEN);
    parseVarValue(p);
}

void parseOptValueType(Parser* p){
    parserConsume(p, TOK_COLON, NL_FORBIDDEN);
    parseType(p);
}

//TODO spravit potom return type pre semantiku
void parseType(Parser *p)
{
    switch (p->currentToken.type) 
    {
        case TOK_KW_INT:
        case TOK_KW_DOUBLE:
        case TOK_KW_STRING:
        case TOK_KW_BOOL:
        case TOK_KW_UNIT:
            parserAdvance(p, NL_FORBIDDEN);
            break;
            
        default:
            fprintf(stderr, "Syntax err on line %d: Expected data type (Int, Double, String, Boolean, Unit).\n", 
                    p->currentToken.pos.line);
            exit(2);
    }
}

//TODO to iste tu ten typ
void parseVarValue(Parser* p){
    if (p->currentToken.type == TOK_KW_IF){
        parseIfControlExt(p);
    } else {
        parseExpression(p, NL_REQUIRED);
    }
}

//TODO vratit typ
void parseIfControlExt(Parser* p){
    parserConsume(p, TOK_KW_IF, NL_FORBIDDEN);
    parseExpression(p, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_THEN, NL_OPTIONAL);
    parseExpBlock(p);
    parserConsume(p, TOK_KW_ELSE, NL_OPTIONAL);
    parseExpBlock(p);
}

//TODO vratit typ
void parseExpression(Parser* p, nlRule rule){
    (void)rule;   // TODO: rule zatial nic nerobi
    Stack* stack = stackCtor();
    StackItem dollar = { .type = terminal, .tokenType = TOK_START };
    push(stack, dollar);

    int parenCount = 0;
    bool prevOperand = false;   // true ak predchadzajuci token bol operand alebo ')'

    while (true){
        tokenType curr = p->currentToken.type;

        // newline vnutri zatvoriek ignoruj
        if (curr == TOK_NEWLINE && parenCount > 0){
            parserAdvance(p, NL_OPTIONAL);
            continue;
        }

        // if ako vyraz = operand
        if (curr == TOK_KW_IF && !prevOperand){
            parseIf(p);
            StackItem E = { .type = nonTerminal, .tokenType = TOK_E };
            push(stack, E);
            prevOperand = true;
            continue;
        }

        // volanie funkcie: ID ( args )
        if (curr == TOK_ID && p->nextToken.type == TOK_L_PARENTHESES && !prevOperand){
            parserConsume(p, TOK_ID, NL_FORBIDDEN);
            parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
            parseArguments(p);
            parserConsume(p, TOK_R_PARENTHESES, NL_OPTIONAL);
            StackItem E = { .type = nonTerminal, .tokenType = TOK_E };
            push(stack, E);
            prevOperand = true;
            continue;
        }

        // unarne +/-
        if (!prevOperand){
            if (curr == TOK_PLUS)  curr = TOK_UNARY_PLUS;
            if (curr == TOK_MINUS) curr = TOK_UNARY_MINUS;
        }

        StackItem* topTerminal = getTopTerminal(stack);
        int col = getPrecedenceIndex(curr);
        int row = getPrecedenceIndex(topTerminal->tokenType);

        // ')' na hlbke 0 patri volajucemu (koniec argumentov), nie vyrazu
        if (curr == TOK_R_PARENTHESES && parenCount == 0)
            col = indEnd;

        if (row == indEnd && col == indEnd) break;
        char action = precedenceTable[row][col];

        if (action == '<' || action == '='){
            if (action == '<') insertShift(stack);
            StackItem item = { .type = terminal, .tokenType = curr };
            push(stack, item);

            // zatvorky pocitaj len pri shifte
            if (curr == TOK_L_PARENTHESES) parenCount++;
            if (curr == TOK_R_PARENTHESES) parenCount--;
            prevOperand = (getPrecedenceIndex(curr) == indIdVal || curr == TOK_R_PARENTHESES);

            parserAdvance(p, NL_OPTIONAL);
        } else if (action == '>'){
            reduceRule(stack);
        } else {
            fprintf(stderr, "Syntax err on line %d: bad expression.\n", p->currentToken.pos.line);
            exit(2);
        }
    }

    // na zasobniku musi ostat presne: $ E
    if (stack->top != 1 || stack->items[1].type != nonTerminal){
        fprintf(stderr, "Syntax err on line %d: bad expression.\n", p->currentToken.pos.line);
        exit(2);
    }
    stackDtor(stack);
}

/*
void parseExpression(Parser* p, nlRule rule){
 // TODO urobit zmena op na unarny ked treba
 // TODO semanticka kontrola
    Stack* stack = stackCtor();
    StackItem dollar;
    dollar.tokenType = TOK_START;
    dollar.type = terminal;
    push(stack, dollar);
    int parenCount = 0;
    while (true){
        tokenType curr = p->currentToken.type;
        if (curr == TOK_NEWLINE && parenCount > 0){
            parserAdvance(p, NL_OPTIONAL);
            continue;
        }

        if (curr == TOK_L_PARENTHESES) parenCount++;
        if (curr == TOK_R_PARENTHESES) parenCount--;
        StackItem* topTerminal = getTopTerminal(stack);
        int col = getPrecedenceIndex(curr);
        int row = getPrecedenceIndex(topTerminal->tokenType);
        if (row == indEnd && col == indEnd) break;
        char action = precedenceTable[row][col];

        if (action == '<'){
            insertShift(stack);
            StackItem item = {terminal, curr};
            if (curr == TOK_KW_IF){
                parseIf(p);
                push(stack, item);
            } else {
                push(stack, item);
                parserAdvance(p, NL_OPTIONAL);
            }
        } else if (action == '>'){
            reduceRule(stack);
        } else if (action == '='){
            StackItem item = {terminal, curr};
            push(stack, item);
            parserAdvance(p, NL_OPTIONAL);
        } else {
            fprintf(stderr, "error\n");
            exit(2);
        }
    }
    stackDtor(stack);
}
*/

int getPrecedenceIndex(tokenType type){
    switch (type){
        case TOK_DOT:
            return indDot;
        case TOK_MUL: case TOK_DIV:
            return indMulDiv;
        case TOK_PLUS: case TOK_MINUS:
            return indPlusMinus;
        case TOK_LT: case TOK_LE: case TOK_GT: case TOK_GE:
            return indRel;
        case TOK_EQ: case TOK_NEQ:
            return indEqNoteq;
        case TOK_AND:
            return indAnd;
        case TOK_OR:
            return indOr;
        case TOK_UNARY_PLUS: case TOK_UNARY_MINUS: case TOK_KW_NOT:
            return indUnary;
        case TOK_L_PARENTHESES:
            return indLPara;
        case TOK_R_PARENTHESES:
            return indRPara;
        case TOK_ID: case TOK_INT: case TOK_DOUBLE: 
        case TOK_STRING: case TOK_KW_TRUE: case TOK_KW_FALSE:
            return indIdVal;
        case TOK_START:
            return indEnd;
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
    // popping from the stack until i get to the shift '<'
    while (stack->top >= 0 && stack->items[stack->top].type != shift){
        items[count++] = pop(stack);
    }
    // if shift is the next character remove it
    if (stack->top >= 0 && stack->items[stack->top].type == shift){
        pop(stack);
    }
    //if 1 item was popped, can only be 'i' : E -> i
    if (count == 1){
        StackItem item = items[0];
        if (item.tokenType == TOK_ID || item.tokenType == TOK_INT || 
        item.tokenType == TOK_DOUBLE || item.tokenType == TOK_STRING ||
        item.tokenType == TOK_KW_TRUE || item.tokenType == TOK_KW_FALSE){
            StackItem E;
            // E.node = NULL;
            E.tokenType = TOK_E;
            E.type = nonTerminal;
            push(stack, E);
            return;
        }
    // if 2 items were popped, can be E -> +E | -E | !E (unary operators)
    } else if (count == 2){
        StackItem op = items[1];
        StackItem item = items[0];
        if ((op.tokenType == TOK_KW_NOT && item.type == nonTerminal) || 
            (op.tokenType == TOK_UNARY_PLUS && item.type == nonTerminal) ||
            (op.tokenType == TOK_UNARY_MINUS && item.type == nonTerminal)){
                StackItem E;
                E.type = nonTerminal;
                // E.node = NULL;
                E.tokenType = TOK_E;
                push(stack, E);
                return;
        } else {
            fprintf(stderr, "Error, wrong unary expression");
            exit(2);
        }
    // if 3 items were popped, can be E -> (E) | E.id | E op E
    } else if (count == 3){
        StackItem item1 = items[0];
        StackItem item2 = items[1];
        StackItem item3 = items[2];
        if (item3.tokenType == TOK_L_PARENTHESES && 
            item2.type == nonTerminal && 
            item1.tokenType == TOK_R_PARENTHESES){
                StackItem E;
                // E.node = NULL;
                E.tokenType = TOK_E;
                E.type = nonTerminal;
                push(stack, E);
        } else if (item1.type == nonTerminal && 
                item2.tokenType == TOK_DOT && 
                item3.tokenType == TOK_ID){
                    StackItem E;
                    // E.node = NULL;
                    E.tokenType = TOK_E;
                    E.type = nonTerminal;
                    push(stack, E);
        } else if (item1.type == nonTerminal && isOperator(item2.tokenType) && 
                item3.type == nonTerminal) {
                    StackItem E;
                    // E.node = NULL;
                    E.tokenType = TOK_E;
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
    currentTable = globalTable; // Na začiatku sme v globálnom scope

    TableDtor(globalTable);
    return 0;
}
