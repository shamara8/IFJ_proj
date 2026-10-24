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
    scanner->commentDepth   = 0;
    scanner->commentNewline = false;
    scanner->doubleLength   = -1;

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

void tokenDtor(Token* token){
    if(token->type == TOK_STRING || token->type == TOK_ID){
        if(token->value.str != NULL){
            free(token->value.str);
        }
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

tokenType getIdTokenType(char* token){
    int keywordCount = sizeof(keywords) / sizeof(TokenAssign);
    for(int i = 0; i < keywordCount; i++){
        if(strcmp(keywords[i].name, token) == 0){
            return keywords[i].type;
        }
    }
    return TOK_ID;
}

bool checkIdUnderscore(char* token, int len){
    for(int i = 0; i < len; i++){
        if(token[i] != '_')
            return false;
    }
    return true;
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
            // Start state, where tokens start to be processeed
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
                        scanner->state = numberLoop;
                        scanner->doubleLength = 0;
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
                            scanner->state = numberLoop;
                            scanner->doubleLength = -1;
                            break;
                        }

                        token = processToken(scanner, TOK_ERR);
                        return(token);
                }
                break;

            // Handle indentation and dedentation after a newline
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
                                return(token);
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

            // Handle multi-character symbols and operators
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

            // Handle string start with multiple quotes and escape sequences
            case stringWait:
                switch (scanner->cur){
                    case '"':
                        if(scanner->next == '"'){
                            scanner->cur = getNextChar(scanner);
                            
                            scanner->state = stringLoopMultiline;
                            break;
                        }

                        scanner->state = start;
                        token = processToken(scanner, TOK_STRING);
                        return(token);
                        break;
                    case '\\':
                        // addCurToTempToken(scanner);
                        scanner->state = stringEscSeq;
                        break;
                    case '\0':
                        token = processToken(scanner, TOK_ERR);
                        return(token);
                        break;
                    default:
                        addCurToTempToken(scanner);
                        scanner->state = stringLoop;
                        break;
                }
                break;
            
            // Handle the body of the strign, with escape sequences
            case stringLoop:
                switch (scanner->cur){
                    case '"':
                        scanner->state = start;
                        token = processToken(scanner, TOK_STRING);
                        return(token);
                        break;
                    case '\\':
                        scanner->state = stringEscSeq;
                        break;
                    case '\0': case '\n':
                        token = processToken(scanner, TOK_ERR);
                        return(token);
                        break;
                    default:
                        addCurToTempToken(scanner);
                        break;
                }
                break;
            
            // Handle the body of the multilien string (escape sequences ignored)
            case stringLoopMultiline:
                switch (scanner->cur){
                    case '"':
                        if(scanner->tempTokenCount > 0 &&
                           scanner->next == '"' &&
                           scanner->tempToken[scanner->tempTokenCount - 1] == '"'){
                            
                            scanner->tempTokenCount--;
                            scanner->cur = getNextChar(scanner);
                            
                            scanner->state = start;
                            token = processToken(scanner, TOK_STRING);
                            return(token);
                            break;
                        }
                        addCurToTempToken(scanner);
                        break;
                    case '\0':
                        token = processToken(scanner, TOK_ERR);
                        return(token);
                        break;
                    default:
                        addCurToTempToken(scanner);
                        break;
                }
                break;

            // Handle escape sequences in strings
            case stringEscSeq:
                switch (scanner->cur){
                    case 'n': case 'r': case 't': case '"': case '\\':
                        scanner->cur = (scanner->cur == 'n') ? '\n' :
                                       (scanner->cur == 'r') ? '\r' :
                                       (scanner->cur == 't') ? '\t' :
                                       (scanner->cur == '"') ? '"'  : '\\';
                        addCurToTempToken(scanner);
                        scanner->state = stringLoop;
                        break;
                    default:
                        token = processToken(scanner, TOK_ERR);
                        return(token);
                        break;
                }
                break;

            // Handle comments - got '/' and waiting for '/' or '*'
            case commentWait:
                switch (scanner->cur){
                    case '/':
                        scanner->state = commentLoop;
                        break;
                    case '*':
                        scanner->commentDepth++; // Increment depth for nested block comments
                        scanner->state = commentBlockLoop;
                        break;
                    default:
                        scanner->state = start;
                        scanner->advance = false;
                        
                        token = processToken(scanner, TOK_DIV);
                        return(token);
                        break;
                }
                break;
            
            // Handle single-line comments - got '//' and waiting for comment or newline
            case commentLoop:
                switch (scanner->cur){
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
                        break; // Ignore all other characters in single-line comments
                }
                break;

            // Handle multi-line comments - got '/*' and waiting for comment or '*/'
            case commentBlockLoop:
                switch(scanner->cur){
                    case '*':
                        scanner->state = commentBlockWaitAsterisk;
                        break;
                    case '/':
                        scanner->state = commentBlockWaitSlash;
                        break;
                    case '\n':
                        scanner->commentNewline = true; // Set the flag to indicate a newline was encountered
                        break;
                    case '\0':
                        token = processToken(scanner, TOK_ERR);
                        return(token);
                        break;
                    default:
                        break; // Ignore all other characters in block comments
                }
                break;
            
            // Handle multi-line comments - got '*' and waiting for '/'
            case commentBlockWaitAsterisk:
                switch(scanner->cur){
                    case '/':
                        scanner->commentDepth--; // Decrement depth for closing block comment
                        if(scanner->commentDepth == 0){
                            scanner->state = start; // Exit block comment state if depth is 0
                            if(scanner->commentNewline){ // If a newline was encountered inside the comment, return a TOK_NEWLINE token
                                scanner->commentNewline = false; // Reset the flag after processing the newline
                                
                                scanner->state = waitIndent;
                                scanner->lineStart = true;
                                scanner->lineStartCount = 0;

                                if (scanner->parenDepth > 0) {
                                    break; // ignore newlines inside parentheses, brackets, and braces
                                }

                                token = processToken(scanner, TOK_NEWLINE);
                                return(token);
                            }
                            break;
                        } else {
                            scanner->state = commentBlockLoop; // Return to the main block comment loop if still inside nested comments
                        }
                        break;
                    case '*':
                        break;
                    case '\n':
                        scanner->commentNewline = true; // Set the flag to indicate a newline was encountered
                        scanner->state = commentBlockLoop;
                        break;
                    case '\0':
                        token = processToken(scanner, TOK_ERR);
                        return(token);
                        break;
                    default:
                        scanner->state = commentBlockLoop; // Return to the main block comment loop
                        break;
                }
                break;

            // Handle multi-line comments - got '/' and waiting for '*'
            case commentBlockWaitSlash:
                switch(scanner->cur){
                    case '*':
                        scanner->commentDepth++; // Increment depth for nested block comments
                        scanner->state = commentBlockLoop; // Return to the main block comment loop
                        break;
                    case '/':
                        break;
                    case '\n':
                        scanner->commentNewline = true; // Set the flag to indicate a newline was encountered
                        scanner->state = commentBlockLoop;
                        break;
                    case '\0':
                        token = processToken(scanner, TOK_ERR);
                        return(token);
                        break;
                    default:
                        scanner->state = commentBlockLoop; // Return to the main block comment loop
                        break;
                }
                break;

            // Handle integers, or floating-point numbers if an '.' is accepted
            case numberLoop:
                switch(scanner->cur){
                    case '.':
                        addCurToTempToken(scanner);
                        if(scanner->doubleLength >= 0){
                            token = processToken(scanner, TOK_ERR);
                            return(token);
                        }
                        scanner->doubleLength++;
                        break;
                    case 'e': case 'E':
                        addCurToTempToken(scanner);
                        scanner->state = expStart;
                        break;
                    default:
                        if(isdigit(scanner->cur)){
                            if (scanner->doubleLength != -1) {
                                scanner->doubleLength++;
                            }
                            addCurToTempToken(scanner);
                        } else if (scanner->cur == '_') {
                            scanner->state = numberLoopAfterUnderscore;
                            break;
                        } else {
                            if(scanner->doubleLength == 0){
                                token = processToken(scanner, TOK_ERR);
                                return(token);
                            } else if (scanner->doubleLength >= 1){
                                token = processToken(scanner, TOK_DOUBLE);
                            } else {
                                token = processToken(scanner, TOK_INT);
                            }
                            scanner->state = start;
                            scanner->advance = false; // Do not advance, since the current character is not part of the token
                            return(token);
                        }
                        break;
                }
                break;
            
            // Handle numbers after an underscore in a number
            case numberLoopAfterUnderscore:
                if(isdigit(scanner->cur)){
                    addCurToTempToken(scanner);
                    scanner->state = numberLoop;
                } else {
                    token = processToken(scanner, TOK_ERR);
                    return(token);
                }
                break;

            // Start of exponent part of a number, after 'e' or 'E' is accepted
            case expStart:
                switch(scanner->cur){
                    case '+': case '-':
                        addCurToTempToken(scanner);
                        scanner->state = expSign;
                        break;
                    default:
                        if(isdigit(scanner->cur)){
                            addCurToTempToken(scanner);
                            scanner->state = expLoop;
                        } else {
                            token = processToken(scanner, TOK_ERR);
                            return(token);
                        }
                        break;
                }
                break;
            
            // Only accept digits after '+' or '-' in the exponent part of a number
            case expSign:
                if(isdigit(scanner->cur)){
                    addCurToTempToken(scanner);
                    scanner->state = expLoop;
                } else {
                    token = processToken(scanner, TOK_ERR);
                    return(token);
                }
                break;
            
            // Handle exponent numbers (integers and floating-point numbers)
            case expLoop:
                if(isdigit(scanner->cur)){
                    addCurToTempToken(scanner);
                } else if (scanner->cur == '_') {
                    scanner->state = expLoopAfterUnderscore;
                } else {
                    token = processToken(scanner, TOK_DOUBLE);
                    scanner->state = start;
                    scanner->advance = false; // Do not advance, since the current character is not part of the token
                    return(token);
                }
                break;
            
            // Handle exponent numbers after an underscore in the exponent part of a number
            case expLoopAfterUnderscore:
                if(isdigit(scanner->cur)){
                    addCurToTempToken(scanner);
                    scanner->state = expLoop;
                } else {
                    token = processToken(scanner, TOK_ERR);
                    return(token);
                }
                break;

            // Handle numbers starting with '0' (cant be integer-only, either floating-point or exponent)
            case zeroWait:
                switch(scanner->cur){
                    case '.':
                        addCurToTempToken(scanner);
                        scanner->doubleLength = 0;
                        scanner->state = numberLoop;
                        break;
                    case 'e': case 'E':
                        addCurToTempToken(scanner);
                        scanner->state = expStart;
                        break;
                    default:
                        if(isdigit(scanner->cur) || scanner->cur == '_'){
                            token = processToken(scanner, TOK_ERR);
                            return(token);
                        } else {
                            token = processToken(scanner, TOK_INT);
                            scanner->state = start;
                            scanner->advance = false; // Do not advance, since the current character is not part of the token
                            return(token);
                        }
                        break;
                }
                break;

            // Handle identifiers and keywords (starting with a letter or underscore)
            case idLoop:
                if(isalnum(scanner->cur) || scanner->cur == '_'){
                    addCurToTempToken(scanner);
                } else {
                    if(checkIdUnderscore(scanner->tempToken, scanner->tempTokenCount)){
                        token = processToken(scanner, TOK_ERR);
                        return(token);
                    }
                    tokenType idTokenType = getIdTokenType(scanner->tempToken);
                        
                    token = processToken(scanner, idTokenType); // Returns a TOK_ID or TOK_KW_* token
                    scanner->state = start;
                    scanner->advance = false; // Do not advance, since the current character is not part of the token
                    return(token);
                }
                break;
            default:
                //#TODO
                break;
        }
    }
}
