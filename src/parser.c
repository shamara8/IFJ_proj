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

Token tokIgnore = {TOK_IGNORE};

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
    {'>', '>', '>', '>', '>', '>', '>', '>', '-', '>', '=', '>'}, // '.'
    {'<', '>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // '*'
    {'<', '<', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // '+.-'
    {'<', '<', '<', '-', '>', '>', '>', '<', '<', '>', '<', '>'}, // '<>='
    {'<', '<', '<', '-', '-', '>', '>', '<', '<', '>', '<', '>'}, // '==,!='
    {'<', '<', '<', '<', '<', '>', '>', '<', '<', '>', '<', '>'}, // '&&'
    {'<', '<', '<', '<', '<', '<', '>', '<', '<', '>', '<', '>'}, // '||'
    {'<', '>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'}, // unary +,-,!
    {'<', '<', '<', '<', '<', '<', '<', '<', '<', '=', '<', '>'}, // '('
    {'>', '>', '>', '>', '>', '>', '>', '>', '-', '>', '-', '>'}, // ')'
    {'>', '>', '>', '>', '>', '>', '>', '-', '-', '>', '-', '>'}, // 'i'
    {'<', '<', '<', '<', '<', '<', '<', '<', '<', '-', '<', '$'}  // '$' - start symbol
};

// Inicialize parser
void parserInit(Parser *p, Scanner *s, nlRule rule)
{
    p->scanner = s;
    p->currentToken = getNext(s, rule);
    p->nextToken = tokIgnore;
    p->hasProlog = false;
    p->hasMainFunc = false;
}
//TODO zmenit get next kde to treba

void prologCheck(Parser* p){
    while (p->currentToken.type == TOK_NEWLINE){
        parserAdvance(p, NL_OPTIONAL);
    }
    parserConsume(p, TOK_KW_IMPORT, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_IFJ26, NL_REQUIRED);
    p->hasProlog = true;
}

// Destructs current token, gets next to current
void parserAdvance(Parser *p, nlRule rule) 
{
    if (p->currentToken.type == TOK_EOF)
        return;
    tokenDtor(&(p->currentToken));
    if (p->nextToken.type != tokIgnore.type){
        p->currentToken = p->nextToken;
        p->nextToken = tokIgnore;
    } else p->currentToken = getNext(p->scanner, rule);
}

// Controls token type and returns error
void parserConsume(Parser *p, tokenType expectedType, nlRule rule) 
{
    if (p->currentToken.type == expectedType) {
        parserAdvance(p, rule);
    } else {
        fprintf(stderr, "Syntax err on line %d, col %d: expected token %d, but got %d!\n", 
                p->currentToken.pos.line, p->currentToken.pos.col, expectedType, p->currentToken.type);
        
        exit(2);
    }
}

// Free memory
void parserFree(Parser *p) 
{
    tokenDtor(&(p->currentToken));
    if (p->nextToken.type != tokIgnore.type){
        tokenDtor(&(p->nextToken));
    }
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

void parseProgram(Parser* p){
    // the program has to start with 'import "ifj26.*"'
    prologCheck(p);
    parseGlobalElementList(p);
    parserConsume(p, TOK_EOF, NL_FORBIDDEN);
}

// TODO prepisat new line if na tuto funkciu
void isNewline(Parser* p){
    if (p->currentToken.type == TOK_NEWLINE){
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
    }
}

// treba nejako spravit ze ak ide napr.: var x = 5; var y = 3 aby to islo, inak nemoze byt ';'
void parseOptSemicolon(Parser* p){
    if (p->currentToken.type == TOK_SEMICOLON){
        parserConsume(p, TOK_SEMICOLON, NL_OPTIONAL);
    }
}

void parseGlobalElementList(Parser* p){
    // skip newlines between the prolog and the functions / between functions
    while (p->currentToken.type == TOK_NEWLINE){
        parserAdvance(p, NL_OPTIONAL);
    }
    // can be either a function
    if (p->currentToken.type == TOK_KW_DEF){
        parseFunction(p, NL_REQUIRED);
        parseGlobalElementList(p);
        // or a main function
    } else if (p->currentToken.type == TOK_KW_MAIN){
        parseMain(p);
        parseGlobalElementList(p);
    } else if (p->currentToken.type == TOK_EOF){
        return;
    } else {
        fprintf(stderr, "Syntax err on line %d, col %d: Expected function definition or EOF.\n", 
                p->currentToken.pos.line, p->currentToken.pos.col);
        exit(2);
    }
}

void parseMain(Parser* p){
    parserConsume(p, TOK_KW_MAIN, NL_OPTIONAL);
    isNewline(p);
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
    parseFunctionBody(p);
}

void parseFunction(Parser* p, nlRule rule){
    parserConsume(p, TOK_KW_DEF, NL_FORBIDDEN);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
    // the function can have no parameters
    if (p->currentToken.type != TOK_R_PARENTHESES){
        parseParamList(p);
    }
    parserConsume(p, TOK_R_PARENTHESES, NL_FORBIDDEN);
    parseFunctionReturnType(p);
    parserConsume(p, TOK_ASSIGN, NL_OPTIONAL);
    parseFunctionBody(p);
}

void parseFunctionReturnType(Parser* p){
    parserConsume(p, TOK_COLON, NL_FORBIDDEN);
    parseType(p); // TODO ulozit hodnoru funkcie
}

//TODO preskocit indent v parametroch
void parseParamList(Parser* p){
    isNewline(p);
    parserConsume(p, TOK_ID, NL_OPTIONAL);
    isNewline(p);
    parseValueType(p);
    isNewline(p);
    if (p->currentToken.type == TOK_COMMA){
        parseParamNext(p);
    }
}

void parseParamNext(Parser* p){
    int commaLine = p->currentToken.pos.line;
    parserConsume(p, TOK_COMMA, NL_OPTIONAL);
    isNewline(p);
    if (p->currentToken.type == TOK_R_PARENTHESES && p->currentToken.pos.line > commaLine) return;
    parserConsume(p, TOK_ID, NL_OPTIONAL);
    isNewline(p);
    parseValueType(p);
    if (p->currentToken.type == TOK_COMMA){
        parseParamNext(p);
    }
}

// TODO pozriet vsade kde mi ide TOK_DEDENT tak pred nim by mal prist new line
void parseFunctionBody(Parser* p){
    //functions can be multiline
    if (p->currentToken.type == TOK_NEWLINE){
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        parseStatementList(p);
        // parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
    } else {
        // or single line (def foo(x:int) = x + 5)
        parseStatement(p);
    }
}

void parseStatementList(Parser* p){
    // while not at the end of the file
    while (p->currentToken.type != TOK_DEDENT && p->currentToken.type != TOK_EOF){
        if (p->currentToken.type == TOK_NEWLINE || p->currentToken.type == TOK_SEMICOLON){
            parserAdvance(p, NL_OPTIONAL);
            continue;
        }
        parseStatement(p);
    }
}

void parseStatement(Parser* p){
    if (p->currentToken.type == TOK_NEWLINE){
        parserAdvance(p, NL_OPTIONAL);
        return;
    }
    if (p->currentToken.type == TOK_EOF || p->currentToken.type == TOK_DEDENT) return;
    // calling the relevant functions based on the current token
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
            p->nextToken = getNext(p->scanner, NL_OPTIONAL);
            if (p->nextToken.type == TOK_L_PARENTHESES || p->nextToken.type == TOK_ASSIGN){
                parseId(p);
                break;
            } else {
                parseExpression(p, NL_OPTIONAL);
                break;
            }
        // if none of the above it's probably just an expression that will probably end in an error
        default:
        parseExpression(p, NL_OPTIONAL);
        break;
    }
}

void parseIf(Parser* p){
    parserConsume(p, TOK_KW_IF, NL_FORBIDDEN);
    parseExpression(p, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_THEN, NL_OPTIONAL);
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
    // else if 
    if (p->currentToken.type == TOK_KW_IF){
        parseIf(p);
    // only else
    } else {
        parseExpBlock(p);
    }
}

void parseExpBlock(Parser* p){
    // the expression block contains multiple statements or is on a new line
    if (p->currentToken.type == TOK_NEWLINE){
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        parseStatementList(p);
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
    // the expression block is just one line
    } else {
        parseExpression(p, NL_OPTIONAL);
    }
}

void parseWhile(Parser* p){
    parserConsume(p, TOK_KW_WHILE, NL_FORBIDDEN);
    parseExpression(p, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_DO, NL_OPTIONAL);
    parseWhileBody(p);
}

void parseWhileBody(Parser* p){
    if (p->currentToken.type == TOK_NEWLINE){
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        parseStatementList(p);
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
    } else {
        parseStatement(p);
    }
}

void parseFor(Parser* p){
    parserConsume(p, TOK_KW_FOR, NL_OPTIONAL);
    parseForControl(p);
    parserConsume(p, TOK_KW_DO, NL_OPTIONAL);
    parseForBody(p);
}

void parseForControl(Parser* p){
    // the condition can start on a new line that has to be indented
    bool isIndeted = false;
    if (p->currentToken.type == TOK_NEWLINE){
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        isIndeted = true;
    }
    parseGenerator(p);
    isNewline(p);
    // guards should be on a new line
    if (p->currentToken.type == TOK_KW_IF){
        parseGuards(p);
    }
    if (isIndeted){
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
    }
}

void parseGenerator(Parser* p){
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    parserConsume(p, TOK_FOR_ASSIGN, NL_FORBIDDEN);
    parseExpression(p, NL_FORBIDDEN);
    parseRangeOp(p);
}

void parseRangeOp(Parser* p){
    // the range operator is 'to'
    if (p->currentToken.type == TOK_KW_TO){
        parserConsume(p, TOK_KW_TO, NL_FORBIDDEN);
        parseExpression(p, NL_OPTIONAL);
        if (p->currentToken.type == TOK_KW_BY)
            parseOptBy(p);
    // the range operator is 'until'
    } else if (p->currentToken.type == TOK_KW_UNTIL){
        parserConsume(p, TOK_KW_UNTIL, NL_FORBIDDEN);
        parseExpression(p, NL_OPTIONAL);
        if (p->currentToken.type == TOK_KW_BY)
            parseOptBy(p);
    } else {
        fprintf(stderr, "Error, expected 'to' or 'until'\n");
        exit(2);
    }
}

void parseOptBy(Parser* p){
    parserConsume(p, TOK_KW_BY, NL_FORBIDDEN);
    parseExpression(p, NL_OPTIONAL);
}

void parseGuards(Parser* p){
    parserConsume(p, TOK_KW_IF, NL_FORBIDDEN);
    parseExpression(p, NL_REQUIRED);
    if (p->currentToken.type == TOK_NEWLINE){
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        if (p->currentToken.type == TOK_KW_IF){
            parseGuards(p);
        }
    }
}

void parseForBody(Parser* p){
    // either it's a multiple line for loop
    if (p->currentToken.type == TOK_NEWLINE){
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        parseStatementList(p);
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
    // or a one line for loop
    } else {
        parseStatement(p);
    }
}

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
    // variable can be assigned a diffferent value
    if (p->currentToken.type == TOK_KW_VAR){
        isMutable = true;
        parserConsume(p, TOK_KW_VAR, NL_FORBIDDEN);
        // value can't be assigned a different value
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
    char* varName = strdup(p->currentToken.value.str);
    if (tableSearch(globalTable, varName) != NULL){
        fprintf(stderr, "Error, variable '%s' already defined\n", varName);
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
        parseValueType(p);
    }
    parserConsume(p, TOK_ASSIGN, NL_FORBIDDEN);
    parseVarValue(p);
}

void parseValueType(Parser* p){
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

void parseId(Parser* p){
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    parseIdTail(p);
}

void parseIdTail(Parser* p){
    // it's either a function call
    if (p->currentToken.type == TOK_L_PARENTHESES){
        parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
        isNewline(p);
        parseArguments(p);
        isNewline(p);
        parserConsume(p, TOK_R_PARENTHESES, NL_REQUIRED);
        // or a variable
    } else if (p->currentToken.type == TOK_ASSIGN){
        parserConsume(p, TOK_ASSIGN, NL_FORBIDDEN);
        parseExpression(p, NL_REQUIRED);
        // or it's just 'x' used in else for example
    } else {
        return;
    }
}

void parseArguments(Parser* p){
    if (p->currentToken.type != TOK_R_PARENTHESES){
        parseExpression(p, NL_OPTIONAL);
        isNewline(p);
        // if it has more than one input parameter
        if (p->currentToken.type == TOK_COMMA){
            parseNextArgument(p);
        }
    }
}

void parseNextArgument(Parser* p){
    parserConsume(p, TOK_COMMA, NL_OPTIONAL);
    isNewline(p);
    if (p->currentToken.type == TOK_R_PARENTHESES) return;
    parseExpression(p, NL_OPTIONAL);
    isNewline(p);
    if (p->currentToken.type == TOK_COMMA){
        parseNextArgument(p);
    }
}

//TODO vratit typ
void parseExpression(Parser* p, nlRule rule){
    // printf("DEBUG: VSTUP DO parseExpression s tokenom ID = %d\n", p->currentToken.type);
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
        if (curr == TOK_ID && !prevOperand){
            if (p->nextToken.type == tokIgnore.type){
                p->nextToken = getNext(p->scanner, NL_OPTIONAL);
            }
            if (p->nextToken.type == TOK_L_PARENTHESES) {
                parserConsume(p, TOK_ID, NL_FORBIDDEN);
                parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
                parseArguments(p);
                parserConsume(p, TOK_R_PARENTHESES, NL_OPTIONAL);
                StackItem E = { .type = nonTerminal, .tokenType = TOK_E };
                push(stack, E);
                prevOperand = true;
                continue;
            }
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
        if (curr == TOK_R_PARENTHESES && parenCount == 0){
            col = indEnd;
        }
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
            fprintf(stderr, "Syntax err on line %d col %d: bad expression.\n", p->currentToken.pos.line, p->currentToken.pos.col);
            exit(2);
        }
    }

    // na zasobniku musi ostat presne: $ E
    if (stack->top != 1 || stack->items[1].type != nonTerminal){
        fprintf(stderr, "Syntax err on line %d col %d: bad expression.\n", p->currentToken.pos.line, p->currentToken.pos.col);
        exit(2);
    }
    stackDtor(stack);
}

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
        case TOK_UNARY_PLUS: case TOK_UNARY_MINUS: case TOK_NOT:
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
            E.tokenType = TOK_E;
            E.type = nonTerminal;
            push(stack, E);
            return;
        }
    // if 2 items were popped, can be E -> +E | -E | !E (unary operators) | () unit return type
    } else if (count == 2){
        StackItem op = items[1];
        StackItem item = items[0];
        if ((op.tokenType == TOK_NOT && item.type == nonTerminal) || 
            (op.tokenType == TOK_UNARY_PLUS && item.type == nonTerminal) ||
            (op.tokenType == TOK_UNARY_MINUS && item.type == nonTerminal) ||
            (op.tokenType == TOK_L_PARENTHESES && item.tokenType == TOK_R_PARENTHESES)){
                StackItem E;
                E.type = nonTerminal;
                E.tokenType = TOK_E;
                push(stack, E);
                return;
        } else {
            fprintf(stderr, "Error, wrong unary expression\n");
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
                E.tokenType = TOK_E;
                E.type = nonTerminal;
                push(stack, E);
        } else if (item3.type == nonTerminal && 
                item2.tokenType == TOK_DOT && 
                item1.tokenType == TOK_ID){
                    StackItem E;
                    E.tokenType = TOK_E;
                    E.type = nonTerminal;
                    push(stack, E);
        } else if (item1.type == nonTerminal && isOperator(item2.tokenType) && 
                item3.type == nonTerminal) {
                    StackItem E;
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
    // (void)argc;
    // (void)argv;
    // // A) Retazenie relacnych operatorov (bez asociativity):
    // // char* input = "import ifj26.*\n@main def run(): Unit =\n  val b = 1 < 2 < 3\n";

    // // B) Dva prikazy na jednom riadku bez ';':
    // char* input = "import ifj26.*\n@main def run(): Unit =\n  val a = 1 val b = 2\n";

    // // C) Nedokonceny vyraz:
    // // char* input = "import ifj26.*\n@main def run(): Unit =\n  val a = 1 +\n";
    // // D) Prazdny blok (v IFJ26 blok nemoze byt prazdny):
    // // char* input = "import ifj26.*\n@main def run(): Unit =\n  if 1 < 2 then\n  else\n    ()\n";

    // char* input2 =
    // "import ifj26.*\n"
    // "@main def run(): Unit =\n"
    // "  val x = -5\n"
    // "  val abs1 = if x < 0 then 0 - x else x\n"
    // "  val abs2 = if x < 0 then\n"
    // "    0 - x\n"
    // "  else\n"
    // "    x\n"
    // "  val v = 10 + (if x < 0 then 1 else 2)\n";

    // char* input3 =
    // "import ifj26.*\n"
    // "@main def run(): Unit =\n"
    // "  for i <- 1 to 10 by 2 do\n"
    // "    print(i)\n"
    // "  for\n"
    // "    j <- 0 until 10\n"
    // "    if j != 3\n"
    // "    if j < 8\n"
    // "  do\n"
    // "    print(j)\n";

    // char* input4 =
    // "import ifj26.*\n"
    // "def inc(x: Int): Int = x + 1\n"
    // "@main def run(): Unit =\n"
    // "  val r = 2 * inc(readInt() + 1)\n"
    // "  print(toStr(r + strLength(subStr(\"abcd\", 1, 3))))\n";

    // char* input5 =
    // "import ifj26.*\n"
    // "@main def run(): Unit =\n"
    // "  val len = \"abc\".length\n"
    // "  val num = pi.floor.toInt\n"
    // "  val s = (1 + 2).toString\n";

    // char* input7 =
    // "import ifj26.*\n"
    // "def params(\n"
    // "  a: Int,\n"
    // "  b: Double,\n"
    // "  ): Unit = ()\n"
    // "@main\n"
    // "def run(): Unit =\n"
    // "  val a = 1; val b = 2\n"
    // "  val c = (\n"
    // "    a + b\n"
    // "    )\n";

    globalTable = tableInit(100);
    currentTable = globalTable;

    // Scanner* scanner = scannerCtor(input5);
    // Parser parser;
    // parserInit(&parser, scanner, NL_OPTIONAL);

    // parseProgram(&parser);
    // printf("Parsing OK!\n");

    // parserFree(&parser);
    // scannerDtor(scanner);
    tableDtor(globalTable);
    return 0;
}
