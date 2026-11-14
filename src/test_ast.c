/*
 * test_ast.c - testy pre ast.c (nodeNew, NodeFree, ListAdd, ListFree)
 *
 * Funguje na Windows (MinGW/PowerShell) aj na Linuxe/WSL - bez fork().
 * Program sa spusti bez argumentov -> kazdy test spusti ako samostatny proces
 * (znova zavola sam seba s nazvom testu), takze exit(99) z ListAdd alebo pad
 * nezhodi cely beh - test sa len oznaci ako FAIL.
 *
 * Najjednoduchsie cez Makefile:   mingw32-make test     (alebo: make test)
 * Bez make (PowerShell):
 *   gcc -std=gnu11 -Wall -Wextra -g test_ast.c ast.c -o test_ast.exe; if ($?) { .\test_ast.exe }
 * Jeden test:  .\test_ast.exe test_ListAdd_first
 */

// Test je AI generated, pouzite len na overenie funkcionality
// Neni zarucena spravnost, prompt: make test 

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include "ast.h"

/* ---------- mini framework ---------- */
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            fprintf(stderr, "    %s:%d: CHECK failed: %s\n",               \
                    __FILE__, __LINE__, #cond);                            \
            exit(1);                                                       \
        }                                                                  \
    } while (0)

typedef void (*test_fn)(void);

static char *dup_str(const char *s)
{
    char *r = malloc(strlen(s) + 1);
    strcpy(r, s);
    return r;
}

/* ================= nodeNew ================= */
static void test_nodeNew_basic(void)
{
    ASTNode *n = nodeNew(nodeIdent, 3, 7);
    CHECK(n != NULL);
    CHECK(n->type == nodeIdent);
    CHECK(n->line == 3);
    CHECK(n->col == 7);
    NodeFree(n);
}

static void test_nodeNew_zeroed(void)
{
    /* calloc -> cela datova cast musi byt vynulovana */
    ASTNode *n = nodeNew(nodeFunction, 1, 1);
    CHECK(n->data.func.name == NULL);
    CHECK(n->data.func.body == NULL);
    CHECK(n->data.func.params.items == NULL);
    CHECK(n->data.func.params.count == 0);
    CHECK(n->data.func.params.capacity == 0);
    CHECK(n->data.func.isMain == false);
    NodeFree(n);
}

static void test_nodeNew_all_types(void)
{
    NodeType all[] = {nodeProgram, nodeFunction, nodeBlock, nodeVar, nodeAssign,
                      nodeCall, nodeIf, nodeWhile, nodeFor, nodeReturn,
                      nodeBinOp, nodeUnOp, nodeLiteral, nodeIdent};
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++) {
        ASTNode *n = nodeNew(all[i], (int)i, (int)i * 2);
        CHECK(n->type == all[i]);
        CHECK(n->line == (int)i);
        CHECK(n->col == (int)i * 2);
        NodeFree(n);
    }
}

/* ================= ListAdd ================= */
static void test_ListAdd_first(void)
{
    NodeList l = {0};
    ASTNode *a = nodeNew(nodeIdent, 1, 1);
    CHECK(ListAdd(&l, a) == 0);
    CHECK(l.count == 1);
    CHECK(l.capacity == 4);
    CHECK(l.items != NULL);
    CHECK(l.items[0] == a);
    ListFree(&l);
}

static void test_ListAdd_keeps_order(void)
{
    NodeList l = {0};
    ASTNode *n[3];
    for (int i = 0; i < 3; i++) {
        n[i] = nodeNew(nodeLiteral, i, 0);
        ListAdd(&l, n[i]);
    }
    CHECK(l.count == 3);
    for (int i = 0; i < 3; i++)
        CHECK(l.items[i] == n[i]);
    ListFree(&l);
}

/* Kapacita sa ma zvacsit LEN ked je zoznam plny.
 * Prve 4 prvky -> capacity ma ostat 4. */
static void test_ListAdd_capacity_stays_until_full(void)
{
    NodeList l = {0};
    for (int i = 0; i < 4; i++) {
        ListAdd(&l, nodeNew(nodeLiteral, i, 0));
        CHECK(l.capacity == 4);
    }
    CHECK(l.count == 4);
    ListFree(&l);
}

/* 5. prvok -> kapacita sa zdvojnasobi na 8 */
static void test_ListAdd_grows_when_full(void)
{
    NodeList l = {0};
    for (int i = 0; i < 5; i++)
        ListAdd(&l, nodeNew(nodeLiteral, i, 0));
    CHECK(l.count == 5);
    CHECK(l.capacity == 8);
    ListFree(&l);
}

/* Kapacita nikdy nesmie byt mensia nez count a nema byt nezmyselne velka. */
static void test_ListAdd_many_items(void)
{
    NodeList l = {0};
    ASTNode *nodes[200];
    for (int i = 0; i < 200; i++) {
        nodes[i] = nodeNew(nodeLiteral, i, 0);
        ListAdd(&l, nodes[i]);
        CHECK(l.capacity >= l.count);
        CHECK(l.capacity <= 2 * l.count + 4);
    }
    CHECK(l.count == 200);
    for (int i = 0; i < 200; i++)
        CHECK(l.items[i] == nodes[i]);
    ListFree(&l);
}

/* ================= ListFree ================= */
static void test_ListFree_null(void)
{
    ListFree(NULL); /* nesmie spadnut */
}

static void test_ListFree_empty(void)
{
    NodeList l = {0};
    ListFree(&l);
    CHECK(l.items == NULL && l.count == 0 && l.capacity == 0);
}

static void test_ListFree_resets_and_reusable(void)
{
    NodeList l = {0};
    ListAdd(&l, nodeNew(nodeIdent, 1, 1));
    ListAdd(&l, nodeNew(nodeIdent, 2, 2));
    ListFree(&l);
    CHECK(l.items == NULL);
    CHECK(l.count == 0);
    CHECK(l.capacity == 0);
    /* po ListFree sa da zoznam znova pouzit */
    ASTNode *a = nodeNew(nodeIdent, 3, 3);
    ListAdd(&l, a);
    CHECK(l.count == 1 && l.items[0] == a);
    ListFree(&l);
}

static void test_ListFree_twice(void)
{
    NodeList l = {0};
    ListAdd(&l, nodeNew(nodeIdent, 1, 1));
    ListFree(&l);
    ListFree(&l); /* druhy free nesmie byt double free */
}

static void test_ListFree_frees_owned_strings(void)
{
    NodeList l = {0};
    for (int i = 0; i < 3; i++) {
        ASTNode *id = nodeNew(nodeIdent, i, 0);
        id->data.ident.name = dup_str("x");
        ListAdd(&l, id);
    }
    ListFree(&l); /* ASan: ziadny leak */
}

/* ================= NodeFree ================= */
static void test_NodeFree_null(void)
{
    NodeFree(NULL);
}

static void test_NodeFree_ident(void)
{
    ASTNode *n = nodeNew(nodeIdent, 1, 1);
    n->data.ident.name = dup_str("abc");
    NodeFree(n);
}

static void test_NodeFree_ident_null_name(void)
{
    ASTNode *n = nodeNew(nodeIdent, 1, 1);
    NodeFree(n); /* free(NULL) je OK */
}

static void test_NodeFree_literal_string(void)
{
    ASTNode *n = nodeNew(nodeLiteral, 1, 1);
    n->exprType = typeString;
    n->data.lit.strVal = dup_str("hello");
    NodeFree(n);
}

static void test_NodeFree_literal_int(void)
{
    ASTNode *n = nodeNew(nodeLiteral, 1, 1);
    n->exprType = typeInt;
    n->data.lit.intVal = 42;
    NodeFree(n); /* nesmie sa freeovat strVal (zdielane s inymi polami v union) */
}

static void test_NodeFree_literal_other_types(void)
{
    dataType ts[] = {typeInt, typeDouble, typeBool, typeUnit};
    for (size_t i = 0; i < sizeof ts / sizeof ts[0]; i++) {
        ASTNode *n = nodeNew(nodeLiteral, 0, 0);
        n->exprType = ts[i];
        NodeFree(n);
    }
}

static void test_NodeFree_binop(void)
{
    ASTNode *n = nodeNew(nodeBinOp, 1, 1);
    n->data.bin.left = nodeNew(nodeIdent, 1, 1);
    n->data.bin.left->data.ident.name = dup_str("a");
    n->data.bin.right = nodeNew(nodeLiteral, 1, 3);
    n->data.bin.right->exprType = typeInt;
    NodeFree(n);
}

static void test_NodeFree_binop_nested(void)
{
    /* (a + (b * c)) */
    ASTNode *mul = nodeNew(nodeBinOp, 1, 1);
    mul->data.bin.left = nodeNew(nodeIdent, 1, 1);
    mul->data.bin.left->data.ident.name = dup_str("b");
    mul->data.bin.right = nodeNew(nodeIdent, 1, 1);
    mul->data.bin.right->data.ident.name = dup_str("c");

    ASTNode *add = nodeNew(nodeBinOp, 1, 1);
    add->data.bin.left = nodeNew(nodeIdent, 1, 1);
    add->data.bin.left->data.ident.name = dup_str("a");
    add->data.bin.right = mul;
    NodeFree(add);
}

static void test_NodeFree_unop(void)
{
    ASTNode *n = nodeNew(nodeUnOp, 1, 1);
    n->data.un.operand = nodeNew(nodeIdent, 1, 1);
    n->data.un.operand->data.ident.name = dup_str("x");
    NodeFree(n);
}

static void test_NodeFree_var(void)
{
    ASTNode *n = nodeNew(nodeVar, 1, 1);
    n->data.var.name = dup_str("x");
    n->data.var.init = nodeNew(nodeLiteral, 1, 5);
    n->data.var.init->exprType = typeInt;
    NodeFree(n);
}

static void test_NodeFree_var_without_init(void)
{
    ASTNode *n = nodeNew(nodeVar, 1, 1);
    n->data.var.name = dup_str("x");
    NodeFree(n);
}

static void test_NodeFree_assign(void)
{
    ASTNode *n = nodeNew(nodeAssign, 1, 1);
    n->data.assign.name = dup_str("x");
    n->data.assign.value = nodeNew(nodeLiteral, 1, 5);
    n->data.assign.value->exprType = typeBool;
    NodeFree(n);
}

static void test_NodeFree_call(void)
{
    ASTNode *n = nodeNew(nodeCall, 1, 1);
    n->data.call.name = dup_str("foo");
    for (int i = 0; i < 6; i++) { /* viac nez 4 -> prejde aj cez realloc */
        ASTNode *arg = nodeNew(nodeLiteral, 1, i);
        arg->exprType = typeInt;
        ListAdd(&n->data.call.args, arg);
    }
    NodeFree(n);
}

static void test_NodeFree_call_no_args(void)
{
    ASTNode *n = nodeNew(nodeCall, 1, 1);
    n->data.call.name = dup_str("foo");
    NodeFree(n);
}

static void test_NodeFree_if_with_else(void)
{
    ASTNode *n = nodeNew(nodeIf, 1, 1);
    n->data.ifn.cond = nodeNew(nodeLiteral, 1, 1);
    n->data.ifn.cond->exprType = typeBool;
    n->data.ifn.thenB = nodeNew(nodeBlock, 2, 1);
    n->data.ifn.elseB = nodeNew(nodeBlock, 3, 1);
    NodeFree(n);
}

static void test_NodeFree_if_without_else(void)
{
    ASTNode *n = nodeNew(nodeIf, 1, 1);
    n->data.ifn.cond = nodeNew(nodeLiteral, 1, 1);
    n->data.ifn.cond->exprType = typeBool;
    n->data.ifn.thenB = nodeNew(nodeBlock, 2, 1);
    NodeFree(n); /* elseB == NULL */
}

static void test_NodeFree_while(void)
{
    ASTNode *n = nodeNew(nodeWhile, 1, 1);
    n->data.whilen.cond = nodeNew(nodeLiteral, 1, 1);
    n->data.whilen.cond->exprType = typeBool;
    n->data.whilen.body = nodeNew(nodeBlock, 2, 1);
    NodeFree(n);
}

static void test_NodeFree_for_full(void)
{
    ASTNode *n = nodeNew(nodeFor, 1, 1);
    n->data.forn.var = dup_str("i");
    n->data.forn.from = nodeNew(nodeLiteral, 1, 1);
    n->data.forn.from->exprType = typeInt;
    n->data.forn.to = nodeNew(nodeLiteral, 1, 2);
    n->data.forn.to->exprType = typeInt;
    n->data.forn.step = nodeNew(nodeLiteral, 1, 3);
    n->data.forn.step->exprType = typeInt;
    for (int i = 0; i < 2; i++) {
        ASTNode *g = nodeNew(nodeBinOp, 1, 4);
        g->data.bin.left = nodeNew(nodeIdent, 1, 4);
        g->data.bin.left->data.ident.name = dup_str("i");
        g->data.bin.right = nodeNew(nodeLiteral, 1, 5);
        g->data.bin.right->exprType = typeInt;
        ListAdd(&n->data.forn.guards, g);
    }
    n->data.forn.body = nodeNew(nodeBlock, 2, 1);
    NodeFree(n);
}

static void test_NodeFree_for_minimal(void)
{
    ASTNode *n = nodeNew(nodeFor, 1, 1);
    n->data.forn.var = dup_str("i");
    n->data.forn.from = nodeNew(nodeLiteral, 1, 1);
    n->data.forn.from->exprType = typeInt;
    n->data.forn.to = nodeNew(nodeLiteral, 1, 2);
    n->data.forn.to->exprType = typeInt;
    /* step == NULL, ziadne guards, body == NULL */
    NodeFree(n);
}

static void test_NodeFree_return(void)
{
    ASTNode *n = nodeNew(nodeReturn, 1, 1);
    n->data.ret.value = nodeNew(nodeLiteral, 1, 8);
    n->data.ret.value->exprType = typeInt;
    NodeFree(n);
}

static void test_NodeFree_return_void(void)
{
    ASTNode *n = nodeNew(nodeReturn, 1, 1);
    NodeFree(n);
}

static void test_NodeFree_block(void)
{
    ASTNode *n = nodeNew(nodeBlock, 1, 1);
    for (int i = 0; i < 10; i++) {
        ASTNode *v = nodeNew(nodeVar, i, 0);
        v->data.var.name = dup_str("v");
        ListAdd(&n->data.block.stmts, v);
    }
    CHECK(n->data.block.stmts.count == 10);
    NodeFree(n);
}

static void test_NodeFree_function(void)
{
    ASTNode *f = nodeNew(nodeFunction, 1, 1);
    f->data.func.name = dup_str("add");
    for (int i = 0; i < 2; i++) {
        ASTNode *p = nodeNew(nodeIdent, 1, 1);
        p->data.ident.name = dup_str("p");
        ListAdd(&f->data.func.params, p);
    }
    f->data.func.body = nodeNew(nodeBlock, 2, 1);
    ListAdd(&f->data.func.body->data.block.stmts, nodeNew(nodeReturn, 3, 1));
    NodeFree(f);
}

static void test_NodeFree_function_no_body(void)
{
    ASTNode *f = nodeNew(nodeFunction, 1, 1);
    f->data.func.name = dup_str("f");
    NodeFree(f);
}

static void test_NodeFree_program(void)
{
    ASTNode *prog = nodeNew(nodeProgram, 1, 1);
    for (int i = 0; i < 3; i++) {
        ASTNode *f = nodeNew(nodeFunction, i + 1, 1);
        f->data.func.name = dup_str("fn");
        f->data.func.body = nodeNew(nodeBlock, i + 2, 1);
        ListAdd(&prog->data.program.funcs, f);
    }
    NodeFree(prog);
}

static void test_NodeFree_program_empty(void)
{
    ASTNode *prog = nodeNew(nodeProgram, 1, 1);
    NodeFree(prog);
}

/* Komplexny strom: program -> main -> while(...) { if ... else ... } */
static void test_NodeFree_complex_tree(void)
{
    ASTNode *prog = nodeNew(nodeProgram, 1, 1);
    ASTNode *mainF = nodeNew(nodeFunction, 1, 1);
    mainF->data.func.isMain = true;
    mainF->data.func.name = dup_str("main");
    mainF->data.func.body = nodeNew(nodeBlock, 2, 1);

    ASTNode *w = nodeNew(nodeWhile, 3, 1);
    w->data.whilen.cond = nodeNew(nodeLiteral, 3, 7);
    w->data.whilen.cond->exprType = typeBool;
    w->data.whilen.body = nodeNew(nodeBlock, 4, 1);

    ASTNode *iff = nodeNew(nodeIf, 5, 1);
    iff->data.ifn.cond = nodeNew(nodeLiteral, 5, 4);
    iff->data.ifn.cond->exprType = typeBool;
    iff->data.ifn.thenB = nodeNew(nodeBlock, 6, 1);
    iff->data.ifn.elseB = nodeNew(nodeBlock, 7, 1);

    ASTNode *call = nodeNew(nodeCall, 6, 3);
    call->data.call.name = dup_str("write");
    ASTNode *s = nodeNew(nodeLiteral, 6, 9);
    s->exprType = typeString;
    s->data.lit.strVal = dup_str("hi");
    ListAdd(&call->data.call.args, s);
    ListAdd(&iff->data.ifn.thenB->data.block.stmts, call);

    ListAdd(&w->data.whilen.body->data.block.stmts, iff);
    ListAdd(&mainF->data.func.body->data.block.stmts, w);
    ListAdd(&prog->data.program.funcs, mainF);
    NodeFree(prog);
}

typedef struct { const char *name; test_fn fn; } test_case;

static const test_case tests[] = {
    {"test_nodeNew_basic", test_nodeNew_basic},
    {"test_nodeNew_zeroed", test_nodeNew_zeroed},
    {"test_nodeNew_all_types", test_nodeNew_all_types},
    {"test_ListAdd_first", test_ListAdd_first},
    {"test_ListAdd_keeps_order", test_ListAdd_keeps_order},
    {"test_ListAdd_capacity_stays_until_full", test_ListAdd_capacity_stays_until_full},
    {"test_ListAdd_grows_when_full", test_ListAdd_grows_when_full},
    {"test_ListAdd_many_items", test_ListAdd_many_items},
    {"test_ListFree_null", test_ListFree_null},
    {"test_ListFree_empty", test_ListFree_empty},
    {"test_ListFree_resets_and_reusable", test_ListFree_resets_and_reusable},
    {"test_ListFree_twice", test_ListFree_twice},
    {"test_ListFree_frees_owned_strings", test_ListFree_frees_owned_strings},
    {"test_NodeFree_null", test_NodeFree_null},
    {"test_NodeFree_ident", test_NodeFree_ident},
    {"test_NodeFree_ident_null_name", test_NodeFree_ident_null_name},
    {"test_NodeFree_literal_string", test_NodeFree_literal_string},
    {"test_NodeFree_literal_int", test_NodeFree_literal_int},
    {"test_NodeFree_literal_other_types", test_NodeFree_literal_other_types},
    {"test_NodeFree_binop", test_NodeFree_binop},
    {"test_NodeFree_binop_nested", test_NodeFree_binop_nested},
    {"test_NodeFree_unop", test_NodeFree_unop},
    {"test_NodeFree_var", test_NodeFree_var},
    {"test_NodeFree_var_without_init", test_NodeFree_var_without_init},
    {"test_NodeFree_assign", test_NodeFree_assign},
    {"test_NodeFree_call", test_NodeFree_call},
    {"test_NodeFree_call_no_args", test_NodeFree_call_no_args},
    {"test_NodeFree_if_with_else", test_NodeFree_if_with_else},
    {"test_NodeFree_if_without_else", test_NodeFree_if_without_else},
    {"test_NodeFree_while", test_NodeFree_while},
    {"test_NodeFree_for_full", test_NodeFree_for_full},
    {"test_NodeFree_for_minimal", test_NodeFree_for_minimal},
    {"test_NodeFree_return", test_NodeFree_return},
    {"test_NodeFree_return_void", test_NodeFree_return_void},
    {"test_NodeFree_block", test_NodeFree_block},
    {"test_NodeFree_function", test_NodeFree_function},
    {"test_NodeFree_function_no_body", test_NodeFree_function_no_body},
    {"test_NodeFree_program", test_NodeFree_program},
    {"test_NodeFree_program_empty", test_NodeFree_program_empty},
    {"test_NodeFree_complex_tree", test_NodeFree_complex_tree}
};
#define N_TESTS (sizeof tests / sizeof tests[0])

#ifdef _WIN32
#define NULL_DEVICE "NUL"
#else
#define NULL_DEVICE "/dev/null"
#endif

/* Spusti jeden test v tomto procese (volane z child rezimu). */
static int run_single(const char *name)
{
    for (size_t i = 0; i < N_TESTS; i++) {
        if (strcmp(tests[i].name, name) == 0) {
            if (!freopen(NULL_DEVICE, "w", stdout)) return 4;
            tests[i].fn();
            return 0;
        }
    }
    fprintf(stderr, "neznamy test: %s\n", name);
    return 3;
}

int main(int argc, char **argv)
{
    if (argc >= 2)
        return run_single(argv[1]);

    int failed = 0;
    for (size_t i = 0; i < N_TESTS; i++) {
        char cmd[1024];
#ifdef _WIN32
        /* cmd.exe: cely prikaz musi byt obaleny este jednymi uvodzovkami */
        snprintf(cmd, sizeof cmd, "\"\"%s\" %s\"", argv[0], tests[i].name);
#else
        snprintf(cmd, sizeof cmd, "\"%s\" %s", argv[0], tests[i].name);
#endif
        fflush(stdout);
        fflush(stderr);
        int rc = system(cmd);
        int code, sig = 0;
#ifdef _WIN32
        code = rc;
#else
        if (WIFEXITED(rc)) code = WEXITSTATUS(rc);
        else { code = -1; sig = WIFSIGNALED(rc) ? WTERMSIG(rc) : 0; }
#endif
        if (code == 0) {
            printf("[ OK ]   %s\n", tests[i].name);
        } else {
            failed++;
            if (sig) printf("[FAIL]   %s (signal %d)\n", tests[i].name, sig);
            else     printf("[FAIL]   %s (exit code %d)\n", tests[i].name, code);
        }
    }
    printf("\n%d testov, %d zlyhalo\n", (int)N_TESTS, failed);
    return failed ? 1 : 0;
}
