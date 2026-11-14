#include <stdlib.h>
#include <stdio.h>
#include "ast.h"
#include "symtable.h"

ASTNode *nodeNew(NodeType type, int line, int col)
{
    ASTNode *n = calloc(1, sizeof(ASTNode));
    if (n == NULL)
    {
        exit(99);
    }
    n->type = type;
    n->line = line;
    n->col = col;
    return n;
}

// Free ASTNode
void NodeFree(ASTNode *n)
{
    if (n == NULL)
    {
        return;
    }
    // freeing different things based on the node data
    switch(n->type){
        case nodeProgram:
            ListFree(&n->data.program.funcs);
            break;
        case nodeFunction:
            free(n->data.func.name);
            ListFree(&n->data.func.params);
            NodeFree(n->data.func.body);
            break;
        case nodeBlock:
            ListFree(&n->data.block.stmts);
            break;
        case nodeVar:
            free(n->data.var.name);
            NodeFree(n->data.var.init);
            break;
        case nodeAssign:
            free(n->data.assign.name);
            NodeFree(n->data.assign.value);
            break;
            // sym patri tabulke, free ne sem
        case nodeCall:
            free(n->data.call.name);
            ListFree(&n->data.call.args);
            break;
        case nodeIf:
            NodeFree(n->data.ifn.cond);
            NodeFree(n->data.ifn.thenB);
            NodeFree(n->data.ifn.elseB);
            break;
        case nodeWhile:
            NodeFree(n->data.whilen.cond);
            NodeFree(n->data.whilen.body);
            break;
        case nodeFor:
            free(n->data.forn.var);
            NodeFree(n->data.forn.from);
            NodeFree(n->data.forn.to);
            NodeFree(n->data.forn.step);
            ListFree(&n->data.forn.guards);
            NodeFree(n->data.forn.body);
            break;
        case nodeReturn:
            NodeFree(n->data.ret.value);
            break;
        case nodeBinOp:
            NodeFree(n->data.bin.left);
            NodeFree(n->data.bin.right);
            break;
        case nodeUnOp:
            NodeFree(n->data.un.operand);
            break;
        case nodeLiteral:
        if (n->exprType == typeString){
            free(n->data.lit.strVal);
        }
            break;
        case nodeIdent:
            free(n->data.ident.name);
            break;
    }
    // freeing the node itself
    free(n);
}

int ListAdd(NodeList* l, ASTNode* n){
    // zvacsi kapacitu len ked je zoznam plny
    if (l->count >= l->capacity){
        int newCap = (l->capacity == 0) ? 4 : l->capacity * 2;
        ASTNode **tmp = realloc(l->items, newCap * sizeof(ASTNode*));
        if (tmp == NULL){
            fprintf(stderr, "Error, memory allocation failed\n");
            exit(99);
        }
        l->items = tmp;
        l->capacity = newCap;
    }
    l->items[l->count] = n;
    l->count++;
    return 0;
}

void ListFree(NodeList* l){
    // if list is null or the items array return
    if (l == NULL){
        return;
    } else if (l->items == NULL){
        return;
    }
    // freeing each node
    for (int i = 0; i < l->count; i++){
        NodeFree(l->items[i]);
    }
    // freeing the list itself, setting everything to zero if need to use the list again
    free(l->items);
    l->items = NULL;
    l->capacity = 0;
    l->count = 0;
}
