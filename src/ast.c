#include <stdlib.h>
#include "ast.h"

ASTNode *nodeNew(NodeType type, int line, int col)
{
    ASTNode *n = calloc(1, sizeof(ASTNode));
    if (n == NULL)
    {
        return;
    }
    n->type = type;
    n->line = line;
    n->col = col;
    return n;
}

// Free ASTNodeList

// Free ASTNode