#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "scanner.h"



Scanner* scannerCtor(char* in){
    Scanner* scanner = malloc(sizeof(Scanner));

    scanner->state         = start;
    scanner->in            = in;
    scanner->inPos         = 0;
    scanner->cur           = 0;
    scanner->line          = 0;
    scanner->col           = 0;
    scanner->tokenMaxCount = 256;
    scanner->tempToken     = malloc(scanner->tokenMaxCount * sizeof(char));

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
