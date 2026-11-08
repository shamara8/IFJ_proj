#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scanner.h"



Scanner* scannerCtor(char* in){
    if(in ==NULL){
        return NULL;
    }
    Scanner* scanner = malloc(sizeof(Scanner));
    if(scanner == NULL){
        return NULL;
    }

    scanner->state              = waitIndent; // Start in waitIndent state to handle indentation at the beginning of the input
    scanner->in                 = in;
    scanner->inPos              = 0;
    scanner->cur                = in[scanner->inPos++];
    scanner->next               = (in[0] == '\0') ? '\0' : in[scanner->inPos++]; //check if input isnt empty
    scanner->advance            = false;
    scanner->curPos.col         = 1;
    scanner->curPos.line        = 1;
    scanner->tokenPos           = scanner->curPos;
    scanner->tempToken.maxCount = 256;
    scanner->tempToken.val      = malloc(scanner->tempToken.maxCount * sizeof(char));
    if(scanner->tempToken.val == NULL){
        free(scanner);
        scanner = NULL;
        return NULL;
    }
    scanner->tempToken.val[0]      = '\0';
    scanner->tempToken.count       = 0;
    scanner->indent.current[0]     = 0;
    scanner->indent.currentCount   = 1;
    scanner->indent.lineStartCount = 0;
    scanner->indent.lineStart      = true;
    scanner->indent.pendingDedents = 0;
    scanner->parenDepth            = 0;
    scanner->commentDepth          = 0;
    scanner->commentNewline        = false;
    scanner->doubleLength          = -1;

    //#TODO

    return scanner;
}


void scannerDtor(Scanner* scanner){
    if(scanner != NULL){
        if(scanner->tempToken.val != NULL){
            free(scanner->tempToken.val);
            scanner->tempToken.val = NULL;
        }
        free(scanner);
        scanner = NULL;
    }
    return;
}

void tokenDtor(Token* token){
    if(token == NULL){
        return;
    }
    if(token->type == TOK_STRING || token->type == TOK_ID){
        if(token->value.str != NULL){
            free(token->value.str);
            token->value.str = NULL;
        }
    }
    return;
}

//!!!DANGER!!!: If the token is a string or identifier, this function creates a copy of the temporary token, therefore new allocated memory is created. This memory must be freed after use to avoid memory leaks.
Token processToken(Scanner* scanner, tokenType type, nlRule rule){
    Token token;
    token.type = type;
    token.pos  = scanner->tokenPos;

    // Check if newline rules are violated and set the token type to TOK_ERR if necessary
    if(rule == NL_FORBIDDEN && (type == TOK_NEWLINE || type == TOK_EOF)){
        token.type = TOK_ERR;
    } else
    if(rule == NL_REQUIRED && (type != TOK_NEWLINE && type != TOK_EOF && type != TOK_DEDENT)){
        token.type = TOK_ERR;
    }

    switch(token.type){
        case TOK_INT:
            token.value.numI = atoi(scanner->tempToken.val);
            break;
        case TOK_DOUBLE:
            token.value.numD = atof(scanner->tempToken.val);
            break;
        case TOK_STRING:
        case TOK_ID:
            token.value.str = strdup(scanner->tempToken.val);
            if(token.value.str == NULL){
                token.type = TOK_ERR;
            }
            break;
        default:
            break;
    }

    scanner->tempToken.count= 0;
    scanner->tempToken.val[0] = '\0';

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

bool commentNext(Scanner*scanner){
    if(scanner->cur == '/' && scanner->next == '/'){
        return true;
    }
    return false;
}

char getNextChar(Scanner* scanner){
    char next = scanner->next;

    if(next == '\0') {
        return next; // End of input
    }
    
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
    if(scanner->tempToken.count + 1 >= scanner->tempToken.maxCount){
        scanner->tempToken.maxCount *= 2;
        scanner->tempToken.val = realloc(scanner->tempToken.val, scanner->tempToken.maxCount * sizeof(char));
    }
    scanner->tempToken.val[scanner->tempToken.count++] = scanner->cur;
    scanner->tempToken.val[scanner->tempToken.count] = '\0';
    return;
}

Token getNext(Scanner* scanner, nlRule rule){
    Token token;
    scanner->tokenPos = scanner->curPos;
    while(true){
        // Handle pending dedent tokens before processing next tokens
        if(scanner->indent.pendingDedents > 0){
            token = processToken(scanner, TOK_DEDENT, rule);
            scanner->indent.pendingDedents--;
            return token;
        }

        // Only advance to the next character if the advance flag is set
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
                    tokenType symbolTokenType;
                    // single character symbols
                    case '^': case '*': case '#': case '+': case '-': 
                    case ':': case ';': case '%': case ',': case '\'':
                        addCurToTempToken(scanner);
                        symbolTokenType = getSymbolTokenType(scanner->tempToken.val);
                        token = processToken(scanner, symbolTokenType, rule);
                        
                        return(token);

                    case '@':
                        addCurToTempToken(scanner);
                        scanner->state = idLoop;
                        break;
                    
                    case '(': case '{': case '[':
                        scanner->parenDepth++; // Increment depth for opening parentheses, brackets, and braces

                        addCurToTempToken(scanner);
                        symbolTokenType = getSymbolTokenType(scanner->tempToken.val);
                        token = processToken(scanner, symbolTokenType, rule);
                        
                        return(token);
                    case ')': case '}': case ']':
                        if (scanner->parenDepth > 0) {
                            scanner->parenDepth--; // Decrement depth for closing parentheses, brackets, and braces
                        } else {
                            token = processToken(scanner, TOK_ERR, rule); // Error: Unmatched closing parentheses, brackets, or braces
                            return(token);
                        }

                        addCurToTempToken(scanner);
                        symbolTokenType = getSymbolTokenType(scanner->tempToken.val);
                        token = processToken(scanner, symbolTokenType, rule);
                        
                        return(token);
                    
                    case '!':
                        // if the next character is '=', wait for it, else return an error
                        if(scanner->next == '='){
                            scanner->state = waitEx;
                            break;
                        }
                        token = processToken(scanner, TOK_NOT, rule);

                        return(token);

                    case '&': 
                        if(scanner->next == '&'){
                            scanner->state = start; // No need to wait, we can process it immediately
                            addCurToTempToken(scanner);
                            scanner->cur = getNextChar(scanner); // Advance to the next character to add the second '&'
                            addCurToTempToken(scanner); // Add both '&' characters
                            symbolTokenType = getSymbolTokenType(scanner->tempToken.val);
                            token = processToken(scanner, symbolTokenType, rule);
                            
                            return(token);
                        }
                        token = processToken(scanner, TOK_ERR, rule); // Error: Single '&' is not valid

                        return(token);

                    case '|': 
                        if(scanner->next == '|'){
                            scanner->state = start; // No need to wait, we can process it immediately
                            addCurToTempToken(scanner);
                            scanner->cur = getNextChar(scanner); // Advance to the next character to add the second '&'
                            addCurToTempToken(scanner); // Add both '&' characters
                            symbolTokenType = getSymbolTokenType(scanner->tempToken.val);
                            token = processToken(scanner, symbolTokenType, rule);
                            
                            return(token);
                        }
                        token = processToken(scanner, TOK_ERR, rule); // Error: Single '&' is not valid

                        return(token);

                    case '<':
                        if(scanner->next == '='){
                            scanner->state = waitLess;
                            break;
                        }
                        if(scanner->next == '-'){
                            scanner->state = waitLess;
                            break;
                        }
                        token = processToken(scanner, TOK_LT, rule);

                        return(token);

                    case '>':
                        if(scanner->next == '='){
                            scanner->state = waitGT;
                            break;
                        }
                        token = processToken(scanner, TOK_GT, rule);

                        return(token);
                    
                    case '=':
                        if(scanner->next == '='){
                            scanner->state = waitEq;
                            break;
                        }
                        token = processToken(scanner, TOK_ASSIGN, rule);

                        return(token);
                    
                    case '"':
                        // addCurToTempToken(scanner);
                        scanner->state = stringWait;
                        break;
                    
                    case '/':
                        scanner->state = commentWait;
                        break;
                    
                    case '.':
                        if(isdigit((unsigned char)(scanner->next))){
                            addCurToTempToken(scanner);
                            scanner->state = numberLoop;
                            scanner->doubleLength = 0;
                            break;
                        }
                        token = processToken(scanner, TOK_DOT, rule);
                        return(token);
                    
                    case '0':
                        addCurToTempToken(scanner);
                        scanner->state = zeroWait;
                        break;

                    case '\t': case ' ': case '\r':
                        break;

                    case '\n':
                        scanner->state = waitIndent;
                        scanner->indent.lineStart = true; // Set lineStart to true after a newline
                        scanner->indent.lineStartCount = 0; // Reset lineStartCount after a newline
                        
                        if (scanner->parenDepth > 0) {
                            break; // ignore newlines inside parentheses, brackets, and braces
                        }
                        
                        token = processToken(scanner, TOK_NEWLINE, rule);
                        return(token);

                    case '\0':
                        // Before returning EOF, process all dedents
                        if(scanner->indent.currentCount > 1){
                            scanner->indent.currentCount--;
                            scanner->advance = false;
                            token = processToken(scanner, TOK_DEDENT, rule);
                            return(token);
                        }
                        token = processToken(scanner, TOK_EOF, rule);
                        scanner->indent.lineStart = true; // Reset lineStart for the next line
                        return(token);

                    default:
                        if(isalpha((unsigned char)(scanner->cur)) || scanner->cur == '_'){
                            addCurToTempToken(scanner);
                            scanner->state = idLoop;
                            break;
                        }

                        if(isdigit((unsigned char)(scanner->cur)) && scanner->cur != '0'){
                            addCurToTempToken(scanner);
                            scanner->state = numberLoop;
                            scanner->doubleLength = -1;
                            break;
                        }

                        token = processToken(scanner, TOK_ERR, rule);
                        return(token);
                }
                break;

            // Handle indentation and dedentation after a newline
            case waitIndent:
                scanner->tokenPos = scanner->curPos;
                switch(scanner->cur){
                    case ' ':
                        scanner->indent.lineStartCount++;
                        break;
                    case '\t':
                        if (scanner->indent.lineStartCount == 0 && (scanner->next == '\n' || scanner->next == '\0')) {
                            // Ignore a tab only line
                            break;
                        }
                        if (scanner->indent.lineStart){
                            token = processToken(scanner, TOK_ERR, rule); // Error: Tabs are not allowed for indentation
                            scanner->state = start;
                            return(token);
                        }
                        break;
                    case '\r':
                        break;
                    case '\n':
                        // Empty line, reset lineStartCount and continue waiting for indentation
                        scanner->indent.lineStartCount = 0;
                        break;
                    case '\0':
                        // Before returning EOF, process all dedents
                        if(scanner->indent.currentCount > 1){
                            scanner->indent.currentCount--;
                            scanner->advance = false;
                            token = processToken(scanner, TOK_DEDENT, rule);
                            return(token);
                        }
                        token = processToken(scanner, TOK_EOF, rule);
                        scanner->indent.lineStart = true; // Reset lineStart for the next line
                        return(token);
                    
                    default:
                        scanner->advance = false; // Do not advance, since no character is processed here
                        scanner->indent.lineStart = false; // Reset lineStart since we are no longer at the start of a line

                        // Check if there isnt a dedentation inside parentheses, brackets, or braces (not allowed)
                        if (scanner->parenDepth > 0){
                            if (scanner->indent.lineStartCount <= scanner->indent.current[scanner->indent.currentCount - 1]) {
                                token = processToken(scanner, TOK_ERR, rule); // Error: Dedentation inside parentheses, brackets, or braces
                                scanner->state = start;
                                return(token);
                            }
                            scanner->state = start;
                            break;
                        }
                        // Check if the current indentation level is greater than the last indentation level (indentation)
                        if (scanner->indent.lineStartCount > scanner->indent.current[scanner->indent.currentCount - 1]) { // Indentation
                            if(commentNext(scanner)){
                                scanner->indent.lineStartCount = 0;
                                scanner->state = start;
                                break;
                            }
                            scanner->indent.current[scanner->indent.currentCount++] 
                                = scanner->indent.lineStartCount; // Push to indent stack
                            
                            scanner->indent.lineStartCount = 0; // Reset lineStartCount after processing indentation
                            scanner->state = start;

                            token = processToken(scanner, TOK_INDENT, rule);
                            return(token);
                        }
                        // Check if the current indentation level is less than the last indentation level (dedentation)
                        else if (scanner->indent.lineStartCount < scanner->indent.current[scanner->indent.currentCount - 1]) { // Dedentation
                            // If there is an upcoming comment, ignore
                            if(commentNext(scanner)){
                                scanner->indent.lineStartCount = 0;
                                scanner->state = start;
                                break;
                            }
                            
                            // Pop from indent stack until the current indentation level is less than or equal to the lineStartCount
                            while(scanner->indent.currentCount > 1 && 
                                scanner->indent.current[scanner->indent.currentCount - 1] > scanner->indent.lineStartCount){
                                    scanner->indent.currentCount--; // Pop from indent stack
                                    scanner->indent.pendingDedents++; // Increment pending dedent count
                                }
                            
                            // Check if the accepted indentation level matches the current count found after popping
                            if(scanner->indent.current[scanner->indent.currentCount - 1] != scanner->indent.lineStartCount){
                                token = processToken(scanner, TOK_ERR, rule);
                                scanner->state = start;
                                return(token);
                            }

                            scanner->indent.lineStartCount = 0; // Reset lineStartCount after processing dedentation
                            scanner->state = start;

                            token = processToken(scanner, TOK_DEDENT, rule);
                            scanner->indent.pendingDedents--;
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
                        token = processToken(scanner, TOK_EQ, rule);
                        scanner->state = start;
                        return(token);
                    default:
                        token = processToken(scanner, TOK_ASSIGN, rule);
                        scanner->state = start;
                        scanner->advance = false; // Do not advance, since the current character is not part of the token
                        return(token);
                }
            
            case waitEx:
                switch (scanner->cur){
                    case '=':
                        token = processToken(scanner, TOK_NEQ, rule);
                        scanner->state = start;
                        return(token);
                    default:
                        token = processToken(scanner, TOK_ERR, rule);
                        scanner->state = start;
                        scanner->advance = false; // Do not advance, since the current character is not part of the token
                        return(token);
                }
            
            case waitLess:
                switch (scanner->cur){
                    case '=':
                        token = processToken(scanner, TOK_LE, rule);
                        scanner->state = start;
                        return(token);
                    case '-':
                        token = processToken(scanner, TOK_FOR_ASSIGN, rule);
                        scanner->state = start;
                        return(token);
                    default:
                        token = processToken(scanner, TOK_LT, rule);
                        scanner->state = start;
                        scanner->advance = false; // Do not advance, since the current character is not part of the token
                        return(token);
                }
            
            case waitGT:
                switch (scanner->cur){
                    case '=':
                        token = processToken(scanner, TOK_GE, rule);
                        scanner->state = start;
                        return(token);
                    default:
                        token = processToken(scanner, TOK_GT, rule);
                        scanner->state = start;
                        scanner->advance = false; // Do not advance, since the current character is not part of the token
                        return(token);
                }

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
                        token = processToken(scanner, TOK_STRING, rule);
                        return(token);
                    case '\\':
                        scanner->state = stringEscSeq;
                        break;
                    case '\0': case '\n':
                        scanner->tokenPos = scanner->curPos;
                        token = processToken(scanner, TOK_ERR, rule);
                        scanner->state = waitIndent;
                        scanner->indent.lineStartCount = 0;
                        scanner->indent.lineStart = true;
                        return(token);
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
                        token = processToken(scanner, TOK_STRING, rule);
                        return(token);
                    case '\\':
                        scanner->state = stringEscSeq;
                        break;
                    case '\0': case '\n':
                        scanner->tokenPos = scanner->curPos;
                        token = processToken(scanner, TOK_ERR, rule);
                        scanner->state = waitIndent;
                        scanner->indent.lineStartCount = 0;
                        scanner->indent.lineStart = true;
                        return(token);
                    default:
                        addCurToTempToken(scanner);
                        break;
                }
                break;
            
            // Handle the body of the multilien string (escape sequences ignored)
            case stringLoopMultiline:
                switch (scanner->cur){
                    case '"':
                        if(scanner->tempToken.count > 0 &&
                           scanner->next == '"' &&
                           scanner->tempToken.val[scanner->tempToken.count - 1] == '"'){
                            
                            scanner->tempToken.count--;
                            scanner->tempToken.val[scanner->tempToken.count] = '\0';
                            
                            scanner->cur = getNextChar(scanner);
                            
                            scanner->state = start;
                            token = processToken(scanner, TOK_STRING, rule);
                            return(token);
                        }
                        addCurToTempToken(scanner);
                        break;
                    case '\0':
                        scanner->tokenPos = scanner->curPos;
                        token = processToken(scanner, TOK_ERR, rule);
                        scanner->state = start;
                        scanner->advance = false;
                        return(token);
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
                        token = processToken(scanner, TOK_ERR, rule);
                        scanner->state = start;
                        scanner->advance = false;
                        return(token);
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
                        token = processToken(scanner, TOK_DIV, rule);
                        return(token);
                }
                break;
            
            // Handle single-line comments - got '//' and waiting for comment or newline
            case commentLoop:
                switch (scanner->cur){
                    case '\n':
                        scanner->state = waitIndent;
                        scanner->indent.lineStart = true; // Set lineStart to true after a newline
                        scanner->indent.lineStartCount = 0; // Reset lineStartCount after a newline
                        
                        if (scanner->parenDepth > 0) {
                            break; // ignore newlines inside parentheses, brackets, and braces
                        }
                        
                        scanner->tokenPos = scanner->curPos; // Update token position to the current position
                        token = processToken(scanner, TOK_NEWLINE, rule);
                        return(token);
                    // If at EOF, let start handle the dedentation and EOF token generation
                    case '\0':
                        scanner->state = start;
                        scanner->tokenPos = scanner->curPos;
                        scanner->advance = false;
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
                        scanner->tokenPos = scanner->curPos; // Update token position to the current position
                        token = processToken(scanner, TOK_ERR, rule);
                        return(token);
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
                                scanner->indent.lineStart = true;
                                scanner->indent.lineStartCount = 0;

                                if (scanner->parenDepth > 0) {
                                    break; // ignore newlines inside parentheses, brackets, and braces
                                }

                                token = processToken(scanner, TOK_NEWLINE, rule);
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
                        scanner->tokenPos = scanner->curPos; // Update token position to the current position
                        token = processToken(scanner, TOK_ERR, rule);
                        return(token);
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
                        scanner->tokenPos = scanner->curPos; // Update token position to the current position
                        token = processToken(scanner, TOK_ERR, rule);
                        return(token);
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
                        // If the number already is floating-point, return error
                        if(scanner->doubleLength >= 0){
                            token = processToken(scanner, TOK_ERR, rule);
                            scanner->state = start;
                            scanner->advance = false;
                            return(token);
                        }
                        scanner->doubleLength++;
                        break;
                    case 'e': case 'E':
                        if(scanner->doubleLength == 0){
                            // If there is no number after the decimal point, return an error
                            token = processToken(scanner, TOK_ERR, rule);
                            scanner->state = start;
                            scanner->advance = false;
                            return(token);
                        }
                        addCurToTempToken(scanner);
                        scanner->state = expStart;
                        break;
                    default:
                        // If the current character is a digit, add it to the temporary token and continue processing
                        if(isdigit((unsigned char)(scanner->cur))){
                            // If the number is already floating-point, increment the doubleLength counter
                            if (scanner->doubleLength != -1) {
                                scanner->doubleLength++;
                            }
                            addCurToTempToken(scanner);
                        } else if (scanner->cur == '_') {
                            scanner->state = numberLoopAfterUnderscore;
                            break;
                        } else {
                            // If not a digit or underscore
                            if(scanner->doubleLength == 0){
                                // If there is no number after the decimal point, return an error
                                token = processToken(scanner, TOK_ERR, rule);
                                scanner->state = start;
                                scanner->advance = false;
                                return(token);
                            } else if (scanner->doubleLength >= 1){
                                token = processToken(scanner, TOK_DOUBLE, rule);
                            } else {
                                token = processToken(scanner, TOK_INT, rule);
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
                if(isdigit((unsigned char)(scanner->cur))){
                    addCurToTempToken(scanner);
                    scanner->state = numberLoop;
                } else {
                    token = processToken(scanner, TOK_ERR, rule);
                    scanner->state = start;
                    scanner->advance = false;
                    return(token);
                }
                break;

            // Start of exponent part of a number, after 'e' or 'E' is accepted
            case expStart:
                switch(scanner->cur){
                    case '+': case '-':
                        // Go into expSign state to wait for a digit after the sign
                        addCurToTempToken(scanner);
                        scanner->state = expSign;
                        break;
                    default:
                        // If the current character is a digit, proceed into expLoop state
                        if(isdigit((unsigned char)(scanner->cur))){
                            addCurToTempToken(scanner);
                            scanner->state = expLoop;
                        } else {
                            // Otherwise return an error, since a digit or sign is expected after 'e' or 'E'
                            token = processToken(scanner, TOK_ERR, rule);
                            scanner->state = start;
                            scanner->advance = false;
                            return(token);
                        }
                        break;
                }
                break;
            
            // Only accept digits after '+' or '-' in the exponent part of a number
            case expSign:
                if(isdigit((unsigned char)(scanner->cur))){
                    addCurToTempToken(scanner);
                    scanner->state = expLoop;
                } else {
                    token = processToken(scanner, TOK_ERR, rule);
                    scanner->state = start;
                    scanner->advance = false;
                    return(token);
                }
                break;
            
            // Handle exponent numbers (integers and floating-point numbers)
            case expLoop:
                if(isdigit((unsigned char)(scanner->cur))){
                    addCurToTempToken(scanner);
                } else if (scanner->cur == '_') {
                    scanner->state = expLoopAfterUnderscore;
                } else {
                    token = processToken(scanner, TOK_DOUBLE, rule);
                    scanner->state = start;
                    scanner->advance = false; // Do not advance, since the current character is not part of the token
                    return(token);
                }
                break;
            
            // Handle exponent numbers after an underscore in the exponent part of a number
            case expLoopAfterUnderscore:
                if(isdigit((unsigned char)(scanner->cur))){
                    addCurToTempToken(scanner);
                    scanner->state = expLoop;
                } else {
                    token = processToken(scanner, TOK_ERR, rule);
                    scanner->state = start;
                    scanner->advance = false;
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
                        if(isdigit((unsigned char)(scanner->cur)) || scanner->cur == '_'){
                            token = processToken(scanner, TOK_ERR, rule);
                            scanner->state = start;
                            scanner->advance = false;
                            return(token);
                        } else {
                            token = processToken(scanner, TOK_INT, rule);
                            scanner->state = start;
                            scanner->advance = false; // Do not advance, since the current character is not part of the token
                            return(token);
                        }
                }
                break;

            // Handle identifiers and keywords (starting with a letter or underscore)
            case idLoop:
                if(isalnum((unsigned char)(scanner->cur)) || scanner->cur == '_'){
                    addCurToTempToken(scanner);
                
                } else  
                    // Special case for the "ifj26.*" prolog
                    if(scanner->cur == '.' && scanner->next == '*'){
                        addCurToTempToken(scanner);
                        scanner->cur = getNextChar(scanner);
                        addCurToTempToken(scanner);
                        tokenType idTokenType = getIdTokenType(scanner->tempToken.val);
                        if(idTokenType != TOK_KW_IFJ26){
                            token = processToken(scanner, TOK_ERR, rule);
                        } else {
                            token = processToken(scanner, idTokenType, rule);
                        }
                        scanner->state = start;
                        return(token);
                
                } else {
                    if(checkIdUnderscore(scanner->tempToken.val, scanner->tempToken.count)){
                        token = processToken(scanner, TOK_ERR, rule);
                        scanner->state = start;
                        scanner->advance = false;
                        return(token);
                    }
                    tokenType idTokenType = getIdTokenType(scanner->tempToken.val);
                    
                    if(idTokenType == TOK_ID && scanner->tempToken.val[0] == '@'){ // @ cannot be used anywhere else except main
                        token = processToken(scanner, TOK_ERR, rule);
                    } else {
                        token = processToken(scanner, idTokenType, rule); // Returns a TOK_ID or TOK_KW_* token
                    }
                    scanner->state = start;
                    scanner->advance = false; // Do not advance, since the current character is not part of the token
                    return(token);
                }
                break;
            
            default:
                token = processToken(scanner, TOK_ERR, rule);
                scanner->state = start;
                scanner->advance = false;
                return(token);
        }
    }
}
