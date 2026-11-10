#include "scanner.h"
#include "symtable.h"

// Ukazuje viac chyb ohladom nekompatibility


/**
 * @brief Typ uzla - inspiracia od parsera
 */

typedef enum nodeType {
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
 * @brief Dynamicky zoznam uzlov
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
        // nodeProgram
        struct {
            NodeList funcs;
        } program;


        // nodeFunction
        struct {
            char *name;
            NodeList params;        // uzly nodeIdent, typ parametra je v exprType
            dataType retType;
            ASTNode *body;          // nodeBlock alebo jednoriadkovy prikaz
            bool isMain;
        } func;


        // nodeBlock
        struct {
            NodeList stmts;
        } block;


        // nodeVar
        struct {
            char *name;
            bool isMutable;         // var = true, val = false
            bool hasDeclType;
            dataType declType;
            ASTNode *init;
        } var;


        // nodeAssign
        struct {
            char *name;
            ASTNode *value;
            SymbolData *sym;
        } assign;


        // nodeCall
        struct {
            char *name;
            NodeList args;
            SymbolData *sym;
        } call;


        // nodeIf
        struct {
            ASTNode *cond;
            ASTNode *thenB;
            ASTNode *elseB;         // moze byt NULL
        } ifn;


        // nodeWhile
        struct {
            ASTNode *cond;
            ASTNode *body;
        } whilen;


        // nodeFor
        struct {
            char *var;
            ASTNode *from;
            ASTNode *to;
            ASTNode *step;          
            NodeList guards;        // podmienky typu i % 2 == 0
            ASTNode *body;
        } forn;


        // nodeReturn
        struct {
            ASTNode *value;         // moze byt NULL
        } ret;


        // nodeBinOp
        struct {
            tokenType op;
            ASTNode *left;
            ASTNode *right;
        } bin;


        // nodeUnOp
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


        // nodeIdent
        struct {
            char *name;
            SymbolData *sym;
        } ident;

    } as;
};

/**
 * @brief Node maker
 */

ASTNode *nodeNew(NodeType type, int line, int col);

/**
 * @brief Add Node to NodeList
 */

void listAdd(NodeList *l, ASTNode *n);

/**
 * @brief Destruct Node List
 */
void astListFree(NodeList *l);

/**
 * @brief Destruct Node
 */

void astFree(ASTNode *n);