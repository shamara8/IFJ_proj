/**
 * @file ast.h
 * @brief AST header file
 * @author Kristian Dlhos (xdlhosk00), Monika Kanova (xkanovm00)
 */
#ifndef AST_H
#define AST_H
#include "scanner.h"
#include "symtable.h"

/**
 * @brief Node type based on parser functions
 */
typedef enum nodeType {
    nodeProgram,  /**< node for the whole program (root) */
    nodeFunction, /**< node for a single function */
    nodeBlock,    /**< node for a statement block */

    nodeVar,    /**< node for a variable */
    nodeAssign, /**< node for an assign action */
    nodeCall,   /**< node for a function call */
    nodeIf,     /**< node for an if statement */
    nodeWhile,  /**< node for a while loop */
    nodeFor,    /**< node for a for loop */
    nodeReturn, /**< node for a return statement */

    nodeBinOp,   /**< node for a binary operation */
    nodeUnOp,    /**< node for a unaty operation */
    nodeLiteral, /**< node for a literal */
    nodeIdent    /**< node for an identifier name (function parameters...) */
} NodeType;

typedef struct ASTNode ASTNode;

/**
 * @brief Node List struct
 */
typedef struct {
    ASTNode **items; /**< ast node array */
    int count;       /**< count of nodes in the array */
    int capacity;    /**< the capacity of the list */
} NodeList;

/**
 * @brief The ast node struct
 */
struct ASTNode {
    NodeType type;     /**< type of node */
    int line;          /**< line position in the code */
    int col;           /**< column position in the code */
    dataType exprType; /**< data type of the expression / return type of a function ... */

    union /**< union for all the different node types */
    {
        /**
         * @brief struct for the program node
         */
        struct program {
            NodeList funcs; /**< list of declared functions */
        } program;

        /**
         * @brief struct for the function
         */
        struct function {
            char *name;       /**< name of the function */
            NodeList params;  /**< list of parameters */
            bool hasRetType;  /**< flag if the function has a return type */
            dataType retType; /**< return type of the function */
            ASTNode *body;    /**< pointer to the node of the body of the function */
            bool isMain;      /**< flag if the function is a main function */
        } func;

        /**
         * @brief struct for a block of statements
         */
        struct block {
            NodeList stmts; /**< list of statements */
        } block;

        /**
         * @brief struct for a variable
         */
        struct variable {
            char *name;        /**< name of the variable */
            bool isMutable;    /**< flag if the variable is mutable, true for var, false for val */
            bool hasDeclType;  /**< flag if the variable has a declared type */
            dataType declType; /**< the declared type of the variable */
            ASTNode *init;     /**< the inicializer node (x + 5 ...) */
        } var;

        /**
         * @brief struct for the assign statement
         */
        struct assign {
            char *name;      /**< name of the assigned value */
            ASTNode *value;  /**< the node of the assigned value */
            SymbolData *sym; /**< the data of the assigned value */
        } assign;

        /**
         * @brief struct for a function call
         */
        struct call {
            char *name;      /**< name of the called function */
            NodeList args;   /**< list of the called functions arguments */
            SymbolData *sym; /**< data of the called function */
        } call;

        /**
         * @brief struct for an if statement
         */
        struct ifStmt {
            ASTNode *cond;     /**< node for the if condition */
            ASTNode *thenB;    /**< node for the then body */
            ASTNode *elseB;    /**< node for the else body */
            bool isExpression; /**< flag if the if is used as an expression */
        } ifn;

        /**
         * @brief struct for a while loop
         */
        struct whileStmt {
            ASTNode *cond; /**< node for the condition */
            ASTNode *body; /**< node for the while body */
        } whilen;

        /**
         * @brief struct for a for loop
         */
        struct forStmt {
            char *var;        /**< variable used in the condition */
            ASTNode *from;    /**< node for the from expression */
            ASTNode *to;      /**< node for the to expression */
            bool isInclusive; /**< flag if the condition is include, true for to, false for until */
            ASTNode *step;    /**< node for the step expression (by) */
            NodeList guards;  /**< list of the guard nodes */
            ASTNode *body;    /**< node of the for loop body */
        } forn;

        /**
         * @brief struct for a return statement
         */
        struct returnStmt {
            ASTNode *value; /**< node of the return statement value */
        } ret;

        /**
         * @brief struct for a binary operation
         */
        struct binOp {
            tokenType op;   /**< the type of bin operator */
            ASTNode *left;  /**< the node of the left operand */
            ASTNode *right; /**< the node of the right operand */
        } bin;

        /**
         * @brief struct of an unary operation
         */
        struct unaOp {
            tokenType op;     /**< the type of unary operator */
            ASTNode *operand; /**< the node of the operand */
        } un;

        /**
         * @brief struct of a literal
         */
        struct literal {      /** value based on exprType */
            long long intVal; /**< integer value */
            double doubleVal; /**< double value */
            char *strVal;     /**< string value */
            bool boolVal;     /**< boolean value */
        } lit;

        /**
         * @brief struct of an identifier
         */
        struct identifier {
            char *name;      /**< name of the identifier */
            SymbolData *sym; /**< data of the identifier */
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
