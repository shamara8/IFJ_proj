/**
 * @file parser.c
 * @brief Parser implementation
 * @author Kristian Dlhos (xdlhosk00), Monika Kanova (xkanovm00)
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "parser.h"
#include "scanner.h"
#include "stack.h"

Token tokIgnore = {TOK_IGNORE, {0, 0}, {NULL}};
bool fileIndented = false;

// clang-format off


// precedence table init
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
// clang-format on

// Inicialize parser
void parserInit(Parser *p, Scanner *s, nlRule rule) {
    p->scanner = s;
    p->currentToken = getNext(s, rule);
    checkTokErr(p->currentToken);
    p->nextToken = tokIgnore;
    p->hasProlog = false;
    p->hasMainFunc = false;
    p->root = NULL;
    p->activeStack = NULL;
}

void prologCheck(Parser *p) {
    while (p->currentToken.type == TOK_NEWLINE) {
        parserAdvance(p, NL_OPTIONAL);
    }
    if (p->currentToken.type == TOK_INDENT) {
        parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        fileIndented = true;
    }
    parserConsume(p, TOK_KW_IMPORT, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_IFJ26, NL_REQUIRED);
    p->hasProlog = true;
}

void checkTokErr(Token t) {
    if (t.type == TOK_ERR) {
        fprintf(stderr, "Lexical err on line %d, col %d\n", t.pos.line, t.pos.col);
        exit(1);
    }
}

// Destructs current token, gets next to current
// TODO check na newline
void parserAdvance(Parser *p, nlRule rule) {
    if (p->currentToken.type == TOK_EOF)
        return;
    tokenDtor(&(p->currentToken));
    // If there is a next token, advance to it, else call scanner.
    if (p->nextToken.type != tokIgnore.type) {
        p->currentToken = p->nextToken;
        p->nextToken = tokIgnore;
    } else {
        p->currentToken = getNext(p->scanner, rule);
        checkTokErr(p->currentToken);
    }
}

// Controls token type and returns error
void parserConsume(Parser *p, tokenType expectedType, nlRule rule) {
    if (p->currentToken.type == expectedType) {
        parserAdvance(p, rule);
    } else {
        fprintf(stderr, "Syntax err on line %d, col %d: expected token %d, but got %d!\n",
                p->currentToken.pos.line, p->currentToken.pos.col, expectedType, p->currentToken.type);

        exit(2);
    }
}

// Free memory
void parserFree(Parser *p) {
    tokenDtor(&(p->currentToken));
    if (p->nextToken.type != tokIgnore.type) {
        tokenDtor(&(p->nextToken));
    }
    if (p->activeStack != NULL) {
        for (int i = 0; i <= p->activeStack->top; i++) {
            if (p->activeStack->items[i].node != NULL) {
                NodeFree(p->activeStack->items[i].node);
            }
        }
        stackDtor(p->activeStack);
        p->activeStack = NULL;
    }
}

// Check if token is really an identifier
static void requireId(Parser *p) {
    if (p->currentToken.type != TOK_ID) {
        fprintf(stderr, "Syntax err on line %d, col %d: expected identifier.\n",
                p->currentToken.pos.line, p->currentToken.pos.col);
        exit(2);
    }
}

// Napr ked po newline od funkcie mame este newline od komentara
static void consumeBlockStart(Parser *p) {
    parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
    while (p->currentToken.type == TOK_NEWLINE) { // preskoč extra NEWLINE od komentára
        parserAdvance(p, NL_OPTIONAL);
    }
    parserConsume(p, TOK_INDENT, NL_OPTIONAL);
}

ASTNode *parseProgram(Parser *p) {
    ASTNode *programNode = nodeNew(nodeProgram, p->currentToken.pos.line, p->currentToken.pos.col);
    p->root = programNode;
    // the program has to start with 'import "ifj26.*"'
    prologCheck(p);
    parseGlobalElementList(p, programNode);
    if (fileIndented) {
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
    }
    parserConsume(p, TOK_EOF, NL_FORBIDDEN);
    return programNode;
}

void isNewline(Parser *p) {
    if (p->currentToken.type == TOK_NEWLINE) {
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
    }
}

// treba nejako spravit ze ak ide napr.: var x = 5; var y = 3 aby to islo, inak nemoze byt ';'
void parseOptSemicolon(Parser *p) {
    if (p->currentToken.type == TOK_SEMICOLON) {
        parserConsume(p, TOK_SEMICOLON, NL_OPTIONAL);
    }
}

void parseGlobalElementList(Parser *p, ASTNode *programNode) {
    // skip newlines between the prolog and the functions / between functions
    while (p->currentToken.type == TOK_NEWLINE) {
        parserAdvance(p, NL_OPTIONAL);
    }
    // can be either a function
    if (p->currentToken.type == TOK_KW_DEF) {
        ListAdd(&programNode->data.program.funcs, parseFunction(p, NL_REQUIRED));
        parseGlobalElementList(p, programNode);
        // or a main function
    } else if (p->currentToken.type == TOK_KW_MAIN) {
        ListAdd(&programNode->data.program.funcs, parseMain(p));
        parseGlobalElementList(p, programNode);
    } else if (p->currentToken.type == TOK_EOF ||
               (fileIndented && p->currentToken.type == TOK_DEDENT)) {
        return;
    } else {
        fprintf(stderr, "Syntax err on line %d, col %d: Expected function definition or EOF.\n",
                p->currentToken.pos.line, p->currentToken.pos.col);
        exit(2);
    }
}

ASTNode *parseMain(Parser *p) {
    ASTNode *mainFunc = nodeNew(nodeFunction, p->currentToken.pos.line, p->currentToken.pos.col);
    mainFunc->data.func.isMain = true;
    parserConsume(p, TOK_KW_MAIN, NL_OPTIONAL);
    isNewline(p);
    parserConsume(p, TOK_KW_DEF, NL_FORBIDDEN);
    /*
     * treba free keby nieco zle to potom do jednej funckie
     */
    requireId(p);
    mainFunc->data.func.name = strdup(p->currentToken.value.str);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    // parsing the rest of the function definition
    parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
    isNewline(p);
    parserConsume(p, TOK_R_PARENTHESES, NL_FORBIDDEN);
    parserConsume(p, TOK_COLON, NL_FORBIDDEN);
    mainFunc->data.func.hasRetType = true;
    mainFunc->data.func.retType = typeUnit;
    parserConsume(p, TOK_KW_UNIT, NL_FORBIDDEN);
    parserConsume(p, TOK_ASSIGN, NL_OPTIONAL);
    mainFunc->data.func.body = parseFunctionBody(p);
    return mainFunc;
}

ASTNode *parseFunction(Parser *p, nlRule rule) {
    (void)rule;
    ASTNode *funcNode = nodeNew(nodeFunction, p->currentToken.pos.line, p->currentToken.pos.col);
    funcNode->data.func.isMain = false;
    parserConsume(p, TOK_KW_DEF, NL_FORBIDDEN);
    requireId(p);
    funcNode->data.func.name = strdup(p->currentToken.value.str);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
    // the function can have no parameters
    if (p->currentToken.type != TOK_R_PARENTHESES) {
        parseParamList(p, funcNode);
    }
    parserConsume(p, TOK_R_PARENTHESES, NL_FORBIDDEN);
    if (p->currentToken.type == TOK_COLON) {
        funcNode->data.func.hasRetType = true;
        funcNode->data.func.retType = parseFunctionReturnType(p);
    } else {
        funcNode->data.func.hasRetType = false;
    }
    parserConsume(p, TOK_ASSIGN, NL_OPTIONAL);
    funcNode->data.func.body = parseFunctionBody(p);
    return funcNode;
}

dataType parseFunctionReturnType(Parser *p) {
    parserConsume(p, TOK_COLON, NL_FORBIDDEN);
    return parseType(p);
}

void parseParamList(Parser *p, ASTNode *funcNode) {
    isNewline(p);
    ASTNode *param = nodeNew(nodeIdent, p->currentToken.pos.line, p->currentToken.pos.col);
    requireId(p);
    param->data.ident.name = strdup(p->currentToken.value.str);
    parserConsume(p, TOK_ID, NL_OPTIONAL);
    isNewline(p);
    param->exprType = parseValueType(p);
    ListAdd(&funcNode->data.func.params, param);
    isNewline(p);
    if (p->currentToken.type == TOK_COMMA) {
        parseParamNext(p, funcNode);
    }
}

void parseParamNext(Parser *p, ASTNode *funcNode) {
    int commaLine = p->currentToken.pos.line;
    parserConsume(p, TOK_COMMA, NL_OPTIONAL);
    isNewline(p);
    if (p->currentToken.type == TOK_R_PARENTHESES && p->currentToken.pos.line > commaLine)
        return;
    ASTNode *param = nodeNew(nodeIdent, p->currentToken.pos.line, p->currentToken.pos.col);
    requireId(p);
    param->data.ident.name = strdup(p->currentToken.value.str);
    parserConsume(p, TOK_ID, NL_OPTIONAL);
    isNewline(p);
    param->exprType = parseValueType(p);
    ListAdd(&funcNode->data.func.params, param);
    if (p->currentToken.type == TOK_COMMA) {
        parseParamNext(p, funcNode);
    }
}

ASTNode *parseFunctionBody(Parser *p) {
    // functions can be multiline
    if (p->currentToken.type == TOK_NEWLINE) {
        // parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        consumeBlockStart(p);
        // parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        ASTNode *block = parseStatementList(p);
        // parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
        return block;
    } else {
        // or single line (def foo(x:int) = x + 5)
        return parseStatement(p);
    }
}

ASTNode *parseStatementList(Parser *p) {
    // while not at the end of the file
    ASTNode *block = nodeNew(nodeBlock, p->currentToken.pos.line, p->currentToken.pos.col);
    while (p->currentToken.type != TOK_DEDENT && p->currentToken.type != TOK_EOF) {
        if (p->currentToken.type == TOK_NEWLINE || p->currentToken.type == TOK_SEMICOLON) {
            parserAdvance(p, NL_OPTIONAL);
            continue;
        }
        ListAdd(&block->data.block.stmts, parseStatement(p));
    }
    return block;
}

ASTNode *parseStatement(Parser *p) {
    if (p->currentToken.type == TOK_NEWLINE) {
        parserAdvance(p, NL_OPTIONAL);
        return NULL;
    }
    if (p->currentToken.type == TOK_EOF || p->currentToken.type == TOK_DEDENT)
        return NULL;
    // calling the relevant functions based on the current token
    switch (p->currentToken.type) {
    case TOK_KW_IF:
        return parseIf(p);
    case TOK_KW_WHILE:
        return parseWhile(p);
    case TOK_KW_FOR:
        return parseFor(p);
    case TOK_KW_RETURN:
        return parseReturnStatement(p);
    case TOK_KW_VAL:
    case TOK_KW_VAR:
        return parseVariable(p);
    case TOK_ID:
        p->nextToken = getNext(p->scanner, NL_OPTIONAL);
        checkTokErr(p->nextToken);
        if (p->nextToken.type == TOK_L_PARENTHESES || p->nextToken.type == TOK_ASSIGN) {
            return parseId(p);
        } else {
            return parseExpression(p, NL_OPTIONAL);
        }
    // if none of the above it's probably just an expression that will probably end in an error
    default:
        return parseExpression(p, NL_OPTIONAL);
    }
}

ASTNode *parseIf(Parser *p) {
    ASTNode *block = nodeNew(nodeIf, p->currentToken.pos.line, p->currentToken.pos.col);
    parserConsume(p, TOK_KW_IF, NL_FORBIDDEN);
    block->data.ifn.cond = parseExpression(p, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_THEN, NL_OPTIONAL);
    block->data.ifn.thenB = parseExpBlock(p);
    block->data.ifn.elseB = parseElse(p);
    return block;
}

ASTNode *parseElse(Parser *p) {
    if (p->currentToken.type == TOK_KW_ELSE) {
        parserConsume(p, TOK_KW_ELSE, NL_OPTIONAL);
        return parseElseBody(p);
    }
    return NULL;
}

ASTNode *parseElseBody(Parser *p) {
    // else if
    if (p->currentToken.type == TOK_KW_IF) {
        return parseIf(p);
        // only else
    } else {
        return parseExpBlock(p);
    }
}

ASTNode *parseExpBlock(Parser *p) {
    // the expression block contains multiple statements or is on a new line
    if (p->currentToken.type == TOK_NEWLINE) {
        // parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        // parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        consumeBlockStart(p);
        ASTNode *block = parseStatementList(p);
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
        return block;
        // the expression block is just one line
    } else {
        return parseExpression(p, NL_OPTIONAL);
    }
}

ASTNode *parseWhile(Parser *p) {
    ASTNode *block = nodeNew(nodeWhile, p->currentToken.pos.line, p->currentToken.pos.col);
    parserConsume(p, TOK_KW_WHILE, NL_FORBIDDEN);
    block->data.whilen.cond = parseExpression(p, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_DO, NL_OPTIONAL);
    block->data.whilen.body = parseWhileBody(p);
    return block;
}

ASTNode *parseWhileBody(Parser *p) {
    if (p->currentToken.type == TOK_NEWLINE) {
        // parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        // parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        consumeBlockStart(p);
        ASTNode *block = parseStatementList(p);
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
        return block;
    } else {
        return parseStatement(p);
    }
}

ASTNode *parseFor(Parser *p) {
    ASTNode *block = nodeNew(nodeFor, p->currentToken.pos.line, p->currentToken.pos.col);
    parserConsume(p, TOK_KW_FOR, NL_OPTIONAL);
    parseForControl(p, block);
    parserConsume(p, TOK_KW_DO, NL_OPTIONAL);
    block->data.forn.body = parseForBody(p);
    return block;
}

void parseForControl(Parser *p, ASTNode *block) {
    // the condition can start on a new line that has to be indented
    bool isIndeted = false;
    if (p->currentToken.type == TOK_NEWLINE) {
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        isIndeted = true;
    }
    parseGenerator(p, block);
    isNewline(p);
    // guards should be on a new line
    if (p->currentToken.type == TOK_KW_IF) {
        parseGuards(p, block);
    }
    if (isIndeted) {
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
    }
}

void parseGenerator(Parser *p, ASTNode *block) {
    requireId(p);
    block->data.forn.var = strdup(p->currentToken.value.str);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    parserConsume(p, TOK_FOR_ASSIGN, NL_FORBIDDEN);
    block->data.forn.from = parseExpression(p, NL_FORBIDDEN);
    parseRangeOp(p, block);
}

void parseRangeOp(Parser *p, ASTNode *block) {
    // the range operator is 'to'
    if (p->currentToken.type == TOK_KW_TO) {
        block->data.forn.isInclusive = true;
        parserConsume(p, TOK_KW_TO, NL_FORBIDDEN);
        block->data.forn.to = parseExpression(p, NL_OPTIONAL);
        if (p->currentToken.type == TOK_KW_BY)
            block->data.forn.step = parseOptBy(p);
        // the range operator is 'until'
    } else if (p->currentToken.type == TOK_KW_UNTIL) {
        block->data.forn.isInclusive = false;
        parserConsume(p, TOK_KW_UNTIL, NL_FORBIDDEN);
        block->data.forn.to = parseExpression(p, NL_OPTIONAL);
        if (p->currentToken.type == TOK_KW_BY)
            block->data.forn.step = parseOptBy(p);
    } else {
        fprintf(stderr, "Error, expected 'to' or 'until'\n");
        exit(2);
    }
}

ASTNode *parseOptBy(Parser *p) {
    parserConsume(p, TOK_KW_BY, NL_FORBIDDEN);
    return parseExpression(p, NL_OPTIONAL);
}

void parseGuards(Parser *p, ASTNode *block) {
    parserConsume(p, TOK_KW_IF, NL_FORBIDDEN);
    ListAdd(&block->data.forn.guards, parseExpression(p, NL_REQUIRED));
    if (p->currentToken.type == TOK_NEWLINE) {
        parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
    }
    if (p->currentToken.type == TOK_KW_IF) {
        parseGuards(p, block);
    }
}

ASTNode *parseForBody(Parser *p) {
    // either it's a multiple line for loop
    if (p->currentToken.type == TOK_NEWLINE) {
        // parserConsume(p, TOK_NEWLINE, NL_OPTIONAL);
        // parserConsume(p, TOK_INDENT, NL_OPTIONAL);
        consumeBlockStart(p);
        ASTNode *block = parseStatementList(p);
        parserConsume(p, TOK_DEDENT, NL_OPTIONAL);
        return block;
        // or a one line for loop
    } else {
        return parseStatement(p);
    }
}

ASTNode *parseReturnStatement(Parser *p) {
    ASTNode *block = nodeNew(nodeReturn, p->currentToken.pos.line, p->currentToken.pos.col);
    parserConsume(p, TOK_KW_RETURN, NL_OPTIONAL);
    block->data.ret.value = parseReturnValue(p);
    return block;
}

ASTNode *parseReturnValue(Parser *p) {
    if (p->currentToken.type == TOK_NEWLINE ||
        p->currentToken.type == TOK_SEMICOLON ||
        p->currentToken.type == TOK_DEDENT) {
        return NULL;
    } else {
        return parseExpression(p, NL_REQUIRED);
    }
}

ASTNode *parseVariable(Parser *p) {
    ASTNode *block = nodeNew(nodeVar, p->currentToken.pos.line, p->currentToken.pos.col);
    // variable can be assigned a diffferent value
    if (p->currentToken.type == TOK_KW_VAR) {
        block->data.var.isMutable = true;
        parserConsume(p, TOK_KW_VAR, NL_FORBIDDEN);
        // value can't be assigned a different value
    } else if (p->currentToken.type == TOK_KW_VAL) {
        block->data.var.isMutable = false;
        parserConsume(p, TOK_KW_VAL, NL_FORBIDDEN);
    } else {
        fprintf(stderr, "Error, expected var or val\n");
        exit(2);
    }
    if (p->currentToken.type != TOK_ID) {
        fprintf(stderr, "Error, expected identifier name\n");
        exit(2);
    }
    block->data.var.name = strdup(p->currentToken.value.str);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    parseVarTail(p, block);
    return block;
}

void parseVarTail(Parser *p, ASTNode *block) {
    if (p->currentToken.type == TOK_COLON) {
        block->data.var.hasDeclType = true;
        block->data.var.declType = parseValueType(p);
    } else {
        block->data.var.hasDeclType = false;
    }
    parserConsume(p, TOK_ASSIGN, NL_FORBIDDEN);
    block->data.var.init = parseVarValue(p);
}

dataType parseValueType(Parser *p) {
    parserConsume(p, TOK_COLON, NL_FORBIDDEN);
    return parseType(p);
}

dataType parseType(Parser *p) {
    switch (p->currentToken.type) {
    case TOK_KW_INT:
        parserAdvance(p, NL_FORBIDDEN);
        return typeInt;
    case TOK_KW_DOUBLE:
        parserAdvance(p, NL_FORBIDDEN);
        return typeDouble;
    case TOK_KW_STRING:
        parserAdvance(p, NL_FORBIDDEN);
        return typeString;
    case TOK_KW_BOOL:
        parserAdvance(p, NL_FORBIDDEN);
        return typeBool;
    case TOK_KW_UNIT:
        parserAdvance(p, NL_FORBIDDEN);
        return typeUnit;
    default:
        fprintf(stderr, "Syntax err on line %d: Expected data type (Int, Double, String, Boolean, Unit).\n",
                p->currentToken.pos.line);
        exit(2);
    }
}

ASTNode *parseVarValue(Parser *p) {
    if (p->currentToken.type == TOK_KW_IF) {
        return parseIfControlExt(p);
    } else {
        return parseExpression(p, NL_REQUIRED);
    }
}

ASTNode *parseIfControlExt(Parser *p) {
    ASTNode *block = nodeNew(nodeIf, p->currentToken.pos.line, p->currentToken.pos.col);
    block->data.ifn.isExpression = true;
    parserConsume(p, TOK_KW_IF, NL_FORBIDDEN);
    block->data.ifn.cond = parseExpression(p, NL_FORBIDDEN);
    parserConsume(p, TOK_KW_THEN, NL_OPTIONAL);
    block->data.ifn.thenB = parseExpBlock(p);
    parserConsume(p, TOK_KW_ELSE, NL_OPTIONAL);
    block->data.ifn.elseB = parseExpBlock(p);
    return block;
}

ASTNode *parseId(Parser *p) {
    int line = p->currentToken.pos.line;
    int col = p->currentToken.pos.col;
    char *name = strdup(p->currentToken.value.str);
    parserConsume(p, TOK_ID, NL_FORBIDDEN);
    return parseIdTail(p, name, line, col);
}

ASTNode *parseIdTail(Parser *p, char *name, int line, int col) {
    // it's either a function call
    if (p->currentToken.type == TOK_L_PARENTHESES) {
        ASTNode *callNode = nodeNew(nodeCall, line, col);
        callNode->data.call.name = name;
        parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
        isNewline(p);
        parseArguments(p, callNode);
        isNewline(p);
        parserConsume(p, TOK_R_PARENTHESES, NL_REQUIRED);
        return callNode;
        // or a variable
    } else if (p->currentToken.type == TOK_ASSIGN) {
        ASTNode *assignNode = nodeNew(nodeAssign, line, col);
        assignNode->data.assign.name = name;
        parserConsume(p, TOK_ASSIGN, NL_FORBIDDEN);
        assignNode->data.assign.value = parseExpression(p, NL_REQUIRED);
        return assignNode;
        // or it's just 'x' used in else for example
    } else {
        ASTNode *identNode = nodeNew(nodeIdent, line, col);
        identNode->data.ident.name = name;
        return identNode;
    }
}

void parseArguments(Parser *p, ASTNode *callNode) {
    if (p->currentToken.type != TOK_R_PARENTHESES) {
        ListAdd(&callNode->data.call.args, parseExpression(p, NL_OPTIONAL));
        isNewline(p);
        // if it has more than one input parameter
        if (p->currentToken.type == TOK_COMMA) {
            parseNextArgument(p, callNode);
        }
    }
}

void parseNextArgument(Parser *p, ASTNode *callNode) {
    int commaLine = p->currentToken.pos.line;
    parserConsume(p, TOK_COMMA, NL_OPTIONAL);
    isNewline(p);
    if (p->currentToken.type == TOK_R_PARENTHESES && p->currentToken.pos.line > commaLine)
        return;
    ListAdd(&callNode->data.call.args, parseExpression(p, NL_OPTIONAL));
    isNewline(p);
    if (p->currentToken.type == TOK_COMMA) {
        parseNextArgument(p, callNode);
    }
}

ASTNode *parseExpression(Parser *p, nlRule rule) {
    (void)rule;
    Stack *stack = stackCtor();
    p->activeStack = stack;
    StackItem dollar = {.type = terminal, .tokenType = TOK_START};
    push(stack, dollar);

    int parenCount = 0;
    bool prevOperand = false; // true ak predchadzajuci token bol operand alebo ')'

    while (true) {
        tokenType curr = p->currentToken.type;

        // newline vnutri zatvoriek ignoruj
        if (curr == TOK_NEWLINE && parenCount > 0) {
            parserAdvance(p, NL_OPTIONAL);
            continue;
        }

        // if ako vyraz = operand
        if (curr == TOK_KW_IF && !prevOperand) {
            // creating an if node
            ASTNode *ifNode = parseIf(p);
            ifNode->data.ifn.isExpression = true;
            StackItem E = {.type = nonTerminal, .tokenType = TOK_E, .node = ifNode};
            push(stack, E);
            prevOperand = true;
            continue;
        }

        // volanie funkcie: ID ( args )
        if (curr == TOK_ID && !prevOperand) {
            if (p->nextToken.type == tokIgnore.type) {
                p->nextToken = getNext(p->scanner, NL_OPTIONAL);
                checkTokErr(p->nextToken);
            }
            if (p->nextToken.type == TOK_L_PARENTHESES) {
                // creating a function call node
                ASTNode *callNode = nodeNew(nodeCall, p->currentToken.pos.line, p->currentToken.pos.col);
                callNode->data.call.name = strdup(p->currentToken.value.str);
                parserConsume(p, TOK_ID, NL_FORBIDDEN);
                parserConsume(p, TOK_L_PARENTHESES, NL_OPTIONAL);
                parseArguments(p, callNode);
                parserConsume(p, TOK_R_PARENTHESES, NL_OPTIONAL);
                StackItem E = {.type = nonTerminal, .tokenType = TOK_E, .node = callNode};
                push(stack, E);
                prevOperand = true;
                continue;
            }
        }

        // unarne +/-
        if (!prevOperand) {
            if (curr == TOK_PLUS)
                curr = TOK_UNARY_PLUS;
            if (curr == TOK_MINUS)
                curr = TOK_UNARY_MINUS;
        }

        StackItem *topTerminal = getTopTerminal(stack);
        int col = getPrecedenceIndex(curr);
        int row = getPrecedenceIndex(topTerminal->tokenType);

        // ')' na hlbke 0 patri volajucemu (koniec argumentov), nie vyrazu
        if (curr == TOK_R_PARENTHESES && parenCount == 0) {
            col = indEnd;
        }
        if (row == indEnd && col == indEnd)
            break;
        char action = precedenceTable[row][col];

        if (action == '<' || action == '=') {
            if (action == '<')
                insertShift(stack);
            // if curr is a literal, create a literal node in the tree
            ASTNode *termNode = NULL;
            int linePos = p->currentToken.pos.line;
            int colPos = p->currentToken.pos.col;
            if (curr == TOK_INT) {
                termNode = nodeNew(nodeLiteral, linePos, colPos);
                termNode->exprType = typeInt;
                termNode->data.lit.intVal = p->currentToken.value.numI;
            } else if (curr == TOK_DOUBLE) {
                termNode = nodeNew(nodeLiteral, linePos, colPos);
                termNode->exprType = typeDouble;
                termNode->data.lit.doubleVal = p->currentToken.value.numD;
            } else if (curr == TOK_STRING) {
                termNode = nodeNew(nodeLiteral, linePos, colPos);
                termNode->exprType = typeString;
                termNode->data.lit.strVal = strdup(p->currentToken.value.str);
            } else if (curr == TOK_KW_TRUE || curr == TOK_KW_FALSE) {
                termNode = nodeNew(nodeLiteral, linePos, colPos);
                termNode->exprType = typeBool;
                termNode->data.lit.boolVal = (curr == TOK_KW_TRUE);
            } else if (curr == TOK_ID) {
                // if curr is an ID, create id node
                termNode = nodeNew(nodeIdent, linePos, colPos);
                termNode->data.ident.name = strdup(p->currentToken.value.str);
            }
            StackItem item = {.type = terminal, .tokenType = curr, .node = termNode};
            push(stack, item);

            // zatvorky pocitaj len pri shifte
            if (curr == TOK_L_PARENTHESES)
                parenCount++;
            if (curr == TOK_R_PARENTHESES)
                parenCount--;
            prevOperand = (getPrecedenceIndex(curr) == indIdVal || curr == TOK_R_PARENTHESES);

            parserAdvance(p, NL_OPTIONAL);
        } else if (action == '>') {
            reduceRule(stack);
        } else {
            fprintf(stderr, "Syntax err on line %d col %d: bad expression.\n", p->currentToken.pos.line, p->currentToken.pos.col);
            exit(2);
        }
    }

    // na zasobniku musi ostat presne: $ E
    if (stack->top != 1 || stack->items[1].type != nonTerminal) {
        fprintf(stderr, "Syntax err on line %d col %d: bad expression.\n", p->currentToken.pos.line, p->currentToken.pos.col);
        exit(2);
    }
    ASTNode *result = stack->items[1].node;
    p->activeStack = NULL;
    stackDtor(stack);
    return result;
}

int getPrecedenceIndex(tokenType type) {
    switch (type) {
    case TOK_DOT:
        return indDot;
    case TOK_MUL:
    case TOK_DIV:
        return indMulDiv;
    case TOK_PLUS:
    case TOK_MINUS:
        return indPlusMinus;
    case TOK_LT:
    case TOK_LE:
    case TOK_GT:
    case TOK_GE:
        return indRel;
    case TOK_EQ:
    case TOK_NEQ:
        return indEqNoteq;
    case TOK_AND:
        return indAnd;
    case TOK_OR:
        return indOr;
    case TOK_UNARY_PLUS:
    case TOK_UNARY_MINUS:
    case TOK_NOT:
        return indUnary;
    case TOK_L_PARENTHESES:
        return indLPara;
    case TOK_R_PARENTHESES:
        return indRPara;
    case TOK_ID:
    case TOK_INT:
    case TOK_DOUBLE:
    case TOK_STRING:
    case TOK_KW_TRUE:
    case TOK_KW_FALSE:
        return indIdVal;
    case TOK_START:
        return indEnd;
    default:
        return indEnd;
    }
}

bool isOperator(tokenType type) {
    switch (type) {
    case TOK_PLUS:
    case TOK_MINUS:
    case TOK_MUL:
    case TOK_DIV:
    case TOK_LT:
    case TOK_LE:
    case TOK_GT:
    case TOK_GE:
    case TOK_EQ:
    case TOK_NEQ:
    case TOK_AND:
    case TOK_OR:
        return true;
    default:
        return false;
    }
}

void reduceRule(Stack *stack) {
    StackItem items[STACK_MAX_SIZE];
    int count = 0;
    // popping from the stack until i get to the shift '<'
    while (stack->top >= 0 && stack->items[stack->top].type != shift) {
        items[count++] = pop(stack);
    }
    // if shift is the next character remove it
    if (stack->top >= 0 && stack->items[stack->top].type == shift) {
        pop(stack);
    }
    // if 1 item was popped, can only be 'i' : E -> i
    if (count == 1) {
        StackItem item = items[0];
        if (item.tokenType == TOK_ID || item.tokenType == TOK_INT ||
            item.tokenType == TOK_DOUBLE || item.tokenType == TOK_STRING ||
            item.tokenType == TOK_KW_TRUE || item.tokenType == TOK_KW_FALSE) {
            StackItem E = {.tokenType = TOK_E, .type = nonTerminal, .node = item.node};
            push(stack, E);
            return;
        }
        // if 2 items were popped, can be E -> +E | -E | !E (unary operators) | () unit return type
    } else if (count == 2) {
        StackItem op = items[1];
        StackItem item = items[0];
        if ((op.tokenType == TOK_NOT && item.type == nonTerminal) ||
            (op.tokenType == TOK_UNARY_PLUS && item.type == nonTerminal) ||
            (op.tokenType == TOK_UNARY_MINUS && item.type == nonTerminal)) {
            // creating a unary node
            ASTNode *unNode = nodeNew(nodeUnOp, 0, 0);
            unNode->data.un.op = op.tokenType;
            unNode->data.un.operand = item.node;
            StackItem E = {.tokenType = TOK_E, .type = nonTerminal, .node = unNode};
            push(stack, E);
        } else if (op.tokenType == TOK_L_PARENTHESES && item.tokenType == TOK_R_PARENTHESES) {
            // creating a unit node
            ASTNode *unitNode = nodeNew(nodeLiteral, 0, 0);
            unitNode->exprType = typeUnit;
            StackItem E = {.tokenType = TOK_E, .type = nonTerminal, .node = unitNode};
            push(stack, E);
            return;
        } else {
            fprintf(stderr, "Error, wrong unary expression\n");
            exit(2);
        }
        // if 3 items were popped, can be E -> (E) | E.id | E op E
    } else if (count == 3) {
        StackItem item1 = items[0];
        StackItem item2 = items[1];
        StackItem item3 = items[2];
        if (item3.tokenType == TOK_L_PARENTHESES &&
            item2.type == nonTerminal &&
            item1.tokenType == TOK_R_PARENTHESES) {
            // only need the item not the parantheses
            StackItem E = {.tokenType = TOK_E, .type = nonTerminal, .node = item2.node};
            push(stack, E);
        } else if (item3.type == nonTerminal &&
                   item2.tokenType == TOK_DOT &&
                   item1.tokenType == TOK_ID) {
            ASTNode *binNode = nodeNew(nodeBinOp, 0, 0);
            binNode->data.bin.op = item2.tokenType;
            binNode->data.bin.left = item3.node;
            binNode->data.bin.right = item1.node;
            StackItem E = {.tokenType = TOK_E, .type = nonTerminal, .node = binNode};
            push(stack, E);
        } else if (item1.type == nonTerminal && isOperator(item2.tokenType) &&
                   item3.type == nonTerminal) {
            // creating a binary node
            ASTNode *binNode = nodeNew(nodeBinOp, 0, 0);
            binNode->data.bin.op = item2.tokenType;
            binNode->data.bin.left = item3.node;
            binNode->data.bin.right = item1.node;
            StackItem E = {.tokenType = TOK_E, .type = nonTerminal, .node = binNode};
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

// int main(int argc, char** argv){
//     return 0;
// }