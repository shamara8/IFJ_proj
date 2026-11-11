#ifndef AST_H
#define AST_H
#include "scanner.h"
#include "symtable.h"

/**
 * @brief Typ uzla - inspiracia od parsera
 */
typedef enum nodeType 
{
    nodeProgram,
    nodeFunction,
    nodeBlock,

    nodeVar,
    nodeAssign,
    nodeCall,
    nodeIf,
    nodeWhile,
    nodeFor,
    nodeReturn,

    nodeBinOp,
    nodeUnOp,
    nodeLiteral,
    nodeIdent       // Nazov premennej vo vyraze / parameter funkcie
} NodeType;

typedef struct ASTNode ASTNode;

/**
 * @brief Node List
 */
typedef struct {
    ASTNode **items;
    int count;
    int capacity;
} NodeList;

/**
 * @brief Uzol AST
 */
struct ASTNode {
    NodeType type;
    int line;
    int col;
    dataType exprType;      // Toto zoberieme zo symtable

    union {
        struct { NodeList funcs; } program;

        struct 
        {
            char *name;
            NodeList params;        // uzly nodeIdent, typ parametra je v exprType
            bool hasRetType;
            dataType retType;
            ASTNode *body;          // nodeBlock alebo jednoriadkovy prikaz
            bool isMain;
        } func;

        struct { NodeList stmts; } block;

        struct {
            char *name;
            bool isMutable;         // var = true, val = false
            bool hasDeclType;
            dataType declType;
            ASTNode *init;
        } var;

        struct {
            char *name;
            ASTNode *value;
            SymbolData *sym;
        } assign;

        struct {
            char *name;
            NodeList args;
            SymbolData *sym;
        } call;

        struct {
            ASTNode *cond;
            ASTNode *thenB;
            ASTNode *elseB;         // moze byt NULL
            bool isExpression;
        } ifn;

        struct {
            ASTNode *cond;
            ASTNode *body;
        } whilen;

        struct {
            char *var;
            ASTNode *from;
            ASTNode *to;
            bool isInclusive; // true pre 'to' false pre 'until'
            ASTNode *step;
            NodeList guards;        // podmienky typu i % 2 == 0
            ASTNode *body;
        } forn;

        struct {
            ASTNode *value;         // moze byt NULL
        } ret;

        struct {
            tokenType op;
            ASTNode *left;
            ASTNode *right;
        } bin;

        struct {
            tokenType op;
            ASTNode *operand;
        } un;

        // nodeLiteral (ktore pole plati, urcuje exprType)
        struct {
            long long intVal;
            double doubleVal;
            char *strVal;
            bool boolVal;
        } lit;

        struct {
            char *name;
            SymbolData *sym;
        } ident;
    } data;
};

/** 
 * @brief Create a node
 * 
 * @param type The type of the new node
 * @param line Line number
 * @param col Column number
 * @return Pointer to a new node
 */
ASTNode *nodeNew(NodeType type, int line, int col);

/** 
 * @brief Frees the node
 * 
 * @param n Node to be freed
 */
void NodeFree(ASTNode *n);

/** 
 * @brief Add node to list of nodes
 * 
 * @param l List to be added to
 * @param n Node to be addded to the list
 * @return 0 on success, 99 on memory allocation failure // asi
 */
int ListAdd(NodeList *l, ASTNode *n);

/** 
 * @brief Frees all nodes
 * 
 * @param l List to be frees
 */
void ListFree(NodeList *l);

#endif // AST_H
