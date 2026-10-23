#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scanner.h"



Scanner* scannerCtor(char* in){
    Scanner* scanner = malloc(sizeof(Scanner));

    scanner->state          = waitIndent; // Start in waitIndent state to handle indentation at the beginning of the input
    scanner->in             = in;
    scanner->inPos          = 0;
    scanner->cur            = in[scanner->inPos++];
    scanner->next           = in[scanner->inPos++];
    scanner->advance        = false;
    scanner->curPos.col     = 1;
    scanner->curPos.line    = 1;
    scanner->tokenPos       = scanner->curPos;
    scanner->tokenMaxCount  = 256;
    scanner->tempToken      = malloc(scanner->tokenMaxCount * sizeof(char));
    scanner->tempToken[0]   = '\0';
    scanner->tempTokenCount = 0;
    scanner->currentIndent  = 0;
    scanner->lineStartCount = 0;
    scanner->lineStart      = true;
    scanner->parenDepth     = 0;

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

void tokenDtor(Token token){
    if(token.value.str != NULL){
        free(token.value.str);
    }
    return;
}

//!!!DANGER!!!: If the token is a string or identifier, this function creates a copy of the temporary token, therefore new allocated memory is created. This memory must be freed after use to avoid memory leaks.
Token processToken(Scanner* scanner, tokenType type){
    Token token;
    token.type = type;
    token.pos  = scanner->tokenPos;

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
        scanner->curPos.line++;
        scanner->curPos.col = 0;
    } else if (next != '\0'){
        scanner->curPos.col++;
    }

    if(scanner->in[scanner->inPos] == '\0'){
        scanner->next = '\0';
        return next;
    } else {
        scanner->next = scanner->in[scanner->inPos++];
    }

    return next;
}

void addCurToTempToken(Scanner* scanner){
    if(scanner->tempTokenCount + 1 >= scanner->tokenMaxCount){
        scanner->tokenMaxCount *= 2;
        scanner->tempToken = realloc(scanner->tempToken, scanner->tokenMaxCount * sizeof(char));
    }
    scanner->tempToken[scanner->tempTokenCount++] = scanner->cur;
    scanner->tempToken[scanner->tempTokenCount] = '\0';
    return;
}

Token getNext(Scanner* scanner){
    Token token;
    scanner->tokenPos = scanner->curPos;
    while(true){
        if (scanner->advance) {
            scanner->cur = getNextChar(scanner);
        } else {
            scanner->advance = true;
        }

        switch(scanner->state){
            case start:
                scanner->tokenPos = scanner->curPos;
                switch(scanner->cur){
                    // single character symbols
                    case '&': case '^': case '*': case '#': case '@': case '+':
                    case '-': case ':': case ';': case '%': case ',': case '\'':
                        tokenType symbolTokenType = getSymbolTokenType(scanner->tempToken);
                        token = processToken(scanner, symbolTokenType);
                        
                        return(token);
                        break;
                    
                    case '(': case '{': case '[':
                        scanner->parenDepth++; // Increment depth for opening parentheses, brackets, and braces

                        tokenType symbolTokenType = getSymbolTokenType(scanner->tempToken);
                        token = processToken(scanner, symbolTokenType);
                        
                        return(token);
                        break;

                    case ')': case '}': case ']':
                        scanner->parenDepth--; // Decrement depth for closing parentheses, brackets, and braces

                        tokenType symbolTokenType = getSymbolTokenType(scanner->tempToken);
                        token = processToken(scanner, symbolTokenType);
                        
                        return(token);
                        break;
                    
                    case '!':
                        // if the next character is '=', wait for it, else return an error
                        if(scanner->next == '='){
                            scanner->state = waitEx;
                            break;
                        }
                        token = processToken(scanner, TOK_ERR);

                        return(token);
                        break;

                    case '<':
                        if(scanner->next == '='){
                            scanner->state = waitLT;
                            break;
                        }
                        token = processToken(scanner, TOK_LT);

                        return(token);
                        break;

                    case '>':
                        if(scanner->next == '='){
                            scanner->state = waitGT;
                            break;
                        }
                        token = processToken(scanner, TOK_GT);

                        return(token);
                        break;
                    
                    case '=':
                        if(scanner->next == '='){
                            scanner->state = waitEq;
                            break;
                        }
                        token = processToken(scanner, TOK_ASSIGN);

                        return(token);
                        break;
                    
                    case '"':
                        // addCurToTempToken(scanner);
                        scanner->state = stringWait;
                        break;
                    
                    case '/':
                        scanner->state = commentWait;
                        break;
                    
                    case '.':
                        addCurToTempToken(scanner);
                        scanner->state = doubleLoop;
                        break;
                    
                    case '0':
                        addCurToTempToken(scanner);
                        scanner->state = zeroWait;
                        break;

                    case '\t': case ' ': case '\r':
                        break;

                    case '\n':
                        scanner->state = waitIndent;
                        scanner->lineStart = true; // Set lineStart to true after a newline
                        scanner->lineStartCount = 0; // Reset lineStartCount after a newline
                        
                        if (scanner->parenDepth > 0) {
                            break; // ignore newlines inside parentheses, brackets, and braces
                        }
                        
                        token = processToken(scanner, TOK_NEWLINE);
                        return(token);
                        break;

                    case '\0':
                        token = processToken(scanner, TOK_EOF);
                        scanner->lineStart = true; // Reset lineStart for the next line
                        return(token);
                        break;

                    default:
                        
                        if(isalpha(scanner->cur) || scanner->cur == '_'){
                            addCurToTempToken(scanner);
                            scanner->state = idLoop;
                            break;
                        }

                        if(isdigit(scanner->cur) && scanner->cur != '0'){
                            addCurToTempToken(scanner);
                            scanner->state = integerLoop;
                            break;
                        }
                }
                break;
            case waitIndent:
                scanner->tokenPos = scanner->curPos;
                switch(scanner->cur){
                    case ' ':
                        scanner->lineStartCount++;
                        break;
                    case '\t':
                        if (scanner->lineStart){
                            token = processToken(scanner, TOK_ERR); // Error: Tabs are not allowed for indentation
                            return(token);
                        }
                        break;
                    case '\n':
                        // Empty line, reset lineStartCount and continue waiting for indentation
                        scanner->lineStartCount = 0;
                        break;
                    default:
                        scanner->advance = false; // Do not advance, since no character is processed here
                        scanner->lineStart = false; // Reset lineStart since we are no longer at the start of a line

                        if (scanner->parenDepth > 0){
                            if (scanner->lineStartCount <= scanner->currentIndent){
                                token = processToken(scanner, TOK_ERR); // Error: Dedentation inside parentheses, brackets, or braces
                                return token;
                            }
                            scanner->state = start;
                            break;
                        }
                        if (scanner->lineStartCount > scanner->currentIndent) { // Indentation
                            scanner->currentIndent = scanner->lineStartCount;
                            scanner->lineStartCount = 0; // Reset lineStartCount after processing indentation
                            
                            token = processToken(scanner, TOK_INDENT);
                            return(token);
                        } 
                        else if (scanner->lineStartCount < scanner->currentIndent) { // Dedentation
                            scanner->currentIndent = scanner->lineStartCount;
                            scanner->lineStartCount = 0; // Reset lineStartCount after processing dedentation
                            
                            token = processToken(scanner, TOK_DEDENT);
                            return(token);
                        } else {
                            // No change in indentation, continue scanning
                            scanner->state = start;
                            break;
                        }
                }
                break;
            case waitEq:
                switch (scanner->cur){
                    case '=':
                        token = processToken(scanner, TOK_EQ);
                        scanner->state = start;
                        return(token);
                        break;
                    default:
                        token = processToken(scanner, TOK_ASSIGN);
                        scanner->state = start;
                        scanner->advance = false; // Do not advance, since the current character is not part of the token
                        return(token);
                        break;
                }
                break;
            case waitEx:
                switch (scanner->cur){
                    case '=':
                        token = processToken(scanner, TOK_NEQ);
                        scanner->state = start;
                        return(token);
                        break;
                    default:
                        token = processToken(scanner, TOK_ERR);
                        scanner->state = start;
                        scanner->advance = false; // Do not advance, since the current character is not part of the token
                        return(token);
                        break;
                }
                break;
            case waitLT:
                switch (scanner->cur){
                    case '=':
                        token = processToken(scanner, TOK_LE);
                        scanner->state = start;
                        return(token);
                        break;
                    default:
                        token = processToken(scanner, TOK_LT);
                        scanner->state = start;
                        scanner->advance = false; // Do not advance, since the current character is not part of the token
                        return(token);
                        break;
                }
                break;
            case waitGT:
                switch (scanner->cur){
                    case '=':
                        token = processToken(scanner, TOK_GE);
                        scanner->state = start;
                        return(token);
                        break;
                    default:
                        token = processToken(scanner, TOK_GT);
                        scanner->state = start;
                        scanner->advance = false; // Do not advance, since the current character is not part of the token
                        return(token);
                        break;
                }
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
