#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scanner.h"



Scanner* scannerCtor(char* in){
    Scanner* scanner = malloc(sizeof(Scanner));

    scanner->state          = start;
    scanner->in             = in;
    scanner->inPos          = 0;
    scanner->next           = in[scanner->inPos++];
    scanner->pos.col        = 1;
    scanner->pos.line       = 1;
    scanner->tokenMaxCount  = 256;
    scanner->tempToken      = malloc(scanner->tokenMaxCount * sizeof(char));
    scanner->tempToken[0]   = '\0';
    scanner->tempTokenCount = 0;

    //#TODO

    return scanner;
}


void scannerDtor(Scanner* scanner){
    if(scanner != NULL){
        if(scanner->tempToken != NULL)
            free(scanner->tempToken);
        free(scanner);
    }
    return;
}

//!!!DANGER!!!: If the token is a string or identifier, this function creates a copy of the temporary token, therefore new allocated memory is created. This memory must be freed after use to avoid memory leaks.
Token processToken(Scanner* scanner, tokenType type){
    Token token;
    token.type = type;
    
    token.pos = scanner->pos;
    token.pos.col -= scanner->tempTokenCount;

    switch(type){
        case TOK_INT:
            token.value.numI = atoi(scanner->tempToken);
            break;
        case TOK_DOUBLE:
            token.value.numD = atof(scanner->tempToken);
            break;
        case TOK_STRING:
        case TOK_ID:
            token.value.str = strdup(scanner->tempToken);
            break;
        default:
            break;
    }

    scanner->tempTokenCount = 0;
    scanner->tempToken[0] = '\0';

    return token;
}

tokenType getSymbolTokenType(char* token){
    int symbolCount = sizeof(symbols) / sizeof(TokenAssign);
    for(int i = 0; i < symbolCount; i++){
        if(strcmp(symbols[i].name, token) == 0){
            return symbols[i].type;
        }
    }
    return TOK_ERR;
}

char getNextChar(Scanner* scanner){
    char next = scanner->next;
    
    if(next == '\n'){
        scanner->pos.line++;
        scanner->pos.col = 0;
    } else if (next != '\0'){
        scanner->pos.col++;
    }

    if(scanner->in[scanner->inPos] == '\0'){
        scanner->next = '\0';
        return next;
    } else {
        scanner->next = scanner->in[scanner->inPos++];
    }

    return next;
}

void addCurToTempToken(Scanner* scanner, char cur){
    if(scanner->tempTokenCount + 1 >= scanner->tokenMaxCount){
        scanner->tokenMaxCount *= 2;
        scanner->tempToken = realloc(scanner->tempToken, scanner->tokenMaxCount * sizeof(char));
    }
    scanner->tempToken[scanner->tempTokenCount++] = cur;
    scanner->tempToken[scanner->tempTokenCount] = '\0';
    return;
}

//#TODO: poriesit aby dalo error pri nespravnom indentovani
Token getNext(Scanner* scanner){
    Token token;
    while(true){
        char cur = getNextChar(scanner);

        switch(scanner->state){
            case start:
                switch(cur){
                    // single character symbols
                    case '(': case ')': case '{': case '}': case '[': case ']':
                    case '&': case '^': case '*': case '#': case '@': case '+':
                    case '-': case ':': case ';': case '%': case ',': case '\'':
                        addCurToTempToken(scanner, cur);

                        tokenType symbolTokenType = getSymbolTokenType(scanner->tempToken);
                        token = processToken(scanner, symbolTokenType);
                        
                        return(token);
                        break;
                    
                    case '!':
                        // if the next character is '=', wait for it, else return an error
                        addCurToTempToken(scanner, cur);
                        if(scanner->next == '='){
                            scanner->state = waitEx;
                            break;
                        }
                        token = processToken(scanner, TOK_ERR);

                        return(token);
                        break;

                    case '<':
                        addCurToTempToken(scanner, cur);
                        if(scanner->next == '='){
                            scanner->state = waitLT;
                            break;
                        }
                        token = processToken(scanner, TOK_LT);

                        return(token);
                        break;

                    case '>':
                    addCurToTempToken(scanner, cur);
                        if(scanner->next == '='){
                            scanner->state = waitGT;
                            break;
                        }
                        token = processToken(scanner, TOK_GT);

                        return(token);
                        break;
                    
                    case '=':
                        addCurToTempToken(scanner, cur);
                        if(scanner->next == '='){
                            scanner->state = waitEq;
                            break;
                        }
                        token = processToken(scanner, TOK_ASSIGN);

                        return(token);
                        break;
                    
                    case '\"': //??????? ma tu byt " alebo \"
                        // addCurToTempToken(scanner, cur);
                        scanner->state = stringWait;
                        break;
                    
                    case '/':
                        scanner->state = commentWait;
                        break;
                    
                    case '.':
                        addCurToTempToken(scanner, cur);
                        scanner->state = doubleLoop;
                        break;
                    
                    case '0':
                        addCurToTempToken(scanner, cur);
                        scanner->state = zeroWait;
                        break;

                    default:
                        
                        if(isalpha(cur) || cur == '_'){
                            addCurToTempToken(scanner, cur);
                            scanner->state = idLoop;
                            break;
                        }

                        if(isdigit(cur) && cur != '0'){
                            addCurToTempToken(scanner, cur);
                            scanner->state = integerLoop;
                            break;
                        }

                        if(cur == '\0'){
                            token = processToken(scanner, TOK_EOF);
                            return(token);
                        }
                        break;

                    //#TODO
                }
                break;
            case waitEq:
                //#TODO
                break;
            case waitEx:
                //#TODO
                break;
            case waitLT:
                //#TODO
                break;
            case waitGT:
                //#TODO
                break;
            case stringWait:
                //#TODO
                break;
            case stringLoop:
                //#TODO
                break;
            case stringLoopMultiline:
                //#TODO
                break;
            case stringEscSeq:
                //#TODO
                break;
            case commentWait:
                //#TODO
                break;
            case commentLoop:
                //#TODO
                break;
            case commentBlockLoop:
                //#TODO
                break;
            case commentBlockWaitAsterisk:
                //#TODO
                break;
            case commentBlockWaitSlash:
                //#TODO
                break;
            case integerLoop:
                //#TODO
                break;
            case doubleLoop:
                //#TODO
                break;
            case expStart:
                //#TODO
                break;
            case expSign:
                //#TODO
                break;
            case expLoop:
                //#TODO
                break;
            case zeroWait:
                //#TODO
                break;
            case idLoop:
                //#TODO
                break;
            default:
                //#TODO
                break;
        }
    }
}
