typedef struct Token{
    //TODO
    int temp;
} Token;

typedef enum scannerState{
    start,

    waitEq,         // got "=", waiting for "="
    waitEx,         // got "!", waiting for "="
    waitLT,         // got "<", waiting for "="
    waitGT,         // got ">", waiting for "="

    stringWait,             // got '"', waiting for string or another '"'
    stringLoop,             // got string, waiting for string or another '"'
    stringLoopMultiline,    // got string, waiting for string or another '"""'
    stringEscSeq,           // got '\', waiting for escape sequence

    commentWait,                // got '/',  waiting for '/' or '*'
    commentLoop,                // got '//', waiting for comment or newline
    commentBlockLoop,           // got '/*', waiting for comment or '*/', supports nested comments
    commentBlockWaitAsterisk,   // got '*',  waiting for '/' #TODO overit logiku
    commentBlockWaitSlash,      // got '/',  waiting for '*'

    integerLoop,        // got digit,           waiting for digit, '_', '.' or 'e/E'
    doubleLoop,         // got '.' and a digit, waiting for digit, '_' or 'e/E'
    expStart,           // got 'e/E',             waiting for digit or '+', '-' or a digit
    expSign,            // got '+' or '-',        waiting for digit
    expLoop,            // got 'e/E' and a digit, waiting for digit or '_'
    
    zeroWait,           // got '0', waiting for '.' or 'e/E'

    idLoop              // got letter or '_', waiting for letter, digit or '_'
} scannerState;

typedef struct Scanner{
    scannerState state;
} Scanner;